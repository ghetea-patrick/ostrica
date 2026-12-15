#include "../commands.h"
#include "../io.h"
#include "../clock.h"

namespace ostrica {
namespace commands {

Status ut(const Args&) {
    io::printUnsigned(system::uptime());
    io::newline();
    return Status::Ok;
}

}
}
