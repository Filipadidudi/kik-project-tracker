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
w = setup(44100, all); w.d[1].track.fader = .6; mix(w); assert(w.b.texts().some(t => /Faders pas à 0 dB : Basse/.test(t))); w.b.set("Faders a zero", 1); w.sim.advance(); assert.equal(w.d[1].track.fader, .85); ok("faders : avertissement puis remise à 0 dB");
// "Son : ORIGINAL" doit redonner exactement le son de départ, faders d'origine compris
const ratio = (x, d) => { let a = 0, b = 0; play(w, .2); play(w, .5, (q, i, o) => { if (q === d) for (let k = 0; k < BS; k++) { a += i[k] ** 2; b += o[0][k] ** 2; } }); return 10 * Math.log10(b / a); };
w = setup(44100, all); mix(w); w.b.set("Avant Apres", 1); play(w, .3);
play(w, .3, (x, i, o) => o.forEach(c => c.forEach((v, k) => assert(Math.abs(v - i[k]) < 1e-9)))); ok("ORIGINAL : son de départ à l'identique");
assert(w.b.texts().includes("Tu entends : ton ORIGINAL, tel quel")); w.b.set("Avant Apres", 0); assert(w.b.texts().includes("Tu entends : le MIX KIK")); ok("le texte dit ce qu'on entend");
w = setup(44100, all); w.d[1].track.fader = .6; w.d[3].track.fader = .9; w.b.set("Faders a zero", 1); w.b.set("Faders a zero", 1); mix(w); w.b.set("Avant Apres", 1);
assert(Math.abs(ratio(0, w.d[1]) + 10) < .05); assert(Math.abs(ratio(0, w.d[3]) - 2) < .05); assert(Math.abs(ratio(0, w.d[2])) < .05); ok("ORIGINAL retrouve les faders d'origine après Faders à 0 dB");
w.b.set("Avant Apres", 0); w.d[1].track.fader = .75; w.b.set("Avant Apres", 1); assert(Math.abs(ratio(0, w.d[1]) + 6) < .05); ok("... même si le fader a été retouché depuis");
w.b.set("Meme volume", 1); assert(Math.abs(ratio(0, w.d[2])) > .5); w.b.set("Meme volume", 0); assert(Math.abs(ratio(0, w.d[2])) < .05); ok("Même volume : s'active et se désactive pendant l'écoute");
{ const q = new Sim(44100), c = q.device("KIK Mix Cerveau.amxd", "Master"); c.ui["Meme volume"].st.v = 1; c.start(); c.set("Avant Apres", 1); assert(c.texts().includes("Tu entends : ton ORIGINAL, ramené au volume du mix")); ok("Même volume relu à la réouverture"); }
w = setup(44100, all); w.b.set("Intensite", 0); const z = mix(w); z.forEach(r => [6, 8, 10, 3].forEach(j => assert(Math.abs(r[j]) < .01))); ok("intensité 0 : volumes seulement, pas d'EQ de conflit");
const guess = { "1-Kick 808": "Kick", "808 Sub": "Basse / 808", "Hi Hats": "Hi-hats", "Clap": "Caisse claire", "Voix Kik refrain": "Voix", "Backs voix": "Choeurs", "Mélodie 2": "Synthé lead", "Accords Serum": "Synthé", "Nappe": "Nappe", "808 Kit": "Batterie", "Bass drum": "Kick", "Wrap": null, "4-MIDI": null };
for (const [n, r] of Object.entries(guess)) { const q = setup(44100, [n]).d[0].texts()[1]; assert(r ? q === "Auto : " + r : /inconnu/.test(q), n + " -> " + q); } ok("rôles devinés d'après le nom");
assert.equal(w.sim.errors.length, 0);
