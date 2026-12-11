#include "wander/game.h"
#include "../src/platform/esp32/touch_contact.h"
#include <cassert>
#include <cstdio>
#include <memory>
using namespace wander;
using namespace wander::board;

struct Rig {
  std::unique_ptr<Game> g=std::make_unique<Game>();
  TouchContact touch;
  void feed(TouchSample s) {
#ifdef TEST_WITH_BROKEN_RELEASE
    const auto e=s;
#else
    const auto e=touch.locate(s);
#endif
    g->pointer(e.down,e.x,e.y,e.valid);
  }
  void release(){feed({0,0,false,true});}
  bool press(UiAction a) {
    for(int y=0;y<240;++y)for(int x=0;x<320;++x)
      if(hitTest(g->ui(),x,y)==a){feed({x,y,true,true});return true;}
    return false;
  }
  void tap(UiAction a){if(!press(a)){std::fprintf(stderr,"Missing action %u on screen %u\n",unsigned(a),unsigned(g->ui().screen));assert(false);}release();release();}
};

int main() {
  Rig r;
  assert(r.g->initialize());
  r.g->setRouteSteering(true);
  r.release();
  r.tap(UiAction::NewJourney);
  assert(r.g->ui().screen==Screen::Dialogue);
  r.tap(r.g->ui().screen==Screen::Dialogue?UiAction::Resume:UiAction::Back);
  assert(r.g->ui().screen==Screen::Help);
  r.tap(r.g->ui().screen==Screen::Dialogue?UiAction::Resume:UiAction::Back);
  assert(r.g->ui().screen==Screen::Explore);
  r.tap(UiAction::Pause);
  assert(r.g->ui().screen==Screen::Pause);
  assert(r.press(UiAction::Atlas));
  r.feed({0,0,false,false}); // failed acquisition cannot activate
  assert(r.g->ui().screen==Screen::Pause);
  r.release();
  assert(r.g->ui().screen==Screen::Atlas);
  r.tap(UiAction::SelectRegion0);
  r.tap(UiAction::Travel);
  assert(r.g->ui().screen==Screen::Explore);
  r.tap(UiAction::Reverse);
  assert(r.g->ui().reverse);
  assert(r.press(UiAction::Pause));
  r.feed({161,110,true,true}); // leaving the original button must not trigger it
  r.release();
  assert(r.g->ui().screen==Screen::Explore);
  // Separate idle sample may release the transition fence; held input may not.
  assert(r.press(UiAction::Pause));
  r.g->menu(); // physical BOOT while touchscreen held
  assert(r.g->ui().screen==Screen::Pause);
  assert(r.press(UiAction::Atlas));
  r.release();
  assert(r.g->ui().screen==Screen::Pause);
  r.tap(UiAction::Atlas);
  assert(r.g->ui().screen==Screen::Atlas);
}
