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

Status changePower(Power next) {
    if (!driver::checkpoint()) return Status::IoError;
    if (driver::lmoActive()) safe::enter();
    power = next;
    return next == Power::Off ? Status::Off : Status::Ok;
}

void wake(char* line) {
    char* text = utility::trim(line);
    if (!*text) return;
    errors::emit(utility::equalsFlash(text, PSTR("on")) ? restart() : Status::OnRequired);
}

void submit(char (&line)[kInputCapacity]) {
    const bool recovering = safe::active();
    const franca::Turn turn = franca::dispatch(line);
    utility::wipe(line, sizeof(line));
    if (safe::active()) {
        if (!recovering) safe::enter();
        return;
    }
    paths::refresh();
    if (power == Power::Running && turn == franca::Turn::Schedule) kernel::runQuantum();
    warn();
}

}

Status restart() {
    return changePower(Power::Restart);
}

Status suspend() {
    return changePower(Power::Off);
}

void boot(bool restarted) {
    system::clockInit();
    utility::wipe(workspace, sizeof(workspace));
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
    if (status == Status::Ok && power == Power::Running) {
        submit(line);
    } else {
        if (status == Status::Ok) wake(line);
        else errors::emit(status);
        utility::wipe(line, sizeof(line));
    }
    system::updateClock();
}

}
}
