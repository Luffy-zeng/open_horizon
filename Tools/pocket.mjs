// Preprocess the existing original models for UE mobile. No third-party runtime.
import fs from 'node:fs';
import {MeshoptSimplifier as opt} from '../QA/mesh/package/meshopt_simplifier.js';
await opt.ready;
const out='Content/Pocket/';
fs.mkdirSync(out,{recursive:true});
for(let i=0;i<3;i++){
  const name='Car'+i+'.bin',data=fs.readFileSync('Content/Drive/'+name);
  let start=4,total=0,after=0;
  const chunks=[data.subarray(0,4)];
  for(let part=0;part<data.readInt32LE();part++){
    const h=Buffer.from(data.subarray(start,start+28));
    const wheel=h.readInt32LE(),mat=h.readInt32LE(16),n=h.readInt32LE(20),ni=h.readInt32LE(24);
    start+=28;
    const v=new Float32Array(data.buffer,data.byteOffset+start,n*10);
    const idx=new Uint32Array(data.buffer,data.byteOffset+start+n*40,ni);
    if(!ni)throw new Error('Unexpected nonindexed car');
    const fraction=i===1?(mat>=4?.17:(wheel?.20:.30)):i===2?.38:.65;
    let reduced=idx;
    if(ni>3000){
      const attrib=new Float32Array(5*n);
      for(let k=0;k<n;k++)attrib.set(v.subarray(k*10+3,k*10+8),k*5);
      const [result,error]=opt.simplifyWithAttributes(idx,v,10,attrib,5,
        [.035,.035,.035,mat>=4?.6:.005,mat>=4?.6:.005],null,
        Math.floor(ni*fraction/3)*3,mat>=4?.0018:.0035,['RegularizeLight']);
      reduced=result;
    }
    const [remap,count]=opt.compactMesh(reduced);
    const bytes=Buffer.alloc(count*40);
    for(let j=0;j<remap.length;j++)if(remap[j]<count)
      data.copy(bytes,40*remap[j],start+40*j,start+40*j+40);
    h.writeInt32LE(count,20);h.writeInt32LE(reduced.length,24);
    chunks.push(h,bytes,Buffer.from(reduced.buffer,reduced.byteOffset,reduced.byteLength));
    total+=ni;after+=reduced.length;
    start+=40*n+4*ni;
  }
  if(start!==data.byteLength)throw new Error('Layout mismatch');
  fs.writeFileSync(out+name,Buffer.concat(chunks));
  console.log(name,total/3,after/3);
}
