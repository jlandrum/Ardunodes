#include "Shell.h"
#include "HttpParse.h"
#include <string.h>
namespace { const uint16_t bg=0x0841, white=0xFFFF, cyan=0x07FF; }
void Shell::header(const char* title) {
  screen.clear(bg); screen.text(16,16,title,3,white);
}
void Shell::button(int y,const char* title,bool enabled) {
  screen.rect(16,y,screen.width()-32,44,enabled?0x0230:0x3186);
  screen.text(28,y+14,title,2,white);
}
void Shell::buttonAt(int x,int y,int w,int h,const char* title,bool lit) {
  screen.rect(x,y,w,h,lit?0x07E0:0x0230);
  screen.text(x+10,y+h/2-8,title,2,white);
}
bool Shell::buttonHit(const Touch& p,int y) const {
  return p.x>=16 && p.x<screen.width()-16 && p.y>=y && p.y<y+44;
}
bool Shell::hitRect(const Touch& p,const RunHit& r) const {
  return p.x>=r.x && p.x<r.x+r.w && p.y>=r.y && p.y<r.y+r.h;
}
void Shell::paintNetwork() {
  screen.rect(16,62,screen.width()-32,38,bg);
  screen.text(16,66,network.status(),2,cyan);
  strncpy(paintedNetwork,network.status(),sizeof(paintedNetwork)-1);
}
void Shell::paintMatrixMirror(int x,int y,int cell) {
  const uint8_t (*pixels)[12]=matrix.pixels();
  const int gap=cell>6?1:0;
  screen.rect(x-2,y-2,12*(cell+gap)+2,8*(cell+gap)+2,0x0000);
  for(int r=0;r<8;++r) for(int c=0;c<12;++c)
    screen.rect(x+c*(cell+gap),y+r*(cell+gap),cell,cell,pixels[r][c]?cyan:0x2104);
}
void Shell::home() {
  if(app) app->end(); app=nullptr;
  programScrollUntil=0; runOutput[0]=0;
  vm.clear(); network.setRunning(false); runHitCount=0; lastOnMask=0;
  page=Page::Home; header("Ardunodes"); paintNetwork();
  button(yHomePrev,settings.lastApp?"Load previous app":"No previous app saved",settings.lastApp!=0);
  button(yHomeDraw,"Open drawing demo"); button(yHomeSettings,"Settings");
  paintMatrixMirror(16,yHomeMatrix,6);
  Serial.println("Home. Commands: status, demo, load, stop, calibrate, cancel, wifi, wifi-clear, setup");
}
void Shell::settingsPage() {
  page=Page::Settings; header("Settings");
  button(yCalibrate,"Calibrate touch",screen.canCalibrate());
  button(yMatrix,settings.matrixText?"Matrix: scrolling IP":"Matrix: encoded IP");
  button(yWifiSetup,network.setupMode()?"Setup hotspot on":"Set up Wi-Fi");
  button(yWifiForget,network.setupMode()&&settings.ssid[0]?"Use saved Wi-Fi":"Forget Wi-Fi",settings.ssid[0]!=0);
  button(yBack,"Back to home");
}
void Shell::begin() {
  Serial.begin(115200); loadSettings(settings);
  screen.begin(); screen.calibrate(settings.calibration);
  matrix.begin(); modules.begin(); home(); network.begin(settings);
}
void Shell::startApp(bool previous) {
  if(previous && settings.lastApp!=1) { Serial.println("No previous app saved."); return; }
  if(app) app->end();
  if(settings.lastApp!=1) { settings.lastApp=1; saveSettings(settings); }
  page=Page::App; app=&drawing;
  header("Drawing demo");
  screen.rect(screen.width()-96,8,80,38,0x0230);
  screen.text(screen.width()-88,20,"HOME",2,white);
  app->begin(screen); Serial.println("Drawing app loaded.");
}
void Shell::drawTarget() {
  header("Touch calibration");
  screen.text(48,110,"Hold red dot until green",2,white);
  screen.text(48,146,"Then release the stylus",2,white);
  char step[24]; snprintf(step,sizeof(step),"Target %u / 4",corner+1);
  screen.text(48,182,step,2,cyan);
  screen.text(48,220,"USB: cancel to exit",2,white);
  const int x=(corner==0||corner==3)?24:screen.width()-25;
  const int y=(corner<2)?24:screen.height()-25;
  screen.dot(x,y,14,0xF800); screen.dot(x,y,2,white);
}
void Shell::startCalibration() {
  if(!screen.available() || !screen.canCalibrate()) { Serial.println("No calibratable screen in this build."); return; }
  if(app) app->end(); app=nullptr;
  page=Page::Calibration; corner=0; samples=0; sumX=sumY=0;
  waitingRelease=true; releaseSamples=0; calibrationStarted=millis();
  drawTarget(); Serial.println("Calibration started. Hold each red target until green, then release.");
}
void Shell::calibrationTick() {
  if(millis()-calibrationStarted>120000) {
    Serial.println("Calibration timed out; previous values retained."); home(); return;
  }
  Touch p{}; bool down=screen.rawTouch(p);
  if(waitingRelease) {
    releaseSamples=down?0:releaseSamples+1;
    if(releaseSamples<10) return;
    releaseSamples=0; waitingRelease=false;
    if(corner==4) {
      Calibration candidate=calibrationFromCorners(corners,24,screen.width(),screen.height());
      if(!validCalibration(candidate)) {
        Serial.println("Calibration rejected: targets too close. Previous values retained."); settingsPage(); return;
      }
      settings.calibration=candidate; saveSettings(settings); screen.calibrate(candidate);
      // Values are in the driver's landscape raw axis order.
      Serial.print("Calibration saved: "); Serial.print(candidate.x0); Serial.print(", ");
      Serial.print(candidate.x1); Serial.print(", "); Serial.print(candidate.y0); Serial.print(", "); Serial.println(candidate.y1);
      wasDown=false; settingsPage(); return;
    }
    drawTarget();
    return;
  }
  if(!down) { samples=0; sumX=sumY=0; return; }
  sumX+=p.x; sumY+=p.y;
  if(++samples<20) return;
  corners[corner]={int16_t(sumX/samples),int16_t(sumY/samples)};
  const int x=(corner==0||corner==3)?24:screen.width()-25;
  const int y=(corner<2)?24:screen.height()-25;
  screen.dot(x,y,14,0x07E0);
  ++corner; samples=0; sumX=sumY=0; waitingRelease=true; releaseSamples=0;
}
void Shell::processCommand() {
  if(strcmp(command,"status")==0) {
    Serial.print("Network: "); Serial.println(network.status());
    Serial.print("External screen: "); Serial.println(screen.available()?"enabled":"disabled");
    Serial.print("App: "); Serial.println(app?"drawing":"none");
    Serial.print("Previous app: "); Serial.println(settings.lastApp?"drawing":"none");
    Serial.print("Page: "); Serial.print("http://");
    if(const uint8_t* ip=network.ip()) {
      Serial.print(ip[0]); Serial.print('.'); Serial.print(ip[1]); Serial.print('.');
      Serial.print(ip[2]); Serial.print('.'); Serial.print(ip[3]); Serial.println("/");
    } else Serial.println("offline");
    Serial.print("Editor pack: "); Serial.println(settings.editorUrl[0]?settings.editorUrl:"(not set)");
  } else if(strcmp(command,"demo")==0) startApp(false);
  else if(strcmp(command,"load")==0) startApp(true);
  else if(strcmp(command,"stop")==0 || strcmp(command,"cancel")==0) home();
  else if(strcmp(command,"calibrate")==0) startCalibration();
  else if(strcmp(command,"setup")==0) {
    network.startSetup();
    if(page==Page::Home) paintNetwork(); else if(page==Page::Settings) settingsPage();
    Serial.println(network.status());
  } else if(strcmp(command,"matrix-code")==0 || strcmp(command,"matrix-text")==0) {
    settings.matrixText=strcmp(command,"matrix-text")==0; saveSettings(settings);
    Serial.println(settings.matrixText?"Matrix: scrolling IP":"Matrix: encoded IP");
    if(page==Page::Settings) settingsPage();
  } else if(strcmp(command,"wifi-clear")==0) {
    network.forget(settings); Serial.println("Wi-Fi credentials cleared. Join Ardunodes.");
    if(page==Page::Home) paintNetwork(); else if(page==Page::Settings) settingsPage();
  } else if(strncmp(command,"wifi ",5)==0) {
    char* ssid=command+5; char* password=strchr(ssid,'\t');
    if(password) *password++=0;
    if(!network.setCredentials(settings,ssid,password?password:"")) {
      Serial.println("Invalid Wi-Fi lengths: SSID 1-32, password 8-63 or empty."); return;
    }
    network.useSaved(); Serial.println("Wi-Fi settings saved. Connecting...");
    if(page==Page::Home) paintNetwork(); else if(page==Page::Settings) settingsPage();
  } else if(strncmp(command,"editor ",7)==0) {
    if(!setEditorUrl(settings,command+7)) {
      Serial.println("Invalid editor URL. Use http(s), max 96 characters."); return;
    }
    Serial.println("Editor URL saved.");
  } else Serial.println("Commands: status | demo | load | stop | calibrate | cancel | setup | wifi SSID<TAB>PASSWORD | wifi-clear | editor URL");
}
void Shell::serialTick() {
  // A bounded buffer avoids heap growth. Credentials are never echoed.
  for(int budget=0;budget<32 && Serial.available();++budget) {
    const char c=Serial.read();
    if(c=='\r') continue;
    if(c=='\n') {
      if(commandOverflow) Serial.println("Command too long; discarded.");
      else if(commandLength) { command[commandLength]=0; processCommand(); }
      memset(command,0,sizeof(command)); commandLength=0; commandOverflow=false;
    } else if(commandLength<sizeof(command)-1) command[commandLength++]=c;
    else commandOverflow=true;
  }
}
const char* Shell::pageName() const {
  switch(page) {
    case Page::Settings: return "settings";
    case Page::Calibration: return "calibration";
    case Page::App: return "app";
    case Page::Run: return "run";
    default: return "home";
  }
}
void Shell::syncRunUi() {
  UiControl list[8]={};
  uint8_t n=vm.widgetCount<8?vm.widgetCount:8;
  for(uint8_t i=0;i<n;++i) {
    strncpy(list[i].id,vm.widgets[i].id,sizeof(list[i].id)-1);
    strncpy(list[i].label,vm.widgets[i].label,sizeof(list[i].label)-1);
    list[i].on=vm.widgets[i].on;
  }
  network.setUi(list,n);
  network.setRunning(true);
}
void Shell::paintRun() {
  page=Page::Run;
  if(!screen.available()) return;
  screen.clear(bg);
  screen.text(16,14,"Run",3,white);
  screen.rect(screen.width()-96,8,80,38,0x0230);
  screen.text(screen.width()-88,20,"HOME",2,white);
  if(runOutput[0]) screen.text(16,48,runOutput,2,cyan);
  runHitCount=0;
  const uint8_t n=vm.widgetCount<8?vm.widgetCount:8;
  runMatrixCell=5;
  const int matrixW=12*(runMatrixCell+1)+2, matrixH=8*(runMatrixCell+1)+2;
  runMatrixX=screen.width()-16-matrixW;
  runMatrixY=56;
  const int top=n&&runOutput[0]?72:56;
  const int areaW=n?runMatrixX-28:screen.width()-32;
  if(!n) screen.text(16,top,"No button inputs",2,cyan);
  else {
    const int cols=n>3?2:1;
    const int rows=(n+cols-1)/cols;
    const int gap=8;
    int bh=44;
    const int avail=screen.height()-top-12;
    if(rows*bh+(rows-1)*gap>avail) bh=(avail-(rows-1)*gap)/rows;
    if(bh<32) bh=32;
    const int bw=(areaW-(cols-1)*gap)/cols;
    for(uint8_t i=0;i<n;++i) {
      const int col=i%cols, row=i/cols;
      const int x=16+col*(bw+gap), y=top+row*(bh+gap);
      buttonAt(x,y,bw,bh,vm.widgets[i].label,vm.widgets[i].on);
      runHits[runHitCount++]={x,y,bw,bh,vm.widgets[i].var};
    }
  }
  paintMatrixMirror(runMatrixX,runMatrixY,runMatrixCell);
}
void Shell::showRun(const char* output) {
  if(app) { app->end(); app=nullptr; }
  strncpy(runOutput,output,sizeof(runOutput)-1); runOutput[sizeof(runOutput)-1]=0;
  snprintf(programScroll,sizeof(programScroll),"%s ",output);
  programScrollUntil=millis()+60000;
  paintRun();
  Serial.print("Program output: "); Serial.println(runOutput);
}
void Shell::tickVm() {
  if(!vm.loaded) return;
  modules.tick();
  uint8_t slot=0; int16_t value=0;
  if(network.takeVar(slot,value) && slot>=1 && slot<=8)
    vm.vars[uint8_t(Vm::UserVarBase+slot-1)]=value;
  int16_t knobSim=0;
  if(network.takeKnob(knobSim)) { haveSimKnob=true; simKnob=knobSim; }
  char id[4];
  while(network.takePulse(id,sizeof(id))) vm.pulseId(id);
  bool sawKnob=false; int16_t knobNow=0;
  for(uint8_t v=0;v<Vm::VarCount;++v) {
    if(vm.binds[v]==BindMbtn) {
      const bool now=modules.button(vm.bindCh[v]);
      vm.vars[v]=now && !heldIn[v] ? 1 : 0;
      heldIn[v]=now;
    } else if(vm.binds[v]==BindKnob) {
      const bool now=modules.knobPressed();
      vm.vars[v]=now && !heldIn[v] ? 1 : 0;
      heldIn[v]=now;
    } else if(vm.binds[v]==BindKnobTurn) {
      vm.vars[v]=modules.knobMoved()?1:0;
    } else if(vm.binds[v]==BindKnobPos) {
      if(modules.knobMoved()) haveSimKnob=false;
      vm.vars[v]=haveSimKnob ? simKnob : modules.knobValue();
      sawKnob=true; knobNow=vm.vars[v];
    }
  }
  network.setKnob(sawKnob,knobNow);
  vm.tick(millis());
  if(vm.text[0]) strncpy(runOutput,vm.text,sizeof(runOutput)-1);
  if(vm.text[0]) {
    uint16_t ms=uint16_t(vm.textSpeed)*10u;
    if(ms<20) ms=20;
    const bool restart=vm.textDirty;
    vm.textDirty=false;
    if(!matrix.tick(vm.text,true,nullptr,ms,false,restart) && !vm.waiting) vm.text[0]=0;
  } else if(vm.matrixDirty) matrix.setPixels(vm.matrix);
  else matrix.hold();
  if(vm.beepFreq) modules.beep(vm.beepFreq,vm.beepMs);
  if(vm.pixDirty) modules.pixels(vm.pix[0],vm.pix[1],vm.pix[2]);
  if(vm.vibDirty) modules.vibro(vm.vibMs,vm.vibPower);
  syncRunUi();
  vm.sampleClear();
}
void Shell::runProgram(const char* json) {
  if(vm.loadJson(json)) {
    memset(heldIn,0,sizeof(heldIn));
    memset(lastUiPulse,0,sizeof(lastUiPulse));
    haveSimKnob=false; simKnob=0;
    syncRunUi();
    showRun(vm.text[0]?vm.text:"Ready");
    Serial.print("Program loaded, "); Serial.print(vm.size); Serial.println(" bytes.");
    return;
  }
  ProgramStep steps[8];
  const size_t n=parseProgramSteps(json,steps,8);
  if(!n) { Serial.println("Program had no steps."); return; }
  for(size_t i=0;i<n;++i) {
    if(steps[i].op==ProgramHello) showRun("HELLO");
    else if(steps[i].op==ProgramCommand && steps[i].command[0]) {
      strncpy(command,steps[i].command,sizeof(command)-1);
      command[sizeof(command)-1]=0;
      processCommand();
    }
  }
}
void Shell::tick() {
  serialTick();
  // STA retries wait until Home/Settings. HTTP stays up during an app so the editor can send.
  network.tick(settings,page!=Page::Calibration && app==nullptr,page!=Page::Calibration,
               pageName(),app?"drawing":"",screen.available());
  if(network.pendingCommand()[0]) {
    strncpy(command,network.pendingCommand(),sizeof(command)-1);
    command[sizeof(command)-1]=0; network.clearCommand(); processCommand();
  }
  if(network.message()[0]) {
    runProgram(network.message());
    network.clearMessage();
  }
  if(vm.loaded) {
    tickVm();
    if(page==Page::Run) {
      uint8_t mask=0;
      for(uint8_t i=0;i<vm.widgetCount && i<8;++i) if(vm.widgets[i].on) mask=uint8_t(mask|(1<<i));
      if(mask!=lastOnMask) { lastOnMask=mask; paintRun(); }
    }
  }
  char matrixText[48]; network.matrixLabel(matrixText,sizeof(matrixText));
  const bool scrolling=programScrollUntil && millis()<programScrollUntil;
  if(!scrolling) programScroll[0]=0;
  if(!vm.loaded) {
    matrix.tick(scrolling?programScroll:matrixText,app==nullptr,
                scrolling||settings.matrixText?nullptr:network.ip());
  }
  char hex[25]; packMatrixHex(matrix.pixels(),hex,sizeof(hex));
  network.setIo(runOutput,hex);
  if(page==Page::Run && network.takeInputsChanged()) paintRun();
  if(matrix.consumeDirty() && screen.available() && page!=Page::Calibration && page!=Page::App) {
    if(page==Page::Home) paintMatrixMirror(16,yHomeMatrix,6);
    else if(page==Page::Run) paintMatrixMirror(runMatrixX,runMatrixY,runMatrixCell);
    matrix.refresh();
  }
  if(page==Page::Home && millis()-lastNetworkPaint>500) {
    lastNetworkPaint=millis();
    if(strcmp(paintedNetwork,network.status())!=0) paintNetwork();
  }
  if(millis()-lastTouch<20) return;
  lastTouch=millis();
  if(page==Page::Calibration) { calibrationTick(); return; }
  Touch p{}; const bool down=screen.touch(p);
  if(down) { if(downCount<8) ++downCount; } else downCount=0;
  const bool pressed=downCount==3;
  wasDown=down;
  if(page==Page::App || page==Page::Run) {
    if(pressed && p.x>=screen.width()-96 && p.y<48) { home(); return; }
    if(page==Page::Run && pressed) {
      for(uint8_t i=0;i<runHitCount;++i) {
        if(hitRect(p,runHits[i])) {
          const uint8_t var=runHits[i].var;
          if(var<24 && millis()-lastUiPulse[var]>=400) {
            lastUiPulse[var]=millis();
            vm.pulseVar(var);
            buttonAt(runHits[i].x,runHits[i].y,runHits[i].w,runHits[i].h,
                     i<vm.widgetCount?vm.widgets[i].label:"Button",true);
          }
          break;
        }
      }
    }
    if(page==Page::App && app) app->tick(screen,down,pressed,p);
  } else if(pressed && page==Page::Home) {
    if(buttonHit(p,yHomePrev)) { if(settings.lastApp) startApp(true); }
    else if(buttonHit(p,yHomeDraw)) startApp(false);
    else if(buttonHit(p,yHomeSettings)) settingsPage();
  } else if(pressed && page==Page::Settings) {
    if(buttonHit(p,yCalibrate)) startCalibration();
    else if(buttonHit(p,yMatrix)) { settings.matrixText=!settings.matrixText; saveSettings(settings); settingsPage(); }
    else if(buttonHit(p,yWifiSetup)) { network.startSetup(); settingsPage(); }
    else if(buttonHit(p,yWifiForget)) {
      if(network.setupMode() && settings.ssid[0]) network.useSaved();
      else if(settings.ssid[0]) network.forget(settings);
      settingsPage();
    }
    else if(buttonHit(p,yBack)) home();
  }
}
