import * as T from 'three';
import {V,pi,tau,group,mesh,box,cyl,lamp,rim,batch,graphite,steel,black,white,amber,ice,honey,aqua} from './models.js';

const smooth=T.MathUtils.smoothstep;

// The roof cartridges drive opposite changes to the silhouette. All equipment rides the airframe.
export function airframe(ship){
    const seam=lamp(0x69eeff),edge=lamp(0xffb234);
    const armor=group(ship),rack=group(ship,0,3.29,-.66);
    const shoulders=[],bays=[];
    const lockLight=new T.PointLight(0x5bdeff,0,4.64);
    lockLight.position.set(0,3.81,.8);ship.add(lockLight);
    for(const s of [-1,1]){
        const plate=group(armor);
        const navy=0x204477,blue=0x4679ad;
        box(plate,graphite,0,2.7,-.14,1.89,.33,3.76,.16);
        box(plate,navy,s*.82,1.77,-.1,.42,1.98,3.69,.15);
        for(const z of [-1.39,-.15,1.09]){
            box(plate,blue,0,2.88,z,1.89,.47,1.21,.16);
            box(plate,navy,s*.84,2.43,z,.47,1.07,1.16,.132);
            box(plate,seam,s*.57,3.12,z,.088,.031,.81);
            for(const x of [-.51,.25])cyl(plate,steel,x*s,3.12,z,.082,.082,.047,6);
        }
        box(plate,black,0,1.89,1.765,1.87,2.02,.34,.14);
        for(const j of [0,1,2]){
            const y=1.3+j*.584;
            box(plate,j===2?blue:navy,0,y,1.952,1.84,.645,.32,.12).rotation.x=-.16;
            for(const side of [-1,1]){
                box(plate,j===2?white:seam,side*.311,y,2.14,.66,.096,.06).rotation.z=side*.34;
                cyl(plate,steel,side*.751,y,2.131,.067,.067,.044,6).rotation.x=pi/2;
            }
        }
        shoulders.push({s,plate:batch(plate)});

        // One opening to either side of the cartridge, with a visible floor for each extra log.
        const bay=group(rack);
        box(bay,graphite,0,-.055,0,1.95,.24,1.49,.073);
        for(const z of [-.7,.7]){
            box(bay,amber,0,.052,z,2.02,.24,.122,.039);
            box(bay,edge,0,.048,z*1.099,1.48,.056,.032);
            box(bay,amber,s*.928,.55,z,.176,1.24,.212,.052);
            box(bay,graphite,s*.928,1.09,z,.205,.24,.244,.052);
            box(bay,honey,s*.928,1.22,z,.186,.07,.202);
            box(bay,steel,s*.687,.332,z,.124,.739,.115,.032).rotation.z=-s*.69;
        }
        for(let k=0;k<5;k++)box(bay,steel,0,.083,.44-.22*k,1.72,.069,.112,.023);
        box(bay,amber,s*.928,1.008,0,.14,.158,1.49,.047);
        box(bay,amber,s*.928,.491,0,.14,.134,1.49,.041);
        bays.push({s,bay:batch(bay)});
    }
    return (plates,space,quiet)=>{
        armor.visible=plates>0;rack.visible=space>0;
        const progress=plates||space;
        lockLight.color.setHex(plates?0x5bdeff:0xffb427);
        lockLight.intensity=quiet?0:10*Math.sin(pi*smooth(progress,.56,1));
        if(armor.visible){
            const u=smooth(plates,0,.83);
            seam.color.setHex(0x55e8ff).lerp(ice.color,quiet?0:Math.sin(pi*plates));
            for(const {s,plate} of shoulders){
                plate.position.set(s*(.66+1.78*u),.16*(1-u),0);
                plate.scale.set(.23+.77*u,.43+.57*u,.42+.58*u);
                plate.rotation.z=-s*.23*Math.sin(pi*u);
                plate.position.y+=2.3*(1-u)-.075*Math.sin(pi*smooth(plates,.83,1));
            }
        }
        if(rack.visible){
            const u=smooth(space,0,.85);
            edge.color.setHex(0xffad20).lerp(ice.color,quiet?0:Math.sin(pi*space));
            for(const {s,bay} of bays){
                bay.position.x=s*(.83+1.06*u);
                bay.scale.set(Math.max(.001,u),.27+.73*smooth(space,.39,1),1);
            }
        }
    };
}

