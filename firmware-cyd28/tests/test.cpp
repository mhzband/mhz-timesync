#include "../src/clock.h"
#include <cassert>
#include <cstdio>
uint32_t decode(const char* s){
  char buf[170],*f[20];
  unsigned char c=0;
  for(auto p=s;*p;p++)c^=*p;
  sprintf(buf,"$%s*%02X",s,c);
  int n=fields(buf,f,20);return rmcTime(f,n);
}
int main(){
  auto t=decode("GNRMC,235959.000,A,,,,,,,311226");
  assert(t==1798761599);
  assert(decode("GPRMC,000000,A,,,,,,,010127")==t+1);
  assert(!decode("GPRMC,000000,V,,,,,,,010127"));
  assert(!decode("GPRMC,000000,A,,,,,,,290226"));
  assert(decode("GPRMC,000000,A,,,,,,,290224"));
  char bad[]="$GPRMC*XX",*f[10];assert(!fields(bad,f,10));
  Timebase clock;Pulse p{};
  for(int i=1;i<=3;i++){
    p={1000000LL*i,1000000,(uint32_t)i};
    clock.ingest(t+i-1,4,p,p.us+400000);
    assert(clock.ready(p,p.us+400000)==(i==3));
  }
  assert(clock.utc(3500000)==(int64_t(t)+6)*1000000+500000);
  assert(!clock.ready(p,4300000));
  assert(!clock.ready(p,4300000LL+4294967296LL));
  clock.ingest(t+8,4,{4000000,1000000,4},4400000);
  assert(!clock.ready({4000000,1000000,4},4400000));
  clock.ingest(0,4,p,4500000);assert(!clock.gpsOK(4500000));
  uint8_t b[8];stamp(b,500000);assert(b[4]==128&&b[5]==0);
  char line[96];
  timeLine(line,sizeof(line),0,1798761599123456LL,true,9);
  fputs(line,stdout);
  puts("Time tests passed");
}
