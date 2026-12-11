#pragma once
#include <stdint.h>
#include <math.h>

// Platform-independent V4 Phase 1 eye and expression state machine.
// Supply monotonic milliseconds and a deterministic random value in [0, 999].
namespace DeskBuddyV4 {
enum Mood : uint8_t { NORMAL, HAPPY, ANGRY, SURPRISED, SLEEPY, LOVE, CONFUSED, EXCITED };
enum Blink : uint8_t { OPEN, BOTH, LEFT, RIGHT };
struct Face {
  Mood mood;
  Blink blink;
  float openness; // 0 = closed, 1 = open
  float gazeX;    // -1 = left, 1 = right
  float gazeY;
  float smile;    // -1 = frown, 1 = smile
};
class Engine {
  Mood mood_ = HAPPY;
  Mood target_ = HAPPY;
  Blink blink_ = OPEN;
  uint32_t nextBlink_ = 2500, blinkStart_ = 0, blinkLength_ = 180;
  uint32_t nextGaze_ = 1100, gazeStart_ = 0;
  float gazeFromX_ = 0, gazeFromY_ = 0, gazeToX_ = 0, gazeToY_ = 0;
  float gazeX_ = 0, gazeY_ = 0, smile_ = 0.8f;
  float openness_ = 1;
  bool initialized_ = false;
  static float clamp(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
  static float lerp(float a, float b, float t) { return a + (b-a)*t; }
  static float smooth(float t) { t=clamp(t); return t*t*(3-2*t); }
  static float mouth(Mood m) {
    switch(m) {
      case HAPPY: case LOVE: case EXCITED: return 0.85f;
      case ANGRY: return -0.85f;
      case CONFUSED: return -0.3f;
      default: return 0;
    }
  }
public:
  void setMood(Mood m) { if (m <= EXCITED) target_ = m; }
  Mood targetMood() const { return target_; }
  void reset(uint32_t now=0) {
    initialized_=true; mood_=target_; blink_=OPEN; openness_=target_==SLEEPY?0.12f:1.0f;
    nextBlink_=now+2500; blinkStart_=now; blinkLength_=180;
    nextGaze_=now+1100; gazeStart_=now;
    gazeFromX_=gazeFromY_=gazeToX_=gazeToY_=gazeX_=gazeY_=0;
    smile_=mouth(target_);
  }
  Face update(uint32_t now, uint16_t random1000) {
    if (!initialized_) reset(now);
    if(random1000>999) random1000=999;
    // Blink and gaze scheduling use wrap-safe unsigned elapsed comparisons.
    if(blink_==OPEN && (int32_t)(now-nextBlink_)>=0) {
      blink_ = random1000<760?BOTH:(random1000<880?LEFT:RIGHT);
      blinkStart_=now; blinkLength_=blink_==BOTH?180:260;
      nextBlink_=now+2700+(uint32_t)random1000*3;
    }
    if(blink_!=OPEN && (uint32_t)(now-blinkStart_)>=blinkLength_) blink_=OPEN;
    float eye=1.0f;
    if(blink_!=OPEN) {
      float p=clamp((float)(uint32_t)(now-blinkStart_)/(float)blinkLength_);
      eye=p<0.5f?1.0f-smooth(p*2):smooth((p-0.5f)*2);
    }
    if((int32_t)(now-nextGaze_)>=0) {
      gazeFromX_=gazeX_; gazeFromY_=gazeY_;
      gazeToX_=((int)(random1000%9)-4)/4.0f;
      gazeToY_=((int)((random1000/9)%5)-2)/2.0f;
      gazeStart_=now; nextGaze_=now+900+(uint32_t)random1000*2;
    }
    float p=smooth((float)(uint32_t)(now-gazeStart_)/280.0f);
    gazeX_=lerp(gazeFromX_,gazeToX_,p);
    gazeY_=lerp(gazeFromY_,gazeToY_,p);
    float desired=target_==SLEEPY?0.12f:1.0f;
    openness_=lerp(openness_,desired,0.12f);
    smile_=lerp(smile_,mouth(target_),0.12f);
    mood_=target_;
    return {mood_,blink_,clamp(eye*openness_),gazeX_,gazeY_,smile_};
  }
};
inline const char* moodName(Mood m) {
  switch(m) {
    case NORMAL:return "normal"; case HAPPY:return "happy";
    case ANGRY:return "angry"; case SURPRISED:return "surprised";
    case SLEEPY:return "sleepy"; case LOVE:return "love";
    case CONFUSED:return "confused"; case EXCITED:return "excited";
    default:return "normal";
  }
}
}
