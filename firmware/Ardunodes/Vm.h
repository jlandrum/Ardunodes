#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HttpParse.h"

enum VmOp : uint8_t {
  OpHalt=0x00,
  OpBtn=0x01,
  OpMbtn=0x02,
  OpKnob=0x03,
  OpJmp=0x10,
  OpJz=0x11,
  OpJnz=0x12,
  OpSet=0x20,
  OpMtx=0x21,
  OpFill=0x22,
  OpBeep=0x23,
  OpPix=0x24,
  OpText=0x25,
  OpVib=0x26,
  OpFrame=0x27,
  OpSleep=0x28,
  OpLit=0x29,
  OpMov=0x2A,
  OpAdd=0x2B,
  OpSub=0x2C,
  OpMul=0x2D,
  OpDiv=0x2E,
  OpCmp=0x2F
};

enum VmBind : uint8_t { BindNone=0, BindBtn, BindMbtn, BindKnob, BindKnobTurn, BindKnobPos };

struct VmWidget {
  char id[4];
  char label[16];
  uint8_t var;
  bool on;
  bool pulse;
};

struct Vm {
  static const uint16_t Cap=1024;
  static const uint8_t VarCount=32;
  static const uint8_t UserVarBase=16;
  static const uint8_t WidgetMax=8;
  uint8_t code[Cap];
  uint16_t size=0, entry=0, pc=0;
  uint32_t waitUntil=0;
  bool waiting=false;
  int16_t vars[VarCount];
  VmWidget widgets[WidgetMax];
  uint8_t widgetCount=0;
  uint8_t matrix[8][12];
  char text[48];
  uint8_t textSpeed=10;
  uint16_t beepFreq=0, beepMs=0, vibMs=0;
  uint8_t pix[3], vibPower=0;
  bool pixDirty=false, matrixDirty=false, vibDirty=false, textDirty=false, loaded=false;
  uint8_t binds[VarCount];
  uint8_t bindCh[VarCount];

  void clear() {
    memset(this,0,sizeof(*this));
  }
  bool loadHex(const char* hex);
  bool loadJson(const char* json);
  void pulseVar(uint8_t var);
  void pulseId(const char* id);
  void sampleClear();
  void tick(uint32_t now=0);
};

inline int vmHexNibble(char c) {
  if(c>='0'&&c<='9') return c-'0';
  if(c>='a'&&c<='f') return c-'a'+10;
  if(c>='A'&&c<='F') return c-'A'+10;
  return -1;
}

inline uint8_t vmReadU8(const Vm& vm, uint16_t& pc) {
  return pc<vm.size ? vm.code[pc++] : 0;
}

inline uint16_t vmReadU16(const Vm& vm, uint16_t& pc) {
  uint8_t lo=vmReadU8(vm,pc), hi=vmReadU8(vm,pc);
  return uint16_t(lo | (uint16_t(hi)<<8));
}

inline int16_t vmReadI16(const Vm& vm, uint16_t& pc) {
  return int16_t(vmReadU16(vm,pc));
}

inline int16_t vmSat32(int32_t v) {
  if(v>32767) return 32767;
  if(v<-32768) return -32768;
  return int16_t(v);
}

inline int16_t vmVar(const Vm& vm, uint8_t id) {
  return id<Vm::VarCount ? vm.vars[id] : 0;
}

inline void vmSkipInit(const uint8_t* code, uint16_t size, uint16_t& pc) {
  while(pc<size) {
    const uint8_t op=code[pc];
    if(op==OpBtn) {
      if(pc+2>=size) return;
      uint8_t len=code[pc+2];
      pc=uint16_t(pc+3+len);
    } else if(op==OpMbtn || op==OpKnob) pc=uint16_t(pc+2);
    else break;
  }
}

