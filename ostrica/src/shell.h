#pragma once

#include "errors.h"

namespace ostrica {
namespace shell {

void boot(bool restarted = false);
void run();
Status format(const char* text);
Status restart();
Status suspend();

}
}
