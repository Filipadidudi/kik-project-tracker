// Simulateur : exécute les vrais .amxd (objets, câbles, scripts) hors de Live.
const fs = require("fs"), path = require("path"), vm = require("vm");
const DIR = path.join(__dirname, "..", "KIK-Mix"), BS = 64;
class Sim {
  constructor(sr) { this.sr = sr; this.t = 0; this.defer = []; this.timers = []; this.recv = {}; this.devs = []; this.errors = []; }
  at(ms, fn) { const o = { t: this.t + ms, fn }; this.timers.push(o); return o; }
  named(name, m) { (this.recv[name] || []).forEach(f => f(m)); }
  device(file, trackName) { const d = new Device(this, file, trackName); this.devs.push(d); return d; }
  flush() { let n = 0; while (this.defer.length) { this.defer.shift()(); if (++n > 1e5) throw Error("boucle infinie"); } }
  advance() {
    this.t += BS / this.sr * 1000;
    const due = this.timers.filter(x => x.t <= this.t); this.timers = this.timers.filter(x => x.t > this.t);
    due.forEach(x => x.dead || x.fn()); this.flush();
  }
}
const num = a => (typeof a === "string" && a !== "" && !isNaN(a) ? Number(a) : a);
class Device {
  constructor(sim, file, trackName) {
    this.sim = sim; this.lid = String(101 + sim.devs.length); this.track = { name: trackName, fader: 0.85 };
    const raw = fs.readFileSync(path.join(DIR, file)), P = JSON.parse(raw.subarray(32, raw.length - 2).toString()).patcher;
    this.box = {}; this.ui = {};
    for (const { box: b } of P.boxes) {
      const [cls, ...args] = b.maxclass === "newobj" ? b.text.split(" ") : [b.maxclass];
      this.box[b.id] = { b, cls, args: args.map(num), out: [], sin: [], st: {}, inl: {}, x: b.patching_rect[0] };
    }
    for (const { patchline: l } of P.lines) {
      const s = this.box[l.source[0]], d = this.box[l.destination[0]], sig = s.b.outlettype[l.source[1]] === "signal";
      if (sig) (d.sin[l.destination[1]] ||= []).push([s, l.source[1]]); else (s.out[l.source[1]] ||= []).push([d, l.destination[1]]);
    }
    for (const o of Object.values(this.box)) { o.out.forEach(a => a && a.sort((p, q) => q[0].x - p[0].x)); this.setup(o); }
    // ordre de calcul audio
    const seen = new Set(); this.order = [];
    const visit = o => { if (seen.has(o)) return; seen.add(o); o.sin.forEach(a => a && a.forEach(([s]) => visit(s))); if (/~$/.test(o.cls) && o.cls !== "dspstate~") this.order.push(o); };
    Object.values(this.box).forEach(visit);
    // hors écoute, on ne calcule que ce qui s'entend (sortie + détection du kick)
    const all = this.order; this.order = []; seen.clear();
    Object.values(this.box).filter(o => o.cls === "plugout~" || (o.cls === "peakamp~" && o.args.length)).forEach(visit);
    this.light = this.order; this.order = all; this.metro = Object.values(this.box).find(o => o.cls === "metro");
  }
  emit(o, i, m) { (o.out[i] || []).forEach(([d, j]) => this.get(d, j, m)); }
  setup(o) {
    const S = o.st, a = o.args, sim = this.sim; o.sig = [new Float64Array(BS), new Float64Array(BS)];
    if (o.cls === "r") (sim.recv[a[0]] ||= []).push(m => this.emit(o, 0, m));
    if (o.cls === "js") this.script(o);
    if (o.cls === "biquad~") Object.assign(S, { c: [0, 0, 0, 0, 0], x1: 0, x2: 0, y1: 0, y2: 0 });
    if (o.cls === "line~") Object.assign(S, { v: a[0], to: a[0], n: 0 });
    if (o.cls === "average~") Object.assign(S, { buf: new Float64Array(a[0]), i: 0, sum: 0 });
    if (o.cls === "peakamp~") { S.p = 0; if (a[0]) { const go = () => { sim.at(a[0], go); this.emit(o, 0, [S.p]); S.p = 0; }; sim.at(a[0], go); } }
    if (o.cls === "pack") S.v = a.slice();
    if (/^live\.(dial|menu|text|numbox)$/.test(o.cls)) { const v = o.b.saved_attribute_attributes.valueof; S.v = v.parameter_initial[0]; S.mm = [v.parameter_mmin || 0, v.parameter_mmax]; this.ui[v.parameter_longname] = o; }
    if (o.cls === "comment") S.text = o.b.text;
  }
  script(o) {
    const sim = this.sim, dev = this, file = path.join(DIR, o.args[0]);
    class LiveAPI {
      constructor(p) { this.unquotedpath = p; this.vol = /volume$/.test(p); this.type = "Track"; this.tr = /group_track/.test(p) ? dev.track.group : dev.track; this.id = dev.lid; }
      get(k) { return k === "name" ? [dev.track.name] : k === "value" ? [this.tr.fader] : k === "mute" ? [this.tr.mute ? 1 : 0] : k === "is_grouped" ? [this.tr.group ? 1 : 0] : [0]; }
      set(k, v) { this.tr.fader = v; }
      call(f, v) { return ((v - 0.85) * 40).toFixed(1) + " dB"; }
    }
    class Task { constructor(f) { this.f = f; } schedule(ms) { this.h = sim.at(ms, () => this.f()); } cancel() { if (this.h) this.h.dead = 1; }
      repeat() { const go = () => { this.h = sim.at(this.interval, go); this.f(); }; go(); } }
    const flat = (i, a) => { const m = a.flat(); if (m.some(x => x === undefined || Number.isNaN(x))) throw Error("valeur invalide " + JSON.stringify(m)); return m; };
    o.ctx = vm.createContext({ LiveAPI, Task, post: (...m) => sim.errors.push(m.join(" ")), arrayfromargs: a => Array.from(a),
      outlet: (i, ...a) => dev.emit(o, i, flat(i, a)), messnamed: (n, ...a) => sim.named(n, flat(0, a)) });
    vm.runInContext(fs.readFileSync(file, "utf8"), o.ctx);
  }
  get(o, j, m) {
    const S = o.st, f = m[0], e = (i, v) => this.emit(o, i, v), bang = f === "bang";
    switch (o.cls) {
      case "route": { const k = o.args.indexOf(f); return k < 0 ? e(o.args.length, m) : e(k, m.length > 1 ? m.slice(1) : ["bang"]); }
      case "prepend": return e(0, [...o.args, ...(bang ? [] : m)]);
      case "t": for (let i = o.args.length - 1; i >= 0; i--) e(i, o.args[i] === "b" ? ["bang"] : m); return;
      case "s": return this.sim.named(o.args[0], m);
      case "deferlow": return this.sim.defer.push(() => e(0, m));
      case "message": return e(0, o.b.text.split(" ").map(x => x === "$1" ? f : num(x)));
      case "metro": S.on = f; clearT(S); if (f) { const go = () => { S.h = this.sim.at(o.args[0], go); e(0, ["bang"]); }; go(); } return;
      case "delay": clearT(S); S.h = this.sim.at(o.args[0], () => e(0, ["bang"])); return;
      case "pack": S.v[j] = f; if (j === 0) e(0, S.v.slice()); return;
      case "*": if (j) S.m = f; else e(0, [f * (S.m ?? o.args[0])]); return;
      case "clip": return e(0, [Math.min(1, Math.max(0, f))]);
      case "gate": if (j) { if (S.o) e(0, m); } else S.o = f; return;
      case "change": if (f !== (S.v ?? 0)) { S.v = f; e(0, m); } return;
      case "expr": if (j) S.b = f; else e(0, [Math.exp(0 - f * (S.b || 0) * 0.115129)]); return;
      case "live.dial": case "live.menu": case "live.text": case "live.numbox":
        if (o.b.mode === 0) return e(0, ["bang"]);
        if (!bang) S.v = Math.min(S.mm[1], Math.max(S.mm[0], f)); return e(0, [S.v]);
      case "comment": if (f !== "set") throw Error("comment " + m); S.text = m.slice(1).join(" "); return;
      case "dspstate~": return e(1, [this.sim.sr]);
      case "biquad~": if (m.length !== 5) throw Error("biquad " + m); S.c = m; return;
      case "line~": S.to = f; S.n = Math.max(1, Math.round((m[1] || 0) * this.sim.sr / 1000)); return;
      case "snapshot~": return e(0, [o.last || 0]);
      case "peakamp~": e(0, [S.p]); S.p = 0; return;
      case "js": { const fn = o.ctx[f]; if (typeof fn !== "function") throw Error("js sans fonction " + f); return fn(...m.slice(1)); }
      default: throw Error("objet non simulé " + o.cls);
    }
  }
  start() { const o = Object.values(this.box).find(x => x.cls === "live.thisdevice"); this.emit(o, 0, ["bang"]); this.sim.flush(); }
  set(name, v) { this.get(this.ui[name], 0, [v]); this.sim.flush(); }
  val(name) { return this.ui[name].st.v; }
  texts() { return Object.values(this.box).filter(o => o.cls === "comment").map(o => o.st.text).filter(Boolean); }
  process(L, R) {
    const zero = new Float64Array(BS); let res;
    for (const o of this.metro && this.metro.st.on ? this.order : this.light) {
      const inp = i => { const a = o.sin[i]; if (!a) return null; if (a.length === 1) return a[0][0].sig[a[0][1]]; const s = new Float64Array(BS); a.forEach(([q, k]) => q.sig[k].forEach((v, n) => s[n] += v)); return s; };
      const S = o.st, y = o.sig[0], x = inp(0) || zero, z = inp(1);
      switch (o.cls) {
        case "plugin~": o.sig = [L, R]; break;
        case "plugout~": res = [x, z]; break;
        case "+~": for (let n = 0; n < BS; n++) y[n] = x[n] + z[n]; break;
        case "*~": { const k = o.args[0] ?? 0; for (let n = 0; n < BS; n++) y[n] = x[n] * (z ? z[n] : k); break; }
        case "biquad~": { const [a0, a1, a2, b1, b2] = S.c; for (let n = 0; n < BS; n++) { const v = a0 * x[n] + a1 * S.x1 + a2 * S.x2 - b1 * S.y1 - b2 * S.y2; S.x2 = S.x1; S.x1 = x[n]; S.y2 = S.y1; S.y1 = v; y[n] = v; } break; }
        case "line~": for (let n = 0; n < BS; n++) { if (S.n > 0) { S.v += (S.to - S.v) / S.n; S.n--; } y[n] = S.v; } break;
        case "average~": { const r = o.args[1] === "rms"; for (let n = 0; n < BS; n++) { const v = r ? x[n] * x[n] : x[n]; S.sum += v - S.buf[S.i]; S.buf[S.i] = v; S.i = (S.i + 1) % S.buf.length; } const m = Math.max(0, S.sum / S.buf.length); y.fill(r ? Math.sqrt(m) : m); break; }
        case "snapshot~": o.last = x[BS - 1]; break;
        case "peakamp~": for (let n = 0; n < BS; n++) S.p = Math.max(S.p, Math.abs(x[n])); break;
        default: throw Error("signal non simulé " + o.cls);
      }
    }
    return res;
  }
}
function clearT(S) { if (S.h) S.h.dead = 1; }
module.exports = { Sim, BS };
