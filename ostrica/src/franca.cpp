#include "franca.h"
#include "commands.h"
#include "io.h"
#include "safe.h"
#include "utility.h"
#include <avr/pgmspace.h>

namespace ostrica {
namespace franca {

namespace {

using Handler = Status (*)(const Args&);

enum class Policy : u8 { Normal, Recovery, Text, Launch };

struct Command {
    char name[3];
    u8 minimum;
    u8 maximum;
    Policy policy;
    Handler handler;
};

const Command kCommands[] PROGMEM = {
    {"hl", 0, 1, Policy::Recovery, commands::hl},
    {"vr", 0, 0, Policy::Recovery, commands::vr},
    {"ut", 0, 0, Policy::Normal,   commands::ut},
    {"wc", 0, 0, Policy::Normal,   commands::wc},
    {"wd", 0, 0, Policy::Normal,   commands::wd},
    {"cd", 0, 1, Policy::Normal,   commands::cd},
    {"ls", 0, 1, Policy::Normal,   commands::ls},
    {"mk", 1, 1, Policy::Normal,   commands::mk},
    {"tc", 1, 1, Policy::Normal,   commands::tc},
    {"ed", 1, 2, Policy::Text,     commands::ed},
    {"ct", 1, 1, Policy::Normal,   commands::ct},
    {"le", 1, 1, Policy::Normal,   commands::le},
    {"mv", 2, 2, Policy::Normal,   commands::mv},
    {"cp", 2, 2, Policy::Normal,   commands::cp},
    {"rm", 1, 1, Policy::Normal,   commands::rm},
    {"ec", 0, 1, Policy::Text,     commands::ec},
    {"df", 0, 0, Policy::Recovery, commands::df},
    {"ds", 0, 0, Policy::Recovery, commands::ds},
    {"ns", 0, 0, Policy::Recovery, commands::ns},
    {"pg", 2, 2, Policy::Normal,   commands::pg},
    {"go", 1, 1, Policy::Launch,   commands::go},
    {"zn", 1, 1, Policy::Launch,   commands::zn},
    {"ps", 0, 0, Policy::Normal,   commands::ps},
    {"pi", 1, 1, Policy::Normal,   commands::pi},
    {"ex", 1, 1, Policy::Normal,   commands::ex},
    {"kl", 1, 1, Policy::Normal,   commands::kl},
    {"sg", 2, 2, Policy::Normal,   commands::sg},
    {"on", 0, 0, Policy::Recovery, commands::on},
    {"of", 0, 0, Policy::Recovery, commands::of}
};

constexpr u8 kCount = sizeof(kCommands) / sizeof(kCommands[0]);

Status parse(char* cursor, const Command& command, Args& args) {
    bool text = command.policy == Policy::Text;
    u8 count = 0;
    while (*cursor) {
        if (count == command.maximum) return Status::ExtraArgument;
        bool tail = text && count + 1 == command.maximum;
        const char* arg = tail ? cursor : utility::takeToken(cursor);
        if (count == 0) args.first = arg;
        else args.second = arg;
        ++count;
        if (tail) break;
    }
    return count < command.minimum ? Status::MissingArgument : Status::Ok;
}

}

u8 count() {
    return kCount;
}

u8 find(const char* name) {
    if (name && name[0] && name[1] && !name[2]) {
        for (u8 i = 0; i < kCount; ++i) {
            if (utility::equalsFlash(name, kCommands[i].name)) return i;
        }
    }
    return kCount;
}

bool available(u8 index) {
    if (index >= kCount) return false;
    return !safe::active() || pgm_read_byte(&kCommands[index].policy) == static_cast<u8>(Policy::Recovery);
}

void printName(u8 index) {
    if (index < kCount) io::printFlashLine(kCommands[index].name);
}

Status receipt(Status status, char operation, u8 name) {
    if (status == Status::Ok) io::emitName(operation, name);
    return status;
}

Turn dispatch(char* line) {
    char* cursor = utility::trim(line);
    const char* name = utility::takeToken(cursor);
    if (!name) return Turn::Schedule;
    u8 index = find(name);
    if (!available(index)) {
        errors::emit(index == kCount ? Status::UnknownCommand : Status::SafeMode);
        return Turn::Schedule;
    }
    Command command;
    memcpy_P(&command, &kCommands[index], sizeof(command));
    Args args = {};
    Status status = parse(cursor, command, args);
    if (status == Status::Ok) status = command.handler(args);
    errors::emit(status);
    if (status == Status::Ok && command.policy == Policy::Launch) return Turn::AlreadyRan;
    return Turn::Schedule;
}

}
}
