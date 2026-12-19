#include "ostrica.h"
#include "src/io.h"
#include "src/shell.h"
#include <Arduino.h>

namespace ostrica {

using namespace config;

namespace {

const char kHello[] PROGMEM = "𝒽ℯ𝓁𝓁ℴ";

}

void initialize() {
    Serial.begin(kSerialBaud);
    ::delay(kStartupDelayMs);
    io::printFlashLine(kHello);
    shell::boot();
}

void run() {
    shell::run();
}

}
