#include "wander/ui.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace wander {
namespace {
constexpr uint16_t rgb(unsigned r, unsigned g, unsigned b) {
  return uint16_t(((r & 248u) << 8) | ((g & 252u) << 3) | (b >> 3));
}
constexpr uint16_t kBackground = rgb(7, 15, 25);
constexpr uint16_t kPanel = rgb(12, 27, 40);
constexpr uint16_t kBorder = rgb(40, 65, 80);
constexpr uint16_t kText = rgb(225, 238, 233);
constexpr uint16_t kMuted = rgb(141, 168, 181);
constexpr uint16_t kMint = rgb(125, 230, 198);
constexpr uint16_t kAmber = rgb(241, 193, 112);
constexpr uint16_t kFaint = rgb(27, 46, 59);
constexpr const char* kNames[] = {
  "CRYSTAL FLOODLANDS", "BASALT CATHEDRAL", "MYCELIAL EXPANSE",
  "CLOUDFALL GORGE", "OBSIDIAN METROPOLIS", "SPECTRAL DUNES",
  "AETHER TERRACES", "SILENT FOUNDRY", "VERDANT MECHANISM", "FAR LANTERN OBSERVATORY"
};
constexpr const char* kShortNames[] = {"CRYSTAL", "BASALT", "MYCELIA", "CLOUDFALL", "OBSIDIAN", "SPECTRAL", "AETHER", "FOUNDRY", "VERDANT", "FAR LANTERN"};
constexpr uint16_t kColors[] = {
  rgb(122, 229, 208), rgb(242, 190, 105), rgb(174, 215, 135),
  rgb(132, 203, 242), rgb(238, 158, 140), rgb(204, 168, 237),
  rgb(241, 209, 144), rgb(238, 165, 111), rgb(143, 216, 164), rgb(184, 198, 255)
};
constexpr int kNodeX[] = {36, 115, 115, 201, 281, 281};
constexpr int kNodeY[] = {88, 60, 123, 88, 60, 123};
constexpr int kFarNodeX[] = {42, 128, 128, 266};
constexpr int kFarNodeY[] = {92, 64, 122, 92};
constexpr unsigned kUiRegionCount = sizeof(kNames) / sizeof(kNames[0]);

// These 5x7 letterforms retain the compact visual language of the VISI0NS
// overlay. Layout, punctuation, scale support, artwork and game screens are new.
constexpr uint8_t kLetters[36][5] = {
  {126,9,9,9,126}, {127,73,73,73,54}, {62,65,65,65,34}, {127,65,65,34,28},
  {127,73,73,73,65}, {127,9,9,9,1}, {62,65,73,73,122}, {127,8,8,8,127},
  {65,65,127,65,65}, {32,64,64,64,63}, {127,8,20,34,65}, {127,64,64,64,64},
  {127,2,12,2,127}, {127,4,8,16,127}, {62,65,65,65,62}, {127,9,9,9,6},
  {62,65,81,33,94}, {127,9,25,41,70}, {38,73,73,73,50}, {1,1,127,1,1},
  {63,64,64,64,63}, {31,32,64,32,31}, {63,64,56,64,63}, {99,20,8,20,99},
  {7,8,112,8,7}, {97,81,73,69,67},
  {62,81,73,69,62}, {0,66,127,64,0}, {98,81,73,73,70}, {34,65,73,73,54},
  {24,20,18,127,16}, {39,69,69,69,57}, {60,74,73,73,48}, {1,113,9,5,3},
  {54,73,73,73,54}, {6,73,73,41,30}
};
uint8_t glyph(char character, int column) {
  unsigned char c = static_cast<unsigned char>(character);
  if (c >= 'a' && c <= 'z') c = uint8_t(c - 'a' + 'A');
  if (c >= 'A' && c <= 'Z') return kLetters[c-'A'][column];
  if (c >= '0' && c <= '9') return kLetters[c-'0'+26][column];
  switch (c) {
    case '-': return 8;
    case '_': return 64;
    case '.': return column == 2 ? 64 : 0;
    case ',': return column == 1 ? 64 : column == 2 ? 32 : 0;
    case ':': return column == 2 ? 36 : 0;
    case ';': return column == 1 ? 64 : column == 2 ? 36 : 0;
    case '!': return column == 2 ? 95 : 0;
    case '?': { constexpr uint8_t v[5] = {2,1,81,9,6}; return v[column]; }
    case '+': return column == 2 ? 62 : 8;
    case '=': return 20;
    case '/': { constexpr uint8_t v[5] = {64,32,16,8,4}; return v[column]; }
    case '%': { constexpr uint8_t v[5] = {99,19,8,100,99}; return v[column]; }
    case '<': { constexpr uint8_t v[5] = {8,20,34,65,0}; return v[column]; }
    case '>': { constexpr uint8_t v[5] = {0,65,34,20,8}; return v[column]; }
    case '(': { constexpr uint8_t v[5] = {0,28,34,65,0}; return v[column]; }
    case ')': { constexpr uint8_t v[5] = {0,65,34,28,0}; return v[column]; }
    case '\'': return column == 2 ? 3 : 0;
    case '"': return (column == 1 || column == 3) ? 3 : 0;
    case '*': { constexpr uint8_t v[5] = {20,8,62,8,20}; return v[column]; }
    case '#': return (column == 1 || column == 3) ? 127 : 20;
    default: return 0;
  }
}
int textWidth(const char* text, int scale = 1) {
  if (!text || !*text) return 0;
  return int(std::min<size_t>(std::strlen(text), 192)) * 6 * scale - scale;
}
uint32_t hash(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16);
}
unsigned bits(unsigned mask) {
  unsigned n = 0;
  for (; mask; mask >>= 1) n += mask & 1u;
  return n;
}
struct Canvas {
  int x, y, count;
  uint16_t* out;
  void pixel(int px, int py, uint16_t color) const {
    if (py == y && px >= x && px < x + count) out[px-x] = color;
  }
  void span(int first, int last, uint16_t color) const {
    const int lo = std::max(first, x), hi = std::min(last, x+count-1);
    if (lo <= hi) std::fill(out + lo-x, out + hi-x+1, color);
  }
  void rect(int rx, int ry, int width, int height, uint16_t color) const {
    if (y >= ry && y < ry+height) span(rx, rx+width-1, color);
  }
  void box(int rx, int ry, int width, int height, uint16_t fill, uint16_t border) const {
    if (y < ry || y >= ry+height || width < 4 || height < 4) return;
    int inset = (y == ry || y == ry+height-1) ? 2 : (y == ry+1 || y == ry+height-2) ? 1 : 0;
    span(rx+inset, rx+width-inset-1, (y == ry || y == ry+height-1) ? border : fill);
    if (y > ry && y < ry+height-1) {
      pixel(rx+inset, y, border); pixel(rx+width-inset-1, y, border);
    }
  }
  void line(int x0, int y0, int x1, int y1, uint16_t color, bool dashed = false) const {
    if (y < std::min(y0,y1) || y > std::max(y0,y1)) return;
    if (y0 == y1) {
      if (!dashed) span(std::min(x0,x1),std::max(x0,x1),color);
      else for (int px = std::min(x0,x1); px <= std::max(x0,x1); ++px) if ((px/4)%2==0) pixel(px,y,color);
      return;
    }
    const int lo = std::min(x0,x1), hi = std::max(x0,x1);
    const int dx = x1-x0, dy = y1-y0;
    // Pixel coverage for shallow lines; bounded by this span, not screen width.
    for (int px = std::max(lo,x); px <= std::min(hi,x+count-1); ++px) {
      if (dashed && (px/4)%2) continue;
      if (std::abs(dx) >= std::abs(dy) && dx != 0) {
        if (y == y0 + (px-x0)*dy/dx) pixel(px,y,color);
      } else if (px == x0+(y-y0)*dx/dy) pixel(px,y,color);
    }
  }
  void circle(int cx, int cy, int radius, uint16_t color, bool filled) const {
    const int dy = y-cy;
    if (std::abs(dy) > radius) return;
    const int rr = radius*radius;
    for (int px = std::max(cx-radius,x); px <= std::min(cx+radius,x+count-1); ++px) {
      const int d = (px-cx)*(px-cx)+dy*dy;
      if (d <= rr && (filled || d >= (radius-1)*(radius-1))) pixel(px,y,color);
    }
  }
  void diamond(int cx, int cy, int radius, uint16_t color, bool filled=false) const {
    const int dy = std::abs(y-cy);
    if (dy > radius) return;
    if (filled) span(cx-radius+dy,cx+radius-dy,color);
    else { pixel(cx-radius+dy,y,color); pixel(cx+radius-dy,y,color); }
  }
  void text(int tx, int ty, const char* value, uint16_t color, int scale=1, int maxWidth=320) const {
    if (!value || scale < 1 || y < ty || y >= ty+7*scale) return;
    const int glyphRow = (y-ty)/scale;
    const int maxCharacters = std::min(192,maxWidth/(6*scale));
    for (int i=0; i<maxCharacters && value[i]; ++i) {
      const int gx=tx+i*6*scale;
      if (gx+5*scale <= x) continue;
      if (gx >= x+count) break;
      for (int col=0;col<5;++col) if (glyph(value[i],col)&(1u<<glyphRow)) span(gx+col*scale,gx+(col+1)*scale-1,color);
    }
  }
  void centered(int cx, int ty, const char* value, uint16_t color, int scale=1, int maxWidth=320) const {
    text(cx-std::min(textWidth(value,scale),maxWidth)/2,ty,value,color,scale,maxWidth);
  }
  void wrapped(int tx,int ty,int width,int maxLines,const char* value,uint16_t color,int scale=1,int spacing=4) const {
    if (!value || !*value) return;
    const int lineHeight=7*scale+spacing;
    const int wanted=(y-ty)/lineHeight;
    if (y<ty || wanted>=maxLines || (y-ty)%lineHeight>=7*scale) return;
    const int chars=std::min(95,width/(6*scale));
    if (chars<1) return;
    const char* cursor=value;
    for (int line=0;line<=wanted && *cursor;++line) {
      while (*cursor==' ' || *cursor=='\n') ++cursor;
      int length=0,lastSpace=-1;
      while (cursor[length] && cursor[length]!='\n' && length<chars) {
        if (cursor[length]==' ') lastSpace=length;
        ++length;
      }
      if (length==chars && cursor[length] && cursor[length]!=' ' && lastSpace>0) length=lastSpace;
      if (line==wanted) {
        char buffer[96];
        std::memcpy(buffer,cursor,size_t(length));buffer[length]=0;
        text(tx,ty+line*lineHeight,buffer,color,scale,width);
        return;
      }
      cursor+=length;
      if (*cursor=='\n') ++cursor;
    }
  }
  void button(int bx,int by,int width,int height,const char* label,uint16_t accent,bool primary=false,bool enabled=true) const {
    const uint16_t border=enabled?accent:kBorder;
    box(bx,by,width,height,primary&&enabled?rgb(23,59,60):kPanel,border);
    centered(bx+width/2,by+(height-7)/2,label,enabled?(primary?kText:accent):kMuted,1,width-12);
  }
};

