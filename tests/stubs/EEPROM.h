#pragma once
#include <cstring>
struct FakeEEPROM {
  unsigned char bytes[512]{};
  template<class T> void get(int offset,T& value) { memcpy(&value,bytes+offset,sizeof(T)); }
  template<class T> void put(int offset,const T& value) { memcpy(bytes+offset,&value,sizeof(T)); }
};
extern FakeEEPROM EEPROM;
