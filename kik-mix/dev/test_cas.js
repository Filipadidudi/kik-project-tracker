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
near(v1, mix(setup(48000, all)), .8, "48k"); near(v1, mix(setup(96000, all)), 2, "96k"); ok("réglages stables : 48 kHz à 0.8 dB près, 96 kHz à 2 dB près");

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
// --- mise à jour depuis la V1 / V1.1 : l'ancien mix est effacé, y compris sur une piste qui ne joue pas
const OLD = { Gain: -17, Pan: -26, "Coupe-bas": 200, "Duck kick": 6, "Zone 1 dB": -5 };
w = setup(44100, [...all, "Synth muet"]); w.d.forEach(d => { for (const k in OLD) d.ui[k].st.v = OLD[k]; d.ui["Version reglages"].st.v = 0; }); w.d[1].ui["Fader origine"].st.v = -6; w.d.forEach(d => d.start()); play(w, 1);
assert.deepEqual(w.d.map(d => +d.val("Gain").toFixed(2)), [0, -6, 0, 0, 0]); assert(w.d.every(d => d.val("Duck kick") === 0 && d.val("Pan") === 0 && d.val("Coupe-bas") === 20)); ok("mise à jour : l'ancien mix est effacé, le son d'origine revient");
mix(w); assert.equal(w.d[4].val("Gain"), 0); assert(w.b.texts().some(t => /pas touché : Synth muet/.test(t))); ok("piste silencieuse pendant l'écoute : pas touchée");
const keep = vals(w); w.d.forEach(d => d.start()); play(w, 1); near(keep, vals(w), 1e-9, "garde"); w = setup(44100, all); play(w, 1); w.d[0].set("Gain", 4); w.d[0].start(); play(w, 1); assert.equal(w.d[0].val("Gain"), 4); ok("un mix V1.3 ou un réglage à la main est gardé à la réouverture");
// --- pistes mutées, groupes
const sans = mix(setup(44100, all.slice(0, 3))); w = setup(44100, all); w.d[3].track.mute = 1; near(sans, mix(w).slice(0, 3), .01, "mute"); ok("une piste mutée n'influence pas le mix");
w = setup(44100, all); w.d[3].track.group = { fader: .85, mute: 1 }; near(sans, mix(w).slice(0, 3), .01, "groupe muté"); ok("un groupe muté non plus");
w = setup(44100, all); w.d[1].track.group = { fader: .6 }; near(m1, mix(w), .05, "groupe"); ok("le fader du groupe compte comme celui de la piste");
// --- noms inconnus
src["5-Audio"] = t => ((Math.sin(t * 9e4) * 43758.5) % 1) * .5 * Math.exp(-(t % 1) * 25); src["6-MIDI"] = src["Synth B"];
w = setup(44100, ["Kick", "Basse", "Synth A", "5-Audio", "6-MIDI"]); const u = mix(w); assert.equal(u[3][1], 0); assert.equal(u[3][2], 20); assert.equal(u[3][6], 0); assert(u[4][2] > 40); assert(w.b.texts().some(t => /Choisis le rôle de : 5-Audio, 6-MIDI/.test(t))); ok("nom inconnu : percussion laissée intacte, son tenu traité en synthé");
// --- projet chargé : 30 pistes, 60 s d'écoute simulée côté messages
{ const q = new Sim(44100), c = q.device("KIK Mix Cerveau.amxd", "Master"); c.start(); c.set("Mixer", 1); const up = (...m) => q.named("kikmix_up", m);
  for (let i = 0; i < 30; i++) { up("trk", i + 1, ["synth", "lead", "nappe", "basse", "kick"][i % 5], 1, 600, -40, 0, 0, "P" + i); up("bnd", i + 1, ...Array.from({ length: 16 }, (_, b) => 1e-3 * Math.exp(-((b - i % 16) ** 2) / 8)));
    for (let k = 0; k < 600; k += 100) { up("lou", i + 1, k, ...Array(100).fill(-20)); up("pkk", i + 1, k, ...Array(100).fill(.3)); } for (let z = 0; z < 50; z++) q.advance(); }
  for (let z = 0; z < 800; z++) q.advance(); assert(c.texts().some(t => /Mixé : 30 pistes/.test(t)), c.texts().join()); ok("30 pistes : le calcul attend toutes les mesures"); }
const guess = { "1-Kick 808": "Kick", "808 Sub": "Basse / 808", "Hi Hats": "Hi-hats", "Clap": "Caisse claire", "Voix Kik refrain": "Voix", "Backs voix": "Choeurs", "Mélodie 2": "Synthé lead", "Accords Serum": "Synthé", "Nappe": "Nappe", "808 Kit": "Batterie", "Bass drum": "Kick", "Wrap": null, "Lead Vocal": "Voix", "Flûte": "Synthé lead", "Me\u0301lodie": "Synthé lead", "Chœurs": "Choeurs", "Kontakt": "Synthé", "808 Snare": "Caisse claire", "Cowbell": "Percus", "4-MIDI": null };
for (const [n, r] of Object.entries(guess)) { const q = setup(44100, [n]).d[0].texts()[1]; assert(r ? q === "Auto : " + r : /inconnu/.test(q), n + " -> " + q); } ok("rôles devinés d'après le nom");
assert.equal(w.sim.errors.length, 0);
