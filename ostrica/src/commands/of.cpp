#include "../commands.h"
#include "../shell.h"

namespace ostrica {
namespace commands {

Status of(const Args&) {
    return shell::suspend();
}

}
}
