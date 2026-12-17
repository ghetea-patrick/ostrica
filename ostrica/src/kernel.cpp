#include "kernel.h"
#include "clock.h"
#include "console.h"
#include "io.h"
#include "pages.h"
#include "vm.h"

namespace ostrica {
namespace kernel {

using namespace config;

namespace {

struct Context {
    u32 globalTickCount = 0;
    u16 nextProcessId = 1;
    u8 currentSlot = kProcessCount - 1;
};

Process processTable[kProcessCount];
Context context;

Process* lookup(u16 processId) {
    if (!processId) return nullptr;
    for (u8 index = 0; index < kProcessCount; ++index) {
        Process& process = processTable[index];
        if (process.state != ProcessState::Unallocated && process.processId == processId) return &process;
    }
    return nullptr;
}

u16 nextProcessId() {
    for (u8 tried = 0; tried <= kProcessCount; ++tried) {
        u16 candidate = context.nextProcessId;
        if (++context.nextProcessId == 0) context.nextProcessId = 1;
        if (!lookup(candidate)) return candidate;
    }
    return 0;
}

bool live(const Process& process) {
    return process.state == ProcessState::Runnable || process.state == ProcessState::Stopped;
}

void applySignal(Process& process) {
    Signal signal = process.signal;
    process.signal = Signal::None;
    switch (signal) {
        case Signal::None: break;
        case Signal::Cont:
            if (process.state == ProcessState::Stopped) process.state = ProcessState::Runnable;
            break;
        case Signal::Stop:
            if (process.state == ProcessState::Runnable) process.state = ProcessState::Stopped;
            break;
        case Signal::Term:
            (void)terminate(process, VmExit::Terminated);
            break;
        case Signal::Kill:
            (void)terminate(process, VmExit::Killed);
            break;
    }
}

void beginSchedulingPass() {
    if (context.globalTickCount >= kCounterPanicLimit - 1UL) system::kernelPanic(Status::TickExhausted);
    ++context.globalTickCount;
    for (u8 index = 0; index < kProcessCount; ++index) {
        Process& process = processTable[index];
        if (live(process)) applySignal(process);
    }
}

int schedule() {
    beginSchedulingPass();
    for (u8 count = 0; count < kProcessCount; ++count) {
        u8 candidate = static_cast<u8>((context.currentSlot + count + 1) % kProcessCount);
        if (processTable[candidate].state != ProcessState::Runnable) continue;
        context.currentSlot = candidate;
        return candidate;
    }
    return -1;
}

void runSlice(Process& process, bool unlimited) {
    u8 remaining = kTimeQuantum;
    while (process.state == ProcessState::Runnable && process.totalTickCount < kCounterPanicLimit &&
           (unlimited || remaining)) {
        system::updateClock();
        if (!vm::step(process)) break;
        if (!unlimited) --remaining;
    }
    console::closeOutput();
}

}

void init() {
    for (u8 index = 0; index < kProcessCount; ++index) processTable[index] = Process{};
    context = Context{};
}

bool binaryInUse(u16 page) {
    for (u8 index = 0; index < kProcessCount; ++index) {
        const Process& process = processTable[index];
        if (live(process) && process.binaryPage == page) return true;
    }
    return false;
}

const Process* slot(u8 index) {
    return index < kProcessCount ? &processTable[index] : nullptr;
}

const Process* findProcess(u16 processId) {
    return lookup(processId);
}

Status startProcess(const storage::FileEntry& file, u16* processId) {
    if (!processId || !file.length || file.length > kMaxFileBytes || file.length % kInstructionBytes ||
        file.startPage < kFirstDataPage || static_cast<u32>(file.startPage) + file.pages > kReservedPage ||
        file.pages != pages::pagesForLength(file.length)) {
        return Status::InvalidBinary;
    }
    for (u8 index = 0; index < kProcessCount; ++index) {
        if (live(processTable[index])) continue;
        Process process;
        process.binaryPage = file.startPage;
        process.binaryLength = file.length;
        process.processId = nextProcessId();
        if (!process.processId) return Status::ProcessTableFull;
        process.state = ProcessState::Runnable;
        processTable[index] = process;
        *processId = process.processId;
        return Status::Ok;
    }
    return Status::ProcessTableFull;
}

bool terminate(Process& process, VmExit status) {
    console::closeOutput();
    process.state = ProcessState::Dead;
    process.exitCode = status;
    process.signal = Signal::None;
    if (process.processId) {
        io::printUnsigned(process.processId);
        io::printFlash(PSTR(" => "));
        io::printSigned(static_cast<s16>(status));
        io::newline();
    }
    return false;
}

bool validSignal(Signal signal) {
    return signal == Signal::Kill || signal == Signal::Term ||
           signal == Signal::Cont || signal == Signal::Stop;
}

Status setSignal(u16 processId, Signal signal) {
    if (!validSignal(signal)) return Status::InvalidSignal;
    Process* process = lookup(processId);
    if (!process) return Status::ProcessNotFound;
    if (process->state == ProcessState::Dead) return Status::ProcessDead;
    if (process->signal == Signal::Kill) return Status::Ok;
    if (process->signal == Signal::Term && signal != Signal::Kill) return Status::Ok;
    process->signal = signal;
    return Status::Ok;
}

void runQuantum() {
    int selected = schedule();
    if (selected >= 0) runSlice(processTable[selected], false);
}

void runLaunched(u16 pid, Mode mode) {
    beginSchedulingPass();
    Process* process = lookup(pid);
    if (!process) return;
    context.currentSlot = static_cast<u8>(process - processTable);
    runSlice(*process, mode == Mode::Zen);
}

}
}
