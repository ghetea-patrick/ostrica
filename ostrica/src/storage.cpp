#include "storage.h"
#include "driver.h"
#include "kernel.h"
#include "pages.h"
#include "utility.h"
#include "workspace.h"

namespace ostrica {
namespace storage {

using namespace config;

namespace {

u16 files = 0;
u16 usedPages = 0;
u16 endPage = kFirstDataPage;
bool ready = false;

bool readGhostStack(u8* stack, u8* count) {
    if (!stack || !count) return false;
    *count = 0;
    bool emptySeen = false;
    for (u8 index = 0; index < kMaxGhostDirectories; ++index) {
        u8 value = 0;
        if (!driver::readByte(kGhostStackAddress + index, &value)) return false;
        stack[index] = value;
        if (value == kErasedByte) {
            emptySeen = true;
            continue;
        }
        if (emptySeen || !utility::isDirectoryChar(value)) return false;
        for (u8 prior = 0; prior < index; ++prior) {
            if (stack[prior] == value) return false;
        }
        ++*count;
    }
    return true;
}

bool writeGhostStack(const u8* stack, u8 count) {
    if (!stack || count > kMaxGhostDirectories) return false;
    u8 bytes[kMaxGhostDirectories];
    for (u8 index = 0; index < kMaxGhostDirectories; ++index) {
        bytes[index] = index < count ? stack[index] : kErasedByte;
    }
    return driver::writeBytes(kGhostStackAddress, bytes, sizeof(bytes));
}

bool removeGhostDirectory(u8 directory) {
    u8 stack[kMaxGhostDirectories];
    u8 count = 0;
    if (!readGhostStack(stack, &count)) return false;
    for (u8 index = 0; index < count; ++index) {
        if (stack[index] != directory) continue;
        for (u8 next = index + 1; next < count; ++next) stack[next - 1] = stack[next];
        return writeGhostStack(stack, static_cast<u8>(count - 1));
    }
    return true;
}

bool scan() {
    ready = false;
    files = 0;
    usedPages = 0;
    endPage = kFirstDataPage;
    u8 ghostStack[kMaxGhostDirectories];
    u8 ghostCount = 0;
    if (!readGhostStack(ghostStack, &ghostCount) || !pages::isFreePage(kReservedPage)) return false;
    u8 seen[(kDirectoryCount * kFileNamesPerDirectory + 7) / 8] = {};
    u16 page = kFirstDataPage;
    while (page < kReservedPage) {
        if (pages::isFreePage(page)) {
            ++page;
            continue;
        }
        FileEntry entry;
        u16 nextPage = 0;
        if (!pages::readEntry(page, &entry, &nextPage)) return false;
        for (u8 index = 0; index < ghostCount; ++index) {
            if (ghostStack[index] == entry.parent) return false;
        }
        u16 base = utility::directoryIndex(entry.parent) * kFileNamesPerDirectory;
        u16 key = static_cast<u16>(base + entry.name - 'a');
        u8 mask = static_cast<u8>(1U << (key % 8));
        if (seen[key / 8] & mask) return false;
        seen[key / 8] |= mask;
        ++files;
        usedPages = static_cast<u16>(usedPages + entry.pages);
        endPage = nextPage;
        page = nextPage;
    }
    ready = true;
    return true;
}

Status mutationFailed() {
    unmount();
    return Status::IoError;
}

Status finishMutation() {
    return scan() ? Status::Ok : mutationFailed();
}

}

void unmount() {
    ready = false;
    driver::setWearTracking(false);
}

bool mounted() {
    return ready;
}

u16 fileCount() {
    return files;
}

u16 livePageCount() {
    return usedPages;
}

bool nextFile(u16& cursor, FileEntry* entry) {
    if (!ready || !entry || cursor < kFirstDataPage) return false;
    while (cursor < endPage && pages::isFreePage(cursor)) ++cursor;
    if (cursor >= endPage) return false;
    u16 nextPage = 0;
    if (!pages::readEntry(cursor, entry, &nextPage)) return false;
    cursor = nextPage;
    return true;
}

bool findFile(const Path& path, FileEntry& result) {
    u16 cursor = kFirstDataPage;
    FileEntry entry;
    while (nextFile(cursor, &entry)) {
        if (entry.parent == path.parent && entry.name == path.name) {
            result = entry;
            return true;
        }
    }
    return false;
}

u32 fileMask(u8 directory) {
    u32 mask = 0;
    u16 cursor = kFirstDataPage;
    FileEntry entry;
    while (nextFile(cursor, &entry)) {
        if (entry.parent == directory) mask |= u32{1} << (entry.name - 'a');
    }
    return mask;
}

u32 directoryMask() {
    u32 mask = u32{1} << (kDirectoryCount - 1);
    if (!ready) return mask;
    u8 stack[kMaxGhostDirectories];
    u8 count = 0;
    if (readGhostStack(stack, &count)) {
        for (u8 index = 0; index < count; ++index) mask |= u32{1} << utility::directoryIndex(stack[index]);
    }
    u16 cursor = kFirstDataPage;
    FileEntry entry;
    while (nextFile(cursor, &entry)) mask |= u32{1} << utility::directoryIndex(entry.parent);
    return mask;
}

bool directoryExists(u8 directory) {
    if (directory == '~') return true;
    if (!ready || !utility::isUpperLetter(directory)) return false;
    u8 stack[kMaxGhostDirectories];
    u8 count = 0;
    if (readGhostStack(stack, &count)) {
        for (u8 index = 0; index < count; ++index) {
            if (stack[index] == directory) return true;
        }
    }
    return fileMask(directory) != 0;
}

u16 freePageCount() {
    return static_cast<u16>(kDataPageCount - usedPages);
}

bool format(scramble::Salt salt) {
    if (!scramble::validDigits(salt.first, salt.second)) return false;
    unmount();
    driver::forget();
    if (!driver::writeByte(kSignatureFirstAddress, kErasedByte)) return false;
    u8 stack[kMaxGhostDirectories] = {'~'};
    if (!writeGhostStack(stack, 1)) return false;
    for (u16 address = kMetadataBytes; address < kEepromSize; ++address) {
        if (!driver::writeByte(address, kErasedByte)) return false;
    }
    if (!driver::resetWriteCount()) return false;
    if (!driver::writeByte(kSignatureSecondAddress, salt.second) ||
        !driver::writeByte(kSignatureFirstAddress, salt.first)) return false;
    driver::setWearTracking(true);
    if (scan()) return true;
    unmount();
    return false;
}

bool mount(scramble::Salt expected) {
    unmount();
    u8 first, second;
    if (!driver::readByte(kSignatureFirstAddress, &first) ||
        !driver::readByte(kSignatureSecondAddress, &second)) return false;
    if (first != expected.first || second != expected.second) return false;
    if (scan() && driver::loadWriteCount()) return true;
    unmount();
    return false;
}

bool init() {
    unmount();
    driver::forget();
    u8 first;
    if (!driver::readByte(kSignatureFirstAddress, &first)) return false;
    if (first != kErasedByte) return mount(scramble::kDefaultSalt);
    for (u16 address = 1; address < kEepromSize; ++address) {
        u8 value;
        if (!driver::readByte(address, &value) || value != kErasedByte) return false;
    }
    return format();
}

Status validate(const Path& path) {
    if (!ready) return Status::IoError;
    if (!utility::isDirectoryChar(path.parent) || !utility::isLowerLetter(path.name)) {
        return Status::InvalidPath;
    }
    if (!directoryExists(path.parent)) return Status::DirectoryNotFound;
    return Status::Ok;
}

Status classify(const FileEntry& entry, bool& text) {
    text = true;
    for (u16 index = 0; index < entry.length; ++index) {
        u8 value = 0;
        if (!pages::readFileByte(entry, index, &value)) return Status::IoError;
        if (!utility::isTextByte(value)) {
            text = false;
            break;
        }
    }
    return Status::Ok;
}

Status getFile(const Path& path, FileEntry& entry) {
    Status status = validate(path);
    if (status != Status::Ok) return status;
    return findFile(path, entry) ? Status::Ok : Status::FileNotFound;
}

namespace {

enum class WriteMode : u8 { Replace, Create };

bool fits(const FileEntry& entry, u16 needed) {
    if (needed <= entry.pages) return true;
    return pages::isFreeRange(entry.startPage + entry.pages, needed - entry.pages);
}

Status save(const Path& path, const u8* data, u16 length, WriteMode mode) {
    Status status = validate(path);
    if (status != Status::Ok) return status;
    if (length > kMaxFileBytes) return Status::BufferFull;
    if (!pages::validPayload(data, length)) return Status::InvalidByte;
    FileEntry existing;
    bool exists = findFile(path, existing);
    if (exists && mode == WriteMode::Create) return Status::FileExists;
    if (exists && kernel::binaryInUse(existing.startPage)) return Status::FileBusy;
    u16 needed = pages::pagesForLength(length);
    u16 startPage = 0;
    u16 allocationPages = needed;
    bool inPlace = exists && fits(existing, needed);
    if (inPlace) {
        startPage = existing.startPage;
        allocationPages = needed > existing.pages ? needed : existing.pages;
    } else if (!pages::findAllocation(needed, &startPage)) {
        const u16 available = static_cast<u16>(freePageCount() + (exists ? existing.pages : 0));
        return available >= needed ? Status::StorageFragmented : Status::StorageFull;
    }
    if (!pages::writeRecord(startPage, allocationPages, path, data, length)) return mutationFailed();
    if (exists && !inPlace && !pages::eraseRegion(existing.startPage, existing.pages)) return mutationFailed();
    if (!removeGhostDirectory(path.parent)) return mutationFailed();
    return finishMutation();
}

}

Status writeFile(const Path& path, const u8* data, u16 length) {
    return save(path, data, length, WriteMode::Replace);
}

Status createFile(const Path& path) {
    return save(path, nullptr, 0, WriteMode::Create);
}

Status deleteFile(const Path& path) {
    FileEntry entry;
    Status status = getFile(path, entry);
    if (status != Status::Ok) return status;
    if (kernel::binaryInUse(entry.startPage)) return Status::FileBusy;
    if (!pages::eraseRegion(entry.startPage, entry.pages)) return mutationFailed();
    return finishMutation();
}

Status transfer(const Path& from, const Path& to, Transfer kind) {
    if (kind != Transfer::Copy && kind != Transfer::Move) return Status::InvalidArgument;
    FileEntry source;
    Status status = getFile(from, source);
    if (status != Status::Ok) return status;
    status = validate(to);
    if (status != Status::Ok) return status;
    if (from.parent == to.parent && from.name == to.name) return Status::SamePath;
    if (kind == Transfer::Copy) {
        u16 length = 0;
        if (!pages::readFile(source, workspace, kMaxFileBytes, &length)) return Status::IoError;
        return save(to, workspace, length, WriteMode::Create);
    }
    FileEntry target;
    if (findFile(to, target)) return Status::FileExists;
    if (kernel::binaryInUse(source.startPage)) return Status::FileBusy;
    u16 address = static_cast<u16>(source.startPage * kPageSize);
    const u8 header[] = {to.parent, to.name};
    if (!driver::writeBytes(address, header, sizeof(header)) || !removeGhostDirectory(to.parent)) {
        return mutationFailed();
    }
    return finishMutation();
}

Status makeDirectory(u8 directory) {
    if (!ready) return Status::IoError;
    if (directory == '/' || directory == '~') return Status::DirectoryExists;
    if (!utility::isUpperLetter(directory)) return Status::InvalidArgument;
    if (directoryExists(directory)) return Status::DirectoryExists;
    u8 stack[kMaxGhostDirectories];
    u8 count = 0;
    if (!readGhostStack(stack, &count)) return Status::IoError;
    if (count >= kMaxGhostDirectories) return Status::GhostFull;
    stack[count++] = directory;
    if (!writeGhostStack(stack, count)) return mutationFailed();
    return finishMutation();
}

Status removeDirectory(u8 directory) {
    if (!ready) return Status::IoError;
    if (directory == '/' || directory == '~') return Status::DirectoryProtected;
    if (!directoryExists(directory)) return Status::DirectoryNotFound;
    if (fileMask(directory)) return Status::DirectoryNotEmpty;
    if (!removeGhostDirectory(directory)) return mutationFailed();
    return finishMutation();
}

Status renameDirectory(u8 oldName, u8 newName) {
    if (!ready) return Status::IoError;
    if (oldName == '/' || oldName == '~' || newName == '/' || newName == '~') return Status::DirectoryProtected;
    if (!utility::isUpperLetter(oldName) || !utility::isUpperLetter(newName)) return Status::InvalidPath;
    if (!directoryExists(oldName)) return Status::DirectoryNotFound;
    if (oldName == newName) return Status::SamePath;
    if (directoryExists(newName)) return Status::DirectoryExists;
    u16 cursor = kFirstDataPage;
    FileEntry entry;
    while (nextFile(cursor, &entry)) {
        if (entry.parent == oldName && kernel::binaryInUse(entry.startPage)) return Status::FileBusy;
    }
    cursor = kFirstDataPage;
    while (nextFile(cursor, &entry)) {
        if (entry.parent != oldName) continue;
        u16 address = static_cast<u16>(entry.startPage * kPageSize);
        if (!driver::writeByte(address, newName)) return mutationFailed();
    }
    u8 stack[kMaxGhostDirectories];
    u8 count = 0;
    if (!readGhostStack(stack, &count)) return mutationFailed();
    for (u8 index = 0; index < count; ++index) {
        if (stack[index] == oldName) {
            stack[index] = newName;
            if (!writeGhostStack(stack, count)) return mutationFailed();
            break;
        }
    }
    return finishMutation();
}

}
}
