// DeskBuddy: ESP32 / ESP8266 + optional SSD1306 OLED
// Install Adafruit GFX and Adafruit SSD1306.
// Select the correct board in Arduino IDE before compiling.
#if defined(ESP32)
  #include <WiFi.h>
  #include <WebServer.h>
  WebServer server(80);
  const int SDA_PIN = 21, SCL_PIN = 22;
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
  ESP8266WebServer server(80);
  const int SDA_PIN = 4, SCL_PIN = 5; // NodeMCU D2 / D1
#else
  #error "Select an ESP32 or ESP8266 board."
#endif
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool hasOLED = false;
String mood = "happy";
unsigned long lastTouch = 0, lastBlink = 0, blinkStart = 0, lastDraw = 0;
const char* ssid = "DeskBuddy-Robot";
const char* password = "buddy1234";

const char webpage[] PROGMEM = R"HTML(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>DeskBuddy</title><style>
body{background:#111529;color:#fff;font:18px system-ui;text-align:center;margin:25px auto;max-width:420px}
canvas{background:#202849;border-radius:22px;width:95%;max-width:360px}
button{background:#6576c8;color:white;border:0;border-radius:12px;padding:15px;margin:6px;font:inherit}
</style></head><body><h2>DeskBuddy 🤖</h2><canvas width="360" height="220" id="face"></canvas><div id="buttons"></div><p id="status">Ready</p>
<script>
const moods=['happy','normal','angry','surprised','sleepy','love'];
let mood='happy', last=Date.now();
const c=document.getElementById('face'),g=c.getContext('2d');
for(const m of moods){const b=document.createElement('button');b.textContent=m;b.onclick=async()=>{
mood=m;last=Date.now();try{const r=await fetch('/set?mood='+m);document.getElementById('status').textContent=r.ok?'Mood: '+m:'Request failed';}catch(e){document.getElementById('status').textContent='Offline preview (no ESP connected)';}
};document.getElementById('buttons').appendChild(b);}
function eye(x,y,t){g.save();g.translate(x,y);g.fillStyle='#85edff';
if(mood==='sleepy'||t%3900<150){g.fillRect(-29,-2,58,5)}
else if(mood==='love'){g.font='64px sans-serif';g.textAlign='center';g.fillText('♥',0,20)}
else if(mood==='surprised'){g.beginPath();g.ellipse(0,0,20,38,0,0,7);g.fill()}
else{g.beginPath();g.roundRect(-27,-34,54,68,18);g.fill();if(mood==='angry'){g.fillStyle='#202849';g.fillRect(-32,-35,64,14)}}
g.restore()}
function draw(){const t=Date.now();if(t-last>60000)mood='sleepy';g.clearRect(0,0,360,220);const off=Math.round(Math.sin(t/900)*6);eye(115+off,95,t);eye(245+off,95,t);
g.strokeStyle='#85edff';g.lineWidth=5;g.lineCap='round';g.beginPath();
if(mood==='happy'||mood==='love'){g.arc(180,143,20,.2,Math.PI-.2)}
else if(mood==='surprised'){g.arc(180,153,9,0,7)}
else if(mood==='angry'){g.arc(180,175,16,Math.PI+.3,Math.PI*2-.3)}
else{g.moveTo(168,156);g.lineTo(192,156)}
g.stroke();requestAnimationFrame(draw)}draw();
</script></body></html>
)HTML";

void renderFace() {
  if (!hasOLED) return;
  oled.clearDisplay();
  bool blink = (millis() - blinkStart < 150UL) && (blinkStart != 0);
  bool closed = mood == "sleepy" || blink;
  int offset = ((millis() / 1000UL) % 3 == 0) ? -3 : (((millis() / 1000UL) % 3 == 1) ? 0 : 3);
  for (int x = 35; x <= 93; x += 58) {
    int cx = x + offset;
    if (closed) oled.fillRoundRect(cx-15, 29, 30, 4, 2, SSD1306_WHITE);
    else if (mood == "surprised") oled.fillRoundRect(cx-11, 13, 22, 36, 10, SSD1306_WHITE);
    else if (mood == "love") {
      oled.fillCircle(cx-7, 24, 8, SSD1306_WHITE);
      oled.fillCircle(cx+7, 24, 8, SSD1306_WHITE);
      oled.fillTriangle(cx-15, 27, cx+15, 27, cx, 47, SSD1306_WHITE);
    } else {
      oled.fillRoundRect(cx-15, 14, 30, 34, 10, SSD1306_WHITE);
      if (mood == "angry") oled.fillRect(cx-16, 13, 32, 7, SSD1306_BLACK);
    }
  }
  if (mood == "happy" || mood == "love") {
    oled.drawLine(52, 52, 60, 57, SSD1306_WHITE);
    oled.drawLine(60, 57, 68, 57, SSD1306_WHITE);
    oled.drawLine(68, 57, 76, 52, SSD1306_WHITE);
  } else if (mood == "surprised") oled.drawCircle(64, 55, 5, SSD1306_WHITE);
  else if (mood == "angry") oled.drawLine(54, 59, 74, 59, SSD1306_WHITE);
  oled.display();
}
void setMood() {
  if (!server.hasArg("mood")) { server.send(400, "text/plain", "Missing mood"); return; }
  String m = server.arg("mood");
  if (m!="happy" && m!="normal" && m!="angry" && m!="surprised" && m!="sleepy" && m!="love") {
    server.send(400, "text/plain", "Invalid mood"); return;
  }
  mood = m;
  lastTouch = millis();
  renderFace();
  server.send(200, "text/plain", mood);
}
void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  for (uint8_t address = 0x3C; address <= 0x3D; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0 && oled.begin(SSD1306_SWITCHCAPVCC, address)) {
      hasOLED = true; break;
    }
  }
  Serial.println(hasOLED ? "OLED detected" : "No OLED: web face still works");
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  server.on("/", HTTP_GET, [](){server.send_P(200, "text/html", webpage);});
  server.on("/set", HTTP_GET, setMood);
  server.begin();
  lastTouch = millis();
  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());
  renderFace();
}
void loop() {
  server.handleClient();
  unsigned long now = millis();
  if (mood != "sleepy" && now-lastTouch > 60000UL) mood="sleepy";
  if (now-lastBlink > 3700UL) {lastBlink=now; blinkStart=now;}
  if (now-lastDraw > 80UL) {lastDraw=now; renderFace();}
}
