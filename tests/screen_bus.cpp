#include "Screen.h"
#include <cassert>
#include <iostream>
int pinLevels[32]{};
int unintendedWrites=0;
void digitalWrite(int pin,int level) {
  if(pin==A1 && pinLevels[A1]==LOW && level==HIGH && pinLevels[A3]==LOW) ++unintendedWrites;
  pinLevels[pin]=level;
}
int main() {
  Screen& screen=deviceScreen();
  screen.begin();
  Touch point{};
  for(int i=0;i<20;++i) {
    assert(screen.touch(point)); assert(point.x==123 && point.y==234);
    assert(screen.rawTouch(point)); assert(point.x==234 && point.y==123);
    assert(pinLevels[A1]==HIGH && pinLevels[A2]==HIGH && pinLevels[A0]==HIGH);
  }
  assert(unintendedWrites==0);
  std::cout << "Touch reads isolate the LCD and restore the bus without write edges.\n";
}
