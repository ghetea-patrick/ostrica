#pragma once

#include "errors.h"
#include <avr/pgmspace.h>

namespace ostrica {
namespace io {

enum class InputMode : u8 { Shell, Editor, Process };

extern const char kColumnSeparator[] PROGMEM;
extern const char kSeparator[] PROGMEM;
extern const char kFileDelimiter[] PROGMEM;

void print(const char* text);
void printFlash(PGM_P text);
void printChar(char value);
void newline();
void printLine(const char* text);
void printFlashLine(PGM_P text);
void flush();
void printUnsigned(u32 value);
void printSigned(s32 value);
void printHex(u32 value, u8 digits);
void separator();
void fileDelimiter();
void processPrefix(u16 pid, PGM_P marker);
void numberedPrefix(u16 number);
void emitName(char operation, u8 name);
Status readLine(char* buffer, u16 capacity, u16* length, InputMode mode = InputMode::Shell);

}
}
