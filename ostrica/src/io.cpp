#include "io.h"
#include "clock.h"
#include "editor.h"
#include "franca.h"
#include "utility.h"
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
    if (data && length) (void)Serial.write(data, length);
}

}

void print(const char* text) {
    if (text) (void)Serial.print(text);
}

void printFlash(PGM_P text) {
    if (text) (void)Serial.print(reinterpret_cast<const __FlashStringHelper*>(text));
}

void printChar(char value) {
    (void)Serial.write(static_cast<u8>(value));
}

void newline() {
    (void)Serial.println();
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
    (void)Serial.print(static_cast<unsigned long>(value));
}

void printSigned(s32 value) {
    (void)Serial.print(static_cast<long>(value));
}

void printHex(u32 value, u8 digits) {
    if (digits > 8) return;
    while (digits) {
        u8 shift = static_cast<u8>((--digits) * 4);
        (void)Serial.write(pgm_read_byte(kHexDigits + ((value >> shift) & 0x0F)));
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

namespace {

int receive() {
    while (!Serial.available()) system::updateClock();
    int value = Serial.read();
    if (value >= 0 && skipLf) {
        skipLf = false;
        if (value == '\n') return -1;
    }
    return value;
}

bool shortcut(int value, InputMode mode, bool clean, char* buffer) {
    if (value < 1 || value > 26) return false;
    char key = static_cast<char>('a' + value - 1);
    bool interrupt = mode == InputMode::Process && value == kInterruptControl;
    bool editorKey = mode == InputMode::Editor && clean &&
                     editor::control(key) != editor::EditorControl::None;
    if (!interrupt && !editorKey) return false;
    buffer[0] = '^';
    buffer[1] = key;
    writeBytes(reinterpret_cast<const u8*>(buffer), 2);
    return true;
}

}

Status readLine(char* buffer, u16 capacity, u16* length, InputMode mode) {
    if (!buffer || !length || capacity < 2 || (mode != InputMode::Shell && capacity < 3)) {
        return Status::IoError;
    }
    u16 count = 0;
    bool hide = false;
    Status status = Status::Ok;
    for (;;) {
        int value = receive();
        if (value < 0) continue;
        if (value == '\r' || value == '\n') {
            skipLf = value == '\r';
            break;
        }
        if (value == 8 || value == 127) {
            if (count) {
                --count;
                hide = mode == InputMode::Shell && franca::mask(buffer, count);
                printFlash(kBackspace);
            }
            continue;
        }
        if (shortcut(value, mode, count == 0 && status == Status::Ok, buffer)) {
            count = 2;
            status = Status::Ok;
            break;
        }
        if ((value < kPrintableMin && value != '\t') || value >= kErasedByte ||
            (mode == InputMode::Process && value > kPrintableMax)) {
            if (status == Status::Ok) status = Status::InvalidByte;
            continue;
        }
        if (count + 1 >= capacity) {
            status = Status::BufferFull;
            continue;
        }
        const char byte = static_cast<char>(value);
        buffer[count++] = byte;
        const bool space = utility::isSpace(byte);
        if (space && mode == InputMode::Shell) hide = franca::mask(buffer, count);
        printChar(hide && !space ? '*' : byte);
    }
    newline();
    buffer[count] = 0;
    *length = count;
    return status;
}

}
}
