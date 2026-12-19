#pragma once

#include "scramble.h"
#include "storage.h"

namespace ostrica {
namespace view {

enum class Extent : u8 { Full, Preview };
Status show(const char* path, Extent extent);
Status disk(const scramble::Key* key = nullptr);

}
}
