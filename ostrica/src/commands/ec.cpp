#include "../commands.h"
#include "../io.h"

namespace ostrica {
namespace commands {

Status ec(const Args& args) {
    io::printLine(args.first);
    return Status::Ok;
}

}
}
