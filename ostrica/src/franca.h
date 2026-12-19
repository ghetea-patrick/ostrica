#pragma once

#include "errors.h"

namespace ostrica {
namespace franca {

struct Args {
    const char* first;
    const char* second;
};

enum class Turn : u8 { Schedule, AlreadyRan };

Turn dispatch(char* line);
bool mask(const char* line, u16 length);
Status receipt(Status status, char operation, u8 name);
u8 count();
u8 find(const char* name);
bool available(u8 index);
void printName(u8 index);

}
}
