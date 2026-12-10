#include "wander/storage.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace {
unsigned checks=0;
#define CHECK(expr) do {++checks;if(!(expr)){std::fprintf(stderr,"migration:%d: %s\n",__LINE__,#expr);std::exit(1);}}while(false)
using Payload=std::array<uint8_t,wander::kSaveSize>;
using LegacyPayload=std::array<uint8_t,wander::kLegacySaveSize>;
using Record=std::array<uint8_t,wander::storage::kRecordSize>;
using LegacyRecord=std::array<uint8_t,wander::storage::kLegacyRecordSize>;
template<size_t N> std::array<uint8_t,N> fixture(const char* name,const char* suffix) {
  std::ifstream stream(std::string("tests/fixtures/legacy/")+name+suffix);
  std::string hex;CHECK(bool(stream>>hex));CHECK(hex.size()==N*2);
  std::array<uint8_t,N> result{};
  const auto nibble=[](char c)->int {if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;};
  for(size_t i=0;i<N;++i){const int a=nibble(hex[2*i]),b=nibble(hex[2*i+1]);CHECK(a>=0&&b>=0);result[i]=uint8_t(a*16+b);}
  return result;
}
uint32_t read32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
void write32(uint8_t* p,uint32_t n){for(unsigned i=0;i<4;++i)p[i]=uint8_t(n>>(i*8));}
uint32_t crc(const uint8_t* p,size_t n){uint32_t v=0xffffffffu;for(size_t i=0;i<n;++i){v^=p[i];for(unsigned b=0;b<8;++b)v=(v>>1)^(0xedb88320u&(0u-(v&1u)));}return ~v;}
void repair(Record& r){write32(r.data()+12+wander::kSaveSize-4,crc(r.data()+12,wander::kSaveSize-4));write32(r.data()+r.size()-4,crc(r.data(),r.size()-4));}
template<size_t N> void evidence(const char* name,const std::array<uint8_t,N>& bytes) {
  std::ofstream file(std::string("build/migration-")+name+".hex");CHECK(bool(file));
  constexpr char hex[]="0123456789abcdef";
  for(uint8_t b:bytes){file<<hex[b>>4]<<hex[b&15];}
  file<<'\n';CHECK(bool(file));
}
void rejects(const uint8_t* p,size_t n) {
  Payload output;output.fill(0xa5);const auto before=output;uint32_t sequence=101;
  CHECK(!wander::storage::decodeRecord(p,n,output.data(),sequence));CHECK(output==before&&sequence==101);
}
}

