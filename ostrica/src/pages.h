#pragma once

#include "storage.h"

namespace ostrica {
namespace pages {

using storage::FileEntry;

bool isFreePage(u16 page);
bool isFreeRange(u16 startPage, u16 pages);
u16 largestFreeRun();
bool findAllocation(u16 needed, u16* startPage);
bool eraseRegion(u16 startPage, u16 pages);
bool validPayload(const u8* data, u16 length);
u16 pagesForLength(u16 length);
bool readProgramByte(u16 startPage, u16 index, u8* value);
bool readFileByte(const FileEntry& entry, u16 index, u8* value);
bool readFile(const FileEntry& entry, u8* data, u16 capacity, u16* length);
bool readEntry(u16 startPage, FileEntry* entry, u16* nextPage);
bool writeRecord(u16 startPage, u16 allocationPages, const storage::Path& path,
                 const u8* data, u16 length);

}
}
