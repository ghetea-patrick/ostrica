#pragma once

#include "aes.h"
#include "errors.h"

namespace ostrica {
namespace scramble {

constexpr u8 kPasswordLength = 8;
constexpr u16 kIterations = 1024;
constexpr u8 kBlocks = config::kEepromSize / aes::kSize;

constexpr bool validDigits(u8 first, u8 second) {
    return first <= 9 && second <= 9 && (first || second);
}

struct Salt {
    u8 first;
    u8 second;
};

constexpr Salt kDefaultSalt = {4, 2};

struct Key {
    aes::Block data;
    aes::Block tweak;
};

enum class Direction : u8 { Lock, Unlock };

Status parseSalt(const char* text, Salt& salt);
Status derive(const char* password, Salt salt, Key& key);
bool transform(aes::Block& block, u8 number, const Key& key, Direction direction);

}
}
