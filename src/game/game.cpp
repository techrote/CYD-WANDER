#include "wander/game.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace wander {
namespace {
bool isDown(const bool* keys,Key key){return keys[static_cast<unsigned>(key)];}
const char* storyPrologue="The long night has left the Lantern Atlas blank. You are its last wayfinder. Cross six forgotten reaches, survey three landmarks in each, then wake their beacons. Their light will reveal the way onward. When all six shine, return to the first camp.";
const char* storyEnding="Across the flooded crystal, the silent halls and the far dunes, six lights answer. The Atlas is whole again. You brought no empire back; you brought the paths home. Your journey is complete. Every reach remains open: find the hidden keepsakes and fill the last pages at your own pace.";
}

bool Game::initialize(const uint8_t* saveData,size_t size) {
  walking_=reverse_=false;pressed_=needsRelease_=dragged_=false;touchSteer_=0;
  accumulator_=ticks_=clockMs_=saveClockMs_=0;savePending_=saveFailed_=false;notice_="";noticeUntil_=0;
  std::fill_n(keys_,static_cast<unsigned>(Key::Count),false);
  hasSave_=saveData && size && campaign_.deserialize(saveData,size);
  if(saveData && size && !hasSave_)showNotice("Save unreadable. A new journey is available.",10000);
  const auto& p=campaign_.state();
  if(!world_.enter(p.region,campaign_.seedForRegion(p.region),p.xQ8,p.laneQ8))return false;
  selectedRegion_=p.region;screen_=Screen::Title;syncUi();return true;
}
void Game::showNotice(const char* text,uint32_t duration){notice_=text;noticeUntil_=clockMs_+duration;}
void Game::cancelInput() {
  std::fill_n(keys_,static_cast<unsigned>(Key::Count),false);
  touchSteer_=0;pressed_=false;pressedAction_=UiAction::None;
  needsRelease_=true;dragged_=false;accumulator_=0;
}
void Game::changeScreen(Screen screen) {
  screen_=screen;walking_=false;cancelInput();syncUi();
}
void Game::newJourney() {
  campaign_.newJourney();
  if(!world_.enter(0,campaign_.seedForRegion(0))) {showNotice("Unable to open this reach.");return;}
  selectedRegion_=0;journalPage_=settingsPage_=0;reverse_=false;
  messageTitle_="THE LANTERN ATLAS";messageBody_=storyPrologue;
  campaign_.markHelpSeen();savePending_=true;returnScreen_=Screen::Help;
  changeScreen(Screen::Dialogue);
}
void Game::travel(unsigned region) {
  if(!campaign_.unlocked(region)){showNotice("Restore the linked beacons to open this route.");syncUi();return;}
  if(!world_.enter(region,campaign_.seedForRegion(region))) {showNotice("Unable to open this reach.");return;}
  const bool first=!campaign_.visited(region);
  campaign_.enterRegion(region);selectedRegion_=uint8_t(region);reverse_=false;
  savePending_=true;
  if(first){messageTitle_=campaign_.region().name;messageBody_=campaign_.region().introduction;returnScreen_=Screen::Explore;changeScreen(Screen::Dialogue);}
  else {changeScreen(Screen::Explore);showNotice("Camp reached. Your journal is safe.");}
}
void Game::interact() {
  const auto event=campaign_.interact();
  if(event.kind==EventKind::None){
    walking_=!walking_;
    showNotice(walking_?"Walking. Hold the sides to steer.":"Stopped. Take a look around.",2200);
    syncUi();return;
  }
  if(event.changed)savePending_=true;
  if(event.kind==EventKind::JourneyComplete){changeScreen(Screen::Ending);return;}
  messageTitle_=event.title;messageBody_=event.text;returnScreen_=Screen::Explore;
  changeScreen(Screen::Dialogue);
}
void Game::saved(bool success) {
  savePending_=false;saveFailed_=!success;
  if(success){hasSave_=true;showNotice("Journey saved.",1800);}
  else showNotice("Save failed. Keep playing; retry SAVE in the menu.",10000);
  syncUi();
}
void Game::menu() {
  if(screen_==Screen::Explore){savePending_=true;changeScreen(Screen::Pause);}
  else if(screen_==Screen::Pause)changeScreen(Screen::Explore);
  else if(screen_==Screen::Title)activate(hasSave_?UiAction::Continue:UiAction::NewJourney);
  else activate(UiAction::Back);
}
void Game::activate(UiAction action) {
  const int select=int(action)-int(UiAction::SelectRegion0);
  if(select>=0&&select<int(kRegionCount)) {selectedRegion_=uint8_t(select);syncUi();return;}
  auto settings=campaign_.settings();
  bool settingsChanged=false;
  switch(action) {
    case UiAction::Continue: if(hasSave_)changeScreen(Screen::Explore);break;
    case UiAction::NewJourney: if(hasSave_){returnScreen_=screen_;changeScreen(Screen::ConfirmNew);}else newJourney();break;
    case UiAction::ConfirmNew: newJourney();break;
    case UiAction::Cancel: changeScreen(returnScreen_);break;
    case UiAction::Resume: case UiAction::Back:
      if(screen_==Screen::Dialogue) {const auto next=returnScreen_;returnScreen_=Screen::Explore;changeScreen(next);}
      else if(screen_==Screen::Help)changeScreen(returnScreen_);
      else if(screen_==Screen::Ending)changeScreen(Screen::Explore);
      else if(screen_==Screen::ConfirmNew)changeScreen(returnScreen_);
      else if(screen_==Screen::Atlas||screen_==Screen::Journal||screen_==Screen::Settings)changeScreen(returnScreen_);
      else changeScreen(Screen::Explore);
      break;
    case UiAction::Pause: menu();break;
    case UiAction::Atlas: returnScreen_=screen_==Screen::Title?Screen::Title:screen_==Screen::Pause?Screen::Pause:Screen::Explore;selectedRegion_=uint8_t(campaign_.currentRegion());changeScreen(Screen::Atlas);break;
    case UiAction::Journal: returnScreen_=screen_==Screen::Title?Screen::Title:screen_==Screen::Pause?Screen::Pause:Screen::Explore;journalPage_=0;changeScreen(Screen::Journal);break;
    case UiAction::Settings: returnScreen_=screen_;settingsPage_=0;changeScreen(Screen::Settings);break;
    case UiAction::Help: returnScreen_=screen_;changeScreen(Screen::Help);break;
    case UiAction::Reverse: if(screen_==Screen::Explore){reverse_=!reverse_;showNotice(reverse_?"Returning along the trail":"Heading deeper into the reach");}break;
    case UiAction::Interact: if(screen_==Screen::Explore)interact();break;
    case UiAction::Travel: if(screen_==Screen::Atlas)travel(selectedRegion_);break;
    case UiAction::ReturnCamp: travel(campaign_.currentRegion());break;
    case UiAction::Save: savePending_=true;showNotice("Saving your journey...");break;
    case UiAction::Previous: if(screen_==Screen::Settings)settingsPage_^=1;else if(journalPage_>0)--journalPage_;break;
    case UiAction::Next: if(screen_==Screen::Settings)settingsPage_^=1;else if(journalPage_+1<ui_.journalPages)++journalPage_;break;
    case UiAction::ToggleCompass: settings.showCompass=!settings.showCompass;settingsChanged=true;break;
    case UiAction::ToggleHints: settings.showHints=!settings.showHints;settingsChanged=true;break;
    case UiAction::ToggleMotion: settings.reducedMotion=!settings.reducedMotion;settingsChanged=true;break;
    case UiAction::ToggleContrast: settings.highContrast=!settings.highContrast;settingsChanged=true;break;
    case UiAction::ToggleInvert: settings.invertSteering=!settings.invertSteering;settingsChanged=true;break;
    case UiAction::ToggleLeftHanded: settings.leftHanded=!settings.leftHanded;settingsChanged=true;break;
    case UiAction::CycleSpeed: settings.speed=uint8_t((settings.speed+1)%3);settingsChanged=true;break;
    case UiAction::CycleBrightness: settings.brightness=uint8_t(settings.brightness>=100?20:settings.brightness+20);settingsChanged=true;break;
    case UiAction::CycleSensitivity: settings.sensitivity=uint8_t(settings.sensitivity%5+1);settingsChanged=true;break;
    default:break;
  }
  if(settingsChanged){campaign_.setSettings(settings);savePending_=true;}
  syncUi();
}
void Game::pointer(bool down,int x,int y,bool valid) {
  if(!valid)return; // Failed resistive acquisition is never a physical release.
  if(needsRelease_){if(!down){needsRelease_=false;pressed_=false;touchSteer_=0;}return;}
  x=std::clamp(x,0,319);y=std::clamp(y,0,239);
  syncUi();
  if(down) {
    if(!pressed_){pressed_=true;pressX_=x;pressY_=y;dragged_=false;pressedAction_=hitTest(ui_,x,y);}
    if(std::abs(x-pressX_)+std::abs(y-pressY_)>18)dragged_=true;
    touchSteer_=screen_==Screen::Explore&&pressedAction_==UiAction::None?(x<106?-1:x>=214?1:0):0;
    return;
  }
  touchSteer_=0;
  if(!pressed_)return;
  pressed_=false;
  const auto action=pressedAction_;pressedAction_=UiAction::None;
  if(action!=UiAction::None&&action==hitTest(ui_,x,y)&&!dragged_)activate(action);
  else if(screen_==Screen::Explore&&action==UiAction::None&&!dragged_&&pressX_>=106&&pressX_<214) {
    walking_=!walking_;showNotice(walking_?"Walking. Hold the sides to steer.":"Stopped. Take a look around.",2200);syncUi();
  }
}
void Game::key(Key key,bool down) {
  const unsigned i=static_cast<unsigned>(key);if(i>=static_cast<unsigned>(Key::Count))return;
  const bool was=keys_[i];keys_[i]=down;
  if(!down||was)return;
  if(key==Key::Menu){menu();return;}
  if(key==Key::Enter) {
    if(screen_==Screen::Title)activate(hasSave_?UiAction::Continue:UiAction::NewJourney);
    else if(screen_==Screen::Explore){walking_=!walking_;syncUi();}
    else if(screen_==Screen::Dialogue||screen_==Screen::Help||screen_==Screen::Ending)activate(UiAction::Back);
    return;
  }
  if(screen_!=Screen::Explore)return;
  if(key==Key::Interact)activate(UiAction::Interact);
  if(key==Key::Atlas)activate(UiAction::Atlas);
  if(key==Key::Journal)activate(UiAction::Journal);
  if(key==Key::Help)activate(UiAction::Help);
  if(key==Key::Reverse)activate(UiAction::Reverse);
  if(key==Key::Save)activate(UiAction::Save);
}
void Game::advance(uint32_t elapsedMs) {
  elapsedMs=std::min(elapsedMs,100u);clockMs_+=elapsedMs;
  if(notice_&&*notice_&&int32_t(clockMs_-noticeUntil_)>=0)notice_="";
  if(screen_!=Screen::Explore){accumulator_=0;syncUi();return;}
  accumulator_+=elapsedMs*60u;
  while(accumulator_>=1000u) {
    accumulator_-=1000u;++ticks_;
    const auto& settings=campaign_.settings();
    int direction=walking_?(reverse_?-1:1):0;
    if(isDown(keys_,Key::Forward))direction=1;
    if(isDown(keys_,Key::Backward))direction=-1;
    int steer=touchSteer_;
    if(isDown(keys_,Key::Left))steer=-1;
    if(isDown(keys_,Key::Right))steer=1;
    if(settings.invertSteering)steer=-steer;
    world_.tick(steer,direction,settings.speed,settings.sensitivity);
    const auto p=world_.pose();
    campaign_.updateLocation(p.xQ8,p.laneQ8,ticks_%3==0?16u:17u);
    if(world_.blocked()&&direction){walking_=false;showNotice("End of the trail. Reverse or open the atlas.");}
  }
  saveClockMs_+=elapsedMs;
  if(saveClockMs_>=30000){saveClockMs_=0;savePending_=true;}
  syncUi();
}
void Game::buildJournal() {
  unsigned wanted=journalPage_,page=0,total=1;
  for(unsigned r=0;r<kRegionCount;++r)total+=campaign_.surveyCount(r)+unsigned(campaign_.hasRelic(r))+unsigned(campaign_.lit(r));
  if(campaign_.state().completed)++total;
  ui_.journalPages=uint8_t(total);journalPage_=uint8_t(std::min(wanted,total-1));wanted=journalPage_;
  const char* title="THE WAYFINDER'S CHARTER";const char* body=storyPrologue;
  for(unsigned r=0;r<kRegionCount;++r) {
    const auto& region=kRegions[r];
    for(unsigned l=0;l<kLandmarksPerRegion;++l)if(campaign_.discovered(r,l)){++page;if(page==wanted){title=region.landmarks[l].name;body=region.landmarks[l].text;}}
    if(campaign_.hasRelic(r)){++page;if(page==wanted){title=region.relicName;body=region.relicText;}}
    if(campaign_.lit(r)){++page;if(page==wanted){title=region.beaconName;body=region.beaconText;}}
  }
  if(campaign_.state().completed&&wanted==total-1){title="THE LIGHTS ANSWER";body=storyEnding;}
  std::snprintf(journalTitle_,sizeof(journalTitle_),"%s",title);
  std::snprintf(journalBody_,sizeof(journalBody_),"%s",body);
  ui_.journalPage=journalPage_;ui_.journalTitle=journalTitle_;ui_.journalBody=journalBody_;
}
void Game::syncUi() {
  const auto& p=campaign_.state();const auto& s=campaign_.settings();
  ui_.screen=screen_;ui_.region=p.region;ui_.selectedRegion=selectedRegion_;
  ui_.unlockedMask=campaign_.unlockedMask();ui_.visitedMask=p.visitedMask;ui_.beaconMask=p.beaconMask;
  ui_.surveys=uint8_t(campaign_.totalSurveys());ui_.relics=uint8_t(campaign_.relicCount());
  ui_.regionSurveys=uint8_t(campaign_.surveyCount(screen_==Screen::Atlas?selectedRegion_:p.region));
  ui_.heading=world_.pose().heading;ui_.distance=uint16_t(std::abs(campaign_.objectiveXQ8()-p.xQ8)/256);
  ui_.playSeconds=p.elapsedMs/1000;ui_.tick=clockMs_/16;
  ui_.hasSave=hasSave_;ui_.walking=walking_||isDown(keys_,Key::Forward)||isDown(keys_,Key::Backward);
  ui_.reverse=reverse_;ui_.canTravel=campaign_.unlocked(selectedRegion_);ui_.completed=p.completed;
  ui_.compass=s.showCompass;ui_.hints=s.showHints;ui_.reducedMotion=s.reducedMotion;ui_.highContrast=s.highContrast;
  ui_.invertSteering=s.invertSteering;ui_.leftHanded=s.leftHanded;ui_.speed=s.speed;ui_.brightness=s.brightness;ui_.sensitivity=s.sensitivity;
  ui_.settingsPage=settingsPage_;ui_.saveFailed=saveFailed_;
  ui_.objective=campaign_.objective();ui_.notice=notice_;ui_.title=messageTitle_;ui_.body=messageBody_;
  ui_.selectedDescription=kRegions[selectedRegion_].introduction;
  const auto nearby=campaign_.nearby();
  const char* action="WALK / STOP";
  if(nearby.kind==InteractionKind::Landmark)action=nearby.completed?"READ AGAIN":"SURVEY";
  if(nearby.kind==InteractionKind::Relic)action=nearby.completed?"KEEP THIS MEMORY":"COLLECT KEEPSAKE";
  if(nearby.kind==InteractionKind::Beacon)action=nearby.completed?"BEACON RESTORED":nearby.available?"LIGHT THE BEACON":"BEACON: NEED 3 SURVEYS";
  if(nearby.kind==InteractionKind::Camp)action=campaign_.allBeaconsLit()&&!p.completed&&p.region==0?"COMPLETE THE ATLAS":"REST AT CAMP";
  std::snprintf(actionText_,sizeof(actionText_),"%s",action);ui_.action=actionText_;
  if(nearby.kind!=InteractionKind::None)std::snprintf(detailText_,sizeof(detailText_),"%s",nearby.name);
  else if(campaign_.objectiveRegion()!=p.region)std::snprintf(detailText_,sizeof(detailText_),"Open atlas: %s",kRegions[campaign_.objectiveRegion()].name);
  else std::snprintf(detailText_,sizeof(detailText_),"%s: %u m",campaign_.objectiveXQ8()<p.xQ8?"Behind":"Ahead",unsigned(ui_.distance));
  ui_.actionDetail=detailText_;
  if(screen_==Screen::Ending){ui_.title="THE LIGHTS ANSWER";ui_.body=storyEnding;}
  if(screen_==Screen::Journal)buildJournal();
}
void Game::prepareFrame(visions::ComputeExecutor* compute) {
  const auto& p=campaign_.state();world_.setProgress(p.surveys[p.region],campaign_.lit(p.region),campaign_.hasRelic(p.region));
  if(screen_==Screen::Explore||screen_==Screen::Dialogue)
    world_.prepare(compute,campaign_.settings().reducedMotion);
  syncUi();prepareMarkers();
}
void Game::prepareMarkers() {
  lightCount_=0;objectivePoint_={};
  if(screen_!=Screen::Explore)return;
  const auto& p=campaign_.state();
  const auto& region=campaign_.region();
  const auto add=[&](int route,int lane,int elevation,int maxDepth,uint8_t kind,bool lit) {
    const auto point=world_.projectPoint(route,lane,elevation);
    // Physical lights follow the native camera projection. Unlike the optional
    // navigation diamond, they never stick to a screen edge or the horizon.
    // Restricting them to the nearby clear trail also avoids distant glints
    // showing through the outer landscape's silhouettes.
    if(!point.visible||point.depth>maxDepth||point.y<34||point.y>198||point.x<6||point.x>313)return;
    unsigned i=lightCount_++;
    while(i&&lights_[i-1].point.depth<point.depth){lights_[i]=lights_[i-1];--i;}
    lights_[i]={point,kind,lit};
  };
  if(!campaign_.hasRelic(p.region))add(region.relicXQ8,region.relicLaneQ8,8,36,0,true);
  add(region.beaconXQ8,0,18,48,1,campaign_.lit(p.region));
  for(unsigned i=0;i<kLandmarksPerRegion;++i)if(campaign_.discovered(p.region,i))
    add(region.landmarks[i].xQ8,region.landmarks[i].laneQ8,12,30,2,true);
  if(campaign_.settings().showHints&&campaign_.objectiveRegion()==p.region)
    objectivePoint_=world_.projectPoint(campaign_.objectiveXQ8(),campaign_.objectiveLaneQ8(),18);
}
void Game::markers(int x,int y,int count,uint16_t* out) const {
  if(screen_!=Screen::Explore||y<28||y>=204)return;
  for(unsigned n=0;n<lightCount_;++n) {
    const auto& light=lights_[n];
    const int radius=std::clamp(70/light.point.depth,2,5);
    const int dy=y-light.point.y,ay=std::abs(dy);
    if(ay>radius+2)continue;
    const uint16_t dark=visions::rgb565(8,25,29);
    const uint16_t dim=light.kind==0?visions::rgb565(139,108,57):visions::rgb565(45,93,86);
    const uint16_t bright=light.kind==0?visions::rgb565(255,222,141):
      light.kind==1?visions::rgb565(255,234,171):visions::rgb565(132,236,205);
    const uint16_t core=visions::rgb565(245,255,226);
    const int begin=std::max(x,light.point.x-radius-2),end=std::min(x+count-1,light.point.x+radius+2);
    for(int px=begin;px<=end;++px) {
      const int ax=std::abs(px-light.point.x),diamond=ax+ay;
      uint16_t color=0;bool draw=false;
      if(light.kind==1) {
        // A small lantern with a stable halo when restored. No flash, pulse,
        // screen-space bob or ambient timer is involved in gameplay feedback.
        if(light.lit&&diamond==radius+2){color=dim;draw=true;}
        if((ax==radius&&ay<=radius)||(ay==radius&&ax<=radius)){color=dark;draw=true;}
        if(ax<radius&&ay<radius){color=light.lit?bright:dim;draw=true;}
        if(dy==radius+1&&ax<=1){color=dark;draw=true;}
        if(light.lit&&ax==0&&ay<radius){color=core;draw=true;}
      } else {
        if(diamond==radius+1){color=dark;draw=true;}
        if(diamond==radius){color=dim;draw=true;}
        if(diamond<radius){color=bright;draw=true;}
        if(diamond==0){color=core;draw=true;}
        if(light.kind==0&&((ax==radius+2&&ay==0)||(ay==radius+2&&ax==0))){color=bright;draw=true;}
      }
      if(draw)out[px-x]=color;
    }
  }
  if(campaign_.settings().showHints) {
    const auto point=objectivePoint_;
    if(!point.visible||point.x<8||point.x>311)return;
    const int cy=std::clamp(point.y,48,180);
    const int radius=point.depth<8?8:6;
    const int row=std::abs(y-cy);
    if(row>radius+2)return;
    for(int px=std::max(x,point.x-radius-1);px<=std::min(x+count-1,point.x+radius+1);++px) {
      const int dx=std::abs(px-point.x),d=dx+row;
      if(d==radius+1||d==radius-1)out[px-x]=visions::rgb565(4,15,20);
      if(d==radius)out[px-x]=visions::rgb565(255,210,119);
      if(row==0&&dx==0)out[px-x]=visions::rgb565(255,247,220);
    }
  }
}
void Game::renderSpan(int x,int y,int count,uint16_t* out) const {
  if(!out||y<0||y>=kHeight||x<0||x>=kWidth||count<0||count>kWidth-x)return;
  if(screen_==Screen::Explore||screen_==Screen::Dialogue){world_.renderSpan(x,y,count,out);markers(x,y,count,out);}
  drawSpan(ui_,x,y,count,out);
}
} // namespace wander
