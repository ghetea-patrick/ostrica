#include "../commands.h"
#include "../shell.h"

namespace ostrica {
namespace commands {

Status on(const Args&) {
    return shell::restart();
}

}
}
