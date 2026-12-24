import * as T from 'three';
import {V,pi,mesh,group,batch,log,aqua,cyl,box,steel,amber} from './models.js';
import {chart,fittings} from './fittings.js';
import {roofSocket,guidePath,mountOffset} from './guidance.js';
import {airframe} from './demonstration.js';

// Two ocean routes from AquilaAtlas::Describe, galaxy zero. The raid and cargo rules are illustrative.
const sites=[
    {star:'Verim',world:'Kedom 4',brief:'Light bomber. Kestrel can survive one hit.'},
    {star:'Iodoth',world:'Thalsir 3',brief:'Heavy bomber. Unguarded, Kestrel needs armor.'}
];
const jobs=['Escort logger','Guard Kestrel'],modules=['Armor','Cargo rack'];
const smooth=T.MathUtils.smoothstep,storageKey='aquila.escort.mission.162';
export const duration=16;
const valid=n=>n===0||n===1;
const presets={
    cargo:{site:1,gear:1,job:0},armor:{site:1,gear:0,job:0},
    ramp:{site:1,gear:1,job:1},coast:{site:0,gear:1,job:0}
};
function resume(){
    try{
        const saved=JSON.parse(sessionStorage.getItem(storageKey));
        if(saved&&valid(saved.site)&&valid(saved.job)&&valid(saved.gear)&&Number.isFinite(saved.elapsed))return saved;
    }catch{/* The active page still owns its orders if storage is disabled. */}
    return null;
}

