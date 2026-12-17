#include "../commands.h"
#include "../view.h"
#include "../memory.h"

namespace ostrica {
namespace commands {

Status ds(const Args& args) {
    if (args.first) return memory::access(memory::Action::Inspect, args.first, args.second);
    return view::disk();
}

}
}
