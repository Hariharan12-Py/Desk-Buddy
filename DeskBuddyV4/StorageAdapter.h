#pragma once
// Minimal nonvolatile settings for DeskBuddy. Avoid excessive flash writes.
#if defined(ESP32)
#include <Preferences.h>
Preferences dbPrefs;
#elif defined(ESP8266)
#include <EEPROM.h>
#endif

struct DBStored {
  uint32_t magic;
  int32_t happy, power, reminder;
  char note[65];
  uint32_t checksum;
};
const uint32_t DB_MAGIC=0xDB220026UL;
uint32_t dbChecksum(const DBStored &s){
  uint32_t x=s.magic^(uint32_t)s.happy^(uint32_t)s.power^(uint32_t)s.reminder;
  for(unsigned i=0;i<sizeof(s.note);i++) x=(x*33UL)^(uint8_t)s.note[i];
  return x;
}
void loadBuddy(){
  DBStored s={};
#if defined(ESP32)
  dbPrefs.begin("deskbuddy",false);
  if(dbPrefs.getBytesLength("state")==sizeof(s))dbPrefs.getBytes("state",&s,sizeof(s));
#else
  EEPROM.begin(sizeof(s));
  EEPROM.get(0,s);
#endif
  if(s.magic!=DB_MAGIC || s.checksum!=dbChecksum(s) ||
     s.happy<0 || s.happy>100 || s.power<0 || s.power>100 ||
     s.reminder < -1 || s.reminder>=1440) return;
  s.note[sizeof(s.note)-1]=0;
  happiness=s.happy;energy=s.power;reminderMinute=s.reminder;
  reminderText=String(s.note);
}
void saveBuddy(){
  DBStored s={};
  s.magic=DB_MAGIC;s.happy=happiness;s.power=energy;s.reminder=reminderMinute;
  reminderText.substring(0,64).toCharArray(s.note,sizeof(s.note));
  s.checksum=dbChecksum(s);
#if defined(ESP32)
  dbPrefs.putBytes("state",&s,sizeof(s));
#else
  EEPROM.put(0,s);
  EEPROM.commit();
#endif
}
