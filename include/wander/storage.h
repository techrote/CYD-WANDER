#pragma once

#include "wander/campaign.h"

namespace wander::storage {

// Version 4: 12-byte header, 176-byte campaign, 4-byte envelope CRC.
// Version 1, 2 and 3 journals remain readable. Decoding always returns a canonical
// current payload, so callers never reinterpret legacy offsets or padding.
constexpr size_t kRecordSize = 12 + kSaveSize + 4;
constexpr size_t kLegacyRecordSize = 96;
constexpr size_t kFarRecordSize = 144;
constexpr size_t kHiddenRecordSize = 176;

// Each payload buffer must hold kSaveSize bytes. Returns kRecordSize or zero.
// The campaign payload is validated before any output is changed.
size_t encodeRecord(uint8_t* output, size_t capacity, const uint8_t* payload,
                    uint32_t sequence);

// Explicit original-journey recovery export. The caller must deliberately use
// Campaign::serializeLegacy; this function never silently discards new state.
size_t encodeLegacyRecord(uint8_t* output, size_t capacity,
                          const uint8_t* legacyPayload, uint32_t sequence);

// Deliberate Far Lanterns recovery export, paired with serializeFarLanterns.
size_t encodeFarRecord(uint8_t* output, size_t capacity,
                      const uint8_t* farPayload, uint32_t sequence);

size_t encodeHiddenRecord(uint8_t* output, size_t capacity,
                         const uint8_t* hiddenPayload, uint32_t sequence);

// Accepts exact 96/v1, 144/v2, 176/v3 and 192/v4 records and migrates atomically.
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
