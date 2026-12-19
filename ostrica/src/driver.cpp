#include "driver.h"
#include "clock.h"
#include "utility.h"
#include <Arduino.h>
#include <EEPROM.h>

namespace ostrica {
namespace driver {

using namespace config;

namespace {

using scramble::Direction;
using scramble::Key;

static_assert(kEepromSize % kBlockBytes == 0, "complete storage blocks");
static_assert(kSignatureFirstAddress == 0, "publish the signature last");

struct LockedSession {
    Key key;
    Block cache;
    u8 number;
    bool active;
};

LockedSession session = {};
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
    if (number >= kBlockCount) return false;
    const u16 base = number * kBlockBytes;
    for (u8 i = 0; i < kBlockBytes; ++i) {
        if (!physicalWrite(base + i, data.bytes[i])) return false;
    }
    return true;
}

bool loadBlock(u8 number) {
    if (!session.active || number >= kBlockCount) return false;
    if (session.number == number) return true;
    session.number = kBlockCount;
    if (!readBlock(number, session.cache, &session.key)) return false;
    session.number = number;
    return true;
}

u8 blockNumber(u16 address) {
    return static_cast<u8>(address / kBlockBytes);
}

bool fitsInBlock(u16 address, u8 length) {
    return length && address < kEepromSize && address % kBlockBytes + length <= kBlockBytes;
}

bool commit(u16 address, const u8* values, u8 length) {
    if (!values || !fitsInBlock(address, length)) return false;
    if (!session.active) {
        for (u8 i = 0; i < length; ++i) {
            if (!physicalWrite(address + i, values[i])) return false;
        }
        return true;
    }
    const u8 number = blockNumber(address);
    if (!loadBlock(number)) return false;
    const u8 offset = address % kBlockBytes;
    for (u8 i = 0; i < length; ++i) session.cache.bytes[offset + i] = values[i];
    Block cipher = session.cache;
    const bool ok = scramble::transform(cipher, number, session.key, Direction::Lock) &&
                    storeBlock(number, cipher);
    utility::wipe(&cipher, sizeof(cipher));
    if (!ok) session.number = kBlockCount;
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

bool lmoActive() {
    return session.active;
}

void close() {
    utility::wipe(&session, sizeof(session));
    wearTracking = false;
    writeCount = 0;
    reservedThrough = 0;
    wearWarningPending = false;
    wearWarningIssued = false;
}

bool beginLmo(const scramble::Key& key) {
    if (session.active || wearTracking) return false;
    session.key = key;
    session.number = kBlockCount;
    session.active = true;
    return true;
}

bool initializeDisk(const u8 (&header)[kMetadataBytes]) {
    if (session.active || wearTracking) return false;
    if (!physicalWrite(kSignatureFirstAddress, kErasedByte)) return false;
    for (u16 address = kMetadataBytes; address < kEepromSize; ++address) {
        if (!physicalWrite(address, kErasedByte)) return false;
    }
    for (u16 address = kMetadataBytes; address > 0; --address) {
        if (!physicalWrite(address - 1, header[address - 1])) return false;
    }
    return true;
}

bool readBlock(u8 number, Block& data, const scramble::Key* key) {
    if (number >= kBlockCount) return false;
    const u16 address = number * kBlockBytes;
    for (u8 i = 0; i < kBlockBytes; ++i) data.bytes[i] = EEPROM.read(static_cast<int>(address + i));
    return !key || scramble::transform(data, number, *key, Direction::Unlock);
}

Salt physicalSalt() {
    return {EEPROM.read(kSignatureFirstAddress), EEPROM.read(kSignatureSecondAddress)};
}

bool replaceSalt(Salt salt) {
    if (session.active || !salt.valid()) return false;
    return physicalWrite(kSignatureFirstAddress, salt.first) &&
           physicalWrite(kSignatureSecondAddress, salt.second);
}

bool convert(const scramble::Key& key, scramble::Direction direction) {
    if (session.active || wearTracking) return false;
    if (direction != Direction::Lock && direction != Direction::Unlock) return false;
    Block data;
    bool ok = true;
    for (u8 step = 0; step < kBlockCount && ok; ++step) {
        u8 number = direction == Direction::Lock ? step : kBlockCount - 1 - step;
        ok = readBlock(number, data, nullptr) &&
             scramble::transform(data, number, key, direction) && storeBlock(number, data);
    }
    utility::wipe(&data, sizeof(data));
    return ok;
}

bool readByte(u16 address, u8* value) {
    if (!value || address >= kEepromSize) return false;
    if (!session.active) {
        *value = EEPROM.read(static_cast<int>(address));
        return true;
    }
    if (!loadBlock(blockNumber(address))) return false;
    *value = session.cache.bytes[address % kBlockBytes];
    return true;
}

bool writeBytes(u16 address, const u8* values, u8 length) {
    if (!values || !fitsInBlock(address, length)) return false;
    if (!wearTracking || address <= kWearCountAddress) return false;
    if (address + length > kReservedPage * kPageSize) return false;
    u8 changes = 0;
    for (u8 i = 0; i < length; ++i) {
        u8 old;
        if (!readByte(address + i, &old)) return false;
        if (old != values[i]) ++changes;
    }
    if (!changes) return true;
    if (writeCount > kWearPanicLimit - changes) system::kernelPanic(Status::WearExhausted);
    if (!reserve(writeCount + changes) || !commit(address, values, length)) return false;
    account(changes);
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

bool checkpoint() {
    return !wearTracking || reserve(writeCount);
}

bool takeWearWarning() {
    bool pending = wearWarningPending;
    wearWarningPending = false;
    return pending;
}

u32 reportedWrites() {
    return (writeCount / kWearReportScale) * kWearReportScale;
}

}
}
