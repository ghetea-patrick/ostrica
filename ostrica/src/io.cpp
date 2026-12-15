#include "io.h"
#include "clock.h"
#include "editor.h"
#include <Arduino.h>

namespace ostrica {
namespace io {

using namespace config;

const char kSeparator[] PROGMEM = "........................";
const char kColumnSeparator[] PROGMEM = " | ";
const char kFileDelimiter[] PROGMEM = "\"\"\"";

namespace {

const char kBackspace[] PROGMEM = "\b \b";
const char kHexDigits[] PROGMEM = "0123456789ABCDEF";

bool skipLf = false;

void writeBytes(const u8* data, u16 length) {
    if (data && length) Serial.write(data, length);
}

}

void print(const char* text) {
    if (text) Serial.print(text);
}

void printFlash(PGM_P text) {
    if (text) Serial.print(reinterpret_cast<const __FlashStringHelper*>(text));
}

void printChar(char value) {
    Serial.write(static_cast<u8>(value));
}

void newline() {
    Serial.println();
}

void printLine(const char* text) {
    print(text);
    newline();
}

void printFlashLine(PGM_P text) {
    printFlash(text);
    newline();
}

void flush() {
    Serial.flush();
}

void printUnsigned(u32 value) {
    Serial.print(static_cast<unsigned long>(value));
}

void printSigned(s32 value) {
    Serial.print(static_cast<long>(value));
}

void printHex(u32 value, u8 digits) {
    if (digits > 8) return;
    while (digits) {
        u8 shift = static_cast<u8>((--digits) * 4);
        Serial.write(pgm_read_byte(kHexDigits + ((value >> shift) & 0x0F)));
    }
}

void separator() {
    printFlashLine(kSeparator);
}

void fileDelimiter() {
    printFlashLine(kFileDelimiter);
}

void processPrefix(u16 pid, PGM_P marker) {
    printChar('#');
    printUnsigned(pid);
    printFlash(marker);
}

void numberedPrefix(u16 number) {
    printChar('#');
    if (number < 10) printChar('0');
    printUnsigned(number);
    printFlash(kColumnSeparator);
}

void emitName(char operation, u8 name) {
    printChar(operation);
    printChar(static_cast<char>(name));
    newline();
}

Status readLine(char* buffer, u16 capacity, u16* length, InputMode mode) {
    if (!buffer || !length || capacity < 2 || (mode == InputMode::Process && capacity < 3)) return Status::IoError;
    u16 count = 0;
    bool overflow = false;
    bool invalid = false;
    for (;;) {
        while (!Serial.available()) system::updateClock();
        int value = Serial.read();
        if (value < 0) continue;
        if (skipLf) {
            skipLf = false;
            if (value == '\n') continue;
        }
        if (value == '\r' || value == '\n') {
            skipLf = value == '\r';
            newline();
            break;
        }
        if (mode == InputMode::Process && value == kInterruptControl) {
            buffer[0] = '^';
            buffer[1] = 'c';
            buffer[2] = 0;
            *length = 2;
            writeBytes(reinterpret_cast<const u8*>(buffer), 2);
            newline();
            return Status::Ok;
        }
        if (value == 8 || value == 127) {
            if (count) {
                --count;
                printFlash(kBackspace);
            }
            continue;
        }
        if (mode == InputMode::Editor && !count && !overflow && !invalid &&
            capacity >= 3 && value >= 1 && value <= 26) {
            char key = static_cast<char>('a' + value - 1);
            if (editor::control(key) != editor::EditorControl::None) {
                buffer[count++] = '^';
                buffer[count++] = key;
                writeBytes(reinterpret_cast<const u8*>(buffer), count);
                newline();
                break;
            }
        }
        if ((value < kPrintableMin && value != '\t') || value >= kErasedByte ||
            (mode == InputMode::Process && value > kPrintableMax)) {
            invalid = true;
            continue;
        }
        if (count + 1 >= capacity) {
            overflow = true;
            continue;
        }
        buffer[count++] = static_cast<char>(value);
        printChar(static_cast<char>(value));
    }
    buffer[count] = 0;
    *length = count;
    if (overflow) return Status::BufferFull;
    if (invalid) return Status::InvalidByte;
    return Status::Ok;
}

}
}
