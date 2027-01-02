// KIK Mix - device "Piste" : mesure la piste et applique les réglages du Cerveau.
// JavaScript ES5 pour l'objet [js] de Max (Live 12).
autowatch = 0;
inlets = 1;
outlets = 5; // 0 commandes, 1 coefs EQ, 2 coefs analyse, 3 gain G, 4 gain D

var NB = 16, F0 = 40, FSTEP = Math.pow(300, 1 / 15); // 40 Hz -> 12 kHz
var FRAME = NB + 4;      // 16 bandes, énergie stéréo, crête G, crête D, crête grave
var MAXFRAMES = 3000;    // 5 minutes
var ROLES = ["auto", "voix", "choeur", "kick", "batterie", "snare", "hats", "perc",
             "basse", "lead", "synth", "nappe", "fx", "ignorer"];
var NOMS = { voix: "Voix", choeur: "Choeurs", kick: "Kick", batterie: "Batterie", snare: "Caisse claire",
             hats: "Hi-hats", perc: "Percus", basse: "Basse / 808", lead: "Synthé lead", synth: "Synthé",
             nappe: "Nappe", fx: "Effets", ignorer: "Ignorée" };

var sr = 44100, myId = Math.floor(Math.random() * 1e6) + 1e6, trackName = "", ready = false;
var listening = false, frames = [];
var bypass = 0, origOffset = 0;
var P = { role: 0, on: 1, gain: 0, pan: 0, hp: 20, f1: 300, g1: 0, f2: 1000, g2: 0, f3: 3000, g3: 0, duck: 0, ref: 0, orig: 0, ver: 0 }; // orig : fader d'origine (dB), 0 = pas modifié

function db(x) { return 10 * Math.log(Math.max(x, 1e-12)) / Math.LN10; }
function clamp(x, a, b) { return Math.max(a, Math.min(b, x)); }

// ---------- filtres (convention biquad~ : a0 a1 a2 au numérateur, b1 b2 au dénominateur)
function lim(f) { return clamp(f, 10, sr * 0.45); }
function bell(f, g, q) {
    var w = 2 * Math.PI * lim(f) / sr, A = Math.pow(10, g / 40), al = Math.sin(w) / (2 * q), c = Math.cos(w), d = 1 + al / A;
    return [(1 + al * A) / d, -2 * c / d, (1 - al * A) / d, -2 * c / d, (1 - al / A) / d];
}
function highpass(f, q) {
    var w = 2 * Math.PI * lim(f) / sr, al = Math.sin(w) / (2 * q), c = Math.cos(w), d = 1 + al;
    return [(1 + c) / 2 / d, -(1 + c) / d, (1 + c) / 2 / d, -2 * c / d, (1 - al) / d];
}
function lowpass(f, q) {
    var w = 2 * Math.PI * lim(f) / sr, al = Math.sin(w) / (2 * q), c = Math.cos(w), d = 1 + al;
    return [(1 - c) / 2 / d, (1 - c) / d, (1 - c) / 2 / d, -2 * c / d, (1 - al) / d];
}
function bandpass(f, q) {
    var w = 2 * Math.PI * lim(f) / sr, al = Math.sin(w) / (2 * q), c = Math.cos(w), d = 1 + al;
    return [al / d, 0, -al / d, -2 * c / d, (1 - al) / d];
}
var UNITY = [1, 0, 0, 0, 0];

function sendEq(i, c) { outlet(1, i, c[0], c[1], c[2], c[3], c[4]); }
function updateAnalysis() {
    for (var b = 0; b < NB; b++) {
        var c = bandpass(F0 * Math.pow(FSTEP, b), 1.9);
        outlet(2, b, c[0], c[1], c[2], c[3], c[4]);
    }
    sendEq(5, lowpass(120, 0.707));
}

