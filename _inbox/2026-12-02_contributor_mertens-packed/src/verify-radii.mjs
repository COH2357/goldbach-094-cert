import fs from 'node:fs';
import {performance} from 'node:perf_hooks';

const [ordinatesFile, widthsFile] = process.argv.slice(2);
const start = performance.now();
const beforeCPU = process.cpuUsage();
const ordinates = fs.readFileSync(ordinatesFile, 'ascii').trim().split(/\s+/);
const widths = fs.readFileSync(widthsFile);
if (widths.length % 4 !== 0) throw new Error('Truncated radius field');
const count = widths.length / 4;
const Q = 1000000000n;
const S = 100000000000000000n;
const cutoff = 1132490n*Q;
let first = 0n;
let previousRight = 0n;
let minGap = cutoff;
let transport = 0n;
let mass = 0n;
for (let i=0;i<count;++i) {
  if (!/^\d+\.\d{9}$/.test(ordinates[i])) throw new Error('Invalid ordinate at row '+i);
  const c = BigInt(ordinates[i].replace('.', ''));
  const r = BigInt(widths.readUInt32LE(4*i));
  if (r === 0n || r >= c) throw new Error('Invalid radius at row '+i);
  const l=c-r, u=c+r;
  if (i===0) first=l;
  else {
    if (l<=previousRight) throw new Error('Gap violation at row '+i);
    const gap = l-previousRight;
    if (gap<minGap) minGap=gap;
  }
  transport += 2n*r*(1000000n*Q+33000006n*l)*S/(1000000n*l*l)+1n;
  mass += 4n*Q*Q*S/(Q*Q+4n*u*u);
  previousRight=u;
}
if (count!==2001050 || previousRight>cutoff || transport*1000n>77n*S ||
    mass*100000000n<2309372n*S) throw new Error('A summary check failed');
if (BigInt(ordinates[count].replace('.', '')) <= cutoff) throw new Error('Candidate table omitted a center');
const cpu=process.cpuUsage(beforeCPU);
const stats = {count, first, last:previousRight, minGap, transport, mass, wallSeconds:(performance.now()-start)/1000,
  cpuSeconds:(cpu.user+cpu.system)/1e6, peakRSSKiB:process.resourceUsage().maxRSS};
console.log(JSON.stringify(stats, (_k,v)=>typeof v==='bigint'?v.toString():v, 2));