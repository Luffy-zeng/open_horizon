// Rebuild the mobile template tail from the desktop file, leaving all transforms and static cells intact.
import fs from 'node:fs';
import {MeshoptSimplifier as opt} from '../QA/mesh/package/meshopt_simplifier.js';
await opt.ready;
const path='Content/Pocket/South.bin';
const idx=fs.readFileSync('Content/Pocket/World.idx'), start=idx.readInt32LE(idx.length-4);
const source=fs.openSync('Content/Drive/South.bin','r');
function read(at,len){
  const b=Buffer.alloc(len);
  if(fs.readSync(source,b,0,len,at)!==len)throw Error('Incomplete world data');
  return b;
}
const cells=read(0,4).readInt32LE();
if(cells!==idx.readInt32LE()) throw Error('Regenerate World.idx first');
let cursor=4;
for(let i=0;i<cells;++i){
  const h=read(cursor,20);
  cursor+=20+40*h.readInt32LE(12)+4*h.readInt32LE(16);
}
const data=read(cursor,fs.fstatSync(source).size-cursor);
fs.closeSync(source);
const chunks=[data.subarray(0,4)],stats={};
let p=4;
// Thin tiny repeated clusters by connected component. Keep entire leaf blades
// and blossoms together, including split UV seams and back faces.
function thin(v,ix,stride){
  const parents=Int32Array.from({length:v.length/10},(_,i)=>i);
  function find(i){while(i!==parents[i])i=parents[i]=parents[parents[i]];return i;}
  const used=new Map();
  for(let i=0;i<parents.length;i++){
    const pos=v.subarray(10*i,10*i+3).join(',');
    if(used.has(pos))parents[i]=used.get(pos);
    else used.set(pos,i);
  }
  for(let j=0;j<ix.length;j+=3){
    let r=find(ix[j]);
    parents[find(ix[j+1])]=r;
    parents[find(ix[j+2])]=r;
  }
  const roots=new Map(),kept=[];
  for(let j=0;j<ix.length;j+=3){
    let r=find(ix[j]);
    if(!roots.has(r))roots.set(r,roots.size);
    if(roots.get(r)%stride===0)kept.push(ix[j],ix[j+1],ix[j+2]);
  }
  return kept.length>=ix.length*.16 ? Uint32Array.from(kept) : ix;
}
for(let k=0;k<data.readInt32LE();k++){
  const type=data.readInt32LE(p),copies=data.readInt32LE(p+4),parts=data.readInt32LE(p+8);
  const end=p+12+copies*28;
  chunks.push(data.subarray(p,end)); p=end;
  for(let j=0;j<parts;++j){
    const h=Buffer.from(data.subarray(p,p+12)),mat=h.readInt32LE(),n=h.readInt32LE(4),ni=h.readInt32LE(8);
    p+=12;
    const v=new Float32Array(data.buffer,p,n*10);
    const ix=new Uint32Array(data.buffer,p+40*n,ni);
    let result=ix;
    if(ni>720){
      if(type===8 && mat===0)result=thin(v,ix,3);
      else if(type===18 && mat===56)result=thin(v,ix,2);
      else if((type===18 || type===7) && [7,15,25,28,31].includes(mat)){
        const [reduced]=opt.simplify(ix,v,10,3*Math.floor(ni*(type===18?.26:.39)/3),type===18?.006:.0032,['Permissive']);
        if(reduced.length>ni*.18)result=reduced;
      }
    }
    const s=stats[type]??=[0,0,0,0];
    s[0]+=(ni||n)*copies/3; s[1]+=(result.length||n)*copies/3;s[2]+=n*copies;
    if(result.length===ni){
      chunks.push(h,data.subarray(p,p+n*40+ni*4));
    }else{
      const [remap,count]=opt.compactMesh(result);
      const bytes=Buffer.alloc(count*40);
      for(let a=0;a<remap.length;a++)if(remap[a]<count)
        data.copy(bytes,40*remap[a],p+40*a,p+40*a+40);
      h.writeInt32LE(count,4);h.writeInt32LE(result.length,8);
      chunks.push(h,bytes,Buffer.from(result.buffer,result.byteOffset,result.byteLength));
    }
    s[3]+=h.readInt32LE(4)*copies;
    p+=40*n+4*ni;
  }
}
if(p!==data.length||fs.statSync(path).size<start)throw Error('Invalid mobile campus');
console.log('Vegetation placement costs [triangles before/after, vertices before/after]',stats);
const tail=Buffer.concat(chunks);
const file=fs.openSync(path,'r+');
if(fs.writeSync(file,tail,0,tail.length,start)!==tail.length)throw Error('Disk write failed');
fs.ftruncateSync(file,start+tail.length);fs.closeSync(file);
console.log('Mobile template bytes',data.length,tail.length);
