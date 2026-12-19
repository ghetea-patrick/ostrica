#include "../commands.h"
#include "../memory.h"
#include "../view.h"

namespace ostrica {
namespace commands {

Status ds(const Args& args) {
    if (args.first) return memory::access(memory::Action::Inspect, args.first, args.second);
    return view::disk();
}

}
}
