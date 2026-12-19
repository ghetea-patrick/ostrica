#include "franca.h"
#include "commands.h"
#include "io.h"
#include "safe.h"
#include "utility.h"
#include <avr/pgmspace.h>

namespace ostrica {
namespace franca {

namespace {

enum class Id : u8 {
    Hl, Vr, Ut, Wc, Wd, Cd, Ls, Mk, Tc, Ed,
    Ct, Le, Mv, Cp, Rm, Ec, Df, Ds, Ns, Pg,
    Go, Zn, Ps, Pi, Ex, Kl, Sg, On, Of, Pw,
    Ul, Jb, Ok, Sm, Count
};

enum class Policy : u8 { Normal, Recovery, Secret, Text, Launch };

struct Command {
    char name[3];
    u8 minimum;
    u8 maximum;
    Policy policy;
    Id id;
};

const Command kCommands[] PROGMEM = {
    {"hl", 0, 1, Policy::Recovery, Id::Hl},
    {"vr", 0, 0, Policy::Recovery, Id::Vr},
    {"ut", 0, 0, Policy::Normal,   Id::Ut},
    {"wc", 0, 0, Policy::Normal,   Id::Wc},
    {"wd", 0, 0, Policy::Normal,   Id::Wd},
    {"cd", 0, 1, Policy::Normal,   Id::Cd},
    {"ls", 0, 1, Policy::Normal,   Id::Ls},
    {"mk", 1, 1, Policy::Normal,   Id::Mk},
    {"tc", 1, 1, Policy::Normal,   Id::Tc},
    {"ed", 1, 2, Policy::Text,     Id::Ed},
    {"ct", 1, 1, Policy::Normal,   Id::Ct},
    {"le", 1, 1, Policy::Normal,   Id::Le},
    {"mv", 2, 2, Policy::Normal,   Id::Mv},
    {"cp", 2, 2, Policy::Normal,   Id::Cp},
    {"rm", 1, 1, Policy::Normal,   Id::Rm},
    {"ec", 0, 1, Policy::Text,     Id::Ec},
    {"df", 0, 0, Policy::Recovery, Id::Df},
    {"ds", 0, 2, Policy::Secret,   Id::Ds},
    {"ns", 0, 1, Policy::Recovery, Id::Ns},
    {"pg", 2, 2, Policy::Normal,   Id::Pg},
    {"go", 1, 1, Policy::Launch,   Id::Go},
    {"zn", 1, 1, Policy::Launch,   Id::Zn},
    {"ps", 0, 0, Policy::Normal,   Id::Ps},
    {"pi", 1, 1, Policy::Normal,   Id::Pi},
    {"ex", 1, 1, Policy::Normal,   Id::Ex},
    {"kl", 1, 1, Policy::Normal,   Id::Kl},
    {"sg", 2, 2, Policy::Normal,   Id::Sg},
    {"on", 0, 0, Policy::Recovery, Id::On},
    {"of", 0, 0, Policy::Recovery, Id::Of},
    {"pw", 1, 1, Policy::Secret,   Id::Pw},
    {"ul", 1, 2, Policy::Secret,   Id::Ul},
    {"jb", 1, 2, Policy::Secret,   Id::Jb},
    {"ok", 1, 1, Policy::Recovery, Id::Ok},
    {"sm", 0, 1, Policy::Recovery, Id::Sm}
};

constexpr u8 kCount = sizeof(kCommands) / sizeof(kCommands[0]);

static_assert(kCount == static_cast<u8>(Id::Count), "command table");

Status invoke(Id id, const Args& args) {
    switch (id) {
        case Id::Hl: return commands::hl(args);
        case Id::Vr: return commands::vr(args);
        case Id::Ut: return commands::ut(args);
        case Id::Wc: return commands::wc(args);
        case Id::Wd: return commands::wd(args);
        case Id::Cd: return commands::cd(args);
        case Id::Ls: return commands::ls(args);
        case Id::Mk: return commands::mk(args);
        case Id::Tc: return commands::tc(args);
        case Id::Ed: return commands::ed(args);
        case Id::Ct: return commands::ct(args);
        case Id::Le: return commands::le(args);
        case Id::Mv: return commands::mv(args);
        case Id::Cp: return commands::cp(args);
        case Id::Rm: return commands::rm(args);
        case Id::Ec: return commands::ec(args);
        case Id::Df: return commands::df(args);
        case Id::Ds: return commands::ds(args);
        case Id::Ns: return commands::ns(args);
        case Id::Pg: return commands::pg(args);
        case Id::Go: return commands::go(args);
        case Id::Zn: return commands::zn(args);
        case Id::Ps: return commands::ps(args);
        case Id::Pi: return commands::pi(args);
        case Id::Ex: return commands::ex(args);
        case Id::Kl: return commands::kl(args);
        case Id::Sg: return commands::sg(args);
        case Id::On: return commands::on(args);
        case Id::Of: return commands::of(args);
        case Id::Pw: return commands::pw(args);
        case Id::Ul: return commands::ul(args);
        case Id::Jb: return commands::jb(args);
        case Id::Ok: return commands::ok(args);
        case Id::Sm: return commands::sm(args);
        case Id::Count: break;
    }
    return Status::UnknownCommand;
}

Status parse(char* cursor, const Command& command, Args& args) {
    bool text = command.policy == Policy::Text;
    u8 count = 0;
    if (command.minimum > command.maximum || command.maximum > 2) return Status::InvalidArgument;
    while (cursor && *cursor && count <= command.maximum) {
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
    Policy policy = static_cast<Policy>(pgm_read_byte(&kCommands[index].policy));
    return !safe::active() || policy == Policy::Recovery || policy == Policy::Secret;
}

bool mask(const char* line, u16 length) {
    if (!line || length < 3 || length >= config::kInputCapacity) return false;
    u16 i = 0;
    while (i < length && utility::isSpace(line[i])) ++i;
    if (i + 2 >= length || !utility::isSpace(line[i + 2])) return false;
    const char name[] = {line[i], line[i + 1], 0};
    i += 2;
    while (i < length && utility::isSpace(line[i])) ++i;
    while (i < length && !utility::isSpace(line[i])) ++i;
    if (i != length) return false;
    u8 index = find(name);
    return index < kCount && pgm_read_byte(&kCommands[index].policy) == static_cast<u8>(Policy::Secret);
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
    if (status == Status::Ok) status = invoke(command.id, args);
    errors::emit(status);
    if (status == Status::Ok && command.policy == Policy::Launch) return Turn::AlreadyRan;
    return Turn::Schedule;
}

}
}
