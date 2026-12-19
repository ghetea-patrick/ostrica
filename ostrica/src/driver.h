#pragma once

#include "scramble.h"

namespace ostrica {
namespace driver {

using Block = aes::Block;
constexpr u8 kBlockBytes = aes::kSize;
constexpr u8 kBlockCount = scramble::kBlocks;

bool readByte(u16 address, u8* value);
bool writeByte(u16 address, u8 value);
bool writeBytes(u16 address, const u8* values, u8 length);

bool lmoActive();
bool beginLmo(const scramble::Key& key);
void close();
bool initializeDisk(const u8 (&header)[config::kMetadataBytes]);
Salt physicalSalt();
bool replaceSalt(Salt salt);
bool readBlock(u8 number, Block& data, const scramble::Key* key);
bool convert(const scramble::Key& key, scramble::Direction direction);
bool loadWriteCount();
bool checkpoint();
bool takeWearWarning();
u32 reportedWrites();

}
}
