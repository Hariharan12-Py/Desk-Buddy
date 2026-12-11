#include "../DeskBuddyV4/ExpressionEngine.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace DeskBuddyV4;
int main() {
  Engine e; e.reset(0);
  Face f=e.update(0,500);
  assert(f.mood==HAPPY && f.blink==OPEN && f.openness>0.9f);
  f=e.update(2500,500);
  assert(f.blink==BOTH);
  f=e.update(2590,500);
  assert(f.openness<0.1f);
  f=e.update(2681,500);
  assert(f.blink==OPEN && f.openness>0.9f);
  e.setMood(SLEEPY);
  for(uint32_t t=2700;t<5000;t+=33) f=e.update(t,500);
  assert(f.mood==SLEEPY && f.openness<0.2f);
  e.setMood(EXCITED);
  for(uint32_t t=5000;t<8000;t+=33) f=e.update(t,500);
  assert(f.mood==EXCITED && f.smile>0.7f);
  assert(f.gazeX>=-1.0f && f.gazeX<=1.0f);
  assert(f.gazeY>=-1.0f && f.gazeY<=1.0f);
  // Wraparound should not lock blink state.
  Engine wrap; wrap.reset(0xfffffff0u);
  wrap.update(0xfffffff0u,0);
  f=wrap.update(2600u,0);
  assert(f.blink==BOTH);
  f=wrap.update(2800u,0);
  assert(f.blink==OPEN);
  assert(moodName(CONFUSED)[0]=='c');
  std::puts("V4 Phase 1 engine tests passed");
}
