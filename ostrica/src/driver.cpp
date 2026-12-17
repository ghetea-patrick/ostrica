#include "driver.h"
#include "clock.h"
#include <Arduino.h>
#include <EEPROM.h>
#include <stdlib.h>

namespace ostrica {
namespace driver {

using namespace config;

namespace {

using aes::Block;
using scramble::Direction;
using scramble::Key;

struct Session {
    Key key;
    Block cache;
    u8 number;
    bool active;
};

Session session = {};
u32 writeCount = 0;
u32 reservedThrough = 0;
bool wearTracking = false;
bool wearWarningPending = false;
bool wearWarningIssued = false;

bool physicalWrite(u16 address, u8 value) {
    if (address >= kEepromSize) return false;
    const int cell = static_cast<int>(address);
    if (EEPROM.read(cell) == value) return true;
    EEPROM.write(cell, value);
    return EEPROM.read(cell) == value;
}

bool storeBlock(u8 number, const Block& data) {
    if (number >= scramble::kBlocks) return false;
    const u16 base = number * aes::kSize;
    for (u8 i = 0; i < aes::kSize; ++i) {
        if (!physicalWrite(base + i, data.bytes[i])) return false;
    }
    return true;
}

bool load(u8 number) {
    if (!session.active || number >= scramble::kBlocks) return false;
    if (session.number == number) return true;
    session.number = scramble::kBlocks;
    if (!readBlock(number, session.cache, &session.key)) return false;
    session.number = number;
    return true;
}

bool oneBlock(u16 address, u8 length) {
    return length && address < kEepromSize && address % aes::kSize + length <= aes::kSize;
}

bool commit(u16 address, const u8* values, u8 length) {
    if (!values || !oneBlock(address, length)) return false;
    if (!session.active) {
        for (u8 i = 0; i < length; ++i) {
            if (!physicalWrite(address + i, values[i])) return false;
        }
        return true;
    }
    const u8 number = static_cast<u8>(address / aes::kSize);
    if (!load(number)) return false;
    const u8 offset = address % aes::kSize;
    for (u8 i = 0; i < length; ++i) session.cache.bytes[offset + i] = values[i];
    Block cipher = session.cache;
    const bool ok = scramble::transform(cipher, number, session.key, Direction::Lock) &&
                    storeBlock(number, cipher);
    aes::erase(&cipher, sizeof(cipher));
    if (!ok) session.number = scramble::kBlocks;
    return ok;
}

bool reserve(u32 count) {
    if (count <= reservedThrough) return true;
    if (count > kWearPanicLimit) return false;
    u8 units = static_cast<u8>((count + kWearCountScale - 1UL) / kWearCountScale);
    if (!commit(kWearCountAddress, &units, 1)) return false;
    reservedThrough = static_cast<u32>(units) * kWearCountScale;
    return true;
}

void account(u8 changes) {
    writeCount += changes;
    if (!wearWarningIssued && writeCount >= kWearWarningLimit) {
        wearWarningPending = true;
        wearWarningIssued = true;
    }
    if (writeCount >= kWearPanicLimit) system::kernelPanic(Status::WearExhausted);
}

}

bool locked() {
    return session.active;
}

void forget() {
    aes::erase(&session, sizeof(session));
}

void useLocked(const scramble::Key& key) {
    forget();
    session.key = key;
    session.number = scramble::kBlocks;
    session.active = true;
}

bool readBlock(u8 number, aes::Block& data, const scramble::Key* key) {
    if (number >= scramble::kBlocks) return false;
    const u16 address = number * aes::kSize;
    for (u8 i = 0; i < aes::kSize; ++i) data.bytes[i] = EEPROM.read(static_cast<int>(address + i));
    return !key || scramble::transform(data, number, *key, Direction::Unlock);
}

scramble::Salt physicalSalt() {
    return {EEPROM.read(kSignatureFirstAddress), EEPROM.read(kSignatureSecondAddress)};
}

bool replaceSalt(scramble::Salt salt) {
    if (session.active || !scramble::validDigits(salt.first, salt.second)) return false;
    return physicalWrite(kSignatureFirstAddress, salt.first) &&
           physicalWrite(kSignatureSecondAddress, salt.second);
}

bool convert(const scramble::Key& key, scramble::Direction direction) {
    if (session.active || wearTracking) return false;
    if (direction != Direction::Lock && direction != Direction::Unlock) return false;
    Block data;
    bool ok = true;
    for (u8 step = 0; step < scramble::kBlocks && ok; ++step) {
        u8 number = direction == Direction::Lock ? step : scramble::kBlocks - 1 - step;
        ok = readBlock(number, data, nullptr) &&
             scramble::transform(data, number, key, direction) && storeBlock(number, data);
    }
    aes::erase(&data, sizeof(data));
    return ok;
}

bool readByte(u16 address, u8* value) {
    if (!value || address >= kEepromSize) return false;
    if (!session.active) {
        *value = EEPROM.read(static_cast<int>(address));
        return true;
    }
    if (!load(static_cast<u8>(address / aes::kSize))) return false;
    *value = session.cache.bytes[address % aes::kSize];
    return true;
}

bool writeBytes(u16 address, const u8* values, u8 length) {
    if (!values || !oneBlock(address, length)) return false;
    if (wearTracking && address <= kWearCountAddress && address + length > kWearCountAddress) return false;
    u8 changes = 0;
    for (u8 i = 0; i < length; ++i) {
        u8 old;
        if (!readByte(address + i, &old)) return false;
        if (old != values[i]) ++changes;
    }
    if (!changes) return true;
    if (wearTracking) {
        if (writeCount > kWearPanicLimit - changes) system::kernelPanic(Status::WearExhausted);
        if (!reserve(writeCount + changes)) return false;
    }
    if (!commit(address, values, length)) return false;
    if (wearTracking) account(changes);
    return true;
}

bool writeByte(u16 address, u8 value) {
    return writeBytes(address, &value, 1);
}

bool loadWriteCount() {
    u8 units;
    if (!readByte(kWearCountAddress, &units) || units > kWearCountMaxUnits) return false;
    writeCount = static_cast<u32>(units) * kWearCountScale;
    reservedThrough = writeCount;
    wearWarningPending = writeCount >= kWearWarningLimit;
    wearWarningIssued = wearWarningPending;
    wearTracking = true;
    if (writeCount >= kWearPanicLimit) system::kernelPanic(Status::WearExhausted);
    return true;
}

void setWearTracking(bool enabled) {
    wearTracking = enabled;
    if (!enabled) wearWarningPending = false;
}

bool checkpoint() {
    return !wearTracking || reserve(writeCount);
}

bool resetWriteCount() {
    if (session.active || !physicalWrite(kWearCountAddress, 0)) return false;
    wearTracking = false;
    writeCount = 0;
    reservedThrough = 0;
    wearWarningPending = false;
    wearWarningIssued = false;
    return true;
}

bool takeWearWarning() {
    bool pending = wearWarningPending;
    wearWarningPending = false;
    return pending;
}

u32 reportedWrites() {
    return (writeCount / kWearReportScale) * kWearReportScale;
}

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
