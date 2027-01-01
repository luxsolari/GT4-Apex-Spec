#!/usr/bin/env python3
"""Draws the shops' tires (the pictures beside this file): python draw.py [folder] [name...]. Needs numpy.

Line art in the manner of the disc's own drawings: one flat gray, thin lines, outlined grooves, a heavy contour. The tire is a
turned body seen without perspective, and every groove is laid on it by its place across the tread and round it, so that it keeps
that place all the way. The sidewall's two ellipses are kWallOuter and kWallRim in src/gt4r/race/tire_pictures.cpp, which sets the
letters and the stripe there: change them together.
"""
import math, pathlib, struct, sys, zlib
import numpy as np

W, H, SUPER = 312, 450, 4
GRAY, INK = 204, 8
LINE, CONTOUR = 1.7, 4.0  # dots wide
CENTER, UP, RIGHT = np.array([225.5, 251.5]), np.array([65.2, -170.9]), np.array([42.9, 16.4])  # the outer wall's ellipse
RIM = np.array([228.6, 252.7]), np.array([54.8, -142.0]), np.array([35.8, 13.8])
WALL = np.hypot(*UP)
SEEN = np.hypot(*RIGHT) / WALL  # how much of the wheel's side is turned to us
AXIS = math.sqrt(1 - SEEN * SEEN)
UP, RIGHT = UP / WALL, RIGHT / np.hypot(*RIGHT)
HALF = 77.0  # half the tire's width, in dots
CROWN = 217.0  # its radius at the middle of the tread
EDGE = 0.86  # where the tread ends, in half widths


def radius(q):
    q = np.abs(q)
    return CROWN - 4 * q * q - (CROWN - 4 - WALL) * np.clip((q - 0.66) / 0.34, 0, 1) ** 2.4


def place(q, turn, lift=0.0):
    """Where a point of the tire is in the picture, and whether its surface faces us. q: across, -1 the far side to 1 the near
    one; turn: degrees round from the top, 90 towards us."""
    q, turn = np.broadcast_arrays(np.asarray(q, float), np.radians(np.asarray(turn, float)))
    r = radius(q) + lift
    slope = (radius(q + 1e-4) - radius(q - 1e-4)) / (2e-4 * HALF)
    along = (q - 1) * HALF * AXIS - r * np.sin(turn) * SEEN
    p = CENTER + np.multiply.outer(r * np.cos(turn), UP) + np.multiply.outer(along, RIGHT)
    return p, np.sin(turn) * AXIS - slope * SEEN > 0


class Sheet:
    def __init__(self):
        self.v = np.full((H * SUPER, W * SUPER), float(GRAY), np.float32)

    def box(self, p, r):
        lo, hi = np.floor(p.min(0) - r - 1).astype(int), np.ceil(p.max(0) + r + 1).astype(int)
        x0, y0 = max(lo[0], 0), max(lo[1], 0)
        x1, y1 = min(hi[0], W * SUPER), min(hi[1], H * SUPER)
        if x0 >= x1 or y0 >= y1: return None
        return (slice(y0, y1), slice(x0, x1)), np.arange(x0, x1)[None, :] + 0.5, np.arange(y0, y1)[:, None] + 0.5

    def stroke(self, p, wide=LINE, color=INK, closed=False):
        p = np.asarray(p) * SUPER
        if closed: p = np.vstack([p, p[:1]])
        r = wide * SUPER / 2
        for a, b in zip(p[:-1], p[1:]):
            at = self.box(np.stack([a, b]), r)
            if not at: continue
            s, x, y = at
            d = b - a
            t = np.clip(((x - a[0]) * d[0] + (y - a[1]) * d[1]) / max(d @ d, 1e-9), 0, 1)
            self.v[s][(x - a[0] - t * d[0]) ** 2 + (y - a[1] - t * d[1]) ** 2 < r * r] = color

    def inside(self, p):
        p = np.asarray(p) * SUPER
        at = self.box(p, 0)
        if not at: return None
        s, x, y = at
        odd = np.zeros((y.shape[0], x.shape[1]), bool)
        for a, b in zip(p, np.roll(p, -1, 0)):
            if a[1] == b[1]: continue
            rows = (a[1] > y) != (b[1] > y)
            odd ^= rows & (x < a[0] + (y - a[1]) / (b[1] - a[1]) * (b[0] - a[0]))
        return s, odd

    def fill(self, p, color=GRAY):
        at = self.inside(p)
        if at: self.v[at[0]][at[1]] = color


