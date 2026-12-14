#include "Config.h"
#include "Screen.h"
#if ARDUNODES_SCREEN == ARDUNODES_SCREEN_DIYABLES
#include <DIYables_TFT_Touch_Shield.h>
class DiyablesScreen final : public Screen {
  DIYables_TFT_HX8357D_Shield display;
  void beginTouchRead() {
    // Touch reuses LCD WR (A1), CD (A2), and data pins. Keep the LCD
    // deselected so the resistive-panel scan cannot latch LCD commands.
    digitalWrite(A3,HIGH);
  }
  void endTouchRead() {
    // The library reselects the LCD before returning. Restore a safe idle
    // write bus while deselected, then allow graphics operations again.
    digitalWrite(A3,HIGH);
    digitalWrite(A1,HIGH);
    digitalWrite(A2,HIGH);
    digitalWrite(A0,HIGH);
    digitalWrite(A3,LOW);
  }
public:
  void begin() override { display.begin(); display.setRotation(1); }
  bool available() const override { return true; }
  int width() const override { return 480; }
  int height() const override { return 320; }
  void clear(uint16_t c) override { display.fillScreen(c); }
  void rect(int x,int y,int w,int h,uint16_t c) override { display.fillRect(x,y,w,h,c); }
  void dot(int x,int y,int r,uint16_t c) override { display.fillCircle(x,y,r,c); }
  void text(int x,int y,const char* v,uint8_t size,uint16_t c) override {
    display.setCursor(x,y); display.setTextColor(c); display.setTextSize(size); display.print(v);
  }
  bool touch(Touch& p) override {
    beginTouchRead();
    int x=0,y=0; bool down=display.getTouch(x,y);
    endTouchRead();
    p={int16_t(x),int16_t(y)}; return down;
  }
  bool canCalibrate() const override { return true; }
  bool rawTouch(Touch& p) override {
    beginTouchRead();
    int x,y,z; display.readTouchRaw(x,y,z);
    endTouchRead();
    // Rotation 1: raw Y drives screen X and raw X drives screen Y.
    p={int16_t(y),int16_t(x)}; return z>10;
  }
  void calibrate(const Calibration& c) override { display.setTouchCalibration(c.y0,c.y1,c.x0,c.x1); }
};
#elif ARDUNODES_SCREEN != ARDUNODES_SCREEN_NONE
#error Unsupported ARDUNODES_SCREEN value
#endif
class NullScreen final : public Screen {
public:
  void begin() override {}
  bool available() const override { return false; }
  int width() const override { return 480; }
  int height() const override { return 320; }
  void clear(uint16_t) override {}
  void rect(int,int,int,int,uint16_t) override {}
  void dot(int,int,int,uint16_t) override {}
  void text(int,int,const char*,uint8_t,uint16_t) override {}
  bool touch(Touch&) override { return false; }
};
Screen& deviceScreen() {
#if ARDUNODES_SCREEN == ARDUNODES_SCREEN_DIYABLES
  static DiyablesScreen instance;
#else
  static NullScreen instance;
#endif
  return instance;
}
