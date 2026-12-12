import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import { GLTFLoader } from 'three/examples/jsm/loaders/GLTFLoader.js';
import { RoomEnvironment } from 'three/examples/jsm/environments/RoomEnvironment.js';
import { reviewFlight } from './hull-flight-camera.mjs';

const ships = {
  'delta-tree': { name: 'Delta Tree', image: '58-delta-tree', eye: [.96,.76,-1], roll: -1, lift: .034 },
  'glacier-tongue': { name: 'Glacier Tongue', image: '41-glacier-tongue', eye: [.94,.205,-1], roll: -5, lift: .045 },
};
const params = new URLSearchParams(location.search);
const requested = params.get('ship');
const key = Object.hasOwn(ships, requested) ? requested : 'delta-tree';
const ship = ships[key];
const element = id => document.getElementById(id);
const stage = element('stage');
const requestedRound = params.get('round');
const revisions = ['174','175','176','177','178','179','184','185','186','187','192','193','194','195','196','197','198','200'];
revisions.push(key === 'delta-tree' ? '223' : '216');
const comparing = revisions.includes(requestedRound);
const round = comparing ? Number(requestedRound) : 174;
const requestedPair = params.get('compare');
const index = revisions.indexOf(String(round));
const next = revisions[index + 1];
const latest = next && requestedPair === next ? Number(next) : Math.max(175,round);
const earlier = Number(revisions[revisions.indexOf(String(latest))-1]);
const previous = comparing && round < latest;
const matchedFrame = latest >= 193;
function revisionUrl(shipKey, version) {
  if (shipKey === 'glacier-tongue' && version === 223) version = 216;
  if (shipKey === 'delta-tree' && version === 216) version = 223;
  const selection = new URLSearchParams({ship: shipKey, round: String(version)});
  if (version >= 175 && version < latest) selection.set('compare',String(latest));
  return '?' + selection;
}
const prefix = 'media/r' + round + '-' + key;
const studies = {
  'courtyard-rim': { label: 'First courtyard floor study', model: 'r235-delta-courtyard-rim.glb', gallery: 'r235-delta-study-gallery.webp',
    parent: '', parentLabel: 'Show saved Delta' },
  'tripo-foredeck': { label: 'Foredeck study 240', model: 'r240-delta-foredeck.glb', gallery: 'r240-delta-gallery.webp',
    parent: 'courtyard-rim', parentLabel: 'Show earlier courtyard study' },
  'port-roof': { label: 'Delta 260 · port roof', model: 'r260-delta-roof.glb', gallery: 'r260-delta-gallery.webp',
    parent: 'tripo-foredeck', parentLabel: 'Compare Delta 240' },
  'hull-finish': { label: 'Delta 261 · foredeck and six outlets', model: 'r261-delta-tree.glb', gallery: 'r261-delta-tree-gallery.webp',
    parent: 'port-roof', parentLabel: 'Compare Delta 260' },
  'stern-detail': { label: 'Delta 262 · station rim spars', model: 'r262-delta-tree.glb', gallery: 'r262-delta-tree-gallery.webp',
    parent: 'hull-finish', parentLabel: 'Compare Delta 261' },
  'lower-hull': { label: 'Delta 263 · outer deck supports', model: 'r263-delta-tree.glb', gallery: 'r263-delta-tree-gallery.webp',
    parent: 'stern-detail', parentLabel: 'Compare Delta 262' },
  'stern-outlets': { label: 'Delta 264 · paired exhausts', model: 'r264-delta-tree.glb', gallery: 'r264-delta-tree-gallery.webp',
    parent: 'lower-hull', parentLabel: 'Compare Delta 263' },
  'survey-decks': { label: 'Delta 265 · command terraces', model: 'r265-delta-tree.glb', gallery: 'r265-delta-tree-gallery.webp',
    parent: 'stern-outlets', parentLabel: 'Compare Delta 264' },
  'surface-finish': { label: 'Delta 266 · lower hull plating', model: 'r266-delta-tree.glb', gallery: 'r266-delta-tree-gallery.webp',
    parent: 'survey-decks', parentLabel: 'Compare Delta 265' },
  'courtyard-floors': { label: 'Delta 267 · recessed courtyards', model: 'r267-delta-tree.glb', gallery: 'r267-delta-tree-gallery.webp',
    parent: 'surface-finish', parentLabel: 'Compare Delta 266' },
  'clean-finish': { label: 'Delta 270 · clean exterior', model: 'r270-delta-tree.glb', gallery: 'r270-delta-tree-gallery.webp',
    parent: 'courtyard-floors', parentLabel: 'Compare Delta 267' },
  'combat-mounts': {label: 'Delta Tree · twin turrets', model: 'r311-delta-tree.glb', gallery: 'r311-delta-tree-gallery.webp',
    parent: 'clean-finish', parentLabel: 'Compare empty Delta'},
  'stowing-turrets': {label: 'Delta Tree · retracting turrets', model: 'r316-delta-tree.glb', gallery: 'r316-delta-tree-gallery.webp',
    parent: 'flush-turrets', parentLabel: 'Compare exposed mounts'},
  'flush-turrets': {label: 'Delta Tree · flush turret mounts', model: 'r315-delta-tree.glb', gallery: 'r315-delta-tree-gallery.webp',
    parent: 'turret-motion', parentLabel: 'Compare the columns'},
  'turret-motion': {label: 'Delta Tree · articulated turrets', model: 'r314-delta-tree.glb', gallery: 'r314-delta-tree-gallery.webp',
    parent: 'turret-columns', parentLabel: 'Compare fixed turrets'},
  'turret-columns': {label: 'Delta Tree · raised deck mounts', model: 'r313-delta-tree.glb', gallery: 'r313-delta-tree-gallery.webp',
    parent: 'deck-batteries', parentLabel: 'Compare before the columns'},
  'deck-batteries': {label: 'Delta Tree · 60 turrets', model: 'r312-delta-tree.glb', gallery: 'r312-delta-tree-gallery.webp',
    parent: 'combat-mounts', parentLabel: 'Compare earlier fittings'},
};
const reference = params.get('reference');
const glacierStudies = {
  'diagonal-arch': {label: 'Glacier 244 · arch only', model: 'r244-glacier-arch.glb',
    gallery: 'r244-glacier-arch-gallery.webp', parentLabel: 'Show editable Glacier 216'},
  'arch-blade-plan': {label: 'Glacier 244 · blade and crossings from plan', model: 'r244-glacier-blade.glb',
    gallery: 'r244-glacier-blade-gallery.webp', parent: 'diagonal-arch', parentLabel: 'Show arch only'},
  'stern-collars': {label: 'Glacier 246 · original outlet size', model: 'r246-glacier-stern.glb',
    gallery: 'r246-glacier-stern-gallery.webp', parent: 'diagonal-arch', parentLabel: 'Compare the arch-only Glacier'},
  'stern-115': {label: 'Glacier 249 · before the bow fitting', model: 'r249-glacier-stern.glb',
    gallery: 'r249-glacier-stern-gallery.webp', parent: 'stern-collars', parentLabel: 'Compare the original outlet size'},
  'bow-fitting': {label: 'Glacier 252 · straight middle crossing', model: 'r252-glacier-bow.glb',
    gallery: 'r252-glacier-bow-gallery.webp', parent: 'stern-115', parentLabel: 'Compare the earlier bow'},
  'middle-crossing': {label: 'Working Glacier · raised middle crossing', model: 'r256-glacier-crossing.glb',
    gallery: 'r256-glacier-crossing-gallery.webp', parent: 'bow-fitting', parentLabel: 'Compare the straight crossing'},
  'hull-finish': {label: 'Glacier 261 · swept galleries', model: 'r261-glacier-tongue.glb',
    gallery: 'r261-glacier-tongue-gallery.webp', parent: 'middle-crossing', parentLabel: 'Compare Glacier 256'},
  'stern-detail': {label: 'Glacier 262 · bridge gap and glazing', model: 'r262-glacier-tongue.glb',
    gallery: 'r262-glacier-tongue-gallery.webp', parent: 'hull-finish', parentLabel: 'Compare Glacier 261'},
  'lower-hull': {label: 'Glacier 263 · lower stern and keel', model: 'r263-glacier-tongue.glb',
    gallery: 'r263-glacier-tongue-gallery.webp', parent: 'stern-detail', parentLabel: 'Compare Glacier 262'},
  'stern-outlets': {label: 'Glacier 264 · outlet armor', model: 'r264-glacier-tongue.glb',
    gallery: 'r264-glacier-tongue-gallery.webp', parent: 'lower-hull', parentLabel: 'Compare Glacier 263'},
  'survey-decks': {label: 'Glacier 265 · survey domes', model: 'r265-glacier-tongue.glb',
    gallery: 'r265-glacier-tongue-gallery.webp', parent: 'stern-outlets', parentLabel: 'Compare Glacier 264'},
  'surface-finish': {label: 'Glacier 266 · starboard armor', model: 'r266-glacier-tongue.glb',
    gallery: 'r266-glacier-tongue-gallery.webp', parent: 'survey-decks', parentLabel: 'Compare Glacier 265'},
  'smooth-deck': {label: 'Glacier 269 · smooth upper deck', model: 'r269-glacier-tongue.glb',
    gallery: 'r269-glacier-tongue-gallery.webp', parent: 'surface-finish', parentLabel: 'Compare Glacier 266'},
  'combat-mounts': {label: 'Glacier Tongue · kinetic cannon', model: 'r311-glacier-tongue.glb', gallery: 'r311-glacier-tongue-gallery.webp',
    parent: 'smooth-deck', parentLabel: 'Compare empty Glacier'},
  'stowing-turrets': {label: 'Glacier Tongue · retracting turrets', model: 'r316-glacier-tongue.glb', gallery: 'r316-glacier-tongue-gallery.webp',
    parent: 'flush-turrets', parentLabel: 'Compare exposed mounts'},
  'flush-turrets': {label: 'Glacier Tongue · flush turret mounts', model: 'r315-glacier-tongue.glb', gallery: 'r315-glacier-tongue-gallery.webp',
    parent: 'turret-motion', parentLabel: 'Compare the columns'},
  'turret-motion': {label: 'Glacier Tongue · articulated turrets', model: 'r314-glacier-tongue.glb', gallery: 'r314-glacier-tongue-gallery.webp',
    parent: 'turret-columns', parentLabel: 'Compare fixed turrets'},
  'turret-columns': {label: 'Glacier Tongue · raised deck mounts', model: 'r313-glacier-tongue.glb', gallery: 'r313-glacier-tongue-gallery.webp',
    parent: 'deck-batteries', parentLabel: 'Compare before the columns'},
  'deck-batteries': {label: 'Glacier Tongue · 60 turrets', model: 'r312-glacier-tongue.glb', gallery: 'r312-glacier-tongue-gallery.webp',
    parent: 'combat-mounts', parentLabel: 'Compare earlier fittings'},
  'port-profile': {label: 'Glacier 258 · lowered port blade', model: 'r258-glacier-profile.glb',
    gallery: 'r258-glacier-profile-gallery.webp', parent: 'middle-crossing', parentLabel: 'Compare the working blade'},
  'inset-blade': {label: 'Glacier 258 · inset port blade', model: 'r258-glacier-inset.glb',
    gallery: 'r258-glacier-inset-gallery.webp', parent: 'middle-crossing', parentLabel: 'Compare the working blade'},
};
const archStudy = key === 'glacier-tongue' && round === 216 && Object.hasOwn(glacierStudies,reference);
const deltaStudy = key === 'delta-tree' && round === 223 && Object.hasOwn(studies,reference) ? studies[reference] : null;
const study = archStudy ? glacierStudies[reference] : deltaStudy;
const pairedRounds = new Map([['hull-finish',261],['stern-detail',262],['lower-hull',263],['stern-outlets',264],
  ['survey-decks',265],['surface-finish',266],['courtyard-floors',267],['smooth-deck',269],['clean-finish',270],['combat-mounts',311],['deck-batteries',312],['turret-columns',313],['turret-motion',314],['flush-turrets',315],['stowing-turrets',316]]);
