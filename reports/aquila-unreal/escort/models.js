// The drill uses independent, original miniatures. Units face local +Z.
import * as T from 'three';
import {RoundedBoxGeometry} from './RoundedBoxGeometry.js';
import {mergeGeometries} from './BufferGeometryUtils.js';

export const V=(x=0,y=0,z=0)=>new T.Vector3(x,y,z), pi=Math.PI, tau=2*pi;
export const graphite=0x263444,black=0x101b28,steel=0x607887,white=0xe2e8e4,
    amber=0xfa9825, rust=0xce5d15, blue=0x058490, tire=0x18212c;
export const lamp=c=>new T.MeshBasicMaterial({color:c});
export const aqua=lamp(0x57fff1), ice=lamp(0xe6ffff), honey=lamp(0xffcc53), danger=lamp(0xff472e);
const finishes=new Map();
function finish(c){
    if(c.isMaterial)return c;
    if(!finishes.has(c))finishes.set(c,new T.MeshStandardMaterial({
        color:c,roughness:.63,metalness:[black,graphite,steel].includes(c)?.48:.13,flatShading:false
    }));
    return finishes.get(c);
}
export function put(parent,o,x=0,y=0,z=0){
    parent.add(o);o.position.set(x,y,z);return o;
}
export const group=(p,...at)=>put(p,new T.Group(),...at);
export function mesh(p,geo,c,...at){
    const m=put(p,new T.Mesh(geo,finish(c)),...at);
    m.castShadow=!m.material.isMeshBasicMaterial;m.receiveShadow=m.castShadow;
    return m;
}
export function box(p,c,x,y,z,w,h,d,b=0){
    const shape=b?new RoundedBoxGeometry(w,h,d,1,b):new T.BoxGeometry(w,h,d);
    return mesh(p,shape,c,x,y,z);
}
export const cyl=(p,c,x,y,z,rt,rb,h,n=16)=>mesh(p,new T.CylinderGeometry(rt,rb,h,n),c,x,y,z);
export function rim(p,c,x,y,z,r,width){
    const ring=mesh(p,new T.TorusGeometry(r,width,7,44),c,x,y,z);
    ring.rotation.x=pi/2;return ring;
}
export function strut(p,c,a,b,r){
    const m=cyl(p,c,0,0,0,r,r,a.distanceTo(b),8);
    m.position.lerpVectors(a,b,.5);
    m.quaternion.setFromUnitVectors(V(0,1,0),b.clone().sub(a).normalize());
    return m;
}
// Merge only fixed geometry. Movable parts remain independent joints.
export function batch(p){
    const packs=new Map();
    p.updateWorldMatrix(true,true);
    const back=p.matrixWorld.clone().invert();
    p.traverse(o=>{
        if(!o.isMesh)return;
        if(!packs.has(o.material))packs.set(o.material,[]);
        const g=o.geometry.index?o.geometry.toNonIndexed():o.geometry.clone();
        g.applyMatrix4(new T.Matrix4().multiplyMatrices(back,o.matrixWorld));
        if(!o.material.map)g.deleteAttribute('uv');
        packs.get(o.material).push(g);
    });
    p.clear();
    for(const [m,parts] of packs){
        mesh(p,mergeGeometries(parts),m);
        parts.forEach(g=>g.dispose());
    }
    return p;
}
export function stencil(p,text,w,h,x,y,z,color='#daece9',face=false){
    const c=document.createElement('canvas');c.width=768;c.height=144;
    const ctx=c.getContext('2d');
    ctx.fillStyle=color;ctx.font='900 117px "Segoe UI", sans-serif';
    ctx.textBaseline='middle';ctx.textAlign='center';
    ctx.fillText(text,384,65,750);
    const map=new T.CanvasTexture(c);map.colorSpace=T.SRGBColorSpace;map.anisotropy=4;
    const decal=mesh(p,new T.PlaneGeometry(w,h),new T.MeshBasicMaterial({map,transparent:true,depthWrite:false}),x,y,z);
    if(!face)decal.rotation.x=-pi/2;
    return decal;
}
export function shadow(p,x,y,z,rx,rz){
    const m=mesh(p,new T.CircleGeometry(1,32),new T.MeshBasicMaterial({
        color:0x020911,transparent:true,opacity:.38,depthWrite:false
    }),x,y,z);
    m.rotation.x=-pi/2;m.scale.set(rx,rz,1);
    return m;
}
export function drone(parent){
    const obj=group(parent),body=group(obj);
    box(body,black,0,0,0,1.18,.83,1.04,.2);
    box(body,white,0,.24,-.04,1.24,.65,1.09,.19);
    box(body,blue,0,.57,-.08,.31,.05,.62,.021);
    box(body,graphite,0,-.28,-.03,.88,.43,1,.11);
    box(body,white,0,-.42,.04,.73,.18,.7,.07);
    for(const s of [-1,1]){
        box(body,graphite,.65*s,.09,-.02,.56,.28,.38,.07);
        box(body,white,.52*s,-.14,.31,.19,.58,.35,.08);
        box(body,amber,.54*s,-.15,.496,.104,.25,.064,.02);
        const rod=strut(body,graphite,V(s*.35,.44,-.28),V(s*.55,.93,-.52),.038);
        box(body,aqua,s*.55,.93,-.52,.089,.14,.089,.03);
        cyl(body,black,.31*s,-.42,.16,.12,.12,.2,9);
        cyl(body,aqua,.31*s,-.54,.16,.087,.07,.05,9);
    }
    batch(body);
    const eye=group(obj,0,.04,.48);
    for(const [r,z,c] of [[.45,0,graphite],[.39,.084,black],[.32,.135,blue],[.248,.184,aqua],[.142,.225,ice]]){
        cyl(eye,c,0,0,z,r,r,.12,24).rotation.x=pi/2;
    }
    batch(eye);
    const rotors=[];
    for(const s of [-1,1]){
        const nacelle=group(obj,s*1.035,.15,-.04),fixed=group(nacelle);
        rim(fixed,graphite,0,.02,0,.484,.126);
        rim(fixed,white,0,.102,0,.5,.089);
        rim(fixed,aqua,0,.01,0,.607,.021);
        cyl(fixed,amber,0,.055,0,.125,.14,.17,12);
        box(fixed,blue,s*.48,.11,0,.25,.19,.34,.045);
        box(fixed,ice,0,.035,.583,.247,.076,.057,.014);
        batch(fixed);
        const fan=group(nacelle);
        for(let j=0;j<6;j++){
            const blade=group(fan);
            blade.rotation.y=j*tau/6;
            box(blade,steel,.24,.03,0,.32,.045,.11).rotation.x=.34;
        }
        batch(fan);rotors.push({fan,nacelle,s});
    }
    return {obj,eye,rotors};
}
export function ship(parent){
    const obj=group(parent,3.9,0,-.8),hull=group(obj);
    shadow(obj,0,.06,0,2.8,2.25);
    box(hull,graphite,0,1.27,-.16,3.36,2.12,4.1,.29);
    box(hull,white,0,2.13,-.24,3.68,1.29,4.35,.29);
    box(hull,steel,0,2.67,-.22,2.74,.4,3.43,.14);
    box(hull,graphite,0,2.92,-.74,2.05,.55,2.08,.16);
    box(hull,black,0,2.99,-.065,2.13,.45,.87,.12);
    box(hull,blue,0,3.01,.37,1.86,.24,.052,.025);
    for(const s of [-1,1]){
        const x=s*1.54;
        box(hull,white,x,1.33,1.81,.54,1.99,.51,.1);
        box(hull,amber,x,1.32,2.085,.36,1.42,.065);
        box(hull,steel,s*2.02,1.34,-.22,1.39,.64,3.47,.12);
        box(hull,black,s*2.35,.36,-1.13,.9,.6,1.1,.09);
        box(hull,black,x,.24,1,.78,.45,1.08,.08);
        const pod=group(hull,s*2.38,1.57,-.17);
        box(pod,graphite,0,0,0,1.15,1.64,3.1,.26);
        box(pod,amber,0,.37,.02,1.22,1.18,3.03,.17);
        box(pod,black,0,.08,1.522,.88,1.05,.22,.09);
        for(let i=0;i<4;i++)box(pod,steel,0,.02+i*.16,1.654,.74,.067,.09);
        box(pod,ice,0,-.244,1.654,.68,.073,.085);
        for(const z of [-.9,.9]){
            cyl(pod,steel,0,-.87,z,.55,.45,.47);
            cyl(pod,black,0,-1.16,z,.44,.4,.28);
            rim(pod,aqua,0,-1.26,z,.395,.034);
        }
        box(pod,white,0,.96,-.07,.9,.13,1.48,.048);
        for(let j=0;j<5;j++)box(pod,graphite,0,1.04,.28-j*.19,.59,.045,.105,.02);
        box(hull,white,s*1.48,2.85,-1.91,.22,1.42,1.03,.08).rotation.x=-.35;
        box(hull,amber,s*1.48,3.4,-2.1,.25,.26,.96,.055).rotation.x=-.35;
        box(hull,amber,s*.23,2.78,1.28,.25,.04,1.22);
        box(hull,amber,s*.23,2.52,1.947,.25,.49,.046);
    }
    box(hull,black,0,1.31,1.995,2.66,1.95,.165,.085);
    box(hull,steel,0,2.26,2.065,2.72,.24,.26,.054);
    for(const s of [-1,1]){
        box(hull,honey,s*1.14,1.33,2.096,.059,1.5,.05);
        box(hull,ice,s*.73,2.175,2.21,.66,.062,.054);
        for(let j=0;j<4;j++) box(hull,graphite,s*.96,1.77-j*.345,2.11,.26,.16,.06);
    }
    batch(hull);
    stencil(obj,'K E S T R E L',2.06,.214,0,2.285,2.201,'#ffffff',true);
    const ramp=group(obj,0,.43,2.09);
    box(ramp,graphite,0,-.02,1,2.46,.17,2.14,.047);
    for(let j=0;j<7;j++)box(ramp,steel,0,.068,.14+j*.265,1.7,.037,.19);
    for(const s of [-1,1])box(ramp,amber,s*1.029,.065,1,.156,.038,2.04);
    batch(ramp);
    const stripe=group(obj,0,2.91,1.4);
    for(const s of [-1,1])box(stripe,honey,s*.17,0,0,.18,.04,.61);
    return {obj,ramp};
}
export function log(p,x,y,z,length=2.2){
    const obj=group(p,x,y,z);
    cyl(obj,0x75412c,0,0,0,.165,.177,length,10).rotation.x=pi/2;
    for(const s of [-1,1]){
        cyl(obj,0xf3bd76,0,0,s*(length/2+.005),.137,.137,.018,10).rotation.x=pi/2;
        cyl(obj,0xb17646,0,0,s*(length/2+.018),.077,.077,.016,10).rotation.x=pi/2;
    }
    return obj;
}
export function logger(parent){
    const obj=group(parent),frame=group(obj),wheels=[];
    shadow(obj,0,.033,0,1.2,1.82);
    box(frame,graphite,0,.77,0,1.88,.67,3.47,.13);
    box(frame,amber,0,1.13,0,2.05,.5,3.46,.083);
    box(frame,rust,0,1.3,-.91,1.75,.19,1.63,.066);
    box(frame,amber,0,1.79,.56,1.82,1.29,1.52,.185);
    box(frame,black,0,1.97,.6,1.86,.84,1.54,.129);
    box(frame,blue,0,2.01,1.36,1.54,.485,.062,.03);
    box(frame,amber,0,2.41,.6,2.05,.21,1.72,.08);
    box(frame,black,0,1.09,1.735,1.52,.39,.18,.055);
    for(let i=0;i<6;i++)box(frame,steel,-.335+.134*i,1.09,1.845,.055,.29,.055);
    for(const s of [-1,1]){
        box(frame,ice,.62*s,1.09,1.85,.245,.154,.092,.025);
        box(frame,steel,.69*s,1.89,1.395,.077,1.09,.082);
        box(frame,steel,s*.86,1.72,-1.56,.14,.96,.14);
        box(frame,honey,s*.83,2.57,.86,.125,.19,.14,.042);
        box(frame,black,s*1.01,.92,-.25,.24,.55,1.12);
        for(const z of [-1.12,.06,1.24]){
            const axle=group(obj,s*.99,.56,z);
            cyl(axle,tire,0,0,0,.525,.525,.58).rotation.z=pi/2;
            cyl(axle,steel,.29*s,0,0,.341,.341,.048).rotation.z=pi/2;
            cyl(axle,amber,.33*s,0,0,.262,.262,.065,9).rotation.z=pi/2;
            cyl(axle,graphite,.38*s,0,0,.135,.135,.12,6).rotation.z=pi/2;
            for(let j=0;j<12;j++){
                const angle=j*tau/12;
                box(axle,0x2b3740,0,.507*Math.cos(angle),.507*Math.sin(angle),.608,.108,.156).rotation.x=angle;
            }
            batch(axle);wheels.push(axle);
        }
    }
    const load=group(obj);
    for(const s of [-1,1])log(load,s*.22,1.56,-.955,1.55);
    batch(load);
    batch(frame);
    const arm=group(obj,0,.96,1.52);
    strut(arm,graphite,V(),V(0,.36,.85),.148);
    box(arm,amber,0,.3,.63,.45,.3,.94,.06).rotation.x=-.32;
    cyl(arm,black,0,.44,1.19,.29,.22,.3,10);
    const saw=group(arm,0,.36,1.2);
    cyl(saw,steel,0,0,0,.59,.61,.085,20);
    for(let j=0;j<14;j++){
        const a=j*tau/14;
        box(saw,white,Math.cos(a)*.61,0,Math.sin(a)*.61,.132,.088,.142).rotation.y=-a+.26;
    }
    cyl(saw,rust,0,.053,0,.15,.16,.08,8);
    batch(saw);
    return {obj,wheels,arm,saw,load};
}
export function raider(parent){
    const obj=group(parent);
    box(obj,0x91212b,0,0,0,.68,.45,.99,.15);
    for(const s of [-1,1]){
        box(obj,0xcb2635,s*.54,0,-.15,.8,.16,.66,.05).rotation.y=.52*s;
        box(obj,black,s*.84,.12,-.26,.14,.39,.75,.035).rotation.z=-.49*s;
        box(obj,danger,s*.59,0,.236,.48,.09,.17).rotation.y=.52*s;
        cyl(obj,black,s*.31,.12,-.35,.147,.165,.48,8).rotation.x=pi/2;
    }
    box(obj,danger,0,.04,.49,.48,.157,.125,.04);
    return batch(obj);
}
