#pragma once
#include <stdint.h>
// Ardunodes Matrix Code v1; see docs/matrix-ip-code.md for the wire format.
namespace MatrixCode {
inline uint16_t crc(const uint8_t ip[4]) {
  uint16_t value=0xFFFF;
  const uint8_t bytes[]={0xAD,1,ip[0],ip[1],ip[2],ip[3]};
  for(uint8_t b:bytes) {
    value^=uint16_t(b)<<8;
    for(int bit=0;bit<8;++bit) value=(value&0x8000)?(value<<1)^0x1021:value<<1;
  }
  return value;
}
inline uint8_t border(int x,int y) {
  if(y==0) return 1;
  if(y==7) return x%2==0;
  return x==0?1:0;
}
inline void encode(const uint8_t ip[4],uint8_t (&pixels)[8][12]) {
  const uint16_t checksum=crc(ip);
  const uint32_t address=uint32_t(ip[0])<<24|uint32_t(ip[1])<<16|uint32_t(ip[2])<<8|ip[3];
  int index=0;
  for(int y=0;y<8;++y) for(int x=0;x<12;++x) {
    if(x==0||x==11||y==0||y==7) { pixels[y][x]=border(x,y); continue; }
    int i=index++;
    pixels[y][x]=i<8 ? (0xAD>>(7-i))&1 : i<12 ? (1>>(11-i))&1 :
                  i<44 ? (address>>(43-i))&1 : (checksum>>(59-i))&1;
  }
}
}
