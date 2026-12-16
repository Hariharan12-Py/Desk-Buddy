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
#define DISPLAY_TYPE 1
#define OLED_ADDRESS 0x3C
#define LCD_ADDRESS 0x27
#define LCD_COLS 16
#define LCD_ROWS 2
#if defined(ESP32)
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <esp_timer.h>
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
uint8_t eyeStyle=0; // Classic, round, square.
uint16_t animationPercent=100;
int eyeRadius(int classicRadius,int width,int height){
 if(eyeStyle==2)return 1;
 if(eyeStyle==1)return min(width,height)/2;
 return classicRadius;
}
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
unsigned long touchMoodUntil=0; // Shared by the touch handler and OLED renderer.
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
canvas{max-width:100%;background:#111c31;border-radius:18px}
</style></head><body><h2>🤖 DeskBuddy V4</h2>
<canvas id="face" width="320" height="165"></canvas>
<section><h3 id="clock">Clock not synced</h3><button onclick="sync()">Sync clock from phone</button></section>
<section><h3 id="timer">25:00</h3><button onclick="cmd('/timer?action=start')">Start</button><button onclick="cmd('/timer?action=pause')">Pause</button><button onclick="cmd('/timer?action=reset')">Reset</button><p id="phase">Focus session</p></section>
<section><h3>Study progress</h3><p id="stats">0 completed focus sessions</p><p id="buddyMessage">Ready to study!</p></section>
<section><h3>Virtual pet</h3><p id="pet">Loading...</p><label>Happiness <progress id="happyBar" max="100" value="70"></progress></label><p><label>Energy <progress id="energyBar" max="100" value="80"></progress></label></p><button onclick="cmd('/pet?action=play')">Play</button><button onclick="cmd('/pet?action=rest')">Rest</button><button onclick="cmd('/pet?action=care')">Care</button></section>
<section><h3>Face designer</h3>
<label>Eye style <select id="eyeStyle"><option value="0">Classic</option><option value="1">Round</option><option value="2">Square</option></select></label>
<label>Animation speed <select id="faceSpeed"><option value="65">Gentle</option><option value="100" selected>Normal</option><option value="150">Quick</option></select></label>
<div id="moods"></div><button onclick="cmd('/sleep?action=toggle')">Sleep / Wake</button><p>Tap = happy, double tap = love, hold for 0.6–1.2s and release to advance Face → Clock → Timer → Pet. Hold through 1.2s for sleep/wake.</p></section>
<section><h3>Display page</h3><button onclick="cmd('/display?page=auto')">Auto</button><button onclick="cmd('/display?page=0')">Face</button><button onclick="cmd('/display?page=1')">Clock</button><button onclick="cmd('/display?page=2')">Timer</button><button onclick="cmd('/display?page=3')">Pet</button></section>
<section><h3>Daily reminder</h3><input type="time" id="when"><input id="message" value="Time to stretch"><button onclick="remind()">Set reminder</button><p id="remindStatus"></p></section>
<section><button onclick="speak('Hello! I am DeskBuddy, your study companion.')">🔊 Talk from phone</button><p>Voice uses your browser's speech synthesis, not an ESP speaker.</p></section>
<p id="status">Ready</p><p id="sleepStatus">Buddy is awake</p>
<script>
let mood='happy', lastAlertId=0, lastReminderId=0, glance=0;
// Automatic blinks and occasional single-eye winks, browser face only.
let eyeAction='none', eyeActionUntil=0, nextEyeAction=Date.now()+2500;
const c=document.getElementById('face'),g=c.getContext('2d');
const moods=['happy','normal','angry','surprised','sleepy','love','confused'];
function speak(t){if('speechSynthesis' in window){speechSynthesis.cancel();speechSynthesis.speak(new SpeechSynthesisUtterance(t))}else alert('Speech not supported')}
async function cmd(url){try{let r=await fetch(url);document.getElementById('status').textContent=await r.text()}catch(e){document.getElementById('status').textContent='ESP disconnected'}}
moods.forEach(m=>{let b=document.createElement('button');b.textContent=m;b.onclick=()=>{mood=m;cmd('/mood?value='+m)};document.getElementById('moods').append(b)});
async function sync(){let d=new Date(),sec=d.getHours()*3600+d.getMinutes()*60+d.getSeconds();await cmd('/clock?seconds='+sec)}
async function remind(){let v=document.getElementById('when').value;if(!v)return;let [h,m]=v.split(':').map(Number);let msg=document.getElementById('message').value;await cmd('/reminder?minute='+(h*60+m)+'&text='+encodeURIComponent(msg));document.getElementById('remindStatus').textContent='Reminder saved to ESP memory (sync clock after reboot)'}
async function poll(){try{let d=await (await fetch('/state')).json();mood=d.mood;
if(!styleInput.disabled && document.activeElement!==styleInput)styleInput.value=d.eyeStyle;
if(!speedInput.disabled && document.activeElement!==speedInput)speedInput.value=d.faceSpeed;document.getElementById('clock').textContent=d.clock;
document.getElementById('timer').textContent=d.timer;document.getElementById('phase').textContent=d.phase;
document.getElementById('pet').textContent='Happiness: '+d.happiness+' | Energy: '+d.energy;
document.getElementById('happyBar').value=d.happiness;document.getElementById('energyBar').value=d.energy;
document.getElementById('stats').textContent=d.completedFocus+' focus sessions completed since restart';
document.getElementById('buddyMessage').textContent=d.message;
document.getElementById('sleepStatus').textContent=d.sleeping?'Buddy is sleeping':'Buddy is awake';
if(d.alert && d.alertId!==lastAlertId){lastAlertId=d.alertId;speak(d.alert)}
if(d.reminder && d.reminderId!==lastReminderId){lastReminderId=d.reminderId;speak(d.reminder)}
}catch(e){}}
const styleInput=document.getElementById('eyeStyle'), speedInput=document.getElementById('faceSpeed');
for(const [control,key] of [[styleInput,'style'],[speedInput,'speed']]){
 control.onchange=async()=>{
  control.disabled=true;
  try{await cmd('/faceDesign?'+key+'='+control.value)}finally{control.disabled=false}
 };
}
function draw(){let t=Date.now();glance=Math.sin(t/2200)*5;
if(t>=nextEyeAction){let r=Math.random();eyeAction=r<0.65?'both':r<0.825?'left':'right';eyeActionUntil=t+(eyeAction==='both'?140:260)*100/Number(speedInput.value);nextEyeAction=t+(2800+Math.random()*2600)*100/Number(speedInput.value);}
let active=t<eyeActionUntil?eyeAction:'none';
g.clearRect(0,0,320,165);g.fillStyle='#8fe8ff';
for(let x of [100,220]){let closed=mood==='sleepy'||active==='both'||(active==='left'&&x===100)||(active==='right'&&x===220);if(closed)g.fillRect(x-25,72,50,4);
else if(mood==='love'){g.font='52px sans-serif';g.textAlign='center';g.fillText('♥',x,94)}
else{g.beginPath();g.roundRect(x-25+glance,42,50,58,[15,25,1][Number(styleInput.value)]);g.fill()}}
g.strokeStyle='#8fe8ff';g.lineWidth=4;g.beginPath();if(mood==='happy'||mood==='love')g.arc(160,113,18,.15,Math.PI-.15);
else if(mood==='surprised')g.arc(160,122,7,0,7);
else{g.moveTo(147,123);g.lineTo(173,123)}g.stroke();requestAnimationFrame(draw)}
draw();sync();poll();setInterval(poll,1000);setInterval(sync,300000);
</script>
<section><h3>Diagnostics</h3><pre id="diagnostics" style="white-space:pre-wrap;text-align:left">Loading…</pre>
<a href="/firmware">Firmware update</a></section>
<script>
async function diagnostics(){
 const output=document.getElementById('diagnostics');
 try{
  const response=await fetch('/diagnostics',{cache:'no-store'});
  if(!response.ok)throw Error();
  output.textContent=await response.text();
 }catch(e){output.textContent='Disconnected'}
}
diagnostics();setInterval(diagnostics,5000);
</script></body></html>
)HTML";
String jsonEscape(String s){s.replace("\\","\\\\");s.replace("\"","\\\"");s.replace("\n"," ");s.replace("\r"," ");return s;}
String fmtTime(unsigned long seconds){unsigned int m=(seconds/60UL)%60UL;unsigned int s=seconds%60UL;char b[8];snprintf(b,sizeof(b),"%02u:%02u",m,s);return String(b);}
unsigned long localSeconds(){return (clockSeconds+(millis()-clockSetMillis)/1000UL)%86400UL;}
void respond(String s){server.send(200,"text/plain",s);}
#if defined(ESP32)
String updatePassword;
bool receivingFirmware=false;
unsigned long restartAt=0;
size_t expectedBytes=0,receivedBytes=0;
bool fileEnded=false;
bool updateAuthorized(){
 return updatePassword.length() && server.authenticate("admin",updatePassword.c_str());
}
void cancelFirmware(){
 if(receivingFirmware)Update.abort();
 receivingFirmware=false;
}
void registerFirmwareUpdate(){
 Preferences settings;
 if(settings.begin("db-update",false)){
  updatePassword=settings.getString("password","");
  if(!updatePassword.length()){
   char generated[25];
   snprintf(generated,sizeof(generated),"%08lx%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random());
   if(settings.putString("password",generated))updatePassword=generated;
  }
  settings.end();
 }
 if(updatePassword.length())Serial.println("OTA admin password: "+updatePassword);
 static const char* headers[]={"X-DeskBuddy-Size"};
 server.collectHeaders(headers,1);
 server.on("/firmware",HTTP_GET,[](){
  if(!updatePassword.length()){server.send(503,"text/plain","Update credentials unavailable");return;}
  if(!updateAuthorized()){server.requestAuthentication();return;}
  server.send(200,"text/html",R"OTA(<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1"><title>DeskBuddy firmware</title><main style="max-width:34rem;margin:3rem auto;padding:1rem;font:1rem system-ui"><a href="/">Dashboard</a><h1>Update DeskBuddy V4</h1><p>Select the exported sketch .bin for this board and partition scheme. Keep Buddy powered until it restarts.</p><form><input type="file" accept=".bin" required><button>Upload firmware</button></form><p role="status"></p></main><script>
document.querySelector('form').onsubmit=async e=>{
 e.preventDefault();const form=e.target,file=form.querySelector('input').files[0],button=form.querySelector('button'),status=document.querySelector('[role=status]');
 if(!file||!file.size)return;
 button.disabled=true;status.textContent='Uploading…';
 try{const data=new FormData();data.append('firmware',file);
 const result=await fetch('/firmware',{method:'POST',headers:{'X-DeskBuddy-Size':String(file.size)},body:data});
 status.textContent=await result.text();button.disabled=result.ok;
 }catch(e){status.textContent='Connection lost. Check Buddy before retrying.';button.disabled=false}
};
</script>)OTA");
 });
 server.on("/firmware",HTTP_POST,[](){
  if(!updateAuthorized()){server.requestAuthentication();return;}
  if(!receivingFirmware || !fileEnded || receivedBytes!=expectedBytes || !Update.end()){
   cancelFirmware();server.send(400,"text/plain","Update rejected. Check the board, image and OTA partition size.");return;
  }
  receivingFirmware=false;
  server.send(200,"text/plain","Firmware accepted. Buddy is restarting.");
  restartAt=millis()+750UL;
 },[](){
  HTTPUpload &part=server.upload();
  if(part.status==UPLOAD_FILE_START){
   cancelFirmware();
   if(restartAt || !updateAuthorized() || part.name!="firmware")return;
   String size=server.header("X-DeskBuddy-Size");
   long bytes=size.toInt();
   const esp_partition_t *slot=esp_ota_get_next_update_partition(nullptr);
   if(bytes<=0 || size!=String(bytes) || !slot || (size_t)bytes>slot->size)return;
   expectedBytes=(size_t)bytes;
   fileEnded=false;
   receivedBytes=0;
   receivingFirmware=Update.begin(expectedBytes,U_FLASH);
  }else if(part.status==UPLOAD_FILE_WRITE && receivingFirmware){
   if(part.currentSize>expectedBytes-receivedBytes || Update.write(part.buf,part.currentSize)!=part.currentSize)cancelFirmware();
   else receivedBytes+=part.currentSize;
  }else if(part.status==UPLOAD_FILE_END){
   fileEnded=receivingFirmware && part.totalSize==receivedBytes;
  }else if(part.status==UPLOAD_FILE_ABORTED)cancelFirmware();
 });
}
#endif
void setup(){
Serial.begin(115200);
loadBuddy();
dbLastInteraction=millis();
displaySetup();
#if ENABLE_HARDWARE_EXTRAS
extrasSetup();
#endif
WiFi.mode(WIFI_AP);WiFi.softAP(ssid,pass);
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
server.on("/faceDesign",HTTP_GET,[](){
 if(server.hasArg("style")){
  String v=server.arg("style");
  if(v!="0"&&v!="1"&&v!="2"){server.send(400,"text/plain","Unknown eye style");return;}
  eyeStyle=v.toInt();
 }else if(server.hasArg("speed")){
  String v=server.arg("speed");
  if(v!="65"&&v!="100"&&v!="150"){server.send(400,"text/plain","Unknown animation speed");return;}
  animationPercent=v.toInt();
 }else{server.send(400,"text/plain","Select an eye style or speed");return;}
 selectedPage=0;
 dbLastInteraction=millis();
 respond("Face design updated");
});
server.on("/mood",HTTP_GET,[](){String v=server.arg("value");if(v=="happy"||v=="normal"||v=="angry"||v=="surprised"||v=="sleepy"||v=="love"||v=="confused"){mood=v;dbSleeping=false;dbLastInteraction=millis();respond("Mood: "+v);}else server.send(400,"text/plain","Unknown mood");});
server.on("/clock",HTTP_GET,[](){clockSeconds=(unsigned long)server.arg("seconds").toInt()%86400UL;clockSetMillis=millis();clockReady=true;respond("Clock synced");});
server.on("/timer",HTTP_GET,[](){String a=server.arg("action");if(a=="start"){if(!running){running=true;phaseStart=millis();phaseAlert=false;}}else if(a=="pause"){if(running){unsigned long elapsed=millis()-phaseStart;phaseDuration=(elapsed>=phaseDuration)?0UL:phaseDuration-elapsed;}running=false;}else if(a=="reset"){running=false;workPhase=true;phaseDuration=25UL*60000UL;phaseAlert=false;}respond("Timer: "+a);});
server.on("/pet",HTTP_GET,[](){String a=server.arg("action");if(a=="play"){happiness=min(100,happiness+10);energy=max(0,energy-5);mood="happy";buddyMessage="Play time!";}else if(a=="rest"){energy=min(100,energy+15);mood="sleepy";buddyMessage="Recharge time."; }else if(a=="care"){happiness=min(100,happiness+5);energy=min(100,energy+5);buddyMessage="Thanks for caring!";}dbLastInteraction=millis();dbSleeping=false;saveBuddy();respond("Pet: "+a);});
server.on("/reminder",HTTP_GET,[](){int m=server.arg("minute").toInt();if(m<0||m>=1440){server.send(400,"text/plain","Invalid time");return;}reminderMinute=m;reminderText=server.arg("text");reminderTriggered=false;reminderId++;saveBuddy();respond("Reminder saved");});
server.on("/state",HTTP_GET,[](){
unsigned long remaining=phaseDuration;if(running){unsigned long elapsed=millis()-phaseStart;remaining=elapsed>=phaseDuration?0:phaseDuration-elapsed;}
String clock=clockReady?fmtTime(localSeconds())+" (HH:MM modulo 24h)":"Not synced";
if(clockReady){unsigned long s=localSeconds();char b[9];snprintf(b,sizeof(b),"%02lu:%02lu:%02lu",s/3600UL,(s/60UL)%60UL,s%60UL);clock=String(b);}
String reminder=(clockReady&&reminderTriggered)?reminderText:"";
String alert=phaseAlert?(workPhase?"Break finished! Back to focus.":"Focus complete! Take a break."):"";
String out="{\"eyeStyle\":"+String(eyeStyle)+",\"faceSpeed\":"+String(animationPercent)+",\"sleeping\":"+(dbSleeping?String("true"):String("false"))+",\"mood\":\""+jsonEscape(mood)+"\",\"clock\":\""+clock+"\",\"timer\":\""+fmtTime((remaining+999UL)/1000UL)+"\",\"phase\":\""+String(workPhase?"Focus session":"Break session")+"\",\"happiness\":"+String(happiness)+",\"energy\":"+String(energy)+",\"completedFocus\":"+String(completedFocus)+",\"message\":\""+jsonEscape(buddyMessage)+"\",\"alert\":\""+jsonEscape(alert)+"\",\"alertId\":"+String(alertId)+",\"reminderId\":"+String(reminderId)+",\"reminder\":\""+jsonEscape(reminder)+"\"}";
server.send(200,"application/json",out);
});
server.on("/diagnostics",HTTP_GET,[](){
 #if defined(ESP32)
 unsigned long seconds=(unsigned long)(esp_timer_get_time()/1000000);
 #else
 unsigned long seconds=millis()/1000UL;
 #endif
 String report="Uptime: "+String(seconds)+" s\nFree heap: "+String(ESP.getFreeHeap())+" bytes";
 report+="\nAccess point: "+String(ssid)+"\nIP: "+WiFi.softAPIP().toString();
 report+="\nConnected clients: "+String(WiFi.softAPgetStationNum());
 report+="\nDisplay: "+String(DISPLAY_TYPE==0?"browser only":(dbReady?"initialized":"initialization failed"));
 report+="\nTouch: "+String(ENABLE_HARDWARE_EXTRAS && ENABLE_TOUCH?"enabled":"disabled");
 report+="\nBuzzer: "+String(ENABLE_HARDWARE_EXTRAS && ENABLE_BUZZER?"enabled":"disabled");
 server.send(200,"text/plain",report);
});
#if defined(ESP32)
registerFirmwareUpdate();
#else
server.on("/firmware",HTTP_GET,[](){server.send(200,"text/plain","Dashboard firmware uploads require ESP32.");});
#endif
server.begin();lastPetDecay=millis();Serial.println(WiFi.softAPIP());
}
void loop(){
server.handleClient();
#if defined(ESP32)
if(restartAt && (long)(millis()-restartAt)>=0)ESP.restart();
#endif
// Do not force sleep on inactivity; preserve explicit sleep/wake controls.
static unsigned long lastDisplay=0;
unsigned long interval=250UL;
#if DISPLAY_TYPE >= 1 && DISPLAY_TYPE <= 4
if((selectedPage<0?(int)((millis()/4000UL)%4):selectedPage)==0)interval=40UL;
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
