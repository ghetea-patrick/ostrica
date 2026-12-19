#pragma once

#include "kernel.h"

namespace ostrica {
namespace jobs {

Status launch(const char* path, kernel::Mode mode);
bool parsePid(const char* text, u16* processId);
Status signal(const char* pid, kernel::Signal signal);

}
}
