// Cutaway model on the AI core's planning deck. The camera sees the open side of the tunnel.
import * as T from 'three';
import {V,pi,tau,box,group,mesh,cyl,rim,strut,batch,stencil,steel,black,graphite,amber,aqua,honey,ice} from '../escort/models.js';

export function lighting(scene){
    const shader=new T.ShaderMaterial({
        depthWrite:false,depthTest:false,
        uniforms:{aspect:{value:1},yaw:{value:0},cold:{value:0}},
        vertexShader:`varying vec2 p;
        void main(){p=position.xy;gl_Position=vec4(p,1.,1.);}`,
        fragmentShader:`varying vec2 p;
        uniform float aspect,yaw,cold;
        float hash(vec2 q){vec3 a=fract(q.xyx*.1031);a+=dot(a,a.yzx+19.19);return fract((a.x+a.y)*a.z);}
        float noise(vec2 q){
            vec2 i=floor(q),f=fract(q); f=f*f*(3.-2.*f);
            return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
        }
        float haze(vec2 q){
            float v=0.,w=.5;
            for(int i=0;i<5;i++){v+=w*noise(q);q=mat2(1.77,1.1,-1.1,1.77)*q;w*=.51;}
            return v;
        }
        void main(){
            vec2 q=p*vec2(aspect,1.)+vec2(yaw*.27,0);
            float dust=haze(vec2(q.x*1.5,q.y*3.-q.x)+12.);
            vec3 zenith=mix(vec3(.31,.23,.54),vec3(.04,.42,.49),cold);
            vec3 sky=vec3(.014,.036,.085)+zenith*pow(dust,3.);
            for(int i=0;i<2;i++){
                vec2 cell=q*(i==0?77.:172.);
                float k=hash(floor(cell));
                vec2 f=fract(cell)-.5;
                sky+=vec3(.8,.91,1.)*step(.955,k)*k*exp(-dot(f,f)*190.);
            }
            vec2 v=q-vec2(.9,-3.6);
            float h=length(v)-4.24;
            vec3 sun=mix(vec3(1.,.53,.27),vec3(.28,.95,1.),cold);
            vec3 air=mix(vec3(.28,.42,.98),vec3(.1,.55,.88),cold);
            float dawn=exp(-1.4*abs(q.x-.86));
            vec3 edge=mix(air,sun,dawn);
            if(h<0.){
                vec2 s=vec2(q.x*2.,sqrt(-h+.002)*15.+q.x*.6);
                float land=haze(s);
                float clouds=smoothstep(.4,.81,haze(s*1.9+land*3.));
                sky=(vec3(.025,.085,.2)+air*land*.31+edge*clouds*.51)*exp(h*2.7);
                sky+=edge*exp(h*12.)*.55;
            }
            sky+=edge*(.26*exp(-abs(h)*7.)+.56*exp(-abs(h)*84.));
            sky+=sun*(.58*exp(-length(q-vec2(.86,.64))*6.));
            gl_FragColor=vec4(sky,1.);
        }`
    });
    const sky=new T.Mesh(new T.PlaneGeometry(2,2),shader);
    sky.frustumCulled=false;sky.renderOrder=-100;
    scene.add(sky,new T.HemisphereLight(0xd9efff,0x8a94ac,1.69));
    const sun=new T.DirectionalLight(0xffd89e,3.1);
    sun.position.set(7,13,7);scene.add(sun);sun.castShadow=true;
    Object.assign(sun.shadow.camera,{left:-13,right:13,top:12,bottom:-12,near:1,far:40});
    sun.shadow.mapSize.set(1536,1536);sun.shadow.normalBias=.025;sun.shadow.bias=-.00025;
    const rimLight=new T.DirectionalLight(0x75ceff,3.1);
    rimLight.position.set(-4,5,-9);scene.add(rimLight);
    return shader.uniforms;
}

