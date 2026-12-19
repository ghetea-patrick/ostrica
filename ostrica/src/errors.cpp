#include "errors.h"
#include "io.h"
#include <avr/pgmspace.h>

namespace ostrica {
namespace errors {

namespace {

PGM_P code(Status status) {
    switch (status) {
        case Status::Ok: return nullptr;
        case Status::Ready:                return PSTR("rdy");
        case Status::Off:                  return PSTR("off");
        case Status::OnRequired:           return PSTR("onr");
        case Status::Empty:                return PSTR("emp");
        case Status::UnknownCommand:       return PSTR("unk");
        case Status::MissingArgument:      return PSTR("mis");
        case Status::ExtraArgument:        return PSTR("ext");
        case Status::InvalidArgument:      return PSTR("arg");
        case Status::SafeMode:             return PSTR("saf");
        case Status::BufferFull:           return PSTR("buf");
        case Status::InvalidByte:          return PSTR("chr");
        case Status::NotText:              return PSTR("txt");
        case Status::InvalidPath:          return PSTR("ivp");
        case Status::DirectoryNotFound:    return PSTR("dnf");
        case Status::DirectoryExists:      return PSTR("dex");
        case Status::DirectoryNotEmpty:    return PSTR("dne");
        case Status::DirectoryProtected:   return PSTR("dpr");
        case Status::FileNotFound:         return PSTR("fnf");
        case Status::FileExists:           return PSTR("fex");
        case Status::FileBusy:             return PSTR("fbu");
        case Status::SamePath:             return PSTR("sam");
        case Status::GhostFull:            return PSTR("gfu");
        case Status::StorageFull:          return PSTR("sfu");
        case Status::StorageFragmented:    return PSTR("frg");
        case Status::AssemblySyntax:       return PSTR("asm");
        case Status::UnknownOpcode:        return PSTR("opc");
        case Status::OperandCount:         return PSTR("ocn");
        case Status::InvalidOperand:       return PSTR("opr");
        case Status::EmptySource:          return PSTR("src");
        case Status::InvalidBinary:        return PSTR("biv");
        case Status::ProcessTableFull:     return PSTR("ptf");
        case Status::ProcessNotFound:      return PSTR("pfn");
        case Status::ProcessDead:          return PSTR("pde");
        case Status::InvalidSignal:        return PSTR("sig");
        case Status::WearWarning:          return PSTR("ewr");
        case Status::WearExhausted:        return PSTR("ege");
        case Status::TickExhausted:        return PSTR("tke");
        case Status::TimeExhausted:        return PSTR("mse");
        case Status::PasswordLength:       return PSTR("len");
        case Status::PasswordCharacter:    return PSTR("aln");
        case Status::PasswordMix:          return PSTR("mix");
        case Status::SaltSyntax:           return PSTR("slt");
        case Status::SaltZero:             return PSTR("zer");
        case Status::SaltMismatch:         return PSTR("nom");
        case Status::KeyMismatch:          return PSTR("key");
        case Status::VolumeInvalid:        return PSTR("vol");
        case Status::Locked:               return PSTR("lck");
        case Status::UsingLocked:          return PSTR("lmo");
        case Status::Unlocked:             return PSTR("dec");
        case Status::SaltSet:              return PSTR("set");
        case Status::IoError:
        case Status::Count:
        default: return PSTR("eio");
    }
}

}

void emit(Status status) {
    PGM_P label = code(status);
    if (!label) return;
    io::printChar('@');
    io::printFlashLine(label);
}

}
}
