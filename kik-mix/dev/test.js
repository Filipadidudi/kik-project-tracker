const fs = require("fs"), { Sim, BS } = require("./simu.js"), SR = 44100, DUR = 12, N = Math.floor(SR * DUR / BS) * BS;
const OUTDIR = process.argv[2];
let seed = 1; const rnd = () => (seed = (seed * 16807) % 2147483647) / 1073741823.5 - 1;
const mk = () => [new Float64Array(N), new Float64Array(N)], beat = 60 / 90, mtof = m => 440 * 2 ** ((m - 69) / 12);
function hit(tr, t, len, fn) { const s = Math.floor(t * SR); for (let n = 0; n < len * SR && s + n < N; n++) { const v = fn(n / SR); tr[0][s + n] += v; tr[1][s + n] += v; } }
function saw(tr, t, len, notes, { lp, a = .01, r = .1, amp = .1, det = .006 }) { // synthé polyphonique stéréo filtré
  const s = Math.floor(t * SR), k = 1 - Math.exp(-2 * Math.PI * lp / SR);
  for (let c = 0; c < 2; c++) { const ph = notes.flatMap(m => [1 - det, 1, 1 + det].map(d => ({ p: (rnd() + 1) / 2, f: mtof(m) * (c ? d : 2 - d) / SR }))); let y1 = 0, y2 = 0;
    for (let n = 0; n < (len + r) * SR && s + n < N; n++) { const x = n / SR; let v = 0; for (const o of ph) { o.p = (o.p + o.f) % 1; v += 2 * o.p - 1; }
      y1 += k * (v - y1); y2 += k * (y1 - y2); tr[c][s + n] += amp * y2 / notes.length * Math.min(1, x / a) * (x < len ? 1 : 1 - (x - len) / r); } } }