// ---------- application des réglages
function roleName() {
    if (P.role > 0) return ROLES[P.role];
    return guessRole(trackName) || "synth";
}
function active() { return P.on && !bypass && roleName() !== "ignorer"; }
function updateDsp() {
    var on = active(), g = 1, L = 1, R = 1;
    if (on) {
        sendEq(0, P.hp > 21 ? highpass(P.hp, 0.541) : UNITY);
        sendEq(1, P.hp > 21 ? highpass(P.hp, 1.307) : UNITY);
        for (var k = 1; k <= 3; k++) {
            sendEq(k + 1, Math.abs(P["g" + k]) > 0.05 ? bell(P["f" + k], P["g" + k], 1.1) : UNITY);
        }
        g = Math.pow(10, P.gain / 20);
        var th = (clamp(P.pan, -50, 50) / 50 + 1) * Math.PI / 4;
        L = Math.cos(th) * Math.SQRT2;
        R = Math.sin(th) * Math.SQRT2;
    } else {
        for (var i = 0; i < 5; i++) sendEq(i, UNITY);
        if (bypass && roleName() !== "ignorer") g = Math.pow(10, clamp(origOffset, -90, 24) / 20);
    }
    outlet(3, g * L, 30);
    outlet(4, g * R, 30);
    var role = roleName();
    outlet(0, "depth", on && role !== "kick" && role !== "batterie" ? P.duck : 0);
    outlet(0, "scale", P.ref < 0 ? Math.pow(10, -P.ref / 20) : 0);
    outlet(0, "gate", on && (role === "kick" || role === "batterie") ? 1 : 0);
}
function updateStatus() {
    var auto = P.role === 0, known = !auto || guessRole(trackName) !== "";
    outlet(0, "status", known ? (auto ? "Auto : " : "") + NOMS[roleName()] : "Rôle inconnu : choisis-le");
}

// ---------- rôle d'après le nom de la piste
function guessRole(name) {
    var n = String(name).toLowerCase().replace(/[éèêë]/g, "e").replace(/œ/g, "oe").replace(/[àâ]/g, "a").replace(/[ùûü]/g, "u")
        .replace(/[ôö]/g, "o").replace(/[îï]/g, "i").replace(/[\u0300-\u036f]/g, ""); // accents composés ou décomposés (Mac)
    var T = [
        ["kick", /kick|grosse caisse|bass ?drum|\bbd\b/],
        ["hats", /hat|\bhh\b|charley|cymbal|ride\b|crash|shaker/],
        ["snare", /snare|clap|caisse|\brim|\bsd\b/],
        ["choeur", /choeur|choir|chorale|ad.?lib|backing|\bback|harmo|doublage/],
        ["voix", /voix|vox|vocal|\bvoc|chant|\brap\b|couplet|refrain/],
        ["batterie", /drum|batterie|\bbeat|\bkit\b|break/],
        ["perc", /perc|cowbell|triangle|conga|bongo|\btoms?\b|tamb/],
        ["basse", /bass|808|\bsub|reese/],
        ["nappe", /\bpad|nappe|string|violon|ambi|atmo|drone|texture/],
        ["lead", /lead|melo|flute|sax|cloche|\bbell|whistle|\barp|solo|theme|hook/],
        ["fx", /\bfx\b|riser|impact|sweep|noise|effet/],
        ["synth", /synth|\bkey|piano|rhodes|chord|accord|pluck|organ|orgue|guitar|brass|cuivre|serum|wavetable|operator|analog|drift|meld|vital|clav|marimba|harpe|\bepiano|\bnexus|omnisphere|kontakt|analog lab|sylenth/]
    ];
    for (var i = 0; i < T.length; i++) if (T[i][1].test(n)) return T[i][0];
    return "";
}

