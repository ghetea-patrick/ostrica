#include "driver.h"
#include "clock.h"
#include <Arduino.h>
#include <EEPROM.h>

namespace ostrica {
namespace driver {

using namespace config;

namespace {

u32 writeCount = 0;
u32 reservedThrough = 0;
bool wearTracking = false;
bool wearWarningPending = false;
bool wearWarningIssued = false;

void rawWriteByte(u16 address, u8 value) {
    if (address < kEepromSize && EEPROM.read(address) != value) EEPROM.write(address, value);
}

void reserveWriteCount(u32 count) {
    if (count <= reservedThrough) return;
    u32 units = (count + kWearCountScale - 1UL) / kWearCountScale;
    if (units > kWearCountMaxUnits) units = kWearCountMaxUnits;
    rawWriteByte(kWearCountAddress, static_cast<u8>(units));
    reservedThrough = units * kWearCountScale;
}

}

bool readByte(u16 address, u8* value) {
    if (!value || address >= kEepromSize) return false;
    *value = EEPROM.read(address);
    return true;
}

bool writeByte(u16 address, u8 value) {
    if (address >= kEepromSize || (wearTracking && address == kWearCountAddress)) return false;
    if (EEPROM.read(address) == value) return true;
    if (wearTracking) {
        if (writeCount >= kWearPanicLimit) system::kernelPanic(Status::WearExhausted);
        reserveWriteCount(writeCount + 1UL);
    }
    EEPROM.write(address, value);
    if (wearTracking) {
        ++writeCount;
        if (!wearWarningIssued && writeCount >= kWearWarningLimit) {
            wearWarningPending = true;
            wearWarningIssued = true;
        }
        if (writeCount >= kWearPanicLimit) system::kernelPanic(Status::WearExhausted);
    }
    return true;
}

bool loadWriteCount() {
    u8 units = EEPROM.read(kWearCountAddress);
    if (units > kWearCountMaxUnits) return false;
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

void checkpoint() {
    if (wearTracking) reserveWriteCount(writeCount);
}

void resetWriteCount() {
    wearTracking = false;
    rawWriteByte(kWearCountAddress, 0);
    writeCount = 0;
    reservedThrough = 0;
    wearWarningPending = false;
    wearWarningIssued = false;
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
    for (;;) {}
}

}
}
