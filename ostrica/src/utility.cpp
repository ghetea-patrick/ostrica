#include "utility.h"
#include <stdlib.h>
#include <string.h>

namespace ostrica {
namespace utility {

using namespace config;

void wipe(void* memory, u16 length) {
    volatile u8* bytes = static_cast<volatile u8*>(memory);
    if (!bytes) return;
    for (u16 i = 0; i < length; ++i) bytes[i] = 0;
}

bool isLowerLetter(int value) {
    return value >= 'a' && value <= 'z';
}

bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

bool isUpperLetter(int value) {
    return value >= 'A' && value <= 'Z';
}

bool isDirectoryChar(int value) {
    return value == '~' || isUpperLetter(value);
}

bool isSpace(char value) {
    return value == ' ' || value == '\t';
}

bool isTextByte(u8 value) {
    return value == '\n' || value == '\r' || value == '\t' ||
           (value >= kPrintableMin && value != 127 && value != kErasedByte);
}

char* trim(char* text) {
    if (!text) return nullptr;
    while (isSpace(*text)) ++text;
    size_t length = strlen(text);
    while (length && isSpace(text[length - 1])) text[--length] = 0;
    return text;
}

char* takeToken(char*& cursor) {
    if (!cursor) return nullptr;
    while (isSpace(*cursor)) ++cursor;
    if (!*cursor) return nullptr;
    char* token = cursor;
    while (*cursor && !isSpace(*cursor)) ++cursor;
    if (*cursor) *cursor++ = 0;
    while (isSpace(*cursor)) ++cursor;
    return token;
}

bool equalsFlash(const char* text, PGM_P flashText) {
    if (!text || !flashText) return false;
    while (*text) {
        if (static_cast<u8>(*text++) != pgm_read_byte(flashText++)) return false;
    }
    return pgm_read_byte(flashText) == 0;
}

bool parseUnsigned(const char* text, u32 maximum, u32* value) {
    if (!text || !*text || !value) return false;
    u32 result = 0;
    for (; *text; ++text) {
        if (!isDigit(*text)) return false;
        u8 digit = static_cast<u8>(*text - '0');
        if (digit > maximum || result > (maximum - digit) / 10U) return false;
        result = result * 10U + digit;
    }
    *value = result;
    return true;
}

bool parseImmediate(const char* text, s32* value) {
    if (!text || !*text || !value) return false;
    char* end = nullptr;
    long parsed = strtol(text, &end, 0);
    if (end == text || *end || parsed < kMinImmediate || parsed > kMaxImmediate) return false;
    *value = static_cast<s32>(parsed);
    return true;
}

s32 signedWord(u16 value) {
    return value <= 0x7FFFU ? static_cast<s32>(value) : static_cast<s32>(value) - 65536L;
}

u8 directoryIndex(u8 directory) {
    return directory == '~' ? kDirectoryCount - 1 : static_cast<u8>(directory - 'A');
}

u8 countBits(u32 value) {
    u8 count = 0;
    while (value) {
        value &= value - 1U;
        ++count;
    }
    return count;
}

}
}
