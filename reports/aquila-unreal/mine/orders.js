import * as T from 'three';
import {V} from '../escort/models.js';
import {lighting,mine} from './quarry.js';
import {bench} from './bench.js';
import {contract,progress,sortie} from './sortie.js';

const canvas=document.querySelector('canvas'),caption=document.querySelector('#order'),keys=document.querySelector('#keys');
const renderer=new T.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance'});
renderer.shadowMap.enabled=true;
renderer.shadowMap.type=T.PCFShadowMap;
const scene=new T.Scene(),cam=new T.PerspectiveCamera(34,1,.1,132);
const sky=lighting(scene),mountain=mine(scene),controls=bench(scene),animate=sortie(scene,mountain);
const lowMotion=matchMedia('(prefers-reduced-motion: reduce)');
const ease=T.MathUtils.smoothstep,lerp=T.MathUtils.lerp,clamp=T.MathUtils.clamp;
const args=new URLSearchParams(location.search);
const presets={early:[3,2],deep:[3,3],quiet:[1,3],short:[1,2]};
const preset=key=>Object.hasOwn(presets,args.get(key))?presets[args.get(key)]:null;
const watch=preset('watch');
let [site,trips]=watch||preset('plan')||[3,0];
let phase='plan',elapsed=0,order=null,hover=null,yaw=0,pitch=0,drag=null,paused=false;
const store='aquila.mine.r168.'+(window===window.top?'full':'embedded');
const example=!!watch;
function resize(){
    const w=Math.max(1,canvas.clientWidth),h=Math.max(1,canvas.clientHeight);
    renderer.setPixelRatio(Math.min(devicePixelRatio,1.7,Math.sqrt(2400000/(w*h))));
    renderer.setSize(w,h,false);
    cam.aspect=sky.aspect.value=w/h;
    cam.updateProjectionMatrix();
}
new ResizeObserver(resize).observe(canvas);
resize();

function save(){
    if(example)return;
    try{
        if(phase==='flight')sessionStorage.setItem(store,JSON.stringify({site:order.site,trips:order.trips,elapsed,paused}));
        else sessionStorage.removeItem(store);
    }catch{/* With storage disabled the order lasts only as long as this document. */}
}
function launch(saved){
    if(phase!=='plan'||!trips)return;
    order=contract(site,trips);phase='flight';
    hover=drag=null;elapsed=saved?.elapsed||0;paused=!!saved?.paused;
    save();
}
function restore(){
    if(example)return launch();
    try{
        const saved=JSON.parse(sessionStorage.getItem(store));
        if(saved&&[1,3].includes(saved.site)&&[2,3].includes(saved.trips)&&
           Number.isFinite(saved.elapsed)&&saved.elapsed>=0){
            site=saved.site;trips=saved.trips;launch(saved);
        }
    }catch{/* Planning remains available without a persistent tab. */}
}
restore();
addEventListener('pagehide',save);
document.addEventListener('visibilitychange',()=>{if(document.hidden)save()});

