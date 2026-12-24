import * as T from 'three';
import {V,pi,tau,box,mesh,group,cyl,rim,strut,batch,lamp,drone,ship,logger,raider,steel,graphite,amber,black,ice,honey,aqua,danger} from '../escort/models.js';
import {ingots} from './bench.js';
import {cuts,roadZ} from './quarry.js';

// Compressed exercise clock. Compare the same order with two different defense windows.
const down=2,cycle=6,ascent=2;
const ease=T.MathUtils.smoothstep,lerp=T.MathUtils.lerp;
export function contract(site,trips){
    const lift=down+cycle*trips,orbit=lift+ascent,breach=site===3?21:25;
    const lost=breach<=orbit;
    return Object.freeze({site,trips,lift,orbit,breach,lost,finish:lost?breach+1.7:orbit+.86});
}
export function progress(order,elapsed){
    const {trips,lift,orbit,breach,lost,finish}=order;
    const t=Math.min(elapsed,finish);
    const leg=Math.min(trips-1,Math.floor(Math.max(0,t-down)/cycle));
    const u=t-down-leg*cycle;
    const wreck=lost&&t>=breach,home=!lost&&t>=orbit;
    const aboard=wreck?0:2*(leg+Number(u>=5.74));
    const action=wreck?'Kestrel destroyed':home?'Safe in orbit':t>=lift?'Lifting off':t<down?'Landing':
        u>=5.74?'Load secured':u>=4.85?'Hoisting iron':u>=3.09?'Backing out':u>=1.98?'Drilling':'Entering the mine';
    return {t,leg,u,wreck,home,action,aboard};
}

function miner(scene){
    const rig=logger(scene),body=rig.obj;
    rig.arm.visible=rig.load.visible=false;
    const cutter=group(body,0,1.04,1.78);
    for(const [z,r,c] of [[.2,.42,black],[.47,.5,amber],[.63,.38,steel]])
        cyl(cutter,c,0,0,z,r,r,.32,12).rotation.x=pi/2;
    const head=group(cutter,0,0,.746);
    for(let i=0;i<6;i++){
        const r=.57-.083*i;
        cyl(head,i%2?steel:graphite,0,0,i*.194,r,r-.064,.21,10).rotation.x=pi/2;
        const tooth=group(head,0,0,i*.194);
        tooth.rotation.z=i*1.31;
        for(const s of [-1,1])box(tooth,honey,0,s*r,0,.184,.126,.148);
    }
    batch(head);
    body.scale.setScalar(.48);
    body.rotation.y=-pi/2;
    return {...rig,head};
}

function tracer(p,c,r){
    const line=cyl(p,c,0,0,0,r,r,1,6);
    return (from,to,show)=>{
        line.visible=show;
        if(!show)return;
        line.position.lerpVectors(from,to,.5);
        line.quaternion.setFromUnitVectors(V(0,1),to.clone().sub(from).normalize());
        line.scale.y=from.distanceTo(to);
    };
}
function burst(p,count){
    const pieces=Array.from({length:count},(_,j)=>box(p,[honey,danger,ice,amber][j%4],0,0,0,.077,.166,.077));
    return (at,progress,scale)=>{
        for(const [i,piece] of pieces.entries()){
            piece.visible=progress>=0&&progress<1;
            if(!piece.visible)continue;
            const a=i*2.4,k=progress*(.45+.15*(i%5));
            piece.position.copy(at).addScaledVector(V(Math.sin(a)*k,k*(2.7-2.34*progress),Math.cos(a)*k),scale);
            piece.scale.setScalar((1-progress)*Math.sqrt(scale)*1.6);
            piece.rotation.set(k*6,a,a+k*5);
        }
    };
}
function cover(scene){
    const guards=[drone(scene),drone(scene)],attackers=[raider(scene),raider(scene),raider(scene)];
    const fire=guards.map(()=>tracer(scene,aqua,.033));
    const hit=tracer(scene,danger,.105);
    const cue=group(scene,5.29,.22,roadZ),cross=group(cue,-1.02,1.89,2.64);
    const arc=mesh(cue,new T.TorusGeometry(2.81,.071,8,48,pi),aqua,0,.038,1.36);
    for(const s of [-1,1]){
        strut(cross,black,V(-.78,-s*.78),V(.78,s*.78),.159);
        strut(cross,danger,V(-.74,-s*.74,.121),V(.74,s*.74,.121),.103);
    }
    const sights=tracer(scene,danger,.048);
    return ({plan,t,breach,lost,home,wreck},target,time,reduced,preview)=>{
        const warning=plan&&preview&&lost,fireAt=breach-1.7;
        cue.visible=!!(plan&&preview);
        arc.visible=!lost;cross.visible=lost;
        cross.scale.setScalar(reduced?1:1+.045*Math.sin(time*3));
        for(const [i,enemy] of attackers.entries()){
            const close=plan?0:ease(t,breach-6,breach-.8);
            enemy.position.set(1.51+i*2.56+Math.sin(time*.79+i)*.29,2.1+.45*i+.13*Math.sin(time+i)+.7*close,-4.33-.44*i+close*2.58);
            enemy.rotation.y=.36-i*.38;
            enemy.rotation.z=.11*Math.cos(time+i);
            enemy.scale.setScalar(.72+(i===2?.46:0));
            enemy.visible=!home&&(!plan||i===2);
        }
        const bomber=attackers[2].position;
        sights(bomber,V(5.29,1.6,roadZ),!!warning);
        hit(bomber,target,!plan&&lost&&t>=breach-.29&&t<breach+.13);
        const charging=!plan&&lost&&t>fireAt&&t<breach;
        if(charging)attackers[2].scale.multiplyScalar(1+.36*ease(t,fireAt,breach));
        guards.forEach(({obj,rotors},i)=>{
            const falling=plan?0:ease(t,fireAt-.7+i*.37,fireAt+.28+i*.37);
            obj.position.set(1.25+i*2.37+.27*Math.cos(time*.65+i),
                1.55+.27*i+.13*Math.sin(time*1.8+i)-1.32*falling,-1.45-.37*i);
            obj.scale.setScalar(.55);
            obj.rotation.set(0,pi-.24+.18*Math.sin(time),falling*1.65);
            rotors.forEach(({fan})=>fan.rotation.y=time*16);
            fire[i](obj.position,attackers[i].position,!plan&&t>1.7&&!home&&!wreck&&falling===0&&
                (reduced||(t+.32*i)%1.55<.36));
        });
    };
}