inline bool vmDecodeInit(Vm& vm) {
  vm.widgetCount=0;
  memset(vm.binds,0,sizeof(vm.binds));
  uint16_t pc=0;
  while(pc<vm.size) {
    const uint8_t op=vm.code[pc];
    if(op==OpBtn) {
      uint8_t var=vm.code[pc+1], len=vm.code[pc+2];
      if(pc+3+len>vm.size || var>=Vm::VarCount) return false;
      if(vm.widgetCount<Vm::WidgetMax) {
        VmWidget& w=vm.widgets[vm.widgetCount++];
        snprintf(w.id,sizeof(w.id),"%u",var);
        w.var=var;
        uint8_t n=len<sizeof(w.label)-1?len:sizeof(w.label)-1;
        memcpy(w.label,vm.code+pc+3,n); w.label[n]=0;
      }
      vm.binds[var]=BindBtn;
      pc=uint16_t(pc+3+len);
    } else if(op==OpMbtn) {
      uint8_t var=vm.code[pc+1];
      if(var+2>=Vm::VarCount) return false;
      static const char names[]="ABC";
      for(uint8_t i=0;i<3;++i) {
        vm.binds[var+i]=BindMbtn;
        vm.bindCh[var+i]=i;
        if(vm.widgetCount<Vm::WidgetMax) {
          VmWidget& w=vm.widgets[vm.widgetCount++];
          snprintf(w.id,sizeof(w.id),"%u",uint8_t(var+i));
          w.var=uint8_t(var+i);
          w.label[0]=names[i]; w.label[1]=0;
        }
      }
      pc=uint16_t(pc+2);
    } else if(op==OpKnob) {
      uint8_t var=vm.code[pc+1];
      if(uint8_t(var+2)>=Vm::VarCount) return false;
      vm.binds[var]=BindKnob;
      vm.binds[var+1]=BindKnobTurn;
      vm.binds[var+2]=BindKnobPos;
      if(vm.widgetCount<Vm::WidgetMax) {
        VmWidget& w=vm.widgets[vm.widgetCount++];
        snprintf(w.id,sizeof(w.id),"%u",var);
        w.var=var;
        strncpy(w.label,"Knob",sizeof(w.label)-1);
      }
      pc=uint16_t(pc+2);
    } else break;
  }
  vm.entry=pc;
  vm.pc=pc;
  vm.waiting=false;
  vm.waitUntil=0;
  return true;
}

inline bool Vm::loadHex(const char* hex) {
  clear();
  if(!hex) return false;
  uint16_t n=0;
  const char* p=hex;
  while(*p) {
    if(*p==' '||*p=='\n'||*p=='\r'||*p=='\t') { ++p; continue; }
    int a=vmHexNibble(*p++);
    if(!*p) return false;
    int b=vmHexNibble(*p++);
    if(a<0||b<0||n>=Cap) return false;
    code[n++]=uint8_t((a<<4)|b);
  }
  size=n;
  if(!size) return false;
  if(!vmDecodeInit(*this)) { clear(); return false; }
  loaded=true;
  return true;
}

inline bool Vm::loadJson(const char* json) {
  if(!json) return false;
  if(strstr(json,"\"kind\"") && strstr(json,"\"asm\"")) {
    char hex[2049]={};
    if(!copyJsonString(json,"hex",hex,sizeof(hex))) return false;
    return loadHex(hex);
  }
  return false;
}

inline void Vm::pulseVar(uint8_t var) {
  if(var>=VarCount) return;
  vars[var]=1;
  for(uint8_t i=0;i<widgetCount;++i) if(widgets[i].var==var) { widgets[i].pulse=true; widgets[i].on=true; }
}

inline void Vm::pulseId(const char* id) {
  if(!id||!id[0]) return;
  for(uint8_t i=0;i<widgetCount;++i) {
    if(!strcmp(widgets[i].id,id)) { pulseVar(widgets[i].var); return; }
  }
  if(id[0]>='0'&&id[0]<='9') pulseVar(uint8_t(atoi(id)));
}

inline void Vm::sampleClear() {
  for(uint8_t i=0;i<widgetCount;++i) {
    widgets[i].pulse=false;
    if(binds[widgets[i].var]==BindBtn) widgets[i].on=false;
  }
  for(uint8_t v=0;v<VarCount;++v) {
    if(binds[v]==BindBtn) vars[v]=0;
  }
}

