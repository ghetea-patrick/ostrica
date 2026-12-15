#pragma once

#include "config.h"

namespace ostrica {
namespace driver {

bool readByte(u16 address, u8* value);
bool writeByte(u16 address, u8 value);
bool loadWriteCount();
void setWearTracking(bool enabled);
void checkpoint();
void resetWriteCount();
bool takeWearWarning();
u32 reportedWrites();

u32 millis();
bool isDigitalPin(u16 pin);
bool isAnalogPin(u16 pin);
bool isPwmPin(u16 pin);
void writeDigital(u8 pin, bool high);
u16 readDigital(u8 pin);
u16 readAnalog(u8 pin);
void writePwm(u8 pin, u8 value);
[[noreturn]] void halt();

}
}
