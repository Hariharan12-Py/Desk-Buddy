/* DeskBuddy V4 Phase 1 browser counterpart to ExpressionEngine.h.
   Pure, deterministic logic: pass time in milliseconds and a random sample 0..999. */
(function(root,factory){
  const api=factory();
  if(typeof module==='object'&&module.exports)module.exports=api;
  root.DeskBuddyV4=api;
})(typeof globalThis!=='undefined'?globalThis:this,function(){
  'use strict';
  const MOODS=['normal','happy','angry','surprised','sleepy','love','confused','excited'];
  const clamp=(x,a=0,b=1)=>Math.max(a,Math.min(b,x));
  const smooth=t=>{t=clamp(t);return t*t*(3-2*t)};
  const mouth=m=>['happy','love','excited'].includes(m)?0.85:m==='angry'?-0.85:m==='confused'?-0.3:0;
  const elapsed=(now,then)=>(now-then)>>>0;
  const reached=(now,deadline)=>((now-deadline)|0)>=0;
  class Engine {
    constructor(now=0){this.target='happy';this.reset(now)}
    reset(now=0){
      this.mood=this.target;this.blink='none';this.openness=this.target==='sleepy'?.12:1;
      this.nextBlink=(now+2500)>>>0;this.blinkStart=now>>>0;this.blinkLength=180;
      this.nextGaze=(now+1100)>>>0;this.gazeStart=now>>>0;
      this.fromX=0;this.fromY=0;this.toX=0;this.toY=0;this.gazeX=0;this.gazeY=0;
      this.smile=mouth(this.target);return this;
    }
    setMood(m){if(!MOODS.includes(m))throw new RangeError('Unknown mood: '+m);this.target=m}
    update(now,random1000=500){
      now=now>>>0;const r=clamp(Math.trunc(random1000),0,999);
      if(this.blink==='none'&&reached(now,this.nextBlink)){
        this.blink=r<760?'both':r<880?'left':'right';
        this.blinkStart=now;this.blinkLength=this.blink==='both'?180:260;
        this.nextBlink=(now+2700+r*3)>>>0;
      }
      if(this.blink!=='none'&&elapsed(now,this.blinkStart)>=this.blinkLength)this.blink='none';
      let blinkOpen=1;
      if(this.blink!=='none'){
        const p=clamp(elapsed(now,this.blinkStart)/this.blinkLength);
        blinkOpen=p<.5?1-smooth(p*2):smooth((p-.5)*2);
      }
      if(reached(now,this.nextGaze)){
        this.fromX=this.gazeX;this.fromY=this.gazeY;
        this.toX=((r%9)-4)/4;this.toY=((Math.floor(r/9)%5)-2)/2;
        this.gazeStart=now;this.nextGaze=(now+900+r*2)>>>0;
      }
      const p=smooth(elapsed(now,this.gazeStart)/280);
      this.gazeX=this.fromX+(this.toX-this.fromX)*p;
      this.gazeY=this.fromY+(this.toY-this.fromY)*p;
      this.openness+=( (this.target==='sleepy'?.12:1)-this.openness)*.12;
      this.smile+=(mouth(this.target)-this.smile)*.12;
      this.mood=this.target;
      return {mood:this.mood,blink:this.blink,openness:clamp(blinkOpen*this.openness),
        gazeX:this.gazeX,gazeY:this.gazeY,smile:this.smile};
    }
  }
  return {MOODS,Engine};
});
