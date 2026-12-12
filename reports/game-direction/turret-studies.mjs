import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";
import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
import { RoomEnvironment } from "three/addons/environments/RoomEnvironment.js";
import { reviewFlight } from "./hull-flight-camera.mjs";

const el = id => document.getElementById(id);
const query = new URLSearchParams(location.search);
const shipKey = query.get("ship") || "delta-tree";
const familyKey = query.get("family") || "twin-burst";
const fighters = document.body.dataset.collection === "fighters";
const studies = await (await fetch(fighters ? "fighter-studies.json" : "turret-studies.json")).json();
function choose(id, items, selected) {
  const control = el(id);
  for (const [key, label] of items) control.add(new Option(label, key));
  control.value = items.some(([key]) => key === selected) ? selected : items[0][0];
  control.addEventListener("change", () => {
    query.set(id,control.value);
    if(id !== "source") query.delete("source");
    location.search = query.toString();
  });
  return control.value;
}
const ship = studies[choose("ship",Object.entries(studies).map(([key,value])=>[key,value.name]),shipKey)];
const family = ship.families[choose("family",Object.entries(ship.families).map(([key,value])=>[key,value.name]),familyKey)];
if(fighters) el("family").closest("label").hidden=true;
el("name").textContent = ship.name+" · "+family.name;
el("concept").src=family.concept;
el("hull").href=ship.original;
el("sheet").hidden=!family.sheet;
if(family.sheet) el("sheet").href=family.sheet;
const sources = Object.entries(family.models);
function fallback(message) {
  el("controls").hidden=el("pad").hidden=true;
  const photo = document.createElement("img");
  photo.alt="Orthographic drawings"; photo.src=family.sheet||family.concept;
  el("stage").replaceChildren(photo);
  el("help").textContent=message;
}
if(!sources.length) {
  el("model-title").textContent="Reference drawings";
  fallback("This design has drawings only.");
} else {
  el("source-label").hidden=sources.length<2;
  const key=choose("source",sources.map(([key,s])=>[key,s.label]),query.get("source"));
  const item=family.models[key];
  el("model-title").textContent=item.label;
  try { await show(item.url,key); } catch(error) { fallback("The 3D model could not load. The drawings remain available."); console.error(error); }
}
async function show(url,source) {
  const canvas=el("scene"), stage=el("stage");
  const renderer=new THREE.WebGLRenderer({canvas,antialias:true,alpha:true});
  renderer.setPixelRatio(Math.min(devicePixelRatio,2));
  renderer.toneMapping=THREE.ACESFilmicToneMapping;
  const scene=new THREE.Scene();
  const pmrem=new THREE.PMREMGenerator(renderer);
  const room=new RoomEnvironment();
  scene.environment=pmrem.fromScene(room,.04).texture;
  room.dispose(); pmrem.dispose();
  scene.add(new THREE.HemisphereLight(0xffffff,0x66717f,1.05));
  const model=(await new GLTFLoader().loadAsync(url)).scene;
  scene.add(model); model.updateWorldMatrix(true,true);
  const bounds=new THREE.Box3().setFromObject(model);
  const sphere=bounds.getBoundingSphere(new THREE.Sphere());
  const center=sphere.center,radius=sphere.radius;
  const camera=new THREE.PerspectiveCamera(39,1,Math.max(.00001,radius/2000),radius*100);
  const orbit=new OrbitControls(camera,canvas);
  orbit.minDistance=radius*.05; orbit.maxDistance=radius*25;
  function home() {
    orbit.object=camera;
    const aspect=stage.clientWidth/Math.max(1,stage.clientHeight);
    camera.aspect=aspect;
    const pulse=el("family").value==="pulse-repeater", fork=el("family").value==="plasma-caster";
    const towardsEye=(fighters ? new THREE.Vector3(.76,.96,.94) : source==="studio"
      ? new THREE.Vector3(fork ? -1.05 : pulse ? .32 : .74, pulse ? .3 : .48, pulse ? 1.1 : .85)
      : new THREE.Vector3(pulse ? 1.1 : .9, pulse ? .31 : .46, pulse ? -.32 : -.84)).normalize();
    const right=new THREE.Vector3(0,1,0).cross(towardsEye).normalize();
    const up=towardsEye.clone().cross(right);
    const slope=Math.tan(THREE.MathUtils.degToRad(camera.fov*.5));
    const point=new THREE.Vector3();
    let distance=radius;
    model.traverse(child=>{
      const positions=child.geometry?.attributes.position;
      if(!positions) return;
      const step=Math.max(1,Math.floor(positions.count/40000));
      for(let i=0;i<positions.count;i+=step) {
        point.fromBufferAttribute(positions,i).applyMatrix4(child.matrixWorld).sub(center);
        const span=Math.max(Math.abs(point.dot(right))/aspect,Math.abs(point.dot(up)));
        distance=Math.max(distance,point.dot(towardsEye)+span/slope*1.15);
      }
    });
    camera.position.copy(center).addScaledVector(towardsEye,distance);
    orbit.target.copy(center); camera.lookAt(center); camera.updateProjectionMatrix(); orbit.update();
  }
  let flight;
  function draw(){renderer.render(scene,flight?.lens()||camera);}
  el("reset").addEventListener("click",home);
  home();
  flight=reviewFlight({canvas,stage,orbit,model,referenceLens:()=>camera,referenceControls:()=>camera,draw,
    help:el("help"),flyButton:el("fly"),orbitButton:el("orbit"),resetButton:el("reset"),touchPad:el("pad")});
  orbit.addEventListener("change",draw);
  new ResizeObserver(()=>{
    const w=stage.clientWidth,h=Math.max(1,stage.clientHeight);
    renderer.setSize(w,h,false); camera.aspect=w/h; camera.updateProjectionMatrix(); flight.resize(); draw();
  }).observe(stage);
  const motion=el("motion");
  const hinge=model.getObjectByName("Gun_hinge"), swivel=model.getObjectByName("Deck_swivel");
  const slides=[];
  model.traverse(part=>{
    if(/^(BurstBarrel[AB]|KineticBarrel|PlasmaSlide|PulseSlide)$/.test(part.name)) slides.push(part);
  });
  const starts=slides.map(part=>part.position.clone());
  let playing=false, started=0, homeYaw, homePitch;
  if(source==="fitted" && hinge && swivel && slides.length) {
    homeYaw=swivel.quaternion.clone(); homePitch=hinge.quaternion.clone();
    motion.hidden=false;
    motion.addEventListener("click",()=>{
      playing=!playing; started=performance.now();
      motion.setAttribute("aria-pressed",String(playing));
      motion.textContent=playing ? "Stop motion" : "Aim and fire";
      if(!playing) {
        swivel.quaternion.copy(homeYaw); hinge.quaternion.copy(homePitch);
        slides.forEach((part,i)=>part.position.copy(starts[i]));
        draw();
      }
    });
  }
  const vertical=new THREE.Vector3(0,1,0), hingeAxis=new THREE.Vector3(0,0,-1);
  function animateFitting(seconds) {
    swivel.quaternion.copy(homeYaw); swivel.rotateOnAxis(vertical,seconds*.33);
    hinge.quaternion.copy(homePitch); hinge.rotateOnAxis(hingeAxis,.35*Math.sin(seconds*.67));
    slides.forEach((part,i)=>{
      const age=(seconds+i*.48)%1.18;
      const kick=age<.035 ? age/.035 : Math.max(0,(.37-age)/.335)**2;
      part.position.copy(starts[i]); part.position.x-=(part.name==="KineticBarrel" ? .15 : .085)*kick;
    });
  }
  let last=performance.now();
  renderer.setAnimationLoop(now=>{
    if(playing) animateFitting((now-started)/1000);
    if(flight.update(Math.min((now-last)/1000,.06)) || playing) draw();
    last=now;
  });
  draw(); stage.dataset.loaded="true";
}