const studyRounds = shipKey => [...pairedRounds].filter(([name]) =>
  Object.hasOwn(shipKey === 'delta-tree' ? studies : glacierStudies, name));
const pairedRound = study ? pairedRounds.get(reference) : undefined;
// A one-ship revision can still be the return destination after visiting its companion.
const requestedPairRound = Number(params.get('pairRound'));
const localRounds = studyRounds(key);
const pairRound = pairedRound === localRounds.findLast(([,n]) => n <= requestedPairRound)?.[1] && requestedPairRound > pairedRound
  && [...pairedRounds.values()].includes(requestedPairRound) ? requestedPairRound : pairedRound;
const requestedFocus = Number(params.get('focusRound'));
const newerStudy = localRounds.find(([,n]) => n === requestedFocus)?.[0];
const parentWithNewerCamera = Boolean(study && newerStudy && (archStudy ? glacierStudies : studies)[newerStudy].parent === reference);
const focusRound = parentWithNewerCamera ? requestedFocus : Math.max(262,pairedRound || 0);
const manualGlacier = key === 'glacier-tongue' && round === 216 && reference === 'manual-tripo';
const glb = manualGlacier ? 'media/r242-glacier-manual.glb' : study ? 'media/' + study.model : prefix + '.glb';
const modelLabel = manualGlacier ? 'Tripo reference' : study ? study.label : previous ? 'Previous model' : 'Revised model';
if (manualGlacier) {
  document.body.classList.add('manual-glacier');
  element('reset').textContent = 'Reset view';
  element('download').textContent = 'Download original model';
}
element('model-label').textContent = modelLabel;
function updateLinks() {
  if (comparing) {
    for (const link of document.querySelectorAll('[data-ship]')) {
      const target = link.dataset.ship;
      if (pairedRound) {
        const paired = new URL('hull-review.html', location.href);
        const available = studyRounds(target);
        const [targetReference, targetRound] = available.findLast(([,number]) => number <= pairRound);
        paired.search = new URLSearchParams({ship: target, round: target === 'delta-tree' ? '223' : '216', reference: targetReference});
        if (targetRound < pairRound) paired.searchParams.set('pairRound',String(pairRound));
        if (params.get('view') === 'working' && targetRound === pairedRound && focusRound >= 263 && available.some(([,number]) => number === focusRound)) {
          paired.searchParams.set('view','working');
          if (parentWithNewerCamera) paired.searchParams.set('focusRound',String(focusRound));
        }
        link.href = paired;
      } else {
        link.href = revisionUrl(target, round);
      }
    }
    const other = element('revision');
    other.href = revisionUrl(key,previous ? latest : earlier);
    other.textContent = previous ? 'Show revised model' : 'Show previous model';
    if (study) {
      const saved = new URL(location.href);
      saved.searchParams.delete('pairRound');
      if (study.parent) saved.searchParams.set('reference',study.parent);
      else saved.searchParams.delete('reference');
      if (pairedRound >= 263 && saved.searchParams.get('view') === 'working') saved.searchParams.set('focusRound',String(pairedRound));
      else saved.searchParams.delete('focusRound');
      other.href = saved;
      other.textContent = study.parentLabel;
    }
    other.hidden = false;
  }
}
updateLinks();
element('title').textContent = ship.name;
document.title = ship.name + (manualGlacier ? ' · Original Tripo model' : ' · Hull review');
document.querySelector('[data-ship="' + key + '"]').setAttribute('aria-current', 'page');
if (!manualGlacier) element('original').src = 'media/r173-' + ship.image + '.png';
element('original').alt = ship.name + ' in the original concept';
if (study) element('original').classList.add('registered-art');
element('fallback').src = manualGlacier ? 'media/r242-glacier-viewer-preview.webp' :
  study ? 'media/' + study.gallery : matchedFrame && previous ? 'media/r' + latest + '-' + key + '-earlier-gallery.png' : prefix + '-gallery.png';
