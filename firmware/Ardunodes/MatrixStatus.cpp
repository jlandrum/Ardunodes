#include "MatrixStatus.h"
#include <FspTimer.h>
#include <string.h>
#include "MatrixCode.h"
// 3x5 glyphs, top row first. A four-column stride leaves a gap.
static uint16_t glyph(char c) {
  static const uint16_t digits[]={0x7B6F,0x2492,0x73E7,0x73CF,0x5BC9,0x79CF,0x79EF,0x7249,0x7BEF,0x7BCF};
  static const uint16_t letters[]={
    0x2BED,0x7BEF,0x7927,0x6B6E,0x79E7,0x79E4,0x796F,0x5BED,
    0x7497,0x1257,0x5B6D,0x4927,0x5FED,0x5F6D,0x7B6F,0x7BE4,
    0x7B79,0x7BF5,0x79CF,0x7492,0x5B6F,0x5B6A,0x5B7D,0x5AAD,
    0x5A92,0x72A7
  };
  if(c>='a'&&c<='z') c=char(c-'a'+'A');
  if(c>='0'&&c<='9') return digits[c-'0'];
  if(c>='A'&&c<='Z') return letters[c-'A'];
  if(c=='.') return 0x0002;
  if(c=='-') return 0x01C0;
  if(c==' ') return 0;
  return 0x7002;
}
void MatrixStatus::begin() {
  started=matrix.begin();
  if(!started) {
    FspTimer::force_use_of_pwm_reserved_timer();
    started=matrix.begin();
  }
  Serial.println(started?"LED matrix started.":"LED matrix failed to start.");
}
void MatrixStatus::copyFrame(const uint8_t pixels[8][12]) {
  if(memcmp(frame,pixels,sizeof(frame))==0) return;
  memcpy(frame,pixels,sizeof(frame));
  dirty=true;
}
void MatrixStatus::refresh() {
  if(started) matrix.renderBitmap(frame,8,12);
  lastPush=millis();
}
void MatrixStatus::setPixels(const uint8_t pixels[8][12]) {
  copyFrame(pixels);
  refresh();
}
void MatrixStatus::hold() {
  if(started && millis()-lastPush>200) refresh();
}
bool MatrixStatus::tick(const char* text,bool idle,const uint8_t* ip,uint16_t intervalMs,bool loop,bool restart) {
  if(!idle) {
    uint8_t blank[8][12]={};
    copyFrame(blank);
    if(visible) matrix.clear();
    visible=false; codeVisible=false;
    return false;
  }
  if(ip) {
    if(!codeVisible || memcmp(previousIP,ip,4)!=0) {
      uint8_t pixels[8][12]; MatrixCode::encode(ip,pixels);
      copyFrame(pixels); memcpy(previousIP,ip,4); refresh();
    } else if(millis()-lastPush>200) refresh();
    visible=true; codeVisible=true; return true;
  }
  if(codeVisible) { codeVisible=false; visible=false; }
  if(intervalMs<20) intervalMs=20;
  if(restart) visible=false;
  if(!visible || strcmp(message,text)!=0) {
    strncpy(message,text,sizeof(message)-1); message[sizeof(message)-1]=0;
    offset=-12; visible=true; last=millis();
    return true;
  }
  if(millis()-last<intervalMs) return true;
  last+=intervalMs;
  if(millis()-last>=intervalMs) last=millis();
  uint8_t pixels[8][12]={};
  const int length=int(strlen(message));
  for(int col=0;col<12;++col) {
    const int source=offset+col;
    if(source<0 || source>=length*4) continue;
    const int bit=source%4;
    if(bit==3) continue;
    const uint16_t g=glyph(message[source/4]);
    for(int row=0;row<5;++row) pixels[row+1][col]=(g>>(14-row*3-bit))&1;
  }
  copyFrame(pixels);
  refresh();
  if(++offset>length*4+4) {
    if(loop) { offset=-12; return true; }
    uint8_t blank[8][12]={};
    copyFrame(blank);
    refresh();
    visible=false;
    message[0]=0;
    return false;
  }
  return true;
}
