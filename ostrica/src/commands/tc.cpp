#include "../commands.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status tc(const Args& args) {
    storage::Path path;
    Status status = paths::resolve(args.first, path);
    if (status != Status::Ok) return status;
    return franca::receipt(storage::createFile(path), '+', path.name);
}

}
}
