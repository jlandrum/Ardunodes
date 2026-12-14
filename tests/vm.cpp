#include "Vm.h"
#include <cassert>
#include <cstdio>
#include <iostream>
int main() {
  uint8_t prog[]={
    OpBtn,1,2,'G','o',
    OpJz,1,11,0,
    OpFill,1,
    OpJmp,5,0
  };
  char hex[sizeof(prog)*2+1];
  for(size_t i=0;i<sizeof(prog);++i) snprintf(hex+i*2,3,"%02x",prog[i]);
  Vm vm;
  assert(vm.loadHex(hex));
  assert(vm.loaded && vm.widgetCount==1 && vm.widgets[0].var==1);
  assert(!strcmp(vm.widgets[0].label,"Go"));
  vm.tick();
  assert(vm.matrix[0][0]==0);
  vm.pulseVar(1);
  vm.tick();
  assert(vm.matrix[0][0]==1 && vm.matrixDirty);
  assert(vm.vars[1]==0);
  char json[256];
  snprintf(json,sizeof(json),"{\"kind\":\"asm\",\"hex\":\"%s\"}",hex);
  Vm vm2;
  assert(vm2.loadJson(json));
  vm2.pulseId("1");
  vm2.tick();
  assert(vm2.matrix[3][4]==1);
  uint8_t mtx[]={
    OpBtn,1,2,'G','o',
    OpJz,1,13,0,
    OpMtx,2,3,1,
    OpJmp,5,0
  };
  char hex2[sizeof(mtx)*2+1];
  for(size_t i=0;i<sizeof(mtx);++i) snprintf(hex2+i*2,3,"%02x",mtx[i]);
  Vm vm3;
  assert(vm3.loadHex(hex2));
  vm3.pulseVar(1);
  vm3.tick();
  assert(vm3.matrix[3][2]==1);
  uint8_t vib[]={
    OpBtn,1,2,'G','o',
    OpJz,1,13,0,
    OpVib,200,0,50,
    OpJmp,5,0
  };
  char hex3[sizeof(vib)*2+1];
  for(size_t i=0;i<sizeof(vib);++i) snprintf(hex3+i*2,3,"%02x",vib[i]);
  Vm vm4;
  assert(vm4.loadHex(hex3));
  vm4.pulseVar(1);
  vm4.tick();
  assert(vm4.vibDirty && vm4.vibMs==200 && vm4.vibPower==50);
  uint8_t mbtn[]={ OpMbtn,2, OpJmp,2,0 };
  char hex4[sizeof(mbtn)*2+1];
  for(size_t i=0;i<sizeof(mbtn);++i) snprintf(hex4+i*2,3,"%02x",mbtn[i]);
  Vm vm5;
  assert(vm5.loadHex(hex4) && vm5.widgetCount==3 && vm5.widgets[0].var==2);
  assert(vm5.widgets[1].var==3 && vm5.widgets[2].var==4);
  assert(!strcmp(vm5.widgets[0].label,"A") && !strcmp(vm5.widgets[2].label,"C"));
  uint8_t fr[]={
    OpBtn,1,2,'G','o',
    OpJz,1,22,0,
    OpFrame,
    0,0,0,0,0x02,0,0,0,0,0,0,0,
    OpJmp,5,0
  };
  char hex5[sizeof(fr)*2+1];
  for(size_t i=0;i<sizeof(fr);++i) snprintf(hex5+i*2,3,"%02x",fr[i]);
  Vm vm6;
  assert(vm6.loadHex(hex5));
  vm6.pulseVar(1);
  vm6.tick();
  assert(vm6.matrixDirty && vm6.matrix[3][2]==1);
  uint8_t txt[]={
    OpBtn,1,2,'G','o',
    OpJz,1,17,0,
    OpText,5,10,'H','E','L','L','O',
    OpJmp,5,0
  };
  char hex6[sizeof(txt)*2+1];
  for(size_t i=0;i<sizeof(txt);++i) snprintf(hex6+i*2,3,"%02x",txt[i]);
  Vm vm7;
  assert(vm7.loadHex(hex6));
  vm7.pulseVar(1);
  vm7.tick(0);
  assert(!strcmp(vm7.text,"HELLO") && vm7.textSpeed==10 && vm7.waiting && vm7.textDirty);
  vm7.tick(100);
  assert(vm7.waiting);
  vm7.tick(uint32_t(12+5*4+5)*100);
  assert(!vm7.waiting);
  uint8_t slp[]={
    OpBtn,1,2,'G','o',
    OpJz,1,16,0,
    OpFill,1,
    OpSleep,10,0,
    OpFill,0,
    OpJmp,5,0
  };
  char hex7[sizeof(slp)*2+1];
  for(size_t i=0;i<sizeof(slp);++i) snprintf(hex7+i*2,3,"%02x",slp[i]);
  Vm vm8;
  assert(vm8.loadHex(hex7));
  vm8.pulseVar(1);
  vm8.tick(0);
  assert(vm8.matrix[0][0]==1 && vm8.waiting);
  vm8.tick(5);
  assert(vm8.waiting && vm8.matrix[0][0]==1);
  vm8.tick(10);
  assert(!vm8.waiting && vm8.matrix[0][0]==0);
  uint8_t setif[]={
    OpBtn,1,2,'G','o',
    OpJz,1,23,0,
    OpSet,16,1,
    OpJz,16,21,0,
    OpFill,1,
    OpJmp,23,0,
    OpFill,0,
    OpJmp,5,0
  };
  char hex8[sizeof(setif)*2+1];
  for(size_t i=0;i<sizeof(setif);++i) snprintf(hex8+i*2,3,"%02x",setif[i]);
  Vm vm9;
  assert(vm9.loadHex(hex8));
  vm9.pulseVar(1);
  vm9.tick(0);
  assert(vm9.vars[16]==1 && vm9.matrix[0][0]==1);
  uint8_t math[]={
    OpLit,4,10,0,
    OpLit,5,3,0,
    OpAdd,6,4,5,
    OpMov,16,6,
    OpJmp,0,0
  };
  char hex9[sizeof(math)*2+1];
  for(size_t i=0;i<sizeof(math);++i) snprintf(hex9+i*2,3,"%02x",math[i]);
  Vm vm10;
  assert(vm10.loadHex(hex9));
  vm10.tick(0);
  assert(vm10.vars[4]==10 && vm10.vars[5]==3 && vm10.vars[6]==13 && vm10.vars[16]==13);
  uint8_t kn[]={ OpKnob,1, OpJmp,2,0 };
  char hex10[sizeof(kn)*2+1];
  for(size_t i=0;i<sizeof(kn);++i) snprintf(hex10+i*2,3,"%02x",kn[i]);
  Vm vm11;
  assert(vm11.loadHex(hex10));
  assert(vm11.binds[1]==BindKnob && vm11.binds[2]==BindKnobTurn && vm11.binds[3]==BindKnobPos);
  vm11.vars[3]=7;
  uint8_t copyk[]={
    OpKnob,1,
    OpMov,16,3,
    OpJmp,2,0
  };
  char hex11[sizeof(copyk)*2+1];
  for(size_t i=0;i<sizeof(copyk);++i) snprintf(hex11+i*2,3,"%02x",copyk[i]);
  Vm vm12;
  assert(vm12.loadHex(hex11));
  vm12.vars[3]=42;
  vm12.tick(0);
  assert(vm12.vars[16]==42);
  std::cout << "VM bytecode load and flow-control checks passed.\n";
}
