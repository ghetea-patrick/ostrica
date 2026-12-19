#pragma once

#include "errors.h"

namespace ostrica {
namespace assembler {

Status assemble(const u8* source, u16 sourceLength, u8* output, u16 capacity,
                u16* outputLength, u16* errorLine);

}
}
