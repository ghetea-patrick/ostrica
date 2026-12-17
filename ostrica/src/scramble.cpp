#include "scramble.h"
#include "utility.h"
#include <avr/pgmspace.h>

namespace ostrica {
namespace scramble {

namespace {

using aes::Block;

static_assert(config::kEepromSize == 64 * aes::kSize, "64 complete XTS data units");
static_assert(kPasswordLength == 8 && kIterations >= 1, "password format");
const char kDomain[] PROGMEM = "Ostrica2.0";
static_assert(sizeof(kDomain) - 1 + 2 + 4 == aes::kSize, "one complete PBKDF2 input block");

bool digit(char c) {
    return c >= '0' && c <= '9';
}

Status validate(const char* password) {
    if (!password) return Status::MissingArgument;
    bool letters = false;
    bool numbers = false;
    for (u8 i = 0; i < kPasswordLength; ++i) {
        char c = password[i];
        if (!c) return Status::PasswordLength;
        if (digit(c)) numbers = true;
        else if (utility::isLowerLetter(c) || utility::isUpperLetter(c)) letters = true;
        else return Status::PasswordCharacter;
    }
    if (password[kPasswordLength]) return Status::PasswordLength;
    return letters && numbers ? Status::Ok : Status::PasswordMix;
}

void doubleCmacSubkey(Block& block) {
    u8 carry = 0;
    for (u8 i = aes::kSize; i > 0; --i) {
        u8 byte = block.bytes[i - 1];
        block.bytes[i - 1] = static_cast<u8>((byte << 1) | carry);
        carry = byte >> 7;
    }
    if (carry) block.bytes[aes::kSize - 1] ^= 0x87;
}

void passwordKey(const char* password, Block& key) {
    const Block zero = {};
    key = zero;
    aes::encrypt(key, zero);
    doubleCmacSubkey(key);
    doubleCmacSubkey(key);
    for (u8 i = 0; i < kPasswordLength; ++i) key.bytes[i] ^= static_cast<u8>(password[i]);
    key.bytes[kPasswordLength] ^= 0x80;
    aes::encrypt(key, zero);
}

void pbkdfBlock(const Block& prfKey, const Block& subkey, Salt salt, u8 index, Block& result) {
    Block u = {};
    for (u8 i = 0; i < sizeof(kDomain) - 1; ++i) u.bytes[i] = pgm_read_byte(kDomain + i);
    u.bytes[sizeof(kDomain) - 1] = salt.first;
    u.bytes[sizeof(kDomain)] = salt.second;
    u.bytes[aes::kSize - 1] = index;
    result = Block{};
    for (u16 round = 0; round < kIterations; ++round) {
        aes::combine(u, subkey);
        aes::encrypt(u, prfKey);
        aes::combine(result, u);
    }
    aes::erase(&u, sizeof(u));
}

}

Status parseSalt(const char* text, Salt& salt) {
    salt = kDefaultSalt;
    if (!text) return Status::Ok;
    if (!digit(text[0]) || !digit(text[1]) || text[2]) return Status::SaltSyntax;
    salt = {static_cast<u8>(text[0] - '0'), static_cast<u8>(text[1] - '0')};
    return validDigits(salt.first, salt.second) ? Status::Ok : Status::SaltZero;
}

Status derive(const char* password, Salt salt, Key& key) {
    aes::erase(&key, sizeof(key));
    Status status = validate(password);
    if (status != Status::Ok) return status;
    Block prfKey;
    passwordKey(password, prfKey);
    Block subkey = {};
    aes::encrypt(subkey, prfKey);
    doubleCmacSubkey(subkey);
    pbkdfBlock(prfKey, subkey, salt, 1, key.data);
    pbkdfBlock(prfKey, subkey, salt, 2, key.tweak);
    aes::erase(&prfKey, sizeof(prfKey));
    aes::erase(&subkey, sizeof(subkey));
    return Status::Ok;
}

bool transform(aes::Block& block, u8 number, const Key& key, Direction direction) {
    if (number >= kBlocks) return false;
    if (direction != Direction::Lock && direction != Direction::Unlock) return false;
    Block tweak = {};
    tweak.bytes[0] = number;
    aes::encrypt(tweak, key.tweak);
    aes::combine(block, tweak);
    if (direction == Direction::Lock) aes::encrypt(block, key.data);
    else aes::decrypt(block, key.data);
    aes::combine(block, tweak);
    aes::erase(&tweak, sizeof(tweak));
    return true;
}

}
}
