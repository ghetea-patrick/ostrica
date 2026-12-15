#include "../commands.h"
#include "../io.h"

namespace ostrica {
namespace commands {

Status hl(const Args& args) {
    u8 target = franca::find(args.first);
    if (args.first && target == franca::count()) return Status::UnknownCommand;
    if (args.first && !franca::available(target)) return Status::SafeMode;
    io::separator();
    u8 number = 0;
    for (u8 i = 0; i < franca::count(); ++i) {
        if (!franca::available(i)) continue;
        ++number;
        if (args.first && target != i) continue;
        io::numberedPrefix(number);
        franca::printName(i);
    }
    io::separator();
    return Status::Ok;
}

}
}
