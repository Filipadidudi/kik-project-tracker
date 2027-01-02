// La basse ne doit disparaître dans aucun cas
const assert = require("assert"), { Sim, BS } = require("./simu.js");
const P = ["Gain", "Pan", "Coupe-bas", "Duck kick", "Ref kick", "Zone 1 freq", "Zone 1 dB", "Zone 2 freq", "Zone 2 dB", "Zone 3 freq", "Zone 3 dB"];
function setup(sr, names) { const sim = new Sim(sr), d = names.map(n => sim.device("KIK Mix Piste.amxd", n)), b = sim.device("KIK Mix Cerveau.amxd", "Master"); [...d, b].forEach(x => x.start()); return { sim, d, b, sr, n: 0 }; }
const src = { Kick: t => .6 * Math.sin(2 * Math.PI * 58 * t) * Math.exp(-(t % .5) * 9), Basse: t => .5 * Math.sin(2 * Math.PI * 44 * t), "Synth A": t => .3 * (((t * 220) % 1) - .5), "Synth B": t => .5 * (((t * 262) % 1) - .5) };
function play(w, sec, out) { for (let i = 0; i < sec * w.sr / BS; i++) { w.sim.advance(); w.d.forEach(d => { const x = Float64Array.from({ length: BS }, (_, k) => (src[d.track.name] || (() => 0))((w.n + k) / w.sr)); const o = d.process(x, x); assert(o.every(c => c.every(Number.isFinite)), "son invalide"); if (out) out(d, x, o); }); w.n += BS; } }
const vals = w => w.d.map(d => P.map(p => d.val(p)));
function mix(w, sec = 4) { w.b.set("Ecouter", 1); play(w, sec); w.b.set("Mixer", 1); play(w, 1); return vals(w); }
const all = Object.keys(src), near = (a, b, t, m) => a.forEach((r, i) => r.forEach((v, j) => assert(Math.abs(v - b[i][j]) <= t * (/freq|bas/.test(P[j]) ? 200 : 1), `${m} ${all[i]} ${P[j]} ${v} / ${b[i][j]}`)));
const ok = s => console.log("ok  " + s);
let w;
for (const lvl of [-12, 0, 8]) for (const inten of [30, 60, 100]) { const b0 = src.Basse; src.Serum = t => b0(t) * 10 ** (lvl / 20); w = setup(44100, ["Kick", "Serum", "Synth A", "Synth B"]); w.b.set("Intensite", inten);
  mix(w); const e = [0, 0, 0, 0].map(() => [0, 0]); play(w, 2, (x, i, o) => { const q = e[w.d.indexOf(x)]; for (let k = 0; k < BS; k++) { q[0] += i[k] ** 2; q[1] += (o[0][k] ** 2 + o[1][k] ** 2) / 2; } });
  const rel = j => 10 * Math.log10(e[1][j] / (e[0][j] + e[2][j] + e[3][j])), d = rel(1) - rel(0); assert(d > -2.5, `basse ${d} dB (niveau ${lvl}, intensité ${inten})`); assert.equal(w.d[1].val("Pan"), 0); assert(w.d[1].val("Coupe-bas") < 30); }
ok("la basse ne disparaît jamais (9 combinaisons, piste nommée Serum)");
