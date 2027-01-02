// Cas à risque, sur des signaux courts
const assert = require("assert"), { Sim, BS } = require("./simu.js");
const P = ["Gain", "Pan", "Coupe-bas", "Duck kick", "Ref kick", "Zone 1 freq", "Zone 1 dB", "Zone 2 freq", "Zone 2 dB", "Zone 3 freq", "Zone 3 dB"];
function setup(sr, names) { const sim = new Sim(sr), d = names.map(n => sim.device("KIK Mix Piste.amxd", n)), b = sim.device("KIK Mix Cerveau.amxd", "Master"); [...d, b].forEach(x => x.start()); return { sim, d, b, sr, n: 0 }; }
const src = { Kick: t => .6 * Math.sin(2 * Math.PI * 58 * t) * Math.exp(-(t % .5) * 9), Basse: t => .5 * Math.sin(2 * Math.PI * 44 * t), "Synth A": t => .3 * (((t * 220) % 1) - .5), "Synth B": t => .5 * (((t * 262) % 1) - .5) };
function play(w, sec, out) { for (let i = 0; i < sec * w.sr / BS; i++) { w.sim.advance(); w.d.forEach(d => { const x = Float64Array.from({ length: BS }, (_, k) => (src[d.track.name] || (() => 0))((w.n + k) / w.sr)); const o = d.process(x, x); assert(o.every(c => c.every(Number.isFinite)), "son invalide"); if (out) out(d, x, o); }); w.n += BS; } }
const vals = w => w.d.map(d => P.map(p => d.val(p)));
function mix(w, sec = 4) { w.b.set("Ecouter", 1); play(w, sec); w.b.set("Mixer", 1); play(w, 1); return vals(w); }
const all = Object.keys(src), near = (a, b, t, m) => a.forEach((r, i) => r.forEach((v, j) => assert(Math.abs(v - b[i][j]) <= t * (/freq|bas/.test(P[j]) ? 200 : 1), `${m} ${all[i]} ${P[j]} ${v} / ${b[i][j]}`)));
const ok = s => console.log("ok  " + s);

let w = setup(44100, all), v1 = mix(w); near(v1, mix(w), .6, "remix"); ok("mixer deux fois donne le même résultat (pas d'empilement)");
near(v1, mix(setup(48000, all)), .6, "48k"); near(v1, mix(setup(96000, all)), 2, "96k"); ok("réglages stables : 48 kHz à 0.6 dB près, 96 kHz à 2 dB près");

// réouverture : nouveaux devices, Live restaure les paramètres avant l'initialisation
const sim = new Sim(44100), d = all.map(n => sim.device("KIK Mix Piste.amxd", n)); d.forEach((x, i) => P.forEach((p, j) => x.ui[p].st.v = v1[i][j])); d.forEach(x => x.start());
const w3 = { sim, d, sr: 44100, n: 0 }; play(w3, .3); let a = {}; play(w3, 1, (x, i, o) => { const s = a[x.track.name] ||= [0, 0]; for (let k = 0; k < BS; k++) { s[0] += i[k] ** 2; s[1] += o[0][k] ** 2 + o[1][k] ** 2; } });
const got = 10 * Math.log10(a["Synth B"][1] / a["Synth B"][0] / 2), g = v1[3][0]; assert(got < g + .5 && got > g - 8, `réouverture ${got} / ${g}`); ok("le mix est conservé à la réouverture");

