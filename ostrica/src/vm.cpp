#include "vm.h"
#include "clock.h"
#include "console.h"
#include "driver.h"
#include "isa.h"
#include "pages.h"
#include "utility.h"

namespace ostrica {
namespace vm {

using namespace config;

using kernel::Process;
using kernel::ProcessState;
using kernel::terminate;
using isa::Opcode;

namespace {

u16 registerValue(const Process& process, u8 index) {
    return index < kWritableRegisters ? process.registers.values[index] : 0;
}

void writeResult(Process& process, u8 index, s32 result) {
    u16 word = static_cast<u16>(result);
    if (index < kWritableRegisters) process.registers.values[index] = word;
    process.lastResult = static_cast<s16>(utility::signedWord(word));
}

void tick(Process& process) {
    if (process.totalTickCount >= kCounterPanicLimit - 1UL) system::kernelPanic(Status::TickExhausted);
    ++process.totalTickCount;
}

bool branchTarget(u16 current, s32 operand, u16 instructionCount, bool absolute, u16* target) {
    if (!target) return false;
    s32 destination = absolute ? operand : static_cast<s32>(current) + operand;
    if (destination < 0 || destination >= instructionCount) return false;
    *target = static_cast<u16>(destination);
    return true;
}

bool branchCondition(Opcode opcode, u16 first, s16 result) {
    switch (opcode) {
        case Opcode::IfNonzero: return first != 0;
        case Opcode::ZeroEqual: return first == 0;
        case Opcode::Equal: return result == 0;
        case Opcode::BiggerEqual: return result >= 0;
        case Opcode::SmallerEqual: return result <= 0;
        case Opcode::BiggerThan: return result > 0;
        case Opcode::SmallerThan: return result < 0;
        case Opcode::NotEqual: return result != 0;
        case Opcode::Jump: return true;
        default: return false;
    }
}

VmExit arithmetic(Opcode opcode, u16 first, u16 second, s32 signedSecond, s32* result) {
    if (!result) return VmExit::MalformedEncoding;
    s32 signedFirst = utility::signedWord(first);
    switch (opcode) {
        case Opcode::Add: *result = signedFirst + signedSecond; break;
        case Opcode::Subtract: *result = signedFirst - signedSecond; break;
        case Opcode::Multiply: *result = signedFirst * signedSecond; break;
        case Opcode::Divide:
            if (!signedSecond) return VmExit::DivisionByZero;
            *result = signedFirst / signedSecond;
            break;
        case Opcode::Modulo:
            if (!signedSecond) return VmExit::ModuloByZero;
            *result = signedFirst % signedSecond;
            break;
        case Opcode::And: *result = static_cast<u16>(first & second); break;
        case Opcode::Or: *result = static_cast<u16>(first | second); break;
        case Opcode::Xor: *result = static_cast<u16>(first ^ second); break;
        case Opcode::Not: *result = static_cast<u16>(~second); break;
        default: return VmExit::InvalidOpcode;
    }
    return VmExit::Success;
}

struct Operands {
    u16 first;
    u16 second;
    s32 signedSecond;
};

Operands resolve(const Process& process, const isa::DecodedInstruction& instruction) {
    Operands values = {};
    isa::OperandForm form = instruction.spec.form;
    if (form == isa::OperandForm::Register || form == isa::OperandForm::RegisterValue) {
        values.first = registerValue(process, instruction.first);
    }
    if (form == isa::OperandForm::Value || form == isa::OperandForm::RegisterValue) {
        u8 operand = form == isa::OperandForm::Value ? instruction.first : instruction.second;
        if (instruction.immediate) {
            values.signedSecond = instruction.absolute ? operand : operand - kImmediateBias;
            values.second = static_cast<u16>(values.signedSecond);
        } else {
            values.second = registerValue(process, operand);
            values.signedSecond = utility::signedWord(values.second);
        }
    }
    return values;
}

VmExit pinOperation(Process& process, const isa::DecodedInstruction& instruction, const Operands& values) {
    Opcode opcode = instruction.opcode;
    switch (opcode) {
        case Opcode::High:
        case Opcode::Low:
            if (!driver::isDigitalPin(values.second)) return VmExit::InvalidPin;
            driver::writeDigital(static_cast<u8>(values.second), opcode == Opcode::High);
            break;
        case Opcode::DigitalInput:
            if (!driver::isDigitalPin(values.second)) return VmExit::InvalidPin;
            writeResult(process, instruction.first, driver::readDigital(static_cast<u8>(values.second)));
            break;
        case Opcode::AnalogInput:
            if (!driver::isAnalogPin(values.second)) return VmExit::InvalidPin;
            writeResult(process, instruction.first, driver::readAnalog(static_cast<u8>(values.second)));
            break;
        case Opcode::Pwm:
            if (!driver::isPwmPin(values.first)) return VmExit::InvalidPin;
            if (values.second > kPwmMax) return VmExit::InvalidPwmDuty;
            driver::writePwm(static_cast<u8>(values.first), static_cast<u8>(values.second));
            break;
        default:
            return VmExit::InvalidOpcode;
    }
    return VmExit::Success;
}

VmExit execute(Process& process, const isa::DecodedInstruction& instruction, const Operands& values) {
    Opcode opcode = instruction.opcode;
    VmExit status;
    switch (opcode) {
        case Opcode::Nop:
            break;
        case Opcode::Add: case Opcode::Subtract: case Opcode::Multiply:
        case Opcode::Divide: case Opcode::Modulo: case Opcode::And:
        case Opcode::Or: case Opcode::Xor: case Opcode::Not: {
            s32 result = 0;
            status = arithmetic(opcode, values.first, values.second, values.signedSecond, &result);
            if (status != VmExit::Success) return status;
            writeResult(process, instruction.first, result);
            break;
        }
        case Opcode::Increment:
            writeResult(process, instruction.first, static_cast<s32>(values.first) + 1);
            break;
        case Opcode::Decrement:
            writeResult(process, instruction.first, static_cast<s32>(values.first) - 1);
            break;
        case Opcode::Zero:
            writeResult(process, instruction.first, 0);
            break;
        case Opcode::Copy:
            writeResult(process, instruction.first, values.second);
            break;
        case Opcode::Input:
        case Opcode::Receive: {
            u8 value = 0;
            status = console::readInput(process.processId, value);
            if (status != VmExit::Success) return status;
            writeResult(process, instruction.first, value);
            break;
        }
        case Opcode::Output:
        case Opcode::Transmit:
            console::writeOutput(process.processId, static_cast<u8>(values.second));
            break;
        default:
            return pinOperation(process, instruction, values);
    }
    return VmExit::Success;
}

}

bool step(Process& process) {
    if (process.state != ProcessState::Runnable) return false;
    if (!process.binaryLength || process.binaryLength % kInstructionBytes ||
        process.binaryLength > kMaxFileBytes) {
        return terminate(process, VmExit::FetchFailure);
    }
    u16 instructionCount = static_cast<u16>(process.binaryLength / kInstructionBytes);
    u16 current = process.programCounter;
    if (current == instructionCount) return terminate(process, VmExit::Success);
    if (current > instructionCount) return terminate(process, VmExit::InvalidBranch);

    u16 offset = static_cast<u16>(current * kInstructionBytes);
    u8 bytes[kInstructionBytes];
    for (u8 index = 0; index < kInstructionBytes; ++index) {
        if (!pages::readProgramByte(process.binaryPage, offset + index, bytes + index)) {
            return terminate(process, VmExit::FetchFailure);
        }
    }
    isa::DecodedInstruction instruction;
    VmExit status = isa::decodeInstruction(bytes, &instruction);
    if (status != VmExit::Success) return terminate(process, status);
    const Operands values = resolve(process, instruction);
    u16 next = static_cast<u16>(current + 1);
    Opcode opcode = instruction.opcode;
    if (instruction.spec.flags & isa::Branch) {
        if (branchCondition(opcode, values.first, process.lastResult) &&
            !branchTarget(current, values.signedSecond, instructionCount, instruction.absolute, &next)) {
            return terminate(process, VmExit::InvalidBranch);
        }
    } else if (opcode != Opcode::ExitSuccess && opcode != Opcode::ExitFailure) {
        status = execute(process, instruction, values);
        if (status != VmExit::Success) return terminate(process, status);
    }
    process.programCounter = next;
    tick(process);
    if (opcode == Opcode::ExitFailure) return terminate(process, VmExit::ExplicitFailure);
    if (opcode == Opcode::ExitSuccess || next == instructionCount) return terminate(process, VmExit::Success);
    return true;
}

}
}
