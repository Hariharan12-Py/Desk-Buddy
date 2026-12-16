#pragma once
/*
 Optional hardware extension for DeskBuddyV3.ino.
 Enable by changing ENABLE_HARDWARE_EXTRAS to 1 in DeskBuddyV3.ino.
 Parts: optional servo, one TTP223 digital touch module,
 and one ACTIVE buzzer (not a speaker).
 TTP223 modules commonly output HIGH when touched. Set TOUCH_ACTIVE_LEVEL to LOW
 only if your particular sensor is configured for active-low output.
 Optional servo support is compiled only when ENABLE_SERVO is explicitly 1.
 Confirm pins against your exact board pinout before wiring.
*/
#if ENABLE_HARDWARE_EXTRAS
#ifndef ENABLE_SERVO
#define ENABLE_SERVO 0 // No servo in the default V3 hardware build
#endif
#ifndef ENABLE_TOUCH
#define ENABLE_TOUCH 1
#endif
#ifndef ENABLE_BUZZER
#define ENABLE_BUZZER 1
#endif
#if ENABLE_BUZZER && !ENABLE_TOUCH
// The buzzer is triggered by touch events in this version.
#endif
#if defined(ESP32)
#if ENABLE_SERVO
#include <ESP32Servo.h> // Install ESP32Servo
#endif
#if defined(CONFIG_IDF_TARGET_ESP32C3)
#define SERVO_PIN 3
#define TOUCH_PIN 4
#define BUZZER_PIN 5
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
#define SERVO_PIN 4
#define TOUCH_PIN 5
#define BUZZER_PIN 6
#else
#define SERVO_PIN 25
#define TOUCH_PIN 19
#define BUZZER_PIN 26
#endif
#elif defined(ESP8266)
#if (DISPLAY_TYPE == 3 || DISPLAY_TYPE == 4) && (ENABLE_SERVO || ENABLE_BUZZER)
#error "ESP8266 TFT SPI pins conflict with default servo/buzzer pins. Disable extras or reassign hardware GPIOs."
#endif
#if ENABLE_SERVO
#include <Servo.h> // ESP8266 core Servo library
#endif
#define SERVO_PIN 14 // D5
#define TOUCH_PIN 12 // D6
#define BUZZER_PIN 13 // D7
#endif