export function sortie(scene,mine){
    const shipX=5.24,homeX=1.56;
    const kestrel=ship(scene),truck=miner(scene);
    const hull=kestrel.obj;
    const defend=cover(scene),sparks=burst(scene,17),explosion=burst(scene,52);
    hull.rotation.y=-1.04;
    const padShadow=hull.children.find(o=>o.geometry?.type==='CircleGeometry');
    scene.add(padShadow);
    padShadow.position.set(shipX,.17,roadZ);
    padShadow.scale.set(2.25,1.94,1);
    hull.scale.setScalar(.739);
    // Raised open rack on the near side. The hoist sets down one pair per stroke.
    const bays=Array.from({length:3},(_,i)=>{
        const rail=group(hull,2.55,2.78,1.26-i*1.24);
        box(rail,graphite,0,-.14,0,1.64,.249,1.18,.056);
        for(const s of [-1,1]){
            box(rail,steel,.01,.116,s*.525,1.67,.29,.098);
            box(rail,aqua,.85,.122,s*.525,.038,.277,.101);
        }
        batch(rail);
        return rail;
    });
    // Keep loads independent so their handoff from truck to rack is continuous.
    const loads=bays.map(()=>ingots(scene,0,0,0,.69));
    const jets=[];
    for(const s of [-1,1])for(const z of [-.9,.9]){
        const flame=cyl(hull,aqua,2.38*s,-.82,z-.17,.31,.016,1.5,9);
        jets.push(flame);
    }
    const boom=new T.PointLight(0xff7925,0,6);
    scene.add(boom);
    const wreckage=group(scene,shipX,.13,roadZ);
    for(let i=0;i<34;i++){
        const a=i*2.4,r=.32+(i%10)*.18;
        const chunk=box(wreckage,[graphite,steel,amber,black,black][i%5],
            r*Math.sin(a),.134+.16*(i%3),r*Math.cos(a),.73,.42,.54);
        chunk.rotation.set(a,a*.45,-a*.23);
    }
    batch(wreckage);
    const beacon=group(scene);
    for(const s of [-1,1]){
        box(beacon,honey,s*.45,.44,0,.072,.81,.072);
        box(beacon,ice,s*.36,.85,0,.25,.104,.09);
    }
    const path=group(scene);
    for(let i=0;i<12;i++)box(path,aqua,-i*.635,.21,1.81,.36,.049,.073);
    const hoist=group(scene,2.51,.17,roadZ-1.19);
    cyl(hoist,graphite,0,1.32,0,.13,.23,2.67,8);
    const piston=cyl(hoist,steel,0,2.59,0,.098,.098,1,10);
    cyl(hoist,amber,0,2.59,0,.16,.16,.14,10);
    const arm=group(hoist,0,2.67,0);
    box(arm,amber,0,0,1.11,.18,.23,2.62);
    const wire=tracer(scene,steel,.035);
    const tip=box(arm,black,0,-.14,2.27,.34,.23,.34);
    return function animate(state,time,reduced){
        const {plan,trips,t,u,leg,breach,lost,lift,wreck,preview}=state;
        const rising=ease(t,lift,lift+ascent);
        const fly=plan?0:1-ease(t,.31,1.97);
        const folded=plan?0:Math.max(fly,ease(t,lift-.4,lift+.68));
        const blast=V(shipX,1.97,roadZ);
        const liftHeight=lost?1.67:2.89;
        hull.position.set(shipX,.155+3.75*fly+liftHeight*rising,roadZ);
        hull.visible=!wreck;
        padShadow.visible=!wreck;
        padShadow.material.opacity=.39-.25*Math.max(fly,rising);
        kestrel.ramp.rotation.x=lerp(.179,-1.545,folded);
        jets.forEach(j=>{
            j.visible=folded>.01;
            j.scale.y=folded*(1.49+(reduced?0:.15*Math.sin(time*21)));
            j.position.y=.33-j.scale.y*.75;
        });
        const show=plan?preview:trips;
        const railX=show?cuts[show-1]:0;
        beacon.visible=path.visible=plan&&!!show;
        beacon.position.set(railX,.13,1.88);
        path.position.x=.93;path.scale.x=(.93-railX)/6.985;
        mine.veins.forEach(({node,strip},i)=>{
            const cut=plan||i>leg?0:i<leg?1:ease(u,2.13,3.08);
            node.visible=cut<1;
            node.scale.y=1-cut;
            strip.material=show&&i<show?ice:graphiteMat;
        });
        const work=cuts[leg]+1.67;
        const drive=plan?0:ease(u,0,2.1)-ease(u,3.13,4.92);
        const boarding=plan?0:Math.max(1-ease(t,1.52,2.11),ease(u,5.66,6.37)*Number(leg===trips-1));
        const x=lerp(homeX,work,drive)+boarding*1.9;
        truck.obj.position.set(x,.176+boarding*.27,roadZ);
        truck.obj.visible=boarding<.96&&!wreck;
        truck.wheels.forEach(w=>w.rotation.x=reduced?0:(homeX-x)*3.95);
        truck.head.rotation.z=reduced?0:time*(drive>.98?21:2);
        const drilling=!plan&&u>=1.99&&u<3.09;
        mine.lantern.position.set(cuts[leg]+.65,1.18,1.17);
        mine.lantern.intensity=drilling&&!reduced?8+2*Math.sin(time*21):5;
        sparks(V(cuts[leg]+.25,.62,1.09),drilling&&!reduced?((u-1.99)*3)%1:-1,1.13);
        const loan=V(x+.48,truck.obj.position.y+.892,roadZ);
        hull.updateMatrixWorld(true);
        const transfer=ease(u,4.85,5.74);
        let lineTo=null;
        bays.forEach((bay,i)=>{
            bay.visible=!!show&&i<show;
            const packet=loads[i];
            packet.visible=!plan&&!wreck&&i<trips&&(i<leg||i===leg&&u>=2.84);
            if(!packet.visible)return;
            const socket=bay.localToWorld(V(0,.304,0));
            const blend=i<leg?1:transfer;
            packet.position.lerpVectors(loan,socket,blend);
            packet.position.y+=Math.sin(blend*pi)*1.41;
            packet.rotation.y=hull.rotation.y*blend;
            if(i===leg&&u>=4.85&&u<5.74)lineTo=packet.position;
        });
        if(lineTo){
            const local=hoist.worldToLocal(lineTo.clone());
            arm.rotation.y=Math.atan2(local.x,local.z);
            arm.scale.z=Math.hypot(local.x,local.z)/2.27;
        }else{
            arm.rotation.y=-.76;arm.scale.z=.79;
        }
        arm.position.y=lineTo?Math.max(2.67,lineTo.y+.39):2.67;
        piston.scale.y=arm.position.y-2.56;
        piston.position.y=2.56+piston.scale.y*.5;
        wire(tip.getWorldPosition(V()),lineTo,!!lineTo);
        defend(state,blast,time,reduced,preview);
        wreckage.visible=wreck;
        explosion(blast,wreck&&!reduced?(t-breach)/1.65:-1,3.9);
        boom.position.copy(blast);boom.intensity=wreck&&!reduced?24*(1-ease(t,breach,breach+.9)):0;
        return {x,drive,rising,fly};
    };
}
const graphiteMat=lamp(0x435167);
