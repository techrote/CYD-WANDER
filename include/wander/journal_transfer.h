#pragma once

#include "wander/storage.h"
#include <cstdint>

namespace wander::journal_transfer {

enum class Command : uint8_t { None, Export, Import, Error };
enum class Error : uint8_t {
  None, UnknownCommand, InvalidHex, InvalidLength, InvalidJournal, LineTooLong
};

// Owner-invoked line protocol: EXPORT\n or IMPORT <192/288/352 hex digits>\n.
// CRLF is accepted. A malformed line is discarded through its final LF;
// embedded command-looking suffixes are never executed independently.
// The parser owns no I/O, storage writes or Game state and never allocates.
class Parser {
 public:
  Parser() { reset(); }
  Command feed(char byte);
  void reset();
  Error error() const { return error_; }
  // Available after an Import result, valid until the next feed/reset. This
  // is a canonical current payload, including when the input journal was v1.
  const uint8_t* payload() const { return command_==Command::Import?buffer_:nullptr; }
 private:
  uint8_t buffer_[storage::kRecordSize]{};
  uint16_t digits_=0;
  uint8_t prefix_=0;
  char first_=0;
  Error error_=Error::None;
  Command command_=Command::None;
  bool carriage_=false,complete_=false;
};

const char* errorText(Error error);
static_assert(sizeof(Parser)<=storage::kRecordSize+8,"Serial transfer parser must remain bounded");

} // namespace wander::journal_transfer
