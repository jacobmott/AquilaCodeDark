import * as T from 'three';
import {V,pi,group,box,mesh,cyl,rim,lamp,batch,shadow,drone,ship,logger,raider,log,aqua,ice} from './models.js';
import {deck} from './environment.js';
import {exercise,duration} from './mission.js';
import {guardBeacons} from './guidance.js';
import {guardDrill} from './demonstration.js';

const canvas=document.querySelector('canvas'),status=document.querySelector('#order'),keys=document.querySelector('#keys');
const renderer=new T.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance'});
renderer.shadowMap.enabled=true;
renderer.shadowMap.type=T.PCFShadowMap;
const fitting=canvas.hasAttribute('data-mission');
const stage=new T.Scene(),cam=new T.PerspectiveCamera(34,1,.2,125);
const scene=fitting?group(stage):stage;
const {space,tree,glow}=deck(scene,fitting);
if(fitting)for(const o of [...scene.children]){
    if(o.isDirectionalLight||o.isHemisphereLight||o.material?.isShaderMaterial)stage.add(o);
}
const guard=drone(scene),gold=ship(scene),rig=logger(scene);
const beacons=guardBeacons(scene,guard.obj,rig.obj,gold.obj,cam);
const home=V(0,1.89,3.31),start=V(-3.49,0,fitting?1.14:1.96),end=V(-4.22,0,-.065);
const clamp=T.MathUtils.clamp,smooth=(x,a,b)=>T.MathUtils.smoothstep(x,a,b);
const lerp=T.MathUtils.lerp;
const reduced=matchMedia('(prefers-reduced-motion: reduce)');
const maxTime=fitting?duration:12,fire=5.25,hit=6.45;
const guardShadow=shadow(scene,0,.09,0,1,.49);
guard.obj.position.copy(home);
const targets=[rig.obj,gold.obj];
let yaw=0,pitch=.47;
function resize(){
    const w=Math.max(1,canvas.clientWidth),h=Math.max(1,canvas.clientHeight);
    renderer.setPixelRatio(Math.min(window.devicePixelRatio,1.6,Math.sqrt(2450000/(w*h))));
    renderer.setSize(w,h,false);cam.aspect=space.aspect.value=w/h;
    cam.updateProjectionMatrix();
}
new ResizeObserver(resize).observe(canvas);
resize();
function camera(){
    const aspect=cam.aspect;
    const distance=Math.max(fitting?20.4:18.6,33.4/aspect)+Math.abs(yaw)*4.8+Math.max(0,pitch-.47)*5.4;
    cam.position.set(distance*Math.cos(pitch)*Math.sin(yaw),1.31+distance*Math.sin(pitch),distance*Math.cos(pitch)*Math.cos(yaw));
    cam.far=Math.max(110,distance+60);cam.updateProjectionMatrix();
    cam.lookAt(0,1.31,0);cam.updateMatrixWorld();
    space.sweep.value=yaw;
}
// Physical docking lights appear under equipment that accepts a guard.
function magnet(size){
    const g=group(scene),mat=lamp(0x68fff1);
    const band=rim(g,mat,0,0,0,size,.031);
    const tabs=group(g);
    for(let j=0;j<4;j++){
        const p=group(tabs);p.rotation.y=j*pi/2;
        box(p,mat,0,.021,size,.56,.056,.14);
        for(const s of [-1,1])box(p,mat,s*.135,.03,size+.296,.318,.048,.073).rotation.y=-s*.63;
    }
    batch(tabs);
    return {g,tabs,band,mat};
}
const receivers=[magnet(2.06),magnet(3.38)],dock=magnet(1.5);
dock.g.position.set(0,.21,3.31);
const marker=group(scene);
for(let i=0;i<3;i++)rim(marker,aqua,0,.47+.25*i,0,.83-.099*i,.017);
batch(marker);
marker.position.z=3.31;
const wake=group(scene);
for(let i=0;i<19;i++)cyl(wake,aqua,0,0,0,.064,.064,.035,8);
const timber=log(scene,0,0,0,1.3);
timber.scale.setScalar(1.32);
batch(timber);
const mission=fitting?exercise(stage,scene,gold,rig,timber,cam):null;
const drill=fitting?guardDrill(scene,guard.obj,cam):null;
let drilling=false;
const observing=()=>mission?.phase==='flight';
const sparks=[ice,lamp(0xff7421),lamp(0xffdd7e)];
const raid=[0,1].map((i)=>{
    const foe=raider(scene);
    const warning=group(scene),pulse=lamp(0xff5338);
    const point=mesh(warning,new T.OctahedronGeometry(.19),pulse);
    for(const s of [-1,1])box(warning,pulse,.23*s,0,.08,.25,.055,.08);
    const burst=group(scene);
    const chunks=[];
    for(let k=0;k<27;k++){
        const angle=k*2.4,speed=1.2+(k%9)*.45;
        const part=box(burst,sparks[k%3],0,0,0,.084,.083,.32);
        const v=V(Math.cos(angle)*speed,1.7+(k%7)*.72,Math.sin(angle)*speed);
        chunks.push({part,v});
    }
    const flash=new T.PointLight(0xff8726,0,4);
    scene.add(flash);
    const smoke=group(scene);
    for(let k=0;k<9;k++){
        const mat=new T.MeshStandardMaterial({color:k%2?0x353d46:0x4d5660,transparent:true,depthWrite:false});
        const puff=mesh(smoke,new T.DodecahedronGeometry(.44),mat);
        puff.castShadow=false;
    }
    const scar=group(scene);
    for(let j=0;j<4;j++){
        const piece=box(scar,j%2?0x321d18:lamp(0xff5418),Math.sin(j*2)*.23,0,Math.cos(j*2)*.22,.18,.16,.58,.04);
        piece.rotation.z=j*1.2;piece.rotation.y=j*.75;
    }
    batch(scar);
    const embers=group(scene);
    for(let j=0;j<8;j++)box(embers,sparks[1+j%2],0,0,0,.048,.16,.046);
    return {foe,warning,point,burst,chunks,smoke,flash,scar,embers};
});
const bolt=mesh(scene,new T.CylinderGeometry(.048,.048,1,8),aqua);
const shield=mesh(scene,new T.IcosahedronGeometry(1,1),
    new T.MeshBasicMaterial({color:0x80fff6,transparent:true,wireframe:true,depthWrite:false}));
