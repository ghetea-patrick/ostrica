#include "../commands.h"
#include "../jobs.h"
#include "../io.h"

namespace ostrica {
namespace commands {

using namespace config;

Status pi(const Args& args) {
    u16 processId;
    if (!jobs::parsePid(args.first, &processId)) return Status::InvalidArgument;
    const kernel::Process* process = kernel::findProcess(processId);
    if (!process) return Status::ProcessNotFound;
    io::printChar('#');
    io::printUnsigned(process->processId);
    io::printChar(' ');
    io::printUnsigned(process->programCounter);
    io::printChar('/');
    io::printUnsigned(process->binaryLength / kInstructionBytes);
    io::printChar(' ');
    io::printUnsigned(process->totalTickCount);
    io::printChar(' ');
    io::printSigned(static_cast<s16>(process->exitCode));
    io::newline();
    return Status::Ok;
}

}
}
