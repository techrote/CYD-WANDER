#pragma once

#include "wander/campaign.h"

namespace wander::storage {

// Fixed little-endian journal envelope: 12-byte header, the 80-byte campaign
// payload and a CRC32 over the complete preceding 92 bytes. No struct ABI leaks.
constexpr size_t kRecordSize = 12 + kSaveSize + 4;

// Each payload buffer must hold kSaveSize bytes. Returns kRecordSize or zero.
// The campaign payload is validated before any output is changed.
size_t encodeRecord(uint8_t* output, size_t capacity, const uint8_t* payload,
                    uint32_t sequence);

// Checks the outer header/CRC and inner campaign CRC/semantics. Failure leaves
// payloadOutput and sequenceOutput completely unchanged.
bool decodeRecord(const uint8_t* record, size_t size, uint8_t* payloadOutput,
                  uint32_t& sequenceOutput);

// Chooses the newest valid slot, accepting one missing or torn record. Sequence
// order uses unsigned wrap arithmetic; alternating saves differ by one. Equal
// sequences and the exactly-half-range ambiguity deterministically prefer a.
// Failure leaves all three outputs unchanged. slotOutput is zero or one.
bool newestRecord(const uint8_t* a, size_t aSize, const uint8_t* b, size_t bSize,
                  uint8_t* payloadOutput, uint32_t& sequenceOutput,
                  unsigned& slotOutput);

} // namespace wander::storage
