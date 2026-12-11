#include "wander/game.h"
#include "wander/living.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace wander {
namespace {
bool isDown(const bool* keys,Key key){return keys[static_cast<unsigned>(key)];}
const char* storyPrologue="The long night has left the Lantern Atlas blank. You are its last wayfinder. Cross six forgotten reaches, survey three landmarks in each, then wake their beacons. Their light will reveal the way onward. When all six shine, return to the first camp.";
const char* continuationPrologue="The first Atlas is complete. Its far margin opens into four reaches: terraces, foundry, living mechanism and observatory. Read the field clues, restore the instruments and return their light to the terrace camp. This is another journey; your first ending remains yours.";
const char* continuationEnding="The far lanterns answer the first six. Water, roots and sky now share a way home. The living garden has a future, the foundry has a purpose, and the observatory has someone to welcome. Leave one empty page for the next traveller. Both journeys remain open.";
const char* hiddenPrologue="Beyond the lantern roads lie the paths that kept them alive. Choose a survey way, connect the quiet work of water and signal, then open a crossing for whoever comes next. The old journeys remain yours.";
const char* livingPrologue="The reservoir and willow valley share one water network. Follow the carved channels, restore wheel and garden in either order, then return along the high road. Changes at the headgate reach the valley; lasting repairs hold when the water moves on.";
const char* livingEnding="The wheel can rest without closing the road. Roots hold the garden through the dry season. You have left a valley that can keep working without its keeper: a useful place, with room at the table.";
const char* hiddenEnding="The lights were never alone. Small roads carried flour, letters, seedlings and workers home. You joined those ways to the Atlas: a welcome for someone you may never meet. All three journeys remain open.";
const char* storyEnding="Across the flooded crystal, the silent halls and the far dunes, six lights answer. The Atlas is whole again. You brought no empire back; you brought the paths home. Your journey is complete. Every reach remains open: find the hidden keepsakes and fill the last pages at your own pace.";
}