function use(key){
    if(phase==='result'&&key==='lever'){
        if(example){
            // Rejoin the editable page without touching any pending interactive flight.
            location.replace(location.pathname);
            return;
        }
        phase='plan';order=null;elapsed=0;paused=false;hover=null;
        yaw=pitch=0;
        return;
    }
    if(phase!=='plan')return;
    if(key===2||key===3)trips=key;
    if(key==='planet')site=site===3?1:3;
    if(key==='lever')launch();
}
const ray=new T.Raycaster();
function pick(e){
    if(phase==='flight')return null;
    const r=canvas.getBoundingClientRect();
    ray.setFromCamera(new T.Vector2((e.clientX-r.left)*2/r.width-1,1-(e.clientY-r.top)*2/r.height),cam);
    const key=ray.intersectObjects(controls.targets,false)[0]?.object.userData.key;
    return phase==='result'&&key!=='lever'?null:key??null;
}
function look(y,p){
    yaw=clamp(y,-.45,.47);pitch=clamp(p,-.15,.21);
}
canvas.addEventListener('pointerdown',e=>{
    if(!e.isPrimary||e.button!==0)return;
    canvas.focus({preventScroll:true});canvas.setPointerCapture(e.pointerId);
    hover=pick(e);
    drag={key:hover,x:e.clientX,y:e.clientY,yaw,pitch,moved:false};
});
canvas.addEventListener('pointermove',e=>{
    if(!e.isPrimary)return;
    if(!drag){hover=pick(e);return}
    const dx=e.clientX-drag.x,dy=e.clientY-drag.y;
    if(Math.hypot(dx,dy)>7)drag.moved=true;
    if(drag.moved){
        hover=null;
        look(drag.yaw-dx*.004,drag.pitch+dy*.003);
    }
});
canvas.addEventListener('pointerup',e=>{
    if(!drag||!e.isPrimary)return;
    const tap=!drag.moved&&pick(e)===drag.key?drag.key:null;
    drag=null;hover=null;
    if(tap)use(tap);
});
canvas.addEventListener('pointercancel',()=>{drag=hover=null});
canvas.addEventListener('pointerleave',()=>{if(!drag)hover=null});
addEventListener('blur',()=>{drag=hover=null});
addEventListener('keydown',e=>{
    if(e.ctrlKey||e.metaKey||e.altKey)return;
    const k=e.key.toLowerCase();
    if(!['1','2','p','enter',' ','home','arrowleft','arrowright','arrowup','arrowdown','escape'].includes(k))return;
    const comparing=phase==='plan'&&(hover===2||hover===3)&&trips!==hover;
    e.preventDefault();hover=null;
    if(k==='home')look(0,0);
    if(k.startsWith('arrow'))look(yaw+({arrowleft:-.07,arrowright:.07}[k]||0),pitch+({arrowup:.042,arrowdown:-.042}[k]||0));
    if(e.repeat)return;
    if(k===' '&&phase==='flight'){paused=!paused;save()}
    if(k==='escape'&&phase==='plan')trips=0;
    if(k==='p')use('planet');
    if(k==='1'||k==='2')use(+k+1);
    if(k==='enter'&&!comparing)use('lever');
});
function tell(first,second){
    if(caption.textContent!==first)caption.textContent=first;
    if(keys.textContent!==second)keys.textContent=second;
}
function announce(s){
    const {plan,preview,action,aboard,home,wreck,t,breach,orbit,lift,lost}=s;
    const sector='Danger '+site;
    if(plan){
        const prefix=preview&&preview!==trips?'Preview · ':'';
        const detail=preview?prefix+sector+' · '+preview+' trips for '+(preview*2)+' iron. '+
            (lost?'Strike during lift. All cargo lost.':'Clear with '+(breach-orbit)+' s to spare.') :
            sector+' · When should Kestrel leave? Pick a stack of iron.';
        const hint=preview?'Orbit '+orbit+' s · Strike '+breach+' s · ':'1 early (4 iron) · 2 deep (6 iron) · ';
        const touch=matchMedia('(pointer: coarse)').matches;
        tell(detail,hint+(touch?'Tap globe to swap mines':'P swaps mines')+
            (prefix?' · Tap to set':trips?touch?' · Left lever launches':' · Enter launches':' · Drag to look'));
    }else if(phase==='result'){
        tell(sector+' · '+trips+' trips · '+(wreck?'Hit during lift. All six iron lost.':'Kestrel safe in orbit with '+aboard+' iron.'),
            'Left lever or Enter to plan again · '+(wreck?'Try two trips or switch mines.':'Try the same order on the other planet.'));
    }else{
        const info=wreck?'All six iron lost':home?aboard+' iron delivered':t>=lift?aboard+' iron at risk':
            'Trip '+(s.leg+1)+' of '+trips+' · '+aboard+' iron aboard';
        tell((paused?'Paused · ':'')+action+' · '+info,
            sector+' · Orders locked · '+Math.floor(t)+' s · Strike '+breach+' s · Orbit '+orbit+' s · Space '+(paused?'resumes':'pauses')+' · Drag to look');
    }
}
function camera(s,f,fold){
    // Move closer to the cut, then frame the loaded ship and its attackers for ascent.
    const focus=s.reduced?0:fold;
    const pull=f.drive*.65;
    const anchor=V(lerp(0,lerp(1.4,f.x,pull)+2.41*f.rising,focus),
        lerp(1.56,1.57+.92*f.rising+.81*f.fly-.52*pull,focus),lerp(.49,.41,focus));
    const inclination=.471+pitch-.151*focus;
    const turn=yaw+focus*(.121*pull-.134*f.rising);
    const zoom=lerp(1,.797-.27*pull-.16*f.rising,focus);
    const distance=(Math.max(21.95,35.14/cam.aspect)+Math.abs(yaw)*3.4+Math.abs(pitch)*5.7)*zoom;
    cam.position.set(Math.cos(inclination)*Math.sin(turn),Math.sin(inclination),Math.cos(inclination)*Math.cos(turn));
    cam.position.multiplyScalar(distance).add(anchor);
    cam.far=distance+58;cam.updateProjectionMatrix();cam.lookAt(anchor);cam.updateMatrixWorld();
    sky.yaw.value=turn;sky.cold.value=site===1?1:0;
}
let last=performance.now(),clock=0,checkpoint=0;
function frame(now){
    // While the bench is idle, avoid running a second full-rate scene inside the report.
    if(now>last&&now-last<32&&phase!=='flight'&&!drag){
        requestAnimationFrame(frame);
        return;
    }
    const dt=Math.min(.14,(now-last)/1000);last=now;
    const reduced=lowMotion.matches;
    if(!paused)clock+=dt;
    if(phase==='flight'&&!paused){
        elapsed+=dt;
        if(elapsed>=order.finish){elapsed=order.finish;phase='result';save()}
        else if(Math.floor(elapsed)!==checkpoint){checkpoint=Math.floor(elapsed);save()}
    }
    const plan=phase==='plan',preview=hover===2||hover===3?hover:trips;
    const current=order||contract(site,preview||2);
    const s={...current,...progress(current,elapsed),trips,plan,phase,preview,hover,reduced,dt,time:reduced?0:clock};
    const fold=phase==='flight'?(reduced?1:ease(elapsed,0,1.34)*(1-ease(elapsed,current.finish-.78,current.finish))):0;
    controls.update({...s,fold});
    mountain.site(site);
    const f=animate(s,s.time,reduced);
    camera(s,f,fold);announce(s);
    canvas.style.cursor=drag?.moved?'grabbing':hover&&!(hover==='lever'&&!trips)?'pointer':'grab';
    renderer.render(scene,cam);
    requestAnimationFrame(frame);
}
frame(last);
