// Host stand-in for the Arduino core: the calls the firmware makes, no more.
// A test sets the pins and the clock and reads what the firmware printed.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define HEX 16

// millis() returns hostMs and then adds hostMsStep, so a wait loop can end.
inline unsigned long hostMs = 0;
inline unsigned long hostMsStep = 0;
inline int hostLevel[22];   // what digitalRead sees, and the last digitalWrite
inline int hostWrites[22];  // calls of digitalWrite: on an input, a pull-up
inline bool hostLowOutput = false; // a pin became an output while it was LOW
// The last pinMode, -1 before the first.
inline int hostMode[22] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                           -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

inline unsigned long millis() { const unsigned long t = hostMs; hostMs += hostMsStep; return t; }
inline void pinMode(uint8_t pin, uint8_t mode)
{
    hostLowOutput = hostLowOutput || (mode == OUTPUT && hostLevel[pin] == LOW);
    hostMode[pin] = mode;
}
inline void (*hostOnRead)() = nullptr;
inline int digitalRead(uint8_t pin) { if (hostOnRead) hostOnRead(); return hostLevel[pin]; }
inline void (*hostOnWrite)(uint8_t pin, uint8_t v) = nullptr;
inline void digitalWrite(uint8_t pin, uint8_t v)
{
    hostWrites[pin]++;
    if (hostOnWrite) hostOnWrite(pin, v);
    hostLevel[pin] = v;
}

#define F(s) (s)
#define SERIAL_TX_BUFFER_SIZE 64

class HardwareSerial
{
public:
    std::string out;
    unsigned long baud = 0;
    int room = SERIAL_TX_BUFFER_SIZE - 1;
    void begin(unsigned long b) { baud = b; }
    int availableForWrite() { return room; }
    void print(const char *s) { out += s; }
    void print(char c) { out += c; }
    void print(int v, int base = 10) { char b[16]; snprintf(b, sizeof b, base == HEX ? "%X" : "%d", v); out += b; }
    void print(double v) { char b[32]; snprintf(b, sizeof b, "%.2f", v); out += b; }
    void println() { out += "\r\n"; }
    void println(const char *s) { print(s); println(); }
};
inline HardwareSerial Serial;