void backdrop(const Canvas& c,bool mountains=false) {
  const unsigned glow = unsigned(std::max(0,100-std::abs(c.y-70)))/13;
  c.span(0,319,rgb(7+glow/2,15+glow,25+glow*2));
  for (unsigned i=0;i<46;++i) {
    const uint32_t h=hash(i+0x4219u);
    const int sx=int(h%320u),sy=10+int((h>>11)%178u);
    if (c.y==sy) c.pixel(sx,sy,i%7?kFaint:kMuted);
  }
  if (!mountains) return;
  // Original geometric skyline: a calm, bounded-cost backdrop rather than a
  // scrolling effect. All menus remain static with reduced motion enabled.
  for (int px=c.x;px<c.x+c.count;++px) {
    const int peak1=119-std::max(0,46-std::abs(px-48)/2);
    const int peak2=135-std::max(0,62-std::abs(px-258)/2);
    if(c.y>=std::min(peak1,peak2)) c.pixel(px,c.y,rgb(13,36,48));
    const int ridge=153-std::max(0,35-std::abs(px-176)/3);
    if(c.y>=ridge) c.pixel(px,c.y,rgb(17,48,55));
    if(c.y>=181) c.pixel(px,c.y,rgb(9,26+(c.y-181)/8,37+(c.y-181)/10));
  }
  c.line(0,181,319,181,kBorder);
  c.diamond(260,73,25,rgb(69,114,119));
  c.diamond(260,73,18,rgb(110,179,169));
  c.diamond(260,73,6,kMint,true);
  c.line(260,99,260,167,rgb(54,102,103));
}
void header(const Canvas& c,const char* title,const char* eyebrow=nullptr) {
  c.rect(0,0,320,34,kBackground);
  c.rect(0,33,320,1,kBorder);
  c.text(12,eyebrow?16:11,title,kText,1,270);
  if(eyebrow)c.text(12,4,eyebrow,kMint,1,270);
  c.box(281,4,33,25,kPanel,kBorder);
  c.text(292,13,"X",kMuted);
}
void footer(const Canvas& c,const char* center, bool arrows=false) {
  c.rect(0,203,320,37,kBackground);
  c.rect(0,203,320,1,kBorder);
  if(arrows){
    c.button(6,208,51,27,"<",kMint);
    c.button(263,208,51,27,">",kMint);
    c.button(64,208,192,27,center,kMuted);
  }else c.button(8,208,304,27,center,kMint);
}
void progress(const Canvas& c,const UiModel& m,int y) {
  char buffer[64];
  std::snprintf(buffer,sizeof(buffer),"%u/6 SIGNALS   %u/%u SITES   %u/%u RELICS",bits(m.beaconMask & 63u),unsigned(m.surveys),unsigned(m.surveyTotal),unsigned(m.relics),unsigned(m.relicTotal));
  c.centered(160,y,buffer,kMuted,1,308);
}
void titleScreen(const Canvas& c,const UiModel& m) {
  backdrop(c,true);
  c.text(18,18,"CYD  /  A POCKET EXPEDITION",kMint);
  c.text(16,43,"WANDER",kText,4);
  c.text(19,81,"THE LANTERN ATLAS",kAmber);
  c.wrapped(20,103,214,3,"Six forgotten reaches. Follow the old paths. Bring the beacons home.",kText,1,5);
  if(m.hasSave){
    c.button(16,151,288,34,"CONTINUE JOURNEY",kMint,true);
    c.button(16,193,166,31,"NEW JOURNEY",kMuted);
    c.button(190,193,114,31,"HOW TO PLAY",kMuted);
  }else{
    c.button(16,156,288,36,"BEGIN JOURNEY",kMint,true);
    c.button(16,200,288,28,"HOW TO PLAY",kMuted);
  }
  if(m.saveFailed)c.centered(160,232,"SAVE UNAVAILABLE - JOURNEY STILL PLAYABLE",kAmber,1,310);
}
void exploreScreen(const Canvas& c,const UiModel& m) {
  const unsigned region=std::min(kUiRegionCount-1,unsigned(m.region));
  const uint16_t accent=m.highContrast?rgb(255,255,255):kColors[region];
  const uint16_t surface=m.highContrast?rgb(0,0,0):kBackground;
  const uint16_t textColor=m.highContrast?rgb(255,255,255):kText;
  const uint16_t muted=m.highContrast?rgb(225,235,239):kMuted;
  const uint16_t border=m.highContrast?rgb(167,194,203):kBorder;
  c.rect(0,0,320,25,surface);
  c.rect(0,24,320,1,accent);
  char number[8];std::snprintf(number,sizeof(number),"%02u",region+1);
  c.box(6,4,22,16,kPanel,accent);c.text(11,9,number,accent);
  c.text(36,9,kNames[region],textColor,1,233);
  c.rect(276,0,44,25,kPanel);
  for(int i=0;i<3;++i)c.rect(292,7+i*4,13,2,textColor);
  if(m.hints && m.objective && *m.objective){
    const bool twoLines=textWidth(m.objective)>222;
    c.box(6,31,248,twoLines?42:30,surface,border);
    c.diamond(15,40,2,accent,true);
    c.wrapped(24,37,222,2,m.objective,textColor,1,3);
    char detail[48];std::snprintf(detail,sizeof(detail),"%u M   %u/%u SITES IN THIS REACH",unsigned(m.distance),unsigned(m.regionSurveys),unsigned(m.regionSurveyTotal));
    c.text(13,twoLines?61:49,detail,muted,1,235);
  }
  if(m.compass){
    const unsigned quadrant=((unsigned(m.heading)+4096u)/8192u)&7u;
    constexpr const char* bearings[]={"N","NE","E","SE","S","SW","W","NW"};
    c.box(267,31,47,30,surface,border);
    c.centered(290,37,bearings[quadrant],accent);
    c.line(274,52,307,52,border);
    c.diamond(290,52,3,accent,true);
  }
  const bool hasNotice=m.notice && *m.notice;
  if(hasNotice){
    c.box(8,157,304,39,surface,m.saveFailed?kAmber:accent);
    c.wrapped(16,166,287,2,m.notice,m.saveFailed?kAmber:textColor,1,5);
  }else{
    c.box(8,181,89,17,surface,border);
    c.text(15,186,m.walking?(m.reverse?"BACKTRACKING":"WALKING"):"STANDING",m.walking?accent:muted);
    if(m.hints){
      c.box(103,181,209,17,surface,border);
      c.centered(207,186,"TAP CENTRE TO WALK / STOP",textColor,1,198);
    }
  }
  c.rect(0,203,320,37,surface);c.rect(0,203,320,1,accent);
  c.rect(64,204,1,36,border);c.rect(255,204,1,36,border);
  const int reverseX=m.leftHanded?288:32, atlasX=m.leftHanded?32:288;
  c.centered(reverseX,213,m.reverse?"FORWARD":"REVERSE",muted,1,62);
  c.centered(reverseX,226,m.reverse?">>":"<<",accent);
  c.centered(atlasX,219,"ATLAS",accent,1,62);
  c.centered(160,211,m.action&&*m.action?m.action:"LOOK CLOSER",accent,1,181);
  c.centered(160,226,m.actionDetail,muted,1,180);
}
void pauseScreen(const Canvas& c,const UiModel& m) {
  backdrop(c);
  header(c,"TAKE A BREATH","EXPEDITION PAUSED");
  c.button(12,44,296,36,"RESUME JOURNEY",kMint,true);
  c.button(12,86,142,36,"ATLAS",kMint);c.button(166,86,142,36,"FIELD JOURNAL",kMint);
  c.button(12,128,142,36,"SETTINGS",kMuted);c.button(166,128,142,36,"HOW TO PLAY",kMuted);
  c.button(12,170,142,36,"SAVE JOURNEY",kMuted);c.button(166,170,142,36,"RETURN TO CAMP",kAmber);
  progress(c,m,219);
  if(m.notice&&*m.notice)c.centered(160,232,m.notice,m.saveFailed?kAmber:kMint,1,308);
  else if(m.continuationStarted){
    char detail[64];std::snprintf(detail,sizeof(detail),"FAR: %u/4 LIGHTS  %u/12 SITES  %u/4 KEEPSAKES",unsigned(m.continuationBeacons),unsigned(m.continuationSurveys),unsigned(m.continuationRelics));
    c.centered(160,232,detail,kMint,1,308);
  }
}
void atlasScreen(const Canvas& c,const UiModel& m) {
  backdrop(c);
  const bool far=m.atlasPage!=0;
  header(c,far?"THE FAR LANTERNS":"THE ORIGINAL SIX",far?"OPTIONAL EXPEDITION / II":"LANTERN ATLAS / I");
  const bool canOpenFar=m.continuationAvailable||m.continuationStarted;
  c.button(170,5,105,24,far?"FIRST ATLAS":canOpenFar?"FAR LANTERNS":"HOME FIRST",kMint,false,far||canOpenFar);
  const unsigned count=far?4:6,offset=far?6:0;
  const int* nodeX=far?kFarNodeX:kNodeX;const int* nodeY=far?kFarNodeY:kNodeY;
  constexpr unsigned originalEdges[6][2]={{0,1},{0,2},{1,3},{2,3},{3,4},{3,5}};
  constexpr unsigned farEdges[4][2]={{0,1},{0,2},{1,3},{2,3}};
  for(unsigned n=0;n<(far?4u:6u);++n){
    const unsigned* edge=far?farEdges[n]:originalEdges[n];
    const bool open=(m.unlockedMask&(1u<<(offset+edge[1])))!=0;
    c.line(nodeX[edge[0]],nodeY[edge[0]],nodeX[edge[1]],nodeY[edge[1]],open?kBorder:kFaint,!open);
  }
  for(unsigned local=0;local<count;++local){
    const unsigned i=offset+local;
    const bool unlocked=(m.unlockedMask&(1u<<i))!=0;
    const bool lit=(m.beaconMask&(1u<<i))!=0;
    const bool selected=m.selectedRegion==i;
    const uint16_t accent=unlocked?kColors[i]:kMuted;
    const int nx=nodeX[local],ny=nodeY[local];
    if(selected)c.circle(nx,ny,20,kText,false);
    c.circle(nx,ny,14,kBackground,true);c.circle(nx,ny,14,accent,false);
    if(lit)c.diamond(nx,ny,7,accent,true);
    else if(unlocked){char n[3];std::snprintf(n,sizeof(n),"%u",i+1);c.centered(nx,ny-3,n,accent);}
    else {c.rect(nx-4,ny-2,9,7,kBorder);c.box(nx-3,ny-7,7,7,kBackground,kMuted);}
    if(m.region==i)c.rect(nx-3,ny+17,7,2,kMint);
    const bool above=far?local==1:(local==1||local==4);
    c.centered(nx,ny+(above?-24:23),kShortNames[i],selected?kText:kMuted,1,77);
  }
  c.box(8,158,304,40,kPanel,kBorder);
  c.text(16,166,uiRegionName(m.selectedRegion),uiRegionColor(m.selectedRegion),1,286);
  const unsigned selected=std::min(kUiRegionCount-1,unsigned(m.selectedRegion));
  const bool unlocked=(m.unlockedMask&(1u<<selected))!=0;
  const char* state = far&&!m.continuationStarted ? "A NEW CHART. YOUR FIRST JOURNEY STAYS WHOLE." :
    !unlocked ? (far?"RESTORE LINKED INSTRUMENTS TO OPEN THE WAY":"LIGHT EARLIER BEACONS TO OPEN THIS ROUTE") :
    m.selectedRegion==m.region?"YOU ARE HERE / A SAFE WAY BACK TO CAMP":
    (m.beaconMask&(1u<<selected))?"BEACON RESTORED / READY TO REVISIT":"ROUTE OPEN / A NEW SIGNAL AWAITS";
  c.text(16,182,state,kMuted,1,288);
  c.rect(0,203,320,37,kBackground);c.rect(0,203,320,1,kBorder);
  c.button(8,208,70,27,"BACK",kMuted);
  const bool begin=far&&!m.continuationStarted;
  c.button(86,208,226,27,begin?"BEGIN FAR LANTERNS":m.selectedRegion==m.region?"RETURN TO CAMP":"TRAVEL TO REACH",kMint,true,begin?m.continuationAvailable:m.canTravel);
}

