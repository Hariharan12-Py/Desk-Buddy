/* DeskBuddy V4 Phase 1: standalone graphical OLED preview.
   ESP32/ESP8266, SSD1306 128x64. V1/V2/V3 remain unchanged.
   Uses Adafruit GFX + Adafruit SSD1306; adjust I2C pins for your board.
*/
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "ExpressionEngine.h"
using namespace DeskBuddyV4;
Adafruit_SSD1306 screen(128,64,&Wire,-1);
Engine faceEngine;
bool screenReady=false;
uint32_t lastFrame=0, lastMood=0;
uint8_t moodIndex=0;
void setup() {
  Serial.begin(115200);
#if defined(ESP32)
  Wire.begin(21,22);
#else
  Wire.begin(4,5);
#endif
  screenReady=screen.begin(SSD1306_SWITCHCAPVCC,0x3C);
  faceEngine.reset(millis());
  Serial.println(screenReady?"DeskBuddy V4 Phase 1 ready":"SSD1306 not detected");
}
void loop() {
  uint32_t now=millis();
  // Demonstration sequence, not a replacement for V3's dashboard.
  if((uint32_t)(now-lastMood)>=6000) {
    lastMood=now; moodIndex=(moodIndex+1)%8;
    faceEngine.setMood(static_cast<Mood>(moodIndex));
  }
  if((uint32_t)(now-lastFrame)<33) return;
  lastFrame=now;
  Face f=faceEngine.update(now,(uint16_t)random(1000));
  if(!screenReady)return;
  screen.clearDisplay();
  for(uint8_t i=0;i<2;i++){
    const int cx=i?87:41;
    bool shut=f.blink==BOTH||(f.blink==LEFT&&i==0)||(f.blink==RIGHT&&i==1);
    int h=(int)(25*(shut?0.04f:f.openness));
    if(h<2)h=2;
    int x=cx-13+(int)(f.gazeX*4), y=28-h/2+(int)(f.gazeY*3);
    screen.fillRoundRect(x,y,26,h,h>6?6:1,SSD1306_WHITE);
  }
  int mouthY=49, dy=(int)(f.smile*5);
  screen.drawLine(53,mouthY-dy,64,mouthY+dy,SSD1306_WHITE);
  screen.drawLine(64,mouthY+dy,75,mouthY-dy,SSD1306_WHITE);
  screen.setTextSize(1);screen.setTextColor(SSD1306_WHITE);
  screen.setCursor(0,0);screen.print(moodName(f.mood));
  screen.display();
}
