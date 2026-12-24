// Run with node reports/aquila-unreal/timing/clock.test.cjs. No browser, input or profile.
const assert = require("node:assert/strict");
const mod = {exports:{}};
const file = require("node:path").join(__dirname,"clock.js");
require("node:vm").runInNewContext(require("node:fs").readFileSync(file,"utf8"),{module:mod});
const C=mod.exports;
function trial(overrides={},orders=null) {
    const s=C.fresh(), d={...C.defaults,...overrides};
    while (!C.resolved(s) && s.tick<14000) {
        C.step(s,d,!orders);
        if(orders?.[s.tick]!==undefined) C.call(s,d,orders[s.tick]);
    }
    assert(C.resolved(s));
    return s;
}
const original=trial();
assert.deepEqual([...original.opened],[1040,1870,2200]);
assert.deepEqual([...original.ships].map(s=>s.departed),[1170,2025]);
assert.equal(original.ships[0].returned,1360);
assert.equal(original.ships[1].left,1500);
assert.equal(C.secured(original),4);
const early=trial({delay:.5});
assert.equal(early.ships[1].returned,2185);
assert.deepEqual({...C.finish(early,C.defaults)},{logs:12,margin:15,win:true});
assert.equal(C.finish(trial({delay:1}),C.defaults).win,false);
for(const change of [{wave:80},{lift:135},{haul:135}])assert.equal(C.secured(trial(change)),12);
assert.equal(C.secured(trial({memory:1},{1050:1,1950:0})),12);
assert.equal(C.secured(trial({memory:0},{1050:1,1950:0})),0);
assert.equal(C.secured(trial({window:0})),0);
assert.equal(C.secured(trial({},{1080:0,1199:1})),8);
assert.equal(C.secured(trial({},{1080:0,1200:1})),4);
assert.equal(C.secured(trial({},{1080:1,1980:0})),12);
for(const [k,,,min,max] of C.specs){trial({[k]:min});trial({[k]:max});}
const next=C.fresh();
while(next.tick<1080) C.step(next,C.defaults,false);
C.step(next,{...C.defaults,window:8},false);
assert.equal(next.ships[0].until,1200);
C.call(next,C.defaults,0);
C.step(next,{...C.defaults,lift:200},false);
assert.equal(next.ships[0].left,18800);
console.log("Landing clock comparisons passed.");
