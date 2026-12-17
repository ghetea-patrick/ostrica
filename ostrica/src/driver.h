#pragma once

#include "scramble.h"

namespace ostrica {
namespace driver {

bool readByte(u16 address, u8* value);
bool writeByte(u16 address, u8 value);
bool writeBytes(u16 address, const u8* values, u8 length);

bool locked();
void useLocked(const scramble::Key& key);
void forget();
scramble::Salt physicalSalt();
bool replaceSalt(scramble::Salt salt);
bool readBlock(u8 number, aes::Block& data, const scramble::Key* key);
bool convert(const scramble::Key& key, scramble::Direction direction);
bool loadWriteCount();
void setWearTracking(bool enabled);
bool checkpoint();
bool resetWriteCount();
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
