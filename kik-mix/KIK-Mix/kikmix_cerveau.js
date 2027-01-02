// KIK Mix - device "Cerveau" : compare toutes les pistes et calcule le mix.
// JavaScript ES5 pour l'objet [js] de Max (Live 12).
autowatch = 0;
inlets = 1;
outlets = 2; // 0 commandes d'interface, 1 lignes du compte rendu

var NB = 16, F0 = 40, FSTEP = Math.pow(300, 1 / 15), LINES = 9;
var S = { intensite: 60, rythme: 0, synthes: 0, voix: 0 };
var tracks = {}, order = [], listening = false, t0 = 0, mixed = false;

// Niveau visé de chaque famille (dB, pondération K, par rapport à la voix).
// Ce n'est qu'une direction : le mix part de l'équilibre de départ et le corrige en partie.
// Le niveau est un budget : les pistes d'une famille qui jouent ensemble se le partagent.
var FAMILLE = { voix: "voix", choeur: "choeur", kick: "kick", batterie: "batterie", snare: "snare", hats: "hats",
                perc: "perc", basse: "basse", lead: "melo", synth: "melo", nappe: "melo", fx: "fx" };
var BUDGET = { voix: 0, choeur: -8, kick: -2, batterie: 0, snare: -3, hats: -14, perc: -12, basse: -1, melo: -5, fx: -12 };
var POIDS = { lead: 0, synth: -4, nappe: -8 };                       // partage à l'intérieur des synthés
var PRIO = { voix: 6, lead: 3, choeur: 1, synth: 0, basse: 0, fx: -4, nappe: -4 }; // qui garde une zone disputée
var PILIER = { basse: 1, kick: 1, batterie: 1, snare: 1, voix: 1, lead: 1 };
var COUPEBAS = { voix: 90, choeur: 140, kick: 28, batterie: 28, snare: 110, hats: 300, perc: 150, basse: 28,
                 lead: 150, synth: 200, nappe: 250, fx: 120 };

function db(x) { return 10 * Math.log(Math.max(x, 1e-12)) / Math.LN10; }
function pw(d) { return Math.pow(10, d / 10); }
function clamp(x, a, b) { return Math.max(a, Math.min(b, x)); }
function freq(b) { return F0 * Math.pow(FSTEP, b); }
function r1(x) { return Math.round(x * 10) / 10 + 0; }
function hz(f) { return f >= 1000 ? r1(f / 1000) + " kHz" : Math.round(f / 10) * 10 + " Hz"; }
function percentile(arr, p) {
    var s = arr.slice().sort(function (x, y) { return x - y; });
    return s.length ? s[Math.min(s.length - 1, Math.floor(p * s.length))] : 0;
}
var KW = (function () {
    var out = [];
    function mag2(f, f0, q, n2, n1, n0) {
        var x = f / f0, nr = n0 - n2 * x * x, ni = n1 * x / q, dr = 1 - x * x, di = x / q;
        return (nr * nr + ni * ni) / (dr * dr + di * di);
    }
    var Vh = Math.pow(10, 3.99984 / 20), Vb = Math.pow(Vh, 0.49966);
    for (var b = 0; b < NB; b++) out.push(Math.max(0.56, mag2(freq(b), 38.135, 0.5003, 1, 0, 0)) * mag2(freq(b), 1681.97, 0.7071, Vh, Vb, 1));
    return out;
})();
function hpPower(f, fc) { return fc > 21 ? 1 / (1 + Math.pow(fc / f, 8)) : 1; }
function bellPower(f, f0, g, q) {
    var A = Math.pow(10, g / 40), x = f / f0, n = 1 - x * x;
    return (n * n + Math.pow(x * A / q, 2)) / (n * n + Math.pow(x / (A * q), 2));
}
function eqPower(t, f) {
    var p = hpPower(f, t.hp);
    for (var i = 0; i < t.bells.length; i++) p *= bellPower(f, t.bells[i].f, t.bells[i].g, 1.1);
    return p;
}

// ---------- interface
function status(s) { outlet(0, "status", s); }
function line(i, s) { outlet(1, i, "set", s); }
function clearLines() { for (var i = 0; i < LINES; i++) line(i, ""); }
function showLines(l) { for (var i = 0; i < LINES; i++) line(i, i < l.length ? l[i] : ""); }
function init() {
    outlet(0, "btn_ecoute", 0);
    outlet(0, "btn_avant", 0);
    outlet(0, "askparams", "bang");
    status("Prêt. 1) clique Écouter  2) lance le passage le plus chargé");
    clearLines();
}
function param(name, v) { S[name] = v; }

