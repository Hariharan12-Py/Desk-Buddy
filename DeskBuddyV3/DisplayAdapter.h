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
// V4 idle personality: 10 silent, nonblocking OLED mini-scenes.
// Runs every 15 seconds while awake. Touch and sleep cancel the scene.
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
uint8_t dbV4IdleAction=255,dbV4LastAction=255;
unsigned long dbV4IdleStart=0,dbV4NextIdle=15000UL;
const char* dbV4ActionName(uint8_t id){
 static const char* names[]={"SNEAKY PEEK","HERO LANDING","RESPAWN!","CRICKET SIX!","SLEEPY HEAD","TINY DANCE","PIXEL CHOMP","POWER UP!","AFTERNOON","VICTORY!"};
 return names[id%10];
}
void dbV4IdleTick(unsigned long now){
 if(dbSleeping||running||touchMoodUntil||(dbLastInteraction&&now-dbLastInteraction<3500UL)){
  dbV4IdleAction=255;dbV4NextIdle=now+15000UL;return;
 }
 if(dbV4IdleAction!=255&&now-dbV4IdleStart>=3600UL){
  dbV4IdleAction=255;dbV4NextIdle=now+15000UL;
 }
 if(dbV4IdleAction==255&&(long)(now-dbV4NextIdle)>=0){
  uint8_t pick=(uint8_t)random(10);
  if(pick==dbV4LastAction)pick=(pick+1+(uint8_t)random(9))%10;
  dbV4LastAction=pick;dbV4IdleAction=pick;dbV4IdleStart=now;
 }
}
void dbV4DrawIdle(uint16_t fg,unsigned long now){
 if(dbV4IdleAction==255)return;
 uint8_t id=dbV4IdleAction;
 unsigned long t=(now-dbV4IdleStart)%3600UL;
 auto ease=[](float x)->float{if(x<0)x=0;if(x>1)x=1;return x*x*(3-2*x);};
 auto eyes=[&](int dx,int dy,float open,int tilt=0){
  for(int i=0;i<2;i++){
   int cx=(i==0?40:88)+dx,h=(int)(24*open);if(h<2)h=2;
   int y=21+(24-h)/2+dy;
   dbScreen.fillRoundRect(cx-12,y,24,h,h<8?1:7,fg);
   if(h>8)dbScreen.fillRoundRect(cx-3+tilt,y+7,7,10,3,0);
  }
 };
 auto spark=[&](int x,int y,int radius){
  dbScreen.drawFastHLine(x-radius,y,radius*2+1,fg);
  dbScreen.drawFastVLine(x,y-radius,radius*2+1,fg);
 };
 dbScreen.fillRect(0,0,128,64,0);
 switch(id){
 case 0:{ // 1 Sneaky Peek
  int dx=t<650?-10*ease(t/650.0f):t<1250?-10+20*ease((t-650)/600.0f):t<2100?10:0;
  int dy=t<1550?0:t<1950?45*ease((t-1550)/400.0f):t<2450?45*(1-ease((t-1950)/500.0f)):0;
  eyes(dx,dy,(t>2700&&t<2990)?.08f:1.0f,dx/4);
  if(t>2550)dbScreen.drawRoundRect(59,45,10,8,4,fg);
  if(t>3100)spark(112,14,3);break;}
 case 1:{ // 2 Hero landing
  float o=t<850?1-.83f*ease(t/850.0f):t<1600?.17f:.17f+.83f*ease((t-1600)/650.0f);
  eyes(0,0,o);
  if(t>1000&&t<2700){int y=56-22*ease((t-1000)/600.0f);
   dbScreen.drawLine(10,56,64,y,fg);dbScreen.drawLine(118,56,64,y,fg);
   dbScreen.drawLine(64,34,57,48,fg);dbScreen.drawLine(64,34,71,48,fg);}
  if(t>2500){spark(14,15,4);spark(114,15,4);}break;}
 case 2:{ // 3 Respawn
  if(t<1000)eyes((int)(5*sin(t/40.0f)),0,t%180<50?.12f:1);
  else if(t<2300){dbText(25,13,"RESPAWNING",fg,1);dbScreen.drawRect(19,34,90,9,fg);
   dbScreen.fillRect(21,36,(int)(86*ease((t-1000)/1300.0f)),5,fg);}
  else{eyes(0,-5*(1-ease((t-2300)/400.0f)),1);spark(64,12,4);}break;}
 case 3:{ // 4 Cricket six
  if(t<1500){int bx=10+100*ease(t/1500.0f),by=40-24*sin(3.14159f*t/1500.0f);
   eyes((bx-64)/8,0,1);dbScreen.fillCircle(bx,by,3,fg);}
  else if(t<2300){eyes(0,0,.6f);dbScreen.drawLine(14,54,34,25,fg);dbScreen.drawLine(18,54,38,25,fg);dbScreen.fillCircle(94,12,3,fg);}
  else{eyes(0,-2,1);dbText(52,46,"6!",fg,2);for(int k=0;k<5;k++)spark(12+k*25,15+(k%2)*7,2);}break;}
 case 4:{ // 5 Sleepy yawn
  float o=t<1300?1-.9f*ease(t/1300.0f):t<2400?.1f:.1f+.9f*ease((t-2400)/900.0f);
  eyes(0,0,o);dbScreen.drawCircle(64,53,3+(int)(5*sin(3.14159f*(t<3000?t:3000)/3000.0f)),fg);
  if(t>900)dbText(100,24-(t-900)/220,"z",fg,1);
  if(t>1400)dbText(112,26-(t-1400)/200,"Z",fg,1);break;}
 case 5:{ // 6 Tiny dance
  int offset=t<2900?((t/300)%2?6:-6):0;
  eyes(offset,-abs((int)(6*sin(t/170.0f))),1,offset/3);
  for(int k=0;k<3;k++){int x=10+k*52,y=18+(int)(9*sin(t/240.0f+k));
   dbScreen.fillCircle(x,y,2,fg);dbScreen.drawLine(x+2,y,x+2,y-10,fg);dbScreen.drawLine(x+2,y-10,x+7,y-7,fg);}
  if(t>2900)spark(64,11,4);break;}
 case 6:{ // 7 Arcade chomp
  int px=12+104*ease(t/3200.0f);eyes((px-64)/12,-3,1);
  dbScreen.fillCircle(px,55,7,fg);
  dbScreen.fillTriangle(px,55,px+9,51-(t%300)/130,px+9,59+(t%300)/130,0);
  for(int k=18;k<128;k+=13)if(k>px+9)dbScreen.fillCircle(k,55,1,fg);break;}
 case 7:{ // 8 Power up
  eyes(0,0,.65f);
  float z=1+.25f*sin(t/100.0f);
  for(int side=-1;side<=1;side+=2){int x=64+side*53;
   dbScreen.drawLine(x,18,x-side*7*z,32,fg);
   dbScreen.drawLine(x-side*7*z,32,x+side*2,32,fg);
   dbScreen.drawLine(x+side*2,32,x-side*8*z,49,fg);}
  if(t>2100)for(int k=0;k<8;k++){float angle=k*3.14159f/4;
   float radius=21+8*ease((t-2100)/900.0f);
   spark(64+cos(angle)*radius,34+sin(angle)*radius,2);}break;}
 case 8:{ // 9 Afternoon
  int x=128-150*ease(t/3600.0f);
  dbScreen.drawCircle(20,16,9,fg);
  dbScreen.drawCircle(x,16,7,fg);dbScreen.drawCircle(x+10,13,9,fg);
  dbScreen.drawFastHLine(x-7,23,25,fg);
  eyes((int)(4*sin(t/800.0f)),3,.8f);dbScreen.drawRoundRect(59,48,10,8,4,fg);break;}
 default:{ // 10 Victory
  int jump=t>=900&&t<1450?-(int)(11*sin(3.14159f*(t-900)/550.0f)):0;
  eyes(0,jump,1);dbScreen.drawRoundRect(57,43+jump,14,12,6,fg);
  if(t>1100)for(int k=0;k<18;k++)dbScreen.fillRect((k*31+17)%128,(int)(k*19+(t-1100)/18)%63,2,3,fg);
  if(t>2500){spark(12,13,4);spark(115,13,4);}break;}
 }
}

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
 #if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 dbV4IdleTick(millis());
 #endif
 // Rotate face, clock, timer and virtual-pet pages every 4 seconds.
 int page=dbSleeping?0:(selectedPage<0?(int)((millis()/4000UL)%4):selectedPage);
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 if(dbV4IdleAction!=255)page=0;
#endif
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
 if(page==0)frame+=mood+":"+String(dbEyeAction)+":"+String(dbSleeping)+":"+String(millis()/45UL)
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 +":"+String(dbV4IdleAction)
#endif
 ;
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
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
  if(dbV4IdleAction!=255)dbV4DrawIdle(fg,millis());
#endif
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