void journalScreen(const Canvas& c,const UiModel& m) {
  backdrop(c);
  char page[32];std::snprintf(page,sizeof(page),"FIELD JOURNAL / %u OF %u",unsigned(m.journalPage)+1,unsigned(std::max(uint8_t(1),m.journalPages)));
  header(c,page);
  c.box(10,44,300,151,kPanel,kBorder);
  c.rect(17,53,3,129,uiRegionColor(m.region));
  c.wrapped(29,56,267,2,m.journalTitle,kAmber,1,5);
  c.rect(29,82,265,1,kBorder);
  c.wrapped(29,95,263,8,m.journalBody,kText,1,6);
  footer(c,"BACK",true);
}
void settingRow(const Canvas& c,int y,const char* label,const char* value,bool selected=false) {
  c.box(10,y,300,28,kPanel,selected?kMint:kBorder);
  c.text(19,y+10,label,kText,1,225);
  c.rect(249,y+5,1,18,kBorder);
  c.centered(279,y+10,value,kMint,1,49);
}
void settingsScreen(const Canvas& c,const UiModel& m) {
  backdrop(c);
  header(c,m.settingsPage%2?"COMFORT & GUIDANCE":"MOVEMENT & DISPLAY","SETTINGS / TAP TO CHANGE");
  if(m.settingsPage%2==0){
    constexpr const char* speeds[]={"GENTLE","NORMAL","BRISK"};
    char brightness[12],sensitivity[12];
    std::snprintf(brightness,sizeof(brightness),"%u%%",unsigned(m.brightness));
    std::snprintf(sensitivity,sizeof(sensitivity),"%u/5",unsigned(m.sensitivity));
    settingRow(c,40,"WALKING PACE",speeds[std::min(2u,unsigned(m.speed))]);
    settingRow(c,72,"SCREEN BRIGHTNESS",brightness);
    settingRow(c,104,"STEERING SENSITIVITY",sensitivity);
    settingRow(c,136,"LEFT-HANDED BUTTONS",m.leftHanded?"ON":"OFF");
    settingRow(c,168,"INVERT STEERING",m.invertSteering?"ON":"OFF");
  }else{
    settingRow(c,40,"SHOW COMPASS",m.compass?"ON":"OFF");
    settingRow(c,72,"SHOW OBJECTIVE HINTS",m.hints?"ON":"OFF");
    settingRow(c,104,"CALM MOTION",m.reducedMotion?"ON":"OFF");
    settingRow(c,136,"HIGH CONTRAST HUD",m.highContrast?"ON":"OFF");
    c.wrapped(18,176,284,2,"You can stop at any time. No time limit. No lost discoveries.",kMuted,1,4);
  }
  footer(c,m.settingsPage%2?"BACK  /  2 OF 2":"BACK  /  1 OF 2",true);
}
void dialogueScreen(const Canvas& c,const UiModel& m) {
  // Leave the live landscape visible around the journal-like discovery card.
  c.box(9,39,302,157,kBackground,uiRegionColor(m.region));
  c.text(21,51,"FIELD RECORD",uiRegionColor(m.region));
  c.wrapped(21,69,280,2,m.title,kText,1,5);
  c.rect(21,94,278,1,kBorder);
  c.wrapped(21,105,278,6,m.body,kText,1,5);
  c.button(40,205,240,28,"CONTINUE EXPLORING",kMint,true);
}
void endingScreen(const Canvas& c,const UiModel& m) {
  if(m.continuationCompleted){
    backdrop(c,true);c.centered(160,12,"ROOM FOR THE NEXT LIGHT",kMint);
    c.centered(160,33,"FAR LIGHTS",kText,3);c.centered(160,61,"ANSWER",kText,3);
    for(unsigned i=0;i<4;++i){const int px=70+int(i)*60;c.diamond(px,98,7,kColors[6+i],true);if(i<3)c.line(px+11,98,px+49,98,kBorder);}
    c.wrapped(18,115,284,6,m.body,kText,1,5);
    c.centered(160,191,"BOTH ATLASES REMAIN OPEN",kMint,1,300);
    c.button(16,204,288,29,"KEEP WANDERING",kMint,true);return;
  }
  backdrop(c,true);
  c.centered(160,14,"THE SIGNAL HAS COME HOME",kMint);
  c.centered(160,36,"THE REACH",kText,3);
  c.centered(160,64,"ANSWERS",kText,3);
  for(unsigned i=0;i<6;++i){
    const int px=60+int(i)*40;
    c.diamond(px,108,8,kColors[i],true);
    if(i<5)c.line(px+12,108,px+28,108,kBorder);
  }
  c.wrapped(22,130,276,4,"Every beacon carries a memory. Together, they make a way home. The paths remain open; your story is still being written.",kText,1,5);
  progress(c,m,183);
  c.button(16,204,288,29,"KEEP WANDERING",kMint,true);
}
void confirmScreen(const Canvas& c) {
  backdrop(c);
  c.box(12,30,296,160,kPanel,kAmber);
  c.text(26,46,"BEGIN A NEW JOURNEY?",kAmber,2,270);
  c.wrapped(27,86,267,5,"Starting again replaces your saved journey. Your current discoveries will be lost. Keep exploring if there is still more you want to see.",kText,1,7);
  c.button(12,201,145,32,"KEEP JOURNEY",kMint,true);
  c.button(165,201,143,32,"START NEW",kAmber);
}
void helpScreen(const Canvas& c,const UiModel& m) {
  backdrop(c);header(c,"HOW TO WANDER");
  c.text(14,43,"TOUCH THE WORLD",kMint);
  c.text(14,58,"LEFT / RIGHT: HOLD TO STEER",kText);
  c.text(14,71,"MIDDLE: TAP TO WALK OR STOP",kText);
  c.text(14,84,"REVERSE: CHANGE TRAVEL DIRECTION",kText);
  c.text(14,106,m.continuationStarted?"QUIET INSTRUMENTS":"LOOK CLOSER",kAmber);
  c.text(14,121,"APPROACH MARKERS; TAP THE ACTION",kText);
  c.text(14,134,m.continuationStarted?"READ CLUES, TRY SETTINGS, THEN RESTORE":"SURVEY 3 SITES, THEN LIGHT THE BEACON",kText);
  c.text(14,147,m.continuationStarted?"NO TIMER. YOUR EARLIER NOTES STAY SAFE.":"NEW ROUTES OPEN IN YOUR ATLAS",kText);
  c.text(14,159,"KEEPSAKES WAIT IN THE SIDE LANES",kAmber);
  c.text(14,173,"BOOT PAUSES. YOUR JOURNEY AUTOSAVES.",kMuted);
  c.text(14,186,m.continuationStarted?"RETURN THE FAR LIGHTS TO TERRACE CAMP.":"RETURN TO THE FIRST CAMP AT THE END.",kMuted);
  footer(c,"BACK");
}
void mechanismScreen(const Canvas& c,const UiModel& m) {
  backdrop(c);header(c,m.mechanismTitle,"INSTRUMENT / CHOOSE A SETTING");
  c.wrapped(14,42,292,3,m.mechanismBody,kText,1,5);
  c.wrapped(14,81,292,2,m.mechanismStatus,kAmber,1,3);
  const char* labels[]={m.choice0,m.choice1,m.choice2};
  for(unsigned i=0;i<3;++i){
    const bool enabled=(m.choiceEnabledMask&(1u<<i))!=0;
    c.button(12,101+int(i)*35,296,32,labels[i],kMint,m.selectedChoice==i,enabled);
  }
  footer(c,"BACK TO THE TRAIL");
}

} // namespace