export const cuts=[-4.12,-5.17,-6.22], roadZ=.51;
export function mine(scene){
    const terrain=group(scene),fixed=group(terrain);
    let seed=328;
    const rnd=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
    const stone=[0x374761,0x46516a,0x544c61,0x30435b,0x596982].map(color=>new T.MeshStandardMaterial({color,flatShading:true}));
    const tip=new T.MeshStandardMaterial({flatShading:true});
    const earth=new T.MeshStandardMaterial({flatShading:true});
    function stoneSpire(x,y,z,r,height,cap=false){
        const rock=group(fixed,x,y,z);
        rock.rotation.y=rnd()*pi;rock.rotation.z=(rnd()-.53)*.38;
        const top=.36+rnd()*.37;
        const n=5+Math.floor(rnd()*3);
        const tone=Math.floor(rnd()*5);
        // Crooked facets and broken strata leave the opening distinct from the natural ridge.
        const slope=Math.sin(3*x+z)*.22;
        const ledge=(a,b,lo,hi,c)=>{
            const slab=cyl(rock,c,0,(hi+lo)*.5,0,b,a,hi-lo,n);
            const pos=slab.geometry.attributes.position;
            for(let i=0;i<pos.count;i++){
                const y=pos.getY(i),dx=pos.getX(i),dz=pos.getZ(i);
                pos.setY(i,y+slope*dx+.12*dz);
                pos.setX(i,dx+.13*(y+(hi+lo)*.5)*Math.cos(x*z));
            }
        };
        if(height>1.7){
            const split=height*(.47+.20*Math.cos(x+z));
            const lip=r*(1-(1-top)*split/height);
            ledge(r,lip,0,split,stone[tone]);
            ledge(lip,lip*.97,split,split+.057,stone[(tone+2)%5]);
            ledge(lip*.983,r*top,split+.057,height,stone[(tone+1)%5]);
        }else ledge(r,r*top,0,height,stone[tone]);
        ledge(r*top*1.025,r*top*.37,height,height+.107+height*.095,cap?tip:earth);
    }
    for(const [y,r,c,h] of [[-1.31,8.43,black,.34],[-1.1,8.77,aqua,.06],[-.79,9.04,graphite,.55],[-.4,9.21,steel,.18],[-.21,9.14,earth,.38]]){
        cyl(fixed,c,0,y,-.36,r,r-.19,h,32).scale.z=.61;
    }
    // The exposed side is low. None of the tall columns stand in front of the moving bit.
    for(const [x,z,r,h] of [[-6.8,-1.46,2,4.8],[-5,-2.41,1.94,6.48],[-3.61,-2.49,1.74,5.4],
        [-1.92,-2.4,1.43,3.65],[-.47,-3.31,1.08,2.07],[-7.63,.16,1.12,3.3],[-6.98,1.09,.68,2.05]]){
        stoneSpire(x,-.25,z,r,h,true);
        for(let j=0;j<6;j++)stoneSpire(x+(rnd()-.5)*r*1.45,0,z+(rnd()-.4)*r,.43+rnd()*.55,h*(.4+.55*rnd()),j%2===0);
    }
    for(let j=0;j<134;j++){
        const angle=rnd()*tau,x=Math.sin(angle)*8.43,z=Math.cos(angle)*4.94-.35;
        if(Math.abs(z-roadZ)<1.32||z>2.24&&Math.abs(x)<6.76)continue;
        stoneSpire(x,-.5,z,.2+rnd()*.53,.41+rnd()*(z< -2?1.48:.6));
    }
    // Blast gallery, steel ribs and parallel haul rails lead back to the ramp.
    box(fixed,black,-4.92,.91,-.64,4.6,1.9,.23);
    box(fixed,graphite,-2.35,.024,roadZ,9.57,.11,1.98);
    for(let j=0;j<28;j++){
        const x=-6.94+j*.34;
        box(fixed,j%4?steel:0x86909b,x,.083,roadZ,.25,.05,1.79);
    }
    for(const s of [-1,1]){
        box(fixed,black,-2.25,.124,roadZ+s*.62,9.8,.083,.19);
        box(fixed,0xc7d6db,-2.25,.174,roadZ+s*.62,9.8,.028,.096);
        for(let j=0;j<7;j++)box(fixed,honey,-2.96+.83*j,.121,roadZ+s*.93,.39,.065,.067);
    }
    for(const x of [-6.4,-5.25,-4.1,-2.89]){
        const post=x===-2.89;
        box(fixed,steel,x,1.27,-.53,.21,2.54,.25);
        box(fixed,graphite,x,2.44,.32,.31,.28,1.98);
        box(fixed,honey,x,2.29,.38,.126,.059,1.51);
        if(post){
            // The front side of this model is cut away, including the nearest upright.
            const z=roadZ-1.21;
            box(fixed,black,x,.83,z,.44,1.68,.31);
            box(fixed,amber,x,.89,z,.48,1.41,.34);
            box(fixed,ice,x,1.03,z+.18,.11,.79,.034);
            strut(fixed,amber,V(x,1.52,z),V(x,2.49,roadZ-.63),.219);
            box(fixed,amber,x,2.53,.56,.48,.36,1.92);
        }
    }
    // A cutaway lintel, leaving side windows between the ribs.
    box(fixed,graphite,-4.88,2.62,.35,4.45,.22,2.3);
    box(fixed,amber,-4.88,2.74,1.49,4.49,.22,.17);
    for(let j=0;j<12;j++)box(fixed,black,-6.91+j*.364,2.74,1.588,.163,.212,.02).rotation.z=.52;
    for(let j=0;j<20;j++)stoneSpire(-6.61+3.3*rnd(),2.75,rnd()*.85,.3+rnd()*.5,.35+1.65*rnd(),j%4===0);
    for(let j=0;j<145;j++){
        const x=-7.68+rnd()*14.94,z=1.95+rnd()*1.84;
        if(x>2||x< -6.65||Math.abs(x)>5.54&&z>2.8)continue;
        const m=mesh(fixed,new T.DodecahedronGeometry(.047+rnd()*.15),j%4?stone[j%5]:0xa87753,x,.045,z);
        m.rotation.x=x;m.scale.y=.25+rnd()*.62;
    }
    const veins=cuts.map((x,i)=>{
        const node=group(terrain,x,0,roadZ);
        for(let j=0;j<24;j++){
            const size=rnd()*.21+.118;
            const crystal=mesh(node,new T.DodecahedronGeometry(size),[0xc75a2a,0xe58d58,0x82331a,honey,0xa04b2e][j%5],
                (rnd()-.5)*.58,size+.32,(rnd()-.5)*1.3);
            crystal.scale.y=.8+rnd()*2.67;crystal.rotation.z=(rnd()-.5)*1.3;
        }
        batch(node);
        const strip=box(terrain,honey,x,.14,1.57,.89,.07,.19);
        return {node,strip};
    });
    // Landing ring, approach lights, small defensive works on the far side.
    cyl(fixed,black,5.25,.017,roadZ,3.31,3.37,.13,32);
    cyl(fixed,steel,5.25,.1,roadZ,3.01,3.08,.103,32);
    rim(fixed,ice,5.25,.148,roadZ,2.88,.04);
    for(let j=0;j<24;j++){
        const peg=group(fixed,5.25,.14,roadZ);peg.rotation.y=j*pi/12;
        box(peg,j%3?graphite:aqua,0,0,3.14,.48,.05,.14);
    }
    for(let j=0;j<3;j++){
        const x=1.15+j*1.64;
        box(fixed,graphite,x,.3,-2.72,1.54,.69,.45,.09);
        box(fixed,steel,x,.7,-2.72,1.47,.16,.54);
        box(fixed,amber,x,.36,-2.45,.2,.54,.1);
    }
    batch(fixed);
    stencil(terrain,'X A N E N',3.21,.41,-4.89,2.37,1.617,'#ffe7bb',true);
    const lantern=new T.PointLight(0xff8325,5,4);
    terrain.add(lantern);
    function site(danger){
        tip.color.setHex(danger===3?0xde8b60:0xc8edfc);
        earth.color.setHex(danger===3?0x876059:0x5c8088);
    }
    return {terrain,veins,lantern,site};
}
