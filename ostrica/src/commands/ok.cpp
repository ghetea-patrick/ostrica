#include "../commands.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status ok(const Args& args) {
    return memory::openPlain(args.first);
}

}
}