// ---------- Live API
function trackApi() {
    var a = new LiveAPI("this_device canonical_parent");
    for (var i = 0; i < 8 && a && a.type !== "Track"; i++) a = new LiveAPI(a.unquotedpath + " canonical_parent");
    return a;
}
function readTrack() {
    try {
        myId = Number(new LiveAPI("this_device").id) || myId;
        var n = new LiveAPI("this_device canonical_parent").get("name");
        trackName = n instanceof Array ? n.join(" ") : String(n);
    } catch (e) { post("KIK Mix: nom de piste illisible", String(e), "\n"); }
}
function faderDb() {
    try {
        var v = new LiveAPI(trackApi().unquotedpath + " mixer_device volume");
        var s = parseFloat(String(v.call("str_for_value", Number(v.get("value")))));
        return isNaN(s) ? -99 : s;
    } catch (e) { return 0; }
}
function groupInfo() { // faders et mute des groupes qui contiennent la piste
    var r = { db: 0, muted: false };
    try {
        var a = trackApi();
        r.muted = Number(a.get("mute")) === 1 || Number(a.get("muted_via_solo")) === 1;
        for (var i = 0; i < 6 && Number(a.get("is_grouped")) === 1; i++) {
            a = new LiveAPI(a.unquotedpath + " group_track");
            if (!Number(a.id)) break;
            if (Number(a.get("mute")) === 1) r.muted = true;
            var v = new LiveAPI(a.unquotedpath + " mixer_device volume");
            var d = parseFloat(String(v.call("str_for_value", Number(v.get("value")))));
            r.db += isNaN(d) ? -99 : d;
        }
    } catch (e) { post("KIK Mix: groupe illisible", String(e), "\n"); }
    return r;
}
function originalOffset() { // ce qu'il faut ajouter pour retrouver le volume d'origine de la piste
    return P.orig === 0 ? 0 : P.orig - faderDb();
}
function restorefader() { // remet le fader d'origine (remis à 0 dB par une ancienne version) sans changer le mix
    if (P.orig === 0) return;
    try {
        var v = new LiveAPI(trackApi().unquotedpath + " mixer_device volume"), lo = 0, hi = 1, shift = originalOffset();
        if (Number(v.get("automation_state")) !== 0) return;
        for (var i = 0; i < 24; i++) { // Live ne convertit que position -> dB : on cherche la position
            var mid = (lo + hi) / 2, d = parseFloat(String(v.call("str_for_value", mid)));
            if (isNaN(d) || d < P.orig) lo = mid; else hi = mid;
        }
        v.set("value", P.orig <= -69.9 ? 0 : hi);
        if (P.gain !== 0) { P.gain = clamp(P.gain - shift, -30, 24); outlet(0, "gain", P.gain); }
        P.orig = 0;
        outlet(0, "orig", 0);
        updateDsp();
    } catch (e) { post("KIK Mix: fader inaccessible", String(e), "\n"); }
}

// ---------- mise à jour : un mix calculé par une ancienne version est remis à plat
var VERSION = 13;
var migration = new Task(function () {
    if (P.ver >= VERSION) return;
    var old = P.gain || P.pan || P.duck || P.g1 || P.g2 || P.g3 || P.hp > 21;
    if (old) {
        sendSettings({ gain: P.orig === 0 ? 0 : clamp(originalOffset(), -30, 24), pan: 0, hp: 20, g1: 0, g2: 0, g3: 0, duck: 0 });
        outlet(0, "status", "Ancien mix effacé : refais Écouter + Mixer");
    }
    sendSettings({ ver: VERSION });
}, this);
function sendSettings(v) {
    for (var k in v) { P[k] = v[k]; outlet(0, k, v[k]); }
    updateDsp();
}

// ---------- messages venant du patch
function init() {
    readTrack();
    ready = true;
    outlet(0, "askparams", "bang");
    updateAnalysis();
    updateDsp();
    updateStatus();
    migration.schedule(700); // après le retour des réglages enregistrés
}
function samplerate(f) {
    if (f > 1000 && f !== sr) { sr = f; updateAnalysis(); updateDsp(); }
}
function param(name, v) {
    P[name] = v;
    if (!ready) return;
    updateDsp();
    if (name === "role") updateStatus();
}
function frame() {
    if (!listening || frames.length >= MAXFRAMES) return;
    var a = arrayfromargs(arguments);
    if (a.length === FRAME) frames.push(a);
}

