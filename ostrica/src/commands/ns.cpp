#include "../commands.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status ns(const Args& args) {
    return memory::format(args.first);
}

}
}