def runs(seen):
    i = np.flatnonzero(np.diff(np.r_[0, seen.astype(int), 0]))
    return [slice(a, b) for a, b in zip(i[::2], i[1::2]) if b - a > 1]


DOT = math.degrees(1 / CROWN)  # a dot round the tread, in degrees


class Tread:
    """Grooves are lists of (q, turn) with a width in dots; those that meet run into each other."""

    def __init__(self, sheet):
        self.sheet, self.shapes = sheet, []

    @staticmethod
    def fine(path, steps=14):
        path = np.asarray(path, float)
        t = np.linspace(0, len(path) - 1, (len(path) - 1) * steps + 1)
        return np.stack([np.interp(t, np.arange(len(path)), path[:, k]) for k in (0, 1)], 1)

    def line(self, path, wide=LINE, steps=14):
        f = self.fine(path, steps)
        p, seen = place(f[:, 0], f[:, 1])
        for r in runs(seen): self.sheet.stroke(p[r], wide)

    def groove(self, path, wide, steps=14):
        """wide: a number, or one for each of the path's points."""
        f = self.fine(path, steps)
        w = np.interp(np.linspace(0, 1, len(f)), np.linspace(0, 1, np.size(wide)), np.atleast_1d(wide)) / 2
        d = np.gradient(f / [1 / HALF, DOT], axis=0)
        n = np.stack([-d[:, 1], d[:, 0]], 1) / np.maximum(np.hypot(*d.T), 1e-9)[:, None] * w[:, None] * [1 / HALF, DOT]
        (a, sa), (b, sb) = (place(*(f + s * n).T) for s in (1, -1))
        for r in runs(sa & sb): self.shapes.append(np.vstack([a[r], b[r][::-1]]))

    def round(self, q, wide):
        self.groove([(q, -20), (q, 200)], wide, 150)

    def cut(self):
        for s in self.shapes: self.sheet.stroke(s, 2 * LINE, closed=True)
        for s in self.shapes: self.sheet.fill(s)
        self.shapes = []


def every(count, shift=0.0):
    """Turns of `count` cuts round the whole tire, as far as any is seen."""
    step = 360 / count
    return [(k + shift) * step for k in range(int(-30 / step) - 1, int(210 / step) + 2)]


def economy(t):
    for q in (-0.48, -0.16, 0.16, 0.48): t.round(q, 3.6)
    t.cut()
    for a in every(132):
        for k, (q0, q1) in enumerate(((-0.45, -0.19), (-0.13, 0.13), (0.19, 0.45))): t.line([(q0, a + k * 0.9), (q1, a + k * 0.9)], 1.4, 4)
    for a in every(66):
        t.line([(-1, a), (-0.51, a)], 1.9)
        t.line([(0.51, a + 1.3), (EDGE, a + 1.3)], 1.9)


def comfort(t):
    for q in (-0.42, 0, 0.42): t.round(q, 4)
    for a in every(60):
        t.groove([(-1, a + 3.5), (-0.52, a)], 2.2)
        t.groove([(0.52, a + 3), (EDGE, a + 6.5)], 2.2)
    t.cut()
    for a in every(90):
        t.line([(-0.31, a - 0.9), (-0.11, a - 2.6)], 2.2, 4)
        t.line([(0.11, a - 0.6), (0.31, a + 1.1)], 2.2, 4)


