#include "../commands.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status sm(const Args& args) {
    return memory::setSalt(args.first);
}

}
}
