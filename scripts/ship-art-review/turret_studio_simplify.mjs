// Keep the original texture coordinates at the UV seams as the review mesh gets smaller.
import fs from "node:fs";
import {MeshoptSimplifier} from "meshoptimizer";
const [source, target, budgetText] = process.argv.slice(2);
const raw = fs.readFileSync(source);
const jsonSize = raw.readUInt32LE(12);
const model = JSON.parse(raw.toString("utf8", 20, 20+jsonSize));
const bin = 28+jsonSize;
const shape = model.meshes[0].primitives[0];
if(model.meshes.length!==1 || model.meshes[0].primitives.length!==1) throw Error("Inspect mesh groups before simplification");
function attribute(id, lanes, indices=false) {
  const a=model.accessors[id], v=model.bufferViews[a.bufferView];
  const type=indices?Uint32Array:Float32Array;
  if(v.byteStride && v.byteStride!==lanes*4) throw Error("Unexpected attribute stride");
  if(a.componentType!==(indices?5125:5126)) throw Error("Unexpected component format");
  const offset=raw.byteOffset+bin+(v.byteOffset||0)+(a.byteOffset||0);
  return new type(raw.buffer,offset,a.count*lanes);
}
await MeshoptSimplifier.ready;
const pos=attribute(shape.attributes.POSITION,3);
const uv=attribute(shape.attributes.TEXCOORD_0,2);
const normal=attribute(shape.attributes.NORMAL,3);
const faces=attribute(shape.indices,1,true);
const budget=Number(budgetText)*3;
const appearance=new Float32Array(normal.length+uv.length);
for(let vertex=0;vertex<pos.length/3;vertex++) {
  const i=vertex*5;
  appearance[i]=normal[3*vertex]; appearance[i+1]=normal[3*vertex+1]; appearance[i+2]=normal[3*vertex+2];
  appearance[i+3]=uv[2*vertex]; appearance[i+4]=uv[2*vertex+1];
}
const [indices,error]=MeshoptSimplifier.simplifyWithAttributes(faces,pos,3,appearance,5,[.72,.72,.72,1,1],null,budget,.035,["Regularize"]);
fs.writeFileSync(target,Buffer.from(indices.buffer,indices.byteOffset,indices.byteLength));
console.log(JSON.stringify({source_faces:faces.length/3,target_faces:indices.length/3,relative_error:error}));
