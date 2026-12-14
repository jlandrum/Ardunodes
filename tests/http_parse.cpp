#include "HttpParse.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main() {
  char decoded[32]; strcpy(decoded,"hello+world%21"); urlDecodeInPlace(decoded);
  assert(!strcmp(decoded,"hello world!"));
  char ssid[33]={},password[64]={};
  assert(copyFormValue("ssid=Home%20Net&password=secret12","ssid",ssid,sizeof(ssid)));
  assert(copyFormValue("ssid=Home%20Net&password=secret12","password",password,sizeof(password)));
  assert(!strcmp(ssid,"Home Net") && !strcmp(password,"secret12"));
  assert(copyJsonString("{\"password\":\"secret12\",\"ssid\":\"Cafe\"}","ssid",ssid,sizeof(ssid)));
  assert(copyJsonString("{\"password\":\"secret12\",\"ssid\":\"Cafe\"}","password",password,sizeof(password)));
  assert(!strcmp(ssid,"Cafe") && !strcmp(password,"secret12"));
  char escaped[16]; jsonEscape("a\"b\\c",escaped,sizeof(escaped));
  assert(!strcmp(escaped,"a\\\"b\\\\c"));
  char cmd[16]={};
  assert(copyFormValue("command=demo","command",cmd,sizeof(cmd)) && !strcmp(cmd,"demo"));
  assert(copyJsonString("{\"command\":\"stop\"}","command",cmd,sizeof(cmd)) && !strcmp(cmd,"stop"));
  assert(pathIs("/api/status","/api/status") && pathIs("/api/status?x=1","/api/status"));
  assert(!pathIs("/api/statusx","/api/status"));
  assert(validWifiCredentials("net","password") && validWifiCredentials("net",""));
  assert(!validWifiCredentials("","password") && !validWifiCredentials("net","short"));
  char url[32]; strcpy(url,"http://192.168.1.10:8765/"); trimTrailingSlash(url);
  assert(!strcmp(url,"http://192.168.1.10:8765"));
  assert(validEditorUrl("") && validEditorUrl("http://192.168.1.10:8765"));
  assert(validEditorUrl("https://you.github.io/ardunodes-editor"));
  assert(!validEditorUrl("ftp://x") && !validEditorUrl("http://x/\"q") && !validEditorUrl("http://x space"));
  ProgramStep steps[4];
  const char* program="{\"kind\":\"program\",\"steps\":[{\"op\":\"hello\"},{\"op\":\"command\",\"value\":\"demo\"}]}";
  assert(parseProgramSteps(program,steps,4)==2);
  assert(steps[0].op==ProgramHello && steps[1].op==ProgramCommand && !strcmp(steps[1].command,"demo"));
  uint8_t frame[8][12]={{0}}; frame[0][0]=1; frame[0][1]=1; frame[0][2]=1; frame[0][3]=1;
  char hex[25]; packMatrixHex(frame,hex,sizeof(hex));
  assert(hex[0]=='F');
  std::cout << "HTTP parse and Wi-Fi credential checks passed.\n";
}
