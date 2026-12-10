#include "wander/storage.h"

#include <cstring>

namespace wander::storage {
namespace {

uint16_t read16(const uint8_t* input) {
  return uint16_t(input[0]) | (uint16_t(input[1]) << 8);
}
uint32_t read32(const uint8_t* input) {
  return uint32_t(input[0]) | (uint32_t(input[1]) << 8) |
         (uint32_t(input[2]) << 16) | (uint32_t(input[3]) << 24);
}
void write16(uint8_t* output, uint16_t value) {
  output[0] = uint8_t(value); output[1] = uint8_t(value >> 8);
}
void write32(uint8_t* output, uint32_t value) {
  for (unsigned n = 0; n < 4; ++n) output[n] = uint8_t(value >> (n * 8));
}
uint32_t crc32(const uint8_t* data, size_t size) {
  uint32_t crc = 0xffffffffu;
  for (size_t n = 0; n < size; ++n) {
    crc ^= data[n];
    for (unsigned bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}
bool inspect(const uint8_t* record, size_t size, uint32_t& sequence) {
  if (!record || (size != kRecordSize && size != kFarRecordSize && size != kHiddenRecordSize && size != kLegacyRecordSize)) return false;
  const unsigned version = size == kLegacyRecordSize ? 1 : size == kFarRecordSize ? 2 : size==kHiddenRecordSize ? 3 : kSaveVersion;
  if (std::memcmp(record, "WDRJ", 4) != 0 ||
      read16(record + 4) != version || read16(record + 6) != size ||
      read32(record + size - 4) != crc32(record, size - 4)) return false;
  Campaign candidate;
  if (!candidate.deserialize(record + 12, size - 16)) return false;
  sequence = read32(record + 8);
  return true;
}
bool moreRecent(uint32_t candidate, uint32_t baseline) {
  const uint32_t distance = candidate - baseline;
  return distance != 0 && distance < 0x80000000u;
}

} // namespace

size_t encodeRecord(uint8_t* output, size_t capacity, const uint8_t* payload,
                    uint32_t sequence) {
  if (!output || !payload || capacity < kRecordSize) return 0;
  Campaign candidate;
  if (!candidate.deserialize(payload, kSaveSize)) return 0;
  // Keep overlapping/in-place encode well-defined, including an output whose
  // header would otherwise overwrite the beginning of the source payload.
  uint8_t copy[kSaveSize];
  std::memcpy(copy, payload, kSaveSize);
  std::memcpy(output, "WDRJ", 4);
  write16(output + 4, kSaveVersion); write16(output + 6, uint16_t(kRecordSize));
  write32(output + 8, sequence);
  std::memcpy(output + 12, copy, kSaveSize);
  write32(output + kRecordSize - 4, crc32(output, kRecordSize - 4));
  return kRecordSize;
}

size_t encodeLegacyRecord(uint8_t* output, size_t capacity,
                          const uint8_t* legacyPayload, uint32_t sequence) {
  if (!output || !legacyPayload || capacity < kLegacyRecordSize) return 0;
  Campaign candidate;
  if (!candidate.deserialize(legacyPayload, kLegacySaveSize)) return 0;
  uint8_t copy[kLegacySaveSize];
  std::memcpy(copy, legacyPayload, sizeof copy);
  std::memcpy(output, "WDRJ", 4);
  write16(output + 4, 1); write16(output + 6, uint16_t(kLegacyRecordSize));
  write32(output + 8, sequence);
  std::memcpy(output + 12, copy, sizeof copy);
  write32(output + kLegacyRecordSize - 4, crc32(output, kLegacyRecordSize - 4));
  return kLegacyRecordSize;
}

size_t encodeFarRecord(uint8_t* output, size_t capacity,
                      const uint8_t* farPayload, uint32_t sequence) {
  if (!output || !farPayload || capacity < kFarRecordSize) return 0;
  Campaign candidate;
  if (!candidate.deserialize(farPayload, kFarSaveSize)) return 0;
  uint8_t copy[kFarSaveSize];
  std::memcpy(copy, farPayload, sizeof copy);
  std::memcpy(output, "WDRJ", 4);
  write16(output + 4, 2); write16(output + 6, uint16_t(kFarRecordSize));
  write32(output + 8, sequence);
  std::memcpy(output + 12, copy, sizeof copy);
  write32(output + kFarRecordSize - 4, crc32(output, kFarRecordSize - 4));
  return kFarRecordSize;
}
size_t encodeHiddenRecord(uint8_t* output, size_t capacity,
                      const uint8_t* hiddenPayload, uint32_t sequence) {
  if (!output || !hiddenPayload || capacity < kHiddenRecordSize) return 0;
  Campaign candidate;
  if (!candidate.deserialize(hiddenPayload, kHiddenSaveSize)) return 0;
  uint8_t copy[kHiddenSaveSize];
  std::memcpy(copy, hiddenPayload, sizeof copy);
  std::memcpy(output, "WDRJ", 4);
  write16(output + 4, 3); write16(output + 6, uint16_t(kHiddenRecordSize));
  write32(output + 8, sequence);
  std::memcpy(output + 12, copy, sizeof copy);
  write32(output + kHiddenRecordSize - 4, crc32(output, kHiddenRecordSize - 4));
  return kHiddenRecordSize;
}

bool decodeRecord(const uint8_t* record, size_t size, uint8_t* payloadOutput,
                  uint32_t& sequenceOutput) {
  if (!payloadOutput) return false;
  uint32_t sequence;
  if (!inspect(record, size, sequence)) return false;
  Campaign candidate;
  if (!candidate.deserialize(record + 12, size - 16)) return false;
  // The complete candidate is validated before writing, including for an
  // overlapping input/output buffer and an expanding legacy decode.
  uint8_t canonical[kSaveSize];
  if (candidate.serialize(canonical, sizeof canonical) != kSaveSize) return false;
  std::memmove(payloadOutput, canonical, sizeof canonical);
  sequenceOutput = sequence;
  return true;
}

bool newestRecord(const uint8_t* a, size_t aSize, const uint8_t* b, size_t bSize,
                  uint8_t* payloadOutput, uint32_t& sequenceOutput,
                  unsigned& slotOutput) {
  if (!payloadOutput) return false;
  uint32_t sequenceA = 0, sequenceB = 0;
  const bool validA = inspect(a, aSize, sequenceA), validB = inspect(b, bSize, sequenceB);
  if (!validA && !validB) return false;
  const unsigned slot = validB && (!validA || moreRecent(sequenceB, sequenceA)) ? 1u : 0u;
  const uint8_t* selected = slot == 0 ? a : b;
  const uint32_t sequence = slot == 0 ? sequenceA : sequenceB;
  uint32_t decodedSequence = 0;
  if (!decodeRecord(selected, slot == 0 ? aSize : bSize,
                    payloadOutput, decodedSequence)) return false;
  sequenceOutput = sequence;
  slotOutput = slot;
  return true;
}

} // namespace wander::storage
