// node extract.js <pak> <outdir> <prefixFilter> [regex]
const fs=require('fs'),zlib=require('zlib'),path=require('path');
const [pak,outdir,pre,re]=process.argv.slice(2);const rx=re?new RegExp(re):null;
const b=fs.readFileSync(pak);let p=12,file=null;
while(p<b.length){const id=b.toString('latin1',p,p+4);const sz=b.readUInt32BE(p+4);if(id==='FILE')file=[p+8];p+=8+sz;}
let q=file[0],n=0;
function rd(prefix){const t=b[q],nl=b[q+1],name=b.toString('latin1',q+2,q+2+nl);q+=2+nl;
 if(t===0){const c=b.readUInt32LE(q);q+=4;const pr=prefix?prefix+'/'+name:name;for(let i=0;i<c;i++)rd(pr);}
 else{const off=b.readUInt32LE(q),cs=b.readUInt32LE(q+4),os=b.readUInt32LE(q+8);q+=24;const fp=(prefix?prefix+'/':'')+name;
  if(fp.startsWith(pre)&&(!rx||rx.test(fp))){let d=b.slice(off,off+cs);if(cs!==os)d=zlib.inflateSync(d);const o=path.join(outdir,fp);fs.mkdirSync(path.dirname(o),{recursive:true});fs.writeFileSync(o,d);n++;}}}
rd('');console.log(pak,n);
