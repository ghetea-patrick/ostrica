#pragma once

#include "storage.h"

namespace ostrica {
namespace paths {

using storage::Path;

constexpr u8 kRoot = '/';
constexpr u8 kHome = '~';

u8 current();
u8 parent();
void reset(u8 directory = kHome);
void refresh();
bool directory(const char* text, u8& result);
Status lookup(const char* text, u8& result);
Status change(const char* text);
Status resolve(const char* text, Path& path);
Status open(const char* text, storage::FileEntry& file);
Status remove(const char* text, u8& name);
Status transfer(const char* source, const char* target, storage::Transfer kind, u8& name);

}
}
