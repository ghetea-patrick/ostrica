#pragma once

#include "errors.h"

namespace ostrica {
namespace isa {

enum class Opcode : u8 {
    ExitSuccess, ExitFailure, Nop, IfNonzero, ZeroEqual, Equal, BiggerEqual, SmallerEqual,
    BiggerThan, SmallerThan, NotEqual, Jump, Add, Subtract, Multiply, Divide, Modulo,
    And, Or, Xor, Not, Increment, Decrement, Zero, Copy, Input, Output, High, Low,
    Receive, Transmit, DigitalInput, AnalogInput, Pwm, Count
};

enum class OperandForm : u8 { None, Register, Value, RegisterValue };

enum InstructionFlag : u8 {
    ImmediateAllowed = 1,
    Branch = 2,
    WritableFirst = 4
};

struct InstructionSpec {
    OperandForm form;
    u8 flags;
};

struct DecodedInstruction {
    Opcode opcode = Opcode::Count;
    InstructionSpec spec = {OperandForm::None, 0};
    u8 first = 0;
    u8 second = 0;
    bool immediate = false;
    bool absolute = false;
};

InstructionSpec instructionSpec(Opcode opcode);
Opcode findOpcode(const char* mnemonic);
VmExit decodeInstruction(const u8* bytes, DecodedInstruction* instruction);

}
}
