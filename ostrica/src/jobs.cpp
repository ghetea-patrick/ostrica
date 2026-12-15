#include "jobs.h"
#include "io.h"
#include "paths.h"
#include "utility.h"

namespace ostrica {
namespace jobs {

bool parsePid(const char* text, u16* processId) {
    u32 value = 0;
    if (!processId || !utility::parseUnsigned(text, 0xFFFFUL, &value) || !value) return false;
    *processId = static_cast<u16>(value);
    return true;
}

Status signal(const char* pid, kernel::Signal signal) {
    u16 id;
    if (!parsePid(pid, &id)) return Status::InvalidArgument;
    return kernel::setSignal(id, signal);
}

Status launch(const char* path, kernel::Mode mode) {
    storage::FileEntry file;
    Status status = paths::open(path, file);
    if (status != Status::Ok) return status;
    bool text;
    status = storage::classify(file, text);
    if (status != Status::Ok) return status;
    if (text) return Status::InvalidBinary;
    u16 pid;
    status = kernel::startProcess(file, &pid);
    if (status != Status::Ok) return status;
    io::printChar('#');
    io::printUnsigned(pid);
    io::newline();
    kernel::runLaunched(pid, mode);
    return Status::Ok;
}

}
}
