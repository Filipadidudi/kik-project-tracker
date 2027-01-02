"""Génère les devices KIK Mix (.amxd) et leur version de secours (.maxpat)."""
import json, struct, pathlib
OUT = pathlib.Path(__file__).resolve().parent.parent / "KIK-Mix"
NB = 16

class Patch:
    def __init__(s, width):
        s.boxes, s.lines, s.n, s.width, s.params = [], [], 0, width, {}
    def add(s, cls, ni, no, rect, outtypes=None, pres=None, **kw):
        s.n += 1
        b = dict(id=f"obj-{s.n}", maxclass=cls, numinlets=ni, numoutlets=no, patching_rect=[float(v) for v in rect], **kw)
        if no: b["outlettype"] = outtypes or [""] * no
        if pres: b.update(presentation=1, presentation_rect=[float(v) for v in pres])
        s.boxes.append({"box": b}); return b["id"]
    def obj(s, text, ni, no, x, y, sig=False, types=None):
        return s.add("newobj", ni, no, [x, y, max(40, len(text) * 7), 22], types or (["signal"] * no if sig else None), text=text)
    def msg(s, text, x, y): return s.add("message", 2, 1, [x, y, max(30, len(text) * 7), 22], text=text)
    def wire(s, a, o, b, i=0): s.lines.append({"patchline": {"source": [a, o], "destination": [b, i]}})
    def label(s, text, pres, size=10.0, bold=False, color=None, x=900, y=0):
        kw = dict(text=text, fontsize=size, fontname="Ableton Sans Medium" if not bold else "Ableton Sans Bold")
        if color: kw["textcolor"] = color
        return s.add("comment", 1, 0, [x, y, 150, 20], pres=pres, **kw)
    def param(s, cls, name, short, pres, x, y, **v):
        val = dict(parameter_longname=name, parameter_shortname=short, parameter_modmode=0, **v)
        ni, no, t = {"live.dial": (1, 2, ["", "float"]), "live.menu": (1, 3, ["", "", "float"]), "live.text": (1, 2, ["", ""]),
                     "live.numbox": (1, 2, ["", "float"])}[cls]
        extra = v.pop("_extra", {})
        val.pop("_extra", None)
        i = s.add(cls, ni, no, [x, y, 44, 48], t, pres, parameter_enable=1, varname=name,
                  saved_attribute_attributes={"valueof": val}, **extra)
        s.params[i] = [name, short, 0]; return i
    def dial(s, name, short, lo, hi, init, unit, pres, x, y, exp=1.0, **kw):
        return s.param("live.dial", name, short, pres, x, y, parameter_type=0, parameter_unitstyle=unit, parameter_mmin=float(lo),
                       parameter_mmax=float(hi), parameter_initial_enable=1, parameter_initial=[init], parameter_exponent=exp, **kw)
    def toggle(s, name, off, on, pres, x, y, init=0, mode=1):
        return s.param("live.text", name, name, pres, x, y, parameter_type=2, parameter_mmax=1, parameter_enum=["off", "on"],
                       parameter_initial_enable=1, parameter_initial=[init], _extra=dict(mode=mode, text=off, texton=on))
    def json(s):
        params = dict(s.params); params["parameterbanks"] = {}
        return {"patcher": {"fileversion": 1, "appversion": {"major": 8, "minor": 6, "revision": 0, "architecture": "x64", "modernui": 1},
            "classnamespace": "box", "rect": [60.0, 90.0, 1300.0, 800.0], "openinpresentation": 1, "default_fontsize": 10.0,
            "default_fontface": 0, "default_fontname": "Arial", "gridonopen": 1, "gridsize": [8.0, 8.0], "gridsnaponopen": 1,
            "objectsnaponopen": 1, "statusbarvisible": 2, "toolbarvisible": 1, "devicewidth": float(s.width),
            "boxes": s.boxes, "lines": s.lines, "parameters": params, "dependency_cache": [], "autosave": 0}}
    def save(s, name):
        txt = json.dumps(s.json(), indent=1, ensure_ascii=False)
        (OUT / "secours").mkdir(parents=True, exist_ok=True)
        (OUT / "secours" / f"{name}.maxpat").write_text(txt, encoding="utf-8")
        body = txt.encode("utf-8") + b"\n\0"
        head = b"ampf" + struct.pack("<I", 4) + b"aaaa" + b"meta" + struct.pack("<II", 4, 0) + b"ptch" + struct.pack("<I", len(body))
        (OUT / f"{name}.amxd").write_bytes(head + body)
        print(name, len(s.boxes), "objets,", len(s.lines), "câbles")

