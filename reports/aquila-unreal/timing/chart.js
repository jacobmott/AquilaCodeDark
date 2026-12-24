"use strict";
// A plan view for comparing clocks. The gate markers indicate arrival, never predicted damage.
function saltReach(canvas) {
  const ctx=canvas.getContext("2d"), {hz,gateIn,sizes}=LandingClock;
  const ice="#81d8ff", sun="#ffd07e", red="#ff897b", mint="#8bf5cb";
  const still=matchMedia("(prefers-reduced-motion: reduce)").matches;
  let c=ctx;
  function rect(x,y,w,h,col) {c.fillStyle=col;c.fillRect(x,y,w,h);}
  function ring(x,y,r,col,width=1,start=0,end=2*Math.PI){
    c.beginPath();c.arc(x,y,r,start,end);c.strokeStyle=col;c.lineWidth=width;c.stroke();
  }
  function line(points,col,w=1) {
    c.beginPath(); for(let j=0;j<points.length;j+=2) c.lineTo(points[j],points[j+1]);
    c.lineWidth=w;c.strokeStyle=col;c.stroke();
  }
  function shape(points,col) {
    c.beginPath(); for(let j=0;j<points.length;j+=2) c.lineTo(points[j],points[j+1]);
    c.closePath(); c.fillStyle=col; c.fill();
  }
  function label(x,y,text,col="#fff",size=13,align="center") {
    c.fillStyle=col;c.font="bold "+size+"px 'Segoe UI',sans-serif";c.textAlign=align;c.fillText(text,x,y);
  }
  const b=document.createElement("canvas");
  b.width=1200;b.height=616;c=b.getContext("2d");c.scale(2,2);
  const land=c.createLinearGradient(0,0,610,235);
  land.addColorStop(0,"#233f38");land.addColorStop(.5,"#395349");land.addColorStop(1,"#1e3536");
  rect(0,0,600,308,land);
  const water=c.createLinearGradient(0,0,0,150);
  water.addColorStop(0,"#123941");water.addColorStop(1,"#208e8d");
  const coast=[0,136,42,122,76,79,147,37,202,32,243,0];
  shape([0,0,...coast],water);line(coast,"#c1b88c",4);line(coast,"#7fd1b6",1.4);
  let seed=416;
  const rand=()=> ((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
  for(let i=0;i<90;i++) {
    const x=rand()*155,y=rand()*115;
    if(y<101-x*.64) rect(x,y,rand()*11+3,.8,"#67efe132");
  }
  for(let j=0;j<500;j++){
    const x=rand()*600,y=rand()*290;
    if((x<237 && y<154-x*.61) || (y>129 && y<186 && x>250)) continue;
    const h=6+rand()*15;
    shape([x-h*.5,y,x,y-h,x+h*.82,y+5],"#10263085");
    shape([x-h*.43,y,x,y-h,x+h*.45,y],j%2?"#0d3732":"#163a36");
    shape([x-h*.43,y,x,y-h,x,y-3],["#277255","#4b7853","#609266","#3a715d"][j%4]);
  }
  for(let x=0;x<600;x+=40)rect(x,0,.6,308,"#ceffeb0e");
  for(let y=0;y<308;y+=40)rect(0,y,600,.6,"#ceffeb0e");
  const road=[213,151,336,151,400,165,548,165];
  line(road,"#10222c",37);line(road,"#4f5c5d",32);line(road,"#283c41",27);
  c.setLineDash([8,6]);line(road,"#d0c68c9c",1.5);c.setLineDash([]);
  for(const y of [86,222]){
    rect(101,y-39,96,80,"#162834");rect(105,y-35,89,70,"#334d56");
    ring(149,y,29,"#90b4bb",1.4);
    for(const n of [-1,1]){
      line([194,y+n*9,267,y+n*9,322,y+n*19,400,y+n*19],"#162d2e",11);
      c.setLineDash([3,5]);line([194,y+n*9,267,y+n*9,322,y+n*19,400,y+n*19],"#dce8ba8c",1.4);c.setLineDash([]);
    }
  }
  for(let n=0;n<6;n++){
    const x=242+(n%3)*17,y=n<3?139:164;
    rect(x,y,11,8,"#182d34");rect(x+2,y+1,6,5,"#60c19e");rect(x+6,y+3,9,2,"#d7fff1");
  }
  rect(487,113,93,99,"#101e26");rect(494,119,78,87,"#42505b");
  rect(487,143,79,46,"#172631");
  for(const y of [115,185])for(const x of [485,542]){
    rect(x,y,37,30,"#1a2932");rect(x+4,y+3,29,21,"#617280");rect(x+9,y+8,19,11,"#263541");
    rect(x+10,y+10,17,3,red);
  }
  c=ctx;c.scale(2,2);
  function ship(x,y,a,color,load) {
    c.save();c.translate(x,y);c.scale(1+a*.16,1+a*.16);
    if(a>0)for(const dy of [-19,19]){
      shape([19,dy-5,32+a*23,dy,19,dy+5],color);rect(19,dy-2,12,4,"#f2fffb");
    }
    shape([-40,0,-9,-18,6,-26,24,-23,16,0,24,23,6,26,-9,18],"#0f2834");
    for(const dy of [-23,13]){
      rect(-10,dy,32,10,"#869eac");rect(3,dy,13,10,"#304854");rect(18,dy,4,10,color);
    }
    shape([-38,0,-21,-13,20,-13,28,0,20,13,-21,13],"#bbe1eb");
    shape([-38,0,26,0,20,13,-21,13],"#7796a6");
    shape([-29,0,-17,-8,-12,0,-17,8],"#10333f");
    rect(-10,-12,5,24,color);if(color===sun)rect(-2,-12,4,24,color);
    rect(5,-9,15,18,"#244251");
    for(let j=0;j<load;j++)rect(7,-7+j*5,11,4,"#ffbd74");
    c.restore();
  }
  return function draw(s,d,focus) {
    const t=s.tick;
    c.drawImage(b,0,0,600,308);
    rect(0,0,600,31,"#05171de6");label(13,21,"SALT REACH   /   DANGER 1","#d3eae8",12,"left");
    label(585,21,(t/hz).toFixed(2)+" s",mint,15,"right");
    const warning=s.gate<3 && d.lead>0 && gateIn(s,d)<=d.lead*hz;
    if(warning || s.gate===3)ring(531,165,still?56:56+5*Math.sin(t/4),red,3);
    rect(490,146,78,37,"#261e29");
    label(529,162,"GATE",red,12);
    label(529,177,s.gate===3?"OPEN":(gateIn(s,d)/hz).toFixed(1)+" s","#ffded8",12);
    s.opened.forEach((when,i)=>{
      const age=t-when;
      if(age>188)return;
      for(let n=0;n<sizes[i];n++){
        const x=484-Math.min(175,age*1.2)+n*10, y=160+(n%2?5:-5);
        shape([x-6,y,x+5,y-4,x+5,y+4],red);
      }
    });
    for(const [i,u] of s.ships.entries()) {
      const color=i?sun:ice, y=i?222:86;
      const a=u.phase==="climb"?1-u.left/19000:0;
      if(u.phase!=="orbit")ship(149-118*a,y,a,color,u.loads);
      else label(149,y+5,"ORBIT",color,14);
      if(u.phase==="ready") ring(149,y,35,mint,4,-Math.PI/2,Math.PI*2*(u.until-t)/(u.until-u.arrived)-Math.PI/2);
      if(u.phase==="work")for(const n of [-1,1]){
        const f=u.loads ? 1-u.work/u.total : .815+.185*(1-u.work/u.total);
        const dist=Math.min(1,Math.max(0,Math.sin(f*Math.PI)*1.1));
        const x=204+187*dist, v=y+n*(9+10*Math.max(0,Math.min(1,(x-267)/55)));
        rect(x-10,v-6,20,12,"#0a1b25");rect(x-9,v-4,18,8,color);
        rect(x-8,v-3,5,6,"#244553");
        if(f>.5)for(const k of [-3,1])rect(x-2,v+k,10,3,"#ffc16b");
      }
      rect(10,y-21,77,41,"#091c25ee"); label(48,y-4,u.name.toUpperCase(),color,13);
      label(48,y+12,u.loads*4+" logs","#e1f5ff",12);
    }
    const [x,y,r,title]=({
      lead:[532,165,57,"Watch the rings"],wave:[532,165,57,"Next wave"],
      haul:[312,222,35,"Return route"],lift:[149,222,38,"Climb"],
      window:[149,86,38,"Pickup"],memory:[202,86,26,"Early order"],delay:[149,222,38,"Second pickup"]
    })[focus];
    c.setLineDash([3,4]);ring(x,y,r,mint,1.4);c.setLineDash([]);
    const dy=y>175?-1:1, yy=y+dy*(r+15);
    rect(x-59,yy-10,118,21,"#07171eea");label(x,yy+5,title,mint,12);
    rect(0,270,600,38,"#08181cee");
    label(12,286,"WAVE 4","#fca89d",11,"left");
    label(12,301,"Original 73.33 s","#d5e8e1",11,"left");
    const scale=420/1240;
    rect(150,286,420,3,"#42636c");
    for(const a of [1040,1870,2200])rect(149+(a-960)*scale,278,2,16,"#f9e6cb");
    rect(150,286,Math.min(420,(s.pressure/100-960)*scale),3,red);
    const now=150+Math.min(420,(t-960)*scale);
    shape([now-5,296,now+5,296,now,289],mint);
  };
}