const alwaysUp=V(0,1,0);
function beam(a,b){
    bolt.visible=true;bolt.position.lerpVectors(a,b,.5);
    const dir=b.clone().sub(a);
    bolt.scale.y=dir.length();bolt.quaternion.setFromUnitVectors(alwaysUp,dir.normalize());
}
// Both threats follow the same route and clock for either assignment.
function inbound(i,t){
    const s=i?1:-1,progress=smooth(t,3.05,hit);
    const launch=V(s*8.08,4.32,-5.4);
    const impact=i?V(3.12,2.81,.64):V(-4.18,2.51,.23);
    return launch.lerp(impact,progress).add(V(-s*.68,1.25,.2).multiplyScalar(Math.sin(progress*pi)));
}
function attack(i,clock){
    const {foe,warning,point,burst,chunks,smoke,flash,scar,embers}=raid[i];
    const intercepted=assignment===i;
    const event=intercepted?fire:hit;
    const age=t-event,origin=inbound(i,event);
    foe.visible=t>=2.83 && age<0;
    if(foe.visible){
        foe.position.copy(inbound(i,t));
        foe.scale.setScalar(smooth(t,2.83,3.19)*(i&&mission?.site===1?1.35:1));
        foe.lookAt(inbound(i,hit));foe.rotateZ((i?1:-1)*.27*Math.sin(t*3.7));
    }
    warning.visible=foe.visible&&t<4.73;
    warning.position.copy(foe.position);warning.position.z+=.68;
    point.scale.setScalar(.9+.45*Math.cos(t*12));
    burst.visible=age>=0 && age<.78;
    burst.position.copy(origin);
    if(burst.visible){
        for(const {part,v} of chunks){
            part.position.copy(v).multiplyScalar(age);part.position.y-=6.9*age**2;
            part.scale.setScalar((1-age/.78)*(reduced.matches?.52:1));
            part.rotation.set(v.x+age,age*3+v.z,age*5);
        }
    }
    flash.position.copy(origin);
    flash.intensity=burst.visible&&!reduced.matches?7*(1-smooth(age,0,.47)):0;
    const damage=!intercepted&&age>=0&&!(i&&mission?.blocked());
    scar.visible=embers.visible=smoke.visible=damage;
    const attached=i?V(-.78,2.81,1.44).applyQuaternion(gold.obj.quaternion).add(gold.obj.position):origin;
    scar.position.copy(attached);smoke.position.copy(attached);embers.position.copy(attached);
    smoke.scale.setScalar(i&&mission?.lost()?2:1);
    if(embers.visible)embers.children.forEach((spark,k)=>{
        const u=(clock*1.12+k/8)%1;
        spark.position.set(.31*Math.sin(k*4)+u*.18,.12+u*(.38+.14*k),.23*Math.cos(k));
        spark.rotation.z=.38*Math.sin(k+u);spark.scale.setScalar(1-u);
    });
    if(smoke.visible)smoke.children.forEach((puff,k)=>{
        const u=(clock*.476+k/9)%1;
        puff.position.set(.16*Math.sin(k+clock)+u*.45,u*2.66,.14*Math.cos(k+clock));
        puff.scale.setScalar((.4+u*.92)*smooth(age,0,.41));
        puff.rotation.set(k,u*3,clock*.3);
        puff.material.opacity=.88*(1-u*u);
    });
}

