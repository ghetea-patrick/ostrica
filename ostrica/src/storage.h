#pragma once

#include "scramble.h"

namespace ostrica {
namespace storage {

struct Path {
    u8 parent;
    u8 name;
};

struct FileEntry {
    u8 parent = 0;
    u8 name = 0;
    u16 startPage = 0;
    u16 pages = 0;
    u16 length = 0;
};

bool init();
bool mount(scramble::Salt expected);
bool format(scramble::Salt salt = scramble::kDefaultSalt);
void unmount();
bool mounted();

u16 fileCount();
u16 livePageCount();
u16 freePageCount();
u32 directoryMask();
u32 fileMask(u8 directory);
bool directoryExists(u8 directory);
Status makeDirectory(u8 directory);
Status removeDirectory(u8 directory);
Status renameDirectory(u8 oldName, u8 newName);

bool nextFile(u16& cursor, FileEntry* entry);
bool findFile(const Path& path, FileEntry& result);
Status validate(const Path& path);
Status classify(const FileEntry& entry, bool& text);
Status getFile(const Path& path, FileEntry& entry);
Status writeFile(const Path& path, const u8* data, u16 length);
Status createFile(const Path& path);
Status deleteFile(const Path& path);
enum class Transfer : u8 { Move, Copy };
Status transfer(const Path& from, const Path& to, Transfer kind);

}
}
