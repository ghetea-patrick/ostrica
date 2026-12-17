#pragma once

#include "errors.h"

namespace ostrica {
namespace memory {

enum class Action : u8 { Use, Unlock, Inspect };

Status lock(const char* password);
Status access(Action action, const char* password, const char* salt);
Status openPlain(const char* salt);
Status setSalt(const char* salt);

}
}
