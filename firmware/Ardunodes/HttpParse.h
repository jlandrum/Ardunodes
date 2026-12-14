#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
inline int hexValue(char c) {
  if(c>='0'&&c<='9') return c-'0';
  if(c>='a'&&c<='f') return c-'a'+10;
  if(c>='A'&&c<='F') return c-'A'+10;
  return -1;
}
inline void urlDecodeInPlace(char* s) {
  char* w=s;
  for(char* r=s;*r;++r) {
    if(*r=='+') *w++=' ';
    else if(*r=='%' && hexValue(r[1])>=0 && hexValue(r[2])>=0) {
      *w++=char((hexValue(r[1])<<4)|hexValue(r[2]));
      r+=2;
    } else *w++=*r;
  }
  *w=0;
}
inline bool validWifiCredentials(const char* ssid,const char* password) {
  size_t sl=strlen(ssid),pl=password?strlen(password):0;
  return sl>=1 && sl<=32 && pl<=63 && (pl==0 || pl>=8);
}
inline bool pathIs(const char* path,const char* exact) {
  size_t n=strlen(exact);
  return strncmp(path,exact,n)==0 && (path[n]==0 || path[n]=='?' || path[n]==' ');
}
inline bool copyFormValue(const char* body,const char* key,char* out,size_t outSize) {
  if(!outSize) return false;
  out[0]=0;
  if(!body||!key) return false;
  const size_t keyLen=strlen(key);
  const char* p=body;
  while(p && *p) {
    if((p==body || p[-1]=='&') && strncmp(p,key,keyLen)==0 && p[keyLen]=='=') {
      p+=keyLen+1;
      const char* end=strchr(p,'&');
      size_t n=end?size_t(end-p):strlen(p);
      if(n>=outSize) n=outSize-1;
      memcpy(out,p,n); out[n]=0; urlDecodeInPlace(out); return true;
    }
    const char* amp=strchr(p,'&');
    p=amp?amp+1:nullptr;
  }
  return false;
}
inline bool copyJsonString(const char* body,const char* key,char* out,size_t outSize) {
  if(!outSize) return false;
  out[0]=0;
  if(!body||!key) return false;
  const size_t keyLen=strlen(key);
  const char* p=body;
  while((p=strchr(p,'"'))) {
    ++p;
    if(strncmp(p,key,keyLen)!=0 || p[keyLen]!='"') continue;
    p+=keyLen+1;
    while(*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    if(*p!=':') continue;
    ++p;
    while(*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    if(*p!='"') return false;
    ++p;
    size_t n=0;
    while(*p && *p!='"') {
      char c=*p++;
      if(c=='\\' && *p) {
        c=*p++;
        if(c=='n') c='\n';
        else if(c=='r') c='\r';
        else if(c=='t') c='\t';
      }
      if(n+1<outSize) out[n++]=c;
    }
    out[n]=0;
    return true;
  }
  return false;
}
inline bool copyJsonNumber(const char* body,const char* key,long* out) {
  if(!body||!key||!out) return false;
  const size_t keyLen=strlen(key);
  const char* p=body;
  while((p=strchr(p,'"'))) {
    ++p;
    if(strncmp(p,key,keyLen)!=0 || p[keyLen]!='"') continue;
    p+=keyLen+1;
    while(*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    if(*p!=':') continue;
    ++p;
    while(*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    char* end=nullptr;
    long v=strtol(p,&end,10);
    if(end==p) return false;
    *out=v;
    return true;
  }
  return false;
}
inline void jsonEscape(const char* in,char* out,size_t outSize) {
  if(!outSize) return;
  size_t n=0;
  for(;*in && n+1<outSize;++in) {
    char c=*in;
    if((c=='"'||c=='\\') && n+2<outSize) { out[n++]='\\'; out[n++]=c; }
    else if(c>=32) out[n++]=c;
  }
  out[n]=0;
}
inline void trimTrailingSlash(char* url) {
  size_t n=strlen(url);
  while(n && url[n-1]=='/') url[--n]=0;
}
inline bool validEditorUrl(const char* url) {
  if(!url) return false;
  const size_t n=strlen(url);
  if(n==0) return true;
  if(n>96) return false;
  const bool http=!strncmp(url,"http://",7), https=!strncmp(url,"https://",8);
  if(!http && !https) return false;
  const char* host=url+(http?7:8);
  if(!*host) return false;
  for(size_t i=0;i<n;++i) {
    const unsigned char c=url[i];
    if(c<=32 || c>=127) return false;
    if(c=='"' || c=='\'' || c=='<' || c=='>' || c=='\\') return false;
  }
  return true;
}
enum ProgramOp { ProgramNone=0, ProgramHello, ProgramCommand };
struct ProgramStep { ProgramOp op; char command[24]; };
inline void packMatrixHex(const uint8_t frame[8][12],char* out,size_t outSize) {
  if(!outSize) return;
  if(outSize<25) { out[0]=0; return; }
  size_t n=0; uint8_t acc=0, bits=0;
  for(int r=0;r<8;++r) for(int c=0;c<12;++c) {
    acc=(uint8_t)((acc<<1)|(frame[r][c]?1:0));
    if(++bits==4) { out[n++]="0123456789ABCDEF"[acc&15]; acc=0; bits=0; }
  }
  out[n]=0;
}
inline size_t parseProgramSteps(const char* json,ProgramStep* out,size_t maxSteps) {
  size_t n=0;
  const char* p=json?json:"";
  while(p && n<maxSteps) {
    const char* op=strstr(p,"\"op\"");
    if(!op) break;
    op=strchr(op+4,':');
    if(!op) break;
    ++op;
    while(*op==' '||*op=='\t'||*op=='"') ++op;
    ProgramStep step{};
    if(!strncmp(op,"hello",5)) step.op=ProgramHello;
    else if(!strncmp(op,"command",7)) {
      step.op=ProgramCommand;
      const char* v=strstr(op,"\"value\"");
      if(v) {
        v=strchr(v+7,'"');
        if(v) {
          ++v; size_t i=0;
          while(*v && *v!='"' && i+1<sizeof(step.command)) step.command[i++]=*v++;
          step.command[i]=0;
        }
      }
    }
    if(step.op) out[n++]=step;
    p=op+1;
  }
  return n;
}
inline void htmlAttrEscape(const char* in,char* out,size_t outSize) {
  if(!outSize) return;
  size_t n=0;
  for(;*in && n+6<outSize;++in) {
    if(*in=='&') { memcpy(out+n,"&amp;",5); n+=5; }
    else if(*in=='"') { memcpy(out+n,"&quot;",6); n+=6; }
    else if(*in=='<') { memcpy(out+n,"&lt;",4); n+=4; }
    else out[n++]=*in;
  }
  out[n]=0;
}
