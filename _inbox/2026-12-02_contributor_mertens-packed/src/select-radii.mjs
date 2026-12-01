import fs from 'node:fs';

const filename = process.argv[2];
const cutoff = Number(process.argv[3] ?? 200000);
if (!filename || !(cutoff > 0)) throw new Error('Usage: node AssessRS.mjs ordinates.txt [cutoff]');

const pi2 = 2 * Math.PI;




function momentSeries(pole, degree) {
  const a = pi2 * (2 * pole - 1);
  function multiply(x, y) {
    const z = Array(degree + 1).fill(0);
    for (let i = 0; i < x.length && i <= degree; ++i) {
      for (let j = 0; j < y.length && i + j <= degree; ++j) z[i + j] += x[i] * y[j];
    }
    return z;
  }
  function sinc(poly) {
    let coeff = 1;
    let pow = [1];
    const result = Array(degree + 1).fill(0);
    result[0] = 1;
    const squared = multiply(poly, poly);
    for (let k = 1; 2 * k <= degree; ++k) {
      coeff /= -(2 * k) * (2 * k + 1);
      pow = multiply(pow, squared);
      for (let j = 0; j <= degree; ++j) result[j] += coeff * pow[j];
    }
    return result;
  }
  const sign = pole === 0.25 ? -1 : 1;
  const numerator = multiply([sign * a / pi2, sign], sinc([0, a, pi2]));
  const denominator = sinc([0, pi2]);
  for (let k = 0; k <= degree; ++k) {
    for (let j = 1; j <= k; ++j) numerator[k] -= denominator[j] * numerator[k - j];
  }
  return numerator;
}

const series = [0.25, 0.75].map(p => momentSeries(p, 16));

function correction(p) {
  const j = p < .5 ? 0 : 1;
  const u = p - (j === 0 ? .25 : .75);
  if (Math.abs(u) < .06) {
    const c = series[j];
    let value = 0;
    let d3 = 0;
    for (let k = c.length - 1; k >= 0; --k) value = value * u + c[k];
    for (let k = c.length - 1; k >= 3; --k) d3 = d3 * u + k * (k - 1) * (k - 2) * c[k];
    return [value, -d3 / (96 * Math.PI ** 2)];
  }
  const phi = pi2 * (p*p - p - 1/16);
  const phi1 = pi2 * (2*p - 1);
  const phi2 = 2 * pi2;
  const cp = Math.cos(phi), sp = Math.sin(phi);
  const den = Math.cos(pi2 * p), den1 = -pi2 * Math.sin(pi2 * p);
  const den2 = -(pi2 ** 2) * den, den3 = -(pi2 ** 2) * den1;
  const f = cp / den;
  const f1 = (-sp * phi1 - den1 * f) / den;
  const f2 = (-cp * phi1 ** 2 - sp * phi2 - den2 * f - 2 * den1 * f1) / den;
  const f3 = (sp * phi1 ** 3 - 3 * cp * phi1 * phi2 - den3 * f - 3 * den2 * f1 - 3 * den1 * f2) / den;
  return [f, -f3 / (96 * Math.PI ** 2)];
}

const weightedNu = Math.ceil(Math.sqrt((cutoff + 1) / pi2));
const reciprocalRoots = Array.from({length: weightedNu + 1}, (_, n) => 1 / Math.sqrt(n));
const logs = Array.from({length: weightedNu + 1}, (_, n) => Math.log(n));

function values(t) {
  const T = t / pi2;
  const s = Math.sqrt(T), nu = Math.floor(s);
  const theta = t / 2 * (Math.log(T) - 1) - Math.PI / 8 + 1 / (48*t) + 7 / (5760*t**3);
  let main = 0;
  for (let n = 1; n <= nu; ++n) main += Math.cos(theta - t*logs[n]) * reciprocalRoots[n];
  const [c, c1] = correction(s-nu);
  const signedScale = (nu % 2 === 0 ? 1 : -1) * T**(-.25);
  const val = 2 * main - signedScale * (c + c1/s);
  const err = 6.25 * T**(-1.25) + (1/32) * T**(-3.75);
  return [val, err];
}


const words = fs.readFileSync(filename, 'ascii').trim().split(/\s+/);
const zeros = words.map(Number);
const widths = [8e-6, 16e-6, 24e-6, 40e-6, 60e-6, 80e-6, 100e-6, 150e-6,
  200e-6, 300e-6, 450e-6, 600e-6, 800e-6, .0012, .0018, .0025, .0035, .005, .01, .02, .04];
const heights = [0, 500, 750, 1000, 1500, 2000, 2500, 3000, 4000, 5000, 6000, 10000, 20000, 50000, 100000, 200000, 1132490];
const emWidth = 50e-6;
const guard = 1.5e-6;
const bands = heights.slice(1).map((to, i) => ({
  from: heights[i], to, rows: 0, rs: 0, em: 0, mostRSWidth: 0, chosenWidthCount: widths.map(() => 0),
  errorAllEM: 0, errorMixed: 0, directEMCost: 0,
}));