def road(t):
    for q in (-0.54, -0.17, 0.17, 0.54): t.round(q, 4)
    t.cut()
    for a in every(60):
        t.line([(-0.5, a + 2.6), (-0.21, a - 2.6)])
        t.line([(0.21, a + 0.4), (0.5, a + 5.6)])
        for s in (-1, 1):
            q = np.linspace(0.58, 1 if s < 0 else EDGE, 7)
            t.line(np.stack([s * q, a + (0.6 if s < 0 else 3.6) + 9 * (q - 0.58) ** 1.7 * 2.2], 1), steps=4)
    for a in every(120):
        t.line([(-0.13, a - 0.6), (-0.05, a - 1.5)], 1.5, 3)
        t.line([(0.05, a), (0.13, a + 0.9)], 1.5, 3)


def sports_hard(t):
    for q in (-0.38, 0.38): t.round(q, 4.4)
    for a in every(36):
        t.groove([(-0.38, a - 4), (0, a + 3.4), (0.38, a - 4)], 2.6)
    for k, a in enumerate(every(72)):
        for s in (-1, 1):
            if k % 2: t.groove([(s * 0.5, a - 2.6), (s * 0.68, a - 6.2)], 2.6)
            else: t.groove([(s * 0.38, a), (s * (1 if s < 0 else EDGE), a - 11 * ((1 if s < 0 else EDGE) - 0.38) / 0.48)], 2.6)
    t.cut()


def sports_medium(t):
    t.round(0, 5.4)
    for k, a in enumerate(every(60)):
        for s in (-1, 1):
            far = (1.0 if s < 0 else EDGE) if k % 2 else 0.6
            u = np.linspace(0, 1, 9)
            q = 0.09 + (far - 0.09) * u
            t.groove(np.stack([s * q, a + (0 if s < 0 else 3) - 15 * (q - 0.09) ** 0.62], 1), np.sin(np.pi * np.clip(0.1 + 0.9 * u, 0, 1)) ** 0.7 * 3.6 + 0.3, 5)
    t.cut()


def sports_soft(t):
    for q in (-0.42, 0.42): t.round(q, 4.4)
    for k, a in enumerate(every(40)):
        for s in (-1, 1):
            b = a + (0 if s < 0 else 4.5)
            if k % 2: t.groove([(s * 0.58, b - 1.2), (s * 0.7, b - 4)], 2.8)
            else: t.groove([(s * 0.42, b + 2.6), (s * (0.97 if s < 0 else 0.84), b + 2.6 - 10.5 * ((0.97 if s < 0 else 0.84) - 0.42) / 0.42)], 2.8)
    t.cut()


def ring(t, q, a, r):
    u = np.linspace(0, 2 * math.pi, 17)
    p, seen = place(q + r * np.cos(u) / HALF, a + r * np.sin(u) * DOT)
    if seen.all(): t.sheet.stroke(p)


def racing(t):
    for k, a in enumerate(every(24)): ring(t, (-0.55, 0.45, -0.05)[k % 3], a, 3.6)


def dirt(t):
    blocks = [(q, a + (0 if k % 2 else 360 / 40)) for a in every(20) for k, q in enumerate((-0.64, -0.04, 0.56))]
    low = -11.0
    for q, a in sorted(blocks, key=lambda b: math.sin(math.radians(b[1])) * AXIS + b[0] * 0.09):
        if not place(q, a)[1]: continue
        wq, wa = 0.22, 5.4
        ring_ = np.array([(q - wq, a - wa), (q + wq, a - wa), (q + wq, a + wa), (q - wq, a + wa)])
        top, foot = place(*ring_.T)[0], place(*(ring_ + [[-0.03, -0.7], [0.03, -0.7], [0.03, 0.7], [-0.03, 0.7]]).T, low)[0]
        middle = top.mean(0)
        sides = []
        for i in range(4):
            j = (i + 1) % 4
            e = top[j] - top[i]
            n = np.array([e[1], -e[0]])
            out = n if n @ (top[i] - middle) > 0 else -n
            if out @ (foot[i] + foot[j] - top[i] - top[j]) > 0: sides.append(np.stack([top[i], top[j], foot[j], foot[i]]))
        for s in sides + [top]:
            t.sheet.fill(s)
        for s in sides + [top]: t.sheet.stroke(s, closed=True)


