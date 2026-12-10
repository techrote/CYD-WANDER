// Semantic state matrices use the production Campaign location adapter. They
// are separate from living_game_test's ordinary keyboard/pointer playthroughs.
#include "wander/living.h"
#include "wander/storage.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
namespace {
using namespace wander;
using Payload=std::array<uint8_t,kSaveSize>;
using Record=std::array<uint8_t,storage::kRecordSize>;
unsigned checks=0,roundtrips=0;
#define CHECK(e) do{++checks;if(!(e)){std::fprintf(stderr,"living_state:%d: %s\n",__LINE__,#e);std::exit(1);}}while(false)
uint32_t crc(const uint8_t* p,size_t n){uint32_t v=~0u;for(size_t i=0;i<n;++i){v^=p[i];for(unsigned j=0;j<8;++j)v=(v>>1)^(0xedb88320u&(0u-(v&1u)));}return ~v;}
void put32(uint8_t* p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=uint8_t(v>>(8*i));}
std::vector<uint8_t> fixture(const char* name){std::ifstream f(std::string("tests/fixtures/hidden/")+name+".wander.hex");std::string h;CHECK(bool(f>>h));std::vector<uint8_t> b(h.size()/2);for(size_t i=0;i<b.size();++i)b[i]=uint8_t(std::stoul(h.substr(2*i,2),nullptr,16));return b;}
Payload save(const Campaign& c){Payload b{};CHECK(c.serialize(b.data(),b.size())==b.size());return b;}
Campaign begin(){const auto b=fixture("hidden-complete-v3");Payload p{};uint32_t seq=0;CHECK(storage::decodeRecord(b.data(),b.size(),p.data(),seq));Campaign c;CHECK(c.deserialize(p.data(),p.size()));CHECK(c.beginLiving().changed);CHECK(c.enterRegion(14));return c;}
void at(Campaign& c,unsigned r,unsigned site){if(c.currentRegion()!=r)CHECK(c.enterRegion(r));const auto& s=*hiddenSite(r,site);const auto p=hiddenSitePoint(r,site);c.updateRouteLocation(s.xQ8,p.yQ8-64*256,s.lateralQ8,s.edge,0);CHECK(c.nearby().index==site&&c.nearby().kind!=InteractionKind::None);}
Event set(Campaign& c,unsigned r,unsigned site,unsigned value){at(c,r,site);return c.chooseMechanism(value);}
void inspect(Campaign& c,unsigned r,unsigned site){at(c,r,site);CHECK(c.interact().changed);}
void roundtrip(const Campaign& c){CHECK(validateLivingState(c.state()));const auto p=save(c);Campaign next;CHECK(next.deserialize(p.data(),p.size())&&save(next)==p);Record record{};CHECK(storage::encodeRecord(record.data(),record.size(),p.data(),0xffffffffu)==record.size());Payload out{};uint32_t seq=0;CHECK(storage::decodeRecord(record.data(),record.size(),out.data(),seq));CHECK(out==p&&seq==0xffffffffu);++roundtrips;}
void reject(Payload bad){put32(bad.data()+bad.size()-4,crc(bad.data(),bad.size()-4));Campaign c=begin();const auto before=save(c);CHECK(!c.deserialize(bad.data(),bad.size()));CHECK(save(c)==before);}
void repair(Campaign& c,bool garden){const unsigned route=garden?2u:1u;set(c,14,0,route);set(c,15,0,route);if(!c.hiddenFoundSite(14,1))inspect(c,14,1);if(!c.hiddenFoundSite(15,garden?2:1))inspect(c,15,garden?2:1);CHECK(set(c,15,garden?4:3,0).kind==EventKind::LivingRestored);roundtrip(c);}
void stateMatrix(){
  for(unsigned intake=0;intake<3;++intake)for(unsigned bypass=0;bypass<3;++bypass){
    auto c=begin();set(c,14,0,intake);set(c,15,0,bypass);roundtrip(c);
    CHECK(millPowered(c.state())==(intake==1&&bypass==1));CHECK(gardensWatered(c.state())==(intake==2&&bypass==2));
    CHECK(bool(c.hiddenOpenEdges(14)&(1u<<2))==(intake==0));
    CHECK(bool(c.hiddenOpenEdges(14)&(1u<<7))==(intake==1&&bypass==1));
    CHECK(bool(c.hiddenOpenEdges(15)&(1u<<3))==(intake==1&&bypass==1));
    CHECK(bool(c.hiddenOpenEdges(15)&(1u<<7))==(intake==2&&bypass==2));
    for(unsigned r=14;r<16;++r){
      // Every mandatory repair remains reachable by an always-open service
      // route even if a reversible crossing is currently unavailable.
      CHECK(c.enterRegion(r));const RoutePosition camp{};
      for(unsigned site=0;site<hiddenReach(r).siteCount;++site){const auto& s=*hiddenSite(r,site);
        if(s.optional||s.action==HiddenAction::RainwardEnd)continue;
        CHECK(routeDistanceQ8(r,camp,s.edge,s.xQ8,c.hiddenOpenEdges(r))>=0);
      }
    }
    at(c,15,3);const auto before=save(c);CHECK(!c.chooseMechanism(0).changed&&save(c)==before);
    at(c,15,4);const auto other=save(c);CHECK(!c.chooseMechanism(0).changed&&save(c)==other);
  }
  for(unsigned order=0;order<2;++order){auto c=begin();repair(c,order!=0);const unsigned first=c.state().rainRepairs;CHECK(first==unsigned(order?2:1));
    // A partial restoration survives every later reversible state and reopen.
    for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b){set(c,14,0,a);set(c,15,0,b);CHECK(c.state().rainRepairs==first);roundtrip(c);}
    repair(c,order==0);CHECK(c.state().rainRepairs==3);
    for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b){set(c,14,0,a);set(c,15,0,b);CHECK(c.state().rainRepairs==3);CHECK(c.hiddenOpenEdges(14)&(1u<<5));CHECK(c.hiddenOpenEdges(14)&(1u<<7));CHECK((c.hiddenOpenEdges(15)&((1u<<3)|(1u<<7)))==((1u<<3)|(1u<<7)));roundtrip(c);}
    at(c,14,2);CHECK(c.interact().kind==EventKind::LivingComplete);roundtrip(c);
    const auto finished=save(c);CHECK(!c.interact().changed&&save(c)==finished);
    for(const auto& field:std::array<std::pair<unsigned,uint8_t>,12>{{{160,255},{161,3},{162,3},{163,4},{164,128},{165,1},{166,0},{167,1},{168,0},{169,128},{170,0},{171,128}}}){auto bad=finished;bad[field.first]=field.second;reject(bad);}
    auto bad=finished;bad[163]=0;reject(bad);bad=finished;bad[160]&=uint8_t(~1u);reject(bad);bad=finished;bad[164]&=uint8_t(~4u);reject(bad);
  }
}
void migration(){
  for(const char* name:{"hidden-beginning-v3","hidden-complete-v3"}){
    const auto old=fixture(name);Payload canonical{};uint32_t seq=0;CHECK(storage::decodeRecord(old.data(),old.size(),canonical.data(),seq));Campaign c;CHECK(c.deserialize(canonical.data(),canonical.size()));
    CHECK(!c.state().livingStarted&&!c.state().livingCompleted);
    std::array<uint8_t,kHiddenSaveSize> back{};CHECK(c.serializeHiddenWays(back.data(),back.size())==back.size());CHECK(std::memcmp(back.data(),old.data()+12,back.size())==0);
    std::array<uint8_t,storage::kHiddenRecordSize> exact{};CHECK(storage::encodeHiddenRecord(exact.data(),exact.size(),back.data(),seq)==exact.size());CHECK(std::equal(exact.begin(),exact.end(),old.begin()));
    Record current{};CHECK(storage::encodeRecord(current.data(),current.size(),canonical.data(),seq+1)==current.size());
    for(size_t cut=0;cut<current.size();++cut){Payload out{};uint32_t chosen=0;unsigned slot=8;CHECK(storage::newestRecord(old.data(),old.size(),current.data(),cut,out.data(),chosen,slot));CHECK(slot==0&&out==canonical&&chosen==seq);}
    for(size_t byte=0;byte<current.size();++byte)for(unsigned bit=0;bit<8;++bit){auto bad=current;bad[byte]^=uint8_t(1u<<bit);Payload out;out.fill(0xa5);const auto before=out;uint32_t n=99;CHECK(!storage::decodeRecord(bad.data(),bad.size(),out.data(),n));CHECK(out==before&&n==99);}
  }
  auto c=begin();repair(c,false);CHECK(c.enterRegion(15));
  std::array<uint8_t,kHiddenSaveSize> back{};CHECK(c.serializeHiddenWays(back.data(),back.size())==back.size());Campaign old;CHECK(old.deserialize(back.data(),back.size()));CHECK(old.currentRegion()==10&&old.state().xQ8==kCampQ8&&old.state().routeEdge==0&&!old.state().livingStarted);CHECK(old.state().hiddenCompleted&&old.state().hiddenSolvedMask==15);
  Record current{};const auto payload=save(c);CHECK(storage::encodeRecord(current.data(),current.size(),payload.data(),3)==current.size());
  std::array<uint8_t,storage::kHiddenRecordSize> recovery{};CHECK(storage::encodeHiddenRecord(recovery.data(),recovery.size(),back.data(),2)==recovery.size());
  const auto hex=[](const char* name,const uint8_t* p,size_t n){std::ofstream f(std::string("build/v4-")+name+".hex");constexpr char h[]="0123456789abcdef";for(size_t i=0;i<n;++i)f<<h[p[i]>>4]<<h[p[i]&15];f<<'\n';CHECK(bool(f));};
  hex("current-payload",payload.data(),payload.size());hex("current-journal",current.data(),current.size());hex("hidden-recovery-payload",back.data(),back.size());hex("hidden-recovery-journal",recovery.data(),recovery.size());
}
}
int main(){CHECK(validateLivingContent());stateMatrix();migration();std::printf("PASS Rainward state/migration: %u assertions, %u exact round trips; shared water truth table, both repair orders, safe service connectivity, reversible states, semantic corruption, genuine v3 migration, torn upgrade recovery and deliberate v3 export\n",checks,roundtrips);}