#define TOUCH_ACTIVE_LEVEL HIGH
#if ENABLE_SERVO
Servo head;
#endif
// Debounced touch gestures: short tap, second tap within 800 ms, long hold.
unsigned long touchDownAt=0, touchLastTapAt=0, touchDebounceAt=0;
unsigned long beepUntil=0,secondBeepAt=0,touchMoodUntil=0;
String moodBeforeTouch="happy";
uint8_t touchTapCount=0;
bool lastButton=false, touchLongHandled=false;
#if ENABLE_SERVO
unsigned long lastMove=0;
int headAngle=90;
#endif
void extrasSetup(){
#if ENABLE_TOUCH
pinMode(TOUCH_PIN,INPUT);
lastButton=(digitalRead(TOUCH_PIN)==TOUCH_ACTIVE_LEVEL);
#endif
#if ENABLE_BUZZER
pinMode(BUZZER_PIN,OUTPUT);
digitalWrite(BUZZER_PIN,LOW);
#endif
#if ENABLE_SERVO
#if defined(ESP32)
head.setPeriodHertz(50);
head.attach(SERVO_PIN,500,2400);
#else
head.attach(SERVO_PIN);
#endif
head.write(90);
#endif
}
// V4 gesture policy: 1=happy, 2=love, 3=confused, 4+=angry.
// Tap sequences resolve after a short quiet window, so 4 taps are not
// mistaken for two double-taps. Long hold (1.2s) still toggles sleep.
void dbV4TouchReaction(uint8_t count,unsigned long t){
 if(dbSleeping){dbSleeping=false;buddyMessage="Awake and ready!";mood="happy";}
 else{
  if(count==1){mood="happy";buddyMessage="Hi there!";happiness=min(100,happiness+3);}
  else if(count==2){mood="love";buddyMessage="Feeling loved!";happiness=min(100,happiness+8);}
  else if(count==3){mood="confused";buddyMessage="Three taps? Curious!";}
  else {mood="angry";buddyMessage="Hey! Too many pokes!";}
  energy=max(0,energy-1);
  touchMoodUntil=t+2100UL;
 }
 dbLastInteraction=t;
#if ENABLE_BUZZER
 digitalWrite(BUZZER_PIN,HIGH);beepUntil=t+65UL;
 secondBeepAt=(count>=2)?t+170UL:0;
#endif
}
void extrasLoop(){
 unsigned long t=millis();
#if ENABLE_TOUCH
 bool pressed=digitalRead(TOUCH_PIN)==TOUCH_ACTIVE_LEVEL;
 if(pressed!=lastButton && t-touchDebounceAt>=35UL){
  touchDebounceAt=t;lastButton=pressed;
  if(pressed){touchDownAt=t;touchLongHandled=false;}
  else if(!touchLongHandled && !dbSleeping && t-touchDownAt>=600UL && t-touchDownAt<1200UL){
   int currentPage=selectedPage<0?(t/4000UL)%4:selectedPage;
   selectedPage=(currentPage+1)%4;
   touchTapCount=0;
   dbLastInteraction=t;
  }
  else if(!touchLongHandled && t-touchDownAt>=35UL){
   if(touchTapCount>0&&t-touchLastTapAt>1000UL)touchTapCount=0;
   if(touchTapCount==0&&touchMoodUntil==0)moodBeforeTouch=mood;
   if(touchTapCount<4)touchTapCount++;
   touchLastTapAt=t;
   dbLastInteraction=t;
   // Resolve triple and quadruple gestures without waiting for timeout.
   if(touchTapCount>=3){
    uint8_t count=touchTapCount;
    if(count==4)touchTapCount=0;
    dbV4TouchReaction(count,t);
   }
  }
 }
 if(lastButton&&!touchLongHandled&&t-touchDownAt>=1200UL){
  touchLongHandled=true;touchTapCount=0;touchMoodUntil=0;
  dbSleeping=!dbSleeping;dbLastInteraction=t;
  buddyMessage=dbSleeping?"Taking a nap...":"Awake and ready!";
  mood=dbSleeping?"sleepy":"happy";
#if ENABLE_BUZZER
  digitalWrite(BUZZER_PIN,HIGH);beepUntil=t+140UL;secondBeepAt=0;
#endif
 }
 if(touchTapCount>=3&&!lastButton&&t-touchLastTapAt>=1000UL)touchTapCount=0;
 if(touchTapCount>0&&touchTapCount<3&&!lastButton&&t-touchLastTapAt>=1000UL){
  uint8_t taps=touchTapCount;touchTapCount=0;
  dbV4TouchReaction(taps,t);
 }
 if(touchMoodUntil&&(long)(t-touchMoodUntil)>=0){
  mood=moodBeforeTouch;touchMoodUntil=0;
 }
#endif
#if ENABLE_BUZZER
 if(beepUntil&&(long)(t-beepUntil)>=0){digitalWrite(BUZZER_PIN,LOW);beepUntil=0;}
 if(secondBeepAt&&(long)(t-secondBeepAt)>=0){digitalWrite(BUZZER_PIN,HIGH);beepUntil=t+75UL;secondBeepAt=0;}
#endif
#if ENABLE_SERVO
 if(t-lastMove>3000UL){lastMove=t;headAngle=(mood=="sleepy")?90:((mood=="happy"||mood=="love")?((headAngle==65)?115:65):((mood=="surprised")?110:90));head.write(headAngle);}
#endif
}

#endif
#if ENABLE_BUZZER
if(beepUntil && (long)(t-beepUntil)>=0){digitalWrite(BUZZER_PIN,LOW);beepUntil=0;}
if(secondBeepAt && (long)(t-secondBeepAt)>=0){digitalWrite(BUZZER_PIN,HIGH);beepUntil=t+75UL;secondBeepAt=0;}
#endif
#if ENABLE_SERVO
if(t-lastMove>3000UL){lastMove=t;headAngle=(mood=="sleepy")?90:((mood=="happy"||mood=="love")?((headAngle==65)?115:65):((mood=="surprised")?110:90));head.write(headAngle);}
#endif
}
#endif
