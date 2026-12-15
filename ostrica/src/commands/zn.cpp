#include "../commands.h"
#include "../jobs.h"

namespace ostrica {
namespace commands {

Status zn(const Args& args) {
    return jobs::launch(args.first, kernel::Mode::Zen);
}

}
}
