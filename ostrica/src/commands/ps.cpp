#include "../commands.h"
#include "../io.h"
#include "../kernel.h"

namespace ostrica {
namespace commands {

using namespace config;

namespace {

char processStateChar(kernel::ProcessState state) {
    switch (state) {
        case kernel::ProcessState::Runnable: return 'R';
        case kernel::ProcessState::Stopped: return 'T';
        case kernel::ProcessState::Dead: return 'D';
        default: return '-';
    }
}

}

Status ps(const Args&) {
    io::separator();
    bool found = false;
    for (u8 index = 0; index < kProcessCount; ++index) {
        const kernel::Process* process = kernel::slot(index);
        if (!process || process->state == kernel::ProcessState::Unallocated) continue;
        io::printChar('#');
        io::printUnsigned(process->processId);
        io::printFlash(io::kColumnSeparator);
        io::printChar(processStateChar(process->state));
        io::printFlash(io::kColumnSeparator);
        io::printChar('*');
        io::printUnsigned(process->programCounter);
        io::printFlash(io::kColumnSeparator);
        io::printUnsigned(process->totalTickCount);
        io::newline();
        found = true;
    }
    if (!found) errors::emit(Status::Empty);
    io::separator();
    return Status::Ok;
}

}
}
