// Report-only inspection study. Anchors are measurements on the 1600 x 900 shipyard still.
(() => {
  const root = document.getElementById('inspect77');
  if (!root || root.dataset.mode) return;
  const scene = root.querySelector('.scene');
  const again = root.querySelector('[data-again]');
  const modes = [...root.querySelectorAll('[data-mode]')];
  const style = document.createElement('style');
  style.textContent = `
    #inspect77 .modes { display:flex; flex-wrap:wrap; gap:6px; margin: .7em 0 }
    #inspect77 .modes button { font:inherit; padding:.35em .65em; border:1px solid #638598; border-radius:6px;
      color:inherit; background:transparent; cursor:pointer }
    #inspect77 .modes button[aria-pressed=true] { background:#b9f9fa; color:#05212c; border-color:#2b95ab }
    #inspect77 .modes button:disabled { opacity:.5; cursor:default }
    #inspect77 .scene { position:relative; isolation:isolate; container-type:inline-size; aspect-ratio:16/9;
      overflow:hidden; border-radius:9px; background:#041628; font:500 16px/1.2 system-ui,sans-serif }
    #inspect77 .scene img { display:block; width:100%; height:auto; max-height:none; margin:0; border:0;
      pointer-events:none; border-radius:0; padding:0 }
    #inspect77 .socket { position:absolute; transform:translate(-50%,-50%) rotate(var(--turn)); width:max(34px,var(--size));
      aspect-ratio:1; display:grid; place-items:center }
    #inspect77 .socket.open { z-index:2 }
    #inspect77 .mark { appearance:none; border:0; padding:0; margin:0; display:grid; place-items:center;
      width:100%; height:100%; min-width:0; min-height:0; background:none; border-radius:5%; box-shadow:none;
      color:#bdffff; cursor:help; touch-action:manipulation; transform:none }
    #inspect77 .mark:focus-visible { outline:3px solid #ffe9a4; outline-offset:2px }
    #inspect77 .plate { display:grid; place-items:center; width:max(24px,var(--size)); aspect-ratio:1;
      border-radius:9%; box-shadow:inset 0 0 0 .18cqw #102636,inset 0 0 0 .36cqw #7794aa,0 .12cqw .3cqw #031425;
      background:linear-gradient(150deg,#192e45,#061322 70%,#294258); pointer-events:none }
    #inspect77 .plate svg { width:82%; overflow:visible; filter:drop-shadow(0 0 .16cqw #72e8ffad) }
    #inspect77 .near .plate, #inspect77 .open .plate { color:white; background:#0c3b46 }
    #inspect77 .near .rim, #inspect77 .open .rim { stroke-width:3.5; stroke:#8effec; filter:drop-shadow(0 0 1px #00fbe3) }
    #inspect77 .held .rim { stroke:#ffda77 }
    #inspect77[data-mode=old] .plate { visibility:hidden }
    #inspect77 .leaf { position:absolute; left:93%; top:50%; transform:translateY(-50%);
      padding-left:2cqw; width:max-content; max-width:56cqw; box-sizing:border-box; text-align:left;
      font-size:clamp(11px,2.15cqw,24px); color:#c8f6ff; pointer-events:auto; cursor:default }
    #inspect77 .back .leaf { left:auto; right:93%; padding:0 2cqw 0 0 }
    #inspect77 .leaf::before { position:absolute; top:47%; left:0; right:0; height:8%;
      background:#e8b552; box-shadow:0 .23cqw #485870; content:""; z-index:-1 }
    #inspect77 .leaf span { display:block; background:linear-gradient(160deg,#233e56,#091927);
      border:.19cqw solid #89a3ba; border-left:.5cqw solid #ffcf75; padding:.46em .86em;
      box-shadow:0 .45cqw 1cqw #03102099; border-radius:.3cqw }
    #inspect77 .back .leaf span { border-right:.5cqw solid #ffcf75; border-left:.19cqw solid #89a3ba }
    #inspect77 .leaf strong { display:block; color:#fff2c9; font:700 1em/1.3 system-ui,sans-serif }
    #inspect77 .leaf[hidden] { display:none }
    #inspect77 .note { font-size:.92em }
  `;
  root.prepend(style);
  const reduce = matchMedia('(prefers-reduced-motion: reduce)');
  const parts = [
    [400,534,96,-7,'Recycler','Install recycler','1 supply per minute'],
    [1145,462,67,3,'Tank','Supply tank','Production paused'],
    [471,798,68,-9,'Return arrow','Return to station','View the whole base']
  ];
  let active, pinned, near, pulse;
  const slots = parts.map(([x,y,size,angle,name,title,detail],index) => {
    const slot = document.createElement('div');
    slot.className = x > 800 ? 'socket back' : 'socket';
    slot.style.cssText = `left:${x/16}%;top:${y/9}%;--turn:${angle}deg;--size:${size/16}cqw`;
    slot.innerHTML = `<button type="button" class="mark" aria-label="${name} information" aria-expanded="false"
        aria-controls="reader77-${index}" aria-pressed="false"><span class="plate" aria-hidden="true">
        <svg viewBox="0 0 40 40" fill="none" stroke="currentColor">
        <circle class="rim" cx="20" cy="20" r="17" stroke-width="2.5"/>
        <g fill="currentColor" stroke="none"><circle cx="20" cy="11.6" r="2.8"/>
        <path d="M15.5 17 H22.5 V27 H25 V29.5 H15 V27 H17.5 V19.5 H15.5 Z"/></g></svg></span></button>
      <div class="leaf" id="reader77-${index}" hidden><span><strong>${title}</strong>${detail}</span></div>`;
    const button = slot.querySelector('button');
    const leaf = slot.querySelector('.leaf');
    const item = {slot,button,leaf,x,y};
    slot.addEventListener('pointerenter', e => { if (e.pointerType !== 'touch' && !pinned) show(item); });
    slot.addEventListener('pointerleave', () => {
      if (active === item && !pinned && !button.matches(':focus-visible')) show(null);
    });
    button.addEventListener('focus', () => { if (button.matches(':focus-visible')) show(item); });
    button.addEventListener('blur', () => { if (active === item && !pinned) show(null); });
    button.addEventListener('click', () => show(pinned === item ? null : item,true));
    scene.append(slot);
    return item;
  });

  function show(item, hold=false) {
    pulse?.cancel();
    pinned = hold ? item : null;
    active = item;
    for (const s of slots) {
      s.leaf.hidden = item !== s;
      s.slot.classList.toggle('open', item === s);
      s.slot.classList.toggle('held', pinned === s);
      s.button.setAttribute('aria-expanded', String(item === s));
      s.button.setAttribute('aria-pressed', String(pinned === s));
    }
  }

  function invite(item) {
    pulse?.cancel();
    if (!item || reduce.matches || root.dataset.mode === 'old' || active) return;
    pulse = item.slot.querySelector('.rim').animate([
      {strokeWidth:2.5, filter:'none'},
      {strokeWidth:4.2, stroke:'#fff', filter:'drop-shadow(0 0 3px #3ffffa)', offset:.4},
      {strokeWidth:2.5, filter:'none'}
    ], {duration:950, easing:'ease-in-out'});
  }

  function approach(item) {
    if (near === item) return;
    near?.slot.classList.remove('near');
    near = item;
    near?.slot.classList.add('near');
    invite(item);
  }

  scene.addEventListener('pointermove', e => {
    if (pinned || e.pointerType === 'touch') return;
    const box = scene.getBoundingClientRect();
    const x = (e.clientX-box.left)*1600/box.width, y = (e.clientY-box.top)*900/box.height;
    let closest = null, range = 225;
    for (const s of slots) {
      const d = Math.hypot(s.x-x, s.y-y);
      if (d < range) { range = d; closest = s; }
    }
    approach(closest);
  });
  scene.addEventListener('pointerleave', () => approach(null));
  document.addEventListener('pointerdown', e => {
    if (active && !active.slot.contains(e.target)) show(null);
  });
  document.addEventListener('keydown', e => {
    if (e.key === 'Escape' && active) show(null);
  });
  root.addEventListener('focusout', e => {
    if (e.relatedTarget && !scene.contains(e.relatedTarget)) show(null);
  });

  function mode(value) {
    show(null);
    approach(null);
    root.dataset.mode = value;
    modes.forEach(b => b.setAttribute('aria-pressed', String(b.dataset.mode === value)));
    again.disabled = value === 'old' || reduce.matches;
  }
  modes.forEach(b => b.addEventListener('click', () => { mode(b.dataset.mode); invite(slots[0]); }));
  again.addEventListener('click', () => { show(null); invite(slots[0]); });
  reduce.addEventListener('change', () => mode(root.dataset.mode));
  mode('new');
  const firstLook = new IntersectionObserver(entries => {
    if (entries.some(entry => entry.isIntersecting && entry.intersectionRatio >= .5) && !document.hidden) {
      invite(slots[0]);
      firstLook.disconnect();
    }
  }, {threshold:.5});
  firstLook.observe(scene);
  document.addEventListener('visibilitychange', () => {
    if (!document.hidden && scene.getBoundingClientRect().bottom > 0 &&
        scene.getBoundingClientRect().top < innerHeight) {
      invite(slots[0]);
      firstLook.disconnect();
    }
  }, {once:true});
})();
