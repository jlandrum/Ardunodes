#include "Network.h"
#include "HttpParse.h"
#include <ctype.h>
#include <EEPROM.h>
#include <stdio.h>
#include <string.h>
namespace {
const int kProgramEeprom=256;
const uint32_t kProgramMagic=0x41525047ul;
const uint16_t kProgramEepromMax=2048;
uint32_t programHash(const char* text,size_t n) {
  uint32_t hash=2166136261u;
  for(size_t i=0;i<n;++i) { hash^=(uint8_t)text[i]; hash*=16777619u; }
  return hash;
}
void spliceHex(char* json,size_t cap,const char* hex) {
  if(!json||!hex||!cap) return;
  char* key=strstr(json,"\"hex\"");
  if(!key) {
    snprintf(json,cap,"{\"kind\":\"asm\",\"hex\":\"%s\"}",hex);
    return;
  }
  char* q1=strchr(key+5,'"');
  if(!q1) return;
  char* q2=strchr(q1+1,'"');
  if(!q2) return;
  const size_t oldLen=size_t(q2-(q1+1));
  const size_t newLen=strlen(hex);
  const size_t tailLen=strlen(q2);
  const size_t headLen=size_t((q1+1)-json);
  if(headLen+newLen+tailLen>=cap) return;
  if(newLen!=oldLen) memmove(q1+1+newLen,q2,tailLen+1);
  memcpy(q1+1,hex,newLen);
}
}
namespace {
bool startsWithIgnoreCase(const char* line,const char* prefix) {
  while(*prefix) {
    if(tolower(*line++)!=tolower(*prefix++)) return false;
  }
  return true;
}
const char* headerValue(const char* line) {
  const char* p=strchr(line,':');
  if(!p) return "";
  ++p;
  while(*p==' '||*p=='\t') ++p;
  return p;
}
bool readLine(WiFiClient& c,char* buf,size_t size,unsigned long deadline) {
  size_t n=0;
  while(millis()<deadline) {
    if(!c.connected()) break;
    if(!c.available()) { delay(1); continue; }
    const char ch=c.read();
    if(ch=='\r') continue;
    if(ch=='\n') { buf[n]=0; return true; }
    if(n+1<size) buf[n++]=ch;
  }
  buf[n]=0;
  return false;
}
}
void Network::stopRadio() {
  stopServer();
  if(radioUsed) {
    WiFi.disconnect();
    WiFi.end();
    delay(500);
  }
  attempted=false; online=false; polled=false;
}
void Network::startServer() {
  if(!serverOn) { server.begin(80); serverOn=true; }
}
void Network::stopServer() {
  if(serverOn) { server.end(); serverOn=false; }
}
void Network::rememberIp(IPAddress ip) {
  for(int i=0;i<4;++i) address[i]=ip[i];
}
void Network::cors(WiFiClient& c,int code,const char* text,const char* type,const char* origin,bool privateNetwork) {
  c.print(F("HTTP/1.1 ")); c.print(code); c.print(' '); c.println(text);
  c.print(F("Content-Type: ")); c.println(type);
  c.println(F("Connection: close"));
  c.println(F("Cache-Control: no-store"));
  c.print(F("Access-Control-Allow-Origin: "));
  c.println(origin && origin[0]?origin:"*");
  if(origin && origin[0]) c.println(F("Vary: Origin"));
  c.println(F("Access-Control-Allow-Methods: GET, POST, OPTIONS"));
  c.println(F("Access-Control-Allow-Headers: Content-Type, Authorization, X-Requested-With"));
  c.println(F("Access-Control-Max-Age: 86400"));
  if(privateNetwork) c.println(F("Access-Control-Allow-Private-Network: true"));
  c.println(F("Cross-Origin-Resource-Policy: cross-origin"));
  c.println(F("Content-Security-Policy: frame-ancestors *"));
  c.println();
}
void Network::sendStatus(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork) {
  char ssid[80]; jsonEscape(s.ssid,ssid,sizeof(ssid));
  char ip[16]="";
  if(online||setup) snprintf(ip,sizeof(ip),"%u.%u.%u.%u",address[0],address[1],address[2],address[3]);
  cors(c,200,"OK","application/json",origin,privateNetwork);
  c.print(F("{\"device\":\"ardunodes\",\"mode\":\""));
  c.print(setup?"setup":(online?"station":"offline"));
  c.print(F("\",\"ip\":\"")); c.print(ip);
  c.print(F("\",\"ssid\":\"")); c.print(ssid);
  c.print(F("\",\"page\":\"")); c.print(pageName);
  c.print(F("\",\"app\":\"")); c.print(appName);
  c.print(F("\",\"screen\":")); c.print(screenOn?"true":"false");
  c.print(F(",\"editor\":\""));
  char editor[160]; jsonEscape(s.editorUrl,editor,sizeof(editor)); c.print(editor);
  c.print(F("\",\"running\":")); c.print(programRunning?"true":"false");
  c.print(F(",\"message\":\""));
  if(program[0] && strlen(program)<80) { char msg[160]; jsonEscape(program,msg,sizeof(msg)); c.print(msg); }
  char outText[80]; jsonEscape(outputs,outText,sizeof(outText));
  c.print(F("\",\"out\":\"")); c.print(outText);
  c.print(F("\",\"in\":[")); c.print(inputs[0]?"true":"false"); c.print(','); c.print(inputs[1]?"true":"false");
  c.print(F("],\"ui\":["));
  for(uint8_t i=0;i<uiCount;++i) {
    if(i) c.print(',');
    char lab[32]; jsonEscape(ui[i].label,lab,sizeof(lab));
    c.print(F("{\"id\":\"")); c.print(ui[i].id);
    c.print(F("\",\"type\":\"button\",\"label\":\"")); c.print(lab);
    c.print(F("\",\"on\":")); c.print(ui[i].on?"true":"false"); c.print('}');
  }
  c.print(F("],\"matrix\":\"")); c.print(matrixHex);
  c.print('"');
  if(haveKnobValue) { c.print(F(",\"knob\":")); c.print(knobValue); }
  c.println('}');
}
void Network::setUi(const UiControl* w,uint8_t n) {
  uiCount=n<8?n:8;
  if(w) memcpy(ui,w,uiCount*sizeof(UiControl));
}
void Network::queuePulse(const char* id) {
  if(!id||!id[0]||pulseCount>=8) return;
  if(!strcmp(lastPulseId,id) && millis()-lastPulseAt<350) return;
  strncpy(lastPulseId,id,3); lastPulseId[3]=0; lastPulseAt=millis();
  strncpy(pulseQueue[pulseCount],id,3); pulseQueue[pulseCount][3]=0; ++pulseCount;
}
void Network::queueVar(uint8_t slot,int16_t value) {
  if(!slot||slot>8) return;
  pendingSlot=slot; pendingValue=value; pendingVar=true;
}
bool Network::takeVar(uint8_t& slot,int16_t& value) {
  if(!pendingVar) return false;
  slot=pendingSlot; value=pendingValue; pendingVar=false;
  return true;
}
bool Network::takePulse(char* id,size_t size) {
  if(!pulseCount||!id||!size) return false;
  strncpy(id,pulseQueue[0],size-1); id[size-1]=0;
  --pulseCount;
  memmove(pulseQueue,pulseQueue+1,pulseCount*sizeof(pulseQueue[0]));
  return true;
}
void Network::setIo(const char* outText,const char* hex) {
  if(outText) { strncpy(outputs,outText,sizeof(outputs)-1); outputs[sizeof(outputs)-1]=0; }
  if(hex) { strncpy(matrixHex,hex,sizeof(matrixHex)-1); matrixHex[sizeof(matrixHex)-1]=0; }
}
void Network::queueCommand(const char* text) {
  if(!text) { queued[0]=0; return; }
  while(*text==' '||*text=='\n'||*text=='\r'||*text=='\t') ++text;
  strncpy(queued,text,sizeof(queued)-1); queued[sizeof(queued)-1]=0;
  size_t n=strlen(queued);
  while(n && (queued[n-1]==' '||queued[n-1]=='\n'||queued[n-1]=='\r'||queued[n-1]=='\t')) queued[--n]=0;
}
void Network::sendHome(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork,const char* note) {
  if(programRunning) { sendRun(c,s,origin,privateNetwork); return; }
  cors(c,200,"OK","text/html; charset=utf-8",origin,privateNetwork);
  c.println(F("<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content=\"width=device-width,initial-scale=1\">"
    "<title>Ardunodes</title><style>"
    "body{margin:0;background:#081530;color:#f4fbff;font-family:system-ui,sans-serif;}"
    "main{max-width:26rem;margin:0 auto;padding:1.2rem 1.1rem 2.5rem;}"
    "h1{font-size:2.1rem;margin:.2rem 0 .4rem;letter-spacing:-.03em;}"
    "p{line-height:1.35;}"
    ".status{background:#12305c;border-radius:1.1rem;padding:.9rem 1rem;margin:1rem 0 1.2rem;font-size:1.05rem;}"
    ".btn{display:block;width:100%;box-sizing:border-box;text-align:center;text-decoration:none;border:0;border-radius:1.2rem;"
    "padding:1.05rem .8rem;margin:.65rem 0;font-size:1.45rem;font-weight:800;cursor:pointer;}"
    ".editor{background:#ffc43d;color:#14110a;}.draw{background:#3ee0ff;color:#08202a;}"
    ".wifi{background:#7dffb3;color:#062016;}.ghost{background:#1a335f;color:#d7ecff;font-size:1.05rem;padding:.7rem;}"
    "input,button.small{font-size:1.15rem;width:100%;box-sizing:border-box;border-radius:.8rem;border:0;padding:.7rem;margin:.35rem 0;}"
    "details{margin-top:1.6rem;background:#0d2144;border-radius:1rem;padding:.4rem .9rem 1rem;}"
    "summary{font-size:1.05rem;padding:.7rem 0;cursor:pointer;}"
    "</style><body><main><h1>Ardunodes</h1>"));
  c.print(F("<div class=status>"));
  if(setup) c.println(F("Hi! Join the <b>Ardunodes</b> Wi-Fi, then type your home network below."));
  else if(online) { c.print(F("I'm online at <b>")); c.print(note); c.println(F("</b>")); }
  else { c.print(note && note[0]?note:"Looking for Wi-Fi…"); c.println(); }
  c.println(F("</div>"));
  if(setup) {
    c.println(F("<form method=post action=/api/wifi>"
      "<p><input name=ssid required maxlength=32 placeholder=\"Home Wi-Fi name\"></p>"
      "<p><input name=password type=password maxlength=63 placeholder=\"Password\"></p>"
      "<button class=\"btn wifi\" type=submit>Connect</button></form>"));
  } else {
    c.println(F("<a class=\"btn editor\" href=/editor>Make programs</a>"
      "<form method=post action=/api/command>"
      "<button class=\"btn draw\" name=command value=demo>Draw</button>"
      "<button class=\"btn ghost\" name=command value=load>Open my last drawing</button></form>"));
  }
  c.println(F("<details><summary>Grown-up settings</summary>"
    "<form method=post action=/api/editor><p>Editor files URL (local now, GitHub Pages later)</p>"
    "<input name=url maxlength=96 placeholder=\"https://you.github.io/ardunodes-editor\">"));
  if(s.editorUrl[0]) { c.print(F("<p>Now: ")); char esc[128]; htmlAttrEscape(s.editorUrl,esc,sizeof(esc)); c.print(esc); c.println(F("</p>")); }
  c.println(F("<button class=\"btn ghost small\" type=submit>Save editor URL</button></form>"
    "<form method=post action=/api/command>"
    "<button class=\"btn ghost\" name=command value=setup>Start Wi-Fi hotspot</button>"
    "<button class=\"btn ghost\" name=command value=wifi-clear>Forget Wi-Fi</button>"
    "<button class=\"btn ghost\" name=command value=matrix-code>Lights: secret code</button>"
    "<button class=\"btn ghost\" name=command value=matrix-text>Lights: scrolling IP</button>"
    "<button class=\"btn ghost\" name=command value=stop>Go home on the board</button></form></details>"
    "</main></body></html>"));
}
void Network::sendRun(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork) {
  (void)s;
  cors(c,200,"OK","text/html; charset=utf-8",origin,privateNetwork);
  c.println(F("<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content=\"width=device-width,initial-scale=1\">"
    "<title>Running</title><style>"
    "body{margin:0;background:#081530;color:#f4fbff;font-family:system-ui,sans-serif;}"
    "main{max-width:26rem;margin:0 auto;padding:1.2rem 1.1rem 2.5rem;}"
    "h1{font-size:2.1rem;margin:.2rem 0 .4rem;}"
    ".out{font-size:1.8rem;font-weight:800;min-height:2rem;}"
    ".btn{display:block;width:100%;box-sizing:border-box;text-align:center;border:0;border-radius:1.2rem;"
    "padding:1.05rem .8rem;margin:.65rem 0;font-size:1.45rem;font-weight:800;cursor:pointer;background:#ffc43d;color:#14110a;}"
    ".btn.on{background:#7dffb3;color:#062016;}"
    ".ghost{background:#1a335f;color:#d7ecff;font-size:1.05rem;}"
    "canvas{display:block;width:100%;max-width:240px;background:#081018;border-radius:.6rem;margin:1rem 0;}"
    "a{color:#ffc43d;}</style><body><main><h1>Running</h1><p class=out id=out></p><div id=ui></div>"
    "<canvas id=matrix width=240 height=160></canvas>"
    "<form method=post action=/api/command><button class=\"btn ghost\" name=command value=stop>Stop</button></form>"
    "<p><a href=/editor>Edit program</a></p></main>"
    "<script>"
    "function draw(h){var c=document.getElementById('matrix').getContext('2d');c.fillStyle='#081018';c.fillRect(0,0,240,160);"
    "var b=[],i;String(h||'').split('').forEach(function(ch){var n=parseInt(ch,16)||0;b.push((n>>3)&1,(n>>2)&1,(n>>1)&1,n&1)});"
    "for(var r=0;r<8;r++)for(var col=0;col<12;col++){c.fillStyle=b[r*12+col]?'#3ee0ff':'#1a2738';c.fillRect(col*20,r*20,18,18)}}"
    "function paint(s){document.getElementById('out').textContent=s.out||'';var u=document.getElementById('ui');u.innerHTML='';"
    "(s.ui||[]).forEach(function(w){var b=document.createElement('button');b.className='btn'+(w.on?' on':'');b.textContent=w.label||('Button '+w.id);"
    "b.onclick=function(){fetch('/api/input',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({id:w.id})}).then(function(r){return r.json()}).then(paint)};"
    "u.appendChild(b)});draw(s.matrix)}"
    "function poll(){fetch('/api/status').then(function(r){return r.json()}).then(function(s){if(!s.running)location.reload();else paint(s)}).catch(function(){})}"
    "poll();setInterval(poll,250);"
    "</script></body></html>"));
}
void Network::sendEditor(WiFiClient& c,const Settings& s,const char* origin,bool privateNetwork) {
  cors(c,200,"OK","text/html; charset=utf-8",origin,privateNetwork);
  c.println(F("<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content=\"width=device-width,initial-scale=1\">"
    "<title>Make programs</title><style>html,body{height:100%;margin:0;background:#081530;color:#f4fbff;font-family:system-ui,sans-serif;}"
    "a{color:#ffc43d;}</style><body>"));
  if(!s.editorUrl[0]) {
    c.println(F("<main style=\"max-width:26rem;margin:1.5rem auto;padding:1rem\"><h1>Editor isn’t set yet</h1>"
      "<p>A grown-up can paste the editor URL under Grown-up settings. That’s a local folder now, and GitHub Pages soon.</p>"
      "<p><a href=/>Back</a></p></main></body></html>"));
    return;
  }
  char esc[128]; htmlAttrEscape(s.editorUrl,esc,sizeof(esc));
  c.print(F("<p id=boot style=\"padding:1rem\">Loading editor from ")); c.print(esc); c.println(F("…</p><div id=ardunodes-editor></div>"));
  c.print(F("<link rel=stylesheet href=\"")); c.print(esc); c.println(F("/editor.css\">"));
  c.print(F("<script src=\"")); c.print(esc); c.println(F("/ardunodes-editor.js\"></script>"));
  c.println(F("</body></html>"));
}
bool Network::applyBody(Settings& s,const char* body) {
  char ssid[33]={},password[64]={};
  if(body && body[0]=='{') {
    copyJsonString(body,"ssid",ssid,sizeof(ssid));
    copyJsonString(body,"password",password,sizeof(password));
  } else {
    copyFormValue(body,"ssid",ssid,sizeof(ssid));
    copyFormValue(body,"password",password,sizeof(password));
  }
  return setCredentials(s,ssid,password);
}
void Network::loadStoredProgram() {
  uint32_t magic=0,crc=0;
  uint16_t n=0;
  EEPROM.get(kProgramEeprom,magic);
  EEPROM.get(kProgramEeprom+4,n);
  EEPROM.get(kProgramEeprom+8,crc);
  if(magic!=kProgramMagic || n==0 || n>=sizeof(program) || n>kProgramEepromMax) return;
  for(uint16_t i=0;i<n;++i) program[i]=char(EEPROM.read(kProgramEeprom+12+i));
  program[n]=0;
  if(programHash(program,n)!=crc) program[0]=0;
}
void Network::saveStoredProgram() {
  const uint16_t n=uint16_t(strlen(program));
  if(!n || n>kProgramEepromMax) return;
  const uint32_t crc=programHash(program,n);
  uint32_t oldMagic=0,oldCrc=0;
  uint16_t oldLen=0;
  EEPROM.get(kProgramEeprom,oldMagic);
  EEPROM.get(kProgramEeprom+4,oldLen);
  EEPROM.get(kProgramEeprom+8,oldCrc);
  if(oldMagic==kProgramMagic && oldLen==n && oldCrc==crc) return;
  EEPROM.put(kProgramEeprom,kProgramMagic);
  EEPROM.put(kProgramEeprom+4,n);
  uint16_t pad=0;
  EEPROM.put(kProgramEeprom+6,pad);
  EEPROM.put(kProgramEeprom+8,crc);
  for(uint16_t i=0;i<n;++i) EEPROM.update(kProgramEeprom+12+i,uint8_t(program[i]));
  EEPROM.update(kProgramEeprom+12+n,0);
}
void Network::storeMessage(const char* body) {
  if(!body||!body[0]) return;
  char hex[2049]={};
  copyJsonString(body,"hex",hex,sizeof(hex));
  const bool hasGraph=strstr(body,"\"graph\"")!=nullptr;
  if(hasGraph) {
    strncpy(program,body,sizeof(program)-1);
    program[sizeof(program)-1]=0;
  } else if(hex[0] && strstr(program,"\"graph\"")) {
    spliceHex(program,sizeof(program),hex);
  } else if(hex[0]) {
    snprintf(program,sizeof(program),"{\"kind\":\"asm\",\"hex\":\"%s\"}",hex);
  } else {
    strncpy(program,body,sizeof(program)-1);
    program[sizeof(program)-1]=0;
  }
  programPending=true;
  saveStoredProgram();
}
void Network::begin(const Settings& s) {
  loadStoredProgram();
  if(program[0]) programPending=true;
  if(s.ssid[0]) { setup=false; strcpy(label,"Wi-Fi connecting..."); }
  else {
    setup=true; pendingSetup=true;
    rememberIp(IPAddress(192,168,4,1));
    snprintf(label,sizeof(label),"Join Ardunodes @ 192.168.4.1");
  }
}
void Network::startSetup() {
  pendingSetup=false;
  stopRadio();
  radioUsed=true;
  const uint8_t st=WiFi.beginAP("Ardunodes");
  if(st!=WL_AP_LISTENING && st!=WL_AP_CONNECTED && st!=1) {
    setup=false; strcpy(label,"Setup hotspot failed"); return;
  }
  setup=true;
  IPAddress ip=WiFi.softAPIP();
  if(ip[0]==0) ip=IPAddress(192,168,4,1);
  rememberIp(ip);
  snprintf(label,sizeof(label),"Join Ardunodes @ %u.%u.%u.%u",ip[0],ip[1],ip[2],ip[3]);
  startServer();
}
void Network::useSaved() {
  pendingSetup=false; setup=false; stopRadio(); strcpy(label,"Wi-Fi connecting...");
}
bool Network::setCredentials(Settings& s,const char* ssid,const char* password) {
  if(!validWifiCredentials(ssid,password?password:"")) return false;
  memset(s.ssid,0,sizeof(s.ssid)); memset(s.password,0,sizeof(s.password));
  memcpy(s.ssid,ssid,strlen(ssid));
  if(password) memcpy(s.password,password,strlen(password));
  saveSettings(s);
  return true;
}
void Network::forget(Settings& s) {
  memset(s.ssid,0,sizeof(s.ssid)); memset(s.password,0,sizeof(s.password));
  saveSettings(s);
  startSetup();
}
void Network::matrixLabel(char* out,size_t size) {
  if(online||setup) snprintf(out,size,"IP %u.%u.%u.%u ",address[0],address[1],address[2],address[3]);
  else snprintf(out,size,"NO WIFI ");
}
void Network::serve(Settings& s) {
  WiFiClient client=server.available();
  if(!client) return;
  unsigned long deadline=millis()+400;
  char line[256],method[8]={},path[96]={},origin[128]={};
  bool privateNetwork=false; int contentLength=0;
  if(!readLine(client,line,sizeof(line),deadline)) { client.stop(); return; }
  sscanf(line,"%7s %95s",method,path);
  while(readLine(client,line,sizeof(line),deadline)) {
    if(!line[0]) break;
    if(startsWithIgnoreCase(line,"Origin:")) {
      strncpy(origin,headerValue(line),sizeof(origin)-1);
    } else if(startsWithIgnoreCase(line,"Content-Length:")) {
      contentLength=atoi(headerValue(line));
    } else if(startsWithIgnoreCase(line,"Access-Control-Request-Private-Network:")) {
      privateNetwork=startsWithIgnoreCase(headerValue(line),"true");
    }
  }
  static char body[4096];
  body[0]=0;
  if(contentLength<0) contentLength=0;
  if(contentLength>(int)sizeof(body)-1) {
    cors(client,413,"Payload Too Large","text/plain",origin,privateNetwork);
    client.println(F("too large")); client.stop(); return;
  }
  if(!strcmp(method,"POST") && contentLength>0) deadline=millis()+2000;
  size_t got=0;
  while(got<(size_t)contentLength && millis()<deadline) {
    if(!client.connected()) break;
    if(!client.available()) { delay(1); continue; }
    body[got++]=char(client.read());
  }
  body[got]=0;
  if(!strcmp(method,"OPTIONS")) {
    cors(client,204,"No Content","text/plain",origin,privateNetwork);
  } else if(pathIs(path,"/api/status") && !strcmp(method,"GET")) {
    sendStatus(client,s,origin,privateNetwork);
  } else if(pathIs(path,"/api/message") && !strcmp(method,"GET")) {
    sendStatus(client,s,origin,privateNetwork);
  } else if(pathIs(path,"/api/program") && !strcmp(method,"GET")) {
    cors(client,200,"OK","application/json",origin,privateNetwork);
    if(program[0]) client.println(program);
    else client.println(F("{\"kind\":\"asm\"}"));
  } else if(pathIs(path,"/api/message") && !strcmp(method,"POST")) {
    if(contentLength && got<(size_t)contentLength) {
      cors(client,408,"Request Timeout","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":false,\"error\":\"truncated\"}"));
    } else {
      storeMessage(body);
      cors(client,200,"OK","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":true}"));
      Serial.println("Editor message received.");
    }
  } else if(pathIs(path,"/api/input") && !strcmp(method,"POST")) {
    char id[4]={};
    long knob=0;
    if(body[0]=='{') copyJsonString(body,"id",id,sizeof(id));
    if(copyJsonNumber(body,"value",&knob) && strstr(body,"\"value\"")) {
      queueKnob(int16_t(knob));
    } else if(id[0]) queuePulse(id);
    else {
      const uint8_t i=(strstr(body,"\"index\":1")||strstr(body,"index=1"))?1:0;
      if(uiCount) {
        if(i<uiCount) queuePulse(ui[i].id);
      } else if(strstr(body,"toggle")||strstr(body,"\"toggle\":true")) toggleInput(i);
      else setInput(i, strstr(body,"true")||strstr(body,"value=1")||strstr(body,"\"value\":\"1\""));
    }
    sendStatus(client,s,origin,privateNetwork);
  } else if(pathIs(path,"/api/var") && !strcmp(method,"POST")) {
    long slot=0,value=0;
    copyJsonNumber(body,"var",&slot);
    if(!slot) copyJsonNumber(body,"slot",&slot);
    copyJsonNumber(body,"value",&value);
    if(slot<1||slot>8||value<0||value>255) {
      cors(client,400,"Bad Request","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":false}"));
    } else {
      queueVar(uint8_t(slot),int16_t(value));
      cors(client,200,"OK","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":true}"));
    }
  } else if(pathIs(path,"/api/command") && !strcmp(method,"POST")) {
    char next[160]={};
    if(body[0]=='{') copyJsonString(body,"command",next,sizeof(next));
    else if(!copyFormValue(body,"command",next,sizeof(next))) strncpy(next,body,sizeof(next)-1);
    queueCommand(next);
    if(!queued[0]) {
      cors(client,400,"Bad Request","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":false,\"error\":\"missing command\"}"));
    } else if(body[0]=='{') {
      cors(client,200,"OK","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":true}"));
    } else sendHome(client,s,origin,privateNetwork,status());
  } else if(pathIs(path,"/api/editor") && !strcmp(method,"POST")) {
    char url[97]={};
    if(body[0]=='{') copyJsonString(body,"url",url,sizeof(url));
    else copyFormValue(body,"url",url,sizeof(url));
    if(!setEditorUrl(s,url)) {
      cors(client,400,"Bad Request","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":false,\"error\":\"http(s) URL, max 96 characters\"}"));
    } else sendHome(client,s,origin,privateNetwork,status());
  } else if(pathIs(path,"/api/wifi") && !strcmp(method,"POST")) {
    if(!applyBody(s,body)) {
      cors(client,400,"Bad Request","application/json",origin,privateNetwork);
      client.println(F("{\"ok\":false,\"error\":\"ssid 1-32, password 8-63 or empty\"}"));
      client.stop(); return;
    }
    cors(client,200,"OK","text/html; charset=utf-8",origin,privateNetwork);
    client.println(F("<!doctype html><meta name=viewport content=\"width=device-width,initial-scale=1\">"
      "<body style=\"font-family:system-ui,sans-serif;background:#081530;color:#f4fbff;max-width:26rem;margin:1.5em auto;padding:1rem\">"
      "<h1>Nice!</h1><p>Switch this phone back to your home Wi-Fi. Then open the numbers on the board (or its lights).</p>"
      "<p>Tap <b>Make programs</b> when you get there.</p></body>"));
    client.stop();
    useSaved();
    return;
  } else if(!strcmp(method,"GET") && pathIs(path,"/editor")) {
    sendEditor(client,s,origin,privateNetwork);
  } else if(!strcmp(method,"GET")) {
    sendHome(client,s,origin,privateNetwork,status());
  } else {
    cors(client,404,"Not Found","application/json",origin,privateNetwork);
    client.println(F("{\"ok\":false}"));
  }
  client.stop();
}
void Network::tick(Settings& s,bool allowConnect,bool allowHttp,const char* page,const char* app,bool hasScreen) {
  pageName=page?page:"home"; appName=app?app:""; screenOn=hasScreen;
  if(pendingSetup) startSetup();
  if(allowHttp && serverOn) serve(s);
  if(polled && millis()-lastPoll<500) return;
  polled=true; lastPoll=millis();
  if(setup) {
    const uint8_t st=WiFi.status();
    if(st!=WL_AP_LISTENING && st!=WL_AP_CONNECTED) {
      snprintf(label,sizeof(label),"Join Ardunodes @ %u.%u.%u.%u",address[0],address[1],address[2],address[3]);
    }
    return;
  }
  online=WiFi.status()==WL_CONNECTED;
  if(online) {
    rememberIp(WiFi.localIP());
    snprintf(label,sizeof(label),"%u.%u.%u.%u",address[0],address[1],address[2],address[3]);
    startServer();
    return;
  }
  stopServer();
  if(!s.ssid[0]) { strcpy(label,"Wi-Fi not configured"); return; }
  strcpy(label,"Wi-Fi connecting...");
  if(allowConnect && (!attempted || millis()-lastAttempt>=30000)) {
    attempted=true; lastAttempt=millis(); radioUsed=true;
    WiFi.setTimeout(1000);
    if(s.password[0]) WiFi.begin(s.ssid,s.password); else WiFi.begin(s.ssid);
  }
}
