#include "paths.h"
#include "utility.h"
#include <string.h>

namespace ostrica {
namespace paths {

namespace {

u8 working = kHome;

u8 fileParent(u8 directory) {
    return directory == kRoot ? kHome : directory;
}

bool folderName(const char* text, size_t size, u8& result) {
    if (size == 1) {
        if (text[0] == '.') result = current();
        else if (text[0] == '/' || utility::isDirectoryChar(text[0])) result = static_cast<u8>(text[0]);
        else return false;
        return true;
    }
    if (size != 2) return false;
    if (text[0] == '.' && text[1] == '.') result = parent();
    else if (text[0] == '/' && utility::isUpperLetter(text[1])) result = static_cast<u8>(text[1]);
    else return false;
    return true;
}

bool file(const char* text, Path& path) {
    if (!text || !*text) return false;
    size_t size = strlen(text);
    char name = text[size - 1];
    if (!utility::isLowerLetter(name)) return false;

    u8 folder = current();
    if (size > 1) {
        if (text[size - 2] != '/') return false;
        if (size == 2) folder = kRoot;
        else {
            if (size == 3 && text[0] == '/') return false;
            if (!folderName(text, size - 2, folder)) return false;
        }
    }
    path = {fileParent(folder), static_cast<u8>(name)};
    return true;
}

}

u8 current() {
    return working;
}

u8 parent() {
    return kRoot;
}

void reset(u8 directory) {
    working = directory;
}

void refresh() {
    if (working != kRoot && !storage::directoryExists(working)) working = kRoot;
}

bool directory(const char* text, u8& result) {
    return text && folderName(text, strlen(text), result);
}

Status lookup(const char* text, u8& result) {
    if (!directory(text, result)) return Status::InvalidPath;
    return result == kRoot || storage::directoryExists(result) ? Status::Ok : Status::DirectoryNotFound;
}

Status change(const char* text) {
    u8 next = kHome;
    Status status = text ? lookup(text, next) : Status::Ok;
    if (status == Status::Ok) working = next;
    return status;
}

Status resolve(const char* text, Path& path) {
    return file(text, path) ? storage::validate(path) : Status::InvalidPath;
}

Status open(const char* text, storage::FileEntry& entry) {
    Path path;
    return file(text, path) ? storage::getFile(path, entry) : Status::InvalidPath;
}

Status remove(const char* text, u8& name) {
    Path path;
    if (file(text, path)) {
        name = path.name;
        return storage::deleteFile(path);
    }
    return directory(text, name) ? storage::removeDirectory(name) : Status::InvalidPath;
}

Status transfer(const char* source, const char* target, storage::Transfer kind, u8& name) {
    Path from, to;
    if (file(source, from)) {
        u8 folder;
        if (directory(target, folder)) to = {fileParent(folder), from.name};
        else if (!file(target, to)) return Status::InvalidPath;
        name = to.name;
        return storage::transfer(from, to, kind);
    }
    u8 oldName;
    if (kind == storage::Transfer::Copy || !directory(source, oldName) || !directory(target, name)) {
        return Status::InvalidPath;
    }
    Status status = storage::renameDirectory(oldName, name);
    if (status == Status::Ok && current() == oldName) working = name;
    return status;
}

}
}
