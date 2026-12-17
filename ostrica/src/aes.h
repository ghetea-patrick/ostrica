#pragma once

#include "config.h"

namespace ostrica {
namespace aes {

constexpr u8 kSize = 16;

struct Block {
    u8 bytes[kSize];
};

void erase(void* memory, u16 length);
void combine(Block& target, const Block& mask);
void encrypt(Block& data, const Block& key);
void decrypt(Block& data, const Block& key);

}
}
