#pragma once
#include <Arduino.h>
#include <cassert>
// Simulates shared touch/LCD pins and the vendor driver's return state.
class DIYables_TFT_HX8357D_Shield {
public:
  static void read(int& x,int& y) {
    extern int pinLevels[32];
    assert(pinLevels[A3]==HIGH);
    digitalWrite(A1,LOW); digitalWrite(A2,LOW);
    x=123; y=234;
    digitalWrite(A3,LOW); // Vendor restores the LCD selection.
  }
  void begin() {}
  void setRotation(int) {}
  void fillScreen(uint16_t) {}
  void fillRect(int,int,int,int,uint16_t) {}
  void fillCircle(int,int,int,uint16_t) {}
  void setCursor(int,int) {}
  void setTextColor(uint16_t) {}
  void setTextSize(uint8_t) {}
  void print(const char*) {}
  bool getTouch(int& x,int& y) { read(x,y); return true; }
  void readTouchRaw(int& x,int& y,int& z) { read(x,y); z=20; }
  void setTouchCalibration(int,int,int,int) {}
};
