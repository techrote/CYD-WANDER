#pragma once

namespace wander::board {
struct TouchSample {int x=0,y=0;bool down=false,valid=false;};

// The resistive controller has no position once the stylus lifts. Supply
// the last valid contact position so shared UI press/release hit tests agree.
class TouchContact {
 public:
  TouchSample locate(TouchSample s) {
    if(!s.valid)return s;
    if(s.down){x_=s.x;y_=s.y;}
    else{s.x=x_;s.y=y_;}
    return s;
  }
 private:
  int x_=0,y_=0;
};
}