// A brief dry run. No encounter state, damage or resource changes.
export function guardDrill(scene,body,camera){
    const mark=group(scene),reticle=group(mark),orange=lamp(0xff813c);
    const target=mesh(mark,new T.OctahedronGeometry(.273),honey);
    rim(reticle,orange,0,0,0,.54,.039).rotation.x=0;
    for(let j=0;j<4;j++){
        const spoke=group(reticle);spoke.rotation.z=j*pi/2;
        box(spoke,ice,0,.572,0,.067,.285,.081);
    }
    batch(reticle);
    const blast=group(scene);
    for(let k=0;k<12;k++){
        const spoke=group(blast);spoke.rotation.z=k*tau/12;
        box(spoke,k%2?aqua:honey,0,.78,0,.061,.3,.058);
    }
    batch(blast);
    const guns=[-1,1].map(s=>{
        const mount=group(body,s*.75,-.21,.08),barrel=group(mount);
        box(mount,graphite,0,.105,0,.25,.42,.37,.065);
        for(const [z,r,len,c] of [[.272,.124,.7,steel],[.65,.104,.336,black],[.813,.117,.08,aqua]]){
            cyl(barrel,c,0,0,z,r,r,len,10).rotation.x=pi/2;
        }
        batch(barrel);
        const ray=cyl(scene,aqua,0,0,0,.042,.025,1,8);
        const flash=mesh(scene,new T.OctahedronGeometry(.183),ice);
        return {barrel,ray,flash};
    });
    const up=V(0,1,0),to=V();
    function aim(side,t,enabled,look){
        const live=enabled&&t>=1.03&&t<3.31;
        const hit=smooth(t,2.61,3.17);
        const point=mark.position;
        const approach=smooth(t,1.2,2.6);
        point.set(side?7.34-.36*approach:-7.12+.93*approach,side?4.93:4.68,2.44);
        mark.visible=live&&t<2.71;
        blast.visible=live&&hit>0&&hit<1;
        if(live){
            look.lerp(point,smooth(t,1.03,1.73)-smooth(t,2.71,3.31));
            mark.quaternion.copy(camera.quaternion);
            mark.scale.setScalar(smooth(t,1.03,1.43)*(1-smooth(t,2.61,2.71)));
            reticle.rotation.z=t*1.8;
            target.rotation.y=t*3;
            blast.position.copy(point);blast.quaternion.copy(camera.quaternion);
            blast.scale.setScalar(.28+hit*1.45);
            blast.scale.multiplyScalar(1-smooth(hit,.73,1));
        }
        return live;
    }
    function fire(t,live){
        const point=mark.position;
        guns.forEach(({barrel,ray,flash},i)=>{
            const age=t-(i?2.43:1.94);
            flash.visible=ray.visible=live&&age>=0&&age<.205;
            barrel.position.z=live&&age>=0?-.196*(1-smooth(age,0,.29)):0;
            if(live)barrel.lookAt(point);
            else barrel.quaternion.identity();
            if(!ray.visible)return;
            flash.position.set(0,0,.874);barrel.localToWorld(flash.position);
            flash.scale.setScalar(1-smooth(age,0,.205));
            to.subVectors(point,flash.position);
            ray.scale.y=to.length();
            ray.quaternion.setFromUnitVectors(up,to.normalize());
            ray.position.lerpVectors(flash.position,point,.5);
        });
    }
    return {aim,fire};
}
