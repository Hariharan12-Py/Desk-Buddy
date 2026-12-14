#pragma once
/*
 Optional hardware extension for DeskBuddyV3.ino.
 Enable by changing ENABLE_HARDWARE_EXTRAS to 1 in DeskBuddyV3.ino.
 Parts: optional servo, one TTP223 digital touch module,
 and one ACTIVE buzzer (not a speaker).
 TTP223 modules commonly output HIGH when touched. Set TOUCH_ACTIVE_LEVEL to LOW
 only if your particular sensor is configured for active-low output.
 IMPORTANT: Power the servo from a suitable separate regulated supply,
 not directly from an ESP GPIO; connect grounds together.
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
unsigned long lastMove=0,lastPress=0,beepUntil=0;
bool lastButton=false;
int headAngle=90;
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
void extrasLoop(){
unsigned long t=millis();
#if ENABLE_TOUCH
bool pressed=digitalRead(TOUCH_PIN)==TOUCH_ACTIVE_LEVEL;
if(pressed && !lastButton && t-lastPress>250UL){
 lastPress=t;mood="happy";happiness=min(100,happiness+5);
 #if ENABLE_BUZZER
 digitalWrite(BUZZER_PIN,HIGH);beepUntil=t+110UL;
#endif
}
lastButton=pressed;
#endif
#if ENABLE_BUZZER
if(beepUntil && (long)(t-beepUntil)>=0){digitalWrite(BUZZER_PIN,LOW);beepUntil=0;}
#endif
#if ENABLE_SERVO
if(t-lastMove>3000UL){lastMove=t;headAngle=(mood=="sleepy")?90:((mood=="happy"||mood=="love")?((headAngle==65)?115:65):((mood=="surprised")?110:90));head.write(headAngle);}
#endif
}
#endif
