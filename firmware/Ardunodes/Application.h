#pragma once
#include "Screen.h"
// The shell owns navigation and lifecycle. Apps receive only screen services.
class Application {
public:
  virtual ~Application() = default;
  virtual void begin(Screen& screen) = 0;
  virtual void tick(Screen& screen, bool down, bool pressed, const Touch& point) = 0;
  virtual void end() {}
};
class DrawingApp final : public Application {
public:
  void begin(Screen& s) override {
    s.rect(16,100,s.width()-32,s.height()-170,0xFFFF);
    s.text(16,62,"Draw with the stylus",2,0xFFFF);
    s.rect(s.width()-144,s.height()-58,128,42,0x001F);
    s.text(s.width()-110,s.height()-44,"CLEAR",2,0xFFFF);
  }
  void tick(Screen& s,bool down,bool pressed,const Touch& p) override {
    if(!down) return;
    if(p.x>=21 && p.x<s.width()-21 && p.y>=105 && p.y<s.height()-75)
      s.dot(p.x,p.y,4,0xF800);
    if(pressed && p.x>=s.width()-144 && p.x<s.width()-16 && p.y>=s.height()-58 && p.y<s.height()-16)
      s.rect(16,100,s.width()-32,s.height()-170,0xFFFF);
  }
};
