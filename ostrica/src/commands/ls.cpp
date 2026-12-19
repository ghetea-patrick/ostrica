#include "../commands.h"
#include "../io.h"
#include "../paths.h"

namespace ostrica {
namespace commands {

Status ls(const Args& args) {
    u8 directory = paths::current();
    if (args.first) {
        Status status = paths::lookup(args.first, directory);
        if (status != Status::Ok) return status;
    }
    bool root = directory == paths::kRoot;
    u32 mask = root ? storage::directoryMask() : storage::fileMask(directory);
    if (!mask) return Status::Empty;
    if (root) io::printChar('~');
    bool space = root;
    for (u8 i = 0; i < config::kFileNamesPerDirectory; ++i) {
        if (!(mask & (1UL << i))) continue;
        if (space) io::printChar(' ');
        io::printChar(static_cast<char>((root ? 'A' : 'a') + i));
        space = true;
    }
    io::newline();
    return Status::Ok;
}

}
}
