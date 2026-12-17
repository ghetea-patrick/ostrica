#include "board.h"
#include <Arduino.h>
#include <stdlib.h>

namespace ostrica {
namespace board {

using namespace config;

u32 millis() {
    return static_cast<u32>(::millis());
}

bool isDigitalPin(u16 pin) {
    return pin >= kDigitalPinMin && pin <= kDigitalPinMax;
}

bool isAnalogPin(u16 pin) {
    return pin < kAnalogChannelCount || (pin >= kAnalogPinBase && pin < kAnalogPinBase + kAnalogChannelCount);
}

bool isPwmPin(u16 pin) {
    switch (pin) {
        case 3: case 5: case 6: case 9: case 10: case 11: return true;
        default: return false;
    }
}

void writeDigital(u8 pin, bool high) {
    ::pinMode(pin, OUTPUT);
    ::digitalWrite(pin, high ? HIGH : LOW);
}

u16 readDigital(u8 pin) {
    ::pinMode(pin, INPUT);
    return static_cast<u16>(::digitalRead(pin));
}

u16 readAnalog(u8 pin) {
    u8 channel = pin < kAnalogChannelCount ? pin : static_cast<u8>(pin - kAnalogPinBase);
    ::pinMode(static_cast<u8>(kAnalogPinBase + channel), INPUT);
    return static_cast<u16>(::analogRead(channel));
}

void writePwm(u8 pin, u8 value) {
    ::pinMode(pin, OUTPUT);
    ::analogWrite(pin, value);
}

[[noreturn]] void halt() {
    ::abort();
}

}
}
