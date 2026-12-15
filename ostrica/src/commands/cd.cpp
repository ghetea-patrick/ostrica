#include "../commands.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status cd(const Args& args) {
    return paths::change(args.first);
}

}
}