const idle='Move the guard to the logger or the dropship Kestrel.';
const help='Drag the guard or tap it, then tap a vehicle.   ·   1  Logger     2  Kestrel     Esc  Dock';
const repeat='Move the guard again or use 1 or 2.   ·   R  Replay     Esc  Dock     Space  Pause';
const orders=['logger','kestrel'];
let assignment=-1,t=0,clock=0,paused=false,held=false,hover=-1,gesture=null,dragPoint=null;
let from=home.clone(),lastTime=0,rewind=0,previousTurn=0;
rig.obj.position.copy(start);
rig.obj.rotation.y=-1.38;
function say(message,hint){
    if(status.textContent!==message)status.textContent=message;
    if(keys.textContent!==hint)keys.textContent=hint;
}
function narrate(){
    if(mission){say(...mission.describe(held,hover,drilling));return;}
    if(held||hover===3){
        say(hover===0?'Escort the logger into the trees.':hover===1?'Hold the ramp while Kestrel loads.':
            'The drone can guard one vehicle.', 'Choose the logger or the ship.   ·   1  Logger     2  Kestrel     Esc  Cancel');
    }else if(assignment===-1)say(idle,help);
    else if(paused)say('Rehearsal paused.','Space  Resume     R  Replay     Esc  Dock');
    else{
        const left=assignment===0;
        const label=left?'Escort the logger':'Guard Kestrel’s ramp';
        let line=left?'The guard follows the machine.':'The guard stays beside Kestrel.';
        if(t>=2.84)line='Two raiders inbound. Watch the guard turn.';
        if(t>=fire)line=left?'The logger is clear. Kestrel is exposed.':'Kestrel is clear. The logger is exposed.';
        if(t>=hit)line=left?'Kestrel took a hit. The logger can keep cutting.':'Kestrel is intact. The logger has stopped.';
        if(t>=maxTime)line=left?'New log recovered. Kestrel took a hit.':'Kestrel is intact. No new log recovered.';
        say(label+'   ·   '+line,t>=maxTime?'Place the guard elsewhere or replay the same order.   ·   R  Replay     Esc  Dock':repeat);
    }
}
function release(){
    held=false;dragPoint=null;hover=-1;gesture=null;
}
function setOrder(index,link=true){
    if(mission){
        const before=mission.phase;
        if(!mission.command(index)){release();narrate();return;}
        if(before==='fit'&&(index===4||index===5||index===8)){
            // A fitting change leaves the existing guard formation alone.
            release();narrate();return;
        }
        index=mission.job;
        if(before!==mission.phase){yaw=0;pitch=.47;}
    }
    from.copy(guard.obj.position);
    rewind=(rig.obj.position.z-start.z)/(end.z-start.z);
    previousTurn=rig.obj.rotation.y;
    release();assignment=index;paused=false;t=0;
    if(link&&!mission){
        const url=new URL(location.href);
        url.hash=orders[index]||'';
        if(location.href!==url.href)history.replaceState(null,'',url);
    }
    narrate();
}
function fromLink(){
    // Earlier reports linked directly to the second crew.
    const name=location.hash.slice(1);
    setOrder(name==='gold'?1:orders.indexOf(name),false);
}
if(mission){
    assignment=mission.job;t=mission.initialTime;hover=mission.initialFocus;
}else{
    window.addEventListener('hashchange',fromLink);
    fromLink();
}
function machinery(elapsed){
    const protectedLogger=assignment===0&&!mission?.lost();
    // Reset the miniature on reassignment. The parked deck has no running drill.
    const reset=1-smooth(elapsed,0,.72);
    const t=assignment===-1||mission?.phase==='fit'?0:elapsed;
    const out=smooth(t,1.5,4.75),back=protectedLogger?smooth(t,8.77,fitting?11.19:11.74):0;
    const reach=out-back+rewind*reset;
    rig.obj.position.lerpVectors(start,end,reach);
    const turn=lerp(-1.38,-2.55,smooth(t,.72,2.55)-(protectedLogger?smooth(t,10.21,11.95):0));
    rig.obj.rotation.y=mission?.phase==='fit'?turn:lerp(turn,previousTurn,reset);
    rig.wheels.forEach(w=>w.rotation.x=reach*3.94);
    const cutting=protectedLogger?smooth(t,6.48,7.43)-smooth(t,7.53,8.48):0;
    rig.arm.rotation.x=-.24+cutting*.59;
    rig.saw.rotation.y=Math.min(t,protectedLogger?7.8:hit)*12;
    tree.rotation.set(protectedLogger?1.47*smooth(t,7.22,7.95):0,pi/2,0,'YXZ');
    tree.visible=!protectedLogger || t<7.96;
    const load=smooth(t,7.96,8.7);
    timber.visible=protectedLogger && t>=7.96;
    const rack=V(0,1.89,-.99).applyQuaternion(rig.obj.quaternion).add(rig.obj.position);
    timber.position.lerpVectors(tree.position.clone().add(V(.88,.36,0)),rack,load);
    timber.position.y+=Math.sin(pi*load)*2.64;
    timber.rotation.y=lerp(-pi/2,rig.obj.rotation.y,load);
    gold.ramp.rotation.x=.173-1.17*(assignment===1?smooth(t,0,.51)-smooth(t,.58,1.46):0);
    if(protectedLogger&&t>hit)gold.ramp.rotation.x+=.062*Math.sin((t-hit)*11)*Math.exp((hit-t)*2);
}
function pose(dt){
    const active=assignment!==-1;
    const onDeck=mission?.phase==='fit';
    const dest=home.clone();
    let look=V(0,1.6,9);
    if(active){
        const side=assignment;
        const pad=side?V(2.15,2.38,2.12):rig.obj.position.clone().add(V(1.54,3.16,.26));
        // Leave Kestrel's name and the cargo in its ramp visible from the deck camera.
        if(side&&mission)pad.lerp(V(1.64,3.49,2.12),onDeck?1:1-smooth(t,0,1.18));
        const engage=onDeck?0:smooth(t,3.72,4.97)-smooth(t,5.44,6.74);
        if(onDeck&&side&&!reduced.matches)pad.y+=.51*(smooth(t,.68,1.46)-smooth(t,2.72,3.48));
        pad.add(V(side?.52:-.54,1.4,-1.75).multiplyScalar(engage));
        const arrive=observing()||(onDeck&&reduced.matches)?1:smooth(t,0,1.27);
        dest.lerpVectors(from,pad,arrive);
        dest.y+=Math.sin(pi*arrive)*1.03;
        if(!onDeck)look.lerp(inbound(side,Math.min(t,fire)),smooth(t,3,3.85)-smooth(t,5.74,6.82));
    }else dest.lerp(from,Math.exp(-8*t));
    if(!reduced.matches)dest.y+=.084*Math.sin(clock*2.66);
    if(held){
        if(dragPoint)dest.copy(dragPoint);
        else dest.y+=.58;
        if(hover>=0&&hover<2){
            const pivot=targets[hover].position;
            dest.lerp(V(pivot.x,hover?4.27:3.62,pivot.z+.38),.66);
        }
    }
    const body=guard.obj;
    drilling=drill?.aim(assignment,t,active&&onDeck&&!held&&!reduced.matches,look)??false;
    const snap=onDeck&&(reduced.matches||dt===0&&t>0);
    body.position.lerp(dest,snap?1:1-Math.exp(-dt*(held?28:17)));
    const heading=Math.atan2(look.x-body.position.x,look.z-body.position.z);
    body.rotation.y+=Math.atan2(Math.sin(heading-body.rotation.y),Math.cos(heading-body.rotation.y))*(snap?1:1-Math.exp(-dt*9));
    body.rotation.z=clamp((body.position.x-dest.x)*.36,-.28,.28);
    // Acknowledge the assignment before the logger heads out.
    body.rotation.x=active&&!held&&!reduced.matches?.38*Math.sin(pi*smooth(t,.84,1.48)):0;
    drill?.fire(t,drilling);
    guard.eye.rotation.x=.073*(1+Math.sin(clock*2.3));
    for(const {fan,nacelle,s} of guard.rotors){
        fan.rotation.y=clock*9*s;nacelle.rotation.z=s*(held?.29:.08);
    }
    guardShadow.position.set(body.position.x,.09,body.position.z);
    guardShadow.visible=active&&!held;
    glow.intensity=held?9:active?1:4.6+Math.cos(clock*2);
    marker.visible=!active&&!held;
    marker.position.y=reduced.matches?0:.092*Math.sin(clock*2.66);
    const planning=!mission||mission.phase==='fit';
    const guardFocus=planning&&(held||hover===3||(!active&&hover===2));
    const gearFocus=!held&&mission?.gearFocus(hover);
    beacons(reduced.matches?0:clock,guardFocus,gearFocus,planning?hover:-1);
    for(const [j,g] of [...receivers,dock].entries()){
        if(j<2)g.g.position.set(targets[j].position.x,.102,targets[j].position.z);
        const hot=hover===j||(gearFocus&&j===1);
        g.g.visible=planning&&((j<2&&(guardFocus||hot||(!gearFocus&&assignment===j))) || (j===2&&held));
        g.tabs.rotation.y=reduced.matches?0:clock*.37;
        g.mat.color.set(hot?0xfff2ac:assignment===j?0x5cfff4:0x8ce1f4);
        g.g.scale.setScalar(hot?1.07:1);
        g.tabs.visible=hot||guardFocus;
    }
    wake.visible=held&&hover>=0&&hover<=2;
    if(wake.visible){
        const point=hover===2?home:targets[hover].position;
        wake.children.forEach((p,k)=>{
            const u=(k+.5)/wake.children.length;
            p.position.lerpVectors(body.position,point,u);
            p.position.y+=Math.sin(pi*u)*.6;
        });
    }
    bolt.visible=shield.visible=false;
    if(active&&!held&&!onDeck){
        if(t>=4.89 && t<fire){
            const muzzle=V(0,.04,.77).applyQuaternion(body.quaternion).add(body.position);
            beam(muzzle,inbound(assignment,t));
        }
        if(t>=fire && t<fire+.55){
            shield.visible=true;shield.position.copy(inbound(assignment,fire));
            shield.scale.setScalar(.22+(t-fire)*2.15);shield.material.opacity=(fire+.55-t)*1.39;
        }
    }
}

