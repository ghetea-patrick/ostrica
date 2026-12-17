#pragma once

#include "config.h"

namespace ostrica {

struct Salt {
    u8 first;
    u8 second;

    constexpr bool valid() const {
        return first <= 9 && second <= 9 && (first || second);
    }

    constexpr bool operator==(Salt other) const {
        return first == other.first && second == other.second;
    }
};

constexpr Salt kDefaultSalt = {4, 2};
static_assert(kDefaultSalt.valid(), "valid default salt");

}
