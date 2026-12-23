#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <esp_netif.h>
#include <dhcpserver/dhcpserver.h>
#include <Preferences.h>
#include <esp_timer.h>
#include "clock.h"
#include "web.h"
#include "display.h"

// ESP32-2432S028: GPS TX->IO35, GPS RX<-IO22, PPS->IO27 (P3/CN1 connectors).
constexpr int GPS_RX=35, GPS_TX=22, PPS_PIN=27;
static View shared{}; // written by loop(), drawn by the display task
HardwareSerial gnss(1);
WebServer web(80);
WiFiUDP udp;
Preferences nv;
String ap,key,client="-";
int correction,sat;
float hdop;
double lat=0,lon=0;float alt=0;int64_t posAt=0;
// PPS interval error against the ESP32 crystal, last 60 pulses (microseconds).
int32_t ppsErr[60];int ppsN=0,ppsHead=0;
bool online;
int64_t restartAt,ggaAt;
uint32_t sent,rejected;
Timebase tb;
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
Pulse edge{};
void IRAM_ATTR onPulse(){
  portENTER_CRITICAL_ISR(&mux);
  int64_t now=esp_timer_get_time();
  edge.interval=now-edge.us; edge.us=now; edge.id++;
  portEXIT_CRITICAL_ISR(&mux);
}
Pulse snapshot(){
  portENTER_CRITICAL(&mux);
  Pulse p=edge;
  portEXIT_CRITICAL(&mux);
  return p;
}
// ATGM336H (CASIC): output only GGA and RMC, so RMC is not queued behind GSV at 9600 baud.
void configureGPS(){
  char line[64];
  sentence(line,sizeof(line),"PCAS03,1,0,0,0,1,0,0,0");
  gnss.print(line);
}
void parse(char *line){
  char *f[20];
  int n=fields(line,f,20);
  if(!n||strlen(f[0])!=6)return;
  Pulse p=snapshot();
  int64_t now=esp_timer_get_time();
  static int64_t configuredAt=0;
  if(!strcmp(f[0]+3,"GSV") && now-configuredAt>10000000){configuredAt=now;configureGPS();}
  if(!strcmp(f[0],"$GNRMC")||!strcmp(f[0],"$GPRMC")){
    tb.ingest(rmcTime(f,n),correction,p,now);
  }else if(n>=9&&!strcmp(f[0]+3,"GGA")){
    sat=atoi(f[7]); hdop=atof(f[8]); ggaAt=now;
    if(n>=10&&atoi(f[6])>0&&*f[2]&&*f[4]){
      auto toDeg=[](const char *s){double v=atof(s);int d=int(v/100);return d+(v-d*100)/60;};
      lat=toDeg(f[2])*(*f[3]=='S'?-1:1);lon=toDeg(f[4])*(*f[5]=='W'?-1:1);alt=atof(f[9]);posAt=now;
    }
  }
}
void receiveGPS(){
  static char line[180];
  static size_t pos=0;
  while(gnss.available()){
    char c=gnss.read();
    if(c=='$')pos=0;
    if(c=='\n'){
      if(pos){line[pos]=0;parse(line);}
      pos=0;
    }else if(c!='\r'){
      if(pos>=sizeof(line)-1){pos=0;continue;}
      if(pos||c=='$')line[pos++]=c;
    }
  }
}
void serveTime(){
  int size=udp.parsePacket();
  if(size<=0)return;
  int64_t rx=esp_timer_get_time();
  IPAddress ip=udp.remoteIP();uint16_t port=udp.remotePort();
  uint8_t req[48]={},out[48]={};
  int got=udp.read(req,sizeof(req));
  while(udp.available())udp.read();
  int version=(req[0]>>3)&7;
  if(size!=48||got!=48||(req[0]&7)!=3||(version!=3&&version!=4)||!tb.ready(snapshot(),rx)){
    rejected++;return;
  }
  out[0]=(version<<3)|4;out[1]=1;out[2]=req[2];out[3]=uint8_t(-16);
  put32(out+8,66);
  memcpy(out+12,"GPS",3);
  stamp(out+16,int64_t(tb.epoch)*1000000);
  memcpy(out+24,req+40,8);
  stamp(out+32,tb.utc(rx));
  if(!udp.beginPacket(ip,port)){rejected++;return;}
  stamp(out+40,tb.utc(esp_timer_get_time()));
  if(udp.write(out,48)==48 && udp.endPacket()){sent++;client=ip.toString();}
  else rejected++;
}
// Do not offer a default route to Wi-Fi clients, so the PC keeps its Internet link.
void noDefaultRoute(){
  esp_netif_t *net=esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if(!net)return;
  dhcps_offer_t none=0;
  esp_netif_dhcps_stop(net);
  esp_netif_dhcps_option(net,ESP_NETIF_OP_SET,ESP_NETIF_ROUTER_SOLICITATION_ADDRESS,&none,sizeof(none));
  esp_netif_dhcps_start(net);
}
void sendTime(){
  static uint32_t lastPulse=0;
  static int64_t lastSent=0;
  Pulse p=snapshot();int64_t now=esp_timer_get_time();
  bool newPulse=p.id!=lastPulse;
  if(!newPulse && now-lastSent<1500000)return;
  lastPulse=p.id;lastSent=now;
  bool ready=tb.ready(p,now);
  int seen=ggaAt&&now-ggaAt<3000000?sat:0;
  char line[96];
  timeLine(line,sizeof(line),1,tb.utc(esp_timer_get_time()),ready,seen);
  Serial.print(line); // CH340 USB-UART at 9600
}
void trackPPS(Pulse p){
  static uint32_t seen=0;
  if(p.id==seen)return;
  seen=p.id;
  if(p.interval<990000||p.interval>1010000)return;
  ppsErr[ppsHead]=int32_t(p.interval-1000000);ppsHead=(ppsHead+1)%60;if(ppsN<60)ppsN++;
}
const char *flag(bool x){return x?"true":"false";}
void status(){
  Pulse p=snapshot();int64_t now=esp_timer_get_time();
  bool ready=online&&tb.ready(p,now);
  char date[32]="---- -- --",utc[28]="--:--:--.---";
  if(ready){
    int64_t us=tb.utc(now);
    time_t sec=us/1000000;struct tm t;
    gmtime_r(&sec,&t);strftime(date,sizeof(date),"%Y-%m-%d",&t);
    snprintf(utc,sizeof(utc),"%02d:%02d:%02d.%03d",t.tm_hour,t.tm_min,t.tm_sec,int(us/1000%1000));
  }
  double sum=0;int32_t lo=INT32_MAX,hi=INT32_MIN;
  for(int i=0;i<ppsN;i++){sum+=ppsErr[i];if(ppsErr[i]<lo)lo=ppsErr[i];if(ppsErr[i]>hi)hi=ppsErr[i];}
  bool fixed=posAt&&now-posAt<3000000;
  char json[1024];
  bool fresh=ggaAt&&now-ggaAt<3000000;
  snprintf(json,sizeof(json),R"({"version":"0.8.0","utc":"%s","date":"%s","gps":%s,"pps":%s,"ntp":%s,"sat":%d,"hdop":"%.1f","ppsCount":%u,"ppsAge":%lld,"rmcAge":%lld,"requests":%u,"rejected":%u,"lastClient":"%s","apIP":"192.168.4.1","apClients":%d,"offset":%d,"heap":%u,"uptime":%lld,"fix":%s,"lat":%.5f,"lon":%.5f,"alt":%.0f,"drift":%.1f,"jitter":%ld,"samples":%d,"channel":%d})",
    utc,date,flag(tb.gpsOK(now)),flag(pulseOK(p,now)),flag(ready),fresh?sat:0,fresh?hdop:0,p.id,
    p.id?(now-p.us)/1000:-1LL,tb.last?(now-tb.last)/1000:-1LL,sent,rejected,client.c_str(),
    int(WiFi.softAPgetStationNum()),correction,ESP.getFreeHeap(),now/1000000,
    flag(fixed),fixed?lat:0.0,fixed?lon:0.0,fixed?alt:0.0f,ppsN?sum/ppsN:0.0,long(ppsN?hi-lo:0),ppsN,int(WiFi.channel()));
  web.sendHeader("Cache-Control","no-store");web.send(200,"application/json",json);
}
bool auth(){
  if(web.authenticate("admin",key.c_str()))return true;
  web.requestAuthentication();return false;
}
void change(){
  if(!auth())return;
  if(web.arg("action")!="confirm" || web.hostHeader()!="192.168.4.1"){
    web.send(403,"text/plain","Open http://192.168.4.1/setup");return;
  }
  bool ok=true;
  if(web.uri()=="/save"){
    String name=web.arg("apssid"),pass=web.arg("appass"),off=web.arg("offset");
    name.trim(); if(!pass.length())pass=key;
    if(!name.length()||name.length()>32||pass.length()<8||pass.length()>63||
       off!=String(off.toInt())||off.toInt() < -10||off.toInt()>10){
      web.send(400,"text/plain","Check SSID, password and offset");return;
    }
    ok=nv.putString("apssid",name)>0 && nv.putInt("offset07",off.toInt())==4 && nv.putString("appass",pass)>0;
  } else if(web.uri()=="/factory-reset")ok=nv.clear();
  web.send(ok?200:500,"text/plain",ok?"Restarting. Reconnect to the device Wi-Fi.":"Settings write failed");
  if(ok)restartAt=esp_timer_get_time()+700000;
}
void root(){web.send_P(200,"text/html; charset=utf-8",PAGE);}
// Copy the state for the screen; drawing happens on the other core.
void locator(double la,double lo,char *g){
  double x=(lo+180)/20,y=(la+90)/10;
  g[0]='A'+int(x);g[1]='A'+int(y);
  x=(x-int(x))*10;y=(y-int(y))*10;g[2]='0'+int(x);g[3]='0'+int(y);
  g[4]='a'+int((x-int(x))*24);g[5]='a'+int((y-int(y))*24);g[6]=0;
}
void publish(){
  Pulse p=snapshot();int64_t now=esp_timer_get_time();
  View v{};
  v.online=online;v.gps=tb.gpsOK(now);v.pps=pulseOK(p,now);v.ready=online&&tb.ready(p,now);
  v.sat=ggaAt&&now-ggaAt<3000000?sat:0;
  strcpy(v.utc,"--:--:--");
  if(v.ready){
    time_t sec=tb.utc(now)/1000000;struct tm t;gmtime_r(&sec,&t);
    strftime(v.utc,sizeof(v.utc),"%H:%M:%S",&t);strftime(v.date,sizeof(v.date),"%Y-%m-%d",&t);
  }
  strlcpy(v.ssid,ap.c_str(),sizeof(v.ssid));
  strcpy(v.grid,"------");
  if(posAt&&now-posAt<3000000)locator(lat,lon,v.grid);
  portENTER_CRITICAL(&mux);shared=v;portEXIT_CRITICAL(&mux);
}
void screenTask(void *){
  Preferences store;store.begin("mhzpanel",false);
  int panel=store.getInt("panel",0)%PANEL_COUNT;
  bool thai=store.getBool("thai",false);
  initDisplay(panel);
  View old{},v{};bool full=true,wasDown=false,longDone=false;uint32_t downAt=0;
  for(;;){
    bool down=digitalRead(BOOT_KEY)==LOW;
    if(down&&!wasDown){downAt=millis();longDone=false;}
    if(down&&!longDone&&millis()-downAt>=800){thai=!thai;store.putBool("thai",thai);full=true;longDone=true;}
    if(!down&&wasDown&&!longDone&&millis()-downAt>=40){
      panel=(panel+1)%PANEL_COUNT;store.putInt("panel",panel);applyPanel(panel);full=true;
    }
    wasDown=down;
    portENTER_CRITICAL(&mux);v=shared;portEXIT_CRITICAL(&mux);
    v.thai=thai;
    render(v,old,full);
    if(full){pinMode(TFT_BL,OUTPUT);digitalWrite(TFT_BL,HIGH);}
    old=v;full=false;
    vTaskDelay(pdMS_TO_TICKS(30));
  }
}
void setup(){
  Serial.begin(9600);
  for(int led:{4,16,17}){pinMode(led,OUTPUT);digitalWrite(led,HIGH);} // RGB LED off (active low)
  nv.begin("mhztime",false);
  ap=nv.getString("apssid","MHZ-TimeSync");key=nv.getString("appass","12345678");
  if(key.length()<8||key.length()>63)key="12345678";
  if(!ap.length()||ap.length()>32)ap="MHZ-TimeSync";
  correction=nv.getInt("offset07",0);
  if(correction < -10 || correction>10)correction=0;
  WiFi.persistent(false);WiFi.mode(WIFI_AP);
  IPAddress ip(192,168,4,1);
  bool up=WiFi.softAPConfig(ip,ip,IPAddress(255,255,255,0))&&WiFi.softAP(ap.c_str(),key.c_str());
  noDefaultRoute();online=up&&udp.begin(123);
  web.on("/",root);web.on("/about",root);web.on("/api/status",status);
  web.on("/setup",HTTP_GET,[]{
    if(!auth())return;
    String name=ap;name.replace("&","&amp;");name.replace("<","&lt;");name.replace("\"","&quot;");
    String page=PAGE;page.replace("@OFFSET@",String(correction));page.replace("@SSID@",name);
    web.sendHeader("Cache-Control","no-store");web.send(200,"text/html; charset=utf-8",page);
  });
  for(const char *route:{"/save","/reboot","/factory-reset"})web.on(route,HTTP_POST,change);
  web.onNotFound([]{web.sendHeader("Location","http://192.168.4.1/");web.send(302);});web.begin();
  gnss.setRxBufferSize(1024);gnss.begin(9600,SERIAL_8N1,GPS_RX,GPS_TX);
  configureGPS();
  pinMode(PPS_PIN,INPUT);attachInterrupt(PPS_PIN,onPulse,RISING);
  publish();
  xTaskCreatePinnedToCore(screenTask,"screen",8192,nullptr,1,nullptr,0);
  Serial.printf("MHZ GPS TimeSync 0.8.0 AP %s UDP %d offset %+d\n",ap.c_str(),online,correction);
}
void loop(){
  static int64_t previous=0;
  int64_t now=esp_timer_get_time();
  if(restartAt && now>=restartAt)ESP.restart();
  if(previous && now-previous>200000){
    tb=Timebase{};while(gnss.available())gnss.read();
  }
  previous=now;receiveGPS();sendTime();
  trackPPS(snapshot());
  Pulse p=snapshot();now=esp_timer_get_time();
  if(!pulseOK(p,now)||!tb.gpsOK(now))tb.streak=0;
  publish();
  if(online)serveTime();
  web.handleClient();delay(1);
}
