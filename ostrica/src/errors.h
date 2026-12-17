#pragma once

#include "config.h"

namespace ostrica {

enum class Status : u8 {
    Ok, Ready, Off, OnRequired, Empty,
    UnknownCommand, MissingArgument, ExtraArgument, InvalidArgument,
    SafeMode, BufferFull, InvalidByte, NotText,
    InvalidPath, DirectoryNotFound, DirectoryExists, DirectoryNotEmpty, DirectoryProtected,
    FileNotFound, FileExists, FileBusy, SamePath, GhostFull, StorageFull, StorageFragmented, IoError,
    AssemblySyntax, UnknownOpcode, OperandCount, InvalidOperand, EmptySource,
    InvalidBinary, ProcessTableFull, ProcessNotFound, ProcessDead, InvalidSignal,
    WearWarning, WearExhausted, TickExhausted, TimeExhausted,
    PasswordLength, PasswordCharacter, PasswordMix, SaltSyntax, SaltZero,
    SaltMismatch, KeyMismatch, VolumeInvalid, Locked, UsingLocked, Unlocked, SaltSet, Count
};

enum class VmExit : s16 {
    Success = 0,
    FetchFailure = -1,
    InvalidOpcode = -2,
    InvalidBranch = -3,
    DivisionByZero = -4,
    ModuloByZero = -5,
    ExplicitFailure = -6,
    ReservedImmediate = -7,
    InvalidPin = -8,
    Killed = -9,
    InvalidRegister = -10,
    InvalidPwmDuty = -11,
    MalformedEncoding = -12,
    Terminated = -15
};

namespace errors {
void emit(Status status);
}

}