function transport(t, radius) {
  return 2 * radius * (1/(t-radius)**2 + 33.000006/(t-radius));
}


const cutoffEM = 2500;
const q = 10n**9n, scale = 10n**17n;
const packed = Buffer.alloc(4 * zeros.length);
let transportUnits = 0n;
let massUnits = 0n;
let lastRight = 0n;
let minGapUnits = null;
let minLeft = null;
let missingAboveCut = 0;
let candidateRows = 0;
let emRows = 0;
let maxRadiusUnits = 0n;

function recordCandidate(i, t, chosen) {
  const useEM = t < cutoffEM || chosen === null;
  if (useEM) ++emRows;
  if (chosen === null && t >= cutoffEM) ++missingAboveCut;
  const w = useEM ? emWidth : chosen;
  const r = BigInt(Math.round(w * Number(q)));
  const c = BigInt(words[i].replace('.', ''));
  if (c <= r) throw new Error('Nonpositive left endpoint');
  const d = c - r;
  packed.writeUInt32LE(Number(r), 4*candidateRows);
  ++candidateRows;
  if (r > maxRadiusUnits) maxRadiusUnits = r;
  if (minLeft === null || d < minLeft) minLeft = d;
  if (i > 0) {
    if (d <= lastRight) throw new Error('Consecutive brackets intersect');
    const gap = d - lastRight;
    if (minGapUnits === null || gap < minGapUnits) minGapUnits = gap;
  }
  lastRight = c + r;
  const e = 2n*r*(1000000n*q + 33000006n*d)*scale/(1000000n*d*d) + 1n;
  const m = 4n*q*q*scale/(q*q + 4n*lastRight*lastRight);
  transportUnits += e;
  massUnits += m;
}

for (let i=0, j=0; i<zeros.length && j<bands.length; ++i) {
  const t = zeros[i];
  if (t >= cutoff) break;
  while (j<bands.length && t >= bands[j].to) ++j;
  if (j===bands.length) break;
  const row = bands[j];
  const limit = .49 * Math.min(i > 0 ? t - zeros[i-1] : t, zeros[i+1] - t);
  let first = 0;
  // Estimate a starting tier so the low band never has to run many doomed evaluations.
  if (t >= 105 && t < 30000) {
    const probe = 0.0003;
    const [v, e] = values(t-probe);
    const minLikely = probe * e / (1.1 * Math.abs(v));
    while (first < widths.length && widths[first] < minLikely) ++first;
  }
  let chosen = null;
  if (t >= 101) {
    for (let k = first; k < widths.length && widths[k] <= limit; ++k) {
      const w = widths[k];
      const [l, le] = values(t - w);
      const [r, re] = values(t + w);
      if (l * r < 0 && Math.abs(l) > le + guard && Math.abs(r) > re + guard) {
        chosen = w;
        ++row.chosenWidthCount[k];
        break;
      }
    }
  }
  recordCandidate(i, t, chosen);
  ++row.rows;
  row.errorAllEM += transport(t, emWidth);
  if (chosen === null) {
    ++row.em;
    row.errorMixed += transport(t, emWidth);
    row.directEMCost += .24 * t;
  } else {
    ++row.rs;
    row.errorMixed += transport(t, chosen);
    row.mostRSWidth = Math.max(row.mostRSWidth, chosen);
  }
}

const scenarios = heights.slice(1).map(onlyEMTo => ({
  onlyEMTo,
  emRows: bands.reduce((sum, band) => sum + (band.to <= onlyEMTo ? band.rows : band.em), 0),
  emDirichletTermsUpperEstimate: Math.round(bands.reduce((sum, band) => sum + (
    band.to <= onlyEMTo ? .12 * (band.from + band.to) * band.rows : band.directEMCost), 0)),
  phaseTransport: bands.reduce((sum, band) => sum + (
    band.to <= onlyEMTo ? band.errorAllEM : band.errorMixed), 0),
}));

if (transportUnits*1000n > 77n*scale) throw new Error('Paired transport over budget');
if (massUnits*100000000n < 2309372n*scale) throw new Error('Insufficient squared mass');
if (lastRight > 1132490n*q) throw new Error('Last root interval meets the cutoff');
const exactIntegerChecks = {
  candidateRows, cutoffEM, emRows, missingAboveCut, transportUnits, massUnits,
  minGapUnits, minLeft, lastRight, maxRadiusUnits,
};
console.log(JSON.stringify({guard, emWidth, widths, bands, scenarios, exactIntegerChecks},
  (_key, value) => typeof value === 'bigint' ? value.toString() : value, 2));
const output = process.env.MERTENS_ADAPTIVE_RADII_OUTPUT;
if (output) fs.writeFileSync(output, packed.subarray(0, 4*candidateRows));