// ---------- messages venant du Cerveau
function listen(v) {
    listening = !!v;
    if (listening) { frames = []; readTrack(); updateStatus(); }
    outlet(0, "metro", listening ? 1 : 0);
}
function bypassall(v) { bypass = v ? 1 : 0; origOffset = bypass ? originalOffset() : 0; updateDsp(); }

var KW = (function () { // pondération K (norme LUFS) par bande, adoucie dans le sous-grave
    var out = [];
    function mag2(f, f0, q, n2, n1, n0) { // (n2 s² + n1 s/q + n0) / (s² + s/q + 1), s = j f/f0
        var x = f / f0, nr = n0 - n2 * x * x, ni = n1 * x / q, dr = 1 - x * x, di = x / q;
        return (nr * nr + ni * ni) / (dr * dr + di * di);
    }
    var Vh = Math.pow(10, 3.99984 / 20), Vb = Math.pow(Vh, 0.49966);
    for (var b = 0; b < NB; b++) {
        var f = F0 * Math.pow(FSTEP, b);
        out.push(Math.max(0.56, mag2(f, 38.135, 0.5003, 1, 0, 0)) * mag2(f, 1681.97, 0.7071, Vh, Vb, 1));
    }
    return out;
})();

function percentile(arr, p) {
    var s = arr.slice().sort(function (x, y) { return x - y; });
    return s.length ? s[Math.min(s.length - 1, Math.floor(p * s.length))] : 0;
}
function sendChunks(tag, arr) {
    for (var i = 0; i < arr.length; i += 100) {
        messnamed.apply(this, ["kikmix_up", tag, myId, i].concat(arr.slice(i, i + 100)));
    }
}
function report() {
    readTrack();
    var role = roleName();
    if (role === "ignorer") return;
    var known = P.role > 0 ? 2 : guessRole(trackName) !== "" ? 1 : 0; // 2 choisi, 1 deviné, 0 inconnu
    var loud = [], peak = [], low = [], pows = [], i, b;
    for (i = 0; i < frames.length; i++) {
        var fr = frames[i], sum = 0, k = 0, bp = [];
        for (b = 0; b < NB; b++) { bp.push(fr[b] * fr[b]); sum += bp[b]; }
        // les filtres travaillent en mono : on rend aux sons larges leur énergie stéréo
        var c = sum > 1e-12 ? clamp(fr[NB] / sum, 0.5, 4) : 1;
        for (b = 0; b < NB; b++) { bp[b] *= c; k += bp[b] * KW[b]; }
        pows.push(bp);
        loud.push(Math.round(db(k) * 10) / 10);
        peak.push(Math.max(fr[NB + 1], fr[NB + 2]));
        low.push(fr[NB + 3]);
    }
    var thr = Math.max(percentile(loud, 0.95) - 12, -65), avg = [], n = 0;
    for (b = 0; b < NB; b++) avg.push(0);
    for (i = 0; i < loud.length; i++) if (loud[i] > thr) {
        n++;
        for (b = 0; b < NB; b++) avg[b] += pows[i][b];
    }
    for (b = 0; b < NB; b++) avg[b] = n ? avg[b] / n : 0;
    if (n && (role === "kick" || role === "batterie")) {
        outlet(0, "ref", clamp(2 * db(percentile(low, 0.9) * 0.8), -60, -0.1));
    }
    var grp = groupInfo();
    messnamed("kikmix_up", "trk", myId, role, known, n ? loud.length : 0, thr, grp.muted ? -99 : faderDb() + grp.db, originalOffset(), trackName || "Piste");
    if (!n) return;
    messnamed.apply(this, ["kikmix_up", "bnd", myId].concat(avg));
    sendChunks("lou", loud);
    sendChunks("pkk", peak);
}
function setmix(id, gain, pan, hp, f1, g1, f2, g2, f3, g3, duck) {
    if (Number(id) !== myId) return;
    sendSettings({ gain: gain, pan: pan, hp: hp, f1: f1, g1: g1, f2: f2, g2: g2, f3: f3, g3: g3, duck: duck, ver: VERSION });
}
