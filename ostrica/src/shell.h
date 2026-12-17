#pragma once

#include "errors.h"

namespace ostrica {
namespace shell {

void boot(bool restarted = false);
void run();
Status restart();
Status suspend();

}
}
