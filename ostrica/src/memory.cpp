#include "memory.h"
#include "clock.h"
#include "driver.h"
#include "paths.h"
#include "safe.h"
#include "storage.h"
#include "utility.h"
#include "view.h"

namespace ostrica {
namespace memory {

namespace {

using scramble::Direction;
using scramble::Key;

Status parseSalt(const char* text, Salt& salt) {
    salt = kDefaultSalt;
    if (!text) return Status::Ok;
    if (!utility::isDigit(text[0]) || !utility::isDigit(text[1]) || text[2]) return Status::SaltSyntax;
    Salt parsed = {static_cast<u8>(text[0] - '0'), static_cast<u8>(text[1] - '0')};
    if (!parsed.valid()) return Status::SaltZero;
    salt = parsed;
    return Status::Ok;
}

Status mount(Salt salt, Status success) {
    if (!storage::mount(salt)) {
        safe::enter();
        return Status::VolumeInvalid;
    }
    paths::reset();
    return success;
}

Status checkKey(const Key& key, Salt salt, Action action) {
    driver::Block block;
    if (!driver::readBlock(0, block, &key)) return Status::IoError;
    const Salt found = {
        block.bytes[config::kSignatureFirstAddress],
        block.bytes[config::kSignatureSecondAddress]
    };
    utility::wipe(&block, sizeof(block));
    if (!(found == salt)) return Status::KeyMismatch;
    if (action == Action::Inspect) return Status::Ok;
    if (!driver::readBlock(driver::kBlockCount - 1, block, &key)) return Status::IoError;
    bool intact = true;
    for (u8 i = driver::kBlockBytes - config::kPageSize; i < driver::kBlockBytes; ++i) {
        if (block.bytes[i] != config::kErasedByte) intact = false;
    }
    utility::wipe(&block, sizeof(block));
    return intact ? Status::Ok : Status::VolumeInvalid;
}

Status openChecked(Action action, const Key& key) {
    if (action == Action::Inspect) return view::disk(&key);
    if (action == Action::Use && driver::lmoActive()) return Status::UsingLocked;
    safe::enter();
    if (action == Action::Use) {
        return driver::beginLmo(key) ? Status::UsingLocked : Status::IoError;
    }
    return driver::convert(key, Direction::Unlock) ? Status::Unlocked : Status::IoError;
}

}

Status format(const char* text) {
    Salt salt;
    Status status = parseSalt(text, salt);
    if (status != Status::Ok) return status;
    safe::enter();
    if (!storage::format(salt)) return Status::IoError;
    system::clockInit();
    paths::reset();
    return Status::Ready;
}

Status lock(const char* password) {
    Key key;
    Status status = scramble::derive(password, driver::physicalSalt(), key);
    if (status != Status::Ok) return status;
    safe::enter();
    bool ok = driver::convert(key, Direction::Lock);
    utility::wipe(&key, sizeof(key));
    return ok ? Status::Locked : Status::IoError;
}

Status access(Action action, const char* password, const char* text) {
    if (action != Action::Use && action != Action::Inspect && action != Action::Decrypt) {
        return Status::InvalidArgument;
    }
    Salt salt;
    Status status = parseSalt(text, salt);
    if (status != Status::Ok) return status;
    Key key;
    status = scramble::derive(password, salt, key);
    if (status == Status::Ok) status = checkKey(key, salt, action);
    if (status == Status::Ok) status = openChecked(action, key);
    utility::wipe(&key, sizeof(key));
    if (status == Status::Unlocked || (status == Status::UsingLocked && !storage::mounted())) {
        return mount(salt, status);
    }
    return status;
}

Status openPlain(const char* text) {
    if (!text) return Status::MissingArgument;
    Salt salt;
    Status status = parseSalt(text, salt);
    if (status != Status::Ok) return status;
    if (driver::lmoActive() || !(driver::physicalSalt() == salt)) return Status::SaltMismatch;
    return storage::mounted() ? Status::Ready : mount(salt, Status::Ready);
}

Status setSalt(const char* text) {
    Salt salt;
    Status status = parseSalt(text, salt);
    if (status != Status::Ok) return status;
    if (driver::lmoActive()) safe::enter();
    if (!driver::replaceSalt(salt)) {
        safe::enter();
        return Status::IoError;
    }
    return storage::mounted() ? Status::SaltSet : mount(salt, Status::SaltSet);
}

}
}
