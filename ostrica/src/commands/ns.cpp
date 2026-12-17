#include "../commands.h"
#include "../shell.h"

namespace ostrica {
namespace commands {

Status ns(const Args& args) {
    return shell::format(args.first);
}

}
}
