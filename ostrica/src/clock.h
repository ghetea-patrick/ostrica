#pragma once

#include "errors.h"

namespace ostrica {
namespace system {

void clockInit();
void updateClock();
u32 uptime();
[[noreturn]] void kernelPanic(Status status);

}
}
