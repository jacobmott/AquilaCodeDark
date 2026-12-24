import * as T from 'three';
import {V,group,batch,box,lamp,graphite,steel,amber} from './models.js';

// A local emissive finish avoids lighting up other objects made from the same metal.
export function highlightHull(root){
    const skins=new Map();
    root.traverse(o=>{
        if(!o.isMesh||!o.material.isMeshStandardMaterial)return;
        const src=o.material;
        if(!skins.has(src))skins.set(src,src.clone());
        o.material=skins.get(src);
    });
    return (strength,light)=>{
        for(const m of skins.values()){
            m.emissive.setHex(light);
            m.emissiveIntensity=strength;
        }
    };
}

// Short chevrons rise between real objects. Depth testing lets them pass behind equipment.
export function guidePath(parent,color,camera){
    const count=10;
    const arrow=new T.Shape();
    arrow.moveTo(0,.132);arrow.lineTo(-.111,-.076);arrow.lineTo(0,-.027);
    arrow.lineTo(.111,-.076);arrow.closePath();
    const geo=new T.ShapeGeometry(arrow);
    const line=new T.InstancedMesh(geo,lamp(color),count);
    const edge=new T.InstancedMesh(geo,lamp(0x082333),count);
    parent.add(line,edge);
    line.frustumCulled=edge.frustumCulled=false;
    const arc=new T.QuadraticBezierCurve3(),piece=new T.Object3D();
    const x=V(),y=V(),z=V(),axes=new T.Matrix4();
    return (show,time,from,to,offset,weight=1)=>{
        line.visible=edge.visible=!!show;
        if(!show)return;
        arc.v0.copy(from);arc.v2.copy(to);
        arc.v1.lerpVectors(from,to,.5).add(offset);
        const n=line.count=edge.count=Math.min(count,Math.max(3,Math.floor(from.distanceTo(to)*2.19)));
        for(let j=0;j<n;j++){
            const u=.035+.93*(j+(time*2.7+.5)%1)/n;
            arc.getPoint(u,piece.position);
            // Follow the curve in the current view, even when a path runs toward the camera.
            z.subVectors(camera.position,piece.position).normalize();
            x.crossVectors(arc.getTangent(u),z).normalize();
            y.crossVectors(z,x);
            piece.quaternion.setFromRotationMatrix(axes.makeBasis(x,y,z));
            piece.scale.setScalar(weight*(.68+.56*Math.sin(u*Math.PI)));
            piece.updateMatrix();line.setMatrixAt(j,piece.matrix);
            piece.position.addScaledVector(z,-.02);
            piece.scale.multiplyScalar(1.41);
            piece.updateMatrix();edge.setMatrixAt(j,piece.matrix);
        }
        line.instanceMatrix.needsUpdate=edge.instanceMatrix.needsUpdate=true;
    };
}

export function guardBeacons(parent,drone,rig,ship,camera){
    const tint=[highlightHull(rig),highlightHull(ship)];
    const routes=[guidePath(parent,0x69fff2,camera),guidePath(parent,0x69fff2,camera)];
    const lift=V(0,1.83,0),start=V(),end=V();
    const points=[V(.1,2.68,.54),V(-1.02,2.71,1.68)];
    return (time,guardFocus,gearFocus,hover)=>{
        for(const [i,o] of [rig,ship].entries()){
            const selected=hover===i;
            const level=guardFocus?(selected?.46:.195):gearFocus?(i?.30:0):selected?.185:0;
            tint[i](level,gearFocus?0xffb02d:0x2beedf);
            start.copy(drone.position);
            start.x+=Math.sign(o.position.x-start.x)*.6;start.y+=.44;
            end.copy(points[i]).applyQuaternion(o.quaternion).add(o.position);
            const draw=guardFocus&&start.distanceTo(end)>.92;
            routes[i](draw,time,start,end,lift,selected?1.35:1);
        }
    };
}

// The two fittings land in the same socket, just above the bridge.
export const mountOffset=V(0,3.29,-.66);
export function roofSocket(parent){
    const root=group(parent);
    const rails=group(root),lit=lamp(0xffbf43),jaws=[];
    box(rails,graphite,0,-.063,0,2.16,.108,1.29,.05);
    for(let i=-2;i<=2;i++)box(rails,steel,i*.31,-.009,0,.16,.035,.91);
    batch(rails);
    for(const s of [-1,1]){
        const jaw=group(root);
        for(const z of [-1,1]){
            box(jaw,amber,0,.064,z*.52,.19,.28,.33,.035);
            box(jaw,lit,0,.222,z*.52,.21,.053,.365,.016);
            box(jaw,lit,-s*.19,.218,z*.672,.55,.062,.089,.016);
        }
        batch(jaw);jaws.push({s,jaw});
    }
    const glow=new T.PointLight(0xffbb41,0,3.9);
    glow.position.y=.8;root.add(glow);
    return {root,pose(ship,time,focus,open){
        root.quaternion.copy(ship.quaternion);
        root.position.copy(mountOffset).applyQuaternion(ship.quaternion).add(ship.position);
        const pulse=.5+.5*Math.cos(time*3.72);
        jaws.forEach(({s,jaw})=>{
            jaw.position.x=s*(1.057+(open?.18:0)+(focus?.112*pulse:0));
            jaw.position.y=focus?.16+.10*pulse:0;
        });
        lit.color.setHex(focus?0xffffd1:open?0xffbe37:0x81ffee);
        glow.intensity=focus?5+2.5*pulse:open?1.3:0;
    }};
}
