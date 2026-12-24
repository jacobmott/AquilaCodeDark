import * as T from 'three';
import {V,pi,tau,box,mesh,group,batch,cyl,rim,stencil,steel,black,graphite,amber,aqua,white,honey,ice} from './models.js';

// A distant horizon beyond the open exercise deck. All lighting is local.
function sky(scene){
    const material=new T.ShaderMaterial({
        uniforms:{aspect:{value:1},sweep:{value:0}},
        depthWrite:false,depthTest:false,
        vertexShader:`varying vec2 uvSky;
        void main(){uvSky=position.xy;gl_Position=vec4(position.xy,1.,1.);}`,
        fragmentShader:`varying vec2 uvSky;
        uniform float aspect,sweep;
        float hash(vec2 p){
            vec3 a=fract(p.xyx*vec3(.1031,.11369,.13787));
            a+=dot(a,a.yzx+19.19);
            return fract((a.x+a.y)*a.z);
        }
        float grain(vec2 p){
            vec2 f=fract(p),i=floor(p);
            f=f*f*(3.-2.*f);
            return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
        }
        float clouds(vec2 p){
            float v=0.,s=.53;
            for(int i=0;i<5;i++){
                v+=s*grain(p);
                p=mat2(1.7,-1.12,1.12,1.7)*p+5.;
                s*=.5;
            }
            return v;
        }
        void main(){
            vec2 p=uvSky*vec2(aspect,1.);
            p.x+=sweep*.28;
            float f=clouds(p*vec2(1.4,2.9)+vec2(18.,11.));
            vec3 col=vec3(.012,.032,.071)+vec3(.075,.175,.26)*f*f;
            float mist=exp(-pow(abs(p.y-.52+.26*p.x-.3*f)*3.,2.));
            col+=mist*vec3(.11,.27,.3)*f;
            for(int i=0;i<2;i++){
                vec2 cell=p*(i==0?70.:155.);
                float q=hash(floor(cell));
                float dist=length(fract(cell)-.5);
                col+=vec3(.84,.95,1.)*step(.96,q)*exp(-dist*dist*(i==0?175.:82.))*q;
            }
            vec2 world=p-vec2(.58,-3.26);
            float height=length(world)-3.89;
            float day=clamp(.7-.49*p.x,.01,1.);
            vec3 glow=mix(vec3(.04,.35,.71),vec3(.21,.89,1.),day);
            if(height<0.){
                vec2 surface=vec2(p.x*3.5,13.*sqrt(-height+.001)+.6*p.x);
                float mass=clouds(surface*.6);
                float cloud=smoothstep(.49,.8,clouds(surface*2.+mass*4.));
                vec3 water=mix(vec3(.013,.11,.21),vec3(.04,.42,.53),mass);
                col=mix(water,vec3(.16,.39,.3),smoothstep(.53,.57,mass));
                col=mix(col,vec3(.8,.9,.94),cloud*.94);
                col*=day*exp(height*1.36);
            }
            col+=glow*(.51*exp(-abs(height)*10.)+.56*exp(-abs(height)*63.))*(.25+.75*day);
            vec2 sun=p-vec2(-1.05,.33);
            col+=vec3(1.,.58,.28)*(.101/max(.046,length(sun)))*smoothstep(-.4,.02,height);
            gl_FragColor=vec4(col,1.);
        }`
    });
    const skyPlane=new T.Mesh(new T.PlaneGeometry(2,2),material);
    skyPlane.frustumCulled=false;skyPlane.renderOrder=-100;
    scene.add(skyPlane);
    return material.uniforms;
}
function plate(p,c,y,h,w,d,b){
    const path=new T.Shape(),pts=[[-w+b,-d],[w-b,-d],[w,-d+b],[w,d-b],[w-b,d],[-w+b,d],[-w,d-b],[-w,-d+b]];
    pts.forEach(([x,z],i)=>i?path.lineTo(x,z):path.moveTo(x,z));
    path.closePath();
    const geo=new T.ExtrudeGeometry(path,{depth:h,bevelThickness:.04,bevelSize:.04,bevelSegments:1});
    const obj=mesh(p,geo,c,0,y-h,0);obj.rotation.x=-pi/2;
    return obj;
}
function pine(p,x,z,s){
    const trunk=group(p,x,0,z);
    cyl(trunk,0x8b5435,0,.73,0,.095,.17,1.55,7);
    for(let i=0;i<4;i++){
        const leaf=cyl(trunk,[0x16433a,0x1d6253,0x248267,0x54a271][i],
            0,1.13+i*.48,0,.028,.825-i*.126,1.45-i*.114,7);
        leaf.rotation.y=i*2;
    }
    trunk.scale.setScalar(s);
    return trunk;
}
export function deck(scene,fitting=false){
    const space=sky(scene);
    scene.add(new T.HemisphereLight(0xe7f6ff,0x8797b5,1.86));
    const key=new T.DirectionalLight(0xffe1b7,3.1);
    key.position.set(-7,14,6);scene.add(key);key.castShadow=true;
    Object.assign(key.shadow.camera,{left:-13,right:13,top:12,bottom:-12,near:1,far:37});
    key.shadow.mapSize.set(2048,2048);key.shadow.normalBias=.022;key.shadow.bias=-.0003;
    const fill=new T.DirectionalLight(0x83d8ff,2.7);
    fill.position.set(3,5,-10);scene.add(fill);
    const fixed=group(scene);
    plate(fixed,black,-.115,.82,9.05,5.75,2.55);
    plate(fixed,steel,-.11,.24,9.12,5.7,2.51);
    plate(fixed,0x344859,-.06,.28,8.95,5.54,2.43);
    plate(fixed,0x142538,-.47,.16,9.14,5.81,2.68);
    plate(fixed,0x294255,-.78,.36,8.7,5.36,2.52);
    for(let j=-6;j<7;j++){
        box(fixed,graphite,j*1.0,-.48,5.751,.9,.406,.19,.038);
        if(j%3===0)box(fixed,aqua,j,-.42,5.862,.5,.047,.032);
    }
    for(let j=0;j<6;j++){
        box(fixed,black,1.14+j*1.23,-.007,-.43,.036,.014,8.31);
        for(const z of [-4.46,3.68])box(fixed,steel,1.31+j*1.23,.016,z,.123,.028,.14);
    }
    // Kestrel's marked apron and outriggers.
    cyl(fixed,0x526577,3.93,.012,-.77,3.82,3.82,.052,32);
    for(let i=0;i<36;i++){
        const t=i*tau/36,g=group(fixed,3.93,.044,-.77);g.rotation.y=t;
        box(g,i%3?white:amber,0,0,3.52,.502,.016,i%3?.08:.24);
        if(i%3===0)box(g,honey,0,.028,3.77,.14,.04,.11);
    }
    for(const s of [-1,1]){
        box(fixed,amber,3.93+s*1.47,.059,2.46,.113,.028,1.6);
        for(let i=0;i<6;i++)box(fixed,0x4f6675,s*(2.76+i*.54),.032,4.84,.35,.05,.16);
        for(let i=0;i<5;i++)box(fixed,honey,s*(7+.42*i),.019,4.7-.421*i,.36,.04,.064).rotation.y=s*pi*.25;
        for(const z of [-2.3,0,2.3]){
            box(fixed,black,8.63*s,.01,z,.28,.085,.76);
            box(fixed,ice,8.63*s,.067,z,.11,.025,.46);
        }
    }
    const terrain=group(fixed,-4.37,0,-.45);
    cyl(terrain,0x50674b,0,-.043,0,4.29,4.34,.11,14);
    cyl(terrain,0x90785b,.51,-.023,.28,2.98,3.04,.097,10);
    for(const [x,z,s] of [[-7.7,-2.6,.87],[-6.8,-3.74,1.23],[-5.66,-4.21,.87],[-4.45,-4.58,1.12],
            [-3.48,-3.74,.73],[-2.48,-4.6,.98],[-1.43,-3.99,.68],[-7.45,-.94,.8],
            [-7.77,.7,.65],[-7.32,1.68,.53],[-6.36,3.13,.42],[-2.22,-3.1,.58],[-.71,-4.44,.51]]){
        pine(fixed,x,z,s);
    }
    let seed=267;
    const rnd=()=>((seed=Math.imul(1664525,seed)+1013904223>>>0)/4294967296);
    for(let i=0;i<96;i++){
        const t=rnd()*tau,r=3.28+rnd()*.83,x=-4.37+Math.sin(t)*r,z=-.45+Math.cos(t)*r;
        if(z>3.12||x< -8.4)continue;
        const m=mesh(fixed,new T.DodecahedronGeometry(.05+rnd()*.24),[0x648044,0x375a47,0x839684,0x51656e][i%4],x,.04,z);
        m.rotation.z=t;m.scale.y=.4+rnd();
    }
    cyl(fixed,graphite,0,.045,3.31,1.44,1.58,.19,20);
    for(let i=0;i<13;i++){
        const t=i*tau/13;
        const g=group(fixed,0,0,3.31);g.rotation.y=t;
        box(g,steel,0,.148,1.22,.4,.053,.17);
    }
    cyl(fixed,black,0,.175,3.31,1.06,1.15,.2,24);
    rim(fixed,aqua,0,.293,3.31,.97,.036);
    rim(fixed,steel,0,.303,3.31,.82,.052);
    cyl(fixed,0x185268,0,.274,3.31,.75,.78,.06,24);
    for(const s of [-1,1])box(fixed,ice,s*.185,.315,3.31,.433,.024,.096).rotation.y=-s*.55;
    batch(fixed);
    const tree=pine(scene,-5.72,-2.28,.895);
    batch(tree);
    if(!fitting){
        stencil(scene,'K E S T R E L',2.95,.72,3.96,.063,3.93,'#ffd69b');
        stencil(scene,'L O G G E R',3.25,.72,-3.93,.069,3.93,'#ffe7b2');
        stencil(scene,'G   /   0 1',2.22,.51,0,.055,5.14,'#a3fef1');
    }
    const glow=new T.PointLight(0x13edff,4.8,3);glow.position.set(0,.62,3.31);scene.add(glow);
    return {space,tree,glow};
}
