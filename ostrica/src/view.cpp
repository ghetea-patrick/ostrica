#include "view.h"
#include "driver.h"
#include "io.h"
#include "pages.h"
#include "paths.h"
#include "utility.h"

namespace ostrica {
namespace view {

using namespace config;

namespace {

void hexRow(u16 address, const u8* bytes, u8 count) {
    io::printHex(address, 4);
    io::printFlash(PSTR(": "));
    for (u8 i = 0; i < count; ++i) {
        if (i && i % kPageSize == 0) io::printFlash(io::kColumnSeparator);
        else if (i) io::printChar(' ');
        io::printHex(bytes[i], 2);
    }
    io::newline();
}

Status dumpHex(const storage::FileEntry& entry, u16 length) {
    io::fileDelimiter();
    u8 bytes[kDumpRowBytes];
    for (u16 address = 0; address < length; address += kDumpRowBytes) {
        u8 count = 0;
        while (count < kDumpRowBytes && address + count < length) {
            if (!pages::readFileByte(entry, address + count, bytes + count)) {
                io::fileDelimiter();
                return Status::IoError;
            }
            ++count;
        }
        hexRow(address, bytes, count);
    }
    io::fileDelimiter();
    return Status::Ok;
}

}

Status disk(const scramble::Key* key) {
    static_assert(kDumpRowBytes == driver::kBlockBytes, "one physical block per dump row");
    io::separator();
    driver::Block block;
    Status status = Status::Ok;
    for (u8 i = 0; i < driver::kBlockCount; ++i) {
        if (!driver::readBlock(i, block, key)) {
            status = Status::IoError;
            break;
        }
        hexRow(i * kDumpRowBytes, block.bytes, kDumpRowBytes);
    }
    utility::wipe(&block, sizeof(block));
    io::separator();
    return status;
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
        return dumpHex(entry, limit);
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
