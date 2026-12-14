#pragma once
#include "Application.h"
#include "CalibrationMath.h"
#include "MatrixStatus.h"
#include "Modulinos.h"
#include "Network.h"
#include "Vm.h"
class Shell {
  enum class Page { Home, Settings, Calibration, App, Run };
  Page page=Page::Home;
  Screen& screen;
  Settings settings{};
  Network network;
  MatrixStatus matrix;
  Modulinos modules;
  Vm vm;
  DrawingApp drawing;
  struct RunHit { int x,y,w,h; uint8_t var; };
  RunHit runHits[8]={};
  uint8_t runHitCount=0, lastOnMask=0;
  bool heldIn[32]={};
  unsigned long lastUiPulse[32]={};
  bool haveSimKnob=false;
  int16_t simKnob=0;
  int runMatrixX=16, runMatrixY=250, runMatrixCell=6;
  void buttonAt(int x,int y,int w,int h,const char* title,bool lit=false);
  bool hitRect(const Touch& p,const RunHit& r) const;
  Application* app=nullptr;
  bool wasDown=false;
  uint8_t downCount=0;
  unsigned long lastTouch=0, lastNetworkPaint=0;
  char paintedNetwork[48]={};
  char command[160]={};
  size_t commandLength=0;
  bool commandOverflow=false;
  Touch corners[4]{};
  uint8_t corner=0,samples=0,releaseSamples=0;
  long sumX=0,sumY=0;
  bool waitingRelease=true;
  unsigned long calibrationStarted=0, programScrollUntil=0, lastMatrixPaint=0;
  char programScroll[48]={}, runOutput[48]={};
  static const int yCalibrate=70,yMatrix=118,yWifiSetup=166,yWifiForget=214,yBack=262;
  static const int yHomePrev=100,yHomeDraw=148,yHomeSettings=196,yHomeMatrix=248;
  static const int yRunIn0=140,yRunIn1=186,yRunMatrix=250;
  void home();
  void settingsPage();
  void startApp(bool previous);
  void startCalibration();
  void calibrationTick();
  void drawTarget();
  void serialTick();
  void processCommand();
  void header(const char* title);
  void button(int y,const char* title,bool enabled=true);
  bool buttonHit(const Touch& p,int y) const;
  void paintNetwork();
  const char* pageName() const;
  void runProgram(const char* json);
  void showRun(const char* output);
  void paintRun();
  void paintMatrixMirror(int x,int y,int cell);
  void syncRunUi();
  void tickVm();
public:
  explicit Shell(Screen& s):screen(s) {}
  void begin();
  void tick();
};
