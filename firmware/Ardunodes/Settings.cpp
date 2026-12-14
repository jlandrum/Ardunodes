#include "Settings.h"
#include "HttpParse.h"
#include <EEPROM.h>
#include <stdlib.h>
#include <string.h>
uint32_t settingsChecksum(const Settings& s) {
  uint32_t hash=2166136261u;
  const uint8_t* data=reinterpret_cast<const uint8_t*>(&s);
  for (size_t i=0;i<offsetof(Settings,checksum);++i) { hash^=data[i]; hash*=16777619u; }
  return hash;
}
bool validCalibration(const Calibration& c) {
  return abs(int(c.x1)-c.x0)>=100 && abs(int(c.y1)-c.y0)>=100;
}
struct SettingsV1 {
  uint32_t magic; uint16_t version; Calibration calibration; uint8_t lastApp;
  char ssid[33]; char password[64]; uint32_t checksum;
};
struct SettingsV2 {
  uint32_t magic; uint16_t version; Calibration calibration; uint8_t lastApp;
  char ssid[33]; char password[64]; uint8_t matrixText; uint32_t checksum;
};
static uint32_t hashBytes(const uint8_t* data,size_t n) {
  uint32_t hash=2166136261u;
  for(size_t i=0;i<n;++i) { hash^=data[i]; hash*=16777619u; }
  return hash;
}
static void defaults(Settings& s) {
  memset(&s,0,sizeof(s)); s.magic=0x4152444Eu; s.version=3;
  s.calibration={943,190,204,904};
}
bool setEditorUrl(Settings& s,const char* url) {
  char copy[97]={};
  if(!url) return false;
  strncpy(copy,url,96);
  char* start=copy;
  while(*start==' '||*start=='\t') ++start;
  size_t n=strlen(start);
  while(n && (start[n-1]==' '||start[n-1]=='\t')) start[--n]=0;
  memmove(copy,start,n+1);
  trimTrailingSlash(copy);
  if(!validEditorUrl(copy)) return false;
  memset(s.editorUrl,0,sizeof(s.editorUrl));
  memcpy(s.editorUrl,copy,strlen(copy));
  saveSettings(s);
  return true;
}
void loadSettings(Settings& s) {
  EEPROM.get(0,s);
  if(s.magic==0x4152444Eu && s.version==1) {
    SettingsV1 old; EEPROM.get(0,old);
    if(hashBytes(reinterpret_cast<const uint8_t*>(&old),offsetof(SettingsV1,checksum))==old.checksum &&
       validCalibration(old.calibration) && old.lastApp<=1 && old.ssid[32]==0 && old.password[63]==0) {
      defaults(s); s.calibration=old.calibration; s.lastApp=old.lastApp;
      memcpy(s.ssid,old.ssid,sizeof(s.ssid)); memcpy(s.password,old.password,sizeof(s.password));
      saveSettings(s); return;
    }
  }
  if(s.magic==0x4152444Eu && s.version==2) {
    SettingsV2 old; EEPROM.get(0,old);
    if(hashBytes(reinterpret_cast<const uint8_t*>(&old),offsetof(SettingsV2,checksum))==old.checksum &&
       validCalibration(old.calibration) && old.lastApp<=1 && old.matrixText<=1 &&
       old.ssid[32]==0 && old.password[63]==0) {
      defaults(s); s.calibration=old.calibration; s.lastApp=old.lastApp; s.matrixText=old.matrixText;
      memcpy(s.ssid,old.ssid,sizeof(s.ssid)); memcpy(s.password,old.password,sizeof(s.password));
      saveSettings(s); return;
    }
  }
  if (s.magic!=0x4152444Eu || s.version!=3 || s.checksum!=settingsChecksum(s) ||
      !validCalibration(s.calibration) || s.lastApp>1 || s.matrixText>1 ||
      s.ssid[32]!=0 || s.password[63]!=0 || s.editorUrl[96]!=0 || !validEditorUrl(s.editorUrl)) {
    defaults(s);
  }
}
void saveSettings(Settings& s) { s.checksum=settingsChecksum(s); EEPROM.put(0,s); }
