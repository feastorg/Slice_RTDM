// The firmware against four model converters on the board's pins.
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "check.h"
#include "../../src/main.cpp"

// What 00h must read, and the board's pin for CS1 to CS4.
#ifdef MAINS_50HZ
static const uint8_t RUN = 0xC1;
#else
static const uint8_t RUN = 0xC0;
#endif
static const int CS[4] = {10, 9, 8, 7};

// Faults the hooks see: each is checked once, at the end.
static bool wrongSelect, filterChangedRunning;

struct Chip
{
    bool fitted = true;
    uint8_t reg[8];
    int address = -1;
    int clears = 0;
    Chip() { powerOn(); }
    void powerOn()
    {
        const uint8_t d[8] = {0, 0, 0, 0xFF, 0xFF, 0, 0, 0};
        memcpy(reg, d, 8);
    }
    void set(uint16_t code) { reg[1] = code >> 7, reg[2] = code << 1; }
    uint8_t transfer(uint8_t out)
    {
        if (address < 0)
        {
            address = out;
            return 0;
        }
        const int r = address & 7;
        const bool write = address & 0x80;
        address++;
        if (!write)
            return reg[r];
        if (r == 0)
        {
            // In automatic conversion before and after the write.
            if ((reg[0] & out & 0x40) && ((reg[0] ^ out) & 1))
                filterChangedRunning = true;
            if ((out & 0x2E) == 0x02) // clear, with D5, D3 and D2 at 0
            {
                reg[7] = 0;
                clears++;
            }
            out &= ~0x02;
        }
        if (r != 1 && r != 2 && r != 7)
            reg[r] = out;
        return 0;
    }
};
static Chip chip[4];
static uint8_t idle = 0; // MISO with no converter driving it

static uint8_t spi(uint8_t out)
{
    int selected = 0, n = 0;
    for (int i = 0; i < 4; i++)
        if (hostLevel[CS[i]] == LOW)
            selected = i, n++;
    if (n != 1)
        wrongSelect = true;
    return chip[selected].fitted ? chip[selected].transfer(out) : idle;
}
static void onWrite(uint8_t pin, uint8_t v)
{
    for (int i = 0; i < 4; i++)
        if (pin == CS[i] && v == LOW)
            chip[i].address = -1;
}

static bool led(int r, int g, int b)
{
    const uint8_t *f = bsc_host_led_frame; // green, red, blue
    return f[0] == g && f[1] == r && f[2] == b;
}
static std::string run(int ms)
{
    Serial.out.clear();
    while (ms--)
    {
        hostMs++;
        loop();
    }
    return Serial.out;
}
static std::string line(int ch, const char *rest)
{
    char b[80];
    snprintf(b, sizeof b, "CH%d 00h:%02X R:%s\r\n", ch, RUN, rest);
    return b;
}
static bool setUp(const Chip &c)
{
    const uint8_t want[4] = {0xE8, 0x30, 0x05, 0xF4};
    return c.reg[0] == RUN && memcmp(c.reg + 3, want, 4) == 0;
}
static bool near(float a, float b, float d) { return fabsf(a - b) <= d; }

