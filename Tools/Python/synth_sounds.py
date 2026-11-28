"""Synthesizes every sound in the game (stdlib only, no third-party audio) into RawAssets/Audio/*.wav.

Run with any Python 3:  python Tools/Python/synth_sounds.py
Then import with:       powershell -File Tools/RunPython.ps1 Tools/Python/import_sounds.py
"""
import math
import os
import random
import struct
import wave

RATE = 22050
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "RawAssets", "Audio")


def write(name, samples, peak=0.8):
    os.makedirs(OUT, exist_ok=True)
    m = max(1e-6, max(abs(s) for s in samples))
    scale = peak / m
    path = os.path.join(OUT, f"S_{name}.wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s * scale)) * 32767)) for s in samples))
    print("wrote", path, f"{len(samples) / RATE:.2f}s")


def env(i, n, attack=0.005, release=None):
    t = i / RATE
    a = min(1.0, t / attack) if attack > 0 else 1.0
    r = 1.0 - i / n if release is None else max(0.0, 1.0 - max(0, i - (n - int(release * RATE))) / (release * RATE))
    return a * r


def tone(freq_fn, dur, wave_fn=math.sin, attack=0.005, curve=1.0):
    n = int(dur * RATE)
    out = []
    phase = 0.0
    for i in range(n):
        f = freq_fn(i / n)
        phase += 2 * math.pi * f / RATE
        out.append(wave_fn(phase) * (env(i, n, attack) ** curve))
    return out


def square(p):
    return 1.0 if math.sin(p) >= 0 else -1.0


def tri(p):
    return 2 / math.pi * math.asin(math.sin(p))


def mix(*tracks):
    n = max(len(t) for t in tracks)
    return [sum(t[i] for t in tracks if i < len(t)) for i in range(n)]


def delay(samples, offset_s):
    return [0.0] * int(offset_s * RATE) + samples


def note(midi):
    return 440.0 * 2 ** ((midi - 69) / 12)


random.seed(7)

# UI / build
write("click", tone(lambda t: 1800, 0.035, tri, curve=3))
write("place", mix(tone(lambda t: 660 - 200 * t, 0.12, tri, curve=2), [0.4 * x for x in tone(lambda t: 1320, 0.06, math.sin, curve=3)]))

# Run start: rising sweep
write("run", tone(lambda t: 220 + 660 * t * t, 0.35, tri, curve=1.2))

# Gravity flip: whoosh (filtered noise with sweeping pitch)
def whoosh(dur=0.32):
    n = int(dur * RATE)
    out, lp = [], 0.0
    for i in range(n):
        t = i / n
        k = 0.02 + 0.25 * math.sin(math.pi * t)
        lp += k * (random.uniform(-1, 1) - lp)
        out.append(lp * math.sin(math.pi * t))
    return out
write("flip", mix(whoosh(), [0.5 * x for x in tone(lambda t: 300 + 500 * t, 0.32, math.sin, curve=2)]))

# Phase: warbling chorus
write("phase", tone(lambda t: 520 + 120 * math.sin(t * 40), 0.4, lambda p: math.sin(p) + 0.4 * math.sin(2.01 * p), curve=1.5))

# Portal: zap down then up
write("portal", mix(tone(lambda t: 1400 * (1 - t) + 120, 0.18, square, curve=2),
                    delay(tone(lambda t: 200 + 1200 * t, 0.2, tri, curve=2), 0.12)), peak=0.55)

# Shrink: fast downward chirp with sparkle
write("shrink", mix(tone(lambda t: 1200 - 900 * t, 0.25, tri, curve=1.5), [0.3 * x for x in tone(lambda t: 2400, 0.25, math.sin, curve=4)]))

# Echo: two pings
ping = tone(lambda t: 880, 0.25, math.sin, curve=3)
write("echo", mix(ping, [0.6 * x for x in delay(tone(lambda t: 1320, 0.25, math.sin, curve=3), 0.11)]))

# Win: major arpeggio
arp = [note(m) for m in (72, 76, 79, 84)]
write("win", mix(*[delay(tone(lambda t, f=f: f, 0.45, tri, curve=2), i * 0.09) for i, f in enumerate(arp)]))

# Fail: descending buzz
write("fail", tone(lambda t: 300 - 180 * t, 0.5, square, curve=1.3), peak=0.5)

# Music: a slow, looping "blueprint" arpeggio pad (Am - F - C - G), 4 bars of 4 beats at 84 bpm, x2 = ~22.9 s.
def music():
    bpm = 84
    beat = 60.0 / bpm
    chords = [(57, 60, 64), (53, 57, 60), (48, 52, 55), (55, 59, 62)]
    total = int(len(chords) * 4 * beat * 2 * RATE)
    out = [0.0] * total
    def add(samples, start):
        for i, s in enumerate(samples):
            j = start + i
            if j < total:
                out[j] += s
    t0 = 0
    for rep in range(2):
        for c in chords:
            bar = int(4 * beat * RATE)
            # pad: soft triangle chord over the whole bar
            for m in c:
                pad = tone(lambda t, f=note(m - 12): f, 4 * beat, tri, attack=0.6, curve=1.0)
                add([0.12 * x for x in pad], t0)
            # arpeggio: 8 eighth notes walking up the chord
            seq = [c[0], c[1], c[2], c[1] + 12, c[2], c[1], c[0] + 12, c[2]]
            for k, m in enumerate(seq):
                pl = tone(lambda t, f=note(m + 12): f, beat * 0.9, math.sin, attack=0.01, curve=3)
                add([0.18 * x for x in pl], t0 + int(k * beat / 2 * RATE))
            # soft kick-ish thump on beats 1 and 3
            for b in (0, 2):
                th = tone(lambda t: 90 - 50 * t, 0.18, math.sin, curve=4)
                add([0.25 * x for x in th], t0 + int(b * beat * RATE))
            t0 += bar
    return out
write("music", music(), peak=0.6)
