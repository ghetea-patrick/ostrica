#include "../commands.h"
#include "../editor.h"
#include "../paths.h"
#include <string.h>

namespace ostrica {
namespace commands {

Status ed(const Args& args) {
    storage::Path path;
    Status status = paths::resolve(args.first, path);
    if (status != Status::Ok) return status;
    if (!args.second) return editor::edit(path);

    const char* text = args.second;
    u16 length = static_cast<u16>(strlen(text));
    if (text[0] == '"') {
        if (length < 2 || text[length - 1] != '"') return Status::InvalidArgument;
        ++text;
        length -= 2;
    }
    status = storage::writeFile(path, reinterpret_cast<const u8*>(text), length);
    return franca::receipt(status, '+', path.name);
}

}
}
