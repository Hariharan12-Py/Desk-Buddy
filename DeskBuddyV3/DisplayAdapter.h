#pragma once
// DeskBuddy v3 physical display adapter.
// Select DISPLAY_TYPE in DeskBuddyV3.ino: 0=none,1=SSD1306,2=SH1106,
// 3=ST7735,4=ST7789,5=I2C LCD.
// The ESP's clock/timer/pet state is defined in DeskBuddyV3.ino.
#include <Wire.h>
#if defined(ESP32)
 #if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define DB_SDA 8
  #define DB_SCL 9
  #define DB_CS 7
  #define DB_DC 6
  #define DB_RST 5
 #elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define DB_SDA 8
  #define DB_SCL 9
  #define DB_CS 10
  #define DB_DC 11
  #define DB_RST 12
 #else
  #define DB_SDA 21
  #define DB_SCL 22
  #define DB_CS 5
  #define DB_DC 2
  #define DB_RST 4
 #endif
#else
 #define DB_SDA 4
 #define DB_SCL 5
 #define DB_CS 15
 #define DB_DC 2
 #define DB_RST 16
#endif

#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
#include <Adafruit_GFX.h>
#endif
#if DISPLAY_TYPE == 1
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 dbScreen(128,64,&Wire,-1);
#elif DISPLAY_TYPE == 2
#include <Adafruit_SH110X.h>
Adafruit_SH1106G dbScreen(128,64,&Wire,-1);
#elif DISPLAY_TYPE == 3
#include <SPI.h>
#include <Adafruit_ST7735.h>
Adafruit_ST7735 dbScreen(DB_CS,DB_DC,DB_RST);
#elif DISPLAY_TYPE == 4
#include <SPI.h>
#include <Adafruit_ST7789.h>
Adafruit_ST7789 dbScreen(DB_CS,DB_DC,DB_RST);
#elif DISPLAY_TYPE == 5
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C dbScreen(LCD_ADDRESS,LCD_COLS,LCD_ROWS);
#elif DISPLAY_TYPE != 0
#error "DISPLAY_TYPE must be 0 through 5"
#endif

bool dbReady=false;
int selectedPage=-1; // -1 = auto cycle; 0 face, 1 clock, 2 timer, 3 pet
// Shared physical-display eye animation: mostly both-eye blinks, sometimes a wink.
// 0 = open, 1 = both closed, 2 = left closed, 3 = right closed.
uint8_t dbEyeAction=0;
unsigned long dbNextEyeAction=2500UL,dbEyeActionUntil=0;
void dbUpdateEyes(){
 unsigned long now=millis();
 if((long)(now-dbNextEyeAction)>=0){
  uint8_t roll=(uint8_t)random(100);
  dbEyeAction=roll<65?1:(roll<83?2:3);
  dbEyeActionUntil=now+(dbEyeAction==1?140UL:260UL);
  dbNextEyeAction=now+2800UL+(unsigned long)random(2600);
 }
 if((long)(now-dbEyeActionUntil)>=0)dbEyeAction=0;
}

void displaySetup(){
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2 || DISPLAY_TYPE == 5
 Wire.begin(DB_SDA,DB_SCL);
#endif
#if DISPLAY_TYPE == 1
 dbReady=dbScreen.begin(SSD1306_SWITCHCAPVCC,OLED_ADDRESS);
#elif DISPLAY_TYPE == 2
 dbReady=dbScreen.begin(OLED_ADDRESS,true);
#elif DISPLAY_TYPE == 3
 dbScreen.initR(INITR_BLACKTAB);dbReady=true;
#elif DISPLAY_TYPE == 4
 dbScreen.init(240,240);dbReady=true;
#elif DISPLAY_TYPE == 5
 dbScreen.init();dbScreen.backlight();dbReady=true;
#endif
}

