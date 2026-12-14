#pragma once
#include <Arduino_LED_Matrix.h>
class MatrixStatus {
  ArduinoLEDMatrix matrix;
  char message[48]={0};
  int offset=-12;
  unsigned long last=0, lastPush=0;
  bool visible=false;
  bool codeVisible=false;
  bool dirty=true;
  bool started=false;
  uint8_t previousIP[4]={};
  uint8_t frame[8][12]={};
  void copyFrame(const uint8_t pixels[8][12]);
public:
  void begin();
  bool tick(const char* text,bool idle,const uint8_t* ip=nullptr,uint16_t intervalMs=100,bool loop=true,bool restart=false);
  static uint16_t scrollSteps(uint8_t len) { return uint16_t(12 + uint16_t(len)*4 + 5); }
  void setPixels(const uint8_t pixels[8][12]);
  void hold();
  void refresh();
  const uint8_t (*pixels() const)[12] { return frame; }
  bool consumeDirty() { bool d=dirty; dirty=false; return d; }
};
