#include "MatrixCode.h"
#include <cassert>
#include <iostream>
int main() {
  // CRC independently calculated using Python binascii.crc_hqx (CCITT-FALSE).
  const uint8_t ip[]={192,168,1,42};
  assert(MatrixCode::crc(ip)==0x1AAA);
  uint8_t pixels[8][12]; MatrixCode::encode(ip,pixels);
  const char* expected[]={"111111111111","110101101000","101110000000","110101000000",
                         "100000100100","110100001100","110101010100","101010101010"};
  for(int y=0;y<8;++y) for(int x=0;x<12;++x) assert(pixels[y][x]==expected[y][x]-'0');
  std::cout << "Matrix encoder matches the independent IPv4/CRC test vector.\n";
}
