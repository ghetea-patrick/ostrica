#include "../commands.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status pw(const Args& args) {
    return memory::lock(args.first);
}

}
}
