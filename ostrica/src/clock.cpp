#include "clock.h"
#include "board.h"
#include "console.h"
#include "driver.h"
#include "io.h"

namespace ostrica {
namespace system {

using namespace config;

namespace {

u32 uptimeValue = 0;
u32 lastClockValue = 0;
bool clockStarted = false;

}

[[noreturn]] void kernelPanic(Status status) {
    driver::close();
    console::closeOutput();
    errors::emit(status);
    io::printFlashLine(PSTR("!!!!!!!!!!!!!!!!!!!!!!!!"));
    io::flush();
    board::halt();
}

void clockInit() {
    uptimeValue = 0;
    lastClockValue = board::millis();
    clockStarted = true;
}

void updateClock() {
    if (!clockStarted) clockInit();
    u32 current = board::millis();
    if (current < lastClockValue || current >= kCounterPanicLimit) kernelPanic(Status::TimeExhausted);
    u32 elapsed = current - lastClockValue;
    lastClockValue = current;
    if (uptimeValue >= kCounterPanicLimit - elapsed) kernelPanic(Status::TimeExhausted);
    uptimeValue += elapsed;
}

u32 uptime() {
    return uptimeValue;
}

}
}
