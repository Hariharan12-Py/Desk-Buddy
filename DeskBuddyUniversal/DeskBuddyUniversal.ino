/*
 DeskBuddy Universal - select BOARD in Arduino IDE, then DISPLAY_TYPE below.
 0=browser only, 1=SSD1306, 2=SH1106, 3=ST7735, 4=ST7789, 5=I2C LCD
 Install only the libraries needed for your chosen display.
 NOTE: 128x64 OLED; ST7735 128x160; ST7789 240x240 default.
*/
#define DISPLAY_TYPE 1
#define OLED_ADDRESS 0x3C
#define LCD_ADDRESS 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

#if defined(ESP32)
 #include <WiFi.h>
 #include <WebServer.h>
 WebServer server(80);
 // Change for ESP32-C3/S3 or unusual boards after checking pinout.
 #if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define PIN_SDA 8
  #define PIN_SCL 9
  #define PIN_TFT_CS 7
  #define PIN_TFT_DC 6
  #define PIN_TFT_RST 5
 #elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define PIN_SDA 8
  #define PIN_SCL 9
  #define PIN_TFT_CS 10
  #define PIN_TFT_DC 11
  #define PIN_TFT_RST 12
 #else
  #define PIN_SDA 21
  #define PIN_SCL 22
  #define PIN_TFT_CS 5
  #define PIN_TFT_DC 2
  #define PIN_TFT_RST 4
 #endif
#elif defined(ESP8266)
 #include <ESP8266WiFi.h>
 #include <ESP8266WebServer.h>
 ESP8266WebServer server(80);
 #define PIN_SDA 4   // D2
 #define PIN_SCL 5   // D1
 #define PIN_TFT_CS 15 // D8: boot-strap pin, check wiring!
 #define PIN_TFT_DC 2  // D4: boot-strap pin
 #define PIN_TFT_RST 16 // D0
#else
 #error "Select a supported ESP32 or ESP8266 board in Arduino IDE"
#endif
#include <Wire.h>
#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
 #include <Adafruit_GFX.h>
#endif
#if DISPLAY_TYPE == 1
 #include <Adafruit_SSD1306.h>
 Adafruit_SSD1306 display(128,64,&Wire,-1);
#elif DISPLAY_TYPE == 2
 #include <Adafruit_SH110X.h>
 Adafruit_SH1106G display(128,64,&Wire,-1);
#elif DISPLAY_TYPE == 3
 #include <SPI.h>
 #include <Adafruit_ST7735.h>
 Adafruit_ST7735 display(PIN_TFT_CS,PIN_TFT_DC,PIN_TFT_RST);
#elif DISPLAY_TYPE == 4
 #include <SPI.h>
 #include <Adafruit_ST7789.h>
 Adafruit_ST7789 display(PIN_TFT_CS,PIN_TFT_DC,PIN_TFT_RST);
#elif DISPLAY_TYPE == 5
 #include <LiquidCrystal_I2C.h>
 LiquidCrystal_I2C display(LCD_ADDRESS,LCD_COLS,LCD_ROWS);
#elif DISPLAY_TYPE != 0
 #error "DISPLAY_TYPE must be 0 through 5"
#endif

