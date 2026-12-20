// A disposable planning exercise. No game state, input hooks or network access.
(() => {
    "use strict";
    const waves = [2, 3, 4, 6, 8, 12];
    const capacity = 10;
    const start = () => ({
        guards: 2, siege: false, wing: false, order: "hold", locked: "",
        hull: 8, shield: 4, wave: 0, cargo: 2, lost: 0, home: 0, end: "", log: ""
    });

    // Order selection is a preview until the next wave. Occupiers remain at the foundry.
    function forecast(s) {
        if (s.end || s.wave >= waves.length) return null;
        const pact = s.order === "pact", taking = s.order === "take" && !s.locked;
        const incoming = waves[s.wave] + Number(s.order === "take");
        const hit = Math.max(0, incoming - (s.wing ? 0 : 2));
        const pressure = s.order === "hold" ? s.wave + 1 : 0;
        const strength = s.guards + (s.wing ? 2 : 0);
        const repelled = strength < pressure;
        const lost = repelled && s.guards > 0 ? 1 : 0;
        const harvest = Math.min(capacity - s.cargo, taking || repelled ? 0 : pact ? 1 : s.locked === "take" ? 3 : 2);
        const hull = Math.max(0, s.hull - Math.max(0, hit - s.shield));
        return {incoming, hit, pressure, strength, repelled, lost, harvest, taking, hull,
            shield: Math.max(0, s.shield - hit)};
    }

    function act(s, action) {
        if (action === "reset") return start();
        if (s.end) return s;
        if (action === "leave") return {...s, end: "safe", home: s.cargo, cargo: 0,
            log: "The shuttle recovered the surviving robots. The ship reached port."};
        if (["more", "less", "siege"].includes(action)) {
            if (s.wave) return s;
            const guards = s.guards + Number(action === "more") - Number(action === "less");
            const siege = action === "siege" ? !s.siege : s.siege;
            const kits = 4 - guards - 2 * Number(siege);
            if (guards < 0 || kits < 0) return s;
            return {...s, guards, siege, shield: 2 * kits, order: !siege && s.order === "take" ? "hold" : s.order};
        }
        if (["pact", "hold", "take"].includes(action)) {
            if (s.locked || (action === "take" && !s.siege) || (action === "pact" && s.wave)) return s;
            return {...s, order: action, wing: action === "hold" && s.wing};
        }
        if (action === "wing" && s.order === "hold") return {...s, wing: !s.wing};
        const f = forecast(s);
        if (!f || action !== "fight") return s;
        const next = {...s, wave:s.wave + 1, hull:f.hull, shield:f.shield};
        if (!f.hull) return {...next, end:"lost", cargo:0, log:"Your ship fell before pickup. All cargo and deployed robots were lost."};
        next.locked = s.order === "hold" ? "" : s.order;
        next.guards -= f.lost;
        next.lost += f.lost;
        next.cargo += f.harvest;
        next.log = f.taking ? "Your assault squads took the foundry. Local forces called for orbital support." :
            f.repelled ? (f.lost ? "The line broke. One guard squad fell. No pickup." : "Miners retreated to the landing pad empty.") :
            f.harvest === 0 ? "Hold full. The shuttle left the surplus below." :
            s.order === "pact" ? "One crate aboard. The city got its share for the sea walls." :
            (s.order === "take" ? "Foundry occupied. " : "The line held. ") + "+" + f.harvest + " aboard.";
        return next;
    }

    if (typeof module !== "undefined" && module.exports) {
        module.exports = {start, forecast, act, waves};
        return;
    }
    const root = document.getElementById("shore85");
    if (!root) return;
    let s = start();
    const css = `<style>
    #shore85 {--sea:#75e5ed;--sand:#ffca73;--edge:#305269;background:#071727;color:#e5f4fc;border-radius:18px;overflow:hidden;margin:1rem 0;line-height:1.4;font:normal 15px/1.45 system-ui,sans-serif;isolation:isolate}
    #shore85 * {box-sizing:border-box}
    #shore85 .view{width:100%;display:block;height:auto}
    #shore85 .decks{padding:clamp(12px,3vw,24px);display:grid;gap:13px}
    #shore85 .row{display:flex;gap:7px;align-items:center;flex-wrap:wrap}
    #shore85 .read{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px;background:#10283b;padding:12px 16px}
    #shore85 .meter{height:7px;display:flex;gap:2px;margin-top:7px}
    #shore85 .meter b{height:100%;background:#355067;flex:1}
    #shore85 button{all:revert;box-sizing:border-box;cursor:pointer;border-radius:9px;border:1px solid #47758d;background:#0c2438;color:#ebf5fb;font:600 14px/1.4 system-ui,sans-serif;padding:9px 13px;min-height:42px}
    #shore85 button:not(:disabled):hover{border-color:white}
    #shore85 button:focus-visible{outline:3px solid #ffcd78;outline-offset:2px}
    #shore85 button[aria-pressed=true],#shore85 button.go{background:var(--sea);color:#051623}
    #shore85 button.out{color:var(--sand);border-color:var(--sand)}
    #shore85 button:disabled{opacity:.46;cursor:default}
    #shore85 .detail{font-size:14px;color:#bfd5e5}
    #shore85 .status{border-left:3px solid var(--sea);padding:4px 12px;background:#0c2032}
    #shore85 strong{color:var(--sea)}
    #shore85 .warn{color:#ffc277}
    @media(max-width:520px){#shore85 .read{grid-template-columns:1fr 1fr}#shore85 .decks{gap:10px}#shore85 button{font-size:13px;padding:8px}}
    </style>`;
    const burst = (x,y,r,fill) => `<path transform="translate(${x} ${y}) scale(${r})" fill="${fill}" d="M0 -1 L.19 -.26 1 0 .19 .26 0 1 -.19 .26 -1 0 -.19 -.26Z"/>`;
    function chart(f) {
        const blue="#71edfa", gold="#fec16d", red="#fe8974";
        const tower = (x,y,h,color) => `<g transform="translate(${x} ${y})"><path d="M-13 0v-${h}l13 -7 13 7v${h}l-13 7Z" fill="#244966" stroke="#5e8ca8"/><path d="M0 7v-${h}l13 -7v${h}Z" fill="#0d263c"/><path d="M-10 ${4-h}l10 5 10 -5 M-10 ${12-h}l10 5 10 -5" fill="none" stroke="${color}" stroke-width="3"/></g>`;
        const robot = (x,y,color) => `<g transform="translate(${x} ${y})" fill="#102538" stroke="${color}" stroke-width="2"><path d="M-9 9v-9h18v9M0 -13v-6"/><rect x="-11" y="-13" width="22" height="14" rx="4"/><path d="M-6 -6H6" stroke-width="4"/></g>`;
        const wingY=s.wing ? 186 : 85, wingX=s.wing ? 263 : 160;
        const unit = (x,y) => `<path transform="translate(${x} ${y})" fill="${blue}" d="M22 0L-12 -12 -4 -2 -14 4 -12 10Z"/>`;
        const wave = f ? "Wave "+(s.wave+1)+"  ·  "+f.incoming+" fire" : s.end==="safe" ? "At home" : "Signal lost";
        const flag = s.locked==="take" ? blue : s.order==="pact" ? gold : red;
        return `<svg viewBox="0 0 800 355" class="view" role="img" aria-label="Salt Reach. The mine and the island foundry.">
        <defs><linearGradient id="s85" x2="0" y2="1"><stop stop-color="#030b18"/><stop offset=".42" stop-color="#153654"/><stop offset=".5" stop-color="#27839b"/><stop offset="1" stop-color="#0b2946"/></linearGradient></defs>
        <path fill="url(#s85)" d="M0 0H800V355H0Z"/>
        ${Array.from({length:58},(_,i)=>burst((i*251)%799,(i*i*31)%143,1+i%3,"#9ac9d4")).join("")}
        <path d="M0 176Q365 104 800 171" stroke="#a4efff" opacity=".8" fill="none" stroke-width="3"/>
        <g stroke="#72d6e0" stroke-dasharray="2 5" fill="none"><path d="M190 75Q369 90 326 236"/><path d="M305 250Q453 330 612 245"/></g>
        <path fill="#1d5165" stroke="#76c1bb" stroke-width="3" d="M0 258l78 -49 110 14 54 -22 119 16 70 46 -90 39 -134 -23 -116 25 -91 -24Z"/>
        <path fill="#183b52" stroke="#67b3bd" stroke-width="3" d="M490 250l76 -43 120 -20 114 43v48l-146 23 -88 -12Z"/>
        ${[0,1,2,3,4].map(i=>tower(552+i*41,236+12*(i%2),[40,62,85,42,59][i],flag)).join("")}
        ${tower(617,265,49,flag)}${tower(667,267,57,flag)}
        <g fill="#90e9ea" stroke="#cef9fa"><path d="M92 249L114 170l14 43 24 -16 -10 60Z"/><path d="M174 250l-8 -38 20 -30 12 70Z"/></g>
        ${tower(255,252,39,gold)}${tower(292,267,49,gold)}
        ${f ? `<g fill="#486f87" stroke="#a4eeff" stroke-width="2"><path d="M70 66l30 -12 24 -21 52 13 41 1 57 22 -106 17 -64 -6Z"/><path d="M117 58l108 5 -52 8 -64 -5Z" fill="#92ebf4"/><path d="M71 62H35m38 11H44" stroke-width="5"/></g>
        ${unit(wingX,wingY+16)}${unit(wingX+48,wingY)}
        ${Array.from({length:s.guards},(_,i)=>robot(340+i*32,252+i%2*12,blue)).join("")}
        ${s.siege ? [0,1].map(i=>robot((s.order==="take"?552:184)+i*31,272,gold)).join(""):""}
        ${Array.from({length:Math.min(6,s.wave+1)},(_,i)=>`<path transform="translate(${728-i*44},87)" d="M15 -10L-15 0 15 10 5 0Z" fill="${red}"/>`).join("")}` : ""}
        <g fill="white" font-family="system-ui,sans-serif" font-size="23" font-weight="600"><text x="23" y="332">Salt Reach</text><text x="253" y="332">Mine</text><text x="540" y="332">${s.locked==="take"?"Occupied":"City foundry"}</text><text text-anchor="end" x="770" y="45">${wave}</text></g></svg>`;
    }
    const btn = (id, label, on, disabled=false, cls="") =>
        `<button type="button" class="${cls}" data-ore="${id}"${on===null?"":' aria-pressed="'+on+'"'}${disabled?" disabled":""}>${label}</button>`;
    const meter = (title,n,max,color) => `<div>${title} <b>${n}/${max}</b><div class="meter" aria-hidden="true">${Array.from({length:max},(_,i)=>i<n?`<b style="background:${color}"></b>`:"<b></b>").join("")}</div></div>`;
    function render() {
        const f=forecast(s), hold=s.order==="hold";
        const board = chart(f) + `<div class="read">${meter("Hull",s.hull,8,"#95e6bb")}${meter("Shield",s.shield,8,"#74dbff")}
        ${meter(s.end?"Home":"Aboard",s.end?s.home:s.cargo,capacity,"#ffc875")}${meter("Guards",s.end==="lost"?0:s.guards,4,"#96afff")}</div>`;
        let panel;
        if (s.end) {
            panel = `<strong>${s.end==="safe"?s.home+" crates secured":"Ship lost · No crates secured"}</strong>
            <div>${s.log}</div>${s.end==="safe"?`<div>${s.lost} guard squad${s.lost===1?"":"s"} lost. ${!s.wave?"You left before landing.":s.locked==="pact"?"The city still runs the mine.":s.locked==="take"?"Your squads withdrew from the foundry.":"The city reclaimed the mine."}</div>`:""}`;
        } else {
            const kit = s.wave ? "" : `<div><strong>Robot presses · 4 kits</strong>
            <div class="detail">Each guard squad costs one kit. Two assault squads cost two. Each spare kit adds two shield points.</div></div>
            <div class="row">${btn("less","− Guard",null,!s.guards)}${btn("more","+ Guard",null,!s.shield)}
            ${btn("siege",s.siege?"Return assault kits":"Build assault squads",s.siege,!s.siege&&s.shield<4)}</div>`;
            const policy = s.locked ? "" : `<div class="row">${btn("pact","Share the mine",s.order==="pact",s.wave>0)}
                ${btn("hold","Defend the mine",hold)}${btn("take","Seize the foundry",s.order==="take",!s.siege)}</div>`;
            const rules = hold ? "Two crates per pickup. Lose the line and the miners return empty." :
                s.order==="pact" ? "The city keeps half for its sea walls. One crate per pickup. The pact lasts this trip." :
                "Both assault squads occupy the foundry. No first pickup. Then three per wave. Enemy fire rises by one.";
            const defense=hold ? `<div>Mine · ${f.strength} defense against ${f.pressure}. ${f.repelled?(f.lost?"One guard squad at risk.":"Miners must retreat."):"The line holds."}</div>`:"";
            const outcome = f.hull ? `<strong>After this wave · ${f.hull} hull · ${f.shield} shield · ${s.cargo+f.harvest} crates aboard</strong>` :
                '<strong class="warn">Lethal wave. Staying costs the ship and every crate.</strong>';
            panel = `${kit}${policy}<div class="detail">${rules}</div>
            ${hold?`<div class="row">${btn("wing",s.wing?"Recall fighters to orbit":"Send fighters to mine",s.wing)}
            <span class="detail">${s.wing?"Fighters add two ground defense.":"Fighters absorb two hits in orbit."}</span></div>`:""}
            <div class="status" role="status">${s.log?`<div class="detail">${s.log}</div>`:""}${defense}
            <div>Orbit · ${f.incoming} incoming. Ship takes ${f.hit}.</div>${outcome}</div>
            <div class="row">${btn("fight",s.wave?"Stay for wave "+(s.wave+1):"Land and fight wave 1",null,false,"go")}
            ${btn("leave","Extract with "+s.cargo,null,false,"out")}</div>`;
        }
        root.innerHTML=css+board+`<div class="decks">${panel}<div class="row">${btn("reset","Reset trial",null)}<span class="detail">Only orders advance time. Reloading clears the trial.</span></div></div>`;
    }
    root.addEventListener("click",event=>{
        const b=event.target.closest("button[data-ore]");
        if (!b || b.disabled) return;
        const id=b.dataset.ore;
        s=act(s,id);
        render();
        const next=root.querySelector('button[data-ore="'+id+'"]:enabled') || root.querySelector("button:enabled");
        next?.focus({preventScroll:true});
    });
    render();
})();
