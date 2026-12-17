#include "assembler.h"
#include "isa.h"
#include "utility.h"
#include <string.h>

namespace ostrica {
namespace assembler {

using namespace config;

using namespace isa;

namespace {

const char kRegisterNames[] PROGMEM = "FSTQCXHO";

static_assert(sizeof(kRegisterNames) - 1 == kRegisterCount, "register table");

bool parseRegister(const char* text, u8* value) {
    if (!text || !value || !text[0] || text[1]) return false;
    for (u8 index = 0; index < kRegisterCount; ++index) {
        if (text[0] == static_cast<char>(pgm_read_byte(kRegisterNames + index))) {
            *value = index;
            return true;
        }
    }
    return false;
}

struct Operand {
    u8 value = 0;
    bool isRegister = false;
    bool absolute = false;
};

bool parseValue(const char* text, bool branch, Operand* operand) {
    if (!text || !operand || !*text) return false;
    *operand = Operand{};
    if (parseRegister(text, &operand->value)) {
        operand->isRegister = true;
        return true;
    }
    size_t length = strlen(text);
    if (text[0] == '[' || text[length - 1] == ']') {
        if (!branch || length < 3 || length - 2 >= kTokenCapacity) return false;
        if (text[0] != '[' || text[length - 1] != ']') return false;
        char inner[kTokenCapacity];
        memcpy(inner, text + 1, length - 2);
        inner[length - 2] = 0;
        operand->absolute = true;
        if (parseRegister(inner, &operand->value)) {
            operand->isRegister = true;
            return true;
        }
        u32 value = 0;
        if (!utility::parseUnsigned(inner, kMaxAbsoluteImmediate, &value)) return false;
        operand->value = static_cast<u8>(value);
        return true;
    }
    s32 value = 0;
    if (length == 3 && text[0] == '\'' && text[2] == '\'') value = static_cast<u8>(text[1]);
    else if (!utility::parseImmediate(text, &value)) return false;
    if (value < kMinImmediate || value > kMaxImmediate) return false;
    operand->value = static_cast<u8>(value + kImmediateBias);
    return true;
}

enum class LineKind : u8 { Ignored, Instruction, Invalid };

struct TokenLine {
    const char* mnemonic;
    const char* first;
    const char* second;
    u8 count;
};

char* stripListingPrefix(char* line) {
    char* cursor = utility::trim(line);
    if (!cursor || !*cursor) return cursor;
    char* probe = cursor;
    if (*probe == '#') ++probe;
    char* digits = probe;
    while (*probe >= '0' && *probe <= '9') ++probe;
    if (probe == digits) return cursor;
    while (utility::isSpace(*probe)) ++probe;
    return *probe == '|' ? utility::trim(probe + 1) : cursor;
}

bool endsLine(char c) {
    return !c || c == ';' || c == '|';
}

LineKind tokenizeLine(char* line, TokenLine* tokens) {
    char* cursor = stripListingPrefix(line);
    if (!cursor || !*cursor || *cursor == ';' || *cursor == '#') return LineKind::Ignored;
    const char* words[3] = {};
    u8 count = 0;
    while (!endsLine(*cursor)) {
        if (count == 3) return LineKind::Invalid;
        char* start = cursor;
        if (*cursor == '\'') {
            if (!cursor[1] || cursor[2] != '\'') return LineKind::Invalid;
            cursor += 3;
            if (!endsLine(*cursor) && !utility::isSpace(*cursor)) return LineKind::Invalid;
        } else {
            while (!endsLine(*cursor) && !utility::isSpace(*cursor)) ++cursor;
        }
        if (cursor - start >= kTokenCapacity) return LineKind::Invalid;
        words[count++] = start;
        bool end = endsLine(*cursor);
        *cursor = 0;
        if (end) break;
        ++cursor;
        while (utility::isSpace(*cursor)) ++cursor;
    }
    if (!count) return LineKind::Invalid;
    *tokens = {words[0], words[1], words[2], static_cast<u8>(count - 1)};
    return LineKind::Instruction;
}

u8 operandCount(OperandForm form) {
    if (form == OperandForm::None) return 0;
    return form == OperandForm::RegisterValue ? 2 : 1;
}

Status emitInstruction(const TokenLine& tokens, u8* output) {
    if (!output) return Status::IoError;
    Opcode opcode = findOpcode(tokens.mnemonic);
    if (opcode == Opcode::Count) return Status::UnknownOpcode;
    InstructionSpec spec = instructionSpec(opcode);
    if (tokens.count != operandCount(spec.form)) return Status::OperandCount;
    u8 first = 0;
    u8 second = 0;
    Operand value;
    bool hasValue = spec.form == OperandForm::Value || spec.form == OperandForm::RegisterValue;
    if (spec.form == OperandForm::Register || spec.form == OperandForm::RegisterValue) {
        if (!parseRegister(tokens.first, &first)) return Status::InvalidOperand;
        if ((spec.flags & WritableFirst) && first == kZeroRegister) return Status::InvalidOperand;
    }
    if (hasValue) {
        const char* text = spec.form == OperandForm::Value ? tokens.first : tokens.second;
        if (!parseValue(text, (spec.flags & Branch) != 0, &value)) return Status::InvalidOperand;
        if (!value.isRegister && !(spec.flags & ImmediateAllowed)) return Status::InvalidOperand;
        if (spec.form == OperandForm::Value) first = value.value;
        else second = value.value;
    }
    u8 encoded = static_cast<u8>(opcode);
    if (hasValue) {
        if (value.absolute) {
            const u8 bias = value.isRegister ? kAbsoluteRegisterOpcodeBias : kAbsoluteImmediateOpcodeBias;
            encoded = static_cast<u8>(encoded + bias);
        } else if (!value.isRegister) {
            encoded = static_cast<u8>(encoded + kRelativeImmediateOpcodeBias);
        }
    }
    output[0] = encoded;
    output[1] = first;
    output[2] = second;
    return Status::Ok;
}

}

Status assemble(const u8* source, u16 sourceLength, u8* output, u16 capacity,
                u16* outputLength, u16* errorLine) {
    if (!source || !output || !outputLength || !errorLine) return Status::IoError;
    *outputLength = 0;
    *errorLine = 0;
    if (sourceLength > kMaxFileBytes || capacity > kMaxFileBytes) return Status::BufferFull;
    char line[kSourceLineCapacity];
    u16 lineLength = 0;
    u16 outputPosition = 0;
    u16 currentLine = 0;
    for (u16 index = 0; index <= sourceLength; ++index) {
        u8 value = index == sourceLength ? static_cast<u8>('\n') : source[index];
        if (value == '\r') continue;
        if (value != '\n') {
            if (!utility::isTextByte(value)) {
                *errorLine = currentLine;
                return Status::InvalidByte;
            }
            if (static_cast<size_t>(lineLength) + 1 >= sizeof(line)) {
                *errorLine = currentLine;
                return Status::BufferFull;
            }
            line[lineLength++] = static_cast<char>(value);
            continue;
        }
        line[lineLength] = 0;
        TokenLine tokens;
        LineKind kind = tokenizeLine(line, &tokens);
        if (kind == LineKind::Invalid) {
            *errorLine = currentLine;
            return Status::AssemblySyntax;
        }
        if (kind == LineKind::Instruction) {
            if (static_cast<u32>(outputPosition) + kInstructionBytes > capacity) {
                *errorLine = currentLine;
                return Status::BufferFull;
            }
            Status status = emitInstruction(tokens, output + outputPosition);
            if (status != Status::Ok) {
                *errorLine = currentLine;
                return status;
            }
            outputPosition = static_cast<u16>(outputPosition + kInstructionBytes);
        }
        lineLength = 0;
        ++currentLine;
    }
    if (!outputPosition) return Status::EmptySource;
    *outputLength = outputPosition;
    return Status::Ok;
}

}
}
