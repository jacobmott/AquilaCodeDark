// A disposable balance study. No game profile access, persistence or network.
(() => {
    "use strict";
    const galaxies = ["Saeruis", "Vedix"];
    const sites = [["Telom · Lynia 2", "Telom · Orines 4"], ["Mira · Halo 1", "Mira · Rook 3"]];
    const gear = [
        ["Fighter sorties", "Each sortie prevents 2 damage."],
        ["Turret reloads", "Each reload prevents 2 damage."],
        ["Shield cells", "Restore up to 3 shield in orbit."],
        ["Hull patches", "Repair up to 3 hull in orbit."],
        ["Cargo pods", "Each pod holds 4 extra crates."]
    ];
    const costs = [2, 1, 1, 1, 1];
    const total = a => a.reduce((n, v) => n + v, 0);
    const price = a => total(a.map((v, i) => v * costs[i]));
    const preset = () => [1, 2, 1, 1, 1];
    const capacity = a => 4 + a[4] * 4;
    const yard = () => ({stock: 15, fleet: [1], next: 2, city: 1, losses: 0, site: 0, fit: preset()});
    const start = () => ({bases: [yard(), null], g: 0, run: null, shipment: null, day: 0, message: ""});

    // Advance logistics only after a sortie resolves, or a deliberate day of dock work.
    function day(s) {
        ++s.day;
        if (s.shipment && --s.shipment.left === 0) {
            s.bases[s.shipment.to].stock += 4;
            s.message += " Freight arrived at " + galaxies[s.shipment.to] + ".";
            s.shipment = null;
        }
    }

    function forecast(s, order) {
        const r = s.run;
        const exit = order === "exit";
        const wreck = order === "wreck";
        const raw = (exit ? 3 : wreck ? 6 : 3) + r.alert + r.site;
        const cover = (r.fit[0] ? 2 : 0) + (r.fit[1] ? 2 : 0);
        const damage = Math.max(0, raw - cover);
        const hit = Math.max(0, damage - r.shield);
        const crates = Math.min(capacity(r.fit) - r.loot, exit ? 0 : (wreck ? 4 : 2) + r.site);
        return {damage, hit, fatal: hit >= r.hull, crates};
    }

    function act(s, id) {
        const b = s.bases[s.g], r = s.run;
        const other = 1 - s.g;
        const ready = b && b.fleet.length > 0;
        if (id === "reset") return start();
        if (!r && id === "switch") {
            s.g = other;
            s.message = "";
        } else if (!b) {
            if (id === "found") {
                s.bases[s.g] = yard();
                s.message = "Local shipyard founded. Your first research ship is ready.";
            }
        } else if (!r) {
            const i = Number(id.slice(-1));
            const bays = b.city + 5;
            if (id === "planet") {
                b.site = 1 - b.site;
                s.message = "";
            } else if (/^plus[0-4]$/.test(id) && ready && total(b.fit) < bays &&
                    price(b.fit) + costs[i] <= b.stock) {
                b.fit[i]++;
                s.message = "";
            } else if (/^minus[0-4]$/.test(id) && ready && b.fit[i]) {
                b.fit[i]--;
                s.message = "";
            } else if (id === "send" && !s.shipment && s.bases[other] && b.stock >= 6) {
                b.stock -= 6;
                s.shipment = {to: other, left: 2};
                s.message = "Four supplies in transit. Two spent on fuel.";
            } else if (id === "grow" && b.stock >= 10 && b.city < 3) {
                b.stock -= 10;
                ++b.city;
                s.message = "Shipyard expanded. Local ships gain one fitting bay.";
            } else if (id === "build" && b.stock >= 8) {
                b.stock -= 8;
                b.fleet.push(b.next++);
                s.message = "New hull built. Its service record starts here.";
            } else if (id === "work" && (!ready || b.stock < 3)) {
                b.stock += 2;
                s.message = "Dock crew recovered two supplies from local scrap.";
                day(s);
            } else if (id === "launch" && ready && total(b.fit) <= bays && price(b.fit) <= b.stock) {
                b.stock -= price(b.fit);
                s.run = {serial: b.fleet.shift(), fit: b.fit.slice(), site: b.site, alert: 0,
                    shield: 3, hull: 6, loot: 0};
                s.message = "In orbit. One sortie and one reload fire automatically when available.";
            }
        } else if (id === "cell" && r.fit[2] > 0 && r.shield < 3) {
            r.fit[2]--;
            r.shield = 3;
            s.message = "Shield recharged.";
        } else if (id === "patch" && r.fit[3] > 0 && r.hull < 6) {
            r.fit[3]--;
            r.hull = Math.min(6, r.hull + 3);
            s.message = "Hull patched.";
        } else if (["mine", "wreck", "exit"].includes(id)) {
            const f = forecast(s, id);
            if (!f.crates && id !== "exit") return s;
            for (const i of [0, 1]) if (r.fit[i]) --r.fit[i];
            r.shield = Math.max(0, r.shield - f.damage);
            r.hull -= f.hit;
            if (r.hull <= 0) {
                b.losses++;
                s.run = null;
                s.message = "Hull " + r.serial + " destroyed. Lost all gear and " + r.loot +
                    " crates. Base stores intact.";
                day(s);
            } else if (id === "exit") {
                b.fleet.unshift(r.serial);
                b.stock += price(r.fit) + 2 * r.loot;
                s.message = "Hull " + r.serial + " home. " + r.loot + " crates yielded " +
                    2 * r.loot + " supplies. Remaining gear returned.";
                s.run = null;
                day(s);
            } else {
                r.alert += id === "wreck" ? 2 : 1;
                r.loot += f.crates;
                s.message = f.crates + " crates aboard. Patrols closing in. Check the escape cost.";
            }
        }
        return s;
    }
    if (typeof module !== "undefined" && module.exports) module.exports = {start, act, forecast, price, capacity};
    if (typeof document === "undefined") return;
    const panel = document.getElementById("excursion65");
    if (!panel || panel.closest("#history")) return;
    let state = start();
    panel.replaceChildren();
    const root = panel.attachShadow({mode: "open"});
    const style = `
        :host{display:block;margin:18px auto 10px;font:15px/1.45 system-ui,sans-serif;color:#e5f1fe}
        *{box-sizing:border-box}
        .deck{border-radius:16px;overflow:hidden;background:#081522;border:1px solid #375172;box-shadow:0 12px 28px #050a1225}
        header,footer,.between,.pair,.options{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
        header,footer,.between{justify-content:space-between}
        header,footer{background:#0e2034;padding:15px 20px}
        header{border-bottom:1px solid #304358}footer{border-top:1px solid #304358}
        .tag,small{color:#9ab3d2;font-size:12px;font-variant-numeric:tabular-nums}
        .tag{font-weight:700;font-size:11px;letter-spacing:.12em;text-transform:uppercase}
        h2,h3,p{margin:0}h2{font-size:24px;letter-spacing:-.03em}h3{font-size:18px}
        b{color:#f4fbff;font-weight:640}
        button{cursor:pointer;border-radius:7px;border:1px solid #345777;background:#142c44;color:#d5ebff;font:bold 13px/1.35 system-ui;padding:9px 12px}
        button:not(:disabled):hover{background:#244b67;border-color:#89cefc}
        button:focus-visible{outline:3px solid #ffeeaa;outline-offset:2px}
        button:disabled{opacity:.46;cursor:default}
        .main:not(:disabled){color:#082026;background:#5ce6c1;border-color:#a8ffe4}
        .main:not(:disabled):hover{background:#93ffe0}
        .main{width:100%;padding:13px;font-size:15px}
        .block{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:20px;padding:20px}
        .art{background:radial-gradient(ellipse at 50% 52%,#17466499,transparent 67%),linear-gradient(145deg,#122b45,#091624);border:1px solid #29465b;border-radius:12px;position:relative}
        .art svg{width:100%;display:block}
        .art p{position:absolute;left:14px;top:10px}
        .card{border-top:1px solid #29445c;padding:10px 0}
        .safe,.sea{color:#78ebcf}.risk{color:#ffcc80}.loss{color:#ff9d92}
        .flight{display:flex;flex-direction:column;gap:12px;justify-content:center}
        .counter{display:flex;gap:6px;align-items:center}
        .counter button{font-size:18px;line-height:1;min-width:34px;padding:7px}
        .counter b{min-width:18px;text-align:center}
        .pips{display:flex;gap:4px;margin:7px 0 4px}
        .pips i{height:8px;border-radius:2px;flex:1;background:#25405b}
        .pips .lit{background:currentColor}
        .group{margin-top:12px}.compact{display:grid;gap:5px}
        .option{display:flex;justify-content:space-between;width:100%;gap:5px;align-items:center;padding:14px 10px;text-align:left}
        .options{align-items:stretch}.options button{flex:1 0 110px}
        .note{padding:13px 18px;background:#322719;color:#ffd498;font-size:14px}
        .balance{font-size:14px}
        .city{padding:15px 20px;background:#0b1b2b}
        @media(max-width:720px){.block{grid-template-columns:1fr;padding:13px;gap:14px}.art svg{max-height:175px}
        .card{padding:7px 0}.deck header,.deck footer,.city{padding:11px 13px}.tag{font-size:10px}}
        @media(max-width:412px){.card small{max-width:175px;display:block}.card{gap:4px;font-size:13px}.counter{gap:2px}.counter button{min-width:30px}}
    `;

    function ship(fit, size, inOrbit) {
        const used = total(fit);
        const pods = fit.flatMap((count, type) => Array(count).fill(type));
        const ink = ["#7ba8ff","#f6b35f","#52ead5","#ff9790","#c497ff"];
        let cargo = "", stars = "";
        for (let i = 0; i < 66; i++) stars += '<circle cx="' + (71*i%437) + '" cy="' + (119*i%237) +
            '" r="' + (.5+i%3*.25) + '" fill="#a5daff" opacity="' + (.14+i%6*.09) + '"/>';
        for (let i = 0; i < size; i++) {
            const color = i < used ? ink[pods[i]] : "#20374a";
            cargo += '<g transform="translate(' + (208-15*(size/2-1)+30*Math.floor(i/2)) + ' ' +
                (i%2 ? 129 : 99) + ')"><rect width="23" height="21" rx="3" stroke="#9ac0db" fill="' + color +
                '"/><path d="M4 6h15M4 10h15M4 14h15" stroke="#0a243d" opacity=".55"/></g>';
        }
        return `<div class="art"><p class="tag">${inOrbit ? "On board" : "Fitting plan"} &nbsp; ${used} / ${size}</p>
        <svg viewBox="0 0 440 240" role="img" aria-label="Research ship with fitted bays">
        <defs><linearGradient id="armor" x2="0" y2="1"><stop stop-color="#a8c4d9"/><stop offset=".48" stop-color="#506f8c"/><stop offset="1" stop-color="#214466"/></linearGradient></defs>
        ${stars}
        <g stroke="#5089ae" opacity=".24" fill="none"><ellipse cx="218" cy="125" rx="178" ry="90"/>
        <ellipse cx="218" cy="125" rx="124" ry="104"/><path d="M0 125h440M218 12v216" stroke-dasharray="4 5"/></g>
        <g stroke="#8dcbe4" stroke-width="1.4" fill="url(#armor)">
        <path d="M81 82L132 69 95 30 132 33 254 79 294 94 294 158 132 211 95 215 132 177 81 164Z"/>
        <path d="M74 86L145 85 180 71 254 71 290 88 345 93 401 124 345 155 290 161 254 177 180 177 145 163 74 163 103 124Z"/>
        <path d="M70 97H134L157 112V137L134 152H70Z" fill="#1c344c"/>
        <path d="M145 104L175 86H278L314 106 360 124 314 142 278 162H175L145 144Z" fill="#132c46"/>
        <path d="M312 110L353 124 312 138 292 124Z" fill="#6ce9fc"/>
        <path d="M48 79H132L154 91 132 104H48ZM48 144H132L154 157 132 169H48Z"/>
        <path d="M66 85H127L139 91 127 98H66ZM66 150H127L139 156 127 163H66Z" fill="#23425b"/>
        <path d="M49 82V101M49 147V166M72 111V137" stroke="#53eeff" stroke-width="5"/>
        <path d="M158 86L138 71 115 44 192 74M158 162L138 177 115 204 192 174" fill="#254969"/>
        </g>${cargo}</svg></div>`;
    }
    const btn = (id, label, off = false, cls = "") =>
        '<button type="button" data-action="' + id + '" class="' + cls + '"' + (off ? " disabled" : "") + '>' + label + '</button>';
    function pips(n, max, label, cls) {
        return `<div class="${cls} group"><div class="between"><span>${label}</span><b>${n} / ${max}</b></div>
          <div class="pips">${Array.from({length:max},(_,i) => i<n ? '<i class="lit"></i>' : '<i></i>').join("")}</div></div>`;
    }

    function briefing(b) {
        const n = total(b.fit), cost = price(b.fit), max = 5 + b.city;
        const colors = ["#7ba8ff","#f6b35f","#52ead5","#ff9790","#c497ff"];
        return `<div class="block"><section class="flight">
           ${ship(b.fit,max,false)}
           <div class="between"><div><div class="tag">Research ship ${b.fleet[0]}</div><h3>${sites[state.g][b.site]}</h3>
           <small>${b.site ? "Heavy patrols · Richer haul" : "Light patrols · Short approach"}</small></div>
           ${btn("planet","Change planet")}</div>
           <div class="between card"><span class="safe">At base after launch</span><b>${Math.max(0,b.stock-cost)} supplies</b></div>
        </section><section>
           <div class="between"><h3>Fit the ship</h3><b class="risk">${capacity(b.fit)} crate spaces</b></div>
           <small>One bay each. A fighter sortie costs two supplies. Others cost one.</small>
           ${gear.map(([name, tip],i)=>`<div class="between card"><div>
               <b style="color:${colors[i]}">${name}</b><br><small>${tip}</small></div>
               <div class="counter">${btn("minus"+i,"−",!b.fit[i])}<b>${b.fit[i]}</b>
               ${btn("plus"+i,"+",n>=max || cost+costs[i]>b.stock)}</div></div>`).join("")}
           ${btn("launch",cost>b.stock ? "Remove gear to afford launch" : "Launch   ·   Risk ship + "+cost+" supplies",cost>b.stock,"main")}
        </section></div>`;
    }

    function flight(s,r) {
        const line = (id, name) => {
            const f=forecast(s,id);
            const full=id!=="exit" && !f.crates;
            return btn(id,'<span>'+name+(id==="exit"?"":"  +"+f.crates)+'</span><span class="'+
                (f.fatal?"loss":"risk")+'">'+(full ? "Hold full" : f.fatal ? "Ship loss" : f.damage+" damage")+'</span>',full,"option");
        };
        return `<div class="block"><section>${ship(r.fit,5+s.bases[s.g].city,true)}
              ${pips(r.shield,3,"Shield","sea")}${pips(r.hull,6,"Hull","")}
              ${pips(r.loot,capacity(r.fit),"Crates at risk","risk")}
              </section><section class="flight">
              <div><span class="tag">Research ship ${r.serial} · Patrol pressure ${r.alert}</span>
              <h3>${sites[s.g][r.site]}</h3><small>Fighter sorties left &nbsp; ${r.fit[0]} &nbsp;·&nbsp; Turret reloads &nbsp; ${r.fit[1]}</small></div>
              <div class="options">${btn("cell","Recharge · "+r.fit[2],!r.fit[2]||r.shield===3)}
              ${btn("patch","Repair · "+r.fit[3],!r.fit[3]||r.hull===6)}</div>
              <small>Forecast includes automatic fire. Shields absorb damage first.</small>
              ${line("mine","Mine planet")}${line("wreck","Loot wreck")}${line("exit","Extract")}
              <small>Extraction secures the haul. Each crate gives two supplies in this trial.</small>
              </section></div>`;
    }
    function render() {
        const s = state, b = s.bases[s.g], r = s.run;
        let body = "";
        if (!b) {
            body = `<div class="city flight"><h3>Establish a home base</h3>
             <p>No local shipyard. Establish one before planning your first excursion here.</p>
             ${btn("found","Found base · One ship and 15 supplies",false,"main")}</div>`;
        } else {
            body = `<div class="between city balance">
              <span class="safe">Safe at base &nbsp; <b>${b.stock} supplies</b></span>
              <span>Docked ships &nbsp; <b>${b.fleet.length}</b></span>
              <span>Lost ships &nbsp; <b>${b.losses}</b></span>
              <span>Shipyard &nbsp; <b>Level ${b.city}</b></span></div>`;
            if (r) body += flight(s,r);
            else {
                body += b.fleet.length ? briefing(b) :
                  '<section class="city"><h3>Empty berth</h3><p>Build a new research ship before launching again.</p></section>';
                body += `<section class="city compact"><div class="options">
                  ${btn("build","Build ship · 8",b.stock<8)}
                  ${btn("grow",b.city===3 ? "Yard complete" : "Add a bay · 10",b.city===3 || b.stock<10)}
                  ${btn("send","Send 4 · Cost 6",b.stock<6 || !s.bases[1-s.g] || !!s.shipment)}
                  ${!b.fleet.length || b.stock<3 ? btn("work","Dock work · Earn 2") : ""}
                </div>
                <small>${s.shipment ? "Freight to "+galaxies[s.shipment.to]+" · Days left "+s.shipment.left :
                    s.bases[1-s.g] ? "Freight takes two days. Each trip or dock shift advances one day." :
                    "Found both bases to unlock freight."} Yard purchases use local supplies.</small></section>`;
            }
        }
        root.innerHTML = `<style>${style}</style><div class="deck">
            <header><div><div class="tag">Extraction trial &nbsp; / &nbsp; Day ${s.day+1}</div>
             <h2>${galaxies[s.g]} &nbsp;·&nbsp; ${r ? "In orbit" : b ? "Home base" : "Frontier"}</h2></div>
             ${r ? '<b class="risk">Ship exposed</b>' : btn("switch","Visit "+galaxies[1-s.g])}</header>
            <div role="status" aria-live="polite">${s.message ? '<div class="note">'+s.message+'</div>' : ""}</div>
            ${body}
            <footer><small>Design trial only. Reloading resets both bases.</small>${btn("reset","Reset trial")}</footer></div>`;
        for (const el of root.querySelectorAll(".counter button")) {
            const id=el.dataset.action;
            el.setAttribute("aria-label",(id.startsWith("plus")?"Add ":"Remove ")+gear[Number(id.slice(-1))][0]);
        }
    }
    root.addEventListener("click", event => {
        const el=event.target.closest("[data-action]");
        if (!el || el.disabled) return;
        const id=el.dataset.action;
        state=act(state,id);
        render();
        root.querySelector('[data-action="'+id+'"]:not(:disabled)')?.focus({preventScroll:true});
    });
    render();
})();
