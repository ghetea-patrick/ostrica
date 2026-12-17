#include "safe.h"
#include "driver.h"
#include "io.h"
#include "kernel.h"
#include "paths.h"
#include "storage.h"
#include "workspace.h"

namespace ostrica {
namespace safe {

using namespace config;

bool active() {
    return !storage::mounted();
}

void enter() {
    storage::unmount();
    driver::forget();
    aes::erase(workspace, sizeof(workspace));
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
    scramble::Salt raw = driver::physicalSalt();
    io::printHex(raw.first, 2);
    io::printChar(' ');
    io::printHex(raw.second, 2);
    io::newline();
}

}
}
