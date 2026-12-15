#pragma once

#include "errors.h"

namespace ostrica {
namespace console {

void closeOutput();
void writeOutput(u16 pid, u8 value);
VmExit readInput(u16 pid, u8& result);

}
}
