#include "../commands.h"
#include "../io.h"
#include "../pages.h"
#include "../safe.h"
#include "../utility.h"

namespace ostrica {
namespace commands {

using namespace config;

namespace {

const char kFileCount[] PROGMEM = "fil";
const char kDirectoryCountLabel[] PROGMEM = "dir";
const char kLivePages[] PROGMEM = "use";
const char kLargestExtent[] PROGMEM = "max";
const char kFreePages[] PROGMEM = "fre";

void printMetricLabel(PGM_P label) {
    u8 width = 0;
    for (u8 value = pgm_read_byte(label); value; value = pgm_read_byte(++label)) {
        io::printChar(static_cast<char>(value));
        ++width;
    }
    while (width < kDiskLabelWidth) {
        io::printChar(' ');
        ++width;
    }
    io::printFlash(io::kColumnSeparator);
}

void printMetric(PGM_P label, u32 value) {
    printMetricLabel(label);
    io::printUnsigned(value);
    io::newline();
}

}

Status df(const Args&) {
    io::separator();
    if (safe::active()) {
        safe::report();
    } else {
        printMetric(kFileCount, storage::fileCount());
        printMetric(kDirectoryCountLabel, utility::countBits(storage::directoryMask()));
        printMetric(kLivePages, storage::livePageCount());
        printMetric(kLargestExtent, pages::largestFreeRun());
        printMetric(kFreePages, storage::freePageCount());
        u16 cursor = kFirstDataPage;
        storage::FileEntry entry;
        while (storage::nextFile(cursor, &entry)) {
            io::printChar('(');
            io::printChar(static_cast<char>(entry.parent));
            io::printChar('/');
            io::printChar(static_cast<char>(entry.name));
            io::printChar(')');
            io::printFlash(io::kColumnSeparator);
            io::printUnsigned(entry.startPage);
            io::newline();
        }
    }
    io::separator();
    return Status::Ok;
}

}
}
