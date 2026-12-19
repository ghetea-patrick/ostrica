#include "../commands.h"
#include "../io.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status wd(const Args&) {
    io::printChar(static_cast<char>(paths::current()));
    io::newline();
    return Status::Ok;
}

}
}
