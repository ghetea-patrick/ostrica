#include "view.h"
#include "driver.h"
#include "io.h"
#include "pages.h"
#include "paths.h"

namespace ostrica {
namespace view {

using namespace config;

namespace {

Status dumpHex(const storage::FileEntry* entry, u16 length) {
    PGM_P boundary = entry ? io::kFileDelimiter : io::kSeparator;
    io::printFlashLine(boundary);
    for (u16 address = 0; address < length; address += kDumpRowBytes) {
        io::printHex(address, 4);
        io::printFlash(PSTR(": "));
        for (u8 index = 0; index < kDumpRowBytes && address + index < length; ++index) {
            if (index) {
                if (index % kPageSize == 0) io::printFlash(io::kColumnSeparator);
                else io::printChar(' ');
            }
            u8 value = 0;
            u16 offset = static_cast<u16>(address + index);
            bool ok = entry ? pages::readFileByte(*entry, offset, &value) : driver::readByte(offset, &value);
            if (!ok) {
                io::newline();
                io::printFlashLine(boundary);
                return Status::IoError;
            }
            io::printHex(value, 2);
        }
        io::newline();
    }
    io::printFlashLine(boundary);
    return Status::Ok;
}

}

Status disk() {
    return dumpHex(nullptr, kEepromSize);
}

Status show(const char* path, Extent extent) {
    storage::FileEntry entry;
    Status status = paths::open(path, entry);
    if (status != Status::Ok) return status;
    bool text = false;
    status = storage::classify(entry, text);
    if (status != Status::Ok) return status;
    bool preview = extent == Extent::Preview;
    if (!text) {
        u16 limit = entry.length;
        if (preview && limit > kPreviewLines * kDumpRowBytes) limit = kPreviewLines * kDumpRowBytes;
        return dumpHex(&entry, limit);
    }
    io::fileDelimiter();
    u8 lines = 0;
    u8 last = 0;
    u16 written = 0;
    for (u16 index = 0; index < entry.length; ++index) {
        u8 value = 0;
        if (!pages::readFileByte(entry, index, &value)) {
            if (written && last != '\n') io::newline();
            io::fileDelimiter();
            return Status::IoError;
        }
        io::printChar(static_cast<char>(value));
        last = value;
        ++written;
        if (preview && ((value == '\n' && ++lines >= kPreviewLines) || written >= kPreviewBytes)) break;
    }
    if (written && last != '\n') io::newline();
    io::fileDelimiter();
    return Status::Ok;
}

}
}
