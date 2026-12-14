#include "Modulinos.h"
#include <Arduino.h>
#include <Wire.h>
#include <string.h>
namespace {
const uint8_t AddrButtons=0x3E, AddrBuzzer=0x1E, AddrPixels=0x36, AddrKnob=0x3A, AddrKnobB=0x3B, AddrVibro=0x38;
TwoWire* bus() {
#if defined(ARDUINO_UNOR4_WIFI)
  return &Wire1;
#else
  return &Wire;
#endif
}
bool present(uint8_t addr) {
  bus()->beginTransmission(addr);
  return bus()->endTransmission()==0;
}
bool readBytes(uint8_t addr, uint8_t* buf, uint8_t n) {
  uint8_t got=bus()->requestFrom(addr, uint8_t(n+1));
  if(got<uint8_t(n+1)) return false;
  bus()->read();
  for(uint8_t i=0;i<n;++i) buf[i]=bus()->read();
  return true;
}
void writeBytes(uint8_t addr, const uint8_t* buf, uint8_t n) {
  bus()->beginTransmission(addr);
  bus()->write(buf,n);
  bus()->endTransmission();
}
}
void Modulinos::begin() {
#if defined(ARDUINO_UNOR4_WIFI) && defined(WIRE1_SCL_PIN)
  pinMode(WIRE1_SCL_PIN, OUTPUT);
  for(int i=0;i<20;++i) { digitalWrite(WIRE1_SCL_PIN, HIGH); digitalWrite(WIRE1_SCL_PIN, LOW); }
#endif
  bus()->begin();
  bus()->setClock(100000);
  started=true;
  haveButtons=present(AddrButtons);
  haveBuzzer=present(AddrBuzzer);
  havePixels=present(AddrPixels);
  haveKnob=present(AddrKnob)||present(AddrKnobB);
  haveVibro=present(AddrVibro);
  Serial.print("Modulinos buttons="); Serial.print(haveButtons?"yes":"no");
  Serial.print(" buzzer="); Serial.print(haveBuzzer?"yes":"no");
  Serial.print(" pixels="); Serial.print(havePixels?"yes":"no");
  Serial.print(" knob="); Serial.print(haveKnob?"yes":"no");
  Serial.print(" vibro="); Serial.println(haveVibro?"yes":"no");
}
void Modulinos::tick() {
  if(!started) return;
  if(haveButtons) {
    memcpy(prevButtons,buttons,sizeof(buttons));
    uint8_t buf[3]={};
    if(readBytes(AddrButtons,buf,3)) {
      buttons[0]=buf[0]!=0; buttons[1]=buf[1]!=0; buttons[2]=buf[2]!=0;
    }
  }
  if(haveKnob) {
    prevKnob=knobDown;
    uint8_t buf[3]={};
    uint8_t addr=present(AddrKnob)?AddrKnob:AddrKnobB;
    knobMovedFlag=false;
    if(readBytes(addr,buf,3)) {
      int16_t pos=int16_t(buf[0] | (uint16_t(buf[1])<<8));
      knobDown=buf[2]!=0;
      knobMovedFlag=pos!=knobPos;
      knobPos=pos;
    }
  }
}
void Modulinos::beep(uint16_t freq, uint16_t ms) {
  if(!started||!haveBuzzer||!freq) return;
  uint8_t buf[8]={};
  uint32_t f=freq, d=ms;
  memcpy(buf,&f,4); memcpy(buf+4,&d,4);
  writeBytes(AddrBuzzer,buf,8);
}
void Modulinos::pixels(uint8_t r, uint8_t g, uint8_t b) {
  if(!started||!havePixels) return;
  uint8_t data[32];
  memset(data,0xE0,sizeof(data));
  uint32_t color=(uint32_t(b)<<8)|(uint32_t(g)<<16)|(uint32_t(r)<<24)|0xE0|8;
  for(int i=0;i<8;++i) memcpy(data+i*4,&color,4);
  writeBytes(AddrPixels,data,32);
}
void Modulinos::vibro(uint16_t ms, uint8_t power) {
  if(!started||!haveVibro||!ms) return;
  uint8_t buf[12]={};
  uint32_t freq=1000, d=ms, p=power?power:50;
  memcpy(buf,&freq,4); memcpy(buf+4,&d,4); memcpy(buf+8,&p,4);
  writeBytes(AddrVibro,buf,12);
}
