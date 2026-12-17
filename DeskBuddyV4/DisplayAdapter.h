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

#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
#include "RabbitSprites.h"
extern uint8_t dbEyeAction;
const uint8_t* dbRabbitSprite(){
 if(dbSleeping||mood=="sleepy")return dbRabbitSleepy;
 if(mood=="surprised")return dbRabbitSurprised;
 if(mood=="confused")return dbRabbitCurious;
 if(mood=="angry"||mood=="normal")return dbRabbitFocused;
 if(mood=="excited")return dbRabbitExcited;
 if(mood=="blink")return dbRabbitBlink;
 if(mood=="wink")return dbRabbitWink;
 if(dbEyeAction==1)return dbRabbitBlink;
 if(dbEyeAction==2||dbEyeAction==3)return dbRabbitWink;
 return dbRabbitHappy;
}
// Match the simulator's 128x64 column animation, plus the existing idle stretch.
void dbDrawRabbit(uint16_t fg){
 const uint8_t* sprite=dbRabbitSprite();
 const unsigned long now=millis();
 const bool neutral=!dbSleeping&&(mood=="happy"||mood=="love");
 const bool mirror=neutral&&dbEyeAction==2;
 const int hop=!dbSleeping&&mood=="excited"?-(int)floorf(2.0f*fabsf(sinf(now/210.0f))+0.5f):0;
 const unsigned long cycle=now%24000UL;
 const bool stretch=!dbSleeping&&mood!="sleepy"&&!running&&!touchMoodUntil&&now-dbLastInteraction>=5000UL&&cycle>=2300UL&&cycle<3900UL;
 const float pulse=stretch?sinf((cycle-2300UL)/1600.0f*3.14159265f):0.0f;
 int offsets[128];
 for(int x=0;x<128;x++){
  const float edge=max(0.0f,(abs(x-64)-37)/26.0f);
  offsets[x]=hop+(int)floorf(edge*sinf(now/290.0f+x/90.0f)+0.5f);
 }
 for(int y=0;y<64;y++){
  const int rise=stretch?(int)floorf((y<42?3.0f:1.0f)*pulse+0.5f):0;
  for(int byteX=0;byteX<16;byteX++){
   const uint8_t bits=pgm_read_byte(sprite+y*16+byteX);
   if(!bits)continue;
   for(int b=0;b<8;b++){
    if(!(bits&(0x80>>b)))continue;
    const int srcX=byteX*8+b;
    const int x=mirror?127-srcX:srcX;
    const int yy=y+offsets[x]-rise;
    if(yy>=0&&yy<64)dbScreen.drawPixel(x,yy,fg);
   }
  }
 }
 if(!dbSleeping&&mood=="love"){
  const uint8_t heart[6]={0x36,0x7F,0x7F,0x3E,0x1C,0x08};
  const int bob=(int)floorf(sinf(now/280.0f)+0.5f);
  for(int y=0;y<6;y++)
   for(int x=0;x<7;x++)if(heart[y]&(0x40>>x))dbScreen.drawPixel(90+x,3+y+bob,fg);
 }
}
#endif
bool dbReady=false;
int selectedPage=0; // Default to animated face; -1 = auto cycle; 1 clock, 2 timer, 3 pet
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
uint8_t dbV4IdleAction=255;
unsigned long dbV4LastSleepyScene=0;
float dbV4GazeX=0,dbV4GazeY=0,dbV4EyeLids[2]={1,1};
float dbV4LookTargetX=0,dbV4LookTargetY=0;
unsigned long dbV4NextLook=0,dbV4LookHoldUntil=0;
void dbV4Face(int w,int h,uint16_t fg){
 const unsigned long now=millis();
 const unsigned long delta=dbV4LastFrame?min(80UL,now-dbV4LastFrame):40UL;
 dbV4LastFrame=now;
 bool sleepy=dbSleeping||mood=="sleepy";
 bool blink=dbEyeAction==1;
 // Smooth gaze and independent eyelids. All animations are nonblocking.
 // Occasionally glance in a new direction, hold, then return to center.
 // Avoid overriding sleep, touch reactions, timers, or scripted idle scenes.
 const bool freeLook=!sleepy&&!running&&!touchMoodUntil&&dbV4IdleAction==255;
 if(!freeLook){
  dbV4LookTargetX=0;dbV4LookTargetY=0;
  dbV4LookHoldUntil=0;dbV4NextLook=now+2500UL;
 }else{
  if(dbV4LookHoldUntil&&(long)(now-dbV4LookHoldUntil)>=0){
   dbV4LookTargetX=0;dbV4LookTargetY=0;dbV4LookHoldUntil=0;
  }
  if(!dbV4LookHoldUntil&&(long)(now-dbV4NextLook)>=0){
   dbV4LookTargetX=(float)random(-6,7);
   dbV4LookTargetY=(float)random(-2,3);
   dbV4LookHoldUntil=now+(unsigned long)random(650,1500);
   dbV4NextLook=dbV4LookHoldUntil+(unsigned long)random(1800,4200);
  }
 }
 const float targetX=dbV4LookTargetX;
 const float targetY=dbV4LookTargetY;
 const float gazeStep=min(1.0f,delta/190.0f);
 dbV4GazeX+=(targetX-dbV4GazeX)*gazeStep;
 dbV4GazeY+=(targetY-dbV4GazeY)*gazeStep;
 const int centers[2]={w/3,2*w/3};
 const int baseY=h/2-8;
 for(int i=0;i<2;i++){
  bool wink=dbEyeAction==(i==0?2:3);
  float target=(sleepy||blink||wink)?.08f:1.0f;
  float speed=delta/(target<dbV4EyeLids[i]?85.0f:145.0f);
  dbV4EyeLids[i]+=max(-speed,min(speed,target-dbV4EyeLids[i]));
  float lid=dbV4EyeLids[i];
  int x=centers[i]+(int)dbV4GazeX,y=baseY+(int)dbV4GazeY;
  int halfHeight=max(1,(int)(14.0f*lid)),halfWidth=11;
  if(mood=="surprised"&&!sleepy){halfWidth=8;halfHeight=max(1,(int)(17.0f*lid));}
  if(mood=="confused"&&i==1)halfHeight=max(2,halfHeight-6);
  if(mood=="love"&&!sleepy&&lid>.65f){
   dbScreen.fillCircle(x-5,y-4,6,fg);dbScreen.fillCircle(x+5,y-4,6,fg);
   dbScreen.fillTriangle(x-11,y-2,x+11,y-2,x,y+13,fg);
  }else if(halfHeight<=3)dbScreen.fillRoundRect(x-halfWidth,y-1,halfWidth*2,3,1,fg);
  else dbScreen.fillRoundRect(x-halfWidth,y-halfHeight,halfWidth*2,halfHeight*2,min(6,halfHeight),fg);
  if(!sleepy){
   if(mood=="angry")dbScreen.drawLine(x-12,y-19+(i?5:0),x+12,y-19+(i?0:5),fg);
   else if(mood=="confused")dbScreen.drawLine(x-11,y-20+(i?5:0),x+11,y-20+(i?0:5),fg);
   else if(mood=="surprised")dbScreen.drawFastHLine(x-9,y-22,18,fg);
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
uint8_t dbV4LastAction=255;
unsigned long dbV4IdleStart=0,dbV4NextIdle=30000UL;
const char* dbV4ActionName(uint8_t id){
 static const char* names[]={"SNEAKY PEEK","HERO LANDING","RESPAWN!","CRICKET SIX!","SLEEPY HEAD","TINY DANCE","PIXEL CHOMP","POWER UP!","AFTERNOON","VICTORY!"};
 return names[id%10];
}
void dbV4IdleTick(unsigned long now){
 if(dbSleeping||running||touchMoodUntil||(dbLastInteraction&&now-dbLastInteraction<3500UL)){
  dbV4IdleAction=255;dbV4NextIdle=now+30000UL;return;
 }
 if(dbV4IdleAction!=255&&now-dbV4IdleStart>=3600UL){
  dbV4IdleAction=255;dbV4NextIdle=now+30000UL;
 }
 if(dbV4IdleAction==255&&(long)(now-dbV4NextIdle)>=0){
  uint8_t pick=(uint8_t)random(10);
  // Sleepy Head is a brief idle scene, not the device sleep state.
  // Offer it occasionally after inactivity, never every cycle.
  if(dbV4LastSleepyScene==0 || now-dbV4LastSleepyScene>=120000UL){
   if(random(100)<35)pick=4;
  }
  if(pick==4 && dbV4LastSleepyScene && now-dbV4LastSleepyScene<120000UL)pick=(uint8_t)random(4);
  if(pick==dbV4LastAction)pick=(pick+1+(uint8_t)random(9))%10;
  if(pick==4)dbV4LastSleepyScene=now;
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
 case 1:{ // Hero descent, impact ring and sparks
 int drop=t<1050?-33+33*ease(t/1050.0f):0;
 float op=t<1050?.65f:t<1850?.22f:.22f+.78f*ease((t-1850)/750.0f);
 eyes(0,drop,op);
 if(t<1350){dbScreen.drawLine(15,42+drop,38,35+drop,fg);dbScreen.drawLine(113,42+drop,90,35+drop,fg);}
 if(t>=1050&&t<2450){int radius=4+54*ease((t-1050)/1400.0f);dbScreen.drawRoundRect(64-radius,54-radius/7,radius*2,radius/3+1,3,fg);}
 if(t>=1250&&t<2300)for(int k=0;k<7;k++)spark(64+(k-3)*15,52-(int)(22*ease((t-1250)/950.0f)*(k%2?1:.6f)),2);
 if(t>2700){spark(17,16,4);spark(111,16,4);}break;}
 case 2:{ // 3 Respawn
  if(t<1000)eyes((int)(5*sin(t/40.0f)),0,t%180<50?.12f:1);
  else if(t<2300){dbText(25,13,"RESPAWNING",fg,1);dbScreen.drawRect(19,34,90,9,fg);
   dbScreen.fillRect(21,36,(int)(86*ease((t-1000)/1300.0f)),5,fg);}
  else{eyes(0,-5*(1-ease((t-2300)/400.0f)),1);spark(64,12,4);}break;}
 case 3:{ // Cricket approach, bat swing, flying six
 if(t<900){int bx=120-100*ease(t/900.0f),by=17+22*ease(t/900.0f);eyes((bx-64)/10,0,1);dbScreen.fillCircle(bx,by,3,fg);}
 else if(t<1450){float q=ease((t-900)/550.0f);eyes(0,0,.5f);dbScreen.drawLine(12+35*q,57,38+42*q,18,fg);dbScreen.drawLine(16+35*q,57,42+42*q,18,fg);dbScreen.fillCircle(34+65*q,34-22*q,3,fg);}
 else if(t<2550){float q=(t-1450)/1100.0f;int bx=105-95*q,by=38-30*sin(3.14159f*q)-12*q;eyes((bx-64)/13,-2,1);dbScreen.fillCircle(bx,by,3,fg);for(int k=1;k<4;k++)dbScreen.fillCircle(bx+k*7,by+k*2,1,fg);}
 else{eyes(0,-3,1);dbText(40,46,"SIX!",fg,2);for(int k=0;k<7;k++)spark(10+k*18,14+(k%3)*7,2+k%2);}break;}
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
 case 7:{ // Power-up charge, tremble and energy burst
 float charge=ease(t/2000.0f);
 eyes((int)(t<2300?sin(t/37.0f)*charge*3:0),0,1-.55f*charge);
 for(int side=-1;side<=1;side+=2){int x=64+side*49;float zig=5+charge*9;dbScreen.drawLine(x,15,x-side*zig,29,fg);dbScreen.drawLine(x-side*zig,29,x+side*3,30,fg);dbScreen.drawLine(x+side*3,30,x-side*zig,49,fg);}
 for(int k=0;k<6;k++){float a=k*3.14159f/3+t/430.0f,rad=12+charge*18;dbScreen.fillCircle(64+cos(a)*rad,34+sin(a)*rad,1,fg);}
 if(t>2050)for(int k=0;k<12;k++){float a=k*3.14159f/6,rad=12+55*ease((t-2050)/1100.0f);dbScreen.drawLine(64+cos(a)*(rad-7),34+sin(a)*(rad-7),64+cos(a)*rad,34+sin(a)*rad,fg);}
 if(t>2850)eyes(0,0,.9f);break;}
 case 8:{ // Golden hour with sun rays, drifting clouds, bird
 int x=139-167*ease(t/3600.0f),bird=125-135*ease(t/3100.0f);
 dbScreen.drawCircle(20,14,8,fg);
 for(int k=0;k<8;k++){float a=k*3.14159f/4;dbScreen.drawLine(20+cos(a)*11,14+sin(a)*11,20+cos(a)*14,14+sin(a)*14,fg);}
 dbScreen.drawCircle(x,15,7,fg);dbScreen.drawCircle(x+10,12,9,fg);dbScreen.drawLine(x-7,22,x+18,22,fg);
 dbScreen.drawLine(bird,31,bird+4,29+2*sin(t/160.0f),fg);dbScreen.drawLine(bird+4,29+2*sin(t/160.0f),bird+8,31,fg);
 eyes((int)(4*sin(t/1000.0f)),3,.85f);dbScreen.drawRoundRect(59,49,10,8,4,fg);
 if(t>2700)spark(111,42,2);break;}
 default:{ // Victory crouch, jump, trophy, falling confetti
 int crouch=t<700?5*ease(t/700.0f):0;
 int jump=t>=700&&t<1900?-18*sin(3.14159f*(t-700)/1200.0f):0;
 eyes(0,crouch+jump,t<700?.8f:1);
 if(t>1050){int q=11*ease((t-1050)/600.0f);dbScreen.drawRect(56,51-q,16,11,fg);dbScreen.drawLine(60,51-q,64,55-q,fg);dbScreen.drawLine(64,55-q,68,51-q,fg);dbScreen.drawLine(64,55-q,64,59-q,fg);}
 if(t>1450)for(int k=0;k<24;k++)dbScreen.fillRect((k*37+11)%128,(int)(k*19+(t-1450)/14)%64,2+k%2,2,fg);
 if(t>2450){spark(12,12,4);spark(115,12,4);dbScreen.drawRoundRect(57,45,14,10,5,fg);}break;}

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
 // Animated robot face and original idle mini-scenes take priority on the Face page.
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
 if((page==0||page==3) && !dbSleeping)dbUpdateEyes();
 static String lastFrame="";
 String frame=String(page)+":";
 if(page==0)frame+=mood+":"+String(dbEyeAction)+":"+String(dbSleeping)+":"+String(millis()/45UL)
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 +":"+String(dbV4IdleAction)
#endif
 ;
 else if(page==1)frame+=timeText;
 else if(page==2)frame+=String(workPhase)+":"+timerText;
 else frame+=String(happiness)+":"+String(energy)+":"+mood+":"+String(dbEyeAction)+":"+String(millis()/45UL);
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
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
  if(dbV4IdleAction!=255) dbV4DrawIdle(fg,millis());
  else dbFace(w,h,fg);
#else
  dbFace(w,h,fg);
#endif
 }else if(page==1){
  dbText(3,3,"CLOCK",fg,1);
  dbText(3,h/2-8,timeText,fg,w>=160?2:1);
 }else if(page==2){
  dbText(3,3,workPhase?"FOCUS":"BREAK",fg,1);
  dbText(3,h/2-8,timerText,fg,w>=160?3:2);
 }else{
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
  dbDrawRabbit(fg);
#else
  dbText(3,3,"VIRTUAL PET",fg,1);
  dbText(3,h/2-10,"Happy "+String(happiness),fg,1);
  dbText(3,h/2+5,"Energy "+String(energy),fg,1);
#endif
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
