#include "wander/storage.h"
#include "wander/hidden.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {
using namespace wander;
using namespace wander::storage;
using Payload=std::array<uint8_t,kSaveSize>;
using Record=std::array<uint8_t,kRecordSize>;
unsigned checks=0;
#define CHECK(e) do{++checks;if(!(e)){std::fprintf(stderr,"v3_storage:%d: %s\n",__LINE__,#e);std::exit(1);}}while(false)
uint32_t crc(const uint8_t* p,size_t n){uint32_t v=0xffffffffu;for(size_t i=0;i<n;++i){v^=p[i];for(unsigned b=0;b<8;++b)v=(v>>1)^(0xedb88320u&(0u-(v&1u)));}return ~v;}
uint32_t read32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
void put32(uint8_t* p,uint32_t n){for(unsigned i=0;i<4;++i)p[i]=uint8_t(n>>(8*i));}
void repair(std::vector<uint8_t>& bytes){const size_t n=bytes.size();put32(bytes.data()+n-8,crc(bytes.data()+12,n-20));put32(bytes.data()+n-4,crc(bytes.data(),n-4));}
void sequence(std::vector<uint8_t>& bytes,uint32_t seq){put32(bytes.data()+8,seq);put32(bytes.data()+bytes.size()-4,crc(bytes.data(),bytes.size()-4));}
std::vector<uint8_t> fixture(const char* folder,const char* name){
  std::ifstream file(std::string("tests/fixtures/")+folder+"/"+name+".wander.hex");std::string hex;CHECK(bool(file>>hex));
  CHECK(hex.size()%2==0);std::vector<uint8_t> bytes(hex.size()/2);
  for(size_t i=0;i<bytes.size();++i)bytes[i]=uint8_t(std::stoul(hex.substr(2*i,2),nullptr,16));
  return bytes;
}
Payload save(const Campaign& c){Payload bytes{};CHECK(c.serialize(bytes.data(),bytes.size())==bytes.size());return bytes;}
Payload decode(const std::vector<uint8_t>& bytes){Payload p{};uint32_t seq=0;CHECK(decodeRecord(bytes.data(),bytes.size(),p.data(),seq));return p;}
void rejects(const std::vector<uint8_t>& bytes,size_t size,bool payloadInvalid=false){
  Payload out;out.fill(0xa5);const auto before=out;uint32_t seq=0x76543210u;
  CHECK(!decodeRecord(bytes.data(),size,out.data(),seq));CHECK(out==before&&seq==0x76543210u);
  Campaign live;live.newJourney(456);const auto saved=save(live);
  if(payloadInvalid){CHECK(size>=16);CHECK(!live.deserialize(bytes.data()+12,size-16));CHECK(save(live)==saved);}
}
void evidence(const char* name,const uint8_t* p,size_t n){std::ofstream file(std::string("build/v3-")+name+".hex");CHECK(bool(file));const char* digits="0123456789abcdef";for(size_t i=0;i<n;++i)file<<digits[p[i]>>4]<<digits[p[i]&15];file<<'\n';CHECK(bool(file));}
void farMigration(){
  for(const char* name:{"original-complete-v2","far-beginning-v2","foundry-incorrect-full-open-v2","garden-prefix-one-v2","far-complete-v2"}){
    const auto old=fixture("far",name);CHECK(old.size()==kFarRecordSize);
    Campaign game;const auto canonical=decode(old);CHECK(game.deserialize(canonical.data(),canonical.size()));
    CHECK(!game.state().hiddenStarted&&!game.state().hiddenCompleted);
    std::array<uint8_t,kFarSaveSize> recovery{};CHECK(game.serializeFarLanterns(recovery.data(),recovery.size())==recovery.size());
    CHECK(std::memcmp(recovery.data(),old.data()+12,recovery.size())==0);
    std::array<uint8_t,kFarRecordSize> identical{};
    CHECK(encodeFarRecord(identical.data(),identical.size(),recovery.data(),read32(old.data()+8))==identical.size());
    CHECK(std::memcmp(identical.data(),old.data(),old.size())==0);
    CHECK(std::memcmp(canonical.data()+8,old.data()+20,47)==0);
    for(size_t reserved=55;reserved<128;++reserved)CHECK(canonical[reserved]==0);
    for(size_t cut=0;cut<old.size();++cut)rejects(old,cut);
    for(size_t byte=0;byte<old.size();++byte)for(unsigned bit=0;bit<8;++bit){auto bad=old;bad[byte]^=uint8_t(1u<<bit);rejects(bad,bad.size());}
    for(unsigned offset:{43u,44u,45u,46u,47u,48u,49u,50u,51u,52u,53u,54u,55u,123u}){
      auto bad=old;bad[12+offset]=255;repair(bad);rejects(bad,bad.size(),true);
    }
    for(size_t capacity=0;capacity<kFarRecordSize;++capacity){auto output=identical;CHECK(encodeFarRecord(output.data(),capacity,recovery.data(),5)==0);CHECK(output==identical);}
    if(std::strcmp(name,"garden-prefix-one-v2")==0)CHECK(game.state().resonanceStep==1&&game.currentRegion()==8&&game.state().laneQ8!=0);
    if(std::strcmp(name,"foundry-incorrect-full-open-v2")==0)CHECK(game.state().flowIntake==2&&game.state().flowBypass==2&&!game.restorationReady(7));
    if(std::strcmp(name,"far-complete-v2")==0){
      CHECK(game.state().continuationCompleted&&game.beginHidden().changed);CHECK(game.enterRegion(10));
      CHECK(validateHiddenState(game.state()));const auto hidden=save(game);
      Campaign resumed;CHECK(resumed.deserialize(hidden.data(),hidden.size()));CHECK(save(resumed)==hidden);
      CHECK(resumed.state().routeEdge==0&&resumed.state().hiddenRoutes[0]==1&&resumed.currentRegion()==10);
      CHECK(resumed.serializeFarLanterns(recovery.data(),recovery.size())==recovery.size());
      Campaign downgraded;CHECK(downgraded.deserialize(recovery.data(),recovery.size()));
      CHECK(downgraded.currentRegion()==6&&downgraded.state().xQ8==kCampQ8&&downgraded.state().laneQ8==0);
      CHECK(downgraded.state().continuationCompleted&&!downgraded.state().hiddenStarted);
      CHECK(downgraded.state().beaconMask==game.state().beaconMask&&downgraded.state().relicMask==game.state().relicMask);
      Record current{};CHECK(encodeRecord(current.data(),current.size(),hidden.data(),0)==current.size());
      evidence("current-payload",hidden.data(),hidden.size());evidence("current-journal",current.data(),current.size());
      evidence("far-recovery-payload",recovery.data(),recovery.size());
      CHECK(encodeFarRecord(identical.data(),identical.size(),recovery.data(),0)==identical.size());
      evidence("far-recovery-journal",identical.data(),identical.size());
      std::vector<uint8_t> bytes(current.begin(),current.end());
      for(const auto& field:std::array<std::pair<unsigned,uint8_t>,22>{{
        {28,14},{55,1},{123,1},{124,1},{127,1},{128,64},{128,2},{128,1},{129,16},{129,2},{130,255},
        {132,127},{134,128},{142,128},{149,3},{150,3},{151,3},{152,3},{153,3},{154,1},{155,1},{26,1}}}){
        auto bad=bytes;bad[12+field.first]=field.second;repair(bad);rejects(bad,bad.size(),true);
      }
    }
  }
}
void allVersionRecovery(){
  const auto old=fixture("legacy","completed-postgame"),far=fixture("far","far-complete-v2");
  Campaign c;const auto p=decode(far);CHECK(c.deserialize(p.data(),p.size()));CHECK(c.beginHidden().changed&&c.enterRegion(10));
  const auto hidden=save(c);Record full{};CHECK(encodeRecord(full.data(),full.size(),hidden.data(),5)==full.size());
  const std::array<std::vector<uint8_t>,3> formats={old,far,std::vector<uint8_t>(full.begin(),full.end())};
  const std::array<Payload,3> expected={decode(old),decode(far),hidden};
  struct Pair{uint32_t a,b;unsigned winner;};
  const Pair sequences[]={{9,10,1},{10,9,0},{0xffffffffu,0,1},{0,0xffffffffu,0},{42,42,0},{0,0x80000000u,0},{0x80000000u,0,0}};
  for(unsigned av=0;av<3;++av)for(unsigned bv=0;bv<3;++bv)for(const auto& item:sequences){
    auto a=formats[av],b=formats[bv];sequence(a,item.a);sequence(b,item.b);
    Payload out{};uint32_t seq=9;unsigned slot=9;CHECK(newestRecord(a.data(),a.size(),b.data(),b.size(),out.data(),seq,slot));
    CHECK(slot==item.winner&&seq==(slot?item.b:item.a)&&out==expected[slot?bv:av]);
  }
  for(unsigned previous=0;previous<3;++previous){
    auto a=formats[previous],b=formats[2];sequence(a,0xffffffffu);sequence(b,0);
    for(size_t cut=0;cut<=b.size();++cut){
      Payload out{};uint32_t seq=9;unsigned slot=9;CHECK(newestRecord(a.data(),a.size(),b.data(),cut,out.data(),seq,slot));
      CHECK(slot==(cut==b.size()?1u:0u)&&out==expected[cut==b.size()?2:previous]);
    }
    std::array<uint8_t,kRecordSize+2> overlap{};overlap.front()=0x92;overlap.back()=0x29;
    std::memcpy(overlap.data()+1,a.data(),a.size());uint32_t seq=0;
    CHECK(decodeRecord(overlap.data()+1,a.size(),overlap.data()+1,seq));
    CHECK(seq==0xffffffffu&&std::memcmp(overlap.data()+1,expected[previous].data(),kSaveSize)==0);
    CHECK(overlap.front()==0x92&&overlap.back()==0x29);
  }
  // A full current record cannot be relabelled as an older schema by header edits.
  for(unsigned version:{1u,2u,3u}){auto bad=formats[2];bad[4]=uint8_t(version);put32(bad.data()+bad.size()-4,crc(bad.data(),bad.size()-4));rejects(bad,bad.size());}
}
}
int main(){farMigration();allVersionRecovery();std::printf("PASS v3 storage: %u checks; five genuine v2 states, byte-exact reexport, all legacy/current slot pairs, torn upgrades, repaired semantic rejection and deliberate Far Lanterns downgrade\n",checks);}
