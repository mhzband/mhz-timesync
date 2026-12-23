#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <stdio.h>

// Split in place, preserving empty NMEA fields.
inline int fields(char *s,char **f,int cap){
  if(*s!='$')return 0;
  char *end=strchr(s,'*');
  if(!end || strlen(end)!=3 || !isxdigit(end[1]) || !isxdigit(end[2]))return 0;
  uint8_t sum=0;
  for(char *p=s+1;p<end;p++)sum^=*p;
  if(sum!=strtoul(end+1,nullptr,16))return 0;
  *end=0; int n=1; f[0]=s;
  for(;*s && n<cap;s++)if(*s==','){*s=0;f[n++]=s+1;}
  return n;
}
inline int pairNum(const char *p){return (p[0]-48)*10+p[1]-48;}
inline uint32_t rmcTime(char **f,int n){
  if(n<10 || strcmp(f[2],"A"))return 0;
  const char *t=f[1],*d=f[9];
  if(strlen(d)!=6 || strlen(t)<6)return 0;
  for(int i=0;i<6;i++)if(!isdigit(t[i])||!isdigit(d[i]))return 0;
  if(t[6] && (t[6]!='.' || !t[7] || strspn(t+7,"0")!=strlen(t+7)))return 0;
  int y=2000+pairNum(d+4),m=pairNum(d+2),day=pairNum(d);
  int h=pairNum(t),mi=pairNum(t+2),s=pairNum(t+4);
  const int md[]={31,28,31,30,31,30,31,31,30,31,30,31};
  if(y<2020||y>2037||m<1||m>12||day<1||day>md[m-1]+(m==2&&y%4==0)||h>23||mi>59||s>59)return 0;
  uint32_t days=day-1;
  for(int a=1970;a<y;a++)days+=365+(a%4==0);
  for(int a=1;a<m;a++)days+=md[a-1]+(a==2&&y%4==0);
  return days*86400+h*3600+mi*60+s;
}
struct Pulse {int64_t us,interval;uint32_t id;};
inline bool pulseOK(Pulse p,int64_t now){
  return p.id && p.interval>=990000 && p.interval<=1010000 && now>=p.us && now-p.us<1250000;
}
struct Timebase {
  Pulse anchor{};
  int64_t last=0;
  uint32_t epoch=0, streak=0;
  void ingest(uint32_t raw,int offset,Pulse p,int64_t now){
    if(!raw){last=0;streak=0;return;}
    last=now;
    if(!pulseOK(p,now)||now-p.us>=1000000){streak=0;return;}
    uint32_t sec=raw+offset;
    if(p.id==anchor.id && sec==epoch)return;
    bool continuous=p.id==anchor.id+1 && sec==epoch+1 && p.us-anchor.us>=990000 && p.us-anchor.us<=1010000;
    streak=continuous && streak ? (streak<3?streak+1:3):1;
    epoch=sec;anchor=p;
  }
  bool gpsOK(int64_t now)const{return last && now-last<2500000;}
  bool ready(Pulse p,int64_t now)const{
    return streak>=3 && gpsOK(now) && pulseOK(p,now) && p.id-anchor.id<=1 && now-anchor.us<2000000;
  }
  int64_t utc(int64_t now)const{return int64_t(epoch)*1000000+now-anchor.us;}
};
inline void put32(uint8_t *b,uint32_t x){for(int i=3;i>=0;i--){b[i]=x;x>>=8;}}
inline void stamp(uint8_t *b,int64_t us){
  put32(b,us/1000000+2208988800ULL);
  put32(b+4,((uint64_t)(us%1000000)<<32)/1000000);
}

// NMEA-style sentence: payload wrapped with $ and XOR checksum.
inline int sentence(char *out,size_t cap,const char *payload){
  uint8_t sum=0;
  for(const char *p=payload;*p;p++)sum^=*p;
  return snprintf(out,cap,"$%s*%02X\r\n",payload,sum);
}
// Line read by the Windows app. link: 0 = native USB, 1 = 9600 baud UART bridge.
inline int timeLine(char *out,size_t cap,int link,int64_t utcUs,bool ready,int sat){
  char body[80];
  snprintf(body,sizeof(body),"MHZT,1,%d,%lld,%d,%d",link,(long long)(ready?utcUs:0),ready?1:0,sat);
  return sentence(out,cap,body);
}
