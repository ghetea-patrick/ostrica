#include "../commands.h"
#include "../view.h"

namespace ostrica {
namespace commands {

Status ds(const Args&) {
    return view::disk();
}

}
}
