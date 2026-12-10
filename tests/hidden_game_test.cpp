// This witness chains the unchanged earlier ordinary-input driver into the
// third expedition. No position, unlock, mechanism or completion flag is set
// by the fixture. Read-only graph planning drives ordinary held keys / taps.
#define WANDER_CONTINUATION_DRIVER_ONLY
#include "continuation_test.cpp"
#include "wander/hidden.h"
#include <algorithm>
#include <queue>
#include <vector>

namespace {
unsigned maximumMove=0,maximumTurn=0,graphSteps=0;
std::ofstream graphTrace;
void graphTick(Game& game,int direction,int steer) {
  const auto before=game.world().pose();
  game.key(Key::Forward,direction>0);game.key(Key::Backward,direction<0);
  game.key(Key::Left,steer<0);game.key(Key::Right,steer>0);game.advance(17);
  const auto after=game.world().pose();
  const unsigned distance=unsigned(std::abs(after.xQ8-before.xQ8)+std::abs(after.laneQ8-before.laneQ8));
  const unsigned turn=unsigned(std::abs(int(int16_t(after.heading-before.heading))));
  maximumMove=std::max(maximumMove,distance);maximumTurn=std::max(maximumTurn,turn);++graphSteps;
  CHECK(distance<=180);CHECK(turn<=1400);
  const auto& p=game.campaign().state();const auto route=game.world().routePosition();
  CHECK(p.xQ8==after.xQ8&&p.laneQ8==after.laneQ8&&p.routeEdge==route.edge&&p.routeLateralQ8==route.lateralQ8);
  CHECK(wander::routePositionValid(p.region,route,game.campaign().hiddenOpenEdges(p.region)));
  CHECK(game.ui().screen==Screen::Explore);
#ifdef WANDER_GRAPH_TICK_OBSERVER
  WANDER_GRAPH_TICK_OBSERVER(game);
#endif
  if(captureRoot&&graphTrace)graphTrace<<graphSteps<<','<<game.simulationTicks()<<','<<unsigned(p.region)<<','<<direction<<','<<steer<<','<<unsigned(route.edge)<<','<<p.xQ8<<','<<p.laneQ8<<','<<route.lateralQ8<<','<<after.heading<<','<<game.campaign().hiddenOpenEdges(p.region)<<'\n';
}
int centreSteer(const Game& game,int direction,int velocity) {
  const int correction=(-game.world().routePosition().lateralQ8-velocity*28)*direction;
  return correction>28?1:correction<-28?-1:0;
}
void walkEdge(Game& game,int goalX) {
  CHECK(game.ui().screen==Screen::Explore);const unsigned edge=game.world().routePosition().edge;
  int direction=1,previous=game.world().routePosition().lateralQ8,velocity=0;
  for(unsigned ticks=0;ticks<6000;++ticks) {
    const auto position=game.world().routePosition();const int dx=goalX-position.xQ8;
    if(std::abs(dx)<=112&&std::abs(int(position.lateralQ8))<=112){releaseMovement(game);return;}
    if(dx>144)direction=1;else if(dx<-144)direction=-1;
    graphTick(game,direction,centreSteer(game,direction,velocity));
    CHECK(game.world().routePosition().edge==edge);
    const int next=game.world().routePosition().lateralQ8;velocity=next-previous;previous=next;
  }
  std::cerr<<"walkEdge stalled region="<<game.campaign().currentRegion()<<" edge="<<edge<<" goal="<<goalX<<" pose="<<game.world().pose().xQ8<<'\n';CHECK(false);
}
void takeEdge(Game& game,unsigned target) {
  const unsigned region=game.campaign().currentRegion();const auto& graph=*wander::routeGraph(region);
  const unsigned start=game.world().routePosition().edge;const auto& current=graph.edges[start];const auto& next=graph.edges[target];
  const int direction=current.to==next.from?1:current.from==next.to?-1:0;CHECK(direction!=0);
  const unsigned node=direction>0?current.to:current.from;const int endpoint=graph.nodes[node].xQ8;
  std::vector<unsigned> choices;
  for(unsigned e=0;e<graph.edgeCount;++e)if((direction>0?graph.edges[e].from:graph.edges[e].to)==node)choices.push_back(e);
  std::sort(choices.begin(),choices.end(),[&](unsigned a,unsigned b){return wander::routeSample(region,a,endpoint+direction*4*256).yQ8<wander::routeSample(region,b,endpoint+direction*4*256).yQ8;});
  const auto index=std::find(choices.begin(),choices.end(),target)-choices.begin();CHECK(index<int(choices.size()));
  const int side=choices.size()==1?0:index==0?-1:index+1==int(choices.size())?1:0;
  int previous=game.world().routePosition().lateralQ8,velocity=0;
  for(unsigned ticks=0;ticks<6000;++ticks) {
    if(game.world().routePosition().edge==target){releaseMovement(game);return;}
    CHECK(game.world().routePosition().edge==start);
    const int remaining=std::abs(endpoint-game.world().pose().xQ8);
    const int steer=remaining<2*256?side*direction:centreSteer(game,direction,velocity);
    graphTick(game,direction,steer);
    const int lateral=game.world().routePosition().lateralQ8;velocity=lateral-previous;previous=lateral;
  }
  std::cerr<<"takeEdge stalled region="<<region<<" from="<<start<<" to="<<target<<" x="<<game.world().pose().xQ8<<'\n';CHECK(false);
}
void routeTo(Game& game,unsigned target) {
  const unsigned region=game.campaign().currentRegion();const auto& graph=*wander::routeGraph(region);
  const unsigned start=game.world().routePosition().edge;if(start==target)return;
  int parent[wander::kMaxRouteEdges];std::fill_n(parent,wander::kMaxRouteEdges,-1);
  std::queue<unsigned> queue;queue.push(start);parent[start]=int(start);
  while(!queue.empty()&&parent[target]<0) {
    const unsigned current=queue.front();queue.pop();const auto& edge=graph.edges[current];
    for(unsigned candidate=0;candidate<graph.edgeCount;++candidate) {
      if(parent[candidate]>=0||!(game.campaign().hiddenOpenEdges(region)&(1u<<candidate)))continue;
      const auto& next=graph.edges[candidate];
      if(edge.to!=next.from&&edge.from!=next.to)continue;
      parent[candidate]=int(current);queue.push(candidate);
    }
  }
  CHECK(parent[target]>=0);std::vector<unsigned> path;
  for(unsigned edge=target;edge!=start;edge=unsigned(parent[edge]))path.push_back(edge);
  std::reverse(path.begin(),path.end());for(unsigned edge:path)takeEdge(game,edge);
}
void hiddenTravel(Game& game,unsigned region) {
  press(game,Key::Atlas);CHECK(game.ui().screen==Screen::Atlas);
  const unsigned page=region>=10?2:region>=6?1:0;
  if(game.ui().atlasPage!=page)click(game,page==2?UiAction::AtlasHidden:page==1?UiAction::AtlasContinuation:UiAction::AtlasOriginal);
  const UiAction select=region>=10?UiAction(unsigned(UiAction::SelectRegion10)+region-10):UiAction(unsigned(UiAction::SelectRegion0)+region);
  click(game,select);CHECK(game.ui().selectedRegion==region);click(game,UiAction::Travel);closeStory(game);
  CHECK(game.campaign().currentRegion()==region);capture(game,"hidden-reach-entry");
}
void hiddenArrive(Game& game,unsigned index) {
  const auto& site=*wander::hiddenSite(game.campaign().currentRegion(),index);
  routeTo(game,site.edge);walkEdge(game,site.xQ8);
  const auto near=game.campaign().nearby();
  CHECK(near.kind!=wander::InteractionKind::None&&near.index==index);capture(game,"hidden-site-approach");
}
void hiddenRead(Game& game,unsigned index) {
  hiddenArrive(game,index);press(game,Key::Interact);CHECK(game.ui().screen==Screen::Dialogue||game.ui().screen==Screen::Ending);
  capture(game,"hidden-record");closeStory(game);CHECK(game.campaign().hiddenFoundSite(game.campaign().currentRegion(),index));
}
void hiddenInstrument(Game& game,unsigned index) {
  hiddenArrive(game,index);press(game,Key::Interact);CHECK(game.ui().screen==Screen::Mechanism);capture(game,"hidden-mechanism");
}
void hiddenChoice(Game& game,unsigned choice) {
  choose(game,choice);CHECK(wander::validateHiddenState(game.campaign().state()));
}
void hiddenReload(Game& game) {
  const auto position=game.world().routePosition();const auto bytes=save(game);
  wander::Campaign decoded;CHECK(decoded.deserialize(bytes.data(),bytes.size()));
  reload(game);CHECK(game.world().routePosition().edge==position.edge&&game.world().routePosition().lateralQ8==position.lateralQ8);
}
void hiddenOptional(Game& game) {
  const auto& reach=wander::hiddenReach(game.campaign().currentRegion());
  for(unsigned i=0;i<reach.siteCount;++i)if(!game.campaign().hiddenFoundSite(game.campaign().currentRegion(),i)&&
    (reach.sites[i].action==wander::HiddenAction::Record||reach.sites[i].action==wander::HiddenAction::Keepsake))hiddenRead(game,i);
}
void hiddenDelta(Game& game,bool optional) {
  hiddenTravel(game,11);hiddenInstrument(game,0);hiddenChoice(game,2);closeInstrument(game);
  CHECK(!(game.campaign().hiddenOpenEdges(11)&(1u<<7)));
  hiddenRead(game,1);hiddenInstrument(game,2);hiddenChoice(game,1);CHECK(!(game.campaign().state().hiddenSolvedMask&2));closeInstrument(game);
  hiddenReload(game);hiddenTravel(game,11);hiddenInstrument(game,0);hiddenChoice(game,1);closeInstrument(game);
  CHECK(game.campaign().hiddenOpenEdges(11)&(1u<<7));routeTo(game,7);walkEdge(game,55*256);hiddenReload(game);capture(game,"opened-delta-shortcut");
  hiddenInstrument(game,2);hiddenChoice(game,1);CHECK(game.campaign().state().hiddenSolvedMask&2);closeInstrument(game);
  hiddenTravel(game,11);hiddenInstrument(game,0);hiddenChoice(game,0);closeInstrument(game);
  CHECK(game.campaign().hiddenOpenEdges(11)&(1u<<7));
  if(optional)hiddenOptional(game);
  hiddenReload(game);
}
void hiddenWorks(Game& game,bool optional) {
  hiddenTravel(game,12);hiddenInstrument(game,0);hiddenChoice(game,0);closeInstrument(game);
  takeEdge(game,8);CHECK(game.world().routePosition().edge==8);capture(game,"cross-yard-link");
  hiddenInstrument(game,1);hiddenChoice(game,2);closeInstrument(game);
  hiddenInstrument(game,2);hiddenChoice(game,0);CHECK(!(game.campaign().state().hiddenSolvedMask&4));closeInstrument(game);hiddenReload(game);
  hiddenInstrument(game,1);hiddenChoice(game,1);closeInstrument(game);
  hiddenInstrument(game,2);hiddenChoice(game,0);CHECK(game.campaign().state().hiddenSolvedMask&4);closeInstrument(game);
  if(optional)hiddenOptional(game);
  hiddenReload(game);
}
void singleContactFork(Game& game) {
  hiddenTravel(game,10);game.pointer(false,0,0);
  game.pointer(true,160,120);game.pointer(false,160,120);CHECK(game.ui().walking);
  game.pointer(true,70,120);
  for(unsigned n=0;n<800&&game.world().pose().xQ8<41*256;++n) {
    game.pointer(true,70,120);game.advance(17);
  }
  CHECK(game.world().routePosition().edge==1);
  game.pointer(false,70,120);game.pointer(true,160,120);game.pointer(false,160,120);
  CHECK(!game.ui().walking);capture(game,"single-contact-left-fork");
  click(game,UiAction::Reverse);game.pointer(true,160,120);game.pointer(false,160,120);
  CHECK(game.ui().walking&&game.ui().reverse);
  for(unsigned n=0;n<800&&game.world().pose().xQ8>26*256;++n)game.advance(17);
  game.pointer(true,160,120);game.pointer(false,160,120);
  CHECK(!game.ui().walking&&game.world().routePosition().edge==0);capture(game,"single-contact-return");
  const auto before=game.world().pose();
  // A drag across the centre is never a tap and cannot start cruise.
  game.pointer(true,150,120);game.pointer(true,240,130);game.pointer(false,240,130);game.advance(100);
  CHECK(!game.ui().walking&&game.world().pose().xQ8==before.xQ8);
}
void hiddenJourney(Game& game,bool optional,bool opposite) {
  CHECK(game.campaign().state().continuationCompleted);const auto firstMask=game.campaign().state().beaconMask;
  press(game,Key::Atlas);click(game,UiAction::AtlasHidden);CHECK(game.ui().atlasPage==2&&!game.campaign().state().hiddenStarted);
  click(game,UiAction::BeginHidden);closeStory(game);CHECK(game.campaign().currentRegion()==10);
  capture(game,"hidden-expedition-begins");
  click(game,UiAction::Pause);click(game,UiAction::LocalMap);CHECK(game.ui().screen==Screen::RouteMap);capture(game,"hidden-local-map");
  const auto paused=save(game);game.advance(100);CHECK(save(game)==paused);click(game,UiAction::Back);if(game.ui().screen==Screen::Pause)click(game,UiAction::Resume);
  hiddenRead(game,opposite?0:1);hiddenInstrument(game,2);hiddenChoice(game,0);CHECK(!game.campaign().state().hiddenSolvedMask);closeInstrument(game);hiddenReload(game);
  hiddenInstrument(game,2);hiddenChoice(game,1);closeInstrument(game);CHECK(game.campaign().state().hiddenSolvedMask==1);
  CHECK(game.campaign().unlocked(11)&&game.campaign().unlocked(12)&&!game.campaign().unlocked(13));
  if(optional)hiddenOptional(game);
  if(opposite){hiddenWorks(game,optional);CHECK(!game.campaign().unlocked(13));hiddenDelta(game,optional);}
  else {hiddenDelta(game,optional);CHECK(!game.campaign().unlocked(13));hiddenWorks(game,optional);}
  CHECK(game.campaign().unlocked(13));hiddenTravel(game,13);
  CHECK(!(game.campaign().hiddenOpenEdges(13)&(1u<<5)));hiddenRead(game,0);takeEdge(game,8);
  hiddenInstrument(game,1);hiddenChoice(game,0);hiddenChoice(game,1);CHECK(!(game.campaign().state().hiddenSolvedMask&8));hiddenChoice(game,2);closeInstrument(game);
  CHECK(game.campaign().hiddenOpenEdges(13)&(1u<<5));routeTo(game,5);walkEdge(game,95*256);hiddenReload(game);capture(game,"the-last-crossing");
  hiddenArrive(game,2);press(game,Key::Interact);CHECK(game.ui().screen==Screen::Ending&&game.campaign().state().hiddenCompleted);
  CHECK(std::strcmp(game.ui().title,"THE COMMON ROAD")==0);capture(game,"hidden-ending");closeStory(game);
  CHECK(game.campaign().state().beaconMask==firstMask&&game.campaign().state().completed&&game.campaign().state().continuationCompleted);
  if(optional)hiddenOptional(game);
  hiddenReload(game);
  if(optional)CHECK(game.campaign().hiddenCompletionPercent()==100u);
  else CHECK(game.campaign().hiddenCompletionPercent()<100u);
  hiddenTravel(game,0);hiddenTravel(game,9);hiddenTravel(game,10);
  press(game,Key::Journal);CHECK(game.ui().journalPages>54||!optional);
  if(optional)CHECK(game.ui().journalPages==77);
  for(unsigned page=1;page<game.ui().journalPages;++page)click(game,UiAction::Next);
  CHECK(std::strcmp(game.ui().journalTitle,"THE COMMON ROAD")==0);click(game,UiAction::Back);
  auto settings=game.campaign().settings();CHECK(settings.showHints);
  click(game,UiAction::Pause);click(game,UiAction::Settings);click(game,UiAction::Next);click(game,UiAction::ToggleHints);click(game,UiAction::ToggleMotion);click(game,UiAction::Back);click(game,UiAction::Resume);
  CHECK(!game.campaign().settings().showHints&&game.campaign().settings().reducedMotion);
  press(game,Key::LocalMap);CHECK(game.ui().screen==Screen::RouteMap);
  const auto mapPause=save(game);game.advance(100);CHECK(save(game)==mapPause);
  press(game,Key::LocalMap);CHECK(game.ui().screen==Screen::Explore);
  routeTo(game,1);walkEdge(game,50*256);hiddenReload(game);capture(game,"calm-hints-off-route");
  singleContactFork(game);
  // The map is nested inside the atlas: leaving it must retain the atlas's
  // original pause destination and fence a movement key held through exits.
  press(game,Key::Menu);click(game,UiAction::Atlas);press(game,Key::LocalMap);
  CHECK(game.ui().screen==Screen::RouteMap);
  const auto nestedPause=save(game);game.key(Key::Forward,true);game.advance(100);
  CHECK(save(game)==nestedPause);press(game,Key::Menu);CHECK(game.ui().screen==Screen::Atlas);
  press(game,Key::Menu);CHECK(game.ui().screen==Screen::Pause);
  click(game,UiAction::Resume);const auto stopped=game.world().pose();game.advance(100);
  CHECK(game.ui().screen==Screen::Explore&&!game.ui().walking);
  CHECK(game.world().pose().xQ8==stopped.xQ8&&game.world().pose().laneQ8==stopped.laneQ8);
  game.key(Key::Forward,false);
}
}
#ifndef WANDER_HIDDEN_DRIVER_ONLY
int main(int argc,char** argv) {
  if(argc>1){captureRoot=argv[1];std::ofstream manifest(std::string(captureRoot)+"/manifest.csv");CHECK(manifest.good());manifest<<"file,region,x_q8,lane_q8,screen,beacon_mask,alignment_mask,intake,bypass,resonance_step,rgb565_fnv64,route_edge,route_lateral_q8,hidden_solved_mask,hidden_found_mask,hidden_routes_mask,open_edges,visual_state,original_ending,far_ending,hidden_started,hidden_ending\n";
    graphTrace.open(std::string(captureRoot)+"/graph-driver-key-input.csv");CHECK(graphTrace.good());graphTrace<<"input_step,simulation_tick,region,direction,steer,route_edge,x_q8,world_lane_q8,route_lateral_q8,heading,open_edges\n";}
  heldKeysAreFenced();CHECK(wander::validateRouteGraphs());CHECK(wander::validateHiddenContent());
  {Game game;completeJourney(game,true,false);hiddenJourney(game,true,false);}
  captureRoot=nullptr;
  {Game game;completeJourney(game,false,true);hiddenJourney(game,false,true);}
  std::cout<<"PASS hidden ordinary-input campaign: "<<checks<<" assertions; two fresh full three-journey chains, both middle orders, optional-free/all-discoveries, wrong settings, physical fork/spur/connector/shortcut, interrupted resume and three endings. "
    <<"Graph ticks="<<graphSteps<<" max Manhattan Q8 step="<<maximumMove<<" max heading units="<<maximumTurn<<'\n';
}
#endif