def piste():
    p = Patch(520)
    inp = p.obj("plugin~", 2, 2, 20, 20, True); out = p.obj("plugout~", 2, 2, 20, 700, True)
    js = p.add("newobj", 1, 5, [500, 400, 180, 22], text="js kikmix_piste.js")
    # commandes du js vers l'interface et le DSP
    dials = ["gain", "pan", "hp", "f1", "g1", "f2", "g2", "f3", "g3", "duck", "ref", "orig", "ver"]
    keys = dials + ["status", "metro", "gate", "scale", "depth", "askparams"]
    rt = p.obj("route " + " ".join(keys), 1, len(keys) + 1, 500, 440); p.wire(js, 0, rt)
    K = {k: i for i, k in enumerate(keys)}
    # analyse
    add = p.obj("+~", 2, 1, 20, 60, True); mono = p.obj("*~ 0.5", 2, 1, 20, 90, True)
    p.wire(inp, 0, add, 0); p.wire(inp, 1, add, 1); p.wire(add, 0, mono)
    rc = p.obj("route " + " ".join(map(str, range(NB))), 1, NB + 1, 700, 470); p.wire(js, 2, rc)
    metro = p.obj("metro 100", 2, 1, 700, 520, types=["bang"]); p.wire(rt, K["metro"], metro)
    tr = p.obj("t b b", 1, 2, 700, 550, types=["bang", "bang"]); p.wire(metro, 0, tr)
    pack = p.obj("pack" + " 0." * (NB + 4), NB + 4, 1, 700, 640)
    pf = p.obj("prepend frame", 1, 1, 700, 670); p.wire(pack, 0, pf); p.wire(pf, 0, js)
    for b in range(NB):
        x = 760 + b * 70
        f1 = p.obj("biquad~", 6, 1, x, 60, True); f2 = p.obj("biquad~", 6, 1, x, 90, True)
        av = p.obj("average~ 4800 rms", 1, 1, x, 120, True); sn = p.obj("snapshot~", 2, 1, x, 150, types=["float"])
        p.wire(mono, 0, f1); p.wire(f1, 0, f2); p.wire(f2, 0, av); p.wire(av, 0, sn)
        p.wire(rc, b, f1); p.wire(rc, b, f2)
        p.wire(tr, 0 if b == 0 else 1, sn); p.wire(sn, 0, pack, b)
    sq = [p.obj("*~", 2, 1, 120 + 60 * c, 60, True) for c in (0, 1)]
    ss = p.obj("+~", 2, 1, 120, 90, True); sh = p.obj("*~ 0.5", 2, 1, 120, 120, True)
    sa = p.obj("average~ 4800", 1, 1, 120, 150, True); sn = p.obj("snapshot~", 2, 1, 120, 180, types=["float"])
    for c in (0, 1):
        p.wire(inp, c, sq[c], 0); p.wire(inp, c, sq[c], 1); p.wire(sq[c], 0, ss, c)
        pk = p.obj("peakamp~", 2, 1, 260 + 80 * c, 60, types=["float"])
        p.wire(inp, c, pk); p.wire(tr, 1, pk); p.wire(pk, 0, pack, NB + 1 + c)
    p.wire(ss, 0, sh); p.wire(sh, 0, sa); p.wire(sa, 0, sn); p.wire(tr, 1, sn); p.wire(sn, 0, pack, NB)
    # égaliseur
    rq = p.obj("route 0 1 2 3 4 5", 1, 7, 300, 470); p.wire(js, 1, rq)
    duck = p.obj("line~ 1.", 2, 2, 400, 640, types=["signal", "bang"])
    for c in (0, 1):
        prev = (inp, c)
        for i in range(5):
            q = p.obj("biquad~", 6, 1, 20 + 130 * c, 480 + 30 * i, True)
            p.wire(prev[0], prev[1], q); p.wire(rq, i, q); prev = (q, 0)
        g = p.obj("*~ 1.", 2, 1, 20 + 130 * c, 635, True); gl = p.obj("line~ 1.", 2, 2, 90 + 130 * c, 605, types=["signal", "bang"])
        d = p.obj("*~ 1.", 2, 1, 20 + 130 * c, 665, True)
        p.wire(prev[0], 0, g); p.wire(js, 3 + c, gl); p.wire(gl, 0, g, 1); p.wire(g, 0, d); p.wire(duck, 0, d, 1); p.wire(d, 0, out, c)
    # détection du kick (émise par les pistes Kick / Batterie)
    lp = p.obj("biquad~", 6, 1, 460, 60, True); pa = p.obj("peakamp~ 10", 2, 1, 460, 90, types=["float"])
    pl = p.obj("peakamp~", 2, 1, 560, 90, types=["float"])
    p.wire(mono, 0, lp); p.wire(rq, 5, lp); p.wire(lp, 0, pa); p.wire(lp, 0, pl); p.wire(tr, 1, pl); p.wire(pl, 0, pack, NB + 3)
    sc = p.obj("* 0.", 2, 1, 460, 120, types=["float"]); cl = p.obj("clip 0. 1.", 3, 1, 460, 150, types=["float"])
    gt = p.obj("gate", 2, 1, 460, 180); ch = p.obj("change 0.", 1, 3, 460, 210, types=["", "int", "int"]); se = p.obj("s kikmix_kick", 1, 0, 460, 240)
    p.wire(pa, 0, sc); p.wire(rt, K["scale"], sc, 1); p.wire(sc, 0, cl); p.wire(cl, 0, gt, 1); p.wire(rt, K["gate"], gt, 0)
    p.wire(gt, 0, ch); p.wire(ch, 0, se)
    # la basse s'efface
    rk = p.obj("r kikmix_kick", 0, 1, 400, 480); tk = p.obj("t f b", 1, 2, 400, 510, types=["float", "bang"]); dl = p.obj("delay 200", 2, 1, 460, 540, types=["bang"])
    z = p.msg("0.", 460, 570); ex = p.obj("expr exp(0.-$f1*$f2*0.115129)", 2, 1, 400, 595); rm = p.msg("$1 12", 400, 618)
    p.wire(rk, 0, tk); p.wire(tk, 1, dl); p.wire(tk, 0, ex); p.wire(dl, 0, z); p.wire(z, 0, ex); p.wire(rt, K["depth"], ex, 1)
    p.wire(ex, 0, rm); p.wire(rm, 0, duck)
    # dialogue avec le Cerveau et démarrage
    rb = p.obj("r kikmix_cmd", 0, 1, 500, 300); df = p.obj("deferlow", 1, 1, 500, 330); p.wire(rb, 0, df); p.wire(df, 0, js)
    td = p.obj("live.thisdevice", 1, 3, 600, 240, types=["bang", "int", "int"]); ti = p.obj("t b b", 1, 2, 600, 270, types=["bang", "bang"])
    di = p.obj("deferlow", 1, 1, 600, 300); mi = p.msg("init", 600, 330); ds = p.obj("dspstate~", 1, 4, 680, 300, types=["int", "float", "int", "int"])
    ps = p.obj("prepend samplerate", 1, 1, 680, 360)
    p.wire(td, 0, ti); p.wire(ti, 1, ds); p.wire(ds, 1, ps); p.wire(ps, 0, js); p.wire(ti, 0, di); p.wire(di, 0, mi); p.wire(mi, 0, js)
    # interface
    p.label("KIK MIX 1.3", [8, 6, 104, 18], 12.0, True)
    role = p.param("live.menu", "Role", "Rôle", [8, 32, 104, 16], 20, 760, parameter_type=2, parameter_mmax=13, parameter_initial_enable=1, parameter_initial=[0],
        parameter_enum=["Auto (nom)", "Voix", "Choeurs", "Kick", "Batterie", "Caisse claire", "Hi-hats", "Percus", "Basse / 808", "Synthé lead", "Synthé", "Nappe", "Effets", "Ignorer"])
    st = p.label("...", [6, 52, 112, 30]); ps2 = p.obj("prepend set", 1, 1, 500, 500); p.wire(rt, K["status"], ps2); p.wire(ps2, 0, st)
    on = p.toggle("Actif", "Éteint", "Actif", [8, 140, 104, 18], 140, 760, init=1)
    spec = {"gain": ("Gain", "Gain", -30, 24, 0, 4, 120, 30, 1.0), "pan": ("Pan", "Pan", -50, 50, 0, 6, 120, 98, 1.0),
            "hp": ("Coupe-bas", "Coupe-bas", 20, 500, 20, 3, 180, 30, 2.0), "duck": ("Duck kick", "Duck kick", 0, 12, 0, 4, 180, 98, 1.0),
            "f1": ("Zone 1 freq", "Zone 1", 20, 16000, 300, 3, 250, 30, 4.0), "g1": ("Zone 1 dB", "Coupe 1", -12, 6, 0, 4, 250, 98, 1.0),
            "f2": ("Zone 2 freq", "Zone 2", 20, 16000, 1000, 3, 310, 30, 4.0), "g2": ("Zone 2 dB", "Coupe 2", -12, 6, 0, 4, 310, 98, 1.0),
            "f3": ("Zone 3 freq", "Zone 3", 20, 16000, 3000, 3, 370, 30, 4.0), "g3": ("Zone 3 dB", "Coupe 3", -12, 6, 0, 4, 370, 98, 1.0),
            "ref": ("Ref kick", "Réf kick", -60, 0, 0, 4, 440, 98, 1.0)}
    allp = [("role", role), ("on", on)]
    for n, (k, (ln, sh_, lo, hi, ini, u, px, py, e)) in enumerate(spec.items()):
        d = p.dial(ln, sh_, lo, hi, ini, u, [px, py, 54, 48], 200 + 60 * n, 760, e); allp.append((k, d)); p.wire(rt, K[k], d)
    d = p.dial("Fader origine", "Fader orig", -70, 6, 0, 4, None, 980, 760); allp.append(("orig", d)); p.wire(rt, K["orig"], d)
    d = p.dial("Version reglages", "Version", 0, 100, 0, 1, None, 1040, 760); allp.append(("ver", d)); p.wire(rt, K["ver"], d)
    p.label("Volume", [120, 8, 110, 18]); p.label("Zones laissées aux autres", [250, 8, 180, 18])
    back = p.obj("deferlow", 1, 1, 20, 880); p.wire(back, 0, js)
    for n, (k, i) in enumerate(allp):
        pr = p.obj(f"prepend param {k}", 1, 1, 20 + 130 * n, 840); p.wire(i, 0, pr); p.wire(pr, 0, back); p.wire(rt, K["askparams"], i)
    p.save("KIK Mix Piste")

