#include "Settings.h"
#include "CalibrationMath.h"
#include <EEPROM.h>
#include <cassert>
#include <cstring>
#include <iostream>
FakeEEPROM EEPROM;
int main() {
  Settings s;
  loadSettings(s);
  assert(s.lastApp==0 && !s.ssid[0] && s.version==3 && !s.editorUrl[0]);
  assert(s.calibration.x0==943 && s.calibration.y0==204);
  s.lastApp=1; strcpy(s.ssid,"test-network"); strcpy(s.password,"test-pass");
  s.calibration={950,180,210,900}; saveSettings(s);
  Settings loaded; loadSettings(loaded);
  assert(loaded.lastApp==1 && !strcmp(loaded.ssid,"test-network") && loaded.version==3);
  assert(loaded.calibration.x0==950 && loaded.calibration.y1==900);
  EEPROM.bytes[20]^=1; loadSettings(loaded);
  assert(loaded.lastApp==0 && !loaded.ssid[0]); // Corruption safely resets settings.
  assert(!validCalibration({100,105,200,900}));
  const Touch corners[4]={{924,253},{192,253},{192,849},{924,849}};
  Calibration c=calibrationFromCorners(corners,24,480,320);
  assert(abs(c.x0-964)<=1 && abs(c.x1-152)<=1);
  assert(abs(c.y0-201)<=1 && abs(c.y1-901)<=1);
  assert(validCalibration(c)); // Reversed raw axes are expected and supported.
  const Touch identical[4]={{100,100},{100,100},{100,100},{100,100}};
  assert(!validCalibration(calibrationFromCorners(identical,24,480,320)));
  struct Legacy {
    uint32_t magic; uint16_t version; Calibration calibration; uint8_t lastApp;
    char ssid[33]; char password[64]; uint32_t checksum;
  } old{};
  old.magic=0x4152444E; old.version=1; old.calibration={950,180,210,900}; old.lastApp=1;
  strcpy(old.ssid,"saved-network"); strcpy(old.password,"saved-password");
  uint32_t hash=2166136261u;
  const uint8_t* bytes=reinterpret_cast<const uint8_t*>(&old);
  for(size_t i=0;i<offsetof(Legacy,checksum);++i) { hash^=bytes[i]; hash*=16777619u; }
  old.checksum=hash; EEPROM.put(0,old); loadSettings(loaded);
  assert(loaded.version==3 && loaded.matrixText==0 && loaded.lastApp==1 && !loaded.editorUrl[0]);
  assert(loaded.calibration.x0==950 && !strcmp(loaded.ssid,"saved-network"));
  loadSettings(loaded); assert(loaded.version==3 && loaded.lastApp==1);
  struct V2 {
    uint32_t magic; uint16_t version; Calibration calibration; uint8_t lastApp;
    char ssid[33]; char password[64]; uint8_t matrixText; uint32_t checksum;
  } v2{};
  v2.magic=0x4152444E; v2.version=2; v2.calibration={950,180,210,900}; v2.lastApp=1; v2.matrixText=1;
  strcpy(v2.ssid,"v2-net"); strcpy(v2.password,"v2-password");
  hash=2166136261u; bytes=reinterpret_cast<const uint8_t*>(&v2);
  for(size_t i=0;i<offsetof(V2,checksum);++i) { hash^=bytes[i]; hash*=16777619u; }
  v2.checksum=hash; EEPROM.put(0,v2); loadSettings(loaded);
  assert(loaded.version==3 && loaded.matrixText==1 && !strcmp(loaded.ssid,"v2-net") && !loaded.editorUrl[0]);
  assert(setEditorUrl(loaded,"http://192.168.1.10:8765/"));
  assert(!strcmp(loaded.editorUrl,"http://192.168.1.10:8765"));
  Settings again; loadSettings(again);
  assert(!strcmp(again.editorUrl,"http://192.168.1.10:8765"));
  assert(!setEditorUrl(loaded,"not-a-url"));
  std::cout << "Persistence, corruption recovery, and calibration checks passed.\n";
}