int main()
{
    // The sheet's formula: its table 5, as shares of Rref, and the PT100 rows of
    // its table 9 at 0 and 100 C. One LSB is 0.013 ohm.
    CHECK(near(ohms(0x06, 0x66) / 430, 0.025f, 0.00003f));
    CHECK(near(ohms(0x20, 0x00) / 430, 0.125f, 1e-6f));
    CHECK(near(ohms(0x80, 0x00) / 430, 0.5f, 1e-6f));
    CHECK(near(ohms(0xC0, 0x00) / 430, 0.75f, 1e-6f));
    CHECK(near(ohms(0x40, 0x00) * 400 / 430, 100.0f, 0.01f));
    CHECK(near(ohms(0x58, 0xA4) * 400 / 430, 138.51f, 0.01f));
    CHECK(ohms(0x40, 0x01) == ohms(0x40, 0x00)); // the fault bit is no part of it
    // The two thresholds the README names.
    CHECK(near(ohms(0xE8, 0x30), 390.0f, 0.01f));
    CHECK(near(ohms(0x05, 0xF4), 10.0f, 0.01f));

    // Power-up with J1 pin 6 open: a stop. Converter 1 still runs, with the other
    // filter, from before a reset of the Nano alone.
    hostSpi = spi;
    hostOnWrite = onWrite;
    chip[0].reg[0] = RUN ^ 1;
    chip[0].reg[7] = 0x80;
    static bool blue = true; // all through the boot wait
    hostOnRead = [] { blue = blue && led(0, 0, 50); };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = nullptr;
    CHECK(blue);
    CHECK(Serial.baud == 115200);
    CHECK(hostMs >= 1000);
    CHECK(estop.asserted()); // the boot wait sampled the line
    for (const Chip &c : chip)
        CHECK(setUp(c));
    CHECK(!filterChangedRunning);
    CHECK(chip[0].reg[7] == 0); // the old fault is gone
    CHECK(SPI.begun);
    CHECK(SPI.last.mode == SPI_MODE1 && SPI.last.clock == 1000000);

    // The watchdog went off before anything else, and came on after the wait.
    CHECK(hostWdtWentOff && hostWdtOffFirst);
    CHECK(hostWdtOn && hostWdtTimeout == WDTO_1S);
    CHECK(hostWdtOnMs >= 1000);

    // D2 to D4 are inputs without pull-ups, the chip selects HIGH before they
    // became outputs. The LED's D5 is set in its own header.
    for (int p = 0; p < 22; p++)
        CHECK(hostMode[p] == (p >= 7 && p <= 10 ? OUTPUT : p >= 2 && p <= 4 ? INPUT : -1));
    CHECK(!hostLowOutput);
    for (int p : CS)
        CHECK(hostLevel[p] == HIGH);

    // The page's resistors, one on each channel: 100 ohm, a PT100 at 100 C, and
    // the two ends of the scale.
    chip[0].set(7620);
    chip[1].set(10555);
    chip[2].set(32767);
    chip[3].set(0);
    chip[2].reg[7] = 0x80;
    chip[3].reg[7] = 0x44;
    run(1000);
    chip[2].reg[7] = 0x80;
    chip[3].reg[7] = 0x44;
    hostWdtResets = 0;
    CHECK(run(1000) == line(1, "99.99 ohm fault:00") + line(2, "138.51 ohm fault:00") +
                           line(3, "429.99 ohm fault:80") + line(4, "0.00 ohm fault:44"));
    CHECK(hostWdtResets == 1000); // every pass
    CHECK(led(50, 0, 0));

    // The faults were cleared after that, once a second and no other time.
    for (Chip &c : chip)
        c.clears = 0;
    const std::string clean = line(1, "99.99 ohm fault:00") + line(2, "138.51 ohm fault:00") +
                              line(3, "429.99 ohm fault:00") + line(4, "0.00 ohm fault:00");
    CHECK(run(3000) == clean + clean + clean);
    for (const Chip &c : chip)
        CHECK(c.clears == 3 && setUp(c));

    // Converter 2 lost its 3.3 V for a moment: it says so once and is set up anew.
    // Converter 3 is missing.
    chip[1].powerOn();
    chip[1].set(10555);
    chip[2].fitted = false;
    const std::string gone = "CH3 00h:00 converter silent or reset\r\n";
    CHECK(run(1000) == line(1, "99.99 ohm fault:00") + "CH2 00h:00 converter silent or reset\r\n" +
                           gone + line(4, "0.00 ohm fault:00"));
    CHECK(setUp(chip[1]));
    CHECK(run(1000) == line(1, "99.99 ohm fault:00") + line(2, "138.51 ohm fault:00") + gone +
                           line(4, "0.00 ohm fault:00"));

    // 00h is right, but the high threshold is gone, then the low one: no
    // resistance either, and the setup comes back.
    chip[2].fitted = true;
    run(1000);
    for (int r : {3, 5})
    {
        chip[0].reg[r] = chip[0].reg[r + 1] = r == 3 ? 0xFF : 0x00;
        char lost[60];
        snprintf(lost, sizeof lost, "CH1 00h:%02X converter silent or reset\r\n", RUN);
        const std::string rest = line(2, "138.51 ohm fault:00") + line(3, "429.99 ohm fault:00") +
                                 line(4, "0.00 ohm fault:00");
        CHECK(run(1000) == lost + rest);
        CHECK(setUp(chip[0]));
        CHECK(run(1000) == line(1, "99.99 ohm fault:00") + rest);
    }

    // The other way round: the thresholds are right and only 00h is wrong.
    chip[0].reg[0] = RUN & 0x7F;
    CHECK(run(1000).find("R:99.99") == std::string::npos);
    CHECK(setUp(chip[0]));

    // MISO stuck HIGH: four lines, no resistance.
    idle = 0xFF;
    for (Chip &c : chip)
        c.fitted = false;
    CHECK(run(1000) == "CH1 00h:FF converter silent or reset\r\nCH2 00h:FF converter silent or reset\r\n"
                       "CH3 00h:FF converter silent or reset\r\nCH4 00h:FF converter silent or reset\r\n");
    for (Chip &c : chip)
        c.fitted = true;

    // One line per pass, and none while the last still goes out.
    run(1000);
    Serial.room = 10;
    CHECK(run(1000).empty());
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
    CHECK(run(1) == line(1, "99.99 ohm fault:00"));
    CHECK(run(1) == line(2, "138.51 ohm fault:00"));

    // Released: green once the line has been high for the debounce time.
    hostLevel[2] = HIGH;
    run(20);
    CHECK(led(50, 0, 0));
    run(20);
    CHECK(led(0, 25, 0));
    // Pressed: red in the same pass, and the lines go on.
    hostLevel[2] = LOW;
    run(1);
    CHECK(led(50, 0, 0));
    CHECK(run(1000) == clean);

    CHECK(hostWrites[2] + hostWrites[3] + hostWrites[4] == 0); // no pull-up that way
    CHECK(!wrongSelect);
    return checkReport("test_firmware");
}
