// Local, turn-based encounter study. No timer, game save, network or profile access.
(() => {
    "use strict";
    const hulls = [
        // Trial costs are paid in delivered crates. Each hull has one starting fit per trip.
        {name:"Cutter", price:4, hp:8, shield:4, wing:2, armor:0, ammo:4, kits:3, hold:10},
        {name:"Corvette", price:8, hp:11, shield:5, wing:3, armor:1, ammo:5, kits:4, hold:15},
        {name:"Frigate", price:16, hp:14, shield:7, wing:4, armor:2, ammo:7, kits:5, hold:22},
        {name:"Research battleship", price:30, hp:20, shield:10, wing:5, armor:4, ammo:9, kits:6, hold:32}
    ];
    const systems = ["Telom", "Mira", "Vela", "Corin", "Rasal"];
    const fits = ["Balanced", "Repairs", "Cargo"];
    const classes = ["scout", "gunship", "corvette", "frigate"];
    const total = a => a.reduce((v,n)=>v+n,0);
    function wave(danger, number) {
        const level = danger + number - 1;
        const groups = [5+(level-1)%3, Math.min(3,level-1),
            Math.min(3,Math.max(0,level-2)), Math.max(0,Math.floor((level-3)/2))];
        // Split the group into two passes. Heavier hulls remain for the second pass.
        const contacts = groups.flatMap((n,i)=>Array(n).fill(i));
        return {number, groups, contacts, power:2+level*2};
    }
    function fitFor(tier, fit) {
        const h = hulls[tier];
        return {...h, kits:h.kits+[0,2,-1][fit], hold:h.hold+[0,-2,4][fit]};
    }
    function start() {
        return {stock:0, fleet:[1,0,0,0], unlocked:0, tier:0, danger:1, fit:0,
            losses:0, trips:0, run:null, result:null, message:""};
    }
    const cargo = r => r.ore+r.salvage;
    const room = r => r.limit.hold-cargo(r);
    const mining = danger => Math.ceil(danger/2);
    const scoop = r => Math.min(r.field,2+r.tier,room(r));
    const incoming = r => wave(r.danger,r.number+(r.breaks ? 1 : 0));
    const remaining = r => {
        const c=incoming(r).contacts;
        return r.pass ? c.slice(Math.ceil(c.length/2)) : c;
    };
    function damage(r, leaving=false) {
        if (r.breaks) return 0;
        const cover = r.limit.armor + Number(r.wing>0) + Number(r.ammo>0);
        const hit = Math.max(1,incoming(r).power - cover);
        return leaving ? Math.ceil(hit*0.65) : hit;
    }
    function launch(s) {
        const {tier,danger,fit}=s;
        const limit=fitFor(tier,fit);
        s.fleet[tier]--;
        s.result=null;
        s.run={tier,danger,limit,number:1,pass:0,breaks:0,ticks:0,field:0,ore:0,salvage:0,
            hp:limit.hp,shield:limit.shield,wing:limit.wing,ammo:limit.ammo,kits:limit.kits};
        s.message="Wave 1 on approach. Mining crew deployed.";
    }
    function finish(s, lost) {
        const r=s.run;
        const n=cargo(r);
        s.result={lost, tier:r.tier, cleared:r.number-Number(!r.breaks), ore:r.ore, salvage:r.salvage, left:r.field};
        if (lost) {
            s.losses++;
            s.message=r.limit.name+" lost with "+n+" crates. Stored cargo stayed safe.";
            if (!s.fleet[s.tier]) s.tier=Math.max(0,s.fleet.findLastIndex(v=>v>0));
        } else {
            s.trips++;
            s.stock+=n;
            s.fleet[r.tier]++;
            s.message=r.limit.name+" home. Secured "+n+" crates. Crew refitted the ship.";
        }
        s.run=null;
    }
    function dock(s,id) {
        const n=Number(id.slice(-1));
        if (/^risk[1-5]$/.test(id)) s.danger=n;
        else if (/^fit[0-2]$/.test(id)) s.fit=n;
        else if (/^pick[0-3]$/.test(id) && s.fleet[n]) s.tier=n;
        else if (/^build[0-3]$/.test(id) && n<=s.unlocked+1 && s.stock>=hulls[n].price) {
            s.stock-=hulls[n].price;
            s.fleet[n]++;
            s.tier=n;
            s.unlocked=Math.max(s.unlocked,n);
            s.message=hulls[n].name+" built and selected.";
        } else if (id==="work" && !total(s.fleet) && s.stock<hulls[0].price) {
            s.stock+=2;
            s.message="Dock crew recovered two crates of scrap.";
        } else if (id==="launch" && s.fleet[s.tier]>0) launch(s);
    }
    const repairs={hp:4, wing:3, shield:5, ammo:3};
    function allowed(r,id) {
        if (id==="exit") return true;
        if (id==="salvage") return scoop(r)>0;
        if (id==="fight") return !r.breaks;
        if (id==="wait") return !!r.breaks;
        return Object.hasOwn(repairs,id) && r.breaks>0 && r.kits>0 && r[id]<r.limit[id];
    }
    function act(s,id) {
        if (id==="reset") return start();
        const r=s.run;
        if (!r) { dock(s,id); return s; }
        if (!allowed(r,id)) return s;
        const exit=id==="exit", combat=!r.breaks;
        const notes=[];
        if (combat) {
            const hit=damage(r,exit);
            r.hp-=Math.max(0,hit-r.shield);
            r.shield=Math.max(0,r.shield-hit);
            r.ammo=Math.max(0,r.ammo-1);
            r.wing=Math.max(0,r.wing-1);
            if (r.hp<=0) { finish(s,true); return s; }
            notes.push(hit+" damage.");
        }
        if (exit) { finish(s,false); return s; }
        if (id==="salvage") {
            const n=scoop(r);
            r.salvage+=n;
            r.field-=n;
            notes.push("Recovered "+n+" wreck crate"+(n===1?".":"s."));
        } else if (Object.hasOwn(repairs,id)) {
            r[id]=Math.min(r.limit[id],r[id]+repairs[id]);
            r.kits--;
            notes.push("Service complete.");
        }
        // A mining delivery every minute, starting on the first pass. No pickup during escape.
        if (r.ticks++%2===0 && room(r)) {
            const n=Math.min(room(r),mining(r.danger));
            r.ore+=n;
            notes.push("Mined "+n+".");
        }
        if (combat) {
            const contacts=remaining(r);
            const destroyed=r.pass ? contacts : contacts.slice(0,Math.ceil(contacts.length/2));
            r.field+=total(destroyed.map(i=>[1,2,4,8][i]));
            notes.push(destroyed.length+" ships down.");
            if (++r.pass===2) {
                r.pass=0;
                r.breaks=4;
                notes.push("Wave "+r.number+" clear.");
            }
        } else if (--r.breaks===0) {
            r.number++;
            notes.push("Wave "+r.number+" arrived.");
        }
        s.message=notes.join(" ");
        return s;
    }
    if (typeof module!=="undefined" && module.exports)
        module.exports={start,act,hulls,wave,remaining,damage,allowed,cargo,scoop,fitFor};
    if (typeof document==="undefined") return;
    const panel=document.getElementById("waves66");
    if (!panel || panel.closest("#history")) return;
    const root=panel.attachShadow({mode:"open"});
    let state=start();
    const style=`
        :host{display:block;margin:16px 0;color:#dce9f5;font:14px/1.42 system-ui,sans-serif;font-variant-numeric:tabular-nums}
        *{box-sizing:border-box} h2,h3,p{margin:0} h2{font-size:22px;letter-spacing:-.03em;color:#fff}h3{font-size:16px}
        .deck{background:#081727;border:1px solid #274862;border-radius:15px;overflow:hidden;container-type:inline-size}
        .row,header,footer,.buy,.actions{display:flex;align-items:center;justify-content:space-between;gap:7px;flex-wrap:wrap}
        header,footer{background:#0f2337;padding:12px 16px}
        small,.muted{color:#a8c2d7;font-size:12px} .eyebrow{text-transform:uppercase;font-size:10px;letter-spacing:.17em;font-weight:750;color:#85b7d9}
        .main{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:20px;padding:16px}
        .stack{display:flex;flex-direction:column;gap:10px;min-width:0}
        .bright{color:#77f3d4}.warn{color:#ffca75}.red{color:#ffa098}
        .line{padding:9px 0;border-top:1px solid #274057}
        button{cursor:pointer;border:1px solid #395975;border-radius:7px;padding:9px 10px;color:#dfedff;background:#132b43;font:650 13px/1.3 system-ui}
        button:focus-visible{outline:2px solid #ffcf84;outline-offset:2px}
        button:hover:enabled{border-color:#a2d4ff;background:#214564}
        button[aria-pressed=true]{background:#133f45;color:#81f8d6;border-color:#57cfba}
        button:disabled{opacity:.5;cursor:default}
        .go{width:100%;padding:13px 9px;font-size:15px}
        .go:enabled{color:#052625;background:#65e8c6;border-color:#a4ffea}
        .go:hover:enabled{background:#abffe7}
        .danger:enabled{background:#542a36;color:#ffc2b0;border-color:#da817a}
        .actions{flex-wrap:nowrap}.actions button{flex:1;padding:10px 4px}
        .grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:7px}
        .notice{background:#132b3d;color:#c8e9ff;padding:10px 16px;font-size:13px}
        .alert{background:#3b2730;color:#ffc2ae}
        .buy{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:6px}
        .buy button:first-child{text-align:left}.buy button:last-child{min-width:90px}
        .scope{position:relative;background:#0a1a2d;border-radius:10px;overflow:hidden;border:1px solid #29516e}
        svg{width:100%;display:block;max-height:205px}
        .scope section{padding:9px 12px;background:#10283c}
        .meter{background:#233e54;height:6px;border-radius:9px;overflow:hidden;margin-top:5px}
        .meter i{height:100%;display:block;background:currentColor}
        .readout{font-size:13px}.readout b{font-variant-numeric:tabular-nums}
        .inset{border-left:2px solid #6085a6;padding:3px 0 3px 10px}
        .brief{font-size:13px;color:#c2d9ed}.phase{font-size:20px;font-weight:700}
        @container (max-width:620px){.main{grid-template-columns:1fr;gap:14px;padding:12px}
        header,footer{padding:10px 12px}svg{max-height:152px}h2{font-size:19px}.stack{gap:8px}}
        @container (max-width:340px){.actions button,.buy button,.grid button{font-size:12px}.buy button{padding:8px 6px}}
    `;
    const button=(id,label,disabled=false,cls="",pressed)=>`<button type="button" data-id="${id}" class="${cls}"${disabled?" disabled":""}${pressed===undefined?"":' aria-pressed="'+pressed+'"'}>${label}</button>`;
    const time=seconds=>Math.floor(seconds/60)+":"+String(seconds%60).padStart(2,"0");
    const count=(n,noun)=>n+" "+noun+(n===1?"":"s");
    const group=c=>classes.map((name,i)=>c.includes(i)?count(c.filter(v=>v===i).length,name):"").filter(Boolean).join(" · ");
    const meter=(label,n,max,cls)=>`<div class="readout ${cls}"><div class="row">${label}<b>${n} / ${max}</b></div>
        <div class="meter"><i style="width:${100*n/max}%"></i></div></div>`;

    // Show the remaining attackers, or the entire predicted group during the service window.
    function scope(tier,c,preview) {
        const stars=Array.from({length:67},(_,i)=>`<circle cx="${(i*157)%408}" cy="${(i*47)%213}" r="${.45+i%4/4}" fill="#c2e3ff" opacity="${.15+i%5*.14}"/>`).join("");
        const marks=c.map((kind,i)=>{
            const rows=Math.min(5,Math.ceil(c.length/2));
            const cols=Math.ceil(c.length/rows);
            const col=Math.floor(i/rows);
            const row=i%rows;
            const inCol=Math.min(rows,c.length-col*rows);
            const x=270+(col-(cols-1)/2)*52+Math.abs(row-(inCol-1)/2)*9;
            const y=102+(row-(inCol-1)/2)*35;
            const paths=["M-8 0L6 -6 3 0 6 6Z","M-10 0L6 -8 8 -3 4 0 8 3 6 8Z",
                "M-13 0L-4 -6 9 -8 6 0 9 8 -4 6Z","M-16 0L-6 -8 6 -9 12 -6 12 6 6 9 -6 8Z"];
            return `<path transform="translate(${x} ${y})" d="${paths[kind]}"/>`;
        }).join("");
        return `<div class="scope"><svg viewBox="0 0 408 206" aria-hidden="true">
        <defs><radialGradient id="planet66" cx=".61" cy=".1" r=".68">
        <stop stop-color="#5cf6ed"/><stop offset=".22" stop-color="#337d9e"/><stop offset=".56" stop-color="#183957"/><stop offset="1" stop-color="#091727"/></radialGradient>
        <linearGradient id="metal66" x2="0" y2="1"><stop stop-color="#def6ff"/><stop offset=".54" stop-color="#568cb4"/><stop offset="1" stop-color="#254363"/></linearGradient></defs>
        ${stars}<circle cx="19" cy="288" r="158" fill="url(#planet66)" stroke="#69dadb" stroke-width="2"/>
        <g fill="none" stroke="#679cc9" opacity=".23"><circle cx="99" cy="102" r="62"/><circle cx="99" cy="102" r="107"/>
        <circle cx="99" cy="102" r="164"/><path d="M0 102H408 M99 0V206" stroke-dasharray="3 6"/></g>
        <g transform="translate(99 102) scale(${.68+tier*.19})" stroke="#a8f4ff" stroke-width="1.3" fill="url(#metal66)">
        <path d="M-37 -12L-50 -32 -17 -29 27 -13 54 0 27 13 -17 29 -50 32 -37 12Z"/>
        <path d="M-40 -13H13L50 0 13 13H-40Z" fill="#174266"/>
        <path d="M-26 -7H12L32 0 12 7H-26Z"/>
        <path d="M-47 -21V-29 M-47 21V29 M-41 -9V9" stroke="#70fdff" stroke-width="5"/>
        </g><g fill="${preview?"#ffbf72":"#ff8b85"}" stroke="#ffe2bf" stroke-width="1">${marks}</g></svg>
        <section><div class="eyebrow">${preview?"Incoming":"Hostile"} · ${count(c.length,"ship")}</div>
        <b class="${preview?"warn":"red"}">${group(c)}</b></section></div>`;
    }
    function dockView(s) {
        const h=fitFor(s.tier,s.fit), ready=s.fleet[s.tier]>0;
        const first=wave(s.danger,1), second=wave(s.danger,2);
        return `<div class="main"><section class="stack">
            <div class="row"><h3>${systems[s.danger-1]} · Planet II</h3><b class="warn">Danger ${s.danger} / 5</b></div>
            <div class="actions" role="group" aria-label="System danger">${systems.map((_,i)=>button("risk"+(i+1),i+1,false,"",s.danger===i+1)).join("")}</div>
            ${scope(s.tier,first.contacts,true)}
            <div class="brief"><b>Wave 1</b> above · ${count(mining(s.danger),"mining crate")} per minute</div>
            <div class="inset"><div class="eyebrow">Wave 2 · ${second.contacts.length} ships</div>${group(second.contacts)}</div>
        </section><section class="stack">
            <div class="row"><h3>Shipyard</h3><small>Build with secured crates</small></div>
            ${hulls.map((item,i)=>{
                const locked=i>s.unlocked+1;
                return `<div class="buy">${button("pick"+i,item.name+(s.fleet[i]?" × "+s.fleet[i]:""),!s.fleet[i],"",s.tier===i && ready)}
                    ${button("build"+i,(locked?"Locked":"Build")+" · "+item.price,locked||s.stock<item.price)}</div>`;
            }).join("")}
            ${!ready && s.stock<4 ? button("work","Dock work · Recover 2 crates") : ""}
            <small>${s.unlocked<3 ? (!ready?"Rebuild your cutter or choose an unlocked hull.":"Build a "+hulls[s.unlocked+1].name.toLowerCase()+" next. Keep earlier ships as spares.") : "All four hull classes unlocked."}</small>
            <div class="row line"><h3>${ready?h.name:"Empty berth"}</h3><b class="bright">${h.hold} crate spaces</b></div>
            <div class="actions">${fits.map((name,i)=>button("fit"+i,name,!ready,"",i===s.fit)).join("")}</div>
            <div class="brief">${h.hp} hull · ${h.shield} shield · ${h.armor} armor<br>
            ${h.wing} fighter strength · ${h.ammo} volleys · ${h.kits} service kits</div>
            ${button("launch",ready?"Launch into wave 1":"Build a replacement",!ready,"go")}
        </section></div>`;
    }
    function orbitView(s,r) {
        const rest=r.breaks>0, h=r.limit, next=wave(r.danger,r.number+1);
        const hit=damage(r), jump=damage(r,true);
        const harm=n=>n>=r.hp+r.shield?"Ship loss":n+" damage";
        const timed=r.ticks%2 ? "1:00" : "0:30";
        const tick=rest ? time(30*r.breaks) : "Pass "+(r.pass+1)+" / 2";
        const phase=rest ? "Until wave "+next.number : "Wave "+r.number;
        const service=(id,label)=>button(id,label+" +"+Math.min(repairs[id],h[id]-r[id]),!allowed(r,id));
        return `<div class="main"><section class="stack">
            <div class="row"><h3>${phase}</h3><b class="phase ${rest?"bright":"warn"}">${tick}</b></div>
            ${scope(r.tier,remaining(r),rest)}
            <div class="grid">
            ${meter("Shield",r.shield,h.shield,"bright")}${meter("Hull",r.hp,h.hp,r.hp<=4?"red":"")}
            ${meter("Fighters",r.wing,h.wing,"")}${meter("Volleys",r.ammo,h.ammo,"")}
            </div>
            ${meter("Crates aboard",cargo(r),h.hold,"warn")}
            <div class="brief">${r.ore} mined · ${r.salvage} salvaged · ${r.field} left in wrecks</div>
            <small>${room(r)?"Mining delivery in "+timed+" · Up to "+count(mining(r.danger),"crate"):"Hold full. All cargo remains at risk."}</small>
        </section><section class="stack">
            <div class="row"><h3>${rest?"Service window":"Under fire"}</h3><b class="bright">${count(r.kits,"kit")}</b></div>
            ${rest ? `<p class="brief">Each order takes 30 seconds. Repairs use one kit. Mining continues during service.</p>
              <div class="grid">${service("hp","Repair hull")}${service("wing","Fix fighters")}${service("shield","Shield")}${service("ammo","Reload")}</div>
              <div class="inset"><b class="warn">Next hit · ${harm(damage({...r,number:next.number,breaks:0}))}</b>
              <div class="brief">Forecast uses current defenses.</div></div>` :
              `<p class="brief">Your crew fights automatically. Each 30 seconds costs up to one volley and one fighter strength.</p>
              <div class="inset"><div class="eyebrow">Wave ${next.number} · After 2:00 of service</div>${group(next.contacts)}</div>
              <b class="${hit>=r.hp+r.shield?"red":"warn"}">Next hit · ${harm(hit)}</b>
              <small>Shields absorb hits first. Surviving fighters and loaded turrets each block one damage.</small>`}
            ${rest ? button("wait","Wait 30 seconds"+(r.breaks===1?" · Start next wave":"")) : button("fight","Fight for 30 seconds")}
            ${button("salvage",scoop(r) ? (rest?"Salvage":"Fight and salvage")+" · +"+count(scoop(r),"crate") : room(r)?"No wrecks in reach":"Hold full",!allowed(r,"salvage"))}
            ${button("exit","Extract now · "+(rest?"Clear route":harm(jump)),false,"go "+(jump>=r.hp+r.shield?"danger":""))}
            <small>${rest?"Leave before the clock runs out to avoid enemy fire.":"Your ship takes one parting hit during escape."}
            Only cargo already aboard can come home.</small>
        </section></div>`;
    }
    function render() {
        const s=state,r=s.run,out=s.result;
        const note=s.message ? `<div class="notice ${out?.lost?"alert":""}">${s.message}
          ${out?`<div class="brief">Last trip · ${count(out.cleared,"wave")} cleared · ${out.ore} mined · ${out.salvage} salvaged · ${out.left} left in wrecks</div>`:""}</div>` : "";
        root.innerHTML=`<style>${style}</style><div class="deck">
          <header><div><div class="eyebrow">${r?systems[r.danger-1]+" · Orbit "+time(r.ticks*30):"Saeruis · Home base"}</div>
          <h2>${r?r.limit.name:"Plan an expedition"}</h2></div>
          <div><b class="bright">${count(s.stock,"crate")} safe</b><br><small>${s.trips} returns · ${s.losses} lost</small></div></header>
          <div role="status" aria-live="polite">${note}</div>${r?orbitView(s,r):dockView(s)}
          <footer><small>Time moves only on orders. Reloading resets the trial.</small>${button("reset","Reset trial")}</footer></div>`;
    }
    root.addEventListener("click",event=>{
        const b=event.target.closest("button[data-id]");
        if (!b || b.disabled) return;
        const id=b.dataset.id;
        state=act(state,id);
        render();
        root.querySelector('button[data-id="'+id+'"]:enabled')?.focus({preventScroll:true});
    });
    render();
})();
