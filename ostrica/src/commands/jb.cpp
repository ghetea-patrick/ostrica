#include "../commands.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status jb(const Args& args) {
    return memory::access(memory::Action::Decrypt, args.first, args.second);
}

}
}
