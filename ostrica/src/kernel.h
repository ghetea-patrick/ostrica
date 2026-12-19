#pragma once

#include "storage.h"

namespace ostrica {
namespace kernel {

enum class ProcessState : u8 { Unallocated, Runnable, Stopped, Dead };
enum class Signal : u8 { None = 0, Kill = 9, Term = 15, Cont = 18, Stop = 19 };

struct Registers {
    u16 values[config::kWritableRegisters] = {};
};

struct Process {
    u32 totalTickCount = 0;
    u16 binaryPage = 0;
    u16 binaryLength = 0;
    u16 programCounter = 0;
    u16 processId = 0;
    Registers registers;
    ProcessState state = ProcessState::Unallocated;
    Signal signal = Signal::None;
    s16 lastResult = 0;
    VmExit exitCode = VmExit::Success;
};

void init();
bool binaryInUse(u16 page);
const Process* slot(u8 index);
const Process* findProcess(u16 processId);
Status startProcess(const storage::FileEntry& file, u16* processId);
bool terminate(Process& process, VmExit status);
bool validSignal(Signal signal);
Status setSignal(u16 processId, Signal signal);
enum class Mode : u8 { Quantum, Zen };
void runLaunched(u16 pid, Mode mode);
void runQuantum();

}
}
