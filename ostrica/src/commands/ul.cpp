#include "../commands.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status ul(const Args& args) {
    return memory::access(memory::Action::Use, args.first, args.second);
}

}
}