var tick = new Task(function () {
    if (!listening) return;
    var s = Math.round((new Date().getTime() - t0) / 1000);
    status("J'écoute... " + s + " s" + (s < 15 ? " (laisse jouer au moins 15 s)" : " : clique Mixer quand tu veux"));
}, this);
tick.interval = 1000;

function ecouter(v) {
    if (v) {
        listening = true;
        t0 = new Date().getTime();
        setBypass(0);
        messnamed("kikmix_cmd", "listen", 1);
        status("J'écoute... lance la lecture du passage le plus chargé");
        tick.repeat(-1);
    } else if (listening) { stopListening(); status("Écoute terminée : clique Mixer"); }
}
function stopListening() {
    listening = false;
    tick.cancel();
    messnamed("kikmix_cmd", "listen", 0);
}
var received = 0, seenRx = 0;
var later = new Task(function () { // on attend que toutes les pistes aient fini d'envoyer leurs mesures
    if (received !== seenRx) { seenRx = received; later.schedule(300); return; }
    compute();
}, this);
function mixer() {
    if (listening) { stopListening(); outlet(0, "btn_ecoute", 0); }
    setBypass(0);
    tracks = {}; order = [];
    status("Je calcule...");
    messnamed("kikmix_cmd", "report");
    later.cancel();
    received = 0; seenRx = -1;
    later.schedule(400);
}
var isAvant = 0;
function sendBypass() { messnamed("kikmix_cmd", "bypassall", isAvant); }
function setBypass(v) { isAvant = v; outlet(0, "btn_avant", v); sendBypass(); }
function original(v) { avant(v ? 1 : 0); }
function showListen() {
    status(!isAvant ? "Tu entends : le MIX KIK" : "Tu entends : ton ORIGINAL, tel quel");
}
function avant(v) {
    if (v === isAvant) return;
    isAvant = v;
    sendBypass();
    showListen();
}
function faders() { messnamed("kikmix_cmd", "restorefader"); status("Tes faders sont revenus à leur place, le mix ne change pas"); }

// ---------- réception des mesures
function trk(id, role, known, n, thr, fader, orig) {
    var name = arrayfromargs(arguments).slice(7).join(" ");
    tracks[id] = { id: id, role: role, known: known, n: n, thr: thr, fader: fader, orig: orig, name: name.length > 18 ? name.substr(0, 17) + "." : name,
                   band: [], loud: [], peak: [], bells: [], hp: 20, gain: 0, pan: 0, duck: 0 };
    order.push(id);
    received++;
}
function bnd(id) { if (tracks[id]) tracks[id].band = arrayfromargs(arguments).slice(1); }
function fill(a, args) { received++; for (var i = 2; i < args.length; i++) a[args[1] + i - 2] = args[i]; }
function lou(id) { if (tracks[id]) fill(tracks[id].loud, arrayfromargs(arguments)); }
function pkk(id) { if (tracks[id]) fill(tracks[id].peak, arrayfromargs(arguments)); }

