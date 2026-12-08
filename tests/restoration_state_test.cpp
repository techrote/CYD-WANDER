#include "wander/campaign.h"
#include <array>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

namespace {
using namespace wander;
using Save=std::array<uint8_t,kSaveSize>;
unsigned checks=0,layouts=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"restoration state failure "<<__LINE__<<": "<<#x<<'\n';std::exit(1);}}while(false)
Save save(const Campaign& c){Save b{};CHECK(c.serialize(b.data(),b.size())==b.size());return b;}
void roundTrip(const Campaign& c){const auto b=save(c);Campaign d;CHECK(d.deserialize(b.data(),b.size()));CHECK(save(d)==b);}
void at(Campaign& c,unsigned i){const auto& p=c.region().landmarks[i];c.updateLocation(p.xQ8,p.laneQ8,0);}
void light(Campaign& c){c.updateLocation(c.region().beaconXQ8,0,0);CHECK(c.interact().kind==EventKind::BeaconLit);}
unsigned lines(const char* s,unsigned columns){
  unsigned result=1,used=0;const std::string text=s?s:"";size_t p=0;
  while(p<text.size()){
    while(p<text.size()&&text[p]==' ')++p;
    if(p==text.size())break;
    size_t e=p;while(e<text.size()&&text[e]!=' ')++e;const unsigned n=unsigned(e-p);
    CHECK(n<=columns);if(used&&used+1+n>columns){++result;used=0;}if(used)++used;used+=n;p=e;
  }
  return result;
}
void fit(const MechanismView& v){
  CHECK(v.active);CHECK(lines(v.title,48)<=1);CHECK(lines(v.body,48)<=3);CHECK(lines(v.status,48)<=2);
  for(const auto* choice:v.choices)CHECK(lines(choice,44)==1);
  ++layouts;
}
Event choose(Campaign& c,unsigned option){fit(c.mechanism());const auto e=c.chooseMechanism(option);if(e.kind!=EventKind::None){CHECK(lines(e.text,48)<=2);++layouts;}roundTrip(c);return e;}
Campaign original(){
  Campaign c;
  for(unsigned r=0;r<6;++r){CHECK(c.enterRegion(r));for(unsigned i=0;i<3;++i){at(c,i);CHECK(c.interact().kind==EventKind::Surveyed);}light(c);}
  CHECK(c.enterRegion(0));CHECK(c.interact().kind==EventKind::JourneyComplete);
  CHECK(c.beginContinuation().changed);CHECK(c.enterRegion(6));
  for(unsigned i=0;i<2;++i){at(c,i);c.interact();}
  at(c,2);CHECK(choose(c,1).kind==EventKind::MechanismSolved);light(c);return c;
}
void hydraulicMatrix(){
  const Campaign baseline=original();const auto b=save(baseline);
  for(unsigned intake=0;intake<3;++intake)for(unsigned bypass=0;bypass<3;++bypass)for(unsigned order=0;order<2;++order){
    Campaign c;CHECK(c.deserialize(b.data(),b.size()));CHECK(c.enterRegion(7));
    for(unsigned n=0;n<2;++n){const unsigned site=order?n:1-n;at(c,site);choose(c,site?bypass:intake);}
    at(c,2);const bool good=intake==2&&bypass==1;
    CHECK((choose(c,0).kind==EventKind::MechanismSolved)==good);CHECK(c.restorationReady(7)==good);
    const auto before=save(c);choose(c,2);CHECK(save(c)==before);
    if(good){light(c);at(c,0);CHECK(c.mechanism().enabledMask==0);const auto latched=save(c);CHECK(!c.chooseMechanism(0).changed);CHECK(save(c)==latched);}
    else{choose(c,1);CHECK(c.state().flowIntake==0&&c.state().flowBypass==0);roundTrip(c);}
  }
}
void rejectUndercount(const Campaign& c,unsigned validCount){
  CHECK(c.state().interactions==validCount);auto bad=save(c);
  for(unsigned n=0;n<4;++n)bad[20+n]=uint8_t((validCount-1)>>(n*8));
  uint32_t crc=0xffffffffu;for(size_t n=0;n<bad.size()-4;++n){crc^=bad[n];for(unsigned k=0;k<8;++k)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}crc=~crc;
  for(unsigned n=0;n<4;++n)bad[bad.size()-4+n]=uint8_t(crc>>(n*8));
  Campaign unchanged=c;const auto before=save(unchanged);
  CHECK(!unchanged.deserialize(bad.data(),bad.size()));CHECK(save(unchanged)==before);
}
void alignmentAndNotes(){
  Campaign c=original();
  CHECK(c.enterRegion(8));at(c,2);fit(c.mechanism());CHECK(c.mechanism().enabledMask==0);
  const auto blocked=save(c);for(unsigned i=0;i<4;++i)CHECK(!c.chooseMechanism(i).changed);CHECK(save(c)==blocked);
  for(unsigned i=0;i<2;++i){at(c,i);c.interact();}at(c,2);
  for(unsigned correct : {0u,2u,1u}){
    const auto before=save(c);
    for(unsigned wrong=0;wrong<3;++wrong)if(wrong!=correct){CHECK(!choose(c,wrong).changed);CHECK(save(c)==before);}
    CHECK(choose(c,correct).changed);rejectUndercount(c,32+c.state().resonanceStep);
  }
  CHECK(c.restorationReady(8));light(c);CHECK(c.enterRegion(7));
  at(c,0);choose(c,2);at(c,1);choose(c,1);at(c,2);choose(c,0);light(c);
  CHECK(c.enterRegion(9));for(unsigned i=0;i<2;++i){at(c,i);c.interact();}at(c,2);
  CHECK(!choose(c,1).changed);CHECK(!choose(c,2).changed);CHECK(choose(c,0).kind==EventKind::MechanismSolved);light(c);
  CHECK(c.enterRegion(6));CHECK(c.interact().kind==EventKind::ContinuationComplete);roundTrip(c);
  CHECK(c.continuationCompletionPercent()==80&&c.completionPercent()==80);
}
} // namespace
int main(){hydraulicMatrix();alignmentAndNotes();std::cout<<"PASS restoration states: "<<checks<<" checks, "<<layouts<<" instrument layouts; all nine flow settings in both orders, forgiving note prefixes, locked controls, atomic round trips\n";}