const char* uiRegionName(unsigned region) {return kNames[std::min(kUiRegionCount-1,region)];}
uint16_t uiRegionColor(unsigned region) {return kColors[std::min(kUiRegionCount-1,region)];}
UiAction hitTest(const UiModel& m,int x,int y) {
  if(x<0||x>=320||y<0||y>=240)return UiAction::None;
  const auto inside=[&](int bx,int by,int width,int height){return x>=bx&&x<bx+width&&y>=by&&y<by+height;};
  switch(m.screen){
    case Screen::Title:
      if(m.hasSave){
        if(inside(16,151,288,34))return UiAction::Continue;
        if(inside(16,193,166,31))return UiAction::NewJourney;
        if(inside(190,193,114,31))return UiAction::Help;
      }else{
        if(inside(16,156,288,36))return UiAction::NewJourney;
        if(inside(16,200,288,28))return UiAction::Help;
      }
      break;
    case Screen::Explore:
      if(x>=276&&y<25)return UiAction::Pause;
      if(y>=204){
        if(x<64)return m.leftHanded?UiAction::Atlas:UiAction::Reverse;
        if(x>=256)return m.leftHanded?UiAction::Reverse:UiAction::Atlas;
        return UiAction::Interact;
      }
      break;
    case Screen::Pause:
      if(inside(281,4,33,25)||inside(12,44,296,36))return UiAction::Resume;
      if(inside(12,86,142,36))return UiAction::Atlas;
      if(inside(166,86,142,36))return UiAction::Journal;
      if(inside(12,128,142,36))return UiAction::Settings;
      if(inside(166,128,142,36))return UiAction::Help;
      if(inside(12,170,142,36))return UiAction::Save;
      if(inside(166,170,142,36))return UiAction::ReturnCamp;
      break;
    case Screen::Atlas: {
      const bool far=m.atlasPage!=0;
      if(inside(281,4,33,25)||inside(8,208,70,27))return UiAction::Back;
      if(inside(170,5,105,24)){
        if(far)return UiAction::AtlasOriginal;
        if(m.continuationAvailable||m.continuationStarted)return UiAction::AtlasContinuation;
      }
      if(inside(86,208,226,27)){
        if(far&&!m.continuationStarted)return m.continuationAvailable?UiAction::BeginContinuation:UiAction::None;
        if(m.canTravel)return UiAction::Travel;
      }
      const int* nodeX=far?kFarNodeX:kNodeX;const int* nodeY=far?kFarNodeY:kNodeY;
      for(unsigned i=0;i<(far?4u:6u);++i)if(inside(nodeX[i]-22,nodeY[i]-22,44,44))
        return UiAction(unsigned(UiAction::SelectRegion0)+i+(far?6u:0u));
      break;
    }
    case Screen::Journal:
      if(inside(281,4,33,25)||inside(64,208,192,27))return UiAction::Back;
      if(inside(6,208,51,27))return UiAction::Previous;
      if(inside(263,208,51,27))return UiAction::Next;
      break;
    case Screen::Settings:
      if(inside(281,4,33,25)||inside(64,208,192,27))return UiAction::Back;
      if(inside(6,208,51,27))return UiAction::Previous;
      if(inside(263,208,51,27))return UiAction::Next;
      if(x>=10&&x<310&&y>=40&&y<196){
        const int row=(y-40)/32;
        if((y-40)%32>=28)break;
        constexpr UiAction first[]={UiAction::CycleSpeed,UiAction::CycleBrightness,UiAction::CycleSensitivity,UiAction::ToggleLeftHanded,UiAction::ToggleInvert};
        constexpr UiAction second[]={UiAction::ToggleCompass,UiAction::ToggleHints,UiAction::ToggleMotion,UiAction::ToggleContrast,UiAction::None};
        if(row>=0&&row<5)return (m.settingsPage%2?second:first)[row];
      }
      break;
    case Screen::Dialogue:
      if(inside(40,205,240,28))return UiAction::Resume;
      break;
    case Screen::Ending:
      if(inside(16,204,288,29))return UiAction::Resume;
      break;
    case Screen::ConfirmNew:
      if(inside(12,201,145,32))return UiAction::Cancel;
      if(inside(165,201,143,32))return UiAction::ConfirmNew;
      break;
    case Screen::Help:
      if(inside(281,4,33,25)||inside(8,208,304,27))return UiAction::Back;
      break;
    case Screen::Mechanism:
      if(inside(281,4,33,25)||inside(8,208,304,27))return UiAction::Back;
      for(unsigned i=0;i<3;++i)if(inside(12,101+int(i)*35,296,32)&&(m.choiceEnabledMask&(1u<<i)))
        return UiAction(unsigned(UiAction::Choice0)+i);
      break;
  }
  return UiAction::None;
}
void drawSpan(const UiModel& m,int x,int y,int count,uint16_t* output) {
  if(!output||y<0||y>=240||x<0||x>=320||count<=0)return;
  count=std::min(count,320-x);
  const Canvas c{x,y,count,output};
  switch(m.screen){
    case Screen::Title:titleScreen(c,m);break;
    case Screen::Explore:exploreScreen(c,m);break;
    case Screen::Pause:pauseScreen(c,m);break;
    case Screen::Atlas:atlasScreen(c,m);break;
    case Screen::Journal:journalScreen(c,m);break;
    case Screen::Settings:settingsScreen(c,m);break;
    case Screen::Dialogue:dialogueScreen(c,m);break;
    case Screen::Ending:endingScreen(c,m);break;
    case Screen::ConfirmNew:confirmScreen(c);break;
    case Screen::Help:helpScreen(c,m);break;
    case Screen::Mechanism:mechanismScreen(c,m);break;
  }
}
const char* uiActionName(UiAction action) {
  switch(action){
    case UiAction::None:return "none";case UiAction::Continue:return "continue";
    case UiAction::NewJourney:return "new";case UiAction::ConfirmNew:return "confirm-new";
    case UiAction::Cancel:return "cancel";case UiAction::Resume:return "resume";
    case UiAction::Pause:return "pause";case UiAction::Atlas:return "atlas";
    case UiAction::Journal:return "journal";case UiAction::Settings:return "settings";
    case UiAction::Help:return "help";case UiAction::Back:return "back";
    case UiAction::Reverse:return "reverse";case UiAction::Interact:return "interact";
    case UiAction::Travel:return "travel";case UiAction::ReturnCamp:return "camp";
    case UiAction::Save:return "save";case UiAction::Previous:return "previous";case UiAction::Next:return "next";
    case UiAction::ToggleCompass:return "compass";case UiAction::ToggleHints:return "hints";
    case UiAction::ToggleMotion:return "calm-motion";case UiAction::ToggleContrast:return "contrast";
    case UiAction::ToggleInvert:return "invert";case UiAction::ToggleLeftHanded:return "left-hand";
    case UiAction::CycleSpeed:return "pace";case UiAction::CycleBrightness:return "brightness";
    case UiAction::CycleSensitivity:return "sensitivity";
    case UiAction::BeginContinuation:return "begin-far-lanterns";
    case UiAction::AtlasOriginal:return "first-atlas";
    case UiAction::AtlasContinuation:return "far-atlas";
    case UiAction::Choice0:return "choice-0";case UiAction::Choice1:return "choice-1";case UiAction::Choice2:return "choice-2";
    default:return "select-region";
  }
}
} // namespace wander
