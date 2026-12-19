#pragma once

#include "aes.h"
#include "salt.h"
#include "errors.h"

namespace ostrica {
namespace scramble {

constexpr u8 kPasswordLength = 8;
constexpr u16 kIterations = 1024;
constexpr u8 kBlocks = config::kEepromSize / aes::kSize;

struct Key {
    aes::Block data;
    aes::Block tweak;
};

enum class Direction : u8 { Lock, Unlock };

Status derive(const char* password, Salt salt, Key& key);
bool transform(aes::Block& block, u8 number, const Key& key, Direction direction);

}
}
