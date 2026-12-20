// From the repository root, run node reports/aquila-unreal/extraction.test.cjs.
const mod={exports:{}};
require("node:vm").runInNewContext(require("node:fs").readFileSync("reports/aquila-unreal/extraction.js","utf8"),{module:mod});
const {start,act,forecast,price,capacity}=mod.exports;
const run=(s,line)=>line.split(" ").reduce(act,s);
const assert=require("node:assert/strict");
let s=run(start(),"launch wreck");
assert.equal(s.run.loot,4);assert.equal(s.bases[0].stock,8);
assert(!forecast(s,"exit").fatal);
act(s,"exit");assert.equal(s.bases[0].stock,19);assert.equal(s.bases[0].fleet[0],1);
s=run(start(),"launch wreck cell wreck patch");assert.equal(s.run.loot,8);assert(forecast(s,"exit").fatal);
act(s,"exit");assert.equal(s.bases[0].losses,1);assert.equal(s.bases[0].stock,8);assert.equal(s.bases[0].fleet.length,0);
act(s,"launch");assert(!s.run);act(s,"build");assert.equal(s.bases[0].stock,0);assert.equal(s.bases[0].fleet[0],2);
s=run(start(),"launch wreck mine patch cell exit");assert.equal(s.bases[0].stock,21);
s=run(start(),"switch launch");assert(!s.run);assert(!s.bases[1]);act(s,"found");
act(s,"send");assert.equal(s.bases[1].stock,9);assert.equal(s.bases[0].stock,15);
run(s,"launch exit");assert.equal(s.shipment.left,1);assert.equal(s.bases[0].stock,15);
run(s,"switch launch wreck exit");assert(!s.shipment);assert.equal(s.bases[0].stock,23);
s=run(start(),"grow plus4 launch");assert.equal(s.run,null);
s=run(start(),"launch wreck exit grow plus4 launch");assert.equal(capacity(s.run.fit),12);assert.equal(s.bases[0].city,2);
s=run(start(),"build launch wreck wreck exit");assert.equal(s.bases[0].fleet[0],2);
let seed=657;
const commands="launch wreck mine exit patch cell planet grow build send switch work found plus0 plus1 plus2 plus3 plus4 minus0 minus1 minus2 minus3 minus4".split(" ");
for(let k=0;k<50000;k++){
 seed=(Math.imul(seed,1664525)+1013904223)>>>0;
 const id=commands[seed%commands.length];
 const old=s.g, flight=!!s.run;
 s=act(s,id);
 if(flight)assert.equal(old,s.g);
 if(s.run){assert(s.run.hull>0 && s.run.hull<=6 && s.run.shield>=0 && s.run.shield<=3);assert(s.run.loot<=capacity(s.run.fit));assert(!s.bases[s.g].fleet.includes(s.run.serial));assert(s.run.fit.every(x=>x>=0))}
 for(const b of s.bases)if(b){assert(b.stock>=0);assert(b.fit.every(x=>x>=0));assert(b.fit.reduce((x,y)=>x+y)<=b.city+5);assert.equal(b.fleet.length,new Set(b.fleet).size)}
}
console.log("All checks passed including 50,000 deterministic trial actions.");
