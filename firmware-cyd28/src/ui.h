#pragma once
// Screen layout for 240x320 portrait. push() is supplied by the display driver.
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "gfx.h"
void push(int x,int y,int w,int h,const uint16_t *px);

struct View{bool online,gps,pps,ready;int sat;char utc[12],date[12],ssid[33],grid[8];bool thai;};

constexpr uint16_t rgb(int r,int g,int b){return uint16_t((r&0xF8)<<8|(g&0xFC)<<3|b>>3);}
const uint16_t BG=rgb(0,0,0),CARD=rgb(16,24,38),WHITE=rgb(255,255,255),GREY=rgb(195,206,222),LINE=rgb(43,58,87),
  GREEN=rgb(46,232,134),AMBER=rgb(255,160,51),RED=rgb(255,85,99),ORANGE=rgb(255,107,6),CYAN=rgb(25,198,240);

inline uint16_t blend(uint16_t f,uint16_t b,int a){
  int r=((f>>11)*a+(b>>11)*(15-a))/15,g=(((f>>5)&63)*a+((b>>5)&63)*(15-a))/15,bl=((f&31)*a+(b&31)*(15-a))/15;
  return uint16_t(r<<11|g<<5|bl);
}
inline void fill(int x,int y,int w,int h,uint16_t c){
  uint16_t row[240];for(int i=0;i<w;i++)row[i]=c;
  for(int j=0;j<h;j++)push(x,y+j,w,1,row);
}
inline void draw(const Bmp &m,int x,int y,uint16_t fg,uint16_t bg){
  uint16_t row[240];int stride=(m.w+1)/2,w=m.w;
  if(x<0||x>=240)return;
  if(x+w>240)w=240-x;
  for(int j=0;j<m.h;j++){
    for(int i=0;i<w;i++){uint8_t v=m.a[j*stride+i/2];row[i]=blend(fg,bg,i&1?v&15:v>>4);}
    push(x,y+j,w,1,row);
  }
}
inline void center(const Bmp &m,int cx,int y,uint16_t fg,uint16_t bg){draw(m,cx-m.w/2,y,fg,bg);}
inline const Bmp &glyph(const Bmp *const *font,unsigned char c){return *font[c>=32&&c<127?c-32:'?'-32];}
inline int textWidth(const Bmp *const *font,const char *s){int w=0;for(;*s;s++)w+=glyph(font,*s).w;return w;}
inline int text(const Bmp *const *font,const char *s,int x,int y,uint16_t fg,uint16_t bg){
  for(;*s;s++){const Bmp &m=glyph(font,*s);if(x+m.w>240)break;draw(m,x,y,fg,bg);x+=m.w;}
  return x;
}
inline void textC(const Bmp *const *font,const char *s,int cx,int y,uint16_t fg,uint16_t bg){text(font,s,cx-textWidth(font,s)/2,y,fg,bg);}
// Rounded rectangle, radius 8, filled with `in`, with a 2 px edge.
inline void card(int x,int y,int w,int h,uint16_t edge,uint16_t in){
  const int r=8,t=2;uint16_t row[240];
  for(int j=0;j<h;j++){
    for(int i=0;i<w;i++){
      int dx=i<r?r-i:i>=w-r?i-(w-r-1):0,dy=j<r?r-j:j>=h-r?j-(h-r-1):0;
      int d2=dx*dx+dy*dy;
      bool outside=dx&&dy&&d2>r*r;
      bool border=i<t||i>=w-t||j<t||j>=h-t||(dx&&dy&&d2>(r-t)*(r-t));
      row[i]=outside?BG:border?edge:in;
    }
    push(x,y+j,w,1,row);
  }
}
inline int stateOf(const View &v){return !v.online?4:v.ready?0:!v.gps?1:!v.pps?2:3;}
inline const Bmp &pick(bool thai,const Bmp &en,const Bmp &th){return thai?th:en;}
#define TR(name) pick(v.thai,en_##name,th_##name)

