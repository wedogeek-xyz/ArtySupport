// Minimal PAC1 reader: node pak.js <pak> list [filter] | node pak.js <pak> cat <path>
const fs=require('fs'),zlib=require('zlib');
const [pak,cmd,arg]=process.argv.slice(2);
const b=fs.readFileSync(pak);
let p=12, file=null;
while(p<b.length){const id=b.toString('latin1',p,p+4);const sz=b.readUInt32BE(p+4);if(id==='FILE')file=[p+8,p+8+sz];p+=8+sz;}
const out=[];let q=file[0];
function rd(prefix){const t=b[q];const nl=b[q+1];const name=b.toString('latin1',q+2,q+2+nl);q+=2+nl;
 if(t===0){const n=b.readUInt32LE(q);q+=4;const pre=prefix?prefix+'/'+name:name;for(let i=0;i<n;i++)rd(pre);}
 else{const off=b.readUInt32LE(q),cs=b.readUInt32LE(q+4),os=b.readUInt32LE(q+8),comp=b[q+18];q+=24;out.push({path:(prefix?prefix+'/':'')+name,off,cs,os,comp});}}
rd('');
if(cmd==='list'){for(const e of out)if(!arg||e.path.includes(arg))console.log(e.path);}
else if(cmd==='cat'){const e=out.find(e=>e.path.endsWith(arg));if(!e){console.error('not found');process.exit(1);}
 let d=b.slice(e.off,e.off+e.cs);if(e.cs!==e.os)d=zlib.inflateSync(d);process.stdout.write(d);}
