#include "utility.h"
#include <stdlib.h>
#include <string.h>

namespace ostrica {
namespace utility {

using namespace config;

bool isLowerLetter(char value) {
    return value >= 'a' && value <= 'z';
}

bool isUpperLetter(char value) {
    return value >= 'A' && value <= 'Z';
}

bool isDirectoryChar(char value) {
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
        if (*text < '0' || *text > '9') return false;
        u8 digit = static_cast<u8>(*text - '0');
        if (digit > maximum || result > (maximum - digit) / 10UL) return false;
        result = result * 10UL + digit;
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
        value &= value - 1UL;
        ++count;
    }
    return count;
}

}
}
