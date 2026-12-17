#include "memory.h"
#include "driver.h"
#include "paths.h"
#include "safe.h"
#include "storage.h"
#include "view.h"

namespace ostrica {
namespace memory {

namespace {

using scramble::Direction;
using scramble::Key;
using scramble::Salt;

Status mount(Salt salt, Status success) {
    if (!storage::mount(salt)) {
        safe::enter();
        return Status::VolumeInvalid;
    }
    paths::reset();
    return success;
}

Status checkKey(const Key& key, Salt salt, bool inspect) {
    aes::Block block;
    if (!driver::readBlock(0, block, &key)) return Status::IoError;
    bool match = block.bytes[0] == salt.first && block.bytes[1] == salt.second;
    aes::erase(&block, sizeof(block));
    if (!match) return Status::KeyMismatch;
    if (inspect) return Status::Ok;
    if (!driver::readBlock(scramble::kBlocks - 1, block, &key)) return Status::IoError;
    bool intact = true;
    for (u8 i = aes::kSize - config::kPageSize; i < aes::kSize; ++i) {
        if (block.bytes[i] != config::kErasedByte) intact = false;
    }
    aes::erase(&block, sizeof(block));
    return intact ? Status::Ok : Status::VolumeInvalid;
}

Status apply(Action action, const Key& key, Salt salt) {
    if (action == Action::Inspect) return view::disk(&key);
    if (action == Action::Use && driver::locked()) return Status::UsingLocked;
    safe::enter();
    if (action == Action::Use) {
        driver::useLocked(key);
        return mount(salt, Status::UsingLocked);
    }
    if (!driver::convert(key, Direction::Unlock)) return Status::IoError;
    return mount(salt, Status::Unlocked);
}

}

Status lock(const char* password) {
    Key key;
    Status status = scramble::derive(password, driver::physicalSalt(), key);
    if (status != Status::Ok) return status;
    safe::enter();
    bool ok = driver::convert(key, Direction::Lock);
    aes::erase(&key, sizeof(key));
    return ok ? Status::Locked : Status::IoError;
}

Status access(Action action, const char* password, const char* text) {
    if (action != Action::Use && action != Action::Inspect && action != Action::Unlock) {
        return Status::InvalidArgument;
    }
    Salt salt;
    Status status = scramble::parseSalt(text, salt);
    if (status != Status::Ok) return status;
    Key key;
    status = scramble::derive(password, salt, key);
    if (status == Status::Ok) status = checkKey(key, salt, action == Action::Inspect);
    if (status == Status::Ok) status = apply(action, key, salt);
    aes::erase(&key, sizeof(key));
    return status;
}

Status openPlain(const char* text) {
    if (!text) return Status::MissingArgument;
    Salt salt;
    Status status = scramble::parseSalt(text, salt);
    if (status != Status::Ok) return status;
    Salt raw = driver::physicalSalt();
    if (driver::locked() || raw.first != salt.first || raw.second != salt.second) return Status::SaltMismatch;
    return storage::mounted() ? Status::Ready : mount(salt, Status::Ready);
}

Status setSalt(const char* text) {
    Salt salt;
    Status status = scramble::parseSalt(text, salt);
    if (status != Status::Ok) return status;
    if (driver::locked()) safe::enter();
    if (!driver::replaceSalt(salt)) {
        safe::enter();
        return Status::IoError;
    }
    return storage::mounted() ? Status::SaltSet : mount(salt, Status::SaltSet);
}

}
}