def snow(t):
    for a in every(54):
        for k, q in enumerate((-0.79, -0.42, -0.06, 0.3, 0.66)):
            b = a + (k % 2) * 360 / 108
            wq, wa = 0.15, 2.75
            t.line([(q - wq, b - wa), (q + wq, b - wa), (q + wq, b + wa), (q - wq, b + wa), (q - wq, b - wa)], 1.5, 5)
            stud = k in (0, 4) and round(a / (360 / 54)) % 2
            for c in ((0.9,) if stud else (-1.0, 1.0)):
                u = np.linspace(-0.11, 0.11, 9)
                t.line(np.stack([q + u, b + c + np.where(np.arange(9) % 2, 0.42, -0.42)], 1), 1.2, 1)
            if stud: ring(t, q, b - 1.2, 2.2)


TREADS = dict(economy=economy, comfort=comfort, road=road, sports_hard=sports_hard, sports_medium=sports_medium,
              sports_soft=sports_soft, racing=racing, dirt=dirt, snow=snow)


def hull(p):
    p = sorted(map(tuple, p))
    def half(p):
        h = []
        for c in p:
            while len(h) > 1 and (h[-1][0] - h[-2][0]) * (c[1] - h[-2][1]) <= (h[-1][1] - h[-2][1]) * (c[0] - h[-2][0]): h.pop()
            h.append(c)
        return h[:-1]
    return np.array(half(p) + half(p[::-1]))


def ellipse(center, up, right, size=1.0):
    u = np.linspace(0, 2 * math.pi, 241)[:-1]
    return center + size * (np.outer(np.cos(u), up) + np.outer(np.sin(u), right))


def draw(name):
    s = Sheet()
    TREADS[name](Tread(s))
    wall, rim = ellipse(CENTER, UP * WALL, RIGHT * WALL * SEEN), ellipse(*RIM)
    turn = np.linspace(-20, 380, 401)
    shoulder, _ = place(EDGE, turn)
    s.fill(shoulder[:360])  # (nothing of the tread past its edge)
    s.stroke(shoulder[:360], closed=True)
    s.stroke(wall, closed=True)
    s.stroke(rim, closed=True)
    lip = ellipse(*RIM, 0.945)
    s.stroke(lip, closed=True)
    deep = lip - RIGHT * 5 * AXIS  # the lip's far edge, seen through the wheel
    at = s.inside(lip)
    keep = s.v.copy()
    s.stroke(deep, closed=True)
    hole = np.zeros(s.v.shape, bool)
    hole[at[0]][at[1]] = True
    s.v = np.where(hole, s.v, keep)
    q, a = np.meshgrid(np.linspace(-1, 1, 81), np.linspace(0, 360, 361))
    outline = hull(place(q.ravel(), a.ravel())[0])
    body = np.zeros(s.v.shape, bool)
    at = s.inside(outline)
    body[at[0]][at[1]] = True
    s.stroke(outline, CONTOUR, closed=True)
    edge = Sheet()
    edge.v[:] = 0
    edge.stroke(outline, CONTOUR, 1, closed=True)
    body |= edge.v > 0
    small = lambda v: v.reshape(H, SUPER, W, SUPER).mean((1, 3))
    alpha = small(body.astype(float))
    gray = small(s.v * body) / np.maximum(alpha, 1e-6)
    return np.stack([gray, alpha * 255], -1).round().astype(np.uint8), outline


def png(path, v):
    raw = np.hstack([np.zeros((H, 1), np.uint8), v.reshape(H, -1)]).tobytes()
    chunk = lambda n, d: struct.pack(">I", len(d)) + n + d + struct.pack(">I", zlib.crc32(n + d))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 4, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


if __name__ == "__main__":
    to = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(__file__).parent
    for name in sys.argv[2:] or TREADS:
        v, outline = draw(name)
        png(to / f"{name}.png", v)
        print(name, "outline", outline.min(0).round(1), outline.max(0).round(1))
