import * as THREE from 'three';

// Keep the comparison camera intact so returning from a flight restores the exact reference.
export function reviewFlight({canvas, stage, orbit, model, referenceLens, referenceControls, draw, help, flyButton, orbitButton, resetButton, touchPad}) {
  const fly = new THREE.PerspectiveCamera(58, 1, .01, 15000);
  const bounds = new THREE.Box3().setFromObject(model);
  const radius = Math.max(.01, bounds.getBoundingSphere(new THREE.Sphere()).radius);
  const ray = new THREE.Raycaster();
  const direction = new THREE.Vector3(), displacement = new THREE.Vector3(), sideways = new THREE.Vector3();
  const angles = new THREE.Euler(0,0,0,'YXZ');
  const pressed = new Set(), touches = new Map();
  const keys = new Set(['KeyW','KeyS','KeyA','KeyD','KeyQ','KeyE','ShiftLeft','ShiftRight','ArrowLeft','ArrowRight','ArrowUp','ArrowDown']);
  let mode = 'fly', active = false, drag = null, pinch = 0, speed = radius * .24;
  function resize() {
    fly.aspect = stage.clientWidth / Math.max(1,stage.clientHeight);
    fly.updateProjectionMatrix();
  }
  function release() {
    pressed.clear(); touches.clear(); drag = null; pinch = 0;
    if (document.pointerLockElement === canvas) document.exitPointerLock();
  }
  function status() {
    const locked = document.pointerLockElement === canvas;
    help.textContent = mode === 'orbit' ? 'Drag to orbit. Scroll or pinch to zoom.' :
      locked ? 'Mouse looks around. WASD flies. Q lowers, E raises. Shift speeds up. Esc releases the mouse.' :
      'Click the model or drag to look. WASD flies. Q lowers, E raises. Scroll moves forward or back. Shift speeds up.';
    flyButton.setAttribute('aria-pressed',String(mode==='fly'));
    orbitButton.setAttribute('aria-pressed',String(mode==='orbit'));
    touchPad.hidden = mode!=='fly';
    stage.dataset.navigation = mode;
  }
  function begin() {
    if (active) return;
    const ref = referenceLens();
    ref.updateWorldMatrix(true,false);
    ray.setFromCamera({x:0,y:0},ref);
    const forward = ray.ray.direction;
    // A registered orthographic view can have a virtual eye kilometres from its subject.
    // Place the perspective eye at the distance that preserves the visible height at the surface.
    const hit = ray.intersectObject(model,true)[0];
    const focus = hit?.point ?? ray.ray.at(Math.max(0,orbit.target.clone().sub(ray.ray.origin).dot(forward)),new THREE.Vector3());
    if (ref.isOrthographicCamera) {
      const span = (ref.top-ref.bottom)/ref.zoom;
      fly.position.copy(focus).addScaledVector(forward,-span/(2*Math.tan(THREE.MathUtils.degToRad(fly.fov/2))));
    } else {
      ref.getWorldPosition(fly.position);
    }
    fly.up.set(0,1,0);
    fly.lookAt(direction.copy(fly.position).add(forward));
    angles.setFromQuaternion(fly.quaternion,'YXZ');
    speed = THREE.MathUtils.clamp(fly.position.distanceTo(focus)*.65,radius*.025,radius*.70);
    fly.near = Math.max(.0001,radius/60000);
    fly.far = Math.max(radius*60,fly.position.distanceTo(bounds.getCenter(direction))*5);
    active = true;
    canvas.style.clipPath = '';
    resize();
  }
  function resetPose() {
    release();
    active=false;
    orbit.object=referenceControls();
  }
  function setMode(next) {
    release();
    if (active && next!==mode) {
      if (next==='orbit') {
        fly.updateWorldMatrix(true,false);
        ray.setFromCamera({x:0,y:0},fly);
        const hit=ray.intersectObject(model,true)[0];
        const depth=hit?.distance ?? Math.max(radius*.08,ray.ray.direction.dot(bounds.getCenter(direction).sub(fly.position)));
        ray.ray.at(depth,orbit.target);
        orbit.object=fly;
        orbit.update();
      } else {
        angles.setFromQuaternion(fly.quaternion,'YXZ');
      }
    }
    mode=next;
    orbit.enabled=next==='orbit';
    status(); draw();
    canvas.focus({preventScroll:true});
  }
  function look(dx,dy) {
    if (!dx && !dy) return;
    begin();
    angles.y -= dx*.0031;
    angles.x = THREE.MathUtils.clamp(angles.x-dy*.0031,-Math.PI/2+.0001,Math.PI/2-.0001);
    angles.z=0;
    fly.quaternion.setFromEuler(angles);
    draw();
  }
  function advance(distance) {
    begin(); fly.getWorldDirection(direction); fly.position.addScaledVector(direction,distance); draw();
  }
  function update(dt) {
    if (mode!=='fly' || !pressed.size) return false;
    begin();
    const has=k=>Number(pressed.has(k));
    look(350*dt*(has('ArrowRight')-has('ArrowLeft')),350*dt*(has('ArrowDown')-has('ArrowUp')));
    fly.getWorldDirection(direction); sideways.set(1,0,0).applyQuaternion(fly.quaternion);
    displacement.copy(direction).multiplyScalar(has('KeyW')-has('KeyS')).addScaledVector(sideways,has('KeyD')-has('KeyA'));
    displacement.y+=has('KeyE')-has('KeyQ');
    if (!displacement.lengthSq()) return false;
    fly.position.addScaledVector(displacement.normalize(),speed*dt*(pressed.has('ShiftLeft')||pressed.has('ShiftRight')?4:1));
    return true;
  }
  const ownsKeys=()=>document.activeElement===canvas || document.pointerLockElement===canvas;
  window.addEventListener('keydown',e=>{
    if (mode!=='fly' || !ownsKeys() || e.ctrlKey || e.metaKey || e.altKey) return;
    if (e.code==='Home') { e.preventDefault(); resetButton.click(); return; }
    if (e.code==='Escape') { release(); return; }
    if (keys.has(e.code)) { e.preventDefault(); pressed.add(e.code); }
  });
  window.addEventListener('keyup',e=>pressed.delete(e.code));
  window.addEventListener('blur',release);
  canvas.addEventListener('blur',()=>pressed.clear());
  document.addEventListener('visibilitychange',()=>{if(document.hidden)release();});
  document.addEventListener('pointerlockchange',()=>{pressed.clear();drag=null;status();});
  const separation=()=>{const [a,b]=[...touches.values()];return Math.hypot(a.x-b.x,a.y-b.y);};
  canvas.addEventListener('pointerdown',e=>{
    if (mode!=='fly' || (e.button!==0 && e.button!==2)) return;
    canvas.focus({preventScroll:true});
    if (document.pointerLockElement===canvas) return;
    canvas.setPointerCapture(e.pointerId);
    touches.set(e.pointerId,{x:e.clientX,y:e.clientY});
    drag={id:e.pointerId,x:e.clientX,y:e.clientY,moved:false,mouse:e.pointerType==='mouse' && e.button===0};
    if (touches.size===2) { pinch=separation();drag=null; }
  });
  canvas.addEventListener('pointermove',e=>{
    if (mode!=='fly')return;
    if (document.pointerLockElement===canvas) {look(e.movementX,e.movementY);return;}
    if (!touches.has(e.pointerId))return;
    touches.set(e.pointerId,{x:e.clientX,y:e.clientY});
    if (touches.size===2) {const now=separation();if(pinch)advance((now-pinch)*speed*.012);pinch=now;return;}
    if (!drag || drag.id!==e.pointerId)return;
    const dx=e.clientX-drag.x,dy=e.clientY-drag.y;
    if (Math.abs(dx)+Math.abs(dy)>0) {drag.moved=true;look(dx,dy);}
    drag.x=e.clientX;drag.y=e.clientY;
  });
  function finish(e) {
    const clicked=drag?.id===e.pointerId && !drag.moved && drag.mouse && e.type==='pointerup';
    touches.delete(e.pointerId); drag=null; pinch=0;
    if (canvas.hasPointerCapture(e.pointerId))canvas.releasePointerCapture(e.pointerId);
    if (clicked && !document.pointerLockElement && canvas.requestPointerLock) {
      try { canvas.requestPointerLock()?.catch(()=>{}); } catch {}
    }
  }
  canvas.addEventListener('pointerup',finish);canvas.addEventListener('pointercancel',finish);
  canvas.addEventListener('wheel',e=>{
    if (mode!=='fly')return;
    e.preventDefault();
    const px=e.deltaY*(e.deltaMode===1?16:e.deltaMode===2?stage.clientHeight:1);
    advance(-Math.max(-250,Math.min(250,px))*speed*.0025);
  },{passive:false});
  for(const button of touchPad.querySelectorAll('[data-move]')) {
    button.addEventListener('pointerdown',e=>{e.preventDefault();button.setPointerCapture(e.pointerId);pressed.add(button.dataset.move);});
    const stop=()=>pressed.delete(button.dataset.move);
    button.addEventListener('pointerup',stop);button.addEventListener('pointercancel',stop);button.addEventListener('lostpointercapture',stop);
  }
  flyButton.addEventListener('click',()=>setMode('fly'));
  orbitButton.addEventListener('click',()=>setMode('orbit'));
  resetButton.addEventListener('click',()=>{resetPose();orbit.dispatchEvent({type:'change'});canvas.focus({preventScroll:true});});
  orbit.enabled=false;status();
  return {lens:()=>active?fly:null, get active(){return active;}, resize, resetPose, update};
}