const char* apName="DeskBuddy-Robot";
const char* apPass="buddy1234";
String mood="happy";
unsigned long lastInteraction=0,lastRender=0;
bool screenOK=false;
const char page[] PROGMEM=R"HTML(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>DeskBuddy</title><style>
body{background:#10182b;color:white;font-family:system-ui;text-align:center;padding:16px}
canvas{max-width:95%;background:#1b2946;border-radius:20px}
button{padding:12px;margin:5px;border:0;border-radius:12px;background:#83d8ef;color:#152034;font-size:16px}
</style></head><body><h2>DeskBuddy 🤖</h2><canvas id="face" width="320" height="190"></canvas>
<div id="buttons"></div><p id="status">Tap a mood</p><script>
const moods=['happy','normal','angry','surprised','sleepy','love'];let mood='happy',last=Date.now();
const c=document.querySelector('canvas'),g=c.getContext('2d');
moods.forEach(m=>{let b=document.createElement('button');b.textContent=m;b.onclick=async()=>{
mood=m;last=Date.now();try{let r=await fetch('/set?mood='+m);document.querySelector('#status').textContent=r.ok?'Mood: '+m:'Error';}
catch(e){document.querySelector('#status').textContent='Browser preview: no ESP connection';}};document.querySelector('#buttons').append(b)});
function draw(){let t=Date.now();if(t-last>60000)mood='sleepy';
g.clearRect(0,0,320,190);g.fillStyle='#8cecff';let closed=mood==='sleepy'||t%4000<150;
for(let x of [105,215]){if(closed)g.fillRect(x-27,80,54,5);
else if(mood==='love'){g.font='50px sans-serif';g.textAlign='center';g.fillText('♥',x,103)}
else if(mood==='surprised'){g.beginPath();g.ellipse(x,80,17,30,0,0,7);g.fill()}
else{g.beginPath();g.roundRect(x-25,52,50,58,15);g.fill();if(mood==='angry'){g.fillStyle='#1b2946';g.fillRect(x-26,52,52,10);g.fillStyle='#8cecff'}}}
g.strokeStyle='#8cecff';g.lineWidth=4;g.beginPath();
if(mood==='happy'||mood==='love')g.arc(160,118,17,.2,Math.PI-.2);
else if(mood==='surprised')g.arc(160,134,7,0,7);
else if(mood==='angry')g.arc(160,151,15,Math.PI+.3,Math.PI*2-.3);
else{g.moveTo(148,135);g.lineTo(172,135)}g.stroke();requestAnimationFrame(draw)}draw();
</script></body></html>
)HTML";

#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
void renderGraphic() {
 display.fillScreen(0);
 int w=display.width(),h=display.height();
 uint16_t fg=0xFFFF;
 #if DISPLAY_TYPE >= 3
 fg=0x07FF;
 #endif
 int cx1=w/3,cx2=w*2/3,cy=h/2-5;
 int ew=max(7,w/9),eh=max(8,h/4);
 bool blink=mood=="sleepy" || millis()%4100<140;
 for(int i=0;i<2;i++){
  int cx=i?cx2:cx1;
  if(blink)display.fillRoundRect(cx-ew,cy,ew*2,3,1,fg);
  else if(mood=="surprised")display.fillRoundRect(cx-ew/2,cy-eh,ew,eh*2,ew/2,fg);
  else if(mood=="love"){
   display.fillCircle(cx-ew/2,cy-eh/3,ew/2,fg);
   display.fillCircle(cx+ew/2,cy-eh/3,ew/2,fg);
   display.fillTriangle(cx-ew,cy,cx+ew,cy,cx,cy+eh,fg);
  }else{
   display.fillRoundRect(cx-ew,cy-eh,ew*2,eh*2,ew/2,fg);
   if(mood=="angry")display.drawFastHLine(cx-ew,cy-eh,ew*2,0);
  }
 }
 int my=cy+eh+max(4,h/14);
 if(mood=="happy"||mood=="love"){
  display.drawLine(w/2-12,my-4,w/2,my+3,fg);
  display.drawLine(w/2,my+3,w/2+12,my-4,fg);
 }else if(mood=="surprised")display.drawCircle(w/2,my,5,fg);
 else display.drawFastHLine(w/2-10,my,20,fg);
 #if DISPLAY_TYPE <= 2
 display.display();
 #endif
}
#endif
void render() {
 if(!screenOK)return;
 #if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
 renderGraphic();
 #elif DISPLAY_TYPE == 5
 display.clear();
 display.setCursor(0,0);display.print("DeskBuddy");
 display.setCursor(0,1);
 if(mood=="happy")display.print(":) HAPPY");
 else if(mood=="angry")display.print(">:( ANGRY");
 else if(mood=="sleepy")display.print("(-_-) SLEEPY");
 else if(mood=="surprised")display.print(":O SURPRISED");
 else if(mood=="love")display.print("<3 LOVE");
 else display.print(":| NORMAL");
 #endif
}
void setMood(){
 if(!server.hasArg("mood")){server.send(400,"text/plain","Missing mood");return;}
 String m=server.arg("mood");
 if(m!="happy"&&m!="normal"&&m!="angry"&&m!="surprised"&&m!="sleepy"&&m!="love"){
  server.send(400,"text/plain","Invalid mood");return;
 }
 mood=m;lastInteraction=millis();render();server.send(200,"text/plain",mood);
}
void setup(){
 Serial.begin(115200);
 #if DISPLAY_TYPE == 1 || DISPLAY_TYPE == 2 || DISPLAY_TYPE == 5
 Wire.begin(PIN_SDA,PIN_SCL);
 #endif
 #if DISPLAY_TYPE == 1
 screenOK=display.begin(SSD1306_SWITCHCAPVCC,OLED_ADDRESS);
 #elif DISPLAY_TYPE == 2
 screenOK=display.begin(OLED_ADDRESS,true);
 #elif DISPLAY_TYPE == 3
 display.initR(INITR_BLACKTAB);screenOK=true;
 #elif DISPLAY_TYPE == 4
 display.init(240,240);screenOK=true;
 #elif DISPLAY_TYPE == 5
 display.init();display.backlight();screenOK=true;
 #endif
 WiFi.mode(WIFI_AP);WiFi.softAP(apName,apPass);
 server.on("/",HTTP_GET,[](){server.send_P(200,"text/html",page);});
 server.on("/set",HTTP_GET,setMood);
 server.begin();lastInteraction=millis();
 Serial.print("DeskBuddy URL: http://");Serial.println(WiFi.softAPIP());
 render();
}
void loop(){
 server.handleClient();
 unsigned long now=millis();
 if(mood!="sleepy"&&now-lastInteraction>60000UL)mood="sleepy";
 if(now-lastRender>120UL){lastRender=now;render();}
}
