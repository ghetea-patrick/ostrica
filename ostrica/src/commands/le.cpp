#include "../commands.h"
#include "../view.h"

namespace ostrica {
namespace commands {

Status le(const Args& args) {
    return view::show(args.first, view::Extent::Preview);
}

}
}
