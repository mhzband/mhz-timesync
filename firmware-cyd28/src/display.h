#pragma once
// ESP32-2432S028: ILI9341 (or ST7789 on some boards) on HSPI. BOOT cycles panel settings.
#include <Arduino.h>
#include <SPI.h>
#include <Preferences.h>
#include "ui.h"
static SPIClass tft(HSPI);
constexpr int TFT_CS=15,TFT_DC=2,TFT_SCK=14,TFT_MISO=12,TFT_MOSI=13,TFT_BL=21,BOOT_KEY=0;
static void command(uint8_t c,const uint8_t *d=nullptr,int n=0){
  digitalWrite(TFT_CS,LOW);digitalWrite(TFT_DC,LOW);tft.transfer(c);digitalWrite(TFT_DC,HIGH);
  if(n)tft.writeBytes(d,n);
  digitalWrite(TFT_CS,HIGH);
}
void push(int x,int y,int w,int h,const uint16_t *px){
  uint8_t xs[]={uint8_t(x>>8),uint8_t(x),uint8_t((x+w-1)>>8),uint8_t(x+w-1)};
  uint8_t ys[]={uint8_t(y>>8),uint8_t(y),uint8_t((y+h-1)>>8),uint8_t(y+h-1)};
  command(0x2A,xs,4);command(0x2B,ys,4);command(0x2C);
  digitalWrite(TFT_CS,LOW);tft.writePixels(px,size_t(w)*h*2);digitalWrite(TFT_CS,HIGH);
}
// {MADCTL, invert}: cycle with BOOT until colours and direction are right.
static const uint8_t PANELS[][2]={{0x48,0},{0x48,1},{0x08,0},{0x08,1},{0x00,0},{0x00,1},{0x88,0},{0xC0,0}};
constexpr int PANEL_COUNT=sizeof(PANELS)/sizeof(PANELS[0]);
static void applyPanel(int i){
  command(0x36,&PANELS[i][0],1);
  command(PANELS[i][1]?0x21:0x20);
}
static void initDisplay(int panel){
  pinMode(TFT_CS,OUTPUT);digitalWrite(TFT_CS,HIGH);pinMode(TFT_DC,OUTPUT);pinMode(BOOT_KEY,INPUT_PULLUP);
  tft.begin(TFT_SCK,TFT_MISO,TFT_MOSI,-1);
  tft.beginTransaction(SPISettings(27000000,MSBFIRST,SPI_MODE0));
  command(0x01);delay(150);command(0x11);delay(150);
  uint8_t format=0x55;command(0x3A,&format,1);
  applyPanel(panel);
  command(0x29);delay(20);
}