element('fallback').alt = ship.name + ' · ' + modelLabel + ' at the gallery angle';
element('download').href = glb;

async function startViewer() {
  const renderer = new THREE.WebGLRenderer({ antialias: true, powerPreference: 'high-performance' });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.setClearColor(0x0c151c);
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.toneMappingExposure = .88;
  renderer.domElement.tabIndex = 0;
  renderer.domElement.setAttribute('aria-label', 'Fly around ' + ship.name);
  const scene = new THREE.Scene();
  const prefilter = new THREE.PMREMGenerator(renderer);
  const room = new RoomEnvironment();
  const reflections = prefilter.fromScene(room);
  scene.environment = reflections.texture;
  scene.environmentIntensity = .44;
  room.dispose();
  prefilter.dispose();
  for (const [position, intensity, color] of [[[1,1.6,.3],2.6,0xffefe0],[[-.6,1,-.95],1.6,0xbacfea],[[.2,.3,-1],.64,0xd9e6ff]]) {
    const light = new THREE.DirectionalLight(color, intensity);
    light.position.set(...position);
    scene.add(light);
  }
  const fittedLens = latest >= 200 && key === 'delta-tree';
  const galleryCamera = fittedLens ? new THREE.PerspectiveCamera(28,1,1,14000) : new THREE.OrthographicCamera(-1,1,1,-1,1,14000);
  let camera = galleryCamera;
  let flight;
  const controls = new OrbitControls(camera, renderer.domElement);
  controls.minZoom = .36;
  controls.maxZoom = 20;
  controls.rotateSpeed = .78;
  controls.zoomSpeed = .9;
  const pairedFocus = pairedRound >= 262 || (pairedRound === 261 && params.get('view') === 'working');
  const [asset, savedView, working] = await Promise.all([
    new GLTFLoader().loadAsync(glb),
    comparing && !manualGlacier ? fetch(fittedLens ? 'media/r200-perspective.json' : matchedFrame ? 'media/r193-gallery-views.json' : 'media/r175-gallery-views.json').then(response => {
      if (!response.ok) throw new Error('Gallery camera unavailable');
      return response.json();
    }).then(views => views[key]) : null,
    pairedFocus ? fetch('media/r' + focusRound + '-' + key + '-detail.json')
      .then(response => response.ok ? response.json() : null).catch(() => null) : null,
  ]);
  const model = asset.scene;
  scene.add(model);
  model.updateMatrixWorld(true);
  // Frame the provider file in its native units. Its mesh and materials stay as delivered.
  let orthoDistance = 2400;
  if (manualGlacier) {
    const bounds = new THREE.Box3().setFromObject(model);
    const radius = bounds.getBoundingSphere(new THREE.Sphere()).radius;
    orthoDistance = 4 * radius;
    camera.near = radius / 100;
    camera.far = 12 * radius;
  }
  const meshes = [];
  const points = [];
  const clay = new THREE.MeshStandardMaterial({ color: 0xa8adb0, roughness: .76, metalness: .02, side: THREE.DoubleSide });
  model.traverse(node => {
    if (!node.isMesh) return;
    meshes.push([node, node.material]);
    const vertices = node.geometry.attributes.position;
    const step = Math.max(1, Math.floor(vertices.count/7500));
    for (let i=0; i<vertices.count; i+=step) points.push(new THREE.Vector3().fromBufferAttribute(vertices,i).applyMatrix4(node.matrixWorld));
  });
  let framing = null;
  let verticalSpan = 1440;
  let paintedCenter = false;
  const sideCamera = working ? new THREE.OrthographicCamera(-1,1,1,-1,1,14000) : null;
  let detailActive = false;
  function showDetailArt(enabled) {
    flight?.resetPose();
    detailActive = Boolean(enabled && working);
    camera = detailActive ? sideCamera : galleryCamera;
    controls.object = camera;
    const original = element('original');
    const label = detailActive ? (working.reference_label || 'Original artwork') + ' · ' + working.label : 'Original artwork';
    if (!manualGlacier) original.src = detailActive ? working.image : 'media/r173-' + ship.image + '.png';
    original.alt = detailActive ? label + ' · ' + ship.name : ship.name + ' in the original concept';
    original.classList.toggle('registered-art', Boolean(!detailActive && study));
    element('art-label').textContent = label;
    element('study-detail').setAttribute('aria-pressed',String(detailActive));
    const url = new URL(location.href);
    if (detailActive) params.set('view','working'); else params.delete('view');
    url.search = params;
    if (url.href !== location.href) history.replaceState(null,'',url);
    updateLinks();
  }
  const draw = () => renderer.render(scene,flight?.lens() ?? camera);
  controls.addEventListener('change',draw);
  controls.addEventListener('start',() => {
    framing = null;
    renderer.domElement.style.clipPath = '';
  });
  function resize() {
    const w = Math.max(1,stage.clientWidth), h = Math.max(1,stage.clientHeight);
    renderer.setSize(w,h,false);
    flight?.resize();
    // Match the artwork's letterboxing at the fixed angle. Free orbit uses the full stage.
    if (detailActive && framing === 'detail' && !flight?.active) {
      const [l,t,r,b] = working.crop;
      const scale = Math.min(w/(r-l),h/(b-t));
      const marginX = Math.max(0,(w-(r-l)*scale)/2), marginY = Math.max(0,(h-(b-t)*scale)/2);
      renderer.domElement.style.clipPath = 'inset(' + marginY + 'px ' + marginX + 'px)';
    } else {
      renderer.domElement.style.clipPath = '';
    }
    if (!detailActive && fittedLens) {
      const span = Math.max(1152,1152*h/w);
      camera.aspect = w/h;
      camera.fov = THREE.MathUtils.radToDeg(2*Math.atan(span/(2*savedView.focal_px)));
      camera.clearViewOffset();
      if (paintedCenter) {
        const [cx,cy] = savedView.principal_xy;
        camera.setViewOffset(w,h,(512-cx)*h/span,(512-cy)*h/span,w,h);
      }
    } else {
      const half = verticalSpan/2;
      Object.assign(camera,{left:-half*w/h,right:half*w/h,top:half,bottom:-half});
    }
    camera.updateProjectionMatrix();
    draw();
  }
  function frame(view = 'gallery') {
    const straightView = view !== 'gallery';
    if (archStudy && straightView) {
      element('original').src = 'media/r244-glacier-' + view + '.png';
      element('original').classList.remove('registered-art');
      element('original').alt = 'Glacier Tongue ' + view + ' drawing';
      element('art-label').textContent = view === 'port' ? 'Port drawing' : 'Stern drawing';
    }
    if (!straightView && savedView) {
      const m = savedView.camera_to_world;
      const column = i => new THREE.Vector3(m[0][i],m[2][i],-m[1][i]);
      const dir = column(2).normalize();
      if (fittedLens) {
        paintedCenter = true;
        camera.up.copy(column(1)).normalize();
        camera.position.copy(column(3));
        controls.target.set(0,0,0);
        camera.zoom=1;
        camera.lookAt(controls.target);
        controls.update();
        framing='gallery';
        resize();
        return;
      }
      const [left,right,bottom,top] = savedView.frame;
      const aspect = stage.clientWidth / Math.max(1,stage.clientHeight);
      verticalSpan = Math.max(top-bottom,(right-left)/aspect);
      camera.up.copy(column(1)).normalize();
      camera.position.copy(column(3)).addScaledVector(column(0),(left+right)/2).addScaledVector(camera.up,(top+bottom)/2);
      controls.target.copy(camera.position).addScaledVector(dir,-2300);
      camera.zoom=1;
      camera.lookAt(controls.target);
      controls.update();
      framing='gallery';
      resize();
      return;
    }
    const bowDirection = manualGlacier ? [.7206,.1477,.6774] : ship.eye;
    let direction = bowDirection;
    if (view === 'stern') direction = archStudy ? [-1,0,0] : manualGlacier ? [0,0,-1] : [-1,.60,.68];
    if (view === 'port') direction = [0,0,-1];
    const dir = new THREE.Vector3(...direction).normalize();
    camera.up.set(0,1,0).applyAxisAngle(dir, THREE.MathUtils.degToRad(straightView ? 0 : ship.roll));
    const right = new THREE.Vector3().crossVectors(camera.up,dir).normalize();
    const up = new THREE.Vector3().crossVectors(dir,right).normalize();
    let minX=Infinity,maxX=-Infinity,minY=Infinity,maxY=-Infinity,minZ=Infinity,maxZ=-Infinity;
    for (const p of points) {
      const x=p.dot(right),y=p.dot(up),z=p.dot(dir);
      minX=Math.min(minX,x);maxX=Math.max(maxX,x);minY=Math.min(minY,y);maxY=Math.max(maxY,y);
      minZ=Math.min(minZ,z);maxZ=Math.max(maxZ,z);
    }
    const aspect = stage.clientWidth/Math.max(1,stage.clientHeight);
    const frameFill = manualGlacier ? .85 : .94;
    verticalSpan = Math.max((maxX-minX)/aspect,maxY-minY)/frameFill;
    const lift = straightView || manualGlacier ? 0 : ship.lift*verticalSpan;
    const center = right.multiplyScalar((maxX+minX)/2)
      .addScaledVector(up,(maxY+minY)/2-lift).addScaledVector(dir,(maxZ+minZ)/2);
    controls.target.copy(center);
    paintedCenter=false;
    if (fittedLens) resize();
    const distance = fittedLens ? verticalSpan/(2*Math.tan(THREE.MathUtils.degToRad(camera.fov)/2))+(maxZ-minZ)/2 : orthoDistance;
    camera.position.copy(center).addScaledVector(dir,distance);
    camera.zoom=1;
    camera.lookAt(center);
    controls.update();
    framing=view;
    resize();
  }
  function frameDetail() {
    const source = working.camera;
    const m = source.camera_to_world;
    const column = i => new THREE.Vector3(m[0][i],m[2][i],-m[1][i]);
    const right = column(0), up = column(1), back = column(2), eye = column(3);
    const [x,y,z] = working.focus;
    const depth = eye.clone().sub(new THREE.Vector3(x,z,-y)).dot(back);
    const [l,t,r,b] = working.crop;
    const [cx,cy] = source.image_size.map(value => value/2);
    const units = (source.frame[1]-source.frame[0])/source.image_size[0];
    controls.target.copy(eye).addScaledVector(back,-depth)
      .addScaledVector(right,((l+r)/2-cx)*units).addScaledVector(up,(cy-(t+b)/2)*units);
    verticalSpan = Math.max(b-t,(r-l)*stage.clientHeight/Math.max(1,stage.clientWidth))*units;
    paintedCenter = false;
    camera.up.copy(up);
    camera.zoom = 1;
    camera.position.copy(controls.target).addScaledVector(back,depth);
    camera.lookAt(controls.target);
    controls.update();
    framing = 'detail';
    resize();
  }
  if (working) {
    const button = element('study-detail');
    button.textContent = working.label;
    button.hidden = false;
    button.addEventListener('click',() => { showDetailArt(true); frameDetail(); });
  }
  element('reset').addEventListener('click',() => { showDetailArt(false); frame(); });
  element('stern').addEventListener('click',() => { showDetailArt(false); frame('stern'); });
  if (archStudy) {
    element('port').hidden=false;
    element('port').addEventListener('click',() => { showDetailArt(false); frame('port'); });
  }
  element('clay').addEventListener('click',() => {
    const enabled=element('clay').getAttribute('aria-pressed')!=='true';
    element('clay').setAttribute('aria-pressed',String(enabled));
    element('model-label').textContent=enabled?modelLabel+' · plain gray':modelLabel;
    for (const [mesh,finish] of meshes) mesh.material=enabled?clay:finish;
    draw();
  });
  stage.append(renderer.domElement);
  if (working && params.get('view') === 'working') { showDetailArt(true); frameDetail(); }
  else if (archStudy && ['port','stern'].includes(params.get('view'))) frame(params.get('view'));
  else frame();
  new ResizeObserver(()=>{ if(flight?.active) resize(); else if(framing === 'detail') frameDetail(); else if(framing===null) resize(); else frame(framing); }).observe(stage);
  element('fallback').hidden=true;
  flight=reviewFlight({canvas:renderer.domElement, stage, orbit:controls, model, draw,
    referenceControls:()=>camera, referenceLens:()=>camera,
    help:element('help'),flyButton:element('fly-mode'),orbitButton:element('orbit-mode'),
    resetButton:element('return-view'),touchPad:element('flight-pad')});
  element('return-view').addEventListener('click',()=>{if(detailActive)frameDetail();else frame();});
  element('model-actions').hidden=false;
  let mixer,playing=false,action;
  if(asset.animations.length) {
    mixer=new THREE.AnimationMixer(model);
    const select=element('turret-clip'),button=element('turret-play');
    select.hidden=false;button.hidden=false;
    for (const clip of asset.animations) select.add(new Option(clip.name,clip.name));
    const choose=()=>{action?.stop();action=mixer.clipAction(asset.animations.find(clip=>clip.name===select.value));action.reset().play();mixer.update(0);draw();};
    playing=!matchMedia('(prefers-reduced-motion: reduce)').matches;
    const label=()=>{button.textContent=playing?'Pause turrets':'Play turrets';button.setAttribute('aria-pressed',String(playing));};
    button.addEventListener('click',()=>{playing=!playing;label();});
    select.addEventListener('change',choose);
    const cycle=asset.animations.find(clip=>clip.name==='Cruise to combat');
    if(cycle) {
      for(const [id,seconds] of [['turret-cruise',0],['turret-deployed',6]]) {
        const stateButton=element(id);
        stateButton.hidden=false;
        stateButton.addEventListener('click',()=>{
          playing=false;
          select.value=cycle.name;
          choose();
          action.time=seconds;
          mixer.update(0);
          label();
          draw();
        });
      }
    }
    choose();label();
  }
  let last=performance.now();
  renderer.setAnimationLoop(now=>{
    const dt=Math.max(0,Math.min((now-last)/1000,.075));last=now;
    if(document.hidden)return;
    const moved=flight.update(dt);
    if(playing)mixer.update(dt);
    if(moved || playing)draw();
  });
}
startViewer().catch(error => {
  console.error('Could not open the ship model.',error);
  stage.querySelector('canvas')?.remove();
  element('fallback').hidden=false;
  element('views').hidden=true;
  element('help').textContent='Showing the rendered view. Download the model to rotate it in a 3D viewer.';
});
