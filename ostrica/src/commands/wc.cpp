#include "../commands.h"
#include "../driver.h"
#include "../io.h"

namespace ostrica {
namespace commands {

Status wc(const Args&) {
    io::printChar('~');
    io::printUnsigned(driver::reportedWrites());
    io::newline();
    return Status::Ok;
}

}
}
