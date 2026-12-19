#include "console.h"
#include "io.h"

namespace ostrica {
namespace console {

using namespace config;

namespace {

const char kInputPrompt[] PROGMEM = " <- ";
const char kOutputPrompt[] PROGMEM = " -> ";

const char kHexEscape[] PROGMEM = "\\x";

u16 outputPid = 0;

int hexDigit(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

}

void closeOutput() {
    if (!outputPid) return;
    io::newline();
    outputPid = 0;
}

void writeOutput(u16 pid, u8 value) {
    if (outputPid != pid) {
        closeOutput();
        io::processPrefix(pid, kOutputPrompt);
        outputPid = pid;
    }
    if (value == '\n') {
        closeOutput();
    } else if (value >= kPrintableMin && value <= kPrintableMax && value != '\\') {
        io::printChar(static_cast<char>(value));
    } else {
        io::printFlash(kHexEscape);
        io::printHex(value, 2);
    }
}

VmExit readInput(u16 pid, u8& result) {
    closeOutput();
    char line[kProcessInputCapacity];
    for (;;) {
        io::processPrefix(pid, kInputPrompt);
        io::flush();
        u16 length = 0;
        Status status = io::readLine(line, sizeof(line), &length, io::InputMode::Process);
        if (status != Status::Ok) {
            errors::emit(status);
            continue;
        }
        if (length == 2 && line[0] == '^' && line[1] == 'c') return VmExit::Killed;
        if (!length || length == 1) {
            result = length ? static_cast<u8>(line[0]) : 0;
            return VmExit::Success;
        }
        if (length == 4 && line[0] == '\\' && line[1] == 'x') {
            int high = hexDigit(line[2]);
            int low = hexDigit(line[3]);
            if (high >= 0 && low >= 0) {
                result = static_cast<u8>((high << 4) | low);
                return VmExit::Success;
            }
        }
        errors::emit(Status::InvalidArgument);
    }
}

}
}
