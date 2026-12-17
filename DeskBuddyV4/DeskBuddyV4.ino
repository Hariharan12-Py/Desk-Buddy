/*
 DeskBuddy V4 - no additional sensors required.
 Supported: ESP32 family and ESP8266. WiFi phone dashboard.
 Time: synced from phone browser, no internet or RTC required.
 V4 hardware: ESP32-S3 Super Mini, 128x64 I2C OLED, HW-763 touch and active buzzer.
 Optional hardware code lives in HardwareExtras.h; no servo is required.
*/
#define ENABLE_HARDWARE_EXTRAS 1
#define ENABLE_SERVO 0
#define ENABLE_TOUCH 1
#define ENABLE_BUZZER 1
// Select display: 0=browser, 1=SSD1306, 2=SH1106, 3=ST7735,
// 4=ST7789 (240x240), 5=I2C character LCD.
#define DISPLAY_TYPE 0
#define OLED_ADDRESS 0x3C
#define LCD_ADDRESS 0x27
#define LCD_COLS 16
#define LCD_ROWS 2
#if defined(ESP32)
#include <WiFi.h>
#include <WebServer.h>
WebServer server(80);
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
ESP8266WebServer server(80);
#else
#error "Select ESP32 or ESP8266 board"
#endif
// Hardware and display adapters are included after shared state declarations.
const char* ssid="DeskBuddy-Robot";
const char* pass="buddy1234";
String mood="happy";
int happiness=70,energy=80;
bool running=false,workPhase=true;
unsigned long phaseStart=0,phaseDuration=25UL*60000UL;
unsigned long lastPetDecay=0,clockSetMillis=0;
unsigned long clockSeconds=0;
bool clockReady=false;
int reminderMinute=-1;
String reminderText="Take a break";
bool reminderTriggered=false;
bool phaseAlert=false;
unsigned long alertId=0,reminderId=0;
unsigned long completedFocus=0;
String buddyMessage="Ready to study!";
bool dbSleeping=false;
unsigned long dbLastInteraction=0;
unsigned long touchMoodUntil=0;
// Automatic deep sleep disabled: Sleepy Head is a temporary idle animation.
String fmtTime(unsigned long seconds);
unsigned long localSeconds();
#include "DisplayAdapter.h"
#include "HardwareExtras.h"
#include "StorageAdapter.h"
const char page[] PROGMEM=R"HTML(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>DeskBuddy V4</title><style>
body{font:16px system-ui;background:#10182a;color:#eefaff;text-align:center;max-width:470px;margin:auto;padding:12px}
section{background:#202e49;border-radius:16px;padding:14px;margin:12px 0}
button,input{padding:10px;margin:4px;border-radius:10px;border:0}
button{background:#88e3ed;color:#102336}input{max-width:90%}
canvas{width:320px;max-width:100%;height:auto;background:#000;border-radius:12px;image-rendering:pixelated}
</style></head><body><h2>🤖 DeskBuddy V4</h2>
<canvas id="face" width="128" height="64" aria-label="Buddy rabbit OLED preview"></canvas>
<section><h3 id="clock">Clock not synced</h3><button onclick="sync()">Sync clock from phone</button></section>
<section><h3 id="timer">25:00</h3><button onclick="cmd('/timer?action=start')">Start</button><button onclick="cmd('/timer?action=pause')">Pause</button><button onclick="cmd('/timer?action=reset')">Reset</button><p id="phase">Focus session</p></section>
<section><h3>Study progress</h3><p id="stats">0 completed focus sessions</p><p id="buddyMessage">Ready to study!</p></section>
<section><h3>Virtual pet</h3><p id="pet">Loading...</p><label>Happiness <progress id="happyBar" max="100" value="70"></progress></label><p><label>Energy <progress id="energyBar" max="100" value="80"></progress></label></p><button onclick="cmd('/pet?action=play')">Play</button><button onclick="cmd('/pet?action=rest')">Rest</button><button onclick="cmd('/pet?action=care')">Care</button></section>
<section><h3>Expressions</h3><div id="moods"></div><button onclick="cmd('/sleep?action=toggle')">Sleep / Wake</button><p>Tap = happy, double tap = love, hold for 0.6–1.2s and release to advance Face → Clock → Timer → Pet. Hold through 1.2s for sleep/wake.</p></section>
<section><h3>Display page</h3><button onclick="cmd('/display?page=auto')">Auto</button><button onclick="cmd('/display?page=0')">Face</button><button onclick="cmd('/display?page=1')">Clock</button><button onclick="cmd('/display?page=2')">Timer</button><button onclick="cmd('/display?page=3')">Pet</button></section>
<section><h3>Daily reminder</h3><input type="time" id="when"><input id="message" value="Time to stretch"><button onclick="remind()">Set reminder</button><p id="remindStatus"></p></section>
<section><button onclick="speak('Hello! I am DeskBuddy, your study companion.')">🔊 Talk from phone</button><p>Voice uses your browser's speech synthesis, not an ESP speaker.</p></section>
<p id="status">Ready</p><p id="sleepStatus">Buddy is awake</p>
<script>
let mood='happy', sleeping=false, lastAlertId=0, lastReminderId=0;
// Automatic blinks and occasional single-eye winks, browser face only.
let eyeAction='none', eyeActionUntil=0, nextEyeAction=Date.now()+2500;
const c=document.getElementById('face'),g=c.getContext('2d');
// Exact 128x64 monochrome assets from deskbuddy-wiring at ed8aa5f.
const bunnyBits={"Happy":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADAAAAAAAAAAAAAAAAAAAAAwAAAAAAAAAAAAAAAAAAAAcAAAAAAAAAAAAAAADgAAAGBwAAAAAAAAAAAAAB8AAABg8AAAAAAAAAAAAAAzAAAAYeAAAAAAAAAAAAAAY/gAAEPgAAAAAAAAAAAACMPYAAADgAAAAAAAAAAAAB2GDAAABwAAAAAAAAAAD/wfhBn8AAQAAAAAAAAAAA/+E4Ab/AAAAAAAAAAAAAB4B/OANgPAADwAAAAAAAAB8AC5AHwBwAD8AAAAAAAAB4AAEADPgHAA8AAAAAAAAA8AHAAAAcA4AAAAAAAAAAAcAOAAAAB4DAAAAAAAAAAAcAHgAAAAPAYAAAAAAAAAAPADAAAAAA4HAAAAAAAAAAPADwAAAAAHAcAAAAAAAAAHgBwAAAAAA4HAAAAAAAAADgAcAAAAAAHAcAAAAAAAAB4AMAAAAAABwHgAAAAAAAA4AGAAAAAAAEAcAAAAAAAAeADgAAAAAABwHgAAAAAAAcAAwAAAAAAAMAYAAAAAAAHAAIH8AAAD8DAHAAAAAAADAAOH/gAAB/wYAYAAAAAABwADD+EAAAB+GAHAAAAAABwAAx/AAAAAPxwA4AAAAAAcAAcfgMAAED8MAOAAAAAAMAAOHwHAADgfDgBwAAAAAHAAHj8BwAA4H4YAOAAAAADgABw/AMAAMB+GABwAAAAA4AAcPwAAAAAfhgAcAAAAAYAAeD8AAAAAH4MADgAAAAOAAHg/gAAAAB+DAAYAAAAHAAB4P4BAACA/g4AHAAAABwAAeD/AwAAgf4OABwAAAA4AAPAf4IAAEP8BgAGAAAAMAAHgD/8AAB//AcABwAAAHAAB4A/+AAAP/gHAAcAAADgAA8AD/AICA/gA4AHAAAA4AAOAAfAGZgHwAHAA4AAAOAAHwNAAA9wAAiBwAOAAAHAAD8G0AAAIAAZQ8ADgAABwAA+BJAAAAAAEAPgA4AAAcAAfgAAAAAAAAAB8AOAAAHAAP8AAAAAAAAAA/gHgAABwAH/gA/wAAAH8Af8B4AAAcAD/4Af+AAAH/wH/58AAAHgB/2Af/4AAD/+B///AAAB4A/9wP//AAB//w7//wAAAPg/8OD//wAAf/+cP/wAAAD///Bx8++AAPPvuA/4AAAAf//gOfvvgADz77AH8AAAAD//j//777//++/+AAAAAAA//wf/++8///vvvgAAAAAAD/wAAPPuAABz7wAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==","Blink":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAHgAAAAAAAAAAAAAAAAAAAH+AAAAAAAAAAAAAAAAAAAD/4CAAAAAAAAAAAAAAAAAA4fBwAAAAAAAAAAAAAAAAAOBw3AAAAAAAAAAAAAAAAABwOYwAAAAAAAAAAAAAAAAAcBuOAAAAAAAAAAAAAAAAADgfDwAAAAAAAAAAAAAAAAAcDg8AAAAAAAAAAAAAAAAADg4DAAAAAAAAAAAAAAAAAA8MAwAAAAAAAAAAAAAAAf4PjAMH4AAAAAAAAAAAAAf//wwH//AAAAAAAAAAAAAf//+AB//8AAAAAAAAAAAAf4PDgAx4fwAAAAAAAAAAAf4OAAAAHh+AAAAAAAAAAAP8PAAAAAcPwAAAAAAAAAAP+HAAAAABx+AAAAAAAAAAH/ngAAAAAePwAAAAAAAAAD/zwAAAAABz+AAAAAAAAAB/54AAAAAAOfwAAAAAAAAB/8cAAAAAABz+AAAAAAAAA//OAAAAAAAMfwAAAAAAAAf/nAAAAAAADn+AAAAAAAAP/zwAAAAAAAc/wAAAAAAAH/84AAAAAAADP+AAAAAAAD/+MAAAAAAAA5/wAAAAAAB//nAAAAAAAAGf+AAAAAAA//zgAAAAAAABj/wAAAAAAf/8YAAAAAAAAM/+AAAAAAP/+MAAAAAAAADH/wAAAAAD//nAAAAAAAAAx/+AAAAAB//4wD/AAAB/gOf/wAAAAA//8cB/8AAA/8Bn/8AAAAAP/+HA//gAAf/gY//gAAAAH//hgf/8AAP/8GP/8AAAAB//4YPwfAAH4fhj//gAAAA//8ODwB4AB4B4cf/4AAAAf//HA4AOAAcAODH//AAAAH//hgAAAAAAAAA4//wAAAD//44AAAAAAAAAHP/+AAAA//8eAAAAZkAAABx//gAAAP/+HgIAAD/AACQef/8AAAD//hwVgAAAAAByDj//AAAA//wcAQAAAAAAAA4//wAAAP/4HAAAAAAAAAAOP/8AAAD/8B4AAAAAAAAAHj//AAAAf+AOAAAAAAAAABwf/wAAAD/ABgAIAAQAAAA4D/8AAAAfAAeAP4AeAD8AeAf+AAAAAAADgH/AEgDfwHAD/AAAAAAAA8D/YAGAH+DgAPgAAAAAAAHh/wA/gD/jwAAAAAAAAAAAf/8Af+A9/4AAAAAAAAAAAA/3Af/wPf4AAAAAAAAAAAAB9xn/4DngAAAAAAAAAAAAAPcQAAA5wAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==","Wink":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAB8AAAAAAAAAAAAAAAAAAAA/wAAAAAAAAAAAAAAAAAAAf+A4AAAAAAAAAAAAAAAAAGD4fAAAAAAAAAAAAAAAAABwOP4AAAAAAAAAAAAAAAAAMB3nAAAAAAAAAAAAAAAAADgPxwAAAAAAAAAAAAAAAAAcD4eAAAAAAAAAAAAAAAAAHgeHgAAAAAAAAAAAAAAAAA4HAYAAAAAAAAAAAAAAAAAHhwGAAAAAAAAAAAAAAAD/h8YBgAAAAAAAAAAAAAAH///GA9/gAAAAAAAAAAAAH///wAP/+AAAAQAAAAAAAD/h4cAGfHwAAAMAAAAAAAD/h4AAAB4/AAADAAAAAAAB/h4AAAAHj4AAB4AAAAAAA/w8AAAAA8fAAA/AAAAAAA/48AAAAADz4AAcYAAAAAAf+OAAAAAAcfAAODAAAAAAP/HAAAAAADj4Afg+AAAAAH/jgAAAAAAc/AA4EAAAAAD/5wAAAAAADn4AGBAAAAAB/84AAAAAAAY/AAQQAAAAA/+OAAAAAAAHP4AGOAAAAA//nAPwAAAAAx/ABPwAAAAf/xgPuAAAAAGf4AR4AAAAP/84HwQAAAABj/AAMAAAAD/+MD4GAAAAAc/4ABAAAAB//nA8DwAAAADH/AAAAAAA//xwfA8AAAAAx/4AAAAAAf/8YPwPAAAAAGf/AAAAAAP//GD8AQAAAABn/4AAAAAD//jg/AEAAAAAY/+AAAAAB//44PwBAAAAMGP/wAAAAAf/8MD+AwAAAfhj/+AAAAAP//DAfwcAAB/4M//wAAAAD//xwD+GAAH/gHH/8AAAAB//4cAf/gAB/+A5//gAAAAf/+OAD/wAAAfgGP/8AAAAP//HAA/wAAAA8Az//AAAAD//xwADwBOQAAAOf/4AAAA//48DQAAO4AASDn/+AAAAP/8OBsAAAAAAJgZ//wAAAD//DgSAAAeAAAAGf/8AAAA//g4AAAAP4AAABn//AAAAP/wOAAAAH+AAAB5//wAAAB/4B4AAAB/gAAAeP/8AAAAP4AOAA8Af4B+APD//AAAAD8ADwA/gD8A/4Dwf/wAAAAAAAcA/8AOA//B4D/4AAAAAAADgP/gAAP/58AP4AAAAAAAAcH/MAAG//+AA+AAAAAAAADx9xD/xvP/gAAAAAAAAAAAf+cZ/8b3/8AAAAAAAAAAAAH3mf/G98AAAAAAAAAAAAAA9xAAAHOAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==","Excited":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA4AAAAAAAAAAAAAAAAAAAAPgAAAAAAAAAAAAAAAAAAAHfAAAAAAAAAAAAAAAAAAABw4AAAAAAAAAAAA+AAAAAAcOAAAAAAAAAAAA/4AAAAAHHgAAAAAAAAAAAMPAYAAABzwAAAAAAAAAAAHB4PAAAAd4AAAAAAAAAAAA4HG4AAAH8AAAAAAAAAAAAGAzGAAAB+AAAAAAAAAAAABwPxwAAAeAAAAAAAAAAAAAOD4eAAAHAAAAAAAAAAAAABwcBgAAAAAOAAAAAAAAAAAcHAYAAAAAPwAAAAAAAAH8DxwOH8AAAHsAAAAAAAAH/34cDn/wAADzgAAAAAAAH///AB//+AAB4YAAAAAAAH/Dx4AZ4f4AB+GAAAAAAAD/DgAAADh/gA/5gAAAAAAD/DwAAAAOH8AA/4AAAAAAB/jwAAAAB4/wAB8AAAAAAB/x4AAAAAHH+AAAAAAAAAA/44AAAAAA5/wAAAAAAAAAf+cAAAAAAHP+AAAAAAAAAP/OAAAAAAAx/4AAAAAAAAH/jgAAAAAAOP/AAAAAAAAH/5wAAAAAABz/4AAAAAAAD/84AAAAAAAMf/AAAAAAAB//MAAAAAAABn/4AAAAAAA//jAAAAAAAAY//AAAAAAAf/5gAAAAAAAHP/4AAAAAAP/8YYAAAAAAQx//AAAAAAD//OHgAAAAAcOf/4AAAAAB//jB+AAAAAfBn//AAAAAA//4wP4AAAAfgY//wAAAAAf/+MA/gAAAfwGP/+AAAAAH//DAD+AAAfwAh//wAAAAD//xgAP4AAfgAMf/8AAAAA//4YAP+AAP+ADD//gAAAAf/+GAP/AAB/8Aw//4AAAAH//Dgf+AAAD/wOH//AAAAD//xwH4AAAAH8Bx//wAAAA//4YBwAAAAAHAMP/+AAAAP/+OAAAA3MAAAHj//gAAAD//Hg2AAH+AANA4f/4AAAA//hwbAAB/AAH4GD/+AAAAP/wcEAAA/4AAABg//gAAAD/8HAAAAf/AAAAYH/4AAAA/8B4AAAD/wAAAeAf8AAAAH+AGAAAAf4AAAHAD+AAAAA/ABwAPAH8AeADwAfAAAAAAAAcAP8A/AP4A4AAAAAAAAAADwH/gHgP/AeAAAAAAAAAAAcD/MAAEf4OAAAAAAAAAAADx9xAADPfPAAAAAAAAAAAAf+cQABj3/gAAAAAAAAAAA//3Gf/c5//gAAAAAAAAAAAB9xj/HOfQAAAAAAAAAAAAAPcQAAjnAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==","Sleepy":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAB/gAAAAAAAAAAAAAAAAAAAf8AAAAAAAAAAAAAAAAAAAH/AAAAAAAAAAAAAAAAAAAADgAAAAAAAAAA8AAAAAAAABwAAAAAAAAAAfwAAAAAAAA8AAAAAAAAAAP+A4AAAB/geAAAAAAAAAADBweAAAA/4PAAAAAAAAAAA4PMwAAAH+H/AAAAAAAAAAGB3GAAAAHB/wAAAAAAAAABwPhgAAADwf4AAAAAAAAAAOD48AAAB4AAAAAAAAAAAADw8LgAAA8AAAAAAAAAAAAAcOAwAAAeAAAAAAAAAAAH+HzgMAAAHgAAAAAAAAAAH//4YHH8AD/wAAAAAAAAAH//+EB//wA/8AAAAAAAAAH/DxwA5x/AAAAAAAAAAAAD/DgAAAHD8AAAAAAAAAAAD/jwAAAAcfgAAAAAAAAAAB/jwAAAADj8AAAAAAAAAAB/x4AAAAAOfwAAAAAAAAAA/44AAAAABz+AAAAAAAAAAf+cAAAAAAOfwAAAAAAAAAP/OAAAAAABz+AAAAAAAAAH/ngAAAAAAc/wAAAAAAAAH/5wAAAAAADH+AAAAAAAAD/84AAAAAAAY/wAAAAAAAB/+MAAAAAAADP+AAAAAAAA//nAAAAAAAAx/wAAAAAAAf/xgAAAAAAAOf+AAAAAAAP/8YAAAAAAABj/wAAAAAAD//MAAAAAAAAc/8AAAAAAB//jAAAAAAAADP/gAAAAAA//4wAAAAAAAAx/8AAAAAAf/+cAAAAAAAAMf/gAAAAAP//GAAAAAAAADH/8AAAAAD//xgwAYAAwAQZ//gAAAAB//4YPg/AAfA+GP/4AAAAAf/+GD//gAD//Bj//AAAAAP//Dgf/wAA//wc//wAAAAD//xwH/4AAH/4DP/+AAAAB//44Af8AAA/8A5//wAAAAf/+MAB8AHAB8AGP/8AAAAH//HgwAAP8AAADz//AAAAB//hwZAABjAAGwc//4AAAAf/wYEgAAAAAAQDH/+AAAAH/8GAAAAAAAAAAx//gAAAB/8B4AAAA9AAAAcf/4AAAAP+AOAAAAf4AAAPD/+AAAAB/ADgA+AP+AeADgf/gAAAAPAAcA/gD/wP8B4D/wAAAAAAADgf+A/wP/g8Af8AAAAAAAA8P+QP8D/8+AB8AAAAAAAAH//iD/BP//AAAAAAAAAAAA/+8Q/w33/gAAAAAAAAAAD//vM/+d5//AAAAAAAAAAA//7zH/3ef/wAAAAAAAAAAAAecAAA3ngAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==","Curious":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAH4AAAAAAAAAAAAAAAAAAAH/gAAAAAAAAAAAAAAAAAAB/8AAAAAAAAAAAD8AAAAAA8PAAAAAAAAAAAB/gAAAAAOBwAAAAAAAAAAA4eBgAAABgcAAAAAAAAAAAODh8AAAAAPAAAAAAAAAAADgc5gAAAAHgAAAAAAAAAAAcDsYAAAAD4AAAAAAAAAAADAfHAAAAB4AAAAAAAAAAAA4Hh4AAAA8AAAAAAAAAAAAHBwGAAAAOAAAAAAAAAAAAA4cBgAAADgAAAAAAAAAAAAPGAZ/AAAAAAAAAAAAAAH/n5gP/+AAAAAAAAAAAAAH//8AD8P4ADgAAAAAAAAAH+PjgBnh/AA8AAAAAAAAAP+HAAAAeH8AOAAAAAAAAAH/HAAAAB4/gDgAAAAAAAAD/jgAAAAHH8AAAAAAAAAAD/zwAAAAA4/gAAAAAAAAAD/5wAAAAAHP8AAAAAAAAAB/84AAAAAA5/gAAAAAAAAB/+cAAAAAAHP+AAAAAAAAA//HAAAAAAAx/wAAAAAAAAf/zgAAAAAAOf+AAAAAAAAP/5wB8AAAPhj/wAAAAAAAP/8cB+AAAHgc/+AAAAAAAH//OA/AAAD4DH/wAAAAAAD//jAfgQAB8E5/+AAAAAAB//wwP4cAAfDGf/wAAAAAA//8YD8DgAPw5j/8AAAAAAf/+OA/AQAD8AM//gAAAAAH//jgPwAAA/ADP/8AAAAAD//wYD+AAAPwIx//AAAAAB//8MA/gIAD+GMf/4AAAAA//+DAP8GAAfxjH//AAAAAP//AwB/zAAH/wQ//wAAAAD//wMAf/wAA/8GP/+AAAAB//8HAD/4AAH+Bh//gAAAAf/+DgAf8AAA/AMf/4AAAAP//BwAB8AAAHgDj//AAAAD//wcAAAAToAAA4//wAAAA//4PAkAADuAAkPH/8AAAAP/+DgbAAAeAABBx//AAAAD/+A4AgAAPwAAAcP/wAAAA//gOAAAAP8AAAHB/8AAAAP/gDwAAAD/AAADwf/AAAAB/wAcAAAAfgAAA4B/gAAAAPwADAA8ABgB8AcAPwAAAAB4AA4A/AAAB/gHAAAAAAAAAAAHAf+AAA/+DgAAAAAAAAAAB4P/wAA//jwAAAAAAAAAAAPn/GAAe//4AAAAAAAAAAAB/9xwAPPf8AAAAAAAAAAAH//ed//33/8AAAAAAAAAAB//3nf/89//AAAAAAAAAAAAA95gAHOeAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==","Surprised":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAOAAAAAAAAAAAAAAAAAAAAHwAAAAAAAAAAAAAAAAAAAB8AAAAAAAAAAA+AAAAAAAAfAAAAAAAAAAAfgCAAAAAAHwAAAAAAAAAAOOBwAAAAAB8AAAAAAAAAADDw+AAAAAAfAAAAAAAAAAAwMdwAAAAAHwAAAAAAAAAAMDuMAAAAAB8AAAAAAAAAABgfjgAAAAAeAAAAAAAAAAAcHw4AAAAAHgAAAAAAAAAADg4PAAAAAB4AAAAAAAAAAA8OAwAAAAAMAAAAAAAAAP4HjgMP4AAADAAAAAAAAAf//4wH//gAAAAAAAAAAAAP//8AB//8AAAAAAAAAAAAP8PDgAx4fwAAHgAAAAAAAH8HAYAMHh/AAD4AAAAAAAH+HgAAAAeP4AA+AAAAAAAD/DgAAAADx/AAHAAAAAAAD/jwAAAAAOP4AAAAAAAAAB/54AAAAABx/AAAAAAAAAA/48AAAAAAOf8AAAAAAAAAf+eAAAAAABz/gAAAAAAAAP/PAAAAAAAef8AAAAAAAAH/jgAAAAAADn/gAAAAAAAD/5wAAAAAAAc/8AAAAAAAB/+YD8AAAH4DH/gAAAAAAB//OD/wAAD/g5/8AAAAAAA//jh8OAABh8GP/gAAAAAAf/5weBwAAwPhj/8AAAAAAH/+YPAMAAcB8Y//gAAAAAD//OHwPgAHQfDH/8AAAAAB//zh4DYABsDwx//gAAAAA//4weA2AAZA8Of/4AAAAAP/+MHgBgAGAPBj//AAAAAH//HB4AYABgDwY//4AAAAD//xwfAOAAYB8GP/+AAAAA//8cHwDAAHAfBh//wAAAAf/+HA+BwAB4Pgcf/8AAAAH//jgP/4AAP/4Dj//gAAAB//xwB/8AAB/8AY//4AAAA//8YAH+AAAP+AHH//AAAAP/+OAAeALkA+ABx//wAAAD//DgaAADuAADYeP/8AAAA//wwNgAAAAABsDj//AAAAP/4MCQAAAAAAAA4f/wAAAD/8DAAAAAAAAAAOD/8AAAA/+A8AAAAAAAAAHgf/AAAAH/AHAAAAAAAAABwD/gAAAA/ABwAPwAAAfgA4APwAAAAAAAeAP/AAAf+AeAB4AAAAAAADwP/4AAf/wHAAAAAAAAAAAeH//AAH//HgAAAAAAAAAAD//9wAD33/wAAAAAAAAAAAf/OeAA99/4AAAAAAAAAAB//73v//ff/wAAAAAAAAAAf/+97//33/8AAAAAAAAAAAAPPcAA954AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==","Focused":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAYAAAAAAAAAAAAAAAAAAAAfAAAAAAAAAAAAAAAAAAAAP4AAAAAAAAAAAAAAAAAAAHnAAAAAAAAAAAAAAAAAAADhwAAAAAAAAAAAAAAAAAAB4eAAAAAAAAAAAAAAAAAAA8HwAAAAAAAAAAAAAAAAAGPDsAAAAAAAAAAAAAAAAADjwzAAAAAAAAAAAAAAAAAAj4AwAAAAAAAAAAAAAAAfwO+AMH4AAAAAAAAAAAAAf/HngHP/gAAAAAAAAAAAAf//84B//8AAAAAAAAAAAAf8PHAA3wfwAAAAAAAAAAAf8PAwAYPB/AAAAAAAAAAAP8PAAAAA8P4AAAAAAAAAAH+PgAAAADx/AAAAAAAAAAH/HwAAAAAeP8AAAAAAAAAD/jwAAAAABx/gAAAAAAAAD/x4AAAAAAeP8AAAAAAAAB/88AAAAAABx/gAAAAAAAA/+OAAAAAAAOf8AAAAAAAAf/HAAAAAAADj/gAAAAAAAP/zgAAAAAAAc/8AAAAAAAH/5wAAAAAAADn/gAAAAAAD/+cAAAAAAAAZ/8AAAAAAB//GAAAAAAAAHP/gAAAAAA//jjgAAAAAARz/8AAAAAAf/4w+AAAAAA8Mf/gAAAAAP/8cP4AAAAA/Dn/8AAAAAH//OA/wAAAB/AZ//gAAAAD//zgH/AAAB/AGP/8AAAAA//4YB/8AAD/wBz//AAAAAf/+OAfnwAD5+AM//4AAAAP//DAP4cAA4fgDH//AAAAH//wwD+CAAEH4Ax//wAAAB//8MA/ggABB+AMf/+AAAA//+HAH4IAAYfgDD//gAAAP//DgB+GAACH4A4//8AAAH//xwAPzAAAz8AHH//gAAB//4cAD/gAAH/AAx//4AAA//+HAAPgAQAfAAOP/+AAAP//DgAAABvwAAADz//wAAD//x4FgAAMYAAGg8f/8AAA//4eC2AAAAAAC4HH//AAAP/8HAAAAAAAAAABw//wAAD//B4AAAAAAAAAAcH/8AAA//gPAAAAA4AAAAPA//AAAH/wBwAAAAfgAAADAH/gAAA/wAcAB8Af4AeABwA/wAAAH4AHgB/AH/AH4A8AD4AAAAAAA8B/+D/wP/AeAAAAAAAAAAHgf8gf8Gf8PAAAAAAAAAAA8P/EH/DH/HgAAAAAAAAAAH/7zB/gzz/wAAAAAAAAAAP/+c4/+c9//gAAAAAAAAAH//nnP/nPf/4AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=="};
const bunnySprites={};
for(const [name,packed] of Object.entries(bunnyBits)){
 const bytes=atob(packed), sprite=document.createElement('canvas');
 sprite.width=128;sprite.height=64;
 const ctx=sprite.getContext('2d');ctx.fillStyle='#fff';
 for(let i=0;i<8192;i++)if(bytes.charCodeAt(i>>3)&(128>>(i%8)))ctx.fillRect(i%128,Math.floor(i/128),1,1);
 bunnySprites[name]=sprite;
}
const moods={Happy:'happy',Blink:'blink',Wink:'wink',Excited:'excited',Sleepy:'sleepy',Curious:'confused',Surprised:'surprised',Focused:'normal',Love:'love'};
function speak(t){if('speechSynthesis' in window){speechSynthesis.cancel();speechSynthesis.speak(new SpeechSynthesisUtterance(t))}else alert('Speech not supported')}
async function cmd(url){try{let r=await fetch(url);document.getElementById('status').textContent=await r.text()}catch(e){document.getElementById('status').textContent='ESP disconnected'}}
Object.entries(moods).forEach(([label,m])=>{let b=document.createElement('button');b.textContent=label;b.onclick=()=>{mood=m;sleeping=false;cmd('/mood?value='+m)};document.getElementById('moods').append(b)});
async function sync(){let d=new Date(),sec=d.getHours()*3600+d.getMinutes()*60+d.getSeconds();await cmd('/clock?seconds='+sec)}
async function remind(){let v=document.getElementById('when').value;if(!v)return;let [h,m]=v.split(':').map(Number);let msg=document.getElementById('message').value;await cmd('/reminder?minute='+(h*60+m)+'&text='+encodeURIComponent(msg));document.getElementById('remindStatus').textContent='Reminder saved to ESP memory (sync clock after reboot)'}
async function poll(){try{let d=await (await fetch('/state')).json();mood=d.mood;sleeping=d.sleeping;document.getElementById('clock').textContent=d.clock;
document.getElementById('timer').textContent=d.timer;document.getElementById('phase').textContent=d.phase;
document.getElementById('pet').textContent='Happiness: '+d.happiness+' | Energy: '+d.energy;
document.getElementById('happyBar').value=d.happiness;document.getElementById('energyBar').value=d.energy;
document.getElementById('stats').textContent=d.completedFocus+' focus sessions completed since restart';
document.getElementById('buddyMessage').textContent=d.message;
document.getElementById('sleepStatus').textContent=d.sleeping?'Buddy is sleeping':'Buddy is awake';
if(d.alert && d.alertId!==lastAlertId){lastAlertId=d.alertId;speak(d.alert)}
if(d.reminder && d.reminderId!==lastReminderId){lastReminderId=d.reminderId;speak(d.reminder)}
}catch(e){}}
function draw(){
 const t=Date.now(),now=performance.now();
 if(t>=nextEyeAction){let r=Math.random();eyeAction=r<0.65?'both':r<0.825?'left':'right';eyeActionUntil=t+(eyeAction==='both'?140:260);nextEyeAction=t+2800+Math.random()*2600;}
 const active=t<eyeActionUntil?eyeAction:'none';
 const neutral=!sleeping&&(mood==='happy'||mood==='love');
 let pose=sleeping?'Sleepy':({happy:'Happy',love:'Happy',blink:'Blink',wink:'Wink',excited:'Excited',sleepy:'Sleepy',confused:'Curious',surprised:'Surprised',normal:'Focused',angry:'Focused'}[mood]||'Happy');
 if(neutral&&active!=='none')pose=active==='both'?'Blink':'Wink';
 const sprite=bunnySprites[pose];
 const hop=mood==='excited'&&!sleeping?-Math.round(2*Math.abs(Math.sin(now/210))):0;
 g.fillStyle='#000';g.fillRect(0,0,128,64);
 g.imageSmoothingEnabled=false;
 for(let x=0;x<128;x++){
  const edge=Math.max(0,(Math.abs(x-64)-37)/26);
  const flick=Math.round(edge*Math.sin(now/290+x/90));
  const column=neutral&&active==='left'?127-x:x;
  g.drawImage(sprite,column,0,1,64,x,hop+flick,1,64);
 }
 if(mood==='love'&&!sleeping){
  g.fillStyle='#fff';
  ['0110110','1111111','1111111','0111110','0011100','0001000'].forEach((row,y)=>[...row].forEach((bit,x)=>{if(bit==='1')g.fillRect(90+x,3+y+Math.round(Math.sin(now/280)),1,1)}));
 }
 requestAnimationFrame(draw);
}
draw();sync();poll();setInterval(poll,1000);setInterval(sync,300000);
</script></body></html>
)HTML";
String jsonEscape(String s){s.replace("\\","\\\\");s.replace("\"","\\\"");s.replace("\n"," ");s.replace("\r"," ");return s;}
String fmtTime(unsigned long seconds){unsigned int m=(seconds/60UL)%60UL;unsigned int s=seconds%60UL;char b[8];snprintf(b,sizeof(b),"%02u:%02u",m,s);return String(b);}
unsigned long localSeconds(){return (clockSeconds+(millis()-clockSetMillis)/1000UL)%86400UL;}
void respond(String s){server.send(200,"text/plain",s);}
void setup(){
  Serial.begin(115200);
  delay(2000);
  Serial.println("[V4] Starting WiFi first...");
  bool modeOK=WiFi.mode(WIFI_AP);
  delay(500);
  bool apOK=WiFi.softAP(ssid,pass,1,0,4);
  Serial.printf("[V4] WiFi AP mode: %s; softAP: %s; SSID: %s; stations: %d\n",modeOK?"OK":"FAILED",apOK?"OK":"FAILED",ssid,WiFi.softAPgetStationNum());
  loadBuddy();
  dbLastInteraction=millis();
  displaySetup();
#if ENABLE_HARDWARE_EXTRAS
  extrasSetup();
#endif
  server.on("/",HTTP_GET,[](){server.send_P(200,"text/html",page);});
server.on("/sleep",HTTP_GET,[](){String a=server.arg("action");if(a=="wake")dbSleeping=false;else if(a=="sleep")dbSleeping=true;else if(a=="toggle")dbSleeping=!dbSleeping;else{server.send(400,"text/plain","Invalid sleep action");return;}dbLastInteraction=millis();mood=dbSleeping?"sleepy":"happy";buddyMessage=dbSleeping?"Good night!":"Ready to study!";respond(dbSleeping?"Sleeping":"Awake");});
server.on("/display",HTTP_GET,[](){
 String p=server.arg("page");
 if(p=="auto")selectedPage=-1;
 else if(p=="0"||p=="1"||p=="2"||p=="3")selectedPage=p.toInt();
 else{server.send(400,"text/plain","Invalid display page");return;}
 dbLastInteraction=millis();dbSleeping=false;
 respond("Display: "+p);
});
server.on("/mood",HTTP_GET,[](){String v=server.arg("value");if(v=="happy"||v=="normal"||v=="angry"||v=="surprised"||v=="sleepy"||v=="love"||v=="confused"||v=="blink"||v=="wink"||v=="excited"){mood=v;dbSleeping=false;dbLastInteraction=millis();respond("Mood: "+v);}else server.send(400,"text/plain","Unknown mood");});
server.on("/clock",HTTP_GET,[](){clockSeconds=(unsigned long)server.arg("seconds").toInt()%86400UL;clockSetMillis=millis();clockReady=true;respond("Clock synced");});
server.on("/timer",HTTP_GET,[](){String a=server.arg("action");if(a=="start"){if(!running){running=true;phaseStart=millis();phaseAlert=false;}}else if(a=="pause"){if(running){unsigned long elapsed=millis()-phaseStart;phaseDuration=(elapsed>=phaseDuration)?0UL:phaseDuration-elapsed;}running=false;}else if(a=="reset"){running=false;workPhase=true;phaseDuration=25UL*60000UL;phaseAlert=false;}respond("Timer: "+a);});
server.on("/pet",HTTP_GET,[](){String a=server.arg("action");if(a=="play"){happiness=min(100,happiness+10);energy=max(0,energy-5);mood="happy";buddyMessage="Play time!";}else if(a=="rest"){energy=min(100,energy+15);mood="sleepy";buddyMessage="Recharge time."; }else if(a=="care"){happiness=min(100,happiness+5);energy=min(100,energy+5);buddyMessage="Thanks for caring!";}selectedPage=3;dbLastInteraction=millis();dbSleeping=false;saveBuddy();respond("Pet: "+a);});
server.on("/reminder",HTTP_GET,[](){int m=server.arg("minute").toInt();if(m<0||m>=1440){server.send(400,"text/plain","Invalid time");return;}reminderMinute=m;reminderText=server.arg("text");reminderTriggered=false;reminderId++;saveBuddy();respond("Reminder saved");});
server.on("/state",HTTP_GET,[](){
unsigned long remaining=phaseDuration;if(running){unsigned long elapsed=millis()-phaseStart;remaining=elapsed>=phaseDuration?0:phaseDuration-elapsed;}
String clock=clockReady?fmtTime(localSeconds())+" (HH:MM modulo 24h)":"Not synced";
if(clockReady){unsigned long s=localSeconds();char b[9];snprintf(b,sizeof(b),"%02lu:%02lu:%02lu",s/3600UL,(s/60UL)%60UL,s%60UL);clock=String(b);}
String reminder=(clockReady&&reminderTriggered)?reminderText:"";
String alert=phaseAlert?(workPhase?"Break finished! Back to focus.":"Focus complete! Take a break."):"";
String out="{\"sleeping\":"+(dbSleeping?String("true"):String("false"))+",\"mood\":\""+jsonEscape(mood)+"\",\"clock\":\""+clock+"\",\"timer\":\""+fmtTime((remaining+999UL)/1000UL)+"\",\"phase\":\""+String(workPhase?"Focus session":"Break session")+"\",\"happiness\":"+String(happiness)+",\"energy\":"+String(energy)+",\"completedFocus\":"+String(completedFocus)+",\"message\":\""+jsonEscape(buddyMessage)+"\",\"alert\":\""+jsonEscape(alert)+"\",\"alertId\":"+String(alertId)+",\"reminderId\":"+String(reminderId)+",\"reminder\":\""+jsonEscape(reminder)+"\"}";
server.send(200,"application/json",out);
});
server.begin();lastPetDecay=millis();Serial.print("[V4] AP IP: ");Serial.println(WiFi.softAPIP());
}
void loop(){
static unsigned long lastDiagnostics=0;
if(millis()-lastDiagnostics>=10000UL){
 lastDiagnostics=millis();
 Serial.printf("[V4] HEARTBEAT uptime=%lu ms, freeHeap=%u\n",millis(),ESP.getFreeHeap());
#if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2
 Wire.beginTransmission(OLED_ADDRESS);
 uint8_t i2cStatus=Wire.endTransmission();
 Serial.printf("[V4] OLED ready=%d, I2C 0x%02X status=%u (0=ACK)\n",dbReady,OLED_ADDRESS,i2cStatus);
#endif
 Serial.printf("[V4] WiFi mode=%d, AP SSID=%s, AP IP=%s, AP MAC=%s, clients=%d\n",(int)WiFi.getMode(),WiFi.softAPSSID().c_str(),WiFi.softAPIP().toString().c_str(),WiFi.softAPmacAddress().c_str(),WiFi.softAPgetStationNum());
}
server.handleClient();
// Do not force sleep on inactivity; preserve explicit sleep/wake controls.
static unsigned long lastDisplay=0;
unsigned long interval=250UL;
#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
int activePage=dbSleeping?0:(selectedPage<0?(int)((millis()/4000UL)%4):selectedPage);
if(activePage==0||activePage==3)interval=40UL;
#endif
if(millis()-lastDisplay>=interval){lastDisplay=millis();displayLoop();}unsigned long now=millis();
// Catch up every completed focus/break phase after a delayed loop iteration.
// Unsigned millis subtraction also handles the normal millis rollover.
while(running && (unsigned long)(now-phaseStart)>=phaseDuration){
  phaseStart+=phaseDuration;
  if(workPhase){completedFocus++;happiness=min(100,happiness+3);buddyMessage="Focus complete! Nice work.";saveBuddy();}
  else buddyMessage="Break over. You got this!";
  workPhase=!workPhase;
  phaseDuration=workPhase?25UL*60000UL:5UL*60000UL;
  phaseAlert=true;alertId++;
  mood=workPhase?"happy":"surprised";
}
if(now-lastPetDecay>=60000UL){
  unsigned long minutes=(now-lastPetDecay)/60000UL;
  lastPetDecay+=minutes*60000UL;
  happiness=max(0,happiness-(int)min(minutes,100UL));
  energy=max(0,energy-(int)min(minutes,100UL));
  if(energy<15 && !running && !dbSleeping){buddyMessage="I need a little rest!";}
  static unsigned long lastSaved=0;
  if(now-lastSaved>=900000UL){saveBuddy();lastSaved=now;}
}
if(clockReady && reminderMinute>=0){int minute=(int)(localSeconds()/60UL);if(minute!=reminderMinute)reminderTriggered=false;else if(!reminderTriggered){reminderTriggered=true;reminderId++;mood="surprised";buddyMessage="Reminder time!";}}
#if ENABLE_HARDWARE_EXTRAS
extrasLoop();
#endif
}
