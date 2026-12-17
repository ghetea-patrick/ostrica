#include "../commands.h"
#include "../clock.h"
#include "../io.h"

namespace ostrica {
namespace commands {

Status ut(const Args&) {
    io::printUnsigned(system::uptime());
    io::newline();
    return Status::Ok;
}

}
}
