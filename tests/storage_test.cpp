#include "wander/storage.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
unsigned checks = 0;
#define CHECK(condition) do { ++checks; if (!(condition)) { \
  std::fprintf(stderr, "storage check failed at line %d: %s\n", __LINE__, #condition); \
  std::exit(1); } } while (false)

using Payload = std::array<uint8_t, wander::kSaveSize>;
using Record = std::array<uint8_t, wander::storage::kRecordSize>;

uint32_t crc32(const uint8_t* data, size_t count) {
  uint32_t value = 0xffffffffu;
  for (size_t i = 0; i < count; ++i) {
    value ^= data[i];
    for (unsigned j = 0; j < 8; ++j)
      value = (value >> 1) ^ ((value & 1u) ? 0xedb88320u : 0u);
  }
  return ~value;
}
void write32(uint8_t* data, uint32_t value) {
  for (unsigned i = 0; i < 4; ++i) data[i] = uint8_t(value >> (8 * i));
}
void repairOuter(Record& record) {
  write32(record.data() + record.size() - 4, crc32(record.data(), record.size() - 4));
}
Payload payload(uint32_t seed) {
  wander::Campaign campaign;
  campaign.newJourney(seed);
  Payload result{};
  CHECK(campaign.serialize(result.data(), result.size()) == result.size());
  return result;
}
Record record(const Payload& payload, uint32_t sequence) {
  Record result{};
  CHECK(wander::storage::encodeRecord(result.data(), result.size(), payload.data(), sequence) == result.size());
  return result;
}
void rejectsUnchanged(const uint8_t* data, size_t size) {
  Payload output;
  output.fill(0xa5);
  const Payload before = output;
  uint32_t sequence = 0x12345678u;
  CHECK(!wander::storage::decodeRecord(data, size, output.data(), sequence));
  CHECK(output == before);
  CHECK(sequence == 0x12345678u);
}
void chosen(const Record& a, const Record& b, unsigned expected, uint32_t sequence,
            const Payload& payload) {
  Payload output{};
  uint32_t found = 0xfeedfaceu;
  unsigned slot = 33;
  CHECK(wander::storage::newestRecord(a.data(), a.size(), b.data(), b.size(), output.data(), found, slot));
  CHECK(slot == expected);
  CHECK(found == sequence);
  CHECK(output == payload);
}
} // namespace

