#include "wander/journal_transfer.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
using namespace wander;
using namespace wander::journal_transfer;
unsigned checks=0;
#define CHECK(expr) do{++checks;if(!(expr)){std::fprintf(stderr,"transfer:%d: %s\n",__LINE__,#expr);std::exit(1);}}while(false)
using Payload=std::array<uint8_t,kSaveSize>;
using Record=std::array<uint8_t,storage::kRecordSize>;
using Legacy=std::array<uint8_t,storage::kLegacyRecordSize>;
using Far=std::array<uint8_t,storage::kFarRecordSize>;
using Hidden=std::array<uint8_t,storage::kHiddenRecordSize>;
std::string hex(const uint8_t* bytes,size_t count,bool upper=false){
  const char* digits=upper?"0123456789ABCDEF":"0123456789abcdef";std::string text;
  for(size_t i=0;i<count;++i){text+=digits[bytes[i]>>4];text+=digits[bytes[i]&15];}return text;
}
Command line(Parser& parser,const std::string& text){
  CHECK(!text.empty()&&text.back()=='\n');
  for(size_t i=0;i+1<text.size();++i)CHECK(parser.feed(text[i])==Command::None);
  return parser.feed(text.back());
}
void rejects(Parser& parser,const std::string& text,Error expected){
  CHECK(line(parser,text)==Command::Error);CHECK(parser.error()==expected);CHECK(parser.payload()==nullptr);
  CHECK(line(parser,"EXPORT\n")==Command::Export);CHECK(parser.error()==Error::None);
}
uint32_t crc(const uint8_t* bytes,size_t size){uint32_t v=0xffffffffu;for(size_t i=0;i<size;++i){v^=bytes[i];for(unsigned bit=0;bit<8;++bit)v=(v>>1)^(0xedb88320u&(0u-(v&1u)));}return ~v;}
void write32(uint8_t* p,uint32_t n){for(unsigned i=0;i<4;++i)p[i]=uint8_t(n>>(8*i));}
}
int main(){
  Campaign campaign;campaign.newJourney(0x72517u);Payload payload{};
  CHECK(campaign.serialize(payload.data(),payload.size())==payload.size());
  Record record{};CHECK(storage::encodeRecord(record.data(),record.size(),payload.data(),0xffffffffu)==record.size());
  std::array<uint8_t,kLegacySaveSize> oldPayload{};Legacy legacy{};
  CHECK(campaign.serializeLegacy(oldPayload.data(),oldPayload.size())==oldPayload.size());
  CHECK(storage::encodeLegacyRecord(legacy.data(),legacy.size(),oldPayload.data(),0)==legacy.size());
  std::array<uint8_t,kFarSaveSize> farPayload{};Far far{};
  CHECK(campaign.serializeFarLanterns(farPayload.data(),farPayload.size())==farPayload.size());
  CHECK(storage::encodeFarRecord(far.data(),far.size(),farPayload.data(),42)==far.size());
  std::array<uint8_t,kHiddenSaveSize> hiddenPayload{};Hidden hidden{};
  CHECK(campaign.serializeHiddenWays(hiddenPayload.data(),hiddenPayload.size())==hiddenPayload.size());
  CHECK(storage::encodeHiddenRecord(hidden.data(),hidden.size(),hiddenPayload.data(),43)==hidden.size());
  struct Guarded{uint64_t before=0x123456789abcdef0ull;Parser parser;uint64_t after=0xfedcba9876543210ull;} guarded;
  auto& parser=guarded.parser;
  CHECK(line(parser,"\n")==Command::None);CHECK(line(parser,"\r\n")==Command::None);
  CHECK(line(parser,"EXPORT\n")==Command::Export);CHECK(parser.payload()==nullptr);
  CHECK(line(parser,"EXPORT\r\n")==Command::Export);
  for(bool upper:{false,true})for(unsigned version:{1u,2u,3u,4u}){
    const uint8_t* data=version==1?legacy.data():version==2?far.data():version==3?hidden.data():record.data();
    const size_t length=version==1?legacy.size():version==2?far.size():version==3?hidden.size():record.size();
    const auto text=std::string("IMPORT ")+hex(data,length,upper)+"\r\n";
    CHECK(line(parser,text)==Command::Import);CHECK(parser.error()==Error::None);CHECK(parser.payload()!=nullptr);
    CHECK(std::memcmp(parser.payload(),payload.data(),payload.size())==0);
    const uint8_t* held=parser.payload();parser.reset();CHECK(parser.payload()==nullptr);
    for(size_t i=0;i<kSaveSize;++i)CHECK(held[i]==0);
  }
  const std::string valid=std::string("IMPORT ")+hex(record.data(),record.size());
  // Recovery must invalidate before LF. A pending complete IMPORT is valid
  // progression authority: a bare newline would apply it, even during backup.
  // The CLI's !\n prefix yields only Error, then permits a clean EXPORT.
  for(unsigned version:{1u,2u,3u,4u})for(bool carriage:{false,true}){
    const uint8_t* data=version==1?legacy.data():version==2?far.data():version==3?hidden.data():record.data();
    const size_t length=version==1?legacy.size():version==2?far.size():version==3?hidden.size():record.size();
    const std::string pending=std::string("IMPORT ")+hex(data,length)+(carriage?"\r":"");
    for(char c:pending)CHECK(parser.feed(c)==Command::None);
    CHECK(parser.feed('!')==Command::None);CHECK(parser.feed('\n')==Command::Error);
    CHECK(parser.payload()==nullptr);CHECK(line(parser,"EXPORT\n")==Command::Export);
  }
  for(size_t cut=1;cut<valid.size();++cut){
    const auto result=line(parser,valid.substr(0,cut)+"\n");CHECK(result==Command::Error);
    CHECK(parser.payload()==nullptr);CHECK(line(parser,"EXPORT\n")==Command::Export);
  }
  for(size_t at=7;at<valid.size();++at){auto bad=valid;bad[at]='g';rejects(parser,bad+"\n",Error::InvalidHex);}
  rejects(parser,valid+"0\n",Error::LineTooLong);
  rejects(parser,std::string("IMPORT ")+std::string(8000,'f')+"EXPORT\n",Error::LineTooLong);
  rejects(parser,"IMPORT abcd\n",Error::InvalidLength);
  rejects(parser,"IMPORT 0\n",Error::InvalidLength);
  rejects(parser,"IMPORT\n",Error::UnknownCommand);
  rejects(parser,"export\n",Error::UnknownCommand);
  rejects(parser," EXPORT\n",Error::UnknownCommand);
  rejects(parser,"EXPORT IMPORT\n",Error::UnknownCommand);
  rejects(parser,"EXPORT\rEXPORT\n",Error::InvalidHex);
  rejects(parser,std::string("IMPORT ")+std::string(1,'\0')+"EXPORT\n",Error::InvalidHex);
  for(size_t at:{size_t(0),size_t(8),size_t(28+12),record.size()-1}){
    auto bad=record;bad[at]^=1;rejects(parser,"IMPORT "+hex(bad.data(),bad.size())+"\n",Error::InvalidJournal);
  }
  auto semantic=record;semantic[12+28]=255;
  write32(semantic.data()+12+kSaveSize-4,crc(semantic.data()+12,kSaveSize-4));
  write32(semantic.data()+semantic.size()-4,crc(semantic.data(),semantic.size()-4));
  rejects(parser,"IMPORT "+hex(semantic.data(),semantic.size())+"\n",Error::InvalidJournal);
  // A cancelled command cannot retain its prefix or imported bytes.
  for(char c:std::string("IMPORT abcd"))CHECK(parser.feed(c)==Command::None);
  parser.reset();CHECK(line(parser,"EXPORT\n")==Command::Export);
  CHECK(line(parser,valid+"\n")==Command::Import);CHECK(std::memcmp(parser.payload(),payload.data(),payload.size())==0);
  CHECK(guarded.before==0x123456789abcdef0ull&&guarded.after==0xfedcba9876543210ull);
  std::printf("PASS serial journal parser: %u checks; canonical v1/v2/v3/v4 import, LF/CRLF, partial and overlong lines, malformed hex, semantic rejection, reset/recovery; parser bytes=%zu\n",checks,sizeof(Parser));
}
