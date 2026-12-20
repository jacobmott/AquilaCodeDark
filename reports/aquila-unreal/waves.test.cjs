// Run with node reports/aquila-unreal/waves.test.cjs from the repository root.
const assert=require("node:assert/strict");
const context={module:{exports:{}}};
require("node:vm").runInNewContext(require("node:fs").readFileSync("reports/aquila-unreal/waves.js","utf8"),context);
const {start,act,wave,hulls,remaining,damage,allowed,cargo,fitFor}=context.module.exports;
const run=(s,line)=>line.split(" ").reduce(act,s);
const trip="launch fight fight salvage salvage salvage exit";
const fresh=line=>run(start(),line);
const stay="launch fight fight salvage salvage salvage wait fight";
let s=fresh("launch");
assert.equal(remaining(s.run).length,5);
assert.equal(damage(s.run,true),2);
assert.equal(s.fleet[0],0);
assert.equal(wave(1,2).contacts.length,7);
assert.equal(wave(1,2).groups[1],1);
for (let i=1;i<=5;i++) {
    for (let j=1;j<=8;j++) {
        const u=wave(i,j),v=wave(i,j+1);
        assert(v.power>u.power);
        if (i<5) assert.deepEqual(v.groups,wave(i+1,j).groups);
    }
    const a=fresh("risk"+i+" launch");
    assert.deepEqual(remaining(a.run),wave(i,1).contacts);
    const b=run(a,"exit");
    assert.equal(b.fleet[0],1);
    assert.equal(b.stock,0);
}
s=fresh("launch fight");
assert.equal(s.run.ore,1);
assert.equal(s.run.field,3);
assert.equal(remaining(s.run).length,2);
assert.equal(s.stock,0);
const before=JSON.stringify(s);
run(s,"wing hp ammo shield wait pick0 build0 risk3 fit2 launch");
assert.equal(JSON.stringify(s),before);
act(s,"exit");
assert.equal(s.stock,1);
assert.equal(s.result.cleared,0);
assert.equal(s.result.left,3);
s=fresh("launch fight fight");
assert.equal(s.run.breaks,4);
assert.equal(s.run.field,5);
assert.equal(s.run.wing,0);
assert.equal(s.run.ammo,2);
assert.equal(s.run.shield,0);
assert.equal(damage(s.run,true),0);
const beforeRest=JSON.stringify(s);
run(s,"hp fight");
assert.equal(JSON.stringify(s),beforeRest);
run(s,"shield wing ammo");
assert.equal(s.run.wing,2);
assert.equal(s.run.ammo,4);
assert.equal(s.run.shield,4);
assert.equal(s.run.kits,0);
assert.equal(s.run.breaks,1);
act(s,"wait");
assert.equal(s.run.number,2);
assert.equal(s.run.breaks,0);
assert.equal(damage(s.run),4);
run(s,"fight fight hp");
assert.equal(s.run.hp,4);
assert.equal(s.run.breaks,4); // no kit left
s=fresh("launch fight salvage wing shield salvage salvage fight salvage");
assert.equal(s.run.hp,4);
assert.equal(s.run.breaks,4);
assert.equal(cargo(s.run),10);
assert(!allowed(s.run,"salvage"));
run(s,"hp exit");
assert.equal(s.stock,10);
assert.equal(s.result.cleared,2);
assert.equal(s.result.salvage,6);
s=fresh(trip);
assert.equal(s.stock,8);
assert.equal(s.result.ore,3);
assert.equal(s.result.salvage,5);
run(s,"exit exit");
assert.equal(s.stock,8);
const lastOrder="launch fight fight salvage salvage salvage ";
assert.equal(fresh(lastOrder+"shield fight exit").stock,9);
assert.equal(fresh(lastOrder+"shield fight salvage exit").stock,10);
s=fresh(stay);
assert.equal(cargo(s.run),9);
assert(damage(s.run,true)>=s.run.hp+s.run.shield);
run(s,"exit launch");
assert.equal(s.losses,1);
assert.equal(s.stock,0);
assert(!s.run);
run(s,"work work work build0 launch");
assert.equal(s.stock,0);
assert(s.run);
s=fresh("fit1 launch");
assert.equal(s.run.limit.kits,5);
assert.equal(s.run.limit.hold,8);
s=fresh("fit2 launch");
assert.equal(s.run.limit.kits,2);
assert.equal(s.run.limit.hold,14);
s=start();
for (let i=0;i<7;i++) run(s,trip);
assert.equal(s.stock,56);
run(s,"build3 build2");
assert.equal(s.tier,0);
run(s,"build1 build2 build3 launch");
assert.equal(s.tier,3);
assert.equal(s.stock,2);
assert.equal(remaining(s.run).length,5);
assert.equal(damage(s.run),1);
assert(s.fleet.slice(0,3).every(n=>n===1));
run(s,"exit pick0 "+stay+" exit");
assert.equal(s.stock,2);
assert.equal(s.fleet[3],1);
assert.equal(s.fleet[0],0);
assert.equal(s.tier,3);
assert.equal(fresh("risk5 launch fight fight").losses,1);

// Verify the advertised exit result at every phase, including each service tick.
let seed=666,exits=0,losses=0,services=0,steps=0;
function rand(n) {seed=(Math.imul(seed,1664525)+1013904223)>>>0;return Math.floor(seed/4294967296*n);}
for (let i=0;i<5000;i++) {
    const tier=rand(4),fit=rand(3),danger=rand(5)+1;
    s=start();
    s.fleet[tier]=1;
    s.tier=tier;
    s.unlocked=tier;
    run(s,"risk"+danger+" fit"+fit+" launch");
    while(s.run) {
        const r=s.run, n=cargo(r), h=fitFor(tier,fit);
        assert(++steps<200000);
        assert(n<=h.hold && r.field>=0 && s.stock===0);
        assert(r.hp>0 && r.breaks>=0 && r.breaks<=4);
        for (const key of ["hp","shield","wing","ammo","kits"]) assert(r[key]>=0 && r[key]<=h[key]);
        assert(allowed(r,"exit"));
        const branch=act(structuredClone(s),"exit");
        const doomed=damage(r,true)>=r.hp+r.shield;
        assert.equal(branch.result.lost,doomed);
        assert.equal(branch.stock,doomed?0:n);
        assert.equal(branch.fleet[tier],doomed?0:1);
        if (doomed) losses++; else exits++;
        if (r.breaks) services++;
        const ops=["fight","salvage","wait","shield","hp","wing","ammo"].filter(id=>allowed(r,id));
        const fatal=damage(r)>=r.hp+r.shield;
        const field=r.field,n0=r.number,ticks=r.ticks;
        act(s,ops[rand(ops.length)]);
        assert.equal(!s.run,fatal);
        if (s.run) {
            assert.equal(s.run.ticks,ticks+1);
            assert.equal(s.run.number,1+Math.floor(s.run.ticks/6));
            assert(cargo(s.run)>=n);
            if (s.run.number>n0) assert(s.run.field<=field);
        }
    }
}
console.log("Passed deterministic scenarios and",steps,"exit checks including",services,"during service,",exits,"returns and",losses,"losses.");
