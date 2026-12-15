#include "safe.h"
#include "driver.h"
#include "io.h"
#include "kernel.h"
#include "paths.h"
#include "storage.h"

namespace ostrica {
namespace safe {

using namespace config;

bool active() {
    return !storage::mounted();
}

void enter() {
    storage::unmount();
    paths::reset(paths::kRoot);
    kernel::init();
}

void prompt() {
    io::printChar('#');
}

void report() {
    io::printFlash(PSTR("eep   | "));
    io::printUnsigned(kEepromSize);
    io::newline();
    io::printFlash(PSTR("sig   | "));
    u8 first = 0, second = 0;
    driver::readByte(kSignatureFirstAddress, &first);
    driver::readByte(kSignatureSecondAddress, &second);
    io::printHex(first, 2);
    io::printChar(' ');
    io::printHex(second, 2);
    io::newline();
}

}
}
