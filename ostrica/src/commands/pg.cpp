#include "../commands.h"
#include "../assembler.h"
#include "../io.h"
#include "../pages.h"
#include "../paths.h"
#include "../utility.h"
#include "../workspace.h"

namespace ostrica {
namespace commands {

using namespace config;

namespace {

void printAssemblyError(Status status, const storage::FileEntry& source, u16 errorLine) {
    errors::emit(status);
    io::numberedPrefix(errorLine);
    u16 row = 0;
    for (u16 index = 0; index < source.length; ++index) {
        u8 value = 0;
        if (!pages::readFileByte(source, index, &value)) break;
        if (value == '\n') {
            if (row == errorLine) break;
            ++row;
        } else if (row == errorLine && value != '\r') {
            io::printChar(utility::isTextByte(value) ? static_cast<char>(value) : '?');
        }
    }
    io::newline();
    io::printFlashLine(PSTR("^^^^^^^^^^^^^^^^^^^^^^^^"));
}

}

Status pg(const Args& args) {
    storage::FileEntry source;
    Status status = paths::open(args.first, source);
    if (status != Status::Ok) return status;
    storage::Path destination;
    status = paths::resolve(args.second, destination);
    if (status != Status::Ok) return status;

    u16 length = 0;
    if (!pages::readFile(source, workspace, kMaxFileBytes, &length)) return Status::IoError;
    u16 binaryLength = 0, errorLine = 0;
    status = assembler::assemble(workspace, length, workspace, kMaxFileBytes, &binaryLength, &errorLine);
    if (status != Status::Ok) {
        printAssemblyError(status, source, errorLine);
        return Status::Ok;
    }
    status = storage::writeFile(destination, workspace, binaryLength);
    return franca::receipt(status, '+', destination.name);
}

}
}
