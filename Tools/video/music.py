"""Original 120 bpm backing track for the Stroller Run video, synthesised from scratch.
python music.py out.wav [seconds]"""
import sys, wave
import numpy as np

SR = 44100
DUR = float(sys.argv[2]) if len(sys.argv) > 2 else 42.0
N = int(SR * (DUR + 1.5))
BEAT = 0.5
mix = np.zeros((N, 2))
rng = np.random.default_rng(7)


def at(t):
    return int(t * SR)


def add(sig, t, gain=1.0, pan=0.0):
    i = at(t)
    if i >= N:
        return
    sig = sig[: N - i] * gain
    mix[i:i + len(sig), 0] += sig * (1 - max(pan, 0))
    mix[i:i + len(sig), 1] += sig * (1 + min(pan, 0))


def env(n, a, d):
    e = np.ones(n)
    na = max(1, int(a * SR))
    e[:na] = np.linspace(0, 1, na)
    e[na:] = np.exp(-np.arange(n - na) / (d * SR))
    return e


def lowpass(x, cut):
    a = np.exp(-2 * np.pi * cut / SR)
    y = np.empty_like(x)
    s = 0.0
    for i in range(len(x)):  # small signals only
        s = (1 - a) * x[i] + a * s
        y[i] = s
    return y


def lp_fast(x, cut):
    # one-pole lowpass via cumulative filtering in blocks (vectorised with scipy-free trick)
    a = np.exp(-2 * np.pi * cut / SR)
    from numpy.lib.stride_tricks import sliding_window_view  # noqa: F401 (numpy only)
    y = np.empty_like(x)
    s = 0.0
    blk = 4096
    k = (1 - a) * a ** np.arange(blk)[::-1]
    for b in range(0, len(x), blk):
        seg = x[b:b + blk]
        # direct recursion is fine at this size using numpy cumulative approach
        out = np.empty_like(seg)
        for j in range(len(seg)):
            s = (1 - a) * seg[j] + a * s
            out[j] = s
        y[b:b + blk] = out
    return y


def kick():
    n = at(0.45)
    t = np.arange(n) / SR
    f = 45 + 110 * np.exp(-t * 28)
    ph = 2 * np.pi * np.cumsum(f) / SR
    return np.sin(ph) * env(n, 0.002, 0.16) * 0.95


def hat(open_=False):
    n = at(0.25 if open_ else 0.06)
    x = rng.standard_normal(n)
    x = x - np.concatenate([[0], x[:-1]])  # crude highpass
    return x * env(n, 0.001, 0.08 if open_ else 0.015) * 0.18


def clap():
    n = at(0.3)
    x = rng.standard_normal(n)
    x = lowpass(x - np.concatenate([[0], x[:-1]]), 4000)
    e = env(n, 0.001, 0.07)
    for d in (0.0, 0.012, 0.024):
        e[at(d):at(d) + 60] += 0.6
    return x * e * 0.55


def impact():
    n = at(1.6)
    t = np.arange(n) / SR
    boom = np.sin(2 * np.pi * np.cumsum(38 + 60 * np.exp(-t * 6)) / SR) * env(n, 0.003, 0.5)
    noise = lowpass(rng.standard_normal(n), 1800) * env(n, 0.002, 0.35) * 2.0
    return (boom * 0.9 + noise * 0.5)


def riser(length):
    n = at(length)
    t = np.arange(n) / SR
    x = rng.standard_normal(n)
    cut = np.linspace(400, 6000, n)
    y = np.empty(n)
    s = 0.0
    for i in range(n):
        a = np.exp(-2 * np.pi * cut[i] / SR)
        s = (1 - a) * x[i] + a * s
        y[i] = s
    return y * (t / length) ** 2 * 0.5


def saw(freq, n, detune=0.0):
    t = np.arange(n) / SR
    out = np.zeros(n)
    for dd in (-detune, 0, detune):
        ph = (t * freq * (1 + dd)) % 1.0
        out += 2 * ph - 1
    return out / 3


def note(m):
    return 440 * 2 ** ((m - 69) / 12)


# Am - F - C - G, one chord per bar (2 s)
CHORDS = [[57, 60, 64], [53, 57, 60], [48, 55, 60], [55, 59, 62]]
ROOTS = [45, 41, 48, 43]
BAR = 4 * BEAT
nbars = int(np.ceil(DUR / BAR))

# pad
for b in range(nbars):
    ch = CHORDS[b % 4]
    n = at(BAR + 0.3)
    sig = sum(saw(note(m), n, 0.004) for m in ch)
    sig = lowpass(sig, 900 if b < 4 else 1400)
    e = np.minimum(1, np.arange(n) / (0.25 * SR)) * np.minimum(1, (n - np.arange(n)) / (0.3 * SR))
    add(sig * e, b * BAR, 0.16)

# bass: eighths from bar 2, octave bounce from the drop
for b in range(2, nbars):
    t0 = b * BAR
    if t0 >= 37:
        break
    r = ROOTS[b % 4]
    for k in range(8):
        tt = t0 + k * BEAT / 2
        if tt >= 37:
            break
        m = r - 12 if (b < 4 or k % 2 == 0) else r
        n = at(BEAT / 2 * 0.9)
        sig = lowpass(saw(note(m), n), 500) * env(n, 0.004, 0.12)
        add(sig, tt, 0.55)

# drums from the drop at 8 s to 37 s
t = 8.0
while t < 37 - 1e-6:
    k = round((t - 8) / BEAT)
    add(kick(), t, 0.9)
    add(hat(open_=False), t + BEAT / 2, 1.0, 0.3)
    if t >= 14 and k % 2 == 1:
        add(clap(), t, 0.8, -0.1)
    if t >= 20:
        add(hat(), t + BEAT / 4, 0.5, -0.3)
        add(hat(), t + 3 * BEAT / 4, 0.5, -0.3)
    t += BEAT

# hits on the cuts, and risers into the drop and the end card
for tt in (0.0, 2.0, 4.0, 8.0, 32.0, 37.0):
    add(impact(), tt, 0.7 if tt else 0.5)
add(riser(2.0), 6.0, 0.8)
add(riser(1.0), 36.0, 0.6)

# master: fade out, soft clip, normalise
total = at(DUR)
fade = np.ones(N)
fade[at(DUR - 3.0):] = np.linspace(1, 0, N - at(DUR - 3.0)) ** 2
mix *= fade[:, None]
mix = mix[:total]
mix = np.tanh(mix * 1.2)
mix /= np.abs(mix).max() / 0.89
with wave.open(sys.argv[1], "wb") as w:
    w.setnchannels(2)
    w.setsampwidth(2)
    w.setframerate(SR)
    w.writeframes((mix * 32767).astype("<i2").tobytes())
print("wrote", sys.argv[1], DUR, "s")