int main() {
  using namespace wander;using namespace wander::storage;
  for(const char* name:{"new-journey","partial-side-lane","completed-postgame","required-only"}) {
    const auto old=fixture<kLegacySaveSize>(name,".payload.hex");
    const auto journal=fixture<kLegacyRecordSize>(name,".wander.hex");
    Campaign campaign;CHECK(campaign.deserialize(old.data(),old.size()));
    CHECK(!campaign.state().continuationStarted&&!campaign.state().continuationCompleted);
    CHECK((campaign.state().visitedMask&~kAllOriginalRegions)==0);
    LegacyPayload reexport{};CHECK(campaign.serializeLegacy(reexport.data(),reexport.size())==reexport.size());CHECK(reexport==old);
    Payload canonical{};CHECK(campaign.serialize(canonical.data(),canonical.size())==canonical.size());
    CHECK(canonical[4]==kSaveVersion&&canonical[6]==kSaveSize);
    Campaign current;CHECK(current.deserialize(canonical.data(),canonical.size()));
    CHECK(current.serializeLegacy(reexport.data(),reexport.size())==reexport.size()&&reexport==old);
    Payload decoded{};uint32_t seq=0;CHECK(decodeRecord(journal.data(),journal.size(),decoded.data(),seq));CHECK(decoded==canonical&&seq==read32(journal.data()+8));
    LegacyRecord identical{};CHECK(encodeLegacyRecord(identical.data(),identical.size(),old.data(),seq)==identical.size());CHECK(identical==journal);
    for(size_t n=0;n<journal.size();++n)rejects(journal.data(),n);
    for(size_t i=0;i<journal.size();++i)for(unsigned b=0;b<8;++b){auto bad=journal;bad[i]^=uint8_t(1u<<b);rejects(bad.data(),bad.size());}
    for(size_t n=0;n<kLegacyRecordSize;++n){auto unchanged=journal;CHECK(encodeLegacyRecord(unchanged.data(),n,old.data(),seq)==0);CHECK(unchanged==journal);}
    Record next{};CHECK(encodeRecord(next.data(),next.size(),canonical.data(),seq+1)==next.size());
    unsigned slot=99;CHECK(newestRecord(journal.data(),journal.size(),next.data(),next.size(),decoded.data(),seq,slot));CHECK(slot==1&&decoded==canonical);
    const uint32_t newestSequence=seq;
    for(size_t cut=0;cut<next.size();++cut){CHECK(newestRecord(journal.data(),journal.size(),next.data(),cut,decoded.data(),seq,slot));CHECK(slot==0&&seq==read32(journal.data()+8)&&decoded==canonical);}
    // Repair both checksums: semantic corruption still cannot replace legacy.
    for(const auto& field:std::array<std::pair<unsigned,uint8_t>,14>{{{28,255},{43,4},{44,16},{45,16},{46,16},{47,8},{48,8},{49,8},{50,8},{51,4},{52,3},{53,3},{54,4},{90,1}}}) {
      auto bad=next;bad[12+field.first]=field.second;repair(bad);rejects(bad.data(),bad.size());
      CHECK(newestRecord(journal.data(),journal.size(),bad.data(),bad.size(),decoded.data(),seq,slot));CHECK(slot==0&&decoded==canonical);
    }
    // Repaired legacy semantic corruption is rejected independently of v2.
    auto badLegacy=journal;badLegacy[12+28]=255;
    write32(badLegacy.data()+12+76,crc(badLegacy.data()+12,76));
    write32(badLegacy.data()+92,crc(badLegacy.data(),92));rejects(badLegacy.data(),badLegacy.size());
    CHECK(newestRecord(badLegacy.data(),badLegacy.size(),next.data(),next.size(),decoded.data(),seq,slot));CHECK(slot==1&&seq==newestSequence);
    // Overlap and expanding in-place legacy decode have an explicit current-payload capacity.
    std::array<uint8_t,kRecordSize+2> overlap{};overlap.front()=0x42;overlap.back()=0x24;
    std::memcpy(overlap.data()+1,journal.data(),journal.size());
    CHECK(decodeRecord(overlap.data()+1,journal.size(),overlap.data()+1,seq));
    CHECK(std::memcmp(overlap.data()+1,canonical.data(),canonical.size())==0&&overlap.front()==0x42&&overlap.back()==0x24);
    if(campaign.state().completed) {
      CHECK(campaign.allBeaconsLit());const auto originalPercent=campaign.completionPercent();
      CHECK(campaign.beginContinuation().changed);CHECK(campaign.state().completed&&campaign.state().continuationStarted);
      CHECK(campaign.completionPercent()==originalPercent);
      CHECK(campaign.enterRegion(6));CHECK(campaign.serializeLegacy(reexport.data(),reexport.size())==reexport.size());
      Campaign recovery;CHECK(recovery.deserialize(reexport.data(),reexport.size()));
      CHECK(recovery.state().completed&&!recovery.state().continuationStarted&&recovery.currentRegion()==0);
      CHECK(recovery.state().xQ8==kCampQ8&&recovery.state().laneQ8==0);
      CHECK(recovery.beaconCount()==6&&recovery.relicCount()==unsigned(std::strcmp(name,"required-only")?6:0));
      if(std::strcmp(name,"completed-postgame")==0) {
        evidence("original-recovery-payload",reexport);
        LegacyRecord exported{};CHECK(encodeLegacyRecord(exported.data(),exported.size(),reexport.data(),19)==exported.size());
        evidence("original-recovery-journal",exported);
        Payload expanded{};CHECK(campaign.serialize(expanded.data(),expanded.size())==expanded.size());
        evidence("current-payload",expanded);
        Record expandedJournal{};CHECK(encodeRecord(expandedJournal.data(),expandedJournal.size(),expanded.data(),20)==expandedJournal.size());
        evidence("current-journal",expandedJournal);
      }
    }
  }
  std::printf("PASS migration: %u checks, four genuine v1 input-playthrough fixtures, mixed96/current journal recovery, wrap, all legacy bit/torn failures, repaired semantics and legacy recovery export\n",checks);
}
