import * as T from 'three';
import {pi,tau,box,group,mesh,cyl,rim,batch,lamp,black,steel,graphite,amber,white,honey,aqua} from '../escort/models.js';

const copper=0xdb7544;
export function ingots(p,x,y,z,s=1){
    const pair=group(p,x,y,z);
    for(const side of [-1,1]){
        const bar=group(pair,0,0,side*.243);
        box(bar,copper,0,0,0,1.38,.418,.46,.065);
        box(bar,0xffb980,0,.193,0,1.19,.044,.358,.018);
        for(const a of [-1,1]){
            box(bar,graphite,a*.39,0,0,.147,.443,.477,.03);
            box(bar,steel,a*.39,.228,0,.14,.04,.41);
        }
        box(bar,honey,0,0,.236,.31,.112,.024);
    }
    batch(pair);
    pair.scale.setScalar(s);
    return pair;
}
// Stencilled directly onto the sloping front of each housing.
function legend(parent,w,lines){
    const socket=group(parent,0,-.18,1.854);
    socket.rotation.x=-.51;
    box(socket,steel,0,0,0,w,.995,.23,.08);
    box(socket,black,0,0,.095,w-.09,.9,.11,.035);
    const paper=document.createElement('canvas');
    paper.width=Math.round(230*w);paper.height=207;
    const ink=paper.getContext('2d'),map=new T.CanvasTexture(paper);
    map.colorSpace=T.SRGBColorSpace;map.anisotropy=4;
    mesh(socket,new T.PlaneGeometry(w-.09,.9),new T.MeshBasicMaterial({map}),0,0,.157);
    let last='';
    return index=>{
        if(index===last)return;
        last=index;
        const [large,small]=lines[index],cx=paper.width/2;
        ink.fillStyle='#091423';ink.fillRect(0,0,paper.width,paper.height);
        ink.textBaseline='middle';ink.textAlign='center';
        ink.fillStyle='#f4fbff';ink.font='800 104px Segoe UI, sans-serif';
        ink.fillText(large,cx,61,paper.width-30);
        ink.fillStyle='#ffd292';ink.font='700 76px Segoe UI, sans-serif';
        ink.fillText(small,cx,158,paper.width-28);
        map.needsUpdate=true;
    };
}
function globe(parent,cold){
    const world=group(parent);
    mesh(world,new T.IcosahedronGeometry(.887,3),
        new T.MeshStandardMaterial({color:cold?0x257cbc:0xb53c26,flatShading:true}));
    for(let i=0;i<54;i++){
        let a=i*2.39996,b=Math.acos(2*(i+.5)/54-1);
        const scale=.093+.182*(.5+.5*Math.cos(i*2.72));
        const land=mesh(world,new T.DodecahedronGeometry(scale),cold?0x8cdada:0xfc9853,
            .733*Math.sin(b)*Math.cos(a),.72*Math.cos(b),.733*Math.sin(b)*Math.sin(a));
        land.rotation.set(a,b,i);land.scale.y=1.3;
    }
    batch(world);
    for(const s of cold?[0]:[-1,0,1]){
        const orbit=rim(world,cold?aqua:honey,0,.13*s,0,1.19,.023);
        orbit.rotation.x=pi*.47;orbit.rotation.z=.33;
    }
    return world;
}
export function bench(scene){
    const rack=group(scene,0,0,4.32);
    const targets=[],lamps={},label={},keys=['lever',2,3,'planet'];
    const bases=keys.map((key,i)=>{
        const base=group(rack,(i-1.5)*3.97,.005,Math.abs(i-1.5)*-.33);
        base.rotation.y=(1.5-i)*.084;
        const fixed=group(base);
        cyl(fixed,black,0,-.54,0,1.64,1.37,.74,12);
        cyl(fixed,steel,0,-.146,0,1.6,1.67,.21,12);
        cyl(fixed,graphite,0,-.018,0,1.52,1.57,.18,24);
        const light=lamp(0x56f3ef);
        lamps[key]=light;
        rim(fixed,light,0,.093,0,1.43,.033);
        for(let j=0;j<14;j++){
            const g=group(fixed);g.rotation.y=j*tau/14;
            box(g,j%2?black:steel,0,.08,1.283,.15,.044,.18);
        }
        batch(fixed);
        const hit=box(base,new T.MeshBasicMaterial({visible:false}),0,.65,.46,3.39,2.82,3.62);
        hit.userData.key=key;targets.push(hit);
        return base;
    });
    const station=bases[0],dial=bases[3];
    label.lever=legend(station,2.89,[['LOCKED','PICK A LOAD'],['LAUNCH','LOCK PLAN'],['RESET','PLAN AGAIN']]);
    label.planet=legend(dial,3.17,[['DANGER 1','SWAP MINE'],['DANGER 3','SWAP MINE']]);
    const worlds=[globe(dial,true),globe(dial,false)];
    const lever=group(station,0,.46,.06);
    for(const s of [-1,1]){
        cyl(station,steel,s*.81,.41,.058,.393,.393,.36).rotation.z=pi/2;
        box(lever,black,s*.58,.61,0,.23,1.37,.29,.055);
        box(lever,white,s*.58,.62,.145,.109,.88,.033);
        cyl(lever,graphite,s*1.04,1.29,0,.276,.276,.21).rotation.z=pi/2;
    }
    const grip=box(lever,amber,0,1.29,0,1.991,.45,.48,.13);
    grip.material=grip.material.clone();
    box(lever,lamps.lever,0,1.31,.241,1.61,.127,.052);
    const samples=[2,3].map((n,i)=>{
        const base=bases[i+1],stack=group(base);
        for(let j=0;j<n;j++)ingots(stack,0,.273+j*.486,0,1.055);
        for(const s of [-1,1]){
            box(stack,steel,s*.85,.554,0,.126,1.132,.97,.044);
            box(stack,lamps[n],s*.85,1.139,0,.125,.08,.95);
        }
        label[n]=legend(base,3.33,[[i?'DEEP CUT':'EARLY LIFT',i?'3 TRIPS   /   6 IRON':'2 TRIPS   /   4 IRON'],
            [i?'DEEP CUT':'EARLY LIFT',i?'SET   /   6 IRON':'SET   /   4 IRON']]);
        return stack;
    });
    const claws=group(rack,0,0,-.18);
    for(const s of [-1,1]){
        const jaw=group(claws,1.07*s,0,0);
        box(jaw,amber,0,1.07,0,.18,2.17,.74,.05);
        box(jaw,amber,-s*.14,2.15,0,.47,.18,.74,.047);
        box(jaw,aqua,0,1.16,.375,.09,1.38,.03);
    }
    batch(claws);
    let lastSet=0,slide=0;
    function update({trips,site,hover,phase,time,dt,reduced,fold}){
        const ready=phase==='plan',result=phase==='result';
        rack.position.y=-fold*4.1;
        rack.visible=fold<.965;
        if(!rack.visible)return;
        const smooth=reduced?1:1-Math.exp(-12*dt);
        for(const key of keys){
            const active=ready&&(key===trips||key===hover)||result&&key==='lever';
            const disabled=!ready&&key!=='lever'||key==='lever'&&!trips;
            lamps[key].color.setHex(disabled?0x607180:active?0x78fff0:key==='planet'?0xaeccff:0xffc064);
        }
        label.lever(result?2:trips?1:0);
        label.planet(site===3?1:0);
        lever.rotation.x+=((trips&&ready||result?-.21:1.31)-lever.rotation.x)*smooth;
        grip.material.color.setHex(trips||result?0xff991d:0x627484);
        worlds.forEach((w,i)=>{
            w.visible=(i?3:1)===site;w.rotation.y=reduced?0:time*.32;
            w.position.y=1.08+(hover==='planet'?.28:0);
        });
        samples.forEach((stack,i)=>{
            const chosen=trips===i+2;
            label[i+2](chosen?1:0);
            stack.position.y+=((chosen?.482:hover===i+2?.31:.155)-stack.position.y)*smooth;
            stack.rotation.y=(!chosen&&!reduced)?.14*Math.sin(time*1.15+i):0;
        });
        claws.visible=!!trips;
        if(trips){
            const target=bases[trips-1].position.x;
            if(!lastSet)claws.position.x=target;
            if(lastSet!==trips)slide=1;
            slide*=1-smooth;
            claws.position.x+=(target-claws.position.x)*smooth;
            claws.position.y=-slide*2.37;
        }
        lastSet=trips;
    }
    return {update,targets};
}
