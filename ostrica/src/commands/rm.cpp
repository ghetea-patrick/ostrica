#include "../commands.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status rm(const Args& args) {
    u8 name = 0;
    Status status = paths::remove(args.first, name);
    return franca::receipt(status, '-', name);
}

}
}