int main() {
  using namespace wander;
  using namespace wander::storage;
  const Payload first = payload(101), second = payload(202), third = payload(303);
  const Record a = record(first, 8), b = record(second, 9);
  Payload output{};
  uint32_t sequence = 0;
  CHECK(kRecordSize == 192 && kHiddenRecordSize == 176 && kFarRecordSize == 144 && kLegacyRecordSize == 96);
  CHECK(decodeRecord(a.data(), a.size(), output.data(), sequence));
  CHECK(sequence == 8 && output == first);
  chosen(a, b, 1, 9, second);
  chosen(b, a, 0, 9, second);

  // Every bit is protected, including the sequence used to pick a slot.
  for (size_t byte = 0; byte < a.size(); ++byte) {
    for (unsigned bit = 0; bit < 8; ++bit) {
      Record corrupt = a;
      corrupt[byte] ^= uint8_t(1u << bit);
      rejectsUnchanged(corrupt.data(), corrupt.size());
      chosen(corrupt, b, 1, 9, second);
    }
  }
  for (size_t size = 0; size < a.size(); ++size) rejectsUnchanged(a.data(), size);
  rejectsUnchanged(a.data(), a.size() + 1);
  rejectsUnchanged(nullptr, kRecordSize);
  rejectsUnchanged(nullptr, 0);

  Record malformed = a;
  malformed[4] = kSaveVersion + 1; repairOuter(malformed); rejectsUnchanged(malformed.data(), malformed.size());
  malformed = a; malformed[6] = 95; repairOuter(malformed); rejectsUnchanged(malformed.data(), malformed.size());
  malformed = a; malformed[0] = 'X'; repairOuter(malformed); rejectsUnchanged(malformed.data(), malformed.size());
  malformed = a; malformed[12 + 28] = 255;
  write32(malformed.data() + 12 + kSaveSize - 4, crc32(malformed.data() + 12, kSaveSize - 4));
  repairOuter(malformed); rejectsUnchanged(malformed.data(), malformed.size());

  // Truncated output or invalid payload never damages a previous record.
  for (size_t capacity = 0; capacity < kRecordSize; ++capacity) {
    Record buffer = a;
    CHECK(encodeRecord(buffer.data(), capacity, second.data(), 10) == 0);
    CHECK(buffer == a);
  }
  Payload invalid = first; invalid[8] ^= 1;
  Record buffer = a;
  CHECK(encodeRecord(buffer.data(), buffer.size(), invalid.data(), 10) == 0);
  CHECK(buffer == a);
  CHECK(encodeRecord(nullptr, kRecordSize, first.data(), 10) == 0);
  CHECK(encodeRecord(buffer.data(), buffer.size(), nullptr, 10) == 0);

  // In-place encoding/decoding is defined, with bounds preserved.
  std::array<uint8_t, kRecordSize + 2> inPlace{};
  inPlace.front() = 0x4a; inPlace.back() = 0xb3;
  std::memcpy(inPlace.data() + 1, first.data(), first.size());
  CHECK(encodeRecord(inPlace.data() + 1, kRecordSize, inPlace.data() + 1, 777) == kRecordSize);
  CHECK(decodeRecord(inPlace.data() + 1, kRecordSize, inPlace.data() + 1, sequence));
  CHECK(sequence == 777 && std::memcmp(inPlace.data() + 1, first.data(), first.size()) == 0);
  CHECK(inPlace.front() == 0x4a && inPlace.back() == 0xb3);

  // Sequence wrap is normal, and ties/half-range ambiguity are deterministic.
  chosen(record(first, 0xffffffffu), record(second, 0), 1, 0, second);
  chosen(record(first, 0), record(second, 0xffffffffu), 0, 0, first);
  chosen(record(first, 0xfffffffeu), record(second, 0xffffffffu), 1, 0xffffffffu, second);
  chosen(record(first, 42), record(second, 42), 0, 42, first);
  chosen(record(first, 0), record(second, 0x80000000u), 0, 0, first);
  chosen(record(first, 0x80000000u), record(second, 0), 0, 0x80000000u, first);

  unsigned slot = 99;
  CHECK(newestRecord(nullptr, 0, b.data(), b.size(), output.data(), sequence, slot));
  CHECK(output == second && sequence == 9 && slot == 1);
  CHECK(newestRecord(a.data(), a.size(), nullptr, 0, output.data(), sequence, slot));
  CHECK(output == first && sequence == 8 && slot == 0);
  const Payload unchanged = output;
  CHECK(!newestRecord(nullptr, 0, nullptr, 0, output.data(), sequence, slot));
  CHECK(output == unchanged && sequence == 8 && slot == 0);
  CHECK(!newestRecord(a.data(), a.size(), b.data(), b.size(), nullptr, sequence, slot));

  // Simulate loss of power at every byte while overwriting the older slot.
  // The other slot always recovers, until the whole new record is present.
  const Record old = record(first, 0), current = record(second, 1), next = record(third, 2);
  for (size_t cut = 0; cut <= kRecordSize; ++cut) {
    Record torn = old;
    std::memcpy(torn.data(), next.data(), cut);
    const bool fullyWritten = torn == next;
    chosen(torn, current, fullyWritten ? 0 : 1, fullyWritten ? 2 : 1, fullyWritten ? third : second);
    // APIs may also expose the partially written length or a missing key.
    CHECK(newestRecord(next.data(), cut, current.data(), current.size(), output.data(), sequence, slot));
    CHECK(sequence == (cut == kRecordSize ? 2u : 1u));
  }

  std::printf("PASS: %u storage checks; all %zu single-bit corruptions, every torn-write boundary, CRC/semantic rejection and sequence wrap\n", checks, kRecordSize * 8);
}
