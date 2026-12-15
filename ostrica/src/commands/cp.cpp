#include "../commands.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status cp(const Args& args) {
    u8 name = 0;
    Status status = paths::transfer(args.first, args.second, storage::Transfer::Copy, name);
    return franca::receipt(status, '=', name);
}

}
}
