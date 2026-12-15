#include "isa.h"
#include "utility.h"
#include <avr/pgmspace.h>

namespace ostrica {
namespace isa {

using namespace config;

namespace {

struct Instruction {
    char name[3];
    InstructionSpec spec;
};

const Instruction kInstructions[] PROGMEM = {
    {"GG", {OperandForm::None, 0}},
    {"NN", {OperandForm::None, 0}},
    {"EZ", {OperandForm::None, 0}},
    {"IF", {OperandForm::RegisterValue, ImmediateAllowed | Branch}},
    {"ZQ", {OperandForm::RegisterValue, ImmediateAllowed | Branch}},
    {"EQ", {OperandForm::Value, ImmediateAllowed | Branch}},
    {"BQ", {OperandForm::Value, ImmediateAllowed | Branch}},
    {"SQ", {OperandForm::Value, ImmediateAllowed | Branch}},
    {"BT", {OperandForm::Value, ImmediateAllowed | Branch}},
    {"ST", {OperandForm::Value, ImmediateAllowed | Branch}},
    {"NE", {OperandForm::Value, ImmediateAllowed | Branch}},
    {"JU", {OperandForm::Value, ImmediateAllowed | Branch}},
    {"AD", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"SB", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"ML", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"DV", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"MO", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"AN", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"OR", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"XR", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"NO", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"PP", {OperandForm::Register, WritableFirst}},
    {"DD", {OperandForm::Register, WritableFirst}},
    {"ZZ", {OperandForm::Register, WritableFirst}},
    {"CC", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"II", {OperandForm::Register, WritableFirst}},
    {"OO", {OperandForm::Value, ImmediateAllowed}},
    {"HI", {OperandForm::Value, ImmediateAllowed}},
    {"LO", {OperandForm::Value, ImmediateAllowed}},
    {"RX", {OperandForm::Register, WritableFirst}},
    {"TX", {OperandForm::Value, ImmediateAllowed}},
    {"DI", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"AI", {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst}},
    {"PW", {OperandForm::RegisterValue, ImmediateAllowed}}
};

static_assert(sizeof(kInstructions) / sizeof(kInstructions[0]) == static_cast<u8>(Opcode::Count),
              "instruction table");

static_assert(kAbsoluteImmediateOpcodeBias + static_cast<u8>(Opcode::Jump) < kErasedByte, "branch encoding");

}

InstructionSpec instructionSpec(Opcode opcode) {
    u8 index = static_cast<u8>(opcode);
    if (index >= static_cast<u8>(Opcode::Count)) return {OperandForm::None, 0};
    return {
        static_cast<OperandForm>(pgm_read_byte(&kInstructions[index].spec.form)),
        pgm_read_byte(&kInstructions[index].spec.flags)
    };
}

Opcode findOpcode(const char* mnemonic) {
    for (u8 index = 0; index < static_cast<u8>(Opcode::Count); ++index) {
        if (utility::equalsFlash(mnemonic, kInstructions[index].name)) return static_cast<Opcode>(index);
    }
    return Opcode::Count;
}

VmExit decodeInstruction(const u8* bytes, DecodedInstruction* instruction) {
    if (!bytes || !instruction) return VmExit::MalformedEncoding;
    *instruction = DecodedInstruction{};
    u8 encoded = bytes[0];
    u8 base = encoded;
    if (encoded >= kAbsoluteImmediateOpcodeBias) {
        base = static_cast<u8>(encoded - kAbsoluteImmediateOpcodeBias);
        instruction->absolute = true;
        instruction->immediate = true;
    } else if (encoded >= kAbsoluteRegisterOpcodeBias) {
        base = static_cast<u8>(encoded - kAbsoluteRegisterOpcodeBias);
        instruction->absolute = true;
    } else if (encoded >= kRelativeImmediateOpcodeBias) {
        base = static_cast<u8>(encoded - kRelativeImmediateOpcodeBias);
        instruction->immediate = true;
    }
    if (base >= static_cast<u8>(Opcode::Count)) return VmExit::InvalidOpcode;
    instruction->opcode = static_cast<Opcode>(base);
    instruction->spec = instructionSpec(instruction->opcode);
    InstructionSpec spec = instruction->spec;
    if (instruction->absolute && !(spec.flags & Branch)) return VmExit::InvalidOpcode;
    if (instruction->immediate && !(spec.flags & ImmediateAllowed)) return VmExit::InvalidOpcode;
    instruction->first = bytes[1];
    instruction->second = bytes[2];
    if (spec.form == OperandForm::None) {
        return (bytes[1] || bytes[2]) ? VmExit::MalformedEncoding : VmExit::Success;
    }
    if (spec.form != OperandForm::RegisterValue && bytes[2]) return VmExit::MalformedEncoding;
    if (spec.form == OperandForm::Register || spec.form == OperandForm::RegisterValue) {
        if (bytes[1] >= kRegisterCount) return VmExit::InvalidRegister;
        if ((spec.flags & WritableFirst) && bytes[1] == kZeroRegister) return VmExit::InvalidRegister;
    }
    if (spec.form == OperandForm::Value || spec.form == OperandForm::RegisterValue) {
        u8 value = spec.form == OperandForm::Value ? bytes[1] : bytes[2];
        if (instruction->immediate) {
            if (value == kErasedByte) return VmExit::ReservedImmediate;
        } else if (value >= kRegisterCount) return VmExit::InvalidRegister;
    }
    return VmExit::Success;
}

}
}
