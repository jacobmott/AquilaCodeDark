const assert=require("node:assert/strict");
const vm=require("node:vm");
const fs=require("node:fs");
const context={module:{exports:{}}};
vm.runInNewContext(fs.readFileSync(__dirname+"/shore.js","utf8"),context);
const {start,act,forecast,waves}=context.module.exports;
const trip=line=>line.split(" ").reduce(act,start());
const guard=trip("fight fight wing fight fight");
assert.equal(guard.hull,1);
assert.equal(guard.cargo,10);
assert.equal(act(guard,"leave").home,10);
assert.equal(act(guard,"fight").end,"lost");
assert.equal(trip("fight fight fight").lost,1);
assert.equal(trip("fight fight fight").cargo,6);
assert.equal(trip("less less pact fight fight fight fight fight leave").home,7);
assert.equal(trip("pact fight hold").order,"pact");
assert.equal(trip("fight pact").order,"hold");
assert.equal(trip("take").order,"hold");
const siege=trip("less less siege take fight");
assert.equal(siege.cargo,2);
assert.equal(siege.locked,"take");
assert.equal(act(siege,"pact").order,"take");
assert.equal(trip("less less siege take fight fight fight fight leave").home,10);
assert.equal(trip("more more siege").siege,false);
assert.equal(trip("siege take siege").order,"hold");
assert.equal(trip("leave fight").home,2);
const seen=new Set();
let actions=0, extractions=0;
const pending=[start()];
while (pending.length) {
    const s=pending.pop();
    const tag=JSON.stringify(s);
    if(seen.has(tag))continue;
    seen.add(tag);
    assert(s.wave<=waves.length && s.cargo<=10 && s.guards>=0 && s.shield>=0 && s.hull>=0);
    assert.equal(s.home,0);
    if(!s.wave)assert.equal(s.guards+Number(s.siege)*2+s.shield/2,4);
    const escape=act(s,"leave");
    assert.equal(escape.home,s.cargo);
    assert.equal(escape.cargo,0);
    assert.deepEqual(act(escape,"fight"),escape);
    assert.deepEqual(act(escape,"reset"),start());
    ++extractions;
    const f=forecast(s);
    assert(f);
    for (const order of ["less","more","siege","wing","pact","hold","take","fight"]) {
        const t=act(s,order);
        if (t===s) continue;
        actions++;
        if (order==="fight") {
            assert.equal(t.wave,s.wave+1);
            assert.equal(t.hull,f.hull);
            assert.equal(t.shield,f.shield);
            assert.equal(t.cargo,f.hull ? s.cargo+f.harvest : 0);
            if (!t.hull) {
                assert.equal(t.end,"lost");
                assert.equal(act(t,"leave").home,0);
                continue;
            }
        } else {
            assert.equal(t.wave,s.wave);
            if(s.wave)assert.equal(t.guards,s.guards);
        }
        pending.push(t);
    }
}
let click;
const mock={querySelector:()=>null,addEventListener:(type,fn)=>{if(type==="click")click=fn;}};
const published=process.argv[2] || __dirname+"/shore.js";
vm.runInNewContext(fs.readFileSync(published,"utf8"),{document:{getElementById:id=>{assert.equal(id,"shore85");return mock;}}});
const press=id=>{
    assert(mock.innerHTML.includes('data-ore="'+id+'"'));
    click({target:{closest:()=>({dataset:{ore:id}})}});
};
assert.match(mock.innerHTML,/Salt Reach/);
for(const action of ["fight","fight","wing","fight","fight"])press(action);
assert.match(mock.innerHTML,/Lethal wave/);
press("leave");
assert.match(mock.innerHTML,/10 crates secured/);
press("reset");
assert.match(mock.innerHTML,/Robot presses/);
console.log(seen.size,"reachable decisions,",actions,"actions,",extractions,"exits. Report buttons passed.");
