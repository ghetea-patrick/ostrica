#include "../commands.h"
#include "../jobs.h"

namespace ostrica {
namespace commands {

Status kl(const Args& args) {
    return jobs::signal(args.first, kernel::Signal::Kill);
}

}
}
