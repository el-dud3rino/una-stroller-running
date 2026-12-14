"""Stroller Run hype video. Writes raw RGB frames to stdout.
python render.py land|vert   (W x H = 1920x1080 or 1080x1920, 30 fps)"""
import importlib.util, io, math, sys, zipfile
import numpy as np
from PIL import Image, ImageDraw, ImageFont

MODE = sys.argv[1]
W, H = (1920, 1080) if MODE == "land" else (1080, 1920)
VERT = MODE == "vert"
FPS = 30
DUR = 42.0
G = "/g"
SHOTS = G + "/una-stroller-running/sim-out"
FIG = G + "/una-sdk/Docs/Templates/Figma-UI-Kit/UNA-Watch-UI-Resource-Pack.fig"
FONTS = G + "/una-sdk/Docs/Tutorials/Buttons/Software/Apps/TouchGFX-GUI/assets/fonts/"

ORANGE = (255, 165, 0)
TEAL = (0, 178, 178)
BLUE = (47, 124, 255)
WHITE = (255, 255, 255)
GREY = (200, 204, 212)


def font(w, s):
    return ImageFont.truetype(FONTS + f"Poppins-{w}.ttf", s)


# ---------- watch ----------
HCX, HCY, HD = 999.5, 1010.5, 734.0
_z = zipfile.ZipFile(FIG)
_render = Image.open(io.BytesIO(_z.read(next(n for n in _z.namelist() if n.endswith("7214c36d"))))).convert("RGBA")
SCREEN_D = 580 if VERT else 520          # displayed screen diameter
K = SCREEN_D / 240.0
FRAME_S = (238 * K) / HD
FRAME = _render.resize((round(_render.width * FRAME_S), round(_render.height * FRAME_S)), Image.LANCZOS)
FCX, FCY = HCX * FRAME_S, HCY * FRAME_S
WATCH_C = (W // 2, 1300) if VERT else (1340, 540)
_screen_cache = {}


def screen(name):
    if name not in _screen_cache:
        d, f = name.rsplit("/", 1)
        im = Image.open(f"{SHOTS}/{d}/4x/{f}.png").convert("RGB")   # Real-ESRGAN 4x (960x960)
        big = im.resize((SCREEN_D, SCREEN_D), Image.LANCZOS)
        m = Image.new("L", (SCREEN_D * 4, SCREEN_D * 4), 0)
        ImageDraw.Draw(m).ellipse((0, 0, SCREEN_D * 4 - 1, SCREEN_D * 4 - 1), fill=255)
        sp = big.convert("RGBA")
        sp.putalpha(m.resize((SCREEN_D, SCREEN_D), Image.LANCZOS))
        _screen_cache[name] = sp
    return _screen_cache[name]


# ---------- helpers ----------
def ease(x):
    x = min(max(x, 0.0), 1.0)
    return 1 - (1 - x) ** 3


def with_alpha(sp, a):
    if a >= 0.999:
        return sp
    sp = sp.copy()
    al = sp.getchannel("A").point(lambda v: int(v * a))
    sp.putalpha(al)
    return sp


def paste(canvas, sp, x, y, a=1.0):
    """alpha-composite sp at (x, y), clipped to the canvas"""
    if a <= 0.001:
        return
    x, y = int(round(x)), int(round(y))
    l, t = max(0, -x), max(0, -y)
    r, b = min(sp.width, W - x), min(sp.height, H - y)
    if r <= l or b <= t:
        return
    part = sp.crop((l, t, r, b)) if (l, t, r, b) != (0, 0, sp.width, sp.height) else sp
    canvas.alpha_composite(with_alpha(part, a), (x + l, y + t))


def text_sprite(lines, size, weight="SemiBold", align="left", spacing=1.08, maxw=None):
    """lines: list of (text, colour). Returns RGBA sprite."""
    f = font(weight, size)
    asc, desc = f.getmetrics()
    lh = int(size * spacing)
    # wrap
    out = []
    for txt, col in lines:
        if maxw is None:
            out.append((txt, col))
            continue
        cur = ""
        for word in txt.split(" "):
            test = (cur + " " + word).strip()
            if f.getlength(test) <= maxw or not cur:
                cur = test
            else:
                out.append((cur, col))
                cur = word
        out.append((cur, col))
    wmax = int(max(f.getlength(t) for t, _ in out)) + 8
    sp = Image.new("RGBA", (wmax, lh * (len(out) - 1) + asc + desc + 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(sp)
    for i, (t, col) in enumerate(out):
        x = 0 if align == "left" else (wmax - f.getlength(t)) / 2
        d.text((x, i * lh), t, font=f, fill=col)
    return sp


def bar(col, w=72, h=6):
    sp = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(sp).rounded_rectangle((0, 0, w - 1, h - 1), h // 2, fill=col)
    return sp


def pill(txt, size, col):
    f = font("Medium", size)
    tw = f.getlength(txt)
    pad = size * 0.9
    w, h = int(tw + 2 * pad), int(size * 2.1)
    sp = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(sp)
    d.rounded_rectangle((0, 0, w - 1, h - 1), h // 2, fill=(255, 255, 255, 18), outline=col + (200,), width=2)
    d.text((pad, h / 2), txt, font=f, fill=WHITE, anchor="lm")
    return sp


def icon(size, col=TEAL):
    spec = importlib.util.spec_from_file_location("mk", G + "/una-stroller-running/Tools/make-icon.py")
    mk = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mk)
    a = mk.draw(size, S=4).getchannel("A")
    sp = Image.new("RGBA", (size, size), col + (255,))
    sp.putalpha(a)
    return sp


# ---------- background ----------
LW, LH = W // 4, H // 4
_yy, _xx = np.mgrid[0:LH, 0:LW].astype(np.float32)
_dither = (np.random.default_rng(1).random((H, W, 1)) * 2 - 1).astype(np.float32) * 1.2
BASE = np.array([7, 8, 12], np.float32)


def background(t, cols):
    img = np.zeros((LH, LW, 3), np.float32) + BASE
    anchors = [(0.22, 0.28), (0.8, 0.72), (0.65, 0.18)] if not VERT else [(0.25, 0.2), (0.78, 0.62), (0.3, 0.85)]
    for i, (col, inten) in enumerate(cols):
        if inten <= 0:
            continue
        ax, ay = anchors[i % 3]
        cx = (ax + 0.05 * math.sin(t * 0.35 + i * 2.1)) * LW
        cy = (ay + 0.05 * math.cos(t * 0.29 + i * 1.3)) * LH
        sig = 0.21 * max(LW, LH)
        g = np.exp(-((_xx - cx) ** 2 + (_yy - cy) ** 2) / (2 * sig * sig))
        img += g[..., None] * np.array(col, np.float32) * 0.24 * inten
    full = np.asarray(Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).resize((W, H), Image.BILINEAR), np.float32)
    full += _dither
    return Image.fromarray(np.clip(full, 0, 255).astype(np.uint8)).convert("RGBA")


# ---------- scenes ----------
# (start, end, kind, data)
SC = []


def scene(a, b, kind, **kw):
    SC.append(dict(a=a, b=b, kind=kind, **kw))


scene(0, 2, "card", lines=[("PUSHING A", WHITE), ("STROLLER?", WHITE)], glow=[(ORANGE, 0.8), (TEAL, 0.6)])
scene(2, 4, "card", lines=[("YOUR PACE", WHITE), ("DOESN'T SHOW", WHITE), ("THE WORK.", ORANGE)], glow=[(ORANGE, 1.0), (BLUE, 0.5)])
scene(4, 8, "logo", sub="The stroller running app for the UNA Watch", glow=[(TEAL, 1.0), (ORANGE, 0.7)])
scene(8, 14, "feat", accent=ORANGE, title=["SOLO PACE."],
      body="The big number is the pace you'd run on your own, on the flat, for the same effort. Your actual pace sits below it.",
      shots=[(0, "video-run/03-flat")], glow=[(ORANGE, 0.9), (TEAL, 0.6)])
scene(14, 20, "feat", accent=ORANGE, title=["HILLS COUNT", "TOO."],
      body="5:35 up a 6% climb with the stroller is +40% effort. That's a 3:58 solo.",
      shots=[(0, "video-run/04-climb")], glow=[(ORANGE, 1.0), (BLUE, 0.5)])
scene(20, 26, "feat", accent=TEAL, title=["YOUR LOAD."],
      body="Stroller, child and extra weight, set on the phone or the watch. Road, gravel or trail.",
      shots=[(0, "video-explore/04-stroller"), (2.0, "video-explore/06-weight-list"), (4.0, "video-explore/09-surface-gravel")],
      glow=[(TEAL, 1.0), (BLUE, 0.6)])
scene(26, 32, "feat", accent=BLUE, title=["EVERYTHING ELSE", "STILL WORKS."],
      body="FIT recording, laps, intervals, workouts, heart rate alerts and the run summary.",
      shots=[(0, "video-run/06-face3"), (2.0, "video-run/10-save-row"), (4.0, "video-run/12-summary2")],
      glow=[(BLUE, 1.0), (TEAL, 0.6)])
scene(32, 37, "open", glow=[(TEAL, 0.9), (ORANGE, 0.5)])
scene(37, 42, "end", glow=[(TEAL, 1.0), (ORANGE, 0.8), (BLUE, 0.4)])

# watch-continuous stretch
WATCH_IN, WATCH_OUT = 8.0, 32.0

# pre-build sprites
TS = 96 if VERT else 84            # feature title size
BS = 38 if VERT else 36            # body size
CARD = 128 if VERT else 140
TEXT_W = 940 if VERT else 700
for s in SC:
    if s["kind"] == "card":
        s["sp"] = text_sprite(s["lines"], CARD, "SemiBold", align="center", spacing=1.02)
    elif s["kind"] == "feat":
        al = "center" if VERT else "left"
        s["bar"] = bar(s["accent"])
        s["tsp"] = text_sprite([(l, WHITE) for l in s["title"]], TS, "SemiBold", align=al, spacing=1.05)
        s["bsp"] = text_sprite([(s["body"], GREY)], BS, "Regular", align=al, spacing=1.4, maxw=TEXT_W - 20)
    elif s["kind"] in ("logo", "end"):
        s["icon"] = icon(300 if VERT else 260)
        s["name"] = text_sprite([("STROLLER RUN", WHITE)], 120 if VERT else 132, "SemiBold", align="center")
        sub = s.get("sub") or "On the UNA app store"
        s["sub_sp"] = text_sprite([(sub, GREY)], 40 if VERT else 40, "Regular", align="center", maxw=W - 160)
        if s["kind"] == "end":
            s["pill"] = pill("Open source  |  MIT", 34, TEAL)
    elif s["kind"] == "open":
        s["bar"] = bar(TEAL)
        s["tsp"] = text_sprite([("OPEN SOURCE.", WHITE)], 128 if VERT else 140, "SemiBold", align="center")
        s["bsp"] = text_sprite([("Read the maths, check it against your own runs, build on it. MIT licensed.", GREY)],
                               BS + 4, "Regular", align="center", spacing=1.4, maxw=900 if VERT else 1100)
        s["pill"] = pill("github.com/el-dud3rino/una-stroller-running", 30 if VERT else 34, TEAL)


def fade_io(u, D, fin=0.45, fout=0.3, delay=0.0):
    return ease((u - delay) / fin) * min(1.0, max(0.0, (D - u) / fout))


def glow_at(t):
    """cross-fade scene glows over 0.6 s around each cut"""
    cur = next(s for s in SC if s["a"] <= t < s["b"]) if t < DUR else SC[-1]
    i = SC.index(cur)
    cols = list(cur["glow"])
    if i > 0 and t - cur["a"] < 0.6:
        k = (t - cur["a"]) / 0.6
        prev = SC[i - 1]["glow"]
        cols = [(c, v * k) for c, v in cols] + [(c, v * (1 - k)) for c, v in prev]
    return cols


def draw_watch(cv, t):
    if not (WATCH_IN <= t < WATCH_OUT):
        return
    a = ease((t - WATCH_IN) / 0.6) * min(1.0, (WATCH_OUT - t) / 0.4)
    slide = (1 - ease((t - WATCH_IN) / 0.7)) * 60
    # the shot timeline across feature scenes
    tl = []
    for s in SC:
        if s["kind"] == "feat":
            tl += [(s["a"] + o, n) for o, n in s["shots"]]
    cx, cy = WATCH_C[0], WATCH_C[1] + slide
    cur = [x for x in tl if x[0] <= t]
    t0, n0 = cur[-1]
    paste(cv, screen(n0), cx - SCREEN_D / 2, cy - SCREEN_D / 2, a)
    if len(cur) > 1 and t - t0 < 0.35:  # cross-fade from the previous shot
        k = ease((t - t0) / 0.35)
        paste(cv, screen(cur[-2][1]), cx - SCREEN_D / 2, cy - SCREEN_D / 2, a * (1 - k))
    paste(cv, FRAME, cx - FCX, cy - FCY, a)


def frame(t):
    cv = background(t, glow_at(t))
    for s in SC:
        if not (s["a"] <= t < s["b"]):
            continue
        u, D = t - s["a"], s["b"] - s["a"]
        k = s["kind"]
        if k == "card":
            sp = s["sp"]
            sc = 1.0 + 0.07 * (1 - ease(u / 0.5))
            if sc > 1.001:
                sp = sp.resize((int(sp.width * sc), int(sp.height * sc)), Image.BILINEAR)
            a = ease(u / 0.22) * min(1.0, (D - u) / 0.15)
            paste(cv, sp, (W - sp.width) / 2, (H - sp.height) / 2, a)
        elif k == "feat":
            if VERT:
                y0 = 170
                items = [(s["bar"], 0.05), (s["tsp"], 0.12), (s["bsp"], 0.3)]
                y = y0
                for sp, dl in items:
                    a = fade_io(u, D, delay=dl)
                    off = (1 - ease((u - dl) / 0.5)) * 36
                    paste(cv, sp, (W - sp.width) / 2, y + off, a)
                    y += sp.height + (34 if sp is s["bar"] else 26)
            else:
                th = s["bar"].height + 30 + s["tsp"].height + 24 + s["bsp"].height
                y = (H - th) / 2
                x = 170
                for sp, dl, gap in ((s["bar"], 0.05, 30), (s["tsp"], 0.12, 24), (s["bsp"], 0.3, 0)):
                    a = fade_io(u, D, delay=dl)
                    off = (1 - ease((u - dl) / 0.5)) * 36
                    paste(cv, sp, x, y + off, a)
                    y += sp.height + gap
        elif k in ("logo", "end"):
            ic, nm, sb = s["icon"], s["name"], s["sub_sp"]
            parts = [(ic, 0.0, 40), (nm, 0.15, 18), (sb, 0.3, 40)]
            if k == "end":
                parts.append((s["pill"], 0.45, 0))
            tot = sum(p.height + g for p, _, g in parts)
            y = (H - tot) / 2
            fout = 0.3 if k == "logo" else 1.2
            for sp, dl, gap in parts:
                a = ease((u - dl) / 0.5) * min(1.0, (D - u) / fout)
                off = (1 - ease((u - dl) / 0.6)) * 40
                if sp is ic:
                    sc = 0.85 + 0.15 * ease((u - dl) / 0.6)
                    sp2 = sp.resize((int(sp.width * sc), int(sp.height * sc)), Image.LANCZOS) if sc < 0.999 else sp
                    paste(cv, sp2, (W - sp2.width) / 2, y + (sp.height - sp2.height) / 2, a)
                else:
                    paste(cv, sp, (W - sp.width) / 2, y + off, a)
                y += sp.height + gap
        elif k == "open":
            parts = [(s["bar"], 0.05, 34), (s["tsp"], 0.1, 30), (s["bsp"], 0.3, 50), (s["pill"], 0.5, 0)]
            tot = sum(p.height + g for p, _, g in parts)
            y = (H - tot) / 2
            for sp, dl, gap in parts:
                a = fade_io(u, D, delay=dl)
                off = (1 - ease((u - dl) / 0.5)) * 36
                paste(cv, sp, (W - sp.width) / 2, y + off, a)
                y += sp.height + gap
    draw_watch(cv, t)
    # global fade from and to black
    g = min(1.0, t / 0.3) * min(1.0, (DUR - t) / 0.8)
    out = cv.convert("RGB")
    if g < 1:
        out = Image.blend(Image.new("RGB", (W, H)), out, max(g, 0))
    return out


if __name__ == "__main__":
    only = sys.argv[2:]  # optional: times to write as PNG for preview
    if only:
        for ts in only:
            frame(float(ts)).save(f"/s/preview/{MODE}-{ts}.png")
        sys.exit()
    o = sys.stdout.buffer
    for i in range(int(DUR * FPS)):
        o.write(frame(i / FPS).tobytes())
