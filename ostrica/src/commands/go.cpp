#include "../commands.h"
#include "../jobs.h"

namespace ostrica {
namespace commands {

Status go(const Args& args) {
    return jobs::launch(args.first, kernel::Mode::Quantum);
}

}
}
