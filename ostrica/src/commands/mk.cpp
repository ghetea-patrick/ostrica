#include "../commands.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status mk(const Args& args) {
    u8 directory;
    if (!paths::directory(args.first, directory)) return Status::InvalidArgument;
    return franca::receipt(storage::makeDirectory(directory), '+', directory);
}

}
}
