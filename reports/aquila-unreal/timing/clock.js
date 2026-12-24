// Timing exercise only. No simulated casualties, campaign reads or campaign writes.
// Round 136, Danger 1. See AquilaLanding.h, LiftEnd, CanRecall and NextWaveTick.
"use strict";
const LandingClock = (() => {
  const hz = 30, gates = [1040,1870,2200], start = 960;
  const specs = [
    // Stable key, label, initial, min, max, step, unit, visual cue
    ["delay","Gold’s delay",1.5,0,8,.1,"s","Auto only. Watch Gold’s second pickup. A late order misses the window."],
    ["lift","Climb speed",100,10,400,5,"%","Watch the rising ship. Speed changes during the climb."],
    ["haul","Crew speed",100,10,400,5,"%","Watch the little carriers. Changes the remaining travel on repeat trips."],
    ["window","Pickup window",4,0,10,.5,"s","Watch the open ring. Each window keeps its length once it opens."],
    ["memory","Early orders",0,0,4,.1,"s","In manual mode, call before loading. A stored order fires as the rack fills."],
    ["wave","Wave pace",100,10,400,5,"%","Watch the gate clock. Only the time still left changes."],
    ["lead","Warning lead",3,0,12,.5,"s","Watch the red gate rings before a wave. Zero hides the warning."]
  ];
  const defaults = Object.fromEntries(specs.map(([k,,v])=>[k,v]));
  const sizes = [4,5,6];
  function fresh() {
    return {tick:start, gate:0, pressure:start*100, opened:[], ships:["Blue","Gold"].map(name=>({
      name, loads:0, phase:"work", work:12000, total:12000, until:0, queued:-1, left:0,
      departed:null, returned:null, message:""
    }))};
  }
  function lift(s,t) {
    s.phase="climb"; s.left=19000; s.departed=t; s.queued=-1; s.message="";
  }
  const eta=(s,d)=>Math.ceil(s.work/(s.loads ? d.haul : 100));
  function call(state,d,i) {
    const s=state.ships[i], t=state.tick;
    if(s.phase==="ready") {lift(s,t);return;}
    if(s.phase!=="work") return;
    const early=Math.round(hz*d.memory);
    if(s.loads<2 && eta(s,d)<=early){
      s.queued=t+early; s.message="Order held";
    } else {
      s.message=s.loads===2 ? "Last load leaves automatically" : "Too early";
    }
    s.notice=t+30;
  }
  function step(state,d,auto) {
    const t=++state.tick;
    state.pressure+=d.wave;
    if(state.gate<gates.length && state.pressure>=gates[state.gate]*100) {
      state.opened.push(t); state.gate++;
    }
    for(const [i,s] of state.ships.entries()){
      if(s.phase==="orbit") continue;
      if(s.phase==="climb"){
        s.left-=d.lift;
        if(s.left<=0){s.phase="orbit";s.returned=t;}
        continue;
      }
      if(s.phase==="work") {
        s.work-=s.loads ? d.haul : 100;
        if(s.work>0) continue;
        s.loads++; s.phase="ready"; s.arrived=t;
        s.until=t+Math.round(hz*d.window);
        s.message="";
        // Final full load leaves automatically. A manual recall climbs in 190 ticks.
        // Normal departures in the native build clear 210 ticks after final stow.
        if(s.loads===3){s.phase="closing";s.until=t+20;continue;}
        if(s.queued>=t && s.until>t){lift(s,t);continue;}
        s.queued=-1;
      }
      if(s.phase==="closing"){if(t>=s.until) lift(s,t);continue;}
      if(t>=s.until) {
        s.phase="work";s.work=s.total=78000;
        s.message="Crew dispatched";s.notice=t+30;
      } else if(auto && s.loads===i+1 && t-s.arrived>=Math.round((i?d.delay:3)*hz)) {
        lift(s,t);
      }
    }
  }
  const secured=state=>state.ships.reduce((n,s)=>n+(s.phase==="orbit"?4*s.loads:0),0);
  const resolved=state=>state.gate===3 || state.ships.every(s=>s.phase==="orbit");
  const gateIn=(state,d,n=state.gate)=>Math.ceil((gates[n]*100-state.pressure)/d.wave);
  function finish(state,d) {
    const arrived=state.ships.every(s=>s.phase==="orbit");
    const margin=arrived ? gateIn(state,d,2) : 0;
    const logs=secured(state);
    return {logs, margin, win:logs>=12 && arrived && margin>0};
  }
  return {specs,defaults,fresh,step,eta,call,hz,gates,gateIn,secured,resolved,finish,sizes};
})();
if(typeof module!=="undefined") module.exports=LandingClock;