// ---------- calcul
var memo = {};
function overlap(a, b) { // part du temps de jeu de a pendant laquelle b joue aussi
    var key = a.id + ":" + b.id;
    if (memo[key] === undefined) memo[key] = computeOverlap(a, b);
    return memo[key];
}
function computeOverlap(a, b) {
    var n = 0, both = 0, len = Math.min(a.loud.length, b.loud.length);
    for (var i = 0; i < len; i++) if (a.loud[i] > a.thr) { n++; if (b.loud[i] > b.thr) both++; }
    return n ? both / n : 0;
}
function loudness(t) { // niveau de la piste quand elle joue, EQ compris
    var p = 0;
    for (var b = 0; b < NB; b++) p += t.band[b] * KW[b] * eqPower(t, freq(b));
    return db(p);
}
function rawLoudness(t) {
    var p = 0;
    for (var b = 0; b < NB; b++) p += t.band[b] * KW[b];
    return db(p);
}
function originalLevel(t) { return rawLoudness(t) + t.fader + t.orig; } // niveau de départ, fader compris
function bandLevel(t, b) { return db(t.band[b] * KW[b]) + t.gain; }
// t.gain = gain total voulu (fader compris). On corrige l'équilibre de départ, on ne le remplace pas.
function setGains(L, hasVoice) {
    var corr = [], i, j, t, fam, s = S.intensite / 100, maxi = 7 * s;
    for (i = 0; i < L.length; i++) {
        t = L[i]; fam = FAMILLE[t.role];
        if (!fam) { corr.push(null); continue; } // rôle inconnu : on ne touche pas
        var w = POIDS[t.role] || 0, sum = 0;
        for (j = 0; j < L.length; j++) if (FAMILLE[L[j].role] === fam) {
            sum += pw(POIDS[L[j].role] || 0) * (i === j ? 1 : overlap(t, L[j]));
        }
        corr.push(BUDGET[fam] + w - db(sum) + (fam === "melo" && !hasVoice ? 2 : 0) - originalLevel(t));
    }
    var mid = percentile(corr.filter(function (c) { return c !== null; }), 0.5), before = 0, after = 0;
    for (i = 0; i < L.length; i++) {
        t = L[i];
        t.corr = corr[i] === null ? 0 : clamp(s * (corr[i] - mid), -maxi, maxi);
        if (!PILIER[t.role]) { before += pw(originalLevel(t)); after += pw(originalLevel(t) + t.corr); }
    }
    // les piliers ne reculent jamais de plus de 1 dB face au reste du morceau...
    for (i = 0; i < L.length; i++) if (PILIER[L[i].role]) {
        L[i].corr = Math.max(L[i].corr, (before > 0 ? db(after) - db(before) : 0) - 1);
    }
    // ... et la basse non plus face au kick et aux autres piliers
    before = 0; after = 0;
    for (i = 0; i < L.length; i++) if (L[i].role !== "basse") { before += pw(originalLevel(L[i])); after += pw(originalLevel(L[i]) + L[i].corr); }
    for (i = 0; i < L.length; i++) if (L[i].role === "basse" && before > 0) L[i].corr = Math.max(L[i].corr, db(after) - db(before) - 0.5);
    for (i = 0; i < L.length; i++) {
        t = L[i]; fam = FAMILLE[t.role];
        var user = fam === "melo" ? S.synthes : fam === "voix" || fam === "choeur" ? S.voix
                 : fam === "kick" || fam === "batterie" || fam === "basse" || fam === "snare" ? S.rythme : 0;
        t.gain = originalLevel(t) + t.corr + user - loudness(t);
    }
}
function peakBand(t, maxF) {
    var best = 0;
    for (var b = 0; b < NB && freq(b) < maxF; b++) if (t.band[b] > t.band[best]) best = b;
    return best;
}
function fitBells(t, cut) { // approche la courbe de coupe voulue avec les cloches restantes
    var res = cut.slice();
    while (t.bells.length < 3) {
        var m = 0;
        for (var b = 1; b < NB; b++) if (res[b] > res[m]) m = b;
        if (res[m] < 1) break;
        var bellDef = { f: freq(m), g: -r1(Math.min(res[m], 7)) };
        t.bells.push(bellDef);
        for (b = 0; b < NB; b++) res[b] += db(bellPower(freq(b), bellDef.f, bellDef.g, 1.1));
    }
}

// Sans nom parlant, un son tenu est traité en synthé ; un son percussif ou trop bref n'est pas touché.
function sortUnknown(t) {
    var n = 0, heard = 0, crest = [];
    for (var i = 0; i < t.loud.length; i++) {
        if (t.loud[i] > -65) heard++;
        if (t.loud[i] > t.thr) { n++; crest.push(2 * db(t.peak[i]) - t.loud[i]); }
    }
    if (n < 5 || (t.known === 0 && (n < 0.5 * heard || percentile(crest, 0.5) > 15))) t.role = "neutre";
}