function song() {
  const T = {}; for (const k of ["Kick", "808", "Snare", "Hi-Hat", "Lead synth", "Pluck synth", "Synth chords", "Synth keys", "Pad"]) T[k] = mk();
  const ch = [[57, 60, 64], [53, 57, 60], [48, 52, 55], [55, 59, 62]];
  for (let b = 0; b * beat < DUR; b++) { const t = b * beat, c = ch[Math.floor(b / 4) % 4];
    if (b % 4 === 0 || b % 4 === 2) hit(T.Kick, t + (b % 4 === 2 ? beat / 2 : 0), .3, x => .35 * Math.sin(2 * Math.PI * (55 * x + 2 * (1 - Math.exp(-x * 60)))) * Math.exp(-x * 9));
    if (b % 2 === 1) { hit(T.Snare, t, .25, x => .25 * (rnd() * .7 + .5 * Math.sin(2 * Math.PI * 190 * x)) * Math.exp(-x * 18)); }
    for (let h = 0; h < 4; h++) { let p = 0; hit(T["Hi-Hat"], t + h * beat / 4, .05, x => { const w = rnd(), v = w - p; p = w; return .3 * v * Math.exp(-x * 80); }); }
    if (b % 2 === 0) hit(T["808"], t, beat * 1.8, x => .75 * Math.tanh(1.6 * Math.sin(2 * Math.PI * mtof(c[0] - 24) * x)) * Math.exp(-x * 1.2) * Math.min(1, x * 200));
    saw(T["Lead synth"], t, beat * .7, [c[b % 3] + 12], { lp: 3500, amp: .1 });
    for (let h = 0; h < 2; h++) saw(T["Pluck synth"], t + h * beat / 2, .12, [c[(b + h) % 3] + 12], { lp: 2500, amp: .2 });
    if (b % 4 === 0) { saw(T["Synth chords"], t, beat * 3.8, c, { lp: 1800, amp: .35 }); saw(T["Synth keys"], t, beat * 3.8, c.map(x => x), { lp: 1200, amp: .45, a: .03 }); saw(T.Pad, t, beat * 4, [...c, c[0] + 12], { lp: 900, amp: .4, a: .4, r: .4 }); } }
  return T;
}
function run(T, rename = {}) {
  const sim = new Sim(SR), names = Object.keys(T), dev = names.map(n => sim.device("KIK Mix Piste.amxd", rename[n] || n)), brain = sim.device("KIK Mix Cerveau.amxd", "Master");
  [...dev, brain].forEach(d => d.start());
  const pass = (rec) => { const mix = mk(), each = names.map(mk);
    for (let s = 0; s < N; s += BS) { sim.advance(); dev.forEach((d, i) => { const o = d.process(T[names[i]][0].slice(s, s + BS), T[names[i]][1].slice(s, s + BS)); if (rec) for (let c = 0; c < 2; c++) for (let n = 0; n < BS; n++) { mix[c][s + n] += o[c][n]; each[i][c][s + n] = o[c][n]; } }); }
    return { mix, each }; };
  const dry = pass(true);
  brain.set("Ecouter", 1); pass(false); brain.set("Mixer", 1);
  for (let i = 0; i < SR / BS; i++) { sim.advance(); }
  const settle = () => { for (let i = 0; i < 200; i++) { sim.advance(); dev.forEach(d => d.process(new Float64Array(BS), new Float64Array(BS))); } };
  settle();
  const report = brain.texts(), wet = pass(true);
  brain.set("Avant Apres", 1); settle(); const before = pass(true); brain.set("Avant Apres", 0);
  return { sim, dev, brain, names, dry, wet, before, report };
}
const db = x => 20 * Math.log10(Math.max(x, 1e-9)), rms = ([a, b]) => { let s = 0; for (let n = 0; n < a.length; n++) s += a[n] ** 2 + b[n] ** 2; return Math.sqrt(s / 2 / a.length); }, pk = ([a, b]) => { let p = 0; for (let n = 0; n < a.length; n++) p = Math.max(p, Math.abs(a[n]), Math.abs(b[n])); return p; };
function wav(f, [a, b]) { const B = Buffer.alloc(44 + N * 4); B.write("RIFF"); B.writeUInt32LE(36 + N * 4, 4); B.write("WAVEfmt ", 8); B.writeUInt32LE(16, 16); B.writeUInt16LE(1, 20); B.writeUInt16LE(2, 22); B.writeUInt32LE(SR, 24); B.writeUInt32LE(SR * 4, 28); B.writeUInt16LE(4, 32); B.writeUInt16LE(16, 34); B.write("data", 36); B.writeUInt32LE(N * 4, 40); for (let n = 0; n < N; n++) { B.writeInt16LE(Math.round(32767 * Math.max(-1, Math.min(1, a[n]))), 44 + n * 4); B.writeInt16LE(Math.round(32767 * Math.max(-1, Math.min(1, b[n]))), 46 + n * 4); } fs.writeFileSync(f, B); }
module.exports = { song, run, db, rms, pk, wav, SR, BS, N, mk };
const SCEN = {
  base: T => [T, {}],
  // avec voix : bruit formantique 300-3k modulé, façon rap
  voix: T => { const v = mk(); let y = 0, p = 0; for (let n = 0; n < N; n++) { const t = n / SR, on = (t % 2.6) < 2.1 && (t * 6 % 1) < .7; p = (p + 130 / SR) % 1; const x = (2 * p - 1) * (on ? 1 : 0); y += .25 * (x - y); v[0][n] = v[1][n] = .08 * y + .05 * (x - y) * (on ? 1 : 0); } return [{ ...T, "Voix lead": v }, {}]; },
  // batterie sur une seule piste, piste muette, nom inconnu
  drumrack: T => { const d = mk(); for (const k of ["Kick", "Snare", "Hi-Hat"]) for (let c = 0; c < 2; c++) for (let n = 0; n < N; n++) d[c][n] += T[k][c][n]; return [{ "Drum Rack": d, "808": T["808"], "Lead synth": T["Lead synth"], "3-Audio": T["Synth keys"], "Synth chords": T["Synth chords"], Pad: mk() }, {}]; },
};
const gainT = (tr, d) => tr.map(c => c.map(v => v * 10 ** (d / 20)));
// départ plausible : la basse et la batterie portent le morceau, les synthés sont un peu empilés
const REAL = { Kick: 6, "808": -1, Snare: 8, "Hi-Hat": -6, "Lead synth": 2, "Pluck synth": -4, "Synth chords": -5, "Synth keys": -7, Pad: -6 };
SCEN.realiste = T => [Object.fromEntries(Object.entries(T).map(([k, v]) => [k, gainT(v, REAL[k] - 6)])), {}];
SCEN.serum = T => [SCEN.realiste(T)[0], { "808": "3-Serum" }]; // basse non reconnue par son nom
if (require.main === module) {
  const name = process.argv[3] || "base", [T, ren] = SCEN[name](song()), t0 = Date.now(), r = run(T, ren);
  console.log("=== " + name, (Date.now() - t0) / 1000, "s | erreurs js:", r.sim.errors);
  const trans = Math.max(...r.names.map((n, i) => { let e = 0; for (let k = 0; k < N; k++) e = Math.max(e, Math.abs(r.dry.each[i][0][k] - T[n][0][k])); return e; }));
  console.log("transparence avant mix (écart max):", trans.toExponential(1));
  r.names.forEach((n, i) => { const v = k => r.dev[i].val(k); console.log(n.padEnd(13), "avant", db(rms(r.dry.each[i])).toFixed(1).padStart(6), "après", db(rms(r.wet.each[i])).toFixed(1).padStart(6), "crête", db(pk(r.wet.each[i])).toFixed(1), "| gain", v("Gain"), "pan", v("Pan"), "hp", v("Coupe-bas"), "|", [1, 2, 3].map(k => v(`Zone ${k} dB`) ? v(`Zone ${k} freq`) + "Hz " + v(`Zone ${k} dB`) : "-").join(", "), "| duck", v("Duck kick"), "ref", v("Ref kick").toFixed(1), "|", r.dev[i].texts()[1]); });
  console.log("crête: départ", db(pk(r.dry.mix)).toFixed(1), "après", db(pk(r.wet.mix)).toFixed(1), "| rms 'Avant' égalisé", db(rms(r.before.mix)).toFixed(1), "'Après'", db(rms(r.wet.mix)).toFixed(1));
  const mel = r.names.map((n, i) => i).filter(i => /synth|pad|audio/i.test(r.names[i])), front = r.names.includes("Voix lead") ? r.names.indexOf("Voix lead") : r.names.indexOf("Lead synth");
  const emerge = P => db(rms(P.each[front])) - 10 * Math.log10(mel.filter(i => i !== front).reduce((q, i) => q + rms(P.each[i]) ** 2, 0));
  console.log("émergence de", r.names[front], "face aux synthés: avant", emerge(r.dry).toFixed(1), "dB, après", emerge(r.wet).toFixed(1), "dB");
  const bi = r.names.indexOf("808"), low = P => db(rms(P.each[bi])) - 10 * Math.log10(r.names.reduce((q, n, i) => q + (i === bi ? 0 : rms(P.each[i]) ** 2), 0));
  const dBasse = low(r.wet) - low(r.dry); console.log("basse face au reste: avant", low(r.dry).toFixed(1), "dB, après", low(r.wet).toFixed(1), "dB", dBasse < -2.5 ? "<<< ÉCHEC : LA BASSE DISPARAÎT" : "(ok)");
  const rel = (P, i) => db(rms(P.each[i])) - db(Math.sqrt(r.names.reduce((q, n, j) => q + (j === i ? 0 : rms(P.each[j]) ** 2), 0)));
  const ch = r.names.map((n, i) => [n, rms(r.dry.each[i]) ? rel(r.wet, i) - rel(r.dry, i) : 0]), perdu = ch.filter(([n, d]) => d < (/808|Kick|Snare|Drum|Lead|Voix/.test(n) ? -2.5 : -6));
  console.log("évolution face au reste:", ch.map(([n, d]) => n + " " + d.toFixed(1)).join(", "), perdu.length ? "<<< ÉCHEC " + perdu : "(ok)");
  // la basse baisse-t-elle pendant le kick ?
  const b = r.names.indexOf("808"), g = t => { let p = 0, q = 0; for (let n = Math.floor(t * SR); n < (t + .03) * SR; n++) { p += r.wet.each[b][0][n] ** 2; q += T["808"][0][n] ** 2; } return 10 * Math.log10(p / q); };
  if (b >= 0) console.log("gain 808 pendant le kick", g(.03).toFixed(1), "dB, loin du kick", g(.8).toFixed(1), "dB");
  console.log(r.report.join("\n"));
  if (OUTDIR && OUTDIR !== "-") { wav(`${OUTDIR}/${name}_avant.wav`, r.before.mix); wav(`${OUTDIR}/${name}_apres.wav`, r.wet.mix); }
}
