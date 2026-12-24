import * as T from 'three';
import {V,pi,tau,mesh,group,cyl,strut,stencil,rim,box,batch,lamp,steel,white,black,graphite,amber,aqua,ice,honey} from './models.js';

// Distinct coastlines, cloud layers and one or two orbital tracks.
function globe(p,index){
    const body=group(p,0,1.73,0);
    body.rotation.z=index?-.34:.28;
    const ball=new T.IcosahedronGeometry(2.04,13);
    const a=ball.attributes.position, colors=[];
    const land=index?0xd37051:0x2ab589, sea=index?0x5944a9:0x1264b9;
    for(let i=0;i<a.count;i+=3){
        const v=V().fromBufferAttribute(a,i).normalize();
        const {x,y,z}=v, m=x+index*3.7;
        const h=Math.sin(5*m+Math.sin(9*z))+Math.cos(y*7-4*x)+Math.sin(4*z+8*x)+.36*Math.cos(23*y+11*z);
        const coast=h>.42;
        const c=new T.Color(Math.abs(y)>.89?0xcaf6ff:coast?(h<.9?0xf1c789:land):sea);
        c.multiplyScalar(.9+.1*h);
        for(let j=i;j<i+3;j++)colors.push(c.r,c.g,c.b);
    }
    ball.setAttribute('color',new T.Float32BufferAttribute(colors,3));
    mesh(body,ball,new T.MeshStandardMaterial({vertexColors:true,flatShading:true,roughness:.69}));
    const clouds=group(body);
    for(let k=0;k<36;k++){
        const y=1.82*Math.sin(k*3.1), r=Math.sqrt(4.39-y*y);
        const w=k*2.4;
        const band=mesh(clouds,new T.IcosahedronGeometry(.21,0),0xeaf8ff,r*Math.sin(w),y,r*Math.cos(w));
        band.rotation.y=w;band.scale.set(1+k%4*.45,.35+k%3*.15,.46);
    }
    batch(clouds);
    return {body,clouds};
}

export function chart(scene,sites){
    const root=group(scene);
    const models=sites.map((site,i)=>{
        const g=group(root,i?4.33:-4.33,0,0);
        const {body,clouds}=globe(g,i);
        const trim=lamp(i?0xffad65:0x62fff3);
        const cradle=group(g);
        cyl(cradle,graphite,0,-.84,0,3.4,3.05,.46,48);
        cyl(cradle,black,0,-.61,0,3.31,3.31,.16,48);
        rim(cradle,trim,0,-.65,0,3.4,.04);
        rim(cradle,steel,0,-.51,0,2.26,.045);
        for(let k=0;k<24;k++){
            const p=group(cradle);p.rotation.y=k*tau/24;
            box(p,k%3===0?trim:steel,0,-.51,3.16,.18,.04,k%3===0?.3:.11);
        }
        const orbit=group(g,0,1.73,0);
        orbit.rotation.set(.12,0,i?-.33:.3);
        for(let j=0;j<=i;j++)rim(orbit,trim,0,0,0,2.63+j*.29,.028);
        const moon=group(orbit);
        mesh(moon,new T.IcosahedronGeometry(.29,1),i?0xffc977:0xdce7f8,2.63,0,0);
        const stamp=group(g,0,-.45,3.16);
        stamp.rotation.x=-.67;
        box(stamp,graphite,0,-.02,0,5.68,1.68,.21,.1);
        box(stamp,black,0,0,.1,5.43,1.5,.07,.04);
        for(const s of [-1,1])box(stamp,trim,s*2.58,0,.15,.065,1.16,.06);
        batch(cradle);
        stencil(stamp,site.star.toUpperCase()+'   /   DANGER '+(i+1),4.6,.46,0,.35,.16,i?'#ffd095':'#83fff9',true);
        stencil(stamp,site.world.toUpperCase(),3.73,.77,0,-.245,.16,'#f5ffff',true);
        return {g,body,clouds,moon,trim};
    });
    return {root,models,pose(time,hover){
        for(const [i,m] of models.entries()){
            m.body.rotation.y=.7+time*.13;m.clouds.rotation.y=time*.04;
            m.moon.rotation.y=time*.45+i*pi;
            m.g.position.y=hover===i+4?.25:0;
            m.trim.color.set(hover===i+4?0xffffff:i?0xffad65:0x62fff3);
        }
    }};
}