inline void Vm::tick(uint32_t now) {
  if(!loaded) return;
  beepFreq=0; beepMs=0; pixDirty=false; matrixDirty=false; vibDirty=false; vibMs=0; vibPower=0;
  if(waiting && int32_t(now-waitUntil)<0) {
    for(uint8_t i=0;i<widgetCount;++i) if(!widgets[i].pulse) widgets[i].on=vars[widgets[i].var]!=0;
    return;
  }
  waiting=false;
  uint16_t pc=this->pc;
  int steps=0;
  while(pc<size && steps++<256) {
    const uint16_t here=pc;
    const uint8_t op=vmReadU8(*this,pc);
    if(op==OpHalt) { pc=entry; break; }
    if(op==OpJmp) {
      uint16_t to=vmReadU16(*this,pc);
      pc=to;
      if(pc<=here) { this->pc=pc; break; }
      continue;
    }
    if(op==OpSleep) {
      uint16_t ms=vmReadU16(*this,pc);
      waitUntil=now+ms;
      waiting=true;
      this->pc=pc;
      return;
    }
    if(op==OpJz || op==OpJnz) {
      uint8_t var=vmReadU8(*this,pc);
      uint16_t to=vmReadU16(*this,pc);
      int16_t val=var<VarCount?vars[var]:0;
      bool take=op==OpJz?val==0:val!=0;
      if(!take && var<VarCount && binds[var]==BindBtn) vars[var]=0;
      if(take) {
        pc=to;
        if(pc<=here) break;
      }
      continue;
    }
    if(op==OpSet) {
      uint8_t var=vmReadU8(*this,pc);
      uint8_t val=vmReadU8(*this,pc);
      if(var<VarCount) vars[var]=val;
      continue;
    }
    if(op==OpLit) {
      uint8_t var=vmReadU8(*this,pc);
      int16_t val=vmReadI16(*this,pc);
      if(var<VarCount) vars[var]=val;
      continue;
    }
    if(op==OpMov) {
      uint8_t var=vmReadU8(*this,pc), src=vmReadU8(*this,pc);
      if(var<VarCount) vars[var]=vmVar(*this,src);
      continue;
    }
    if(op==OpAdd || op==OpSub || op==OpMul || op==OpDiv) {
      uint8_t var=vmReadU8(*this,pc), a=vmReadU8(*this,pc), b=vmReadU8(*this,pc);
      if(var<VarCount) {
        int32_t x=vmVar(*this,a), y=vmVar(*this,b), r=0;
        if(op==OpAdd) r=x+y;
        else if(op==OpSub) r=x-y;
        else if(op==OpMul) r=x*y;
        else r=y==0?0:x/y;
        vars[var]=vmSat32(r);
      }
      continue;
    }
    if(op==OpCmp) {
      uint8_t var=vmReadU8(*this,pc), a=vmReadU8(*this,pc), b=vmReadU8(*this,pc), cmp=vmReadU8(*this,pc);
      if(var<VarCount) {
        int16_t x=vmVar(*this,a), y=vmVar(*this,b);
        bool ok=false;
        if(cmp==0) ok=x==y;
        else if(cmp==1) ok=x!=y;
        else if(cmp==2) ok=x<y;
        else if(cmp==3) ok=x>y;
        else if(cmp==4) ok=x<=y;
        else if(cmp==5) ok=x>=y;
        vars[var]=ok?1:0;
      }
      continue;
    }
    if(op==OpMtx) {
      uint8_t x=vmReadU8(*this,pc), y=vmReadU8(*this,pc), v=vmReadU8(*this,pc);
      if(x<12 && y<8) { matrix[y][x]=v?1:0; text[0]=0; matrixDirty=true; }
      continue;
    }
    if(op==OpFill) {
      uint8_t v=vmReadU8(*this,pc);
      memset(matrix,v?1:0,sizeof(matrix));
      text[0]=0;
      matrixDirty=true;
      continue;
    }
    if(op==OpFrame) {
      uint8_t i=0;
      for(uint8_t k=0;k<12;++k) {
        uint8_t b=vmReadU8(*this,pc);
        for(int bit=7;bit>=0;--bit) {
          uint8_t r=uint8_t(i/12), c=uint8_t(i%12);
          if(r<8) matrix[r][c]=(b>>bit)&1;
          ++i;
        }
      }
      text[0]=0;
      matrixDirty=true;
      continue;
    }
    if(op==OpBeep) {
      beepFreq=vmReadU16(*this,pc);
      beepMs=vmReadU16(*this,pc);
      continue;
    }
    if(op==OpPix) {
      pix[0]=vmReadU8(*this,pc); pix[1]=vmReadU8(*this,pc); pix[2]=vmReadU8(*this,pc);
      pixDirty=true;
      continue;
    }
    if(op==OpVib) {
      vibMs=vmReadU16(*this,pc);
      vibPower=vmReadU8(*this,pc);
      vibDirty=true;
      continue;
    }
    if(op==OpText) {
      uint8_t len=vmReadU8(*this,pc);
      uint8_t spd=vmReadU8(*this,pc);
      textSpeed=spd?spd:10;
      uint8_t n=len<sizeof(text)-1?len:sizeof(text)-1;
      if(pc+len>size) break;
      memcpy(text,code+pc,n); text[n]=0;
      pc=uint16_t(pc+len);
      textDirty=true;
      uint16_t interval=uint16_t(textSpeed)*10u;
      if(interval<20) interval=20;
      uint16_t steps=uint16_t(12 + uint16_t(n)*4 + 5);
      waitUntil=now+uint32_t(steps)*interval;
      waiting=true;
      this->pc=pc;
      return;
    }
    if(op==OpBtn) {
      vmReadU8(*this,pc);
      uint8_t len=vmReadU8(*this,pc);
      pc=uint16_t(pc+len);
      continue;
    }
    if(op==OpMbtn || op==OpKnob) { vmReadU8(*this,pc); continue; }
    break;
  }
  this->pc=pc;
  for(uint8_t i=0;i<widgetCount;++i) if(!widgets[i].pulse) widgets[i].on=vars[widgets[i].var]!=0;
}
