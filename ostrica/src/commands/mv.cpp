#include "../commands.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status mv(const Args& args) {
    u8 name = 0;
    Status status = paths::transfer(args.first, args.second, storage::Transfer::Move, name);
    return franca::receipt(status, '>', name);
}

}
}