bool Game::initialize(const uint8_t* saveData,size_t size) {
  // Stage the small campaign before replacing the world or clearing live
  // input/UI. Explicit invalid imports and failed scene allocation leave the
  // current expedition usable without a second Game or terrain arena.
  Campaign candidate=campaign_;
  const bool importing=saveData||size;
  if(importing&&(!saveData||!size||!candidate.deserialize(saveData,size)))return false;
  const auto& candidatePose=candidate.state();
  if(!world_.enter(candidatePose.region,candidate.seedForRegion(candidatePose.region),candidatePose.xQ8,candidatePose.laneQ8,&candidatePose,freeWalk_))return false;
  campaign_=candidate;
  walking_=reverse_=false;pressed_=needsRelease_=dragged_=false;touchSteer_=0;
  lastDragX_=queuedDragX_=contactDragX_=0;
  accumulator_=ticks_=clockMs_=saveClockMs_=0;savePending_=saveFailed_=false;notice_="";noticeUntil_=0;
  std::fill_n(keys_,static_cast<unsigned>(Key::Count),false);
  std::fill_n(blockedKeys_,static_cast<unsigned>(Key::Count),false);
  endingContinuation_=endingHidden_=endingLiving_=false;mechanismFeedback_="";selectedChoice_=0;
  hasSave_=importing;
  const auto& p=campaign_.state();
  selectedRegion_=p.region;atlasPage_=isLivingRegion(p.region)?3:isHiddenRegion(p.region)?2:p.region>=kOriginalRegionCount?1:0;screen_=Screen::Title;syncUi();return true;
}
void Game::showNotice(const char* text,uint32_t duration){
  notice_=text;noticeUntil_=clockMs_+(cleanView_?std::min(duration,2300u):duration);
}
void Game::physicalBoot(){
  if(freeWalk_&&screen_==Screen::Explore){
    cleanView_=!cleanView_;
    // No lingering prompt and no invisible controls captured by a held finger.
    notice_="";noticeUntil_=0;
    cancelInput();syncUi();
  }else menu();
}
void Game::setRouteSteering(bool enabled) {
  if(routeSteering_==enabled)return;
  routeSteering_=enabled;walking_=reverse_=false;cancelInput();syncUi();
}
void Game::setFreeWalk(bool enabled){
  freeWalk_=enabled;campaign_.setFreeWalk(enabled);
  walking_=reverse_=false;cancelInput();syncUi();
}
void Game::cancelInput() {
  freeTurn_=freeDrive_=0;world_.stopFreeWalk();
  for(unsigned i=0;i<static_cast<unsigned>(Key::Count);++i){blockedKeys_[i]=blockedKeys_[i]||keys_[i];keys_[i]=false;}
  touchSteer_=0;queuedDragX_=contactDragX_=0;pressed_=false;pressedAction_=UiAction::None;
  needsRelease_=true;dragged_=false;accumulator_=0;
}
void Game::changeScreen(Screen screen) {
  screen_=screen;walking_=false;cancelInput();syncUi();
}
void Game::newJourney() {
  Campaign candidate=campaign_;candidate.newJourney();
  if(!world_.enter(0,candidate.seedForRegion(0),kCampQ8,0,nullptr,freeWalk_)) {showNotice("Unable to open this reach.");return;}
  campaign_=candidate;
  selectedRegion_=0;journalPage_=settingsPage_=atlasPage_=selectedChoice_=0;reverse_=false;endingContinuation_=endingHidden_=endingLiving_=false;
  messageTitle_="THE LANTERN ATLAS";messageBody_=storyPrologue;
  campaign_.markHelpSeen();savePending_=true;returnScreen_=Screen::Help;
  changeScreen(Screen::Dialogue);
}
void Game::travel(unsigned region) {
  if(!campaign_.unlocked(region)){showNotice("Restore the linked beacons to open this route.");syncUi();return;}
  Campaign candidate=campaign_;candidate.enterRegion(region);
  if(!world_.enter(region,candidate.seedForRegion(region),candidate.state().xQ8,candidate.state().laneQ8,&candidate.state(),freeWalk_)) {showNotice("Unable to open this reach.");return;}
  const bool first=!campaign_.visited(region);
  campaign_=candidate;selectedRegion_=uint8_t(region);reverse_=false;
  savePending_=true;
  if(first){messageTitle_=campaign_.region().name;messageBody_=campaign_.region().introduction;returnScreen_=Screen::Explore;changeScreen(Screen::Dialogue);}
  else {changeScreen(Screen::Explore);showNotice("Camp reached. Your journal is safe.");}
}
void Game::interact() {
  if(campaign_.nearby().kind==InteractionKind::Instrument&&cleanView_){showNotice("Tap BOOT to show instrument controls.");syncUi();return;}
  if(campaign_.nearby().kind==InteractionKind::Instrument){selectedChoice_=0;mechanismFeedback_="";changeScreen(Screen::Mechanism);return;}
  const auto event=campaign_.interact();
  if(event.kind==EventKind::None){
    if(cleanView_)return;
    if(activeFreeWalk()){showNotice("Move toward the named site, then tap SURVEY.",2000);syncUi();return;}
    walking_=!walking_;
    showNotice(walking_?(routeSteering_?"Walking latched. Drag to steer; center tap stops.":"Walking. Hold the sides to steer."):"Stopped. Take a look around.",2200);
    syncUi();return;
  }
  if(event.changed)savePending_=true;
  if(cleanView_){
    walking_=false;world_.stopFreeWalk();
    if(event.kind==EventKind::BeaconLocked)showNotice("Survey three sites before lighting the beacon.");
    else if(event.kind==EventKind::Surveyed){
      std::snprintf(cleanNotice_,sizeof cleanNotice_,"Surveyed: %s (%u/3)",event.title,campaign_.surveyCount(campaign_.currentRegion()));
      showNotice(cleanNotice_);
    }else showNotice(event.title);
    syncUi();return;
  }
  if(event.kind==EventKind::JourneyComplete||event.kind==EventKind::ContinuationComplete||event.kind==EventKind::HiddenComplete||event.kind==EventKind::LivingComplete){endingContinuation_=event.kind==EventKind::ContinuationComplete;endingHidden_=event.kind==EventKind::HiddenComplete;endingLiving_=event.kind==EventKind::LivingComplete;changeScreen(Screen::Ending);return;}
  messageTitle_=event.title;messageBody_=event.text;returnScreen_=Screen::Explore;
  changeScreen(Screen::Dialogue);
}
void Game::saved(bool success) {
  savePending_=false;saveFailed_=!success;
  if(success){hasSave_=true;if(!cleanView_)showNotice("Journey saved.",1800);}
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
  int select=int(action)-int(UiAction::SelectRegion0);
  if(action>=UiAction::SelectRegion14&&action<=UiAction::SelectRegion15)select=14+int(action)-int(UiAction::SelectRegion14);
  else if(action>=UiAction::SelectRegion10&&action<=UiAction::SelectRegion13)select=10+int(action)-int(UiAction::SelectRegion10);
  else if(select<0||select>=10)select=-1;
  if(select>=0) {selectedRegion_=uint8_t(select);syncUi();return;}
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
      else if(screen_==Screen::Ending||screen_==Screen::Mechanism)changeScreen(Screen::Explore);
      else if(screen_==Screen::ConfirmNew)changeScreen(returnScreen_);
      else if(screen_==Screen::RouteMap){const auto next=returnScreen_;returnScreen_=mapReturnScreen_;changeScreen(next);}
      else if(screen_==Screen::Atlas||screen_==Screen::Journal||screen_==Screen::Settings)changeScreen(returnScreen_);
      else changeScreen(Screen::Explore);
      break;
    case UiAction::Pause: menu();break;
    case UiAction::Atlas: returnScreen_=screen_==Screen::Title?Screen::Title:screen_==Screen::Pause?Screen::Pause:Screen::Explore;selectedRegion_=uint8_t(campaign_.currentRegion());atlasPage_=isLivingRegion(selectedRegion_)?3:isHiddenRegion(selectedRegion_)?2:selectedRegion_>=kOriginalRegionCount?1:0;changeScreen(Screen::Atlas);break;
    case UiAction::Journal: returnScreen_=screen_==Screen::Title?Screen::Title:screen_==Screen::Pause?Screen::Pause:Screen::Explore;journalPage_=0;changeScreen(Screen::Journal);break;
    case UiAction::Settings: returnScreen_=screen_;settingsPage_=0;changeScreen(Screen::Settings);break;
    case UiAction::Help: returnScreen_=screen_;changeScreen(Screen::Help);break;
    case UiAction::ToggleWalk:
      if(screen_==Screen::Explore&&activeFreeWalk()){
        walking_=!walking_;reverse_=false;
        if(!walking_)world_.stopFreeWalk();
      }
      break;
    case UiAction::Reverse: if(screen_==Screen::Explore){reverse_=!reverse_;showNotice(reverse_?"Returning along the trail":"Heading deeper into the reach");}break;
    case UiAction::Interact: if(screen_==Screen::Explore)interact();break;
    case UiAction::Travel: if(screen_==Screen::Atlas)travel(selectedRegion_);break;
    case UiAction::AtlasOriginal: if(screen_==Screen::Atlas){atlasPage_=0;selectedRegion_=uint8_t(campaign_.currentRegion()<6?campaign_.currentRegion():0);}break;
    case UiAction::AtlasContinuation: if(screen_==Screen::Atlas&&campaign_.state().completed){atlasPage_=1;selectedRegion_=uint8_t(campaign_.currentRegion()>=6&&campaign_.currentRegion()<10?campaign_.currentRegion():6);}break;
    case UiAction::AtlasHidden: if(screen_==Screen::Atlas&&campaign_.state().continuationCompleted){atlasPage_=2;selectedRegion_=uint8_t(isHiddenRegion(campaign_.currentRegion())?campaign_.currentRegion():10);}break;
    case UiAction::AtlasLiving: if(screen_==Screen::Atlas&&campaign_.state().hiddenCompleted){atlasPage_=3;selectedRegion_=uint8_t(isLivingRegion(campaign_.currentRegion())?campaign_.currentRegion():14);}break;
    case UiAction::BeginLiving:
      if(screen_==Screen::Atlas){const auto event=campaign_.beginLiving();if(event.changed){savePending_=true;travel(14);}}
      break;
    case UiAction::BeginContinuation:
      if(screen_==Screen::Atlas){const auto event=campaign_.beginContinuation();if(event.changed){savePending_=true;travel(6);}}
      break;
    case UiAction::BeginHidden:
      if(screen_==Screen::Atlas){const auto event=campaign_.beginHidden();if(event.changed){savePending_=true;travel(10);}}
      break;
    case UiAction::LocalMap:
      if(screen_==Screen::Atlas?isRoutedRegion(selectedRegion_):isRoutedRegion(campaign_.currentRegion())){mapReturnScreen_=returnScreen_;returnScreen_=screen_;changeScreen(Screen::RouteMap);}
      break;
    case UiAction::Choice0: case UiAction::Choice1: case UiAction::Choice2:
      if(screen_==Screen::Mechanism){
        selectedChoice_=uint8_t(int(action)-int(UiAction::Choice0));
        const auto event=campaign_.chooseMechanism(selectedChoice_);
        if(event.changed)savePending_=true;
        // The instrument keeps the actual cause/result visible. Each mechanism
        // response is bounded to the panel's two-line status area.
        mechanismFeedback_=event.kind==EventKind::None?"":event.text;
      }
      break;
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
    if(!pressed_){pressed_=true;pressX_=x;pressY_=y;lastDragX_=x;contactDragX_=0;dragged_=false;pressedAction_=hitTest(ui_,x,y);}
    if(activeFreeWalk()&&screen_==Screen::Explore&&pressedAction_==UiAction::None) {
      const int dx=x-pressX_,dy=pressY_-y;
      const auto dead=[](int delta,int zone){return delta>zone?delta-zone:delta<-zone?delta+zone:0;};
      if(std::abs(dx)+std::abs(dy)>9)dragged_=true;
      freeTurn_=std::clamp(dead(dx,7),-64,64);
      freeDrive_=std::clamp(dead(dy,15)*100/51,-100,100);
      return; // World contact never owns a button, including a short swipe.
    }
    if(routeSteering_&&screen_==Screen::Explore&&pressedAction_==UiAction::None) {
      if(!dragged_&&std::abs(x-pressX_)+std::abs(y-pressY_)>9)dragged_=true;
      // Anchor to the last consumed sample. Clipping each segment of a
      // batched turnaround can produce yaw even at zero net displacement.
      if(dragged_)contactDragX_=x-lastDragX_;
      return;
    }
    if(std::abs(x-pressX_)+std::abs(y-pressY_)>18)dragged_=true;
    touchSteer_=screen_==Screen::Explore&&pressedAction_==UiAction::None?(x<106?-1:x>=214?1:0):0;
    return;
  }
  touchSteer_=0;freeTurn_=freeDrive_=0;
  if(!pressed_)return;
  pressed_=false;
  queuedDragX_=std::clamp(queuedDragX_+contactDragX_,-1280,1280);contactDragX_=0;
  const auto action=pressedAction_;pressedAction_=UiAction::None;
  if(action!=UiAction::None&&action==hitTest(ui_,x,y)&&!dragged_)activate(action);
  else if(cleanView_&&activeFreeWalk()&&screen_==Screen::Explore&&action==UiAction::None&&!dragged_&&
      std::abs(x-pressX_)+std::abs(y-pressY_)<=9&&campaign_.nearby().kind!=InteractionKind::None)interact();
  else if(!activeFreeWalk()&&screen_==Screen::Explore&&action==UiAction::None&&!dragged_&&pressX_>=106&&pressX_<214) {
    walking_=!walking_;showNotice(walking_?(routeSteering_?"Walking latched. Drag to steer; center tap stops.":"Walking. Hold the sides to steer."):"Stopped. Take a look around.",2200);syncUi();
  }
}
void Game::key(Key key,bool down) {
  const unsigned i=static_cast<unsigned>(key);if(i>=static_cast<unsigned>(Key::Count))return;
  if(blockedKeys_[i]){if(!down)blockedKeys_[i]=false;return;}
  const bool was=keys_[i];keys_[i]=down;
  if(!down||was)return;
  if(key==Key::Menu){menu();return;}
  if(key==Key::LocalMap) {
    if(screen_==Screen::RouteMap)activate(UiAction::Back);
    else if(screen_==Screen::Explore||screen_==Screen::Pause||screen_==Screen::Atlas)activate(UiAction::LocalMap);
    return;
  }
  if(screen_==Screen::Mechanism){
    if(key==Key::Left||key==Key::Right){selectedChoice_=uint8_t((selectedChoice_+(key==Key::Right?1:2))%3);syncUi();}
    if(key==Key::Enter||key==Key::Interact)activate(UiAction(int(UiAction::Choice0)+selectedChoice_));
    return;
  }
  if(screen_==Screen::Atlas){
    if(key==Key::Left||key==Key::Right){
      const unsigned first=atlasPage_==3?14:atlasPage_==2?10:atlasPage_==1?6:0,count=atlasPage_==3?2:atlasPage_?4:6;
      const unsigned current=selectedRegion_>=first&&selectedRegion_<first+count?selectedRegion_-first:0;
      selectedRegion_=uint8_t(first+(current+(key==Key::Right?1:count-1))%count);syncUi();
    }
    if(key==Key::Enter||key==Key::Interact)activate(atlasPage_==3&&!campaign_.state().livingStarted?UiAction::BeginLiving:atlasPage_==2&&!campaign_.state().hiddenStarted?UiAction::BeginHidden:atlasPage_==1&&!campaign_.state().continuationStarted?UiAction::BeginContinuation:UiAction::Travel);
    if(key==Key::Forward||key==Key::Backward) {
      const unsigned pages=campaign_.state().hiddenCompleted?4:campaign_.state().continuationCompleted?3:campaign_.state().completed?2:1;
      const unsigned next=(atlasPage_+(key==Key::Forward?1:pages-1))%pages;
      activate(next==3?UiAction::AtlasLiving:next==2?UiAction::AtlasHidden:next==1?UiAction::AtlasContinuation:UiAction::AtlasOriginal);
    }
    return;
  }
  if(key==Key::Enter) {
    if(screen_==Screen::Title)activate(hasSave_?UiAction::Continue:UiAction::NewJourney);
    else if(screen_==Screen::Explore){if(activeFreeWalk())activate(UiAction::ToggleWalk);else{walking_=!walking_;syncUi();}}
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
  if(isRoutedRegion(campaign_.currentRegion())) {
    const auto& p=campaign_.state();
    world_.setHiddenProgress(campaign_.hiddenOpenEdges(p.region),hiddenVisualState(p,p.region),explorationFound(p,p.region));
  }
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
    const int netDrag=std::clamp(queuedDragX_+contactDragX_,-160,160);
    const int drag=routeSteering_?(settings.invertSteering?-netDrag:netDrag):0;
    lastDragX_+=contactDragX_;queuedDragX_=contactDragX_=0;
    if(activeFreeWalk()){
      const int turn=steer?steer*64:settings.invertSteering?-freeTurn_:freeTurn_;
      int drive=freeDrive_?freeDrive_:100*direction;
      // Slow only a latched cruise entering the active, unread survey window.
      // Manual throttle remains available for the player to cross it.
      if(walking_&&!freeDrive_&&drive){
        const auto at=campaign_.nearby();
        if(at.kind==InteractionKind::Landmark&&!at.completed)drive=drive*35/100;
      }
      world_.freeStep(turn,drive,settings.speed,settings.sensitivity);
    }else world_.tick(steer,direction,settings.speed,settings.sensitivity,routeSteering_,drag);
    const auto p=world_.pose();
    if(isRoutedRegion(campaign_.currentRegion())) {
      const auto route=world_.routePosition();
      campaign_.updateRouteLocation(p.xQ8,p.laneQ8,route.lateralQ8,route.edge,ticks_%3==0?16u:17u);
    } else campaign_.updateLocation(p.xQ8,p.laneQ8,ticks_%3==0?16u:17u);
    if(!activeFreeWalk()&&world_.blocked()&&direction){walking_=false;showNotice(isRoutedRegion(campaign_.currentRegion())?"Path boundary. Reverse, choose a fork, or inspect the gate.":"End of the trail. Reverse or open the atlas.");}
  }
  saveClockMs_+=elapsedMs;
  if(saveClockMs_>=30000){saveClockMs_=0;savePending_=true;}
  syncUi();
}
void Game::buildJournal() {
  unsigned wanted=journalPage_,page=0,total=1;
  for(unsigned r=0;r<kRegionCount;++r)total+=campaign_.surveyCount(r)+unsigned(campaign_.hasRelic(r))+unsigned(campaign_.lit(r));
  const auto& p=campaign_.state();
  total+=unsigned(p.completed)+unsigned(p.continuationStarted)+unsigned(p.continuationCompleted);
  total+=unsigned(p.hiddenStarted)+unsigned(p.hiddenCompleted)+unsigned(p.livingStarted)+unsigned(p.livingCompleted);
  for(unsigned r=14;r<kRegionCount;++r)for(unsigned i=0;i<hiddenReach(r).siteCount;++i)total+=unsigned(campaign_.hiddenFoundSite(r,i));
  for(unsigned r=10;r<kLivingFirstRegion;++r)for(unsigned i=0;i<hiddenReach(r).siteCount;++i)total+=unsigned(campaign_.hiddenFoundSite(r,i));
  ui_.journalPages=uint8_t(total);journalPage_=uint8_t(std::min(wanted,total-1));wanted=journalPage_;
  const char* title="THE WAYFINDER'S CHARTER";const char* body=storyPrologue;
  const auto add=[&](const char* nextTitle,const char* nextBody){++page;if(page==wanted){title=nextTitle;body=nextBody;}};
  for(unsigned r=0;r<kHiddenFirstRegion;++r) {
    if(r==kOriginalRegionCount){
      if(p.completed)add("THE LIGHTS ANSWER",storyEnding);
      if(p.continuationStarted)add("THE FAR LANTERNS",continuationPrologue);
    }
    const auto& region=kRegions[r];
    for(unsigned l=0;l<kLandmarksPerRegion;++l)if(campaign_.discovered(r,l))add(region.landmarks[l].name,region.landmarks[l].text);
    if(campaign_.hasRelic(r))add(region.relicName,region.relicText);
    if(campaign_.lit(r))add(region.beaconName,region.beaconText);
  }
  if(p.continuationCompleted)add("ROOM FOR THE NEXT LIGHT",continuationEnding);
  if(p.hiddenStarted)add("THE HIDDEN WAYS",hiddenPrologue);
  for(unsigned r=10;r<kLivingFirstRegion;++r)for(unsigned i=0;i<hiddenReach(r).siteCount;++i)
    if(campaign_.hiddenFoundSite(r,i)){const auto& site=hiddenReach(r).sites[i];add(site.name,site.text);}
  if(p.hiddenCompleted)add("THE COMMON ROAD",hiddenEnding);
  if(p.livingStarted)add("RAINWARD COMMONS",livingPrologue);
  for(unsigned r=14;r<kRegionCount;++r)for(unsigned i=0;i<hiddenReach(r).siteCount;++i)
    if(campaign_.hiddenFoundSite(r,i)){const auto& site=hiddenReach(r).sites[i];add(site.name,site.text);}
  if(p.livingCompleted)add("A VALLEY THAT CAN REST",livingEnding);
  std::snprintf(journalTitle_,sizeof(journalTitle_),"%s",title);
  std::snprintf(journalBody_,sizeof(journalBody_),"%s",body);
  ui_.journalPage=journalPage_;ui_.journalTitle=journalTitle_;ui_.journalBody=journalBody_;
}
void Game::syncUi() {
  const auto& p=campaign_.state();const auto& s=campaign_.settings();
  ui_.screen=screen_;ui_.freeWalk=activeFreeWalk();ui_.cleanView=cleanView_;ui_.region=p.region;ui_.selectedRegion=selectedRegion_;ui_.atlasPage=atlasPage_;
  ui_.continuationAvailable=p.completed&&!p.continuationStarted;ui_.continuationStarted=p.continuationStarted;ui_.continuationCompleted=p.continuationCompleted;
  ui_.hiddenAvailable=p.continuationCompleted&&!p.hiddenStarted;ui_.hiddenStarted=p.hiddenStarted;ui_.hiddenCompleted=p.hiddenCompleted;
  ui_.livingAvailable=p.hiddenCompleted&&!p.livingStarted;ui_.livingStarted=p.livingStarted;ui_.livingCompleted=p.livingCompleted;
  ui_.rainIntake=p.rainIntake;ui_.rainBypass=p.rainBypass;ui_.rainRepairs=p.rainRepairs;
  ui_.hiddenSolvedMask=p.hiddenSolvedMask;ui_.hiddenDiscoveries=ui_.hiddenRestored=0;
  for(unsigned r=10;r<kLivingFirstRegion;++r) {
    ui_.hiddenRestored=uint8_t(ui_.hiddenRestored+unsigned(campaign_.restorationReady(r)));
    for(unsigned i=0;i<hiddenReach(r).siteCount;++i)ui_.hiddenDiscoveries=uint8_t(ui_.hiddenDiscoveries+unsigned(campaign_.hiddenFoundSite(r,i)));
  }
  const unsigned mapRegion=(screen_==Screen::Atlas||(screen_==Screen::RouteMap&&returnScreen_==Screen::Atlas))?selectedRegion_:p.region;
  ui_.mapRegion=uint8_t(mapRegion);ui_.localRoutes=routeGraph(mapRegion);ui_.routeEdge=mapRegion==p.region?p.routeEdge:kNoRoute;
  ui_.routeOpenMask=campaign_.hiddenOpenEdges(mapRegion);
  ui_.routeVisitedMask=explorationRoutes(p,mapRegion);
  ui_.mapXQ8=mapRegion==p.region?p.xQ8:kCampQ8;ui_.mapYQ8=mapRegion==p.region?int16_t(64*256+p.laneQ8):64*256;
  ui_.surveyTotal=18;ui_.relicTotal=6;
  ui_.unlockedMask=campaign_.unlockedMask();ui_.visitedMask=p.visitedMask;ui_.beaconMask=p.beaconMask;
  ui_.surveys=ui_.relics=0;
  for(unsigned r=0;r<kOriginalRegionCount;++r){ui_.surveys=uint8_t(ui_.surveys+campaign_.surveyCount(r));ui_.relics=uint8_t(ui_.relics+unsigned(campaign_.hasRelic(r)));}
  ui_.continuationSurveys=ui_.continuationBeacons=ui_.continuationRelics=0;
  for(unsigned r=kOriginalRegionCount;r<kHiddenFirstRegion;++r){ui_.continuationSurveys=uint8_t(ui_.continuationSurveys+campaign_.surveyCount(r));ui_.continuationBeacons=uint8_t(ui_.continuationBeacons+unsigned(campaign_.lit(r)));ui_.continuationRelics=uint8_t(ui_.continuationRelics+unsigned(campaign_.hasRelic(r)));}
  ui_.regionSurveys=uint8_t(campaign_.surveyCount(screen_==Screen::Atlas?selectedRegion_:p.region));
  ui_.regionSurveyTotal=3;
  if(isRoutedRegion(p.region)) {
    ui_.regionSurveys=0;ui_.regionSurveyTotal=hiddenReach(p.region).siteCount;
    for(unsigned i=0;i<hiddenReach(p.region).siteCount;++i)ui_.regionSurveys=uint8_t(ui_.regionSurveys+unsigned(campaign_.hiddenFoundSite(p.region,i)));
  }
  ui_.heading=world_.pose().heading;ui_.distance=uint16_t(std::abs(campaign_.objectiveXQ8()-p.xQ8)/256);
  if(activeFreeWalk()&&campaign_.objectiveRegion()==p.region)
    ui_.distance=uint16_t(world_.objectiveRange(campaign_.objectiveXQ8(),campaign_.objectiveLaneQ8()));
  if(isRoutedRegion(p.region)&&campaign_.objectiveRegion()==p.region) {
    const auto* site=hiddenSite(p.region,hiddenObjectiveSite(p));
    const int distance=site?routeDistanceQ8(p.region,world_.routePosition(),site->edge,site->xQ8,campaign_.hiddenOpenEdges(p.region)):-1;
    ui_.distance=uint16_t(distance<0?0:(distance+255)/256);
  }
  ui_.playSeconds=p.elapsedMs/1000;ui_.tick=clockMs_/16;
  ui_.hasSave=hasSave_;ui_.walking=walking_||isDown(keys_,Key::Forward)||isDown(keys_,Key::Backward);
  ui_.reverse=reverse_;ui_.canTravel=campaign_.unlocked(selectedRegion_);ui_.completed=p.completed;
  ui_.compass=s.showCompass;ui_.hints=s.showHints;ui_.reducedMotion=s.reducedMotion;ui_.highContrast=s.highContrast;
  ui_.invertSteering=s.invertSteering;ui_.leftHanded=s.leftHanded;ui_.speed=s.speed;ui_.brightness=s.brightness;ui_.sensitivity=s.sensitivity;
  ui_.settingsPage=settingsPage_;ui_.saveFailed=saveFailed_;
  ui_.objective=campaign_.objective();ui_.notice=notice_;ui_.title=messageTitle_;ui_.body=messageBody_;
  const int routeDirection=isDown(keys_,Key::Backward)?-1:isDown(keys_,Key::Forward)?1:reverse_?-1:1;
  ui_.navigationSign=isRoutedRegion(p.region)?routeSign(p.region,world_.routePosition(),routeDirection,campaign_.hiddenOpenEdges(p.region)):"";
  ui_.selectedDescription=kRegions[selectedRegion_].introduction;
  const auto nearby=campaign_.nearby();
  const char* action=activeFreeWalk()?"NO SITE IN REACH":"WALK / STOP";
  if(nearby.kind==InteractionKind::Landmark)action=nearby.completed?"READ AGAIN":"SURVEY";
  if(nearby.kind==InteractionKind::Relic)action=nearby.completed?"KEEP THIS MEMORY":"COLLECT KEEPSAKE";
  if(nearby.kind==InteractionKind::Beacon)action=nearby.completed?"BEACON RESTORED":nearby.available?"LIGHT THE BEACON":p.region<6?"BEACON: NEED 3 SURVEYS":"RESTORE THE INSTRUMENT";
  if(nearby.kind==InteractionKind::Camp)action=campaign_.allBeaconsLit()&&!p.completed&&p.region==0?"COMPLETE THE ATLAS":
    campaign_.allContinuationBeaconsLit()&&p.continuationStarted&&!p.continuationCompleted&&p.region==6?"COMPLETE FAR LANTERNS":"REST AT CAMP";
  if(nearby.kind==InteractionKind::Instrument)action="USE INSTRUMENT";
  if(isRoutedRegion(p.region)&&nearby.kind==InteractionKind::Landmark) {
    const auto* site=hiddenSite(p.region,nearby.index);
    action=site&&site->action==HiddenAction::RainwardEnd?"WALK THE RAINWARD ROAD":site&&site->action==HiddenAction::CrossingEnd?"CROSS THE COMMON ROAD":nearby.completed?"READ AGAIN":"INSPECT";
  }
  std::snprintf(actionText_,sizeof(actionText_),"%s",action);ui_.action=actionText_;
  if(nearby.kind!=InteractionKind::None)std::snprintf(detailText_,sizeof(detailText_),"%s",nearby.name);
  else if(campaign_.objectiveRegion()!=p.region)std::snprintf(detailText_,sizeof(detailText_),"Open atlas: %s",kRegions[campaign_.objectiveRegion()].name);
  else if(isRoutedRegion(p.region)) {
    const char* sign=ui_.navigationSign;
    if(*sign)std::snprintf(detailText_,sizeof(detailText_),"%s",sign);
    else std::snprintf(detailText_,sizeof(detailText_),"%s",routeGraph(p.region)->edges[p.routeEdge].name);
  }
  else if(activeFreeWalk()){
    const int bearing=world_.objectiveBearing(campaign_.objectiveXQ8(),campaign_.objectiveLaneQ8());
    std::snprintf(detailText_,sizeof(detailText_),"%s",bearing==2?"SITE BEHIND":bearing<0?"SITE LEFT":bearing>0?"SITE RIGHT":"SITE AHEAD");
  }else std::snprintf(detailText_,sizeof(detailText_),"%s: %u m",campaign_.objectiveXQ8()<p.xQ8?"Behind":"Ahead",unsigned(ui_.distance));
  ui_.actionDetail=detailText_;
  if(screen_==Screen::Ending){ui_.title=endingLiving_?"A VALLEY THAT CAN REST":endingHidden_?"THE COMMON ROAD":endingContinuation_?"ROOM FOR THE NEXT LIGHT":"THE LIGHTS ANSWER";ui_.body=endingLiving_?livingEnding:endingHidden_?hiddenEnding:endingContinuation_?continuationEnding:storyEnding;}
  if(screen_==Screen::Mechanism){
    const auto view=campaign_.mechanism();ui_.mechanismTitle=view.title;ui_.mechanismBody=view.body;
    ui_.mechanismStatus=*mechanismFeedback_?mechanismFeedback_:view.status;
    ui_.choice0=view.choices[0];ui_.choice1=view.choices[1];ui_.choice2=view.choices[2];
    ui_.choiceEnabledMask=view.enabledMask;ui_.selectedChoice=selectedChoice_;
  }
  if(screen_==Screen::Journal)buildJournal();
}
void Game::prepareFrame(visions::ComputeExecutor* compute) {
  const auto& p=campaign_.state();
  if(isRoutedRegion(p.region))world_.setHiddenProgress(campaign_.hiddenOpenEdges(p.region),hiddenVisualState(p,p.region),explorationFound(p,p.region));
  else {world_.setProgress(p.surveys[p.region],campaign_.lit(p.region),campaign_.hasRelic(p.region));
    world_.setRestoration(uint8_t(campaign_.mechanismKind(p.region)),campaign_.mechanismState(p.region));}
  if(screen_==Screen::Explore||screen_==Screen::Dialogue)
    world_.prepare(compute,campaign_.settings().reducedMotion);
  syncUi();prepareMarkers();
}
void Game::prepareMarkers() {
  lightCount_=0;objectivePoint_={};
  if(screen_!=Screen::Explore||cleanView_)return;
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
  if(isRoutedRegion(p.region)) {
    const auto& reach=hiddenReach(p.region);
    for(unsigned i=0;i<reach.siteCount;++i) {
      const auto& site=reach.sites[i];if(!(campaign_.hiddenOpenEdges(p.region)&(1u<<site.edge)))continue;
      const auto point=hiddenSitePoint(p.region,i);
      add(point.xQ8,point.yQ8-64*256,10,36,site.action==HiddenAction::Keepsake?0:
        site.action==HiddenAction::Record?2:1,campaign_.hiddenFoundSite(p.region,i));
    }
  } else {
    if(!campaign_.hasRelic(p.region))add(region.relicXQ8,region.relicLaneQ8,8,36,0,true);
    add(region.beaconXQ8,0,18,48,1,campaign_.lit(p.region));
    for(unsigned i=0;i<kLandmarksPerRegion;++i)if(campaign_.discovered(p.region,i))
      add(region.landmarks[i].xQ8,region.landmarks[i].laneQ8,12,30,2,true);
  }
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
  if(screen_==Screen::Explore||screen_==Screen::Dialogue){world_.renderSpan(x,y,count,out);if(!cleanView_)markers(x,y,count,out);}
  drawSpan(ui_,x,y,count,out);
}
} // namespace wander