#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
void dbText(int x,int y,String s,uint16_t color,int size=1){
 dbScreen.setTextSize(size);
 dbScreen.setTextColor(color);
 dbScreen.setCursor(x,y);
 dbScreen.print(s);
}
// V4 Phase 1: nonblocking, monochrome OLED eye animation.
// Uses millis() and Adafruit GFX primitives; no additional libraries.
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
float dbV4Lid=1.0f;
float dbV4TargetLid=1.0f;
unsigned long dbV4LastFrame=0;
void dbV4Face(int w,int h,uint16_t fg){
 const unsigned long now=millis();
 const unsigned long delta=dbV4LastFrame?min(80UL,now-dbV4LastFrame):40UL;
 dbV4LastFrame=now;
 bool sleepy=dbSleeping||mood=="sleepy";
 bool blink=dbEyeAction==1;
 // Ease lid position instead of instantly switching to a flat line.
 dbV4TargetLid=(sleepy||blink)?0.08f:1.0f;
 float step=delta/110.0f;
 if(dbV4Lid<dbV4TargetLid)dbV4Lid=min(dbV4TargetLid,dbV4Lid+step);
 else dbV4Lid=max(dbV4TargetLid,dbV4Lid-step);
 const float seconds=now/1000.0f;
 const int driftX=sleepy?0:(int)(3.0f*sin(seconds*0.85f)+2.0f*sin(seconds*0.37f));
 const int driftY=sleepy?0:(int)(2.0f*sin(seconds*0.63f));
 const int centers[2]={w/3,2*w/3};
 const int baseY=h/2-8;
 for(int i=0;i<2;i++){
  const int x=centers[i]+driftX;
  const int y=baseY+driftY;
  const bool wink=dbEyeAction==(i==0?2:3);
  float lid=wink?0.08f:dbV4Lid;
  int halfHeight=max(1,(int)(14.0f*lid));
  int halfWidth=11;
  if(mood=="surprised"&&!sleepy){halfWidth=8;halfHeight=max(1,(int)(17.0f*lid));}
  if(mood=="confused"&&i==1)halfHeight=max(2,halfHeight-6);
  if(mood=="love"&&!sleepy&&!wink&&lid>0.65f){
   dbScreen.fillCircle(x-5,y-4,6,fg);
   dbScreen.fillCircle(x+5,y-4,6,fg);
   dbScreen.fillTriangle(x-11,y-2,x+11,y-2,x,y+13,fg);
  }else if(halfHeight<=3){
   dbScreen.fillRoundRect(x-halfWidth,y-1,halfWidth*2,3,1,fg);
  }else{
   dbScreen.fillRoundRect(x-halfWidth,y-halfHeight,halfWidth*2,halfHeight*2,min(6,halfHeight),fg);
  }
  if(mood=="angry"&&!sleepy){
   dbScreen.drawLine(x-12,y-19+(i?5:0),x+12,y-19+(i?0:5),fg);
  }else if(mood=="confused"&&!sleepy){
   dbScreen.drawLine(x-11,y-20+(i?5:0),x+11,y-20+(i?0:5),fg);
  }
 }
 const int mouthY=h-11;
 if(sleepy){dbText(w/2-6,mouthY-2,"Zz",fg);}
 else if(mood=="surprised")dbScreen.drawCircle(w/2,mouthY,4,fg);
 else if(mood=="happy"||mood=="love"){
  dbScreen.drawLine(w/2-10,mouthY-3,w/2,mouthY+2,fg);
  dbScreen.drawLine(w/2,mouthY+2,w/2+10,mouthY-3,fg);
 }else if(mood=="angry")dbScreen.drawFastHLine(w/2-9,mouthY,18,fg);
 else if(mood=="confused")dbScreen.drawLine(w/2-8,mouthY,w/2+8,mouthY-2,fg);
 else dbScreen.drawFastHLine(w/2-7,mouthY,14,fg);
}
#endif
void dbFace(int w,int h,uint16_t fg){
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 dbV4Face(w,h,fg);
#else
 int y=h/2-6, a=w/3, b=2*w/3;
 int drift=dbSleeping?0:(int)(3.0f*sin(millis()/800.0f)+2.0f*sin(millis()/2100.0f));
 a+=drift;b+=drift;
 int eyeW=max(6,w/11),eyeH=max(9,h/5);
 // Eye state is updated by displayLoop before rendering.
 for(int i=0;i<2;i++){
  int x=i?b:a;
  bool closed=dbSleeping||mood=="sleepy"||dbEyeAction==1||(dbEyeAction==2&&i==0)||(dbEyeAction==3&&i==1);
  if(closed)dbScreen.fillRoundRect(x-eyeW,y,eyeW*2,3,1,fg);
  else if(mood=="surprised")dbScreen.fillRoundRect(x-eyeW/2,y-eyeH,eyeW,eyeH*2,eyeW/2,fg);
  else if(mood=="love"){
   dbScreen.fillCircle(x-eyeW/2,y-eyeH/3,eyeW/2,fg);
   dbScreen.fillCircle(x+eyeW/2,y-eyeH/3,eyeW/2,fg);
   dbScreen.fillTriangle(x-eyeW,y,x+eyeW,y,x,y+eyeH,fg);
  }else{
   dbScreen.fillRoundRect(x-eyeW,y-eyeH,eyeW*2,eyeH*2,eyeW/2,fg);
   if(mood=="angry")dbScreen.drawLine(x-eyeW,y-eyeH-3,x+eyeW,y-eyeH+3,fg);
  }
 }
 int mouth=y+eyeH+5;
 if(dbSleeping){dbScreen.setCursor(w/2-10,h-11);dbScreen.print("Zz");}
 else if(mood=="happy"||mood=="love"){
  dbScreen.drawLine(w/2-10,mouth-3,w/2,mouth+2,fg);
  dbScreen.drawLine(w/2,mouth+2,w/2+10,mouth-3,fg);
 }else if(mood=="surprised")dbScreen.drawCircle(w/2,mouth,4,fg);
 else dbScreen.drawFastHLine(w/2-9,mouth,18,fg);
#endif
}

