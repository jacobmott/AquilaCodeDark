"use strict";
(() => {
  const C=LandingClock, $=id=>document.getElementById(id);
  const draw=saltReach(document.querySelector("canvas"));
  const base=()=>({...C.defaults});
  const slots=["8","9","0"], key="aquila.salt-reach.137.v1";
  const sets={
    1:["Original",{}],2:["Early call",{delay:.5}],3:["Fast climb",{lift:135}],
    4:["Fast crews",{haul:135}],5:["More warning",{lead:9}],
    6:["Hard push",{wave:120}],7:["Manual",{memory:1,window:6},false]
  };
  const clean=x=>Object.fromEntries(C.specs.map(([k,,v,min,max,step])=>{
    const n=x?.[k];
    return [k,Number.isFinite(n)&&n>=min&&n<=max?Math.round(n/step)*step:v];
  }));
  let current=base(), personal={}, active=0, history=[], picked="1", muted={}, lastRun="";
  let state=C.fresh(), running=false, remainder=0, last=0, auto=true, available=true, finalDials=null;
  const fields=[], controls=[];
  const setup=()=>({values:{...current},auto,muted:{...muted}});
  function restore(data) {
    current=clean(data.values);auto=data.auto!==false;muted={};
    for(const [id] of C.specs) if(data.muted?.[id]===true)muted[id]=true;
  }
  try {
    const saved=JSON.parse(localStorage.getItem(key));
    if(saved?.last){restore(saved.last);picked="";}
    for(const slot of slots)if(saved?.personal?.[slot]?.values)personal[slot]=saved.personal[slot];
  } catch {available=false;}
  function remember(msg) {
    try {localStorage.setItem(key,JSON.stringify({last:setup(),personal}));available=true;}
    catch {available=false;}
    $("note").textContent=available ? msg||"Changes remembered in this browser." : "Storage unavailable. Copy settings to keep them.";
  }
  const dials=()=>({...current,...Object.fromEntries(Object.keys(muted).map(k=>[k,C.defaults[k]]))});
  function push() {
    history.push({last:setup(),personal:{...personal},picked});
    if(history.length>80)history.shift();
    $("undo").disabled=false;
  }
  function select(i) {
    active=i;
    fields.forEach(({label},j)=>label.classList.toggle("active",i===j));
    const [key,name,v,,, ,unit,hint]=C.specs[i];
    $("selected").textContent=name;
    $("toggle").textContent=muted[key]?"Restore":"Bypass";
    $("toggle").setAttribute("aria-pressed",String(!!muted[key]));
    $("watch").textContent=hint+" Starting value "+v+unit+".";
    if(!running)draw(state,dials(),key);
  }
  function sync() {
    $("auto").checked=auto;
    controls.forEach(([id,el])=>{
      el.disabled=slots.includes(id)&&!personal[id];
      el.setAttribute("aria-pressed",String(picked===id));
      el.lastChild.textContent=sets[id]?.[0] || (personal[id]?"Saved":"Empty");
    });
    fields.forEach(({input,label,value},i)=>{
      const [k,,,,,step,unit]=C.specs[i];
      input.value=current[k];
      label.classList.toggle("off",!!muted[k]);
      value.textContent=(muted[k]?"Off · ":"")+Number(current[k].toFixed(step<1?1:0))+unit;
      input.setAttribute("aria-valuetext",value.textContent);
    });
    select(active); render();
  }
  function change(i,x) {
    const [k,,,min,max]=C.specs[i];
    x=Math.max(min,Math.min(max,Number(x.toFixed(2))));
    if(current[k]===x&&!muted[k])return;
    push();current[k]=x;delete muted[k];picked="";active=i;sync();remember();
  }
  C.specs.forEach(([id,name,v,min,max,step,unit],i)=>{
    const label=document.createElement("label");label.className="dial";
    label.append(name);
    const input=document.createElement("input"),value=document.createElement("output");
    input.type="range";input.min=min;input.max=max;input.step=step;
    input.setAttribute("aria-label",name);input.id="dial-"+id;
    label.append(value,input);$("dials").append(label);
    label.onclick=()=>select(i);input.onfocus=()=>select(i);
    input.oninput=()=>change(i,input.valueAsNumber);
    fields.push({input,label,value});
  });
  function restart(play=false) {
    state=C.fresh();running=play;remainder=0;last=performance.now();finalDials=null;
    sync();
  }
  function use(id) {
    if(!sets[id]&&!personal[id])return;
    push();
    if(sets[id])restore({values:{...base(),...sets[id][1]},auto:sets[id][2]});
    else restore(personal[id]);
    picked=id;restart(running);remember("Setup "+id+" loaded. Clock restarted.");
  }
  for(const id of [...Object.keys(sets),...slots]){
    const button=document.createElement("button"),kbd=document.createElement("kbd");
    button.onclick=()=>use(id);kbd.textContent=id;button.append(kbd,document.createTextNode(""));
    $("sets").append(button);controls.push([id,button]);
  }
  $("save").onclick=()=>{
    const slot=$("slot").value;
    push();personal[slot]=setup();picked=slot;sync();
    remember("Saved on "+slot+". Undo restores the previous setup.");
    $("slot").value=slots[(slots.indexOf(slot)+1)%3];
  };
  $("undo").onclick=()=>{
    const prev=history.pop();if(!prev)return;
    restore(prev.last);personal=prev.personal;picked=prev.picked;
    $("undo").disabled=history.length===0;sync();remember("Settings restored. The clock did not rewind.");
  };
  $("toggle").onclick=()=>{
    const [k]=C.specs[active];push();
    if(muted[k])delete muted[k];else muted[k]=true;
    picked="";sync();remember();
  };
  $("reset").onclick=()=>use("1");
  $("restart").onclick=()=>restart(true);
  $("auto").onchange=()=>{push();auto=$("auto").checked;picked="";sync();remember();};
  $("export").onclick=async()=>{
    const summary="Salt Reach, Danger 1 · "+(auto?"Auto":"Manual")+" · "+
      C.specs.map(([k,name,,,,,unit])=>name+" "+Number(dials()[k].toFixed(2))+unit).join(" · ");
    try{await navigator.clipboard.writeText(summary);$("note").textContent="Settings copied.";}
    catch{$("note").textContent=summary;}
  };
  const sec=t=>(t/C.hz).toFixed(2)+" s";
  function play() {
    if(C.resolved(state))return restart(true);
    running=!running;last=performance.now();render();
  }
  $("play").onclick=play;
  function call(i){
    if(C.resolved(state))return;
    C.call(state,dials(),i);render();
  }
  $("blue").onclick=()=>call(0);$("gold").onclick=()=>call(1);
  $("jump").onclick=()=>{
    const d=dials(),loads=state.ships.map(s=>s.loads);
    running=false;remainder=0;
    while(!C.resolved(state)){
      C.step(state,d,auto);
      if(state.ships.some((s,i)=>s.loads>loads[i]))break;
    }
    render();
  };
  function render(){
    const ended=C.resolved(state);
    if(ended){
      running=false;
      // Changing the next setup must not change the last recorded finish.
      finalDials??=dials();
    }
    const d=finalDials||dials(),gate=C.gateIn(state,d);
    $("play").textContent=ended?"Replay":running?"Pause":"Play";
    $("jump").disabled=ended;
    $("jump").textContent=state.ships.some(s=>s.phase==="work" || s.phase==="ready")?"Skip to next pickup":"Finish climb";
    $("wave").textContent=state.gate+1;
    $("gate").textContent=state.gate===3?"Open":sec(gate);
    $("gate").dataset.urgent=gate<=d.lead*C.hz?"yes":"no";
    $("haul").textContent=C.secured(state)+" logs";
    for(const [i,s] of state.ships.entries()){
      const btn=$(i?"gold":"blue");
      btn.disabled=ended||!["work","ready"].includes(s.phase);
      btn.dataset.ready=s.phase==="ready"?"yes":"no";
      const text={
        orbit:"In orbit · "+sec(s.returned),
        work:s.queued>=state.tick?"Order held":s.notice>state.tick?s.message:"Load in "+sec(C.eta(s,d)),
        ready:"Open · "+sec(s.until-state.tick),
        closing:"Doors closing",
        climb:"Climb · "+sec(Math.ceil(s.left/d.lift))
      };
      btn.querySelector("span").textContent=s.loads*4+" logs · "+text[s.phase];
    }
    const out=$("result"), until=C.gateIn(state,d,2);
    out.className="";
    if(ended) {
      const {win,logs,margin}=C.finish(state,d);
      const remaining=state.ships.filter(s=>s.phase==="climb");
      let verdict=win ? sec(margin)+" to spare." : margin>0?"Short of 12 logs.":"Wave four reached the gate.";
      if(!win&&remaining.length)verdict+=" "+sec(Math.ceil(Math.max(...remaining.map(s=>s.left))/d.lift))+" left to climb.";
      out.textContent=logs+" logs in orbit. "+verdict;
      out.className=win?"win":"late";
      lastRun=out.textContent;
    } else {
      out.textContent="Wave four in "+sec(until)+". "+(auto?"Blue calls after one load. Gold calls after two.":"Call each ship during its pickup window.");
      $("previous").textContent=lastRun?"Previous finish · "+lastRun:"Try Early call, then compare with Original.";
    }
    draw(state,d,C.specs[active][0]);
  }
  let request=null;
  function frame(now) {
    request=null;
    if(!running)return;
    const d=dials();
    remainder+=Math.min(250,Math.max(0,now-last))*C.hz*Number($("rate").value)/1000;
    last=now;
    if(remainder>=1){
      while(remainder>=1&&!C.resolved(state)){C.step(state,d,auto);remainder--;}
      render();
    }
    if(running)request=requestAnimationFrame(frame);
  }
  function animate(){if(running&&request===null)request=requestAnimationFrame(frame);}
  document.addEventListener("click",animate);
  document.addEventListener("visibilitychange",()=>{if(document.hidden&&running)play();});
  document.addEventListener("keydown",e=>{
    if(e.metaKey||e.ctrlKey||e.altKey||e.target.tagName==="SELECT")return;
    const k=e.key.toLowerCase(),[id,,,,,step]=C.specs[active];
    if(e.repeat&&!k.startsWith("arrow"))return;
    if(k==="arrowdown"||k==="arrowup"){
      const i=(active+(k==="arrowup"?-1:1)+fields.length)%fields.length;
      fields[i].input.focus({preventScroll:true});select(i);
    }else if(k==="arrowleft"||k==="arrowright")change(active,current[id]+(k==="arrowleft"?-step:step));
    else if(k==="q")$("toggle").click();
    else if(k==="r")restart(true);
    else if(k==="j"||k==="n")call(k==="j"?0:1);
    else if(k==="z")$("rate").value=$("rate").value===".25"?"1":".25";
    else if(k===" ")play();
    else if(/^[0-9]$/.test(k))use(k);
    else return;
    e.preventDefault();animate();
  });
  if(!available)$("note").textContent="Browser storage unavailable. Copy settings to keep them.";
  restart();
})();
