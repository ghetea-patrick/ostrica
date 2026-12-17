#include "shell.h"
#include "clock.h"
#include "driver.h"
#include "franca.h"
#include "io.h"
#include "kernel.h"
#include "paths.h"
#include "safe.h"
#include "storage.h"
#include "utility.h"
#include "workspace.h"

namespace ostrica {
namespace shell {

using namespace config;

namespace {

enum class Power : u8 { Running, Off, Restart };
Power power = Power::Running;

void prompt() {
    if (safe::active()) safe::prompt();
    else {
        io::printChar(static_cast<char>(paths::current()));
        io::printChar('$');
    }
    io::printChar(' ');
    io::flush();
}

void warn() {
    if (driver::takeWearWarning()) errors::emit(Status::WearWarning);
}

void submit(char* line) {
    if (power == Power::Off) {
        char* text = utility::trim(line);
        if (!*text) return;
        errors::emit(utility::equalsFlash(text, PSTR("on")) ? restart() : Status::OnRequired);
        return;
    }
    bool recovering = safe::active();
    franca::Turn turn = franca::dispatch(line);
    if (safe::active()) {
        if (!recovering) safe::enter();
        return;
    }
    paths::refresh();
    if (power == Power::Running && turn == franca::Turn::Schedule) kernel::runQuantum();
    warn();
}

}

Status format(const char* text) {
    scramble::Salt salt;
    Status status = scramble::parseSalt(text, salt);
    if (status != Status::Ok) return status;
    kernel::init();
    aes::erase(workspace, sizeof(workspace));
    if (!storage::format(salt)) {
        safe::enter();
        return Status::IoError;
    }
    system::clockInit();
    paths::reset();
    return Status::Ready;
}

Status restart() {
    if (!driver::checkpoint()) return Status::IoError;
    if (driver::locked()) safe::enter();
    power = Power::Restart;
    return Status::Ok;
}

Status suspend() {
    if (!driver::checkpoint()) return Status::IoError;
    if (driver::locked()) safe::enter();
    power = Power::Off;
    return Status::Off;
}

void boot(bool restarted) {
    system::clockInit();
    aes::erase(workspace, sizeof(workspace));
    kernel::init();
    paths::reset();
    power = Power::Running;
    if (!storage::init()) {
        safe::enter();
        return;
    }
    if (restarted) errors::emit(Status::Ready);
    warn();
}

void run() {
    system::updateClock();
    if (power == Power::Restart) boot(true);
    prompt();
    char line[kInputCapacity];
    u16 length = 0;
    Status status = io::readLine(line, sizeof(line), &length);
    system::updateClock();
    if (status == Status::Ok) submit(line);
    else errors::emit(status);
    aes::erase(line, sizeof(line));
    system::updateClock();
}

}
}
