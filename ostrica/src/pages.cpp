#include "pages.h"
#include "driver.h"
#include "utility.h"

namespace ostrica {
namespace pages {

using namespace config;

namespace {

bool readPage(u16 page, u8* bytes) {
    if (!bytes || page >= kPageCount) return false;
    for (u8 index = 0; index < kPageSize; ++index) {
        if (!driver::readByte(static_cast<u16>(page * kPageSize + index), bytes + index)) return false;
    }
    return true;
}

bool writePage(u16 page, const u8* bytes) {
    if (!bytes || page < kFirstDataPage || page >= kReservedPage) return false;
    for (u8 index = 0; index < kPageSize; ++index) {
        if (!driver::writeByte(static_cast<u16>(page * kPageSize + index), bytes[index])) return false;
    }
    return true;
}

}

bool isFreePage(u16 page) {
    u8 bytes[kPageSize];
    if (!readPage(page, bytes)) return false;
    for (u8 index = 0; index < kPageSize; ++index) {
        if (bytes[index] != kErasedByte) return false;
    }
    return true;
}

bool isFreeRange(u16 startPage, u16 pages) {
    if (startPage < kFirstDataPage || static_cast<u32>(startPage) + pages > kReservedPage) return false;
    for (u16 index = 0; index < pages; ++index) {
        if (!isFreePage(static_cast<u16>(startPage + index))) return false;
    }
    return true;
}

bool validPayload(const u8* data, u16 length) {
    if (!data && length) return false;
    for (u16 index = 0; index < length; ++index) {
        if (data[index] == kErasedByte) return false;
    }
    return true;
}

u16 pagesForLength(u16 length) {
    if (length <= kHeaderPayloadBytes) return 1;
    u16 tail = length - kHeaderPayloadBytes;
    return static_cast<u16>(1 + (tail + kContinuationPayloadBytes - 1) / kContinuationPayloadBytes);
}

namespace {

bool payloadAddress(u16 startPage, u16 index, u16* address) {
    if (!address || index >= kMaxFileBytes) return false;
    if (startPage < kFirstDataPage || startPage >= kReservedPage) return false;
    u16 page = startPage;
    u8 slot = static_cast<u8>(kPageSize - kHeaderPayloadBytes + index);
    if (index >= kHeaderPayloadBytes) {
        u16 offset = static_cast<u16>(index - kHeaderPayloadBytes);
        page = static_cast<u16>(startPage + 1 + offset / kContinuationPayloadBytes);
        slot = static_cast<u8>(1 + offset % kContinuationPayloadBytes);
    }
    if (page >= kReservedPage) return false;
    *address = static_cast<u16>(page * kPageSize + slot);
    return true;
}

}

bool readProgramByte(u16 startPage, u16 index, u8* value) {
    u16 address = 0;
    return payloadAddress(startPage, index, &address) && driver::readByte(address, value);
}

bool readFileByte(const FileEntry& entry, u16 index, u8* value) {
    return index < entry.length && readProgramByte(entry.startPage, index, value);
}

bool readFile(const FileEntry& entry, u8* data, u16 capacity, u16* length) {
    if (!data || !length || entry.length > capacity) return false;
    for (u16 index = 0; index < entry.length; ++index) {
        if (!readFileByte(entry, index, data + index)) return false;
    }
    *length = entry.length;
    return true;
}

bool readEntry(u16 startPage, FileEntry* entry, u16* nextPage) {
    if (!entry || !nextPage || startPage < kFirstDataPage || startPage >= kReservedPage) return false;
    u8 bytes[kPageSize];
    if (!readPage(startPage, bytes)) return false;
    if (!utility::isDirectoryChar(bytes[0]) || !utility::isLowerLetter(bytes[1])) return false;
    entry->parent = bytes[0];
    entry->name = bytes[1];
    entry->startPage = startPage;
    entry->length = 0;
    bool padding = false;
    u16 cursor = startPage;
    for (;;) {
        u8 firstSlot = cursor == startPage ? static_cast<u8>(kPageSize - kHeaderPayloadBytes) : 1;
        for (u8 slot = firstSlot; slot < kPageSize; ++slot) {
            if (bytes[slot] == kErasedByte) padding = true;
            else {
                if (padding) return false;
                ++entry->length;
            }
        }
        ++cursor;
        if (cursor >= kReservedPage) break;
        if (!readPage(cursor, bytes)) return false;
        if (bytes[0] != kErasedByte || bytes[1] == kErasedByte) break;
    }
    entry->pages = static_cast<u16>(cursor - startPage);
    if (entry->length > kMaxFileBytes || pagesForLength(entry->length) != entry->pages) return false;
    *nextPage = cursor;
    return true;
}

u16 largestFreeRun() {
    u16 largest = 0;
    u16 run = 0;
    for (u16 page = kFirstDataPage; page < kReservedPage; ++page) {
        if (isFreePage(page)) {
            ++run;
            if (run > largest) largest = run;
        } else run = 0;
    }
    return largest;
}

bool findAllocation(u16 needed, u16* startPage) {
    if (!needed || !startPage || needed > kDataPageCount) return false;
    u16 run = 0;
    for (u16 page = kFirstDataPage; page < kReservedPage; ++page) {
        run = isFreePage(page) ? static_cast<u16>(run + 1) : 0;
        if (run == needed) {
            *startPage = static_cast<u16>(page + 1 - run);
            return true;
        }
    }
    return false;
}

bool eraseRegion(u16 startPage, u16 pages) {
    if (startPage < kFirstDataPage || static_cast<u32>(startPage) + pages > kReservedPage) return false;
    const u8 erased[kPageSize] = {kErasedByte, kErasedByte, kErasedByte, kErasedByte};
    for (u16 index = 0; index < pages; ++index) {
        if (!writePage(static_cast<u16>(startPage + index), erased)) return false;
    }
    return true;
}

bool writeRecord(u16 startPage, u16 allocationPages, const storage::Path& path,
                 const u8* data, u16 length) {
    if (length > kMaxFileBytes || !validPayload(data, length)) return false;
    u16 required = pagesForLength(length);
    if (required > allocationPages || startPage < kFirstDataPage) return false;
    if (static_cast<u32>(startPage) + allocationPages > kReservedPage) return false;
    u16 consumed = 0;
    for (u16 page = 0; page < required; ++page) {
        u8 bytes[kPageSize];
        u8 firstSlot = 1;
        if (!page) {
            bytes[0] = path.parent;
            bytes[1] = path.name;
            firstSlot = static_cast<u8>(kPageSize - kHeaderPayloadBytes);
        } else bytes[0] = kErasedByte;
        for (u8 slot = firstSlot; slot < kPageSize; ++slot) {
            bytes[slot] = consumed < length ? data[consumed++] : kErasedByte;
        }
        if (!writePage(static_cast<u16>(startPage + page), bytes)) return false;
    }
    return eraseRegion(static_cast<u16>(startPage + required), static_cast<u16>(allocationPages - required));
}

}
}