export function exercise(scene,world,gold,rig,timber,camera){
    const map=chart(scene,sites),kit=fittings(world);
    const deploy=airframe(gold.obj);
    let phase='chart',draft={site:-1,gear:-1,job:-1},orders=null;
    let elapsed=0,initialTime=0,confirm=0;
    const socket=roofSocket(world),beam=guidePath(world,0xffde69,camera);
    const mount=V(),tip=V(),sweep=V();
    const read=()=>orders||draft;
    const ready=()=>valid(draft.site)&&valid(draft.job)&&valid(draft.gear);
    const lost=()=>orders?.site===1&&orders.gear===1&&orders.job===0;
    const blocked=()=>orders?.gear===0&&orders.job===0;
    function remember(){
        try{
            if(phase==='flight')sessionStorage.setItem(storageKey,JSON.stringify({...orders,elapsed}));
            else sessionStorage.removeItem(storageKey);
        }catch{/* No persistent campaign data. */}
    }
    function commit(){
        if(phase!=='fit'||!ready())return false;
        orders=Object.freeze({...draft});
        phase='flight';elapsed=0;
        remember();return true;
    }
    const query=new URL(location.href).searchParams;
    const saved=resume(),key=query.get('watch');
    const example=Object.hasOwn(presets,key)?presets[key]:null;
    if(saved||example){
        const {site,job,gear}=saved||example;
        draft={site,job,gear};phase='fit';commit();
        elapsed=initialTime=T.MathUtils.clamp(saved?.elapsed||0,0,duration);
        remember();
    }else if(Object.hasOwn(presets,query.get('demo'))){
        draft={...presets[query.get('demo')]};phase='fit';
    }else if(Object.hasOwn(presets,query.get('plan'))){
        draft={...presets[query.get('plan')]};phase='fit';initialTime=3.5;
    }else if(query.get('site')==='thalsir'){
        draft.site=1;phase='fit';
    }
    if(valid(draft.gear)&&(orders||initialTime))kit.stations[draft.gear].amount=kit.stations[draft.gear].extension=1;
    // Shareable views use the same lighting as hover. Real input takes over immediately.
    const focus={guard:3,armor:4,cargo:5};
    const initialFocus=phase==='fit'&&Object.hasOwn(focus,query.get('focus'))?focus[query.get('focus')]:-1;
    const gearFocus=hover=>phase==='fit'&&
        (hover===4||hover===5||hover===8||(confirm>0&&hover===-1));
    window.addEventListener('pagehide',remember);
    // A flight accepts no decisions, including reset, replay, refit or recall.
    function command(action){
        if(phase==='flight')return false;
        if(phase==='result'){
            if(action!==6)return false;
            orders=null;draft={site:-1,gear:-1,job:-1};phase='chart';elapsed=0;
        }else if(phase==='chart'){
            if(action!==4&&action!==5)return false;
            draft.site=action-4;phase='fit';
            confirm=0;
            for(const station of kit.stations)station.extension=station.amount=0;
        }else if(action===6)return commit();
        else if(action===4||action===5){
            confirm=1.52;
            draft.gear=action-4;
        }else if(action===8){
            confirm=1.52;
        }else if(action===2)draft.job=-1;
        else if(action===-1||action===7){
            phase='chart';draft={site:-1,gear:-1,job:-1};
        }else if(valid(action)){draft.job=action;confirm=0;}
        else return false;
        return true;
    }
    function pick(ray){
        const hits=o=>o.visible&&ray.intersectObject(o,true).length>0;
        if(phase==='flight')return -1;
        if(phase==='chart')return hits(map.models[0].g)?4:hits(map.models[1].g)?5:-1;
        if(kit.stand.visible&&(hits(kit.lever)||hits(kit.launch)||hits(kit.again)))return 6;
        if(phase==='result')return -1;
        if(hits(kit.back))return 7;
        if(hits(kit.guardLabel))return 2;
        for(const [i,s] of kit.stations.entries()){
            if(hits(s.base))return i+4;
            if(hits(s.obj))return draft.gear===i?8:i+4;
        }
        if(hits(socket.root))return 8;
        return -1;
    }
    function describe(held,hover,drilling){
        if(phase==='chart'){
            const site=sites[hover-4];
            return [site?site.star+' · '+site.world+' · '+site.brief:'Choose a system and planet for this timber run.',
                '1   Verim · Light bomber      /      2   Iodoth · Heavy bomber'];
        }
        const {job,site,gear}=read();
        const route=sites[site].world;
        const plan=[route,jobs[job]||'No guard assigned',modules[gear]||'Empty mount'].join('  ·  ');
        if(phase==='fit'){
            if(hover===6)return [plan,'Launch starts the timber run. Orders and gear lock until return.'];
            if(job>=0&&hover===2)return [plan,'Return the guard to its dock to clear this assignment.'];
            if(hover===7)return [plan,'Return to the chart to pick another destination and clear this plan.'];
            if(held||hover===3||(job<0&&hover===2))return [
                hover===0?'Escort the logger into the trees.':hover===1?'Defend Kestrel at the ramp.':'The drone can guard one vehicle. Choose the logger or Kestrel.',
                held?'Tap or drop on a vehicle.   ·   1  Logger     2  Kestrel     Esc  Cancel':'Drag the drone or tap it, then tap a vehicle.   ·   1  Logger     2  Kestrel'];
            if(gearFocus(hover)){
                const id=hover===4||hover===5?hover-4:gear;
                if(id<0)return ['Kestrel has one empty roof mount.','Fit armor or the cargo rack from the paired cradle.    ·    A  Armor     C  Cargo'];
                const spec=id?'Cargo rack holds 5 logs. No armor.':'Armor stops one hit. Room for 3 logs.';
                const verb=id===gear?'Fitted to Kestrel':gear<0?'Fit to Kestrel':'Replace '+modules[gear].toLowerCase()+' on Kestrel';
                return [verb+'   ·   '+spec,id===gear?(job<0?'Next, assign the guard.':'You can change either choice before launch.'):
                    'Tap to fit. Both use the same roof mount.    ·    A  Armor     C  Cargo rack'];
            }
            if(drilling)return [job?'Practice fire   ·   Guard covering Kestrel’s ramp.':'Practice fire   ·   Guard covering the logger.',
                ready()?'Still on deck. Pull LAUNCH on the left or press Enter to start the run.':'Still on deck. Fit armor or a cargo rack to Kestrel.'];
            if(ready())return [plan+'  ·  '+sites[site].brief,
                'Pull LAUNCH on the left or press Enter. Orders lock until return.   ·   Esc  Chart'];
            if(job<0&&gear<0)return ['Two choices before launch. Assign the drone and equip the dropship Kestrel.',
                sites[site].brief+'    ·    1  Logger    2  Kestrel    ·    A  Armor    C  Cargo'];
            if(job<0)return [modules[gear]+' fitted. Choose who the drone protects.',
                'Tap the logger or Kestrel.   ·   1  Logger    2  Kestrel    Esc  Chart'];
            return [jobs[job]+'   ·   Choose one fitting for Kestrel.',
                sites[site].brief+'    ·    A  Armor, 3 logs    C  Cargo rack, 5 logs    Esc  Chart'];
        }
        if(phase==='result'){
            const count=job===1?2:gear?5:3;
            const result=lost()?'Kestrel destroyed. Entire load lost.':count+' logs safe in orbit. '+(job?'Logger disabled.':gear?'Kestrel damaged.':'Armor took the hit.');
            return [result,plan+'    ·    Pull the lever or press Enter for a new mission.'];
        }
        let action='Orders sealed. Kestrel holds two logs from the first cut.';
        if(elapsed>=2.82)action='Two raiders closing. The guard can reach one.';
        if(elapsed>=5.25)action=job?'Bomber intercepted. Logger exposed.':'Logger protected. Bomber closing on Kestrel.';
        if(elapsed>=6.45)action=lost()?'Kestrel is going down.':blocked()?'Armor stopped the bomber.':job?'Logger disabled. Kestrel holds its first load.':'Kestrel hit. Hull holding.';
        if(elapsed>=11&&!lost())action=job?'Kestrel is leaving with the first load.':'The crew is loading the last cut.';
        if(elapsed>=13&&!lost())action='Kestrel lifting. Cargo still at risk.';
        return [action,'Watch only   ·   '+plan+'   ·   Drag to orbit'];
    }

    // Kestrel arrives with a first cut in the bay. Only an intact ascent banks it.
    const cargo=group(gold.obj);
    for(const y of [.69,1.09]){
        const piece=log(cargo,0,y,2.26,1.86);piece.rotation.y=pi/2;batch(piece);
    }
    for(const sign of [-1,1]){
        box(cargo,steel,sign*.66,.53,2.26,.1,.14,.64,.026);
        box(cargo,amber,sign*.66,1.08,2.47,.094,1.22,.084,.028);
    }
    batch(cargo);
    const jets=group(gold.obj);
    for(const sign of [-1,1])for(const z of [-1.07,.73]){
        cyl(jets,aqua,2.38*sign,-1.32,z,.39,.048,3.1,12);
    }
    const field=mesh(world,new T.IcosahedronGeometry(1,2),
        new T.MeshBasicMaterial({transparent:true,wireframe:true,color:0x65fff2,depthWrite:false}));
    const extras=[-1,1].map(()=>batch(log(world,0,0,0,1.55)));
    function draw(clock,t,dt,hover,reduced,pull,held){
        map.root.visible=phase==='chart';world.visible=!map.root.visible;
        if(!world.visible){map.pose(reduced?0:clock,hover);return;}
        if(phase==='flight'){
            elapsed=t;
            if(t>=duration){phase='result';remember();}
        }
        const {gear,job}=read();
        const active=!!orders,fit=phase==='fit',done=phase==='result';
        const f=active?t:0;
        const lift=lost()?0:smooth(f,13.1,16);
        const crash=lost()?smooth(f,6.55,8.6):0;
        gold.obj.position.set(3.9+.4*crash,2.54*lift-.46*crash,-.8-.64*lift);
        gold.obj.rotation.set(.05*lift,.21*lift,-.36*crash);
        gold.ramp.rotation.x=.173-1.66*smooth(f,12.65,13.44)*(lost()?0:1);
        cargo.position.z=.27*smooth(f,12.48,13.06)*(lost()?0:1);
        jets.visible=lift>0;jets.scale.y=lift;
        field.visible=blocked()&&f>6.32&&f<7.49;
        field.position.set(3.9,1.5,-.8);field.scale.set(3.58,2.64,3.56);
        field.material.opacity=.65*(1-smooth(f,6.52,7.49));
        const time=reduced?0:clock;
        confirm=Math.max(0,confirm-dt);
        const linking=gearFocus(hover)&&!held;
        const choice=hover===4||hover===5?hover-4:gear;
        kit.guardLabel.visible=fit;
        kit.tray.visible=fit;
        kit.join.color.setHex(linking?0xfff5bf:gear<0?0xffbf33:0x588297);
        kit.launch.visible=fit&&ready()&&!held;kit.again.visible=done;
        kit.stand.visible=fit||done||(active&&f<.87);
        kit.locked.visible=fit&&!kit.launch.visible;
        kit.signal.color.setHex(done?0x63fff2:kit.launch.visible?(hover===6?0xfffcdc:0xffb126):0x506276);
        kit.back.visible=fit;
        kit.lever.visible=done||(ready()&&fit&&!held)||(active&&f<.87);
        kit.lever.position.y=.46-(done?0:smooth(f,.45,.87)*2);
        kit.yoke.rotation.x=-.42+1.55*(active&&!done?smooth(f,0,.52):Math.max(pull,hover===6?.1:0));
        mount.copy(mountOffset).applyQuaternion(gold.obj.quaternion).add(gold.obj.position);
        socket.pose(gold.obj,time,linking,gear<0||kit.stations[gear].amount<.91||(linking&&choice!==gear));
        kit.stations.forEach((station,i)=>{
            const {pos,obj,lit}=station;
            const fitted=gear===i;
            const hot=linking&&(choice===i||choice<0);
            station.amount=T.MathUtils.clamp(station.amount+(fitted?1:-1)*(reduced?1:dt*1.67),0,1);
            const extend=fitted&&station.amount>=.91;
            station.extension=T.MathUtils.clamp(station.extension+(extend?1:-1)*(reduced?1:dt*(extend?1.28:2.8)),0,1);
            station.fitted.visible=fitted&&station.amount>.52;
            obj.visible=fit||fitted||station.amount>0;
            lit.color.setHex(hot?0xfff8ce:fitted?0x62ffef:gear<0?0xffbc4e:0x7a9baa);
            const k=smooth(station.amount,0,1);
            obj.position.lerpVectors(pos,mount,k);
            obj.position.y+=Math.sin(k*pi)*1.95;
            obj.position.x+=(i?1:-1)*Math.sin(k*pi)*1.42;
            if(!fitted)obj.position.y+=(reduced?0:.069*Math.sin(clock*2.9+i))+.11*hot;
            obj.rotation.set(lerpAngle(.32,gold.obj.rotation.x,k),gold.obj.rotation.y*k,gold.obj.rotation.z*k);
        });
        deploy(kit.stations[0].extension,kit.stations[1].extension,reduced||gear<0||kit.stations[gear].amount<.91);
        if(linking&&choice>=0){
            tip.copy(kit.stations[choice].pos);tip.y+=.62;
            sweep.set(choice?3.9:-3.8,3.53,0);
            beam(true,time,tip,mount,sweep,1.23);
        }else beam(false);
        const loading=active&&job===0&&!lost()&&f>=11.21;
        rig.load.visible=!(loading&&gear===1);
        if(lost()&&f>6.45)timber.visible=false;
        if(loading){
            const u=smooth(f,11.21,12.51);
            const dest=V(0,1.49,2.26+cargo.position.z).applyQuaternion(gold.obj.quaternion).add(gold.obj.position);
            timber.position.lerp(dest,u);timber.position.y+=Math.sin(pi*u)*2.9;
            timber.rotation.y=lerpAngle(rig.obj.rotation.y,-pi/2+gold.obj.rotation.y,u);
        }
        extras.forEach((extra,j)=>{
            extra.visible=loading&&gear===1;
            if(!extra.visible)return;
            const u=smooth(f,11.21+j*.35,12.21+j*.35);
            const base=V(j?.22:-.22,1.56,-.955).applyQuaternion(rig.obj.quaternion).add(rig.obj.position);
            const end=V(j?1.89:-1.89,3.58,-.66).applyQuaternion(gold.obj.quaternion).add(gold.obj.position);
            extra.position.lerpVectors(base,end,u);extra.position.y+=Math.sin(pi*u)*1.84;
            extra.rotation.y=lerpAngle(rig.obj.rotation.y,-pi/2+gold.obj.rotation.y,u);
        });
    }
    return {get phase(){return phase},get job(){return read().job},get site(){return read().site},
        initialTime,initialFocus,command,pick,describe,draw,lost,blocked,gearFocus};
}
const lerpAngle=T.MathUtils.lerp;
