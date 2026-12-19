#include "../commands.h"
#include "../jobs.h"
#include "../utility.h"

namespace ostrica {
namespace commands {

Status sg(const Args& args) {
    u32 value;
    if (!utility::parseUnsigned(args.first, 255, &value)) return Status::InvalidSignal;
    kernel::Signal signal = static_cast<kernel::Signal>(value);
    if (!kernel::validSignal(signal)) return Status::InvalidSignal;
    return jobs::signal(args.second, signal);
}

}
}
