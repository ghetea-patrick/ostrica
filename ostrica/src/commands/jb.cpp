#include "../commands.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status jb(const Args& args) {
    return memory::access(memory::Action::Unlock, args.first, args.second);
}

}
}