#if DISPLAY_TYPE == 4
// Expressive Buddy: ST7789-specific face, inspired by the V3 browser simulator.
// Only the face area is repainted, rather than clearing the full screen.
void dbTftExpressiveFace(bool forceRedraw=false){
 static unsigned long lastDraw=0;
 static int oldX=0,oldY=0;
 static uint8_t oldEye=255;
 static String oldMood="";
 unsigned long now=millis();
 if(!forceRedraw&&now-lastDraw<55UL)return;
 lastDraw=now;
 // Slow, smooth eye drift using small increments. Blink/wink state remains shared.
 int gx=(int)(5.0f*sin((float)now/1550.0f)+3.0f*sin((float)now/3900.0f));
 int gy=(int)(3.0f*sin((float)now/2100.0f));
 if(!forceRedraw&&gx==oldX&&gy==oldY&&oldEye==dbEyeAction&&oldMood==mood)return;
 oldX=gx;oldY=gy;oldEye=dbEyeAction;oldMood=mood;
 const uint16_t cyan=0x07FF,soft=0x6FFF,dim=0x02D7;
 // The screen is 240x240. This region contains only the face.
 dbScreen.fillRect(15,52,210,148,ST77XX_BLACK);
 for(int i=0;i<2;i++){
  int cx=(i==0?78:162)+gx;
  int cy=110+gy;
  bool closed=mood=="sleepy"||dbEyeAction==1||(dbEyeAction==2&&i==0)||(dbEyeAction==3&&i==1);
  if(closed){
   dbScreen.fillRoundRect(cx-25,cy,50,5,2,cyan);
  }else if(mood=="love"){
   // Compact, rounded heart eyes (not the old triangle design).
   dbScreen.fillCircle(cx-11,cy-8,13,cyan);
   dbScreen.fillCircle(cx+11,cy-8,13,cyan);
   dbScreen.fillTriangle(cx-24,cy-2,cx+24,cy-2,cx,cy+26,cyan);
  }else if(mood=="angry"){
   dbScreen.fillRoundRect(cx-25,cy-29,50,62,17,cyan);
   dbScreen.fillTriangle(cx-26,cy-29,cx+26,cy-29,cx+(i==0?26:-26),cy-10,ST77XX_BLACK);
  }else{
   int eyeH=mood=="happy"?49:mood=="surprised"?75:65;
   int eyeW=mood=="surprised"?37:50;
   dbScreen.fillRoundRect(cx-eyeW/2,cy-eyeH/2,eyeW,eyeH,eyeW/3,cyan);
   // A subtle highlight adds depth without expensive alpha blending.
   dbScreen.drawFastVLine(cx-eyeW/2+4,cy-eyeH/2+12,max(2,eyeH-24),soft);
  }
 }
 int mx=120,my=178;
 if(mood=="happy"||mood=="love"){
  for(int dx=-18;dx<=18;dx+=2){
   int y=my+7-(dx*dx)/50;
   dbScreen.fillCircle(mx+dx,y,2,cyan);
  }
 }else if(mood=="surprised"){
  dbScreen.drawCircle(mx,my,9,cyan);
  dbScreen.drawCircle(mx,my,8,dim);
 }else if(mood=="angry"){
  dbScreen.drawLine(mx-16,my+6,mx,my-2,cyan);
  dbScreen.drawLine(mx,my-2,mx+16,my+6,cyan);
 }else if(mood=="sleepy"){
  dbScreen.drawFastHLine(mx-14,my,28,dim);
 }else{
  dbScreen.drawLine(mx-13,my,mx,my+3,cyan);
  dbScreen.drawLine(mx,my+3,mx+13,my,cyan);
 }
}
#endif