// Repaints only what changed since `old`; pass full=true for the first frame.
inline void render(const View &v,const View &old,bool full){
  if(full){
    fill(0,0,240,320,BG);
    draw(logo,8,2,WHITE,BG);
    for(int i=0;i<9;i++)fill(9+i*7,27,5,5,i<6?ORANGE:CYAN);
    text(asc_g,"GPS TimeSync",232-textWidth(asc_g,"GPS TimeSync"),4,WHITE,BG);
    text(asc_g,"v0.8.0",232-textWidth(asc_g,"v0.8.0"),19,GREY,BG);
    card(6,92,228,80,LINE,CARD);
    card(6,175,228,48,LINE,CARD);
    draw(TR(ft8),14,178,GREY,CARD);
    card(6,226,112,45,LINE,CARD);card(122,226,112,45,LINE,CARD);
    center(TR(grid),62,229,GREY,CARD);center(TR(sats),178,229,GREY,CARD);
  }
  int s=stateOf(v);
  if(full||s!=stateOf(old)){
    static const Bmp *title[2][5]={{&en_ready,&en_search,&en_pps,&en_check,&en_wifi},{&th_ready,&th_search,&th_pps,&th_check,&th_wifi}};
    static const Bmp *hint[2][5]={{&en_hready,&en_hsearch,&en_hpps,&en_hcheck,&en_hwifi},{&th_hready,&th_hsearch,&th_hpps,&th_hcheck,&th_hwifi}};
    uint16_t c=s==0?GREEN:s==4?RED:AMBER;
    card(6,35,228,54,c,c);
    center(*title[v.thai][s],120,37,BG,c);
    center(*hint[v.thai][s],120,68,BG,c);
  }
  // Clock: 8 cells, repaint only the characters that changed.
  for(int i=0;i<8;i++){
    if(!full&&v.utc[i]==old.utc[i])continue;
    const char *chars="0123456789:-",*p=strchr(chars,v.utc[i]);
    if(p&&*p)draw(*big_g[p-chars],12+i*27,97,WHITE,CARD);
  }
  if(full||strcmp(v.utc,old.utc)){
    bool known=v.utc[0]!='-';
    char local[12];strcpy(local,v.utc);
    if(known){int h=((local[0]-'0')*10+local[1]-'0'+7)%24;local[0]='0'+h/10;local[1]='0'+h%10;}
    const Bmp &label=TR(local);
    int x=120-(label.w+textWidth(mid_g,local))/2;
    fill(10,142,220,27,CARD);
    draw(label,x,145,WHITE,CARD);text(mid_g,local,x+label.w,142,WHITE,CARD);
    // FT8 slot: 15 s, even slots start at :00 and :30.
    int sec=known?atoi(v.utc+6):0,into=sec%15;
    fill(14,195,212,19,CARD);
    if(known){
      draw((sec/15)%2?TR(odd):TR(even),14,192,WHITE,CARD);
      char left[8];snprintf(left,sizeof(left),"%ds",15-into);
      fill(180,178,46,27,CARD);
      text(mid_g,left,226-textWidth(mid_g,left),180,WHITE,CARD);
    }else fill(180,178,46,27,CARD);
    int bar=known?212*(into+1)/15:0;
    fill(14,215,bar,5,CYAN);fill(14+bar,215,212-bar,5,LINE);
  }
  if(full||strcmp(v.grid,old.grid)){
    fill(12,243,100,25,CARD);textC(mid_g,v.grid,62,241,WHITE,CARD);
  }
  if(full||v.sat!=old.sat){
    char n[6];if(v.sat)snprintf(n,sizeof(n),"%d",v.sat);else strcpy(n,"--");
    fill(128,243,100,25,CARD);textC(mid_g,n,178,241,WHITE,CARD);
  }
  bool ok[]={v.gps,v.pps,v.ready},was[]={old.gps,old.pps,old.ready};
  const char *name[]={"GPS","PPS","NTP"};
  for(int i=0;i<3;i++){
    if(!full&&ok[i]==was[i])continue;
    int x=6+i*78;uint16_t in=ok[i]?GREEN:CARD;
    card(x,272,72,31,ok[i]?GREEN:LINE,in);
    textC(mid_g,name[i],x+36,274,ok[i]?BG:GREY,in);
  }
  if(full||strcmp(v.ssid,old.ssid)){
    fill(0,304,240,16,BG);
    char line[64];snprintf(line,sizeof(line),"%s  192.168.4.1",v.ssid);
    int w=textWidth(asc_g,line);
    text(asc_g,line,w<240?120-w/2:2,303,CYAN,BG);
  }
}
