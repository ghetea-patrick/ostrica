#include "../commands.h"
#include "../jobs.h"

namespace ostrica {
namespace commands {

Status ex(const Args& args) {
    return jobs::signal(args.first, kernel::Signal::Term);
}

}
}