w = setup(44100, all); w.b.set("Mixer", 1); play(w, 1); assert(w.b.texts().some(t => /Rien entendu/.test(t))); assert(vals(w).every(r => r[0] === 0)); ok("Mixer sans écoute : message clair, aucun réglage touché");
w = setup(44100, []); w.b.set("Mixer", 1); play(w, 1); assert(w.b.texts().some(t => /Aucune piste/.test(t))); ok("aucune piste : message clair");
w = setup(44100, all); w.d[3].set("Role", 13); mix(w); assert.equal(w.d[3].val("Gain"), 0); play(w, .2, (x, i, o) => x === w.d[3] && o[0].forEach((v, k) => assert(Math.abs(v - i[k]) < 1e-9))); ok("rôle Ignorer : le son n'est pas touché");
w.d[2].set("Actif", 0); play(w, .2); play(w, .2, (x, i, o) => x === w.d[2] && o[0].forEach((v, k) => assert(Math.abs(v - i[k]) < 1e-9))); ok("Éteint : le son n'est pas touché");
w = setup(44100, all); w.d[1].track.fader = .6; const m1 = mix(w); assert.equal(w.d[1].track.fader, .6); ok("les faders ne bougent pas");
src["Basse -10"] = t => src.Basse(t) * 10 ** -.5; near(m1, mix(setup(44100, ["Kick", "Basse -10", "Synth A", "Synth B"])), .3, "fader"); ok("le mix tient compte des faders");
// projet préparé avec la V1.1 (faders remis à 0, origine mémorisée) puis faders restaurés
w = setup(44100, all); w.d[1].ui["Fader origine"].st.v = -10; w.d.forEach(d => d.start()); const m2 = mix(w); w.b.set("Remettre faders", 1); w.sim.advance();
assert(Math.abs(w.d[1].track.fader - .6) < .002); assert(Math.abs(w.d[1].val("Gain") - 10 - m2[1][0]) < .1); assert.equal(w.d[1].val("Fader origine"), 0);
near([m2[0], m1[1]], [m1[0], w.d[1] && P.map(p => w.d[1].val(p))], .3, "restaurés"); const m3 = mix(w); near(m1, m3, .3, "remix"); ok("Remettre mes faders : faders revenus, mix inchangé");
// "Son : ORIGINAL" doit redonner exactement le son de départ, faders d'origine compris
const ratio = (x, d) => { let a = 0, b = 0; play(w, .2); play(w, .5, (q, i, o) => { if (q === d) for (let k = 0; k < BS; k++) { a += i[k] ** 2; b += o[0][k] ** 2; } }); return 10 * Math.log10(b / a); };
w = setup(44100, all); mix(w); w.b.set("Avant Apres", 1); play(w, .3);
play(w, .3, (x, i, o) => o.forEach(c => c.forEach((v, k) => assert(Math.abs(v - i[k]) < 1e-9)))); ok("ORIGINAL : son de départ à l'identique");
assert(w.b.texts().includes("Tu entends : ton ORIGINAL, tel quel")); w.b.set("Avant Apres", 0); assert(w.b.texts().includes("Tu entends : le MIX KIK")); ok("le texte dit ce qu'on entend");
w = setup(44100, all); w.d[1].ui["Fader origine"].st.v = -10; w.d[3].ui["Fader origine"].st.v = 2; w.d.forEach(d => d.start()); mix(w); w.b.set("Avant Apres", 1);
assert(Math.abs(ratio(0, w.d[1]) + 10) < .05); assert(Math.abs(ratio(0, w.d[3]) - 2) < .05); assert(Math.abs(ratio(0, w.d[2])) < .05); ok("ORIGINAL retrouve les faders d'origine d'un projet V1.1");
w.b.set("Avant Apres", 0); w.d[1].track.fader = .75; w.b.set("Avant Apres", 1); assert(Math.abs(ratio(0, w.d[1]) + 6) < .05); ok("... même si le fader a été retouché depuis");
w = setup(44100, all); w.b.set("Intensite", 0); mix(w).forEach(r => assert(r[0] === 0 && r[2] === 20 && r[6] === 0)); assert(w.b.texts().some(t => /Intensité à 0/.test(t))); ok("intensité 0 : rien n'est touché");
// protection de la basse, à toutes les intensités et quel que soit son niveau de départ
for (const lvl of [-12, 0, 8]) for (const inten of [30, 60, 100]) { const b0 = src.Basse; src.Serum = t => b0(t) * 10 ** (lvl / 20); w = setup(44100, ["Kick", "Serum", "Synth A", "Synth B"]); w.b.set("Intensite", inten);
  mix(w); const e = [0, 0, 0, 0].map(() => [0, 0]); play(w, 2, (x, i, o) => { const q = e[w.d.indexOf(x)]; for (let k = 0; k < BS; k++) { q[0] += i[k] ** 2; q[1] += (o[0][k] ** 2 + o[1][k] ** 2) / 2; } });
  const rel = j => 10 * Math.log10(e[1][j] / (e[0][j] + e[2][j] + e[3][j])), d = rel(1) - rel(0); assert(d > -2.5, `basse ${d} dB (niveau ${lvl}, intensité ${inten})`); assert.equal(w.d[1].val("Pan"), 0); assert(w.d[1].val("Coupe-bas") < 30); }
ok("la basse ne disparaît jamais (9 combinaisons, piste nommée Serum)");
const guess = { "1-Kick 808": "Kick", "808 Sub": "Basse / 808", "Hi Hats": "Hi-hats", "Clap": "Caisse claire", "Voix Kik refrain": "Voix", "Backs voix": "Choeurs", "Mélodie 2": "Synthé lead", "Accords Serum": "Synthé", "Nappe": "Nappe", "808 Kit": "Batterie", "Bass drum": "Kick", "Wrap": null, "4-MIDI": null };
for (const [n, r] of Object.entries(guess)) { const q = setup(44100, [n]).d[0].texts()[1]; assert(r ? q === "Auto : " + r : /inconnu/.test(q), n + " -> " + q); } ok("rôles devinés d'après le nom");
assert.equal(w.sim.errors.length, 0);
