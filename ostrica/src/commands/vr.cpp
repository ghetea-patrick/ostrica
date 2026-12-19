#include "../commands.h"
#include "../io.h"

namespace ostrica {
namespace commands {

Status vr(const Args&) {
    io::printFlashLine(PSTR("2.0.0"));
    return Status::Ok;
}

}
}
