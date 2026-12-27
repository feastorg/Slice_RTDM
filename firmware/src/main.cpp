// Slice_RTDM bench test sketch, for the steps of docs/testing.md. It is not the
// product firmware: no temperatures, no averaging, no fault-detection cycle,
// nothing on I2C.
//
// Serial, 115200 baud, one line per channel every second:
//   CH1 00h:C0 R:99.99 ohm fault:00
// 00h is the converter's configuration register, R one reading, and fault its
// register 07h. A converter that does not answer, or lost its setup, has no R:
//   CH1 00h:00 converter silent or reset
#include <Arduino.h>
#include <SPI.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t CHANNELS = 4;
static const uint8_t CS_PIN[CHANNELS] = {10, 9, 8, 7};
static const uint8_t ESTOP_PIN = 2;
static const uint8_t INT_PIN = 3;
static const uint8_t SYNC_PIN = 4;
static const unsigned long PRINT_MS = 1000;

// MAX31865 data sheet, tables 1 and 2.
static const uint8_t REG_CONFIG = 0x00;
static const uint8_t REG_THRESHOLDS = 0x03; // high MSB, LSB, low MSB, LSB
static const uint8_t REG_COUNT = 8;
static const uint8_t REG_WRITE = 0x80;
static const uint8_t CONFIG_CLEAR = 0x02; // clears the faults, then reads 0
#ifdef MAINS_50HZ
static const uint8_t CONFIG_RUN = 0xC1;
#else
static const uint8_t CONFIG_RUN = 0xC0; // bias on, automatic, 2- or 4-wire, 60 Hz
#endif
static const uint8_t THRESHOLDS[4] = {0xE8, 0x30, 0x05, 0xF4}; // 390 and 10 ohm
static const float RREF_OHM = 430.0f; // Rref1 to Rref4

// No internal pull-up, as on every Slice. The board drives no outputs, so a stop
// only shows; readings go on.
static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;

static void select(uint8_t ch)
{
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));
    digitalWrite(CS_PIN[ch], LOW);
}

static void deselect(uint8_t ch)
{
    digitalWrite(CS_PIN[ch], HIGH);
    SPI.endTransaction();
}

static void writeConfig(uint8_t ch, uint8_t value)
{
    select(ch);
    SPI.transfer(REG_CONFIG | REG_WRITE);
    SPI.transfer(value);
    deselect(ch);
}

static void configure(uint8_t ch)
{
    // The converter runs on through a reset of the Nano alone, and its filter may
    // change only while it does not convert: stop it first.
    writeConfig(ch, 0x00);
    select(ch);
    SPI.transfer(REG_THRESHOLDS | REG_WRITE);
    for (uint8_t value : THRESHOLDS)
        SPI.transfer(value);
    deselect(ch);
    writeConfig(ch, CONFIG_RUN | CONFIG_CLEAR);
}

// The ratio to Rref in 15 bits, above the fault bit.
static float ohms(uint8_t msb, uint8_t lsb)
{
    return RREF_OHM * (((uint16_t)msb << 8 | lsb) >> 1) / 32768.0f;
}

static void printHex(uint8_t value)
{
    if (value < 0x10)
        Serial.print('0');
    Serial.print(value, HEX);
}

// Reads one channel and prints its line, at most 40 characters, which fit the
// empty transmit buffer.
static void report(uint8_t ch)
{
    uint8_t reg[REG_COUNT];
    select(ch);
    SPI.transfer(REG_CONFIG);
    for (uint8_t &value : reg)
        value = SPI.transfer(0);
    deselect(ch);

    Serial.print(F("CH"));
    Serial.print(ch + 1);
    Serial.print(F(" 00h:"));
    printHex(reg[0]);
    // The thresholds too: after a loss of supply at the wrong moment 00h alone can be right.
    if (reg[0] != CONFIG_RUN || reg[3] != THRESHOLDS[0] || reg[5] != THRESHOLDS[2])
    {
        Serial.println(F(" converter silent or reset"));
        configure(ch);
        return;
    }
    Serial.print(F(" R:"));
    Serial.print(ohms(reg[1], reg[2]));
    Serial.print(F(" ohm fault:"));
    printHex(reg[7]);
    Serial.println();
    writeConfig(ch, CONFIG_RUN | CONFIG_CLEAR);
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    // Both go straight to the slot bus, which other Slices share.
    pinMode(INT_PIN, INPUT);
    pinMode(SYNC_PIN, INPUT);
    for (uint8_t pin : CS_PIN)
    {
        digitalWrite(pin, HIGH);
        pinMode(pin, OUTPUT);
    }
    SPI.begin();
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    Serial.begin(115200);
    for (uint8_t ch = 0; ch < CHANNELS; ch++)
        configure(ch);
    bsc::bootWait(estop, 1000, nullptr);
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    const unsigned long now = millis();
    estop.poll(now);
    statusLed.set(bsc::StatusLed::stateFor(estop.asserted(), false));

    static unsigned long lastPrint = 0;
    static uint8_t next = CHANNELS;
    if (now - lastPrint >= PRINT_MS)
    {
        lastPrint = now;
        next = 0;
    }
    // One line per pass, once the last has gone out, so printing never waits.
    if (next < CHANNELS && Serial.availableForWrite() == SERIAL_TX_BUFFER_SIZE - 1)
        report(next++);
}
