#pragma once
#include "Screen.h"
#include <stddef.h>
struct Settings {
  uint32_t magic;
  uint16_t version;
  Calibration calibration;
  uint8_t lastApp;
  char ssid[33];
  char password[64];
  uint8_t matrixText; // 0 = encoded IP, 1 = scrolling text
  char editorUrl[97];
  uint32_t checksum;
};
uint32_t settingsChecksum(const Settings& s);
bool validCalibration(const Calibration& c);
bool setEditorUrl(Settings& s,const char* url);
void loadSettings(Settings& s);
void saveSettings(Settings& s);
