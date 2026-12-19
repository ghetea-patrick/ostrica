#pragma once

#include <stdint.h>

#if (defined(ARDUINO) || defined(__AVR__)) && !defined(__AVR_ATmega328P__)
#error Ostrica requires the ATmega328P target
#endif

namespace ostrica {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using s16 = int16_t;
using s32 = int32_t;

namespace config {

constexpr u16 kEepromSize = 1024;
constexpr u16 kPageSize = 4;
constexpr u16 kPageCount = kEepromSize / kPageSize;
constexpr u16 kMetadataBytes = 8;
constexpr u16 kFirstDataPage = kMetadataBytes / kPageSize;
constexpr u16 kReservedPage = kPageCount - 1;
constexpr u16 kDataPageCount = kReservedPage - kFirstDataPage;
constexpr u8 kHeaderPayloadBytes = 2;
constexpr u8 kContinuationPayloadBytes = 3;
constexpr u16 kMaxFileBytes = kHeaderPayloadBytes + (kDataPageCount - 1) * kContinuationPayloadBytes;
constexpr u8 kErasedByte = 0xFF;
constexpr u16 kNoOffset = 0xFFFF;

constexpr u16 kSignatureFirstAddress = 0;
constexpr u16 kSignatureSecondAddress = 1;
constexpr u16 kWearCountAddress = 2;
constexpr u16 kGhostStackAddress = 3;
constexpr u8 kMaxGhostDirectories = 5;
constexpr u8 kFileNamesPerDirectory = 26;
constexpr u8 kDirectoryCount = 27;

constexpr u32 kWearWarningLimit = 80000UL;
constexpr u32 kWearPanicLimit = 100000UL;
constexpr u32 kWearCountScale = 500UL;
constexpr u8 kWearCountMaxUnits = kWearPanicLimit / kWearCountScale;
constexpr u32 kWearReportScale = 100UL;
constexpr u32 kCounterPanicLimit = 0xFFFFF000UL;

constexpr u32 kSerialBaud = 115200UL;
constexpr u16 kStartupDelayMs = 1500;
constexpr u16 kInputCapacity = 96;
constexpr u16 kSourceLineCapacity = 96;
constexpr u8 kTokenCapacity = 16;
constexpr u8 kPreviewLines = 3;
constexpr u16 kPreviewBytes = 64;
constexpr u8 kDumpRowBytes = 16;
constexpr u8 kDiskLabelWidth = 5;
constexpr u8 kInterruptControl = 3;
constexpr u8 kProcessInputCapacity = 5;
constexpr u8 kPrintableMin = 32;
constexpr u8 kPrintableMax = 126;

constexpr u8 kProcessCount = 8;
constexpr u8 kTimeQuantum = 16;
constexpr u8 kInstructionBytes = 3;
constexpr u8 kRegisterCount = 8;
constexpr u8 kZeroRegister = kRegisterCount - 1;
constexpr u8 kWritableRegisters = kZeroRegister;
constexpr s32 kMinImmediate = -127;
constexpr s32 kMaxImmediate = 127;
constexpr s32 kImmediateBias = 127;
constexpr u8 kRelativeImmediateOpcodeBias = 100;
constexpr u8 kAbsoluteRegisterOpcodeBias = 150;
constexpr u8 kAbsoluteImmediateOpcodeBias = 200;
constexpr u8 kMaxAbsoluteImmediate = 254;

constexpr u8 kDigitalPinMin = 2;
constexpr u8 kDigitalPinMax = 19;
constexpr u8 kAnalogChannelCount = 6;
constexpr u8 kAnalogPinBase = 14;
constexpr u8 kPwmMax = 255;

static_assert(kMaxFileBytes == 758 && kGhostStackAddress + kMaxGhostDirectories == kMetadataBytes, "storage geometry");
static_assert(kWearCountScale && kWearPanicLimit % kWearCountScale == 0, "whole wear reservations");
static_assert(kWearWarningLimit < kWearPanicLimit, "early wear warning");
static_assert(kWearPanicLimit / kWearCountScale < kErasedByte, "wear encoding");
static_assert(kInputCapacity >= 3 && kInputCapacity <= 255, "input bounds");
static_assert(kProcessCount && kProcessCount < 255 && kTimeQuantum, "scheduler bounds");
static_assert(kDirectoryCount <= 32 && kFileNamesPerDirectory <= 32, "directory masks");

}

}
