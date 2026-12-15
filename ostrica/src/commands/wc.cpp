#include "../commands.h"
#include "../io.h"
#include "../driver.h"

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