function moduleBody(parent,rack){
    const g=group(parent);
    box(g,graphite,0,0,0,1.93,.16,1.02,.05);
    for(const sign of [-1,1]){
        if(rack){
            box(g,amber,sign*.82,.28,0,.15,.64,1.04,.05);
            for(let k=0;k<3;k++)box(g,honey,sign*.82,.59,.33-k*.33,.17,.045,.2);
        }else{
            box(g,steel,sign*.53,.21,0,.84,.39,1.06,.1).rotation.z=-sign*.18;
            box(g,white,sign*.45,.385,0,.69,.15,.94,.052).rotation.z=-sign*.18;
            box(g,aqua,sign*.45,.287,.54,.42,.07,.07);
        }
    }
    if(rack){
        for(let k=0;k<4;k++)box(g,amber,0,.12,.38-.25*k,1.61,.08,.14,.025);
    }else{
        box(g,graphite,0,.32,0,.33,.37,1.15,.056);
        box(g,aqua,0,.526,0,.106,.035,.85);
    }
    return batch(g);
}

export function fittings(parent){
    const root=group(parent);
    const tray=group(root,4.26,0,4.53);
    // One connected cradle at Kestrel's feet. Its front lip carries both names.
    box(tray,graphite,0,.124,0,5.52,.32,1.92,.139);
    box(tray,steel,0,.276,0,5.37,.065,1.79,.03);
    box(tray,black,0,.255,.923,5.35,.42,.135,.047).rotation.x=-.37;
    stencil(tray,'OR',1.14,.31,0,.275,1.012,'#ffd881',true).rotation.x=-.37;
    const guardLabel=stencil(root,'G U A R D',2.56,.56,0,.084,5.08,'#8afff6');
    const join=lamp(0xffb936);
    for(const s of [-1,1]){
        box(tray,join,s*2.62,.354,0,.067,.052,1.48);
        box(tray,join,s*1.29,.351,-.77,2.66,.058,.07);
    }
    const stations=[-1,1].map((s,i)=>{
        const pos=V(tray.position.x+s*1.37,.85,4.49);
        const base=group(tray,s*1.37,0,-.04);
        const lit=lamp(0xffcf67);
        cyl(base,black,0,.33,0,1.15,1.23,.115,24).scale.z=.57;
        rim(base,lit,0,.41,0,1.12,.034).scale.y=.54;
        batch(base);
        stencil(base,i?'CARGO RACK':'ARMOR',i?1.94:1.47,.37,0,.286,1.066,'#ffffff',true).rotation.x=-.37;
        const fitted=stencil(base,'FITTED',1.65,.61,0,.407,0,'#82fff6');
        const obj=moduleBody(root,i===1);obj.position.copy(pos);
        return {pos,obj,base,lit,fitted,amount:0,extension:0};
    });
    // A dedicated interlock on the port side. The guard dock never becomes a launch control.
    const stand=group(root,-3.94,0,4.52);
    const signal=lamp(0x506276);
    const plinth=group(stand);
    box(plinth,graphite,0,.14,0,3.5,.32,1.96,.14);
    box(plinth,steel,0,.28,0,3.29,.12,1.76,.056);
    box(plinth,black,0,.34,-.16,2.46,.09,1.18,.044);
    box(plinth,black,0,.28,.865,3.32,.51,.18,.064).rotation.x=-.58;
    for(const s of [-1,1]){
        box(plinth,signal,s*1.52,.36,-.08,.078,.066,1.22);
        for(let j=0;j<4;j++)box(plinth,signal,s*1.302,.362,.327-j*.26,.226,.045,.102).rotation.y=-s*.47;
    }
    batch(plinth);
    const lever=group(stand,0,.46,.055);
    const yoke=group(lever,0,.256,0);
    for(const s of [-1,1]){
        box(lever,graphite,s*.73,.114,0,.33,.53,1.07,.11);
        cyl(lever,steel,s*.91,.256,0,.21,.21,.15,12).rotation.z=pi/2;
        strut(yoke,white,V(s*.48,0,0),V(s*.48,.604,0),.105);
    }
    cyl(yoke,amber,0,.604,0,.168,.168,1.56,16).rotation.z=pi/2;
    for(const s of [-1,1])cyl(yoke,ice,s*.72,.604,0,.186,.186,.11,16).rotation.z=pi/2;
    batch(yoke);
    const label=(name,color)=>stencil(stand,name,2.86,.468,0,.354,.969,color,true);
    const launch=label('L A U N C H','#ffe186'),again=label('R E F I T','#a3fef1');
    const locked=label('L O C K E D','#a6bfd0');
    for(const plate of [launch,again,locked])plate.rotation.x=-.58;
    const back=group(root,-7.26,1.21,2.66);
    cyl(back,black,0,-1.08,0,.85,.95,.21,20);
    stencil(back,'C H A R T',1.9,.47,0,-1.12,1.01,'#b8fbff');
    const mini=globe(back,0);
    mini.body.position.y=0;mini.body.scale.setScalar(.32);
    rim(back,aqua,0,0,0,.87,.028).rotation.x+=.35;
    return {root,tray,join,guardLabel,stations,stand,signal,lever,yoke,locked,launch,again,back};
}