// All input paths issue the same order. Dragging empty space changes the view only.
const ray=new T.Raycaster(),uv=new T.Vector2(),plane=new T.Plane(V(0,1,0),-2.32);
function pointer(e){
    const r=canvas.getBoundingClientRect();
    uv.set((e.clientX-r.left)*2/r.width-1,1-(e.clientY-r.top)*2/r.height);
    stage.updateMatrixWorld();ray.setFromCamera(uv,cam);
}
function pick(skipGuard=false){
    if(mission){
        const id=mission.pick(ray);
        if(mission.phase!=='fit')return id;
        if(!skipGuard&&id>=2)return id;
        if(skipGuard&&id>=4&&id!==8)return -1;
    }
    if(!skipGuard && ray.intersectObject(guard.obj,true).length)return 3;
    // Parked or retracted fittings must not intercept a click.
    const hits=targets.map(o=>ray.intersectObject(o,true).find(({object})=>{
        for(let p=object;p;p=p.parent)if(!p.visible)return false;
        return true;
    })?.distance??Infinity);
    if(Math.min(...hits)<Infinity)return hits[0]<hits[1]?0:1;
    const at=ray.ray.intersectPlane(ground,V());
    if(at){
        if(Math.hypot(at.x,at.z-home.z)<1.56)return 2;
        for(const [j,r] of [2.28,3.6].entries()){
            const p=targets[j].position;
            if(Math.hypot(at.x-p.x,at.z-p.z)<r)return j;
        }
        if(!fitting&&Math.abs(at.z-3.93)<.59&&Math.abs(Math.abs(at.x)-3.96)<1.67)return at.x<0?0:1;
    }
    // Keep the drone easy to pick even on a narrow display.
    if(!skipGuard && ray.ray.distanceToPoint(guard.obj.position)<.79)return 3;
    return -1;
}
const ground=new T.Plane(V(0,1,0),0);
function move(e){
    if(gesture&&gesture.id!==e.pointerId)return;
    pointer(e);
    if(gesture){
        const x=e.clientX-gesture.x,y=e.clientY-gesture.y;
        if(Math.hypot(x,y)>6)gesture.moved=true;
        if(mission&&gesture.target===6){
            gesture.pull=clamp(y/Math.max(28,canvas.clientHeight*.112),0,1);
            canvas.style.cursor='grabbing';return;
        }
        if(gesture.moved && gesture.orbit){
            yaw=clamp(gesture.yaw-x*.006,-1.02,1.02);
            pitch=clamp(gesture.pitch+y*.005,.26,.96);
            canvas.style.cursor='grabbing';return;
        }
        if(gesture.moved&&gesture.pick){
            dragPoint=ray.ray.intersectPlane(plane,V());
            dragPoint?.clamp(V(-8,2,-4.7),V(8,2.8,4.85));
        }
    }
    const chosen=pick(held);
    hover=chosen;
    canvas.style.cursor=held?'grabbing':chosen===3?'grab':chosen>=0?'pointer':'grab';
    narrate();
}
canvas.addEventListener('pointerdown',e=>{
    if(e.button!==0||gesture)return;
    canvas.focus({preventScroll:true});
    canvas.setPointerCapture(e.pointerId);pointer(e);
    const target=pick(held),pickup=target===3||(assignment===-1&&target===2);
    gesture={id:e.pointerId,x:e.clientX,y:e.clientY,yaw,pitch,target,pick:pickup,orbit:target<0&&!held,moved:false};
    if(pickup){held=true;hover=-1;}
    else hover=target;
    narrate();
});
canvas.addEventListener('pointermove',move);
canvas.addEventListener('pointerup',e=>{
    if(!gesture||gesture.id!==e.pointerId)return;
    move(e);
    const g=gesture;
    gesture=null;
    if(g.orbit&&g.moved)return;
    if(mission&&g.target===6&&g.moved){
        if(g.pull>=.65)setOrder(6);
        return;
    }
    if(g.pick&&!g.moved){held=true;hover=-1;narrate();return;}
    const i=pick(held);
    if(mission&&i>=4){
        if(g.target===i&&!held&&!g.moved)setOrder(i);
        else release();
    }else if(i===0||i===1){
        if(g.pick||g.target===i||held)setOrder(i);
    }else if(i===2 && assignment!==-1)setOrder(mission?2:-1);
    else release();
    narrate();
});
for(const type of ['lostpointercapture','pointercancel'])canvas.addEventListener(type,e=>{
    if(gesture?.id===e.pointerId){release();narrate();}
});
canvas.addEventListener('pointerleave',()=>{if(!gesture){hover=-1;narrate();}});
window.addEventListener('blur',()=>{release();narrate();});
window.addEventListener('keydown',e=>{
    if(e.metaKey||e.ctrlKey||e.altKey)return;
    const key=e.key.toLowerCase();
    if(mission&&!key.startsWith('arrow')&&key!=='home'){
        if(e.repeat||observing())return;
        if(key==='escape'&&(held||gesture)){release();narrate();return;}
        if((gesture||held)&&key==='enter')return;
        const controls=mission.phase==='chart'?{'1':4,'2':5}:
            mission.phase==='result'?{enter:6}:{'1':0,'2':1,a:4,c:5,enter:6,escape:-1};
        if(Object.hasOwn(controls,key)){
            e.preventDefault();setOrder(controls[key]);
        }
        return;
    }
    switch(key){
        case '1':setOrder(0);break;
        case '2':setOrder(1);break;
        case 'r':if(assignment!==-1)setOrder(assignment);break;
        case 'escape':if(held)release();else setOrder(-1);break;
        case ' ':if(held)release();else if(t>=maxTime&&assignment>=0)setOrder(assignment);else if(assignment>=0)paused=!paused;else held=true;break;
        case 'arrowleft':yaw=clamp(yaw-.12,-1.02,1.02);break;
        case 'arrowright':yaw=clamp(yaw+.12,-1.02,1.02);break;
        case 'arrowup':pitch=Math.min(.96,pitch+.075);break;
        case 'arrowdown':pitch=Math.max(.26,pitch-.075);break;
        case 'home':yaw=0;pitch=.47;break;
        default:return;
    }
    e.preventDefault();narrate();
});

function frame(now){
    const dt=clamp((now-lastTime)/1000,0,.06);
    lastTime=now;
    if(!paused&&!held){
        clock+=dt;
        t=Math.min(mission?.phase==='fit'?3.5:maxTime,t+dt);
    }
    camera();machinery(t);pose(dt);
    mission?.draw(clock,t,dt,hover,reduced.matches,gesture?.pull||0,held);
    for(let i=0;i<2;i++){
        if(assignment>=0&&mission?.phase!=='fit')attack(i,clock);
        else{
            const {warning,foe,burst,flash,smoke,scar,embers}=raid[i];
            warning.visible=foe.visible=burst.visible=smoke.visible=scar.visible=embers.visible=false;
            flash.intensity=0;
        }
    }
    narrate();renderer.render(stage,cam);
}
const observe=new IntersectionObserver(entries=>{
    const live=entries[0].isIntersecting;
    lastTime=performance.now();renderer.setAnimationLoop(live?frame:null);
});
// Paint the initial plan even when a parked tab defers its first animation callback.
lastTime=performance.now();
frame(lastTime);
observe.observe(canvas);
