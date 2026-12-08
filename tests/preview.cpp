#include "wander/game.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs=std::filesystem;
using namespace wander;
namespace {
std::ofstream manifest;
void capture(Game& game,const fs::path& directory,const std::string& name,const char* kind){
  game.prepareFrame();
  std::ofstream image(directory/(name+".ppm"),std::ios::binary);
  assert(image);image<<"P6\n320 240\n255\n";
  uint64_t hash=14695981039346656037ull;
  for(int y=0;y<240;++y){
    std::array<uint16_t,320> row{};game.renderSpan(0,y,320,row.data());
    for(uint16_t pixel:row){
      const unsigned char rgb[3]={uint8_t(((pixel>>11)&31u)*255u/31u),uint8_t(((pixel>>5)&63u)*255u/63u),uint8_t((pixel&31u)*255u/31u)};
      image.write(reinterpret_cast<const char*>(rgb),3);
      hash^=pixel&255u;hash*=1099511628211ull;hash^=pixel>>8;hash*=1099511628211ull;
    }
  }
  const auto& state=game.campaign().state();
  manifest<<name<<".ppm,"<<kind<<","<<unsigned(state.region)<<","<<state.xQ8<<","<<state.laneQ8<<","<<unsigned(game.ui().screen)<<","<<game.world().arenaUsed()<<","<<std::hex<<hash<<std::dec<<"\n";
}
void load(Game& game,const Campaign& campaign){
  std::array<uint8_t,kSaveSize> save{};assert(campaign.serialize(save.data(),save.size())==save.size());
  assert(game.initialize(save.data(),save.size()));game.activate(UiAction::Continue);
}
void discover(Campaign& campaign,unsigned region,unsigned landmark){
  const auto& item=kRegions[region].landmarks[landmark];
  campaign.updateLocation(item.xQ8,item.laneQ8,1000);
  const auto result=campaign.interact();
  assert(result.kind==EventKind::Surveyed||result.kind==EventKind::Revisited);
}
void complete(Campaign& campaign,unsigned region){
  assert(campaign.enterRegion(region));
  for(unsigned site=0;site<3;++site)discover(campaign,region,site);
  const auto& definition=kRegions[region];
  campaign.updateLocation(definition.relicXQ8,definition.relicLaneQ8,1000);
  assert(campaign.interact().kind==EventKind::RelicFound);
  campaign.updateLocation(definition.beaconXQ8,0,1000);
  assert(campaign.interact().kind==EventKind::BeaconLit);
}
}
int main(int argc,char** argv){
  const fs::path directory=argc>1?fs::path(argv[1]):fs::path("build/gallery");
  fs::create_directories(directory);
  manifest.open(directory/"manifest.csv");
  manifest<<"file,provenance,region,x_q8,lane_q8,screen,terrain_arena_bytes,rgb565_fnv1a64\n";
  Game game;assert(game.initialize());
  capture(game,directory,"00-title","actual-game-initialization");
  game.activate(UiAction::NewJourney);capture(game,directory,"01-prologue","actual-new-journey");
  game.activate(UiAction::Resume);capture(game,directory,"02-how-to-play","actual-onboarding");
  game.activate(UiAction::Back);capture(game,directory,"03-first-steps","actual-new-journey");
  Campaign progress;
  constexpr const char* names[]={"crystal","basalt","mycelial","cloudfall","obsidian","spectral"};
  for(unsigned region=0;region<6;++region){
    assert(progress.enterRegion(region));
    load(game,progress);
    capture(game,directory,std::string("10-")+names[region]+"-entry","normal-campaign-save-fixture");
    Campaign middle=progress;
    discover(middle,region,0);discover(middle,region,1);
    middle.updateLocation(58*256,0,1000);load(game,middle);
    capture(game,directory,std::string("20-")+names[region]+"-trail","normal-campaign-save-fixture");
    if(region==0){
      Campaign first=progress;const auto& marker=kRegions[0].landmarks[0];
      first.updateLocation(marker.xQ8,marker.laneQ8,500);load(game,first);game.activate(UiAction::Interact);
      capture(game,directory,"30-first-discovery","actual-interaction-from-location-fixture");
    }
    complete(progress,region);
    if(region==0){
      load(game,progress);game.activate(UiAction::Atlas);game.activate(UiAction::SelectRegion1);
      capture(game,directory,"31-atlas-first-routes","actual-atlas-after-first-beacon");
      game.activate(UiAction::Back);game.menu();capture(game,directory,"32-pause","actual-pause");
      game.activate(UiAction::Settings);capture(game,directory,"33-settings-movement","actual-settings");
      game.activate(UiAction::Next);capture(game,directory,"34-settings-comfort","actual-settings");
      game.activate(UiAction::Back);game.activate(UiAction::Journal);game.activate(UiAction::Next);
      capture(game,directory,"35-journal","actual-unlocked-journal");
    }
  }
  assert(progress.allBeaconsLit());assert(progress.enterRegion(0));
  progress.updateLocation(kCampQ8,0,1000);load(game,progress);game.activate(UiAction::Interact);
  assert(game.ui().screen==Screen::Ending);capture(game,directory,"40-homecoming","actual-completion-interaction");
  game.activate(UiAction::Resume);game.activate(UiAction::Atlas);game.activate(UiAction::SelectRegion5);
  capture(game,directory,"41-atlas-complete","actual-postgame-atlas");
  manifest.close();
  std::ofstream provenance(directory/"README.txt");
  provenance<<"CYD-WANDER native game captures\n\nThese 320x240 images are generated by the actual Game::renderSpan path,\nincluding the retained VISI0NS terrain, campaign markers, palettes and UI.\nThey are software frames, not physical LCD photographs or frame-rate evidence.\n\nRegion access and progress fixtures are constructed through Campaign::enterRegion,\nupdateLocation and interact, then loaded through the production save decoder.\nThere is no production debug unlock. This visual harness sets test camera\nlocations; the separate journey tests exercise movement and progression.\n\nmanifest.csv records each source fixture, camera, arena bytes and frame hash.\n";
  std::cout<<"PASS previews: 24 actual renderer screens in "<<directory.string()<<"\n";
}