def cerveau():
    p = Patch(700)
    inp = p.obj("plugin~", 2, 2, 20, 20, True); out = p.obj("plugout~", 2, 2, 20, 60, True)
    p.wire(inp, 0, out, 0); p.wire(inp, 1, out, 1)
    js = p.add("newobj", 1, 2, [300, 300, 190, 22], text="js kikmix_cerveau.js")
    rt = p.obj("route status btn_ecoute btn_avant askparams", 1, 5, 300, 340); p.wire(js, 0, rt)
    r = p.obj("r kikmix_up", 0, 1, 300, 200); d = p.obj("deferlow", 1, 1, 300, 230); p.wire(r, 0, d); p.wire(d, 0, js)
    td = p.obj("live.thisdevice", 1, 3, 420, 200, types=["bang", "int", "int"]); di = p.obj("deferlow", 1, 1, 420, 230); mi = p.msg("init", 420, 260)
    p.wire(td, 0, di); p.wire(di, 0, mi); p.wire(mi, 0, js)
    p.label("KIK MIX 1.3   Cerveau", [8, 6, 180, 18], 12.0, True)
    b = [("ecouter", p.toggle("Ecouter", "1. Écouter", "J'écoute...", [8, 32, 112, 24], 20, 400)),
         ("mixer", p.toggle("Mixer", "2. Mixer", "2. Mixer", [8, 62, 112, 24], 80, 400, mode=0)),
         ("original", p.toggle("Avant Apres", "Son : MIX KIK", "Son : ORIGINAL", [8, 92, 112, 24], 140, 400)),
         ("faders", p.toggle("Remettre faders", "Remettre mes faders", "Remettre mes faders", [8, 138, 112, 18], 200, 400, mode=0))]
    back = p.obj("deferlow", 1, 1, 20, 520); p.wire(back, 0, js)
    for n, (m, i) in enumerate(b):
        if m in ("mixer", "faders"):
            x = p.msg(m, 20 + n * 100, 480); p.wire(i, 0, x)
        else:
            x = p.obj(f"prepend {m}", 1, 1, 20 + n * 100, 480); p.wire(i, 0, x)
        p.wire(x, 0, back)
    p.wire(rt, 1, b[0][1]); p.wire(rt, 2, b[2][1])
    for n, (k, ln, lo, hi, ini, u, px, py) in enumerate([("intensite", "Intensite", 0, 100, 60, 5, 134, 30), ("rythme", "Kick et basse", -9, 9, 0, 4, 194, 30),
                                                 ("synthes", "Synthes", -9, 9, 0, 4, 134, 98), ("voix", "Voix", -9, 9, 0, 4, 194, 98)]):
        i = p.dial(ln, {"intensite": "Intensité", "synthes": "Synthés", "rythme": "Kick+basse"}.get(k, ln), lo, hi, ini, u, [px, py, 56, 48], 500 + 60 * n, 400)
        x = p.obj(f"prepend param {k}", 1, 1, 500 + 120 * n, 480); p.wire(i, 0, x); p.wire(x, 0, back); p.wire(rt, 3, i)
    st = p.label("...", [260, 6, 430, 18], 11.0, True); ps = p.obj("prepend set", 1, 1, 300, 380); p.wire(rt, 0, ps); p.wire(ps, 0, st)
    rl = p.obj("route " + " ".join(map(str, range(9))), 1, 10, 480, 340); p.wire(js, 1, rl)
    for i in range(9):
        p.wire(rl, i, p.label("", [260, 28 + i * 15, 430, 17], 9.5, x=900, y=40 + 25 * i))
    p.save("KIK Mix Cerveau")

piste(); cerveau()
