#include "wander/storage.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace {
using namespace wander;
using namespace wander::storage;
using Payload=std::array<uint8_t,kSaveSize>;
using LegacyPayload=std::array<uint8_t,kLegacySaveSize>;
using Record=std::array<uint8_t,kRecordSize>;
using LegacyRecord=std::array<uint8_t,kLegacyRecordSize>;
unsigned checks=0;
#define CHECK(expr) do{++checks;if(!(expr)){std::fprintf(stderr,"independent storage:%d: %s\n",__LINE__,#expr);std::exit(1);}}while(false)
LegacyPayload fixture(const char* name){
  std::ifstream file(std::string("tests/fixtures/legacy/")+name+".payload.hex");std::string hex;CHECK(bool(file>>hex));CHECK(hex.size()==kLegacySaveSize*2);
  LegacyPayload bytes{};for(size_t i=0;i<bytes.size();++i)bytes[i]=uint8_t(std::stoul(hex.substr(2*i,2),nullptr,16));return bytes;
}
Payload canonical(const LegacyPayload& legacy){Campaign c;CHECK(c.deserialize(legacy.data(),legacy.size()));Payload bytes{};CHECK(c.serialize(bytes.data(),bytes.size())==bytes.size());return bytes;}
template<size_t A,size_t B>void selected(const std::array<uint8_t,A>& a,const std::array<uint8_t,B>& b,unsigned expected,uint32_t sequence,const Payload& want){
  Payload output{};uint32_t found=0x12345678u;unsigned slot=99;
  CHECK(newestRecord(a.data(),a.size(),b.data(),b.size(),output.data(),found,slot));CHECK(slot==expected&&found==sequence&&output==want);
}
}
int main(){
  const auto legacyA=fixture("partial-side-lane"),legacyB=fixture("completed-postgame");
  const auto aPayload=canonical(legacyA),bPayload=canonical(legacyB);CHECK(aPayload!=bPayload);
  struct Case{uint32_t a,b;unsigned winner;};
  // Different campaign payloads make a wrong choice observable; the older
  // envelope can legitimately be newest, including across sequence wrap.
  for(const Case item:{Case{0xffffffffu,0,1},Case{0,0xffffffffu,0},Case{42,42,0},Case{0,0x80000000u,0},Case{0x80000000u,0,0},Case{17,18,1},Case{18,17,0}}){
    LegacyRecord a{};Record b{};
    CHECK(encodeLegacyRecord(a.data(),a.size(),legacyA.data(),item.a)==a.size());CHECK(encodeRecord(b.data(),b.size(),bPayload.data(),item.b)==b.size());
    selected(a,b,item.winner,item.winner?item.b:item.a,item.winner?bPayload:aPayload);
    const bool ambiguous=item.a==item.b||uint32_t(item.a-item.b)==0x80000000u;
    const unsigned reverseWinner=ambiguous?0:1-item.winner;
    selected(b,a,reverseWinner,reverseWinner?item.a:item.b,reverseWinner?aPayload:bPayload);
  }
  LegacyRecord previous{},oldSlot{};Record next{};
  CHECK(encodeLegacyRecord(previous.data(),previous.size(),legacyA.data(),0xffffffffu)==previous.size());
  CHECK(encodeLegacyRecord(oldSlot.data(),oldSlot.size(),legacyB.data(),0xfffffffeu)==oldSlot.size());
  CHECK(encodeRecord(next.data(),next.size(),bPayload.data(),0)==next.size());
  // A flash-like caller may expose the full destination length with old bytes
  // after a partial upgrade. Neither a shorter v1 header nor a repaired outer
  // length is enough to promote an incomplete v2 record over the prior slot.
  for(size_t cut=0;cut<=kRecordSize;++cut){
    Record torn;torn.fill(0xa5);std::memcpy(torn.data(),oldSlot.data(),oldSlot.size());std::memcpy(torn.data(),next.data(),cut);
    const bool complete=torn==next;
    selected(previous,torn,complete?1:0,complete?0:0xffffffffu,complete?bPayload:aPayload);
    selected(torn,previous,complete?0:1,complete?0:0xffffffffu,complete?bPayload:aPayload);
  }
  // Reusing either slot as the canonical output is supported by staging the
  // selected candidate before a 96-byte journal yields a 128-byte payload.
  for(bool legacyWins:{false,true})for(bool writeFirst:{false,true}){
    LegacyRecord a{};Record b{};CHECK(encodeLegacyRecord(a.data(),a.size(),legacyA.data(),legacyWins?2:0)==a.size());CHECK(encodeRecord(b.data(),b.size(),bPayload.data(),1)==b.size());
    std::array<uint8_t,512> memory;memory.fill(0x6d);std::memcpy(memory.data()+32,a.data(),a.size());std::memcpy(memory.data()+256,b.data(),b.size());const auto before=memory;
    const size_t outputAt=writeFirst?32:256;uint32_t sequence=99;unsigned slot=9;
    CHECK(newestRecord(memory.data()+32,a.size(),memory.data()+256,b.size(),memory.data()+outputAt,sequence,slot));
    CHECK(sequence==(legacyWins?2u:1u)&&slot==(legacyWins?0u:1u));CHECK(std::memcmp(memory.data()+outputAt,(legacyWins?aPayload:bPayload).data(),kSaveSize)==0);
    for(size_t i=0;i<memory.size();++i)if(i<outputAt||i>=outputAt+kSaveSize)CHECK(memory[i]==before[i]);
  }
  // Failure preserves even aliased output, sequence, and selected-slot values.
  std::array<uint8_t,512> invalid;invalid.fill(0xa5);const auto unchanged=invalid;uint32_t sequence=7;unsigned slot=8;
  CHECK(!newestRecord(invalid.data()+32,kLegacyRecordSize,invalid.data()+256,kRecordSize,invalid.data()+32,sequence,slot));CHECK(invalid==unchanged&&sequence==7&&slot==8);
  std::printf("PASS independent storage review: %u checks; mixed versions in both slot orders, wrap/ties/half-range, all full-size upgrade overwrite cuts, aliasing and atomic rejection\n",checks);
}
