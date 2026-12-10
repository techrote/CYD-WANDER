// Native slow-travel recording, using the ordinary keyboard/pointer driver.
// The renderer runs at each sampled simulation time, never a synthetic scene.
namespace wander { class Game; }
namespace { void observeMotion(wander::Game&); }
#define WANDER_GRAPH_TICK_OBSERVER(game) observeMotion(game)
#define WANDER_LIVING_DRIVER_ONLY
#include "living_game_test.cpp"

namespace {
std::ofstream motion,trace;
bool recording=false;
unsigned samples=0,observerTicks=0;
uint64_t previousHash=0;
unsigned identicalFrames=0;
void observeMotion(Game& game){
  if(!recording||++observerTicks%2)return;
  game.prepareFrame();std::array<uint16_t,wander::kWidth> row{};uint64_t hash=14695981039346656037ull;
  for(int y=0;y<wander::kHeight;++y){game.renderSpan(0,y,wander::kWidth,row.data());
    for(auto pixel:row){hash^=pixel&255;hash*=1099511628211ull;hash^=pixel>>8;hash*=1099511628211ull;
      const char rgb[]={char(((pixel>>11)*255+15)/31),char((((pixel>>5)&63)*255+31)/63),char(((pixel&31)*255+15)/31)};
      motion.write(rgb,3);
    }
  }
  const auto& p=game.campaign().state();const auto pose=game.world().pose();
  trace<<samples<<','<<observerTicks*17<<','<<unsigned(p.region)<<','<<pose.xQ8<<','<<pose.laneQ8<<','<<pose.heading<<','<<unsigned(p.routeEdge)<<','<<p.routeLateralQ8<<','<<hash<<','<<game.ui().walking<<'\n';
  identicalFrames+=samples&&hash==previousHash;previousHash=hash;++samples;CHECK(bool(motion)&&bool(trace));
}
void clip(Game& game,const std::string& path,unsigned region,bool hints){
  livingTravel(game,region);
  motion.open(path+".rgb",std::ios::binary);trace.open(path+".csv");
  trace<<"frame,sampled_elapsed_ms,region,x_q8,lane_q8,heading,route_edge,lateral_q8,rgb565_fnv64,walking\n";
  samples=observerTicks=identicalFrames=0;previousHash=0;recording=true;
  routeTo(game,region==14?1:2);walkEdge(game,(region==14?49:62)*256);
  const unsigned movingSamples=samples,identicalMoving=identicalFrames;
  for(unsigned n=0;n<60;++n){game.advance(17);observeMotion(game);}
  recording=false;motion.close();trace.close();
  std::cout<<"MOTION region="<<region<<" hints="<<hints<<" speed=gentle frames="<<samples<<" moving_frames="<<movingSamples<<" identical_moving_frames="<<identicalMoving<<" sampled_step_ms=34 duration_ms="<<observerTicks*17<<'\n';
}
}
int main(int argc,char** argv){
  CHECK(argc==2);Game game;genuineV3(game);livingJourney(game,false,false);
  press(game,Key::Menu);click(game,UiAction::Settings);
  while(game.ui().speed)click(game,UiAction::CycleSpeed);
  click(game,UiAction::Next);if(!game.ui().reducedMotion)click(game,UiAction::ToggleMotion);
  click(game,UiAction::Back);click(game,UiAction::Resume);
  for(unsigned hints=0;hints<2;++hints){
    press(game,Key::Menu);click(game,UiAction::Settings);click(game,UiAction::Next);
    if(game.ui().hints!=bool(hints))click(game,UiAction::ToggleHints);
    click(game,UiAction::Back);click(game,UiAction::Resume);
    for(unsigned r=14;r<16;++r)clip(game,std::string(argv[1])+"/rainward-r"+std::to_string(r)+(hints?"-hints-on":"-hints-off"),r,hints!=0);
  }
  std::cout<<"PASS actual ordinary-control slow motion; all camera poses derive from production Game input and fixed elapsed time, no physical device timing claim\n";
}
