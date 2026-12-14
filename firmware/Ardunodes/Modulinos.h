#pragma once
#include <stdint.h>
class Modulinos {
  bool started=false, haveButtons=false, haveBuzzer=false, havePixels=false, haveKnob=false, haveVibro=false;
  bool buttons[3]={}, prevButtons[3]={}, knobDown=false, prevKnob=false, knobMovedFlag=false;
  int16_t knobPos=0;
public:
  void begin();
  void tick();
  bool anyButton() const { return buttons[0]||buttons[1]||buttons[2]; }
  bool button(uint8_t i) const { return i<3 && buttons[i]; }
  bool knobPressed() const { return knobDown; }
  bool knobMoved() const { return knobMovedFlag; }
  int16_t knobValue() const { return knobPos; }
  void beep(uint16_t freq, uint16_t ms);
  void pixels(uint8_t r, uint8_t g, uint8_t b);
  void vibro(uint16_t ms, uint8_t power);
};
