#pragma once

#include "errors.h"

namespace ostrica {
namespace memory {

enum class Action : u8 { Use, Decrypt, Inspect };

Status format(const char* salt);
Status lock(const char* password);
Status access(Action action, const char* password, const char* salt);
Status openPlain(const char* salt);
Status setSalt(const char* salt);

}
}
