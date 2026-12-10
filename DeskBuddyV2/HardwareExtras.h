#pragma once
/*
 Optional hardware extension for DeskBuddyV2.ino.
 Enable by changing ENABLE_HARDWARE_EXTRAS to 1 in DeskBuddyV2.ino.
 Parts: one small servo, one push-button or active-low digital touch module,
 and one ACTIVE buzzer (not a speaker).
 IMPORTANT: Power the servo from a suitable separate regulated supply,
 not directly from an ESP GPIO; connect grounds together.
 Confirm pins against your exact board pinout before wiring.
*/
#if ENABLE_HARDWARE_EXTRAS
#if defined(ESP32)
#include <ESP32Servo.h> // Install ESP32Servo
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
#if DISPLAY_TYPE == 3 || DISPLAY_TYPE == 4
#error "ESP8266 TFT SPI pins conflict with default servo/buzzer pins. Disable extras or reassign hardware GPIOs."
#endif
#include <Servo.h> // ESP8266 core Servo library
#define SERVO_PIN 14 // D5
#define TOUCH_PIN 12 // D6
#define BUZZER_PIN 13 // D7
#endif
Servo head;
unsigned long lastMove=0,lastPress=0,beepUntil=0;
bool lastButton=HIGH;
int headAngle=90;
void extrasSetup(){
pinMode(TOUCH_PIN,INPUT_PULLUP);
pinMode(BUZZER_PIN,OUTPUT);
digitalWrite(BUZZER_PIN,LOW);
#if defined(ESP32)
head.setPeriodHertz(50);
head.attach(SERVO_PIN,500,2400);
#else
head.attach(SERVO_PIN);
#endif
head.write(90);
}
void extrasLoop(){
unsigned long t=millis();
bool pressed=digitalRead(TOUCH_PIN)==LOW;
if(pressed && lastButton==HIGH && t-lastPress>250UL){
 lastPress=t;mood="happy";happiness=min(100,happiness+5);
 digitalWrite(BUZZER_PIN,HIGH);beepUntil=t+110UL;
}
lastButton=pressed;
if(beepUntil && (long)(t-beepUntil)>=0){digitalWrite(BUZZER_PIN,LOW);beepUntil=0;}
if(t-lastMove>3000UL){lastMove=t;headAngle=(headAngle==90)?65:((headAngle==65)?115:90);head.write(headAngle);}
}
#endif
