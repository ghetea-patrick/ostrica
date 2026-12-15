#include "../commands.h"
#include "../shell.h"

namespace ostrica {
namespace commands {

Status ns(const Args&) {
    return shell::format();
}

}
}
