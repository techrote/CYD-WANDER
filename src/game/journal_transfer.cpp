#include "wander/journal_transfer.h"

namespace wander::journal_transfer {
namespace {
int nibble(char c) {
  if(c>='0'&&c<='9')return c-'0';
  if(c>='a'&&c<='f')return c-'a'+10;
  if(c>='A'&&c<='F')return c-'A'+10;
  return -1;
}
}

void Parser::reset() {
  // Explicitly clear previous imported bytes, including the unused tail of a
  // normalized legacy journal. Volatile writes prevent dead-store removal.
  volatile uint8_t* bytes=buffer_;
  for(size_t i=0;i<sizeof buffer_;++i)bytes[i]=0;
  digits_=0;prefix_=0;first_=0;error_=Error::None;command_=Command::None;
  carriage_=complete_=false;
}

Command Parser::feed(char byte) {
  if(complete_)reset();
  if(byte=='\n') {
    if(!prefix_&&error_==Error::None){reset();return Command::None;}
    complete_=true;
    if(error_!=Error::None){command_=Command::Error;return command_;}
    if(first_=='E'&&prefix_==6){command_=Command::Export;return command_;}
    if(first_!='I'||prefix_!=7){error_=Error::UnknownCommand;command_=Command::Error;return command_;}
    const size_t size=digits_/2;
    if((digits_&1u)||(size!=storage::kRecordSize&&size!=storage::kFarRecordSize&&size!=storage::kHiddenRecordSize&&size!=storage::kLegacyRecordSize)){
      error_=Error::InvalidLength;command_=Command::Error;return command_;
    }
    uint32_t ignoredSequence=0;
    if(!storage::decodeRecord(buffer_,size,buffer_,ignoredSequence)){
      error_=Error::InvalidJournal;command_=Command::Error;return command_;
    }
    command_=Command::Import;return command_;
  }
  if(error_!=Error::None)return Command::None;
  if(carriage_){error_=Error::InvalidHex;return Command::None;}
  if(byte=='\r'){carriage_=true;return Command::None;}
  if(!prefix_)first_=byte;
  if(first_=='E') {
    constexpr char text[]="EXPORT";
    if(prefix_>=6||byte!=text[prefix_])error_=Error::UnknownCommand;
    else ++prefix_;
    return Command::None;
  }
  if(first_!='I'){error_=Error::UnknownCommand;return Command::None;}
  if(prefix_<7) {
    constexpr char text[]="IMPORT ";
    if(byte!=text[prefix_])error_=Error::UnknownCommand;
    else ++prefix_;
    return Command::None;
  }
  if(digits_>=sizeof buffer_*2){error_=Error::LineTooLong;return Command::None;}
  const int value=nibble(byte);
  if(value<0){error_=Error::InvalidHex;return Command::None;}
  if(digits_&1u)buffer_[digits_/2]|=uint8_t(value);
  else buffer_[digits_/2]=uint8_t(value<<4);
  ++digits_;return Command::None;
}

const char* errorText(Error error) {
  switch(error){
    case Error::None:return "no error";
    case Error::UnknownCommand:return "expected EXPORT or IMPORT";
    case Error::InvalidHex:return "invalid journal hex";
    case Error::InvalidLength:return "journal must be 96, 144, 176 or 192 bytes";
    case Error::InvalidJournal:return "journal failed validation";
    case Error::LineTooLong:return "journal command too long";
  }
  return "invalid transfer";
}
} // namespace wander::journal_transfer