#endif
void displayLoop(){
#if DISPLAY_TYPE == 0
 return;
#else
 if(!dbReady)return;
 #if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 // Non-blocking OLED boot animation. Runs once after power-up.
 static bool bootDone=false;
 if(!bootDone){
  unsigned long elapsed=millis();
  if(elapsed<1800UL){
   dbScreen.clearDisplay();
   dbScreen.setTextColor(0xFFFF);
   dbScreen.setTextSize(1);
   dbScreen.setCursor(28,13);dbScreen.print("DESKBUDDY V4");
   dbScreen.drawRoundRect(12,36,104,11,3,0xFFFF);
   dbScreen.fillRect(15,39,(int)(98UL*elapsed/1800UL),5,0xFFFF);
   dbScreen.display();
   return;
  }
  bootDone=true;
 }
 #endif
 // Rotate face, clock, timer and virtual-pet pages every 4 seconds.
 int page=dbSleeping?0:(selectedPage<0?(int)((millis()/4000UL)%4):selectedPage);
#if DISPLAY_TYPE == 4
 // Dedicated 240x240 Expressive Buddy renderer, updated independently of text pages.
 static int dbLastPhysicalPage=-1;
 bool dbPageChanged=(page!=dbLastPhysicalPage);
 if(dbPageChanged){
  dbScreen.fillScreen(ST77XX_BLACK);
  dbLastPhysicalPage=page;
 }
 if(page==0){
  dbUpdateEyes();
  dbTftExpressiveFace(dbPageChanged);
  return;
 }
#endif
 unsigned long remain=phaseDuration;
 if(running){unsigned long elapsed=millis()-phaseStart;remain=elapsed>=phaseDuration?0:phaseDuration-elapsed;}
 String timerText=fmtTime((remain+999UL)/1000UL);
 String timeText="SYNC PHONE";
 if(clockReady){
  unsigned long s=localSeconds();
  char t[9];snprintf(t,sizeof(t),"%02lu:%02lu:%02lu",s/3600UL,(s/60UL)%60UL,s%60UL);
  timeText=String(t);
 }
#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
 // Redraw only when visible content changes. Avoid clearing the TFT every 40 ms.
 if(page==0 && !dbSleeping)dbUpdateEyes();
 static String lastFrame="";
 String frame=String(page)+":";
 if(page==0)frame+=mood+":"+String(dbEyeAction)+":"+String(dbSleeping)+":"+String(millis()/45UL);
 else if(page==1)frame+=timeText;
 else if(page==2)frame+=String(workPhase)+":"+timerText;
 else frame+=String(happiness)+":"+String(energy);
 if(frame==lastFrame)return;
 lastFrame=frame;
#endif
#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
 uint16_t fg=0xFFFF;
 #if DISPLAY_TYPE >= 3
 fg=0x07FF;
 #endif
 dbScreen.fillScreen(0);
 int w=dbScreen.width(),h=dbScreen.height();
 if(page==0){
  dbFace(w,h,fg);
 }else if(page==1){
  dbText(3,3,"CLOCK",fg,1);
  dbText(3,h/2-8,timeText,fg,w>=160?2:1);
 }else if(page==2){
  dbText(3,3,workPhase?"FOCUS":"BREAK",fg,1);
  dbText(3,h/2-8,timerText,fg,w>=160?3:2);
 }else{
  dbText(3,3,"VIRTUAL PET",fg,1);
  dbText(3,h/2-10,"Happy "+String(happiness),fg,1);
  dbText(3,h/2+5,"Energy "+String(energy),fg,1);
 }
 #if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 dbScreen.display();
 #endif
#elif DISPLAY_TYPE == 5
 static int lastPage=-1;
 if(page!=lastPage){dbScreen.clear();lastPage=page;}
 dbScreen.setCursor(0,0);
 if(page==0){
  dbUpdateEyes();
  dbScreen.print("Buddy: ");dbScreen.print(mood);
  dbScreen.setCursor(0,1);
  if(mood=="sleepy"||dbEyeAction==1)dbScreen.print("Eyes: blink");
  else if(dbEyeAction==2)dbScreen.print("Eyes: left wink");
  else if(dbEyeAction==3)dbScreen.print("Eyes: right wink");
  else dbScreen.print("Eyes: open      ");
 }
 if(page==1){dbScreen.print("Clock");dbScreen.setCursor(0,1);dbScreen.print(timeText);}
 if(page==2){dbScreen.print(workPhase?"Focus":"Break");dbScreen.setCursor(0,1);dbScreen.print(timerText);}
 if(page==3){dbScreen.print("Pet H:");dbScreen.print(happiness);dbScreen.setCursor(0,1);dbScreen.print("Energy:");dbScreen.print(energy);}
#endif
#endif
}
