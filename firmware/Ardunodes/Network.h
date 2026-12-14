#pragma once
#include "Settings.h"
#include <WiFiS3.h>
struct UiControl {
  char id[4];
  char label[16];
  bool on;
};
class Network {
  WiFiServer server;
  unsigned long lastAttempt=0, lastPoll=0, lastHttp=0;
  bool attempted=false, online=false, polled=false, setup=false, serverOn=false, radioUsed=false, pendingSetup=false;
  uint8_t address[4]={};
  char label[48]="Wi-Fi not configured";
  char program[4096]={};
  bool programPending=false;
  char queued[160]={};
  char outputs[48]={};
  char matrixHex[25]={};
  bool inputs[2]={}, inputsChanged=false;
  UiControl ui[8]={};
  uint8_t uiCount=0;
  char pulseQueue[8][4]={};
  uint8_t pulseCount=0;
  char lastPulseId[4]={};
  unsigned long lastPulseAt=0;
  uint8_t pendingSlot=0;
  int16_t pendingValue=0;
  bool pendingVar=false;
  bool pendingKnob=false;
  int16_t pendingKnobValue=0;
  bool haveKnobValue=false;
  int16_t knobValue=0;
  bool programRunning=false;
  const char* appName="";
  const char* pageName="home";
  bool screenOn=false;
  void stopRadio();
  void startServer();
  void stopServer();
  void rememberIp(IPAddress ip);
  void serve(Settings& s);
  void cors(WiFiClient& c,int code,const char* text,const char* type,const char* origin,bool privateNetwork);
  void sendStatus(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork);
  void sendHome(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork,const char* note);
  void sendRun(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork);
  void sendEditor(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork);
  bool applyBody(Settings& s,const char* body);
  void loadStoredProgram();
  void saveStoredProgram();
  void storeMessage(const char* body);
public:
  void begin(const Settings& s);
  void tick(Settings& s,bool allowConnect,bool allowHttp,const char* page,const char* app,bool hasScreen);
  void queueCommand(const char* text);
  void startSetup();
  void useSaved();
  bool setCredentials(Settings& s,const char* ssid,const char* password);
  void forget(Settings& s);
  bool setupMode() const { return setup; }
  const char* status() const { return label; }
  bool connected() const { return online; }
  const uint8_t* ip() const { return (online||setup)?address:nullptr; }
  void matrixLabel(char* out,size_t size);
  const char* message() const { return programPending?program:""; }
  void clearMessage() { programPending=false; }
  const char* storedProgram() const { return program; }
  const char* pendingCommand() const { return queued; }
  void clearCommand() { queued[0]=0; }
  void setIo(const char* outText,const char* hex);
  bool input(uint8_t i) const { return i<2 && inputs[i]; }
  void setInput(uint8_t i,bool on) { if(i<2) { inputs[i]=on; inputsChanged=true; } }
  void toggleInput(uint8_t i) { if(i<2) { inputs[i]=!inputs[i]; inputsChanged=true; } }
  bool takeInputsChanged() { bool d=inputsChanged; inputsChanged=false; return d; }
  void setRunning(bool on) { programRunning=on; if(!on) { uiCount=0; pulseCount=0; } }
  bool running() const { return programRunning; }
  void setUi(const UiControl* w,uint8_t n);
  const UiControl* widgets() const { return ui; }
  uint8_t widgetCount() const { return uiCount; }
  void queuePulse(const char* id);
  bool takePulse(char* id,size_t size);
  void queueVar(uint8_t slot,int16_t value);
  bool takeVar(uint8_t& slot,int16_t& value);
  void queueKnob(int16_t value) { pendingKnob=true; pendingKnobValue=value; }
  bool takeKnob(int16_t& value) {
    if(!pendingKnob) return false;
    value=pendingKnobValue; pendingKnob=false; return true;
  }
  void setKnob(bool has,int16_t value) { haveKnobValue=has; knobValue=value; }
};