function compute() {
    memo = {};
    var L = [], silent = [], unknown = [], i, j, b, t;
    for (i = 0; i < order.length; i++) {
        t = tracks[order[i]];
        
        if (t.n && t.band.length === NB && t.fader > -90) L.push(t); else silent.push(t.name);
    }
    if (!order.length) { status("Aucune piste : mets KIK Mix Piste sur tes instruments"); return; }
    if (!L.length) { status("Rien entendu : clique Écouter puis lance la lecture"); return; }
    if (S.intensite <= 0) { status("Intensité à 0 : rien à corriger"); return; }
    var k = S.intensite / 60, hasVoice = false, kick = null, hasBass = false, notes = [], lowName = [];
    for (i = 0; i < L.length; i++) {
        t = L[i];
        sortUnknown(t);
        // une basse nommée "Serum" ou "Operator" se reconnaît au son : l'essentiel sous 180 Hz
        if (t.role !== "neutre" && t.known < 2 && (FAMILLE[t.role] === "melo" || t.role === "fx")) {
            var lo = 0, all = 0;
            for (b = 0; b < NB; b++) { all += t.band[b]; if (freq(b) < 180) lo += t.band[b]; }
            if (lo > 0.6 * all) { t.role = "basse"; lowName.push(t.name); }
        }
        if (t.role === "voix") hasVoice = true;
        if (t.role === "basse") hasBass = true;
        if (t.role === "kick" || (t.role === "batterie" && !kick)) kick = t;
    }

    // 1. coupe-bas : aussi haut que le rôle le permet, sans abîmer le son
    for (i = 0; i < L.length; i++) {
        t = L[i];
        var hp = COUPEBAS[t.role] ? COUPEBAS[t.role] * (0.5 + 0.5 * Math.min(k, 1)) : 20;
        if (!hasBass && FAMILLE[t.role] === "melo") hp = Math.min(hp, 30); // le grave du morceau est peut-être là
        t.hp = 20;
        var ref = loudness(t);
        for (t.hp = hp; t.hp > 24 && ref - loudness(t) > 1; t.hp *= 0.85) {}
        t.hp = t.hp > 24 ? Math.round(t.hp) : 20;
    }

    // 2. kick / basse : chacun sa fréquence, et la basse s'efface sur le kick
    for (i = 0; i < L.length; i++) {
        t = L[i];
        if (t.role !== "basse" || !kick || overlap(kick, t) < 0.05) continue;
        var kb = peakBand(kick, 160), bb = peakBand(t, 250), same = Math.abs(kb - bb) < 2;
        t.duck = r1((same ? 3 : 2) * Math.min(k, 1.2));
        if (!same) {
            if (k > 0 && kick.role === "kick" && !kick.bells.length) kick.bells.push({ f: freq(bb), g: -r1(Math.min(2 * k, 4)) });
        }
        if (t.duck > 0) notes.push({ w: 50, s: "Kick à " + hz(freq(kb)) + ", " + t.name + " à " + hz(freq(bb)) + " : la basse baisse de " + t.duck + " dB sur le kick" });
    }

    // 3. mélodies et voix : chaque zone disputée revient à une seule piste
    setGains(L, hasVoice);
    var C = [], bands = [];
    for (i = 0; i < L.length; i++) if (PRIO[L[i].role] !== undefined) {
        t = L[i]; t.cut = []; t.owned = 0; t.top = 0; t.total = rawLoudness(t) + t.gain;
        for (b = 0; b < NB; b++) { t.cut.push(0); if (bandLevel(t, b) > bandLevel(t, t.top)) t.top = b; }
        C.push(t);
    }
    for (b = 0; b < NB; b++) {
        var e = 0;
        for (i = 0; i < C.length; i++) e += pw(bandLevel(C[i], b));
        bands.push({ b: b, e: e });
    }
    bands.sort(function (x, y) { return y.e - x.e; });
    for (var z = 0; z < bands.length; z++) {
        b = bands[z].b;
        var own = null, best = -1e9, present = [];
        for (i = 0; i < C.length; i++) {
            t = C[i];
            var share = bandLevel(t, b) - t.total;
            if (share < -16 || freq(b) < t.hp) continue;
            present.push(t);
            if (t.role === "voix") { own = t; best = 1e9; continue; } // la voix garde ses zones
            var score = PRIO[t.role] + share - 1.5 * t.owned;
            if (score > best) { best = score; own = t; }
        }
        if (present.length < 2) continue;
        var worst = null, worstCut = 0;
        for (i = 0; i < present.length; i++) {
            t = present[i];
            if (t === own || t.role === "basse") continue;
            var diff = bandLevel(t, b) - bandLevel(own, b), o = overlap(t, own);
            if (diff < -10 || o < 0.15) continue;
            var c = Math.min(1 + 0.3 * (diff + 10), 4.5) * o * k;
            if (b === t.top) c = Math.min(c, 3); // on garde le caractère du son
            if (PRIO[t.role] > PRIO[own.role]) c = Math.min(c, 2.5); // un son prioritaire cède peu...
            if (t.role === "voix" && own.role !== "voix") c = 0;      // ... et la voix jamais
            t.cut[b] = c;
            if (c > worstCut) { worstCut = c; worst = t; }
        }
        if (worst) {
            own.owned++;
            notes.push({ w: worstCut * 3, key: own.id + "/" + worst.id, s: own.name + " et " + worst.name + " se gênaient vers " + hz(freq(b)) + " : " + own.name + " garde la zone" });
        }
    }
    for (i = 0; i < C.length; i++) if (C[i].role !== "basse") fitBells(C[i], C[i].cut);

    // 4. volumes définitifs, EQ compris
    setGains(L, hasVoice);

    // 5. panoramique : les accompagnements s'écartent, l'essentiel reste au centre
    spread(L, "synth", false, [10, 16, 22, 26]);
    spread(L, "lead", true, [8, 14, 18, 22]);
    spread(L, "perc", false, [12, 18, 24, 28]);

    // 6. niveau général : le même que l'original, pour comparer et garder le réglage du master
    var len = 0, before = [], after = [], pk = 0, sb = 0, sa = 0;
    for (i = 0; i < L.length; i++) { len = Math.max(len, L[i].loud.length); L[i].delta = L[i].gain + loudness(L[i]) - rawLoudness(L[i]); }
    for (j = 0; j < len; j++) {
        var x = 0, y = 0, p = 0, p1 = 0;
        for (i = 0; i < L.length; i++) if (j < L[i].loud.length) {
            x += pw(L[i].loud[j] + L[i].fader + L[i].orig);
            y += pw(L[i].loud[j] + L[i].delta);
            var a = (L[i].peak[j] || 0) * Math.pow(10, L[i].gain / 20);
            p += a * a; p1 += a;
        }
        before.push(x); after.push(y); pk = Math.max(pk, (Math.sqrt(p) + p1) / 2); // entre le cas idéal et le pire cas
    }
    for (j = 0; j < len; j++) { sb += before[j]; sa += after[j]; }
    var off = db(sb) - db(sa), limited = [], hot = 2 * db(pk) + off;
    for (i = 0; i < L.length; i++) {
        var g = L[i].gain + off - L[i].fader; // le fader reste où il est
        L[i].gain = r1(clamp(g, -30, 24));
        if (g > 24) limited.push(L[i].name);
    }

    for (i = 0; i < L.length; i++) {
        t = L[i];
        var q = [0, 1, 2].map(function (n) { return t.bells[n] || { f: [300, 1000, 3000][n], g: 0 }; });
        messnamed("kikmix_cmd", "setmix", t.id, t.gain, t.pan, t.hp, Math.round(q[0].f), q[0].g, Math.round(q[1].f), q[1].g,
                  Math.round(q[2].f), q[2].g, t.duck);
    }
    mixed = true;
    setBypass(0);

    // 7. compte rendu
    var out = [], seen = {};
    for (i = 0; i < L.length; i++) if (L[i].role === "neutre" || (!L[i].known && L[i].role !== "basse")) unknown.push(L[i].name);
    if (unknown.length) out.push("! Choisis le rôle de : " + unknown.join(", "));
    if (silent.length) out.push("Muet ou silencieux, pas touché : " + silent.join(", "));
    if (len < 80) out.push("! Écoute très courte : laisse jouer 15 s pour un mix fiable");
    var flat = 0;
    for (i = 0; i < L.length; i++) if (Math.abs(L[i].fader) < 0.05 && Math.abs(L[i].orig) < 0.05) flat++;
    if (flat === L.length && flat > 3) out.push("! Tous tes faders sont à 0 dB. Si ce n'est pas ton réglage, reprends ta copie du projet");
    if (limited.length) out.push("! Trop faible à la source : " + limited.join(", "));
    if (lowName.length) out.push("Traité comme une basse (d'après le son) : " + lowName.join(", "));
    if (hot > 3) out.push("! Tes pistes dépassent sûrement 0 dB avant le Master : baisse l'entrée de ton mastering");
    notes.sort(function (x, y) { return y.w - x.w; });
    for (i = 0; i < notes.length; i++) if (!notes[i].key || !seen[notes[i].key]) { seen[notes[i].key] = 1; out.push(notes[i].s); }
    showLines(out);
    status("Mixé : " + L.length + " pistes. Compare avec le bouton Son");
}
function spread(L, role, keepFirst, pos) {
    var G = L.filter(function (t) { return t.role === role; });
    if (G.length < 2) return;
    G.sort(function (x, y) { return y.total - x.total || x.id - y.id; });
    for (var i = 0; i < G.length; i++) {
        var n = keepFirst ? i - 1 : i;
        if (n < 0) continue;
        G[i].pan = (n % 2 ? 1 : -1) * pos[Math.min(Math.floor(n / 2), 3)];
    }
}
