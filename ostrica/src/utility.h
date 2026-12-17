#pragma once

#include "config.h"
#include <avr/pgmspace.h>

namespace ostrica {
namespace utility {

void wipe(void* memory, u16 length);
bool isLowerLetter(int value);
bool isDigit(char c);
bool isUpperLetter(int value);
bool isDirectoryChar(int value);
bool isSpace(char value);
bool isTextByte(u8 value);
char* trim(char* text);
char* takeToken(char*& cursor);
bool equalsFlash(const char* text, PGM_P flashText);
bool parseUnsigned(const char* text, u32 maximum, u32* value);
bool parseImmediate(const char* text, s32* value);
s32 signedWord(u16 value);
u8 directoryIndex(u8 directory);
u8 countBits(u32 value);

}
}
