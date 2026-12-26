"""Turns the characters on banners, arches and stages into meshes.

Reads the outlines of the interface font (Content/Fonts/ResourceHanRoundedCN-Bold.ttf, SIL Open Font License), flattens the
curves, cuts every character into triangles and writes Source/TideIsland/IslandLetters.inl. Kit::Lettering draws from there.
Add characters to WORDS and run the script again. Needs Pillow only for the check against the real font.
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FONT = ROOT / 'Content' / 'Fonts' / 'ResourceHanRoundedCN-Bold.ttf'
OUT = ROOT / 'Source' / 'TideIsland' / 'IslandLetters.inl'
WORDS = ('美食周独木舟鲸跨'
         '音乐节海鲜啤酒五一快乐冲浪赛环岛跑国庆双十二新年快潮汐很想你我在欢迎来到起点终补给站入出口厕所烤串奶茶扎鱿鱼炒饭冰粉凉周边'
         '快递得分裁判停车场排队仓发货倒计时元旦今天明晚演出人山海老板第名上船问路喝水满了取件还有接医挑战米公里包装打今晚零点'
         'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:!+-×')
EPS = 5.0          # how far a chord may stray from its curve, in thousandths of the character


class Font:
    def __init__(self, path):
        self.d = path.read_bytes()
        n = struct.unpack('>H', self.d[4:6])[0]
        self.t = {}
        for i in range(n):
            tag, _, off, length = struct.unpack('>4sIII', self.d[12 + i * 16:28 + i * 16])
            self.t[tag.decode()] = (off, length)
        head = self.t['head'][0]
        self.em = struct.unpack('>H', self.d[head + 18:head + 20])[0]
        self.long = struct.unpack('>h', self.d[head + 50:head + 52])[0]
        self.hm = struct.unpack('>H', self.d[self.t['hhea'][0] + 34:self.t['hhea'][0] + 36])[0]
        self.cmap = self.read_cmap()

    def u16(self, o): return struct.unpack('>H', self.d[o:o + 2])[0]
    def i16(self, o): return struct.unpack('>h', self.d[o:o + 2])[0]
    def u32(self, o): return struct.unpack('>I', self.d[o:o + 4])[0]

    def read_cmap(self):
        base = self.t['cmap'][0]
        out = {}
        for i in range(self.u16(base + 2)):
            sub = base + self.u32(base + 4 + i * 8 + 4)
            kind = self.u16(sub)
            if kind == 12:
                for g in range(self.u32(sub + 12)):
                    a, b, s = struct.unpack('>III', self.d[sub + 16 + g * 12:sub + 28 + g * 12])
                    for c in range(a, b + 1):
                        out[c] = s + c - a
        if not out:
            raise SystemExit('no format 12 character map')
        return out

    def advance(self, g):
        o = self.t['hmtx'][0]
        return self.u16(o + min(g, self.hm - 1) * 4)

    def contours(self, g):
        loca, glyf = self.t['loca'][0], self.t['glyf'][0]
        a, b = (self.u32(loca + g * 4), self.u32(loca + g * 4 + 4)) if self.long else (self.u16(loca + g * 2) * 2, self.u16(loca + g * 2 + 2) * 2)
        if a == b:
            return []
        o = glyf + a
        n = self.i16(o)
        p = o + 10
        if n < 0:
            out = []
            while True:
                flags, sub = self.u16(p), self.u16(p + 2)
                p += 4
                if flags & 1:
                    dx, dy = self.i16(p), self.i16(p + 2); p += 4
                else:
                    dx, dy = struct.unpack('>bb', self.d[p:p + 2]); p += 2
                m = [1., 0., 0., 1.]
                if flags & 8:
                    m[0] = m[3] = self.i16(p) / 16384.; p += 2
                elif flags & 0x40:
                    m[0], m[3] = self.i16(p) / 16384., self.i16(p + 2) / 16384.; p += 4
                elif flags & 0x80:
                    m = [self.i16(p + k * 2) / 16384. for k in range(4)]; p += 8
                for c in self.contours(sub):
                    out.append([(x * m[0] + y * m[2] + dx, x * m[1] + y * m[3] + dy, on) for x, y, on in c])
                if not flags & 0x20:
                    return out
        ends = [self.u16(p + i * 2) for i in range(n)]
        p += n * 2
        p += 2 + self.u16(p)
        count = ends[-1] + 1
        flags = []
        while len(flags) < count:
            f = self.d[p]; p += 1
            flags.append(f)
            if f & 8:
                flags += [f] * self.d[p]; p += 1
        axes = []
        for short, same in ((2, 16), (4, 32)):
            v, row = 0, []
            for f in flags:
                if f & short:
                    v += self.d[p] if f & same else -self.d[p]; p += 1
                elif not f & same:
                    v += self.i16(p); p += 2
                row.append(v)
            axes.append(row)
        out, start = [], 0
        for e in ends:
            out.append([(axes[0][i], axes[1][i], flags[i] & 1) for i in range(start, e + 1)])
            start = e + 1
        return out


def flatten(c, eps):
    """One closed contour of on and off points as a polygon."""
    pts = []
    for i, (x, y, on) in enumerate(c):          # put the implied points in
        px, py, pon = c[i - 1]
        if not on and not pon:
            pts.append(((x + px) / 2, (y + py) / 2, 1))
        pts.append((x, y, on))
    while not pts[0][2]:
        pts = pts[1:] + pts[:1]
    out = [pts[0][:2]]
    i = 1
    pts.append(pts[0])
    while i < len(pts):
        x, y, on = pts[i]
        if on:
            out.append((x, y)); i += 1
            continue
        (ax, ay), (bx, by) = out[-1], pts[i + 1][:2]
        bend = ((ax - 2 * x + bx) ** 2 + (ay - 2 * y + by) ** 2) ** .5
        n = max(1, int((bend / (4 * eps)) ** .5 + .999))
        for k in range(1, n + 1):
            t = k / n
            out.append(((1 - t) ** 2 * ax + 2 * t * (1 - t) * x + t * t * bx, (1 - t) ** 2 * ay + 2 * t * (1 - t) * y + t * t * by))
        i += 2
    out.pop()
    # Points that say nothing.
    again = True
    while again and len(out) > 4:
        again = False
        for i in range(len(out)):
            (ax, ay), (x, y), (bx, by) = out[i - 1], out[i], out[(i + 1) % len(out)]
            w = ((bx - ax) ** 2 + (by - ay) ** 2) ** .5
            if w < 1e-6 or abs((bx - ax) * (y - ay) - (by - ay) * (x - ax)) / w < eps * .35:
                out.pop(i); again = True
                break
    return out


def area(p): return sum(p[i - 1][0] * p[i][1] - p[i][0] * p[i - 1][1] for i in range(len(p))) / 2


def inside(q, p):
    hit = False
    for i in range(len(p)):
        (ax, ay), (bx, by) = p[i - 1], p[i]
        if (ay > q[1]) != (by > q[1]) and q[0] < (bx - ax) * (q[1] - ay) / (by - ay) + ax:
            hit = not hit
    return hit


def cross(a, b, c): return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def bridge(outer, holes, P):
    """Cuts holes open so that one loop of indices is left. Every hole takes the shortest cut that crosses nothing."""
    loop, rest = list(outer), [list(h) for h in holes]
    while rest:
        edges = [(P[loop[i - 1]], P[loop[i]]) for i in range(len(loop))] + [(P[o[i - 1]], P[o[i]]) for o in rest for i in range(len(o))]

        def free(p, h):
            for q, r in edges:
                if q not in (p, h) and abs(cross(p, h, q)) < 1e-9 and (q[0] - p[0]) * (q[0] - h[0]) + (q[1] - p[1]) * (q[1] - h[1]) < 0:
                    return False                 # runs through another corner
                if p == q or p == r or h == q or h == r:
                    continue
                if (cross(p, h, q) > 0) != (cross(p, h, r) > 0) and (cross(q, r, p) > 0) != (cross(q, r, h) > 0):
                    return False
            return True

        def leaves(row, i, to):                 # does the cut start into the face at this corner?
            a, p, b = P[row[i - 1]], P[row[i]], P[row[(i + 1) % len(row)]]
            one, two = cross(a, p, to) > 0, cross(p, b, to) > 0
            return one and two if cross(a, p, b) > 0 else one or two
        pairs = sorted(((P[v][0] - P[w][0]) ** 2 + (P[v][1] - P[w][1]) ** 2, i, k, j) for j, hole in enumerate(rest) for k, w in enumerate(hole) for i, v in enumerate(loop))
        for _, i, k, j in pairs:
            hole = rest[j]
            p, h = P[loop[i]], P[hole[k]]
            if p != h and leaves(loop, i, h) and leaves(hole, k, p) and free(p, h):
                break
        else:
            raise ValueError('no bridge')
        rest.pop(j)
        loop = loop[:i + 1] + hole[k:] + hole[:k + 1] + loop[i:]
    return loop


def ears(loop, P):
    out, loop = [], list(loop)
    while len(loop) > 3:
        best, at, n = -1, None, len(loop)
        for strict in (False, True):             # the second round lets a corner touch the triangle, never lie inside it
            for i in range(n):
                a, b, c = P[loop[i - 1]], P[loop[i]], P[loop[(i + 1) % n]]
                size = cross(a, b, c)
                if size <= 1e-9:
                    continue
                low = 1e-9 if strict else -1e-9
                if any(P[j] not in (a, b, c) and cross(a, b, P[j]) > low and cross(b, c, P[j]) > low and cross(c, a, P[j]) > low for j in loop):
                    continue
                # Round triangles first: slivers shade badly.
                longest = max((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2, (b[0] - c[0]) ** 2 + (b[1] - c[1]) ** 2, (a[0] - c[0]) ** 2 + (a[1] - c[1]) ** 2)
                if size / longest > best:
                    best, at = size / longest, i
            if at is not None:
                break
        if at is None:                           # what is left has no area: there and back again
            i = min(range(n), key=lambda i: abs(cross(P[loop[i - 1]], P[loop[i]], P[loop[(i + 1) % n]])))
            if abs(cross(P[loop[i - 1]], P[loop[i]], P[loop[(i + 1) % n]])) > 1e-6:
                raise ValueError('stuck')
            loop.pop(i)
            continue
        out.append((loop[at - 1], loop[at], loop[(at + 1) % n]))
        loop.pop(at)
    if cross(*(P[i] for i in loop)) > 1e-9:
        out.append(tuple(loop))
    return out


def shape(font, ch):
    for eps in (EPS, EPS * .6, EPS * .3, 1.):
        try:
            return cut(font, ch, eps)
        except ValueError:
            pass                                 # a coarse outline may cross itself, a finer one does not
    raise SystemExit(f'cannot cut {ch}')


def cut(font, ch, eps):
    g = font.cmap[ord(ch)]
    k = 1000. / font.em
    polys = [flatten([(x * k, y * k, on) for x, y, on in c], eps) for c in font.contours(g)]
    polys = [[(round(x), round(y)) for x, y in p] for p in polys]
    polys = [[p for i, p in enumerate(q) if p != q[i - 1]] for q in polys]
    polys = [p for p in polys if len(p) > 2 and abs(area(p)) > 30]
    # Clockwise is ink, the other way round is a hole. Strokes of one character may overlap, each is cut on its own.
    P, ink, holes = [], [], []
    for p in polys:
        (ink if area(p) < 0 else holes).append((list(range(len(P), len(P) + len(p))), p))
        P += p
    faces, homes = [], {}
    for l, p in holes:
        around = [i for i, (_, q) in enumerate(ink) if sum(inside(c, q) for c in p) * 2 > len(p)]
        if around:
            homes.setdefault(min(around, key=lambda i: abs(area(ink[i][1]))), []).append(l)
    for i, (l, p) in enumerate(ink):
        faces += ears(bridge(l[::-1], [h[::-1] for h in homes.get(i, [])], P), P)
    return P, [l[::-1] for l, _ in ink] + [l[::-1] for l, _ in holes], faces, font.advance(g) * k


def check(ch, P, faces):
    """Share of the character that the triangles get right, compared with the font itself."""
    from PIL import Image, ImageDraw, ImageFont, ImageChops
    n = 256
    real = Image.new('L', (n, n), 0)
    f = ImageFont.truetype(str(FONT), 200, layout_engine=ImageFont.Layout.BASIC)
    ImageDraw.Draw(real).text((28, 200), ch, font=f, fill=255, anchor='ls')
    mine = Image.new('L', (n, n), 0)
    pen = ImageDraw.Draw(mine)
    for t in faces:
        pen.polygon([(28 + P[i][0] * .2, 200 - P[i][1] * .2) for i in t], fill=255)
    a, b = real.point(lambda v: 255 * (v > 127)), mine.point(lambda v: 255 * (v > 127))
    both = ImageChops.multiply(a, b).histogram()[255]
    any_ = ImageChops.lighter(a, b).histogram()[255]
    return both / max(1, any_)


def main():
    font = Font(FONT)
    chars = sorted(set(WORDS))
    rows, points, tris = [], 0, 0
    worst = []
    for ch in chars:
        P, loops, faces, wide = shape(font, ch)
        points += len(P); tris += len(faces)
        try:
            worst.append((check(ch, P, faces), ch))
        except ImportError:
            pass
        ring = ';'.join(' '.join(f'{P[i][0]},{P[i][1]}' for i in l) for l in loops)
        at = {old: new for new, old in enumerate(i for l in loops for i in l)}   # the points are numbered the way they are written
        rows.append(f'{{{ord(ch)},{round(wide)},"{ring}","{" ".join(f"{at[a]},{at[b]},{at[c]}" for a, b, c in faces)}"}}, // {ch}')
    OUT.write_text('// Written by Scripts/Letters.py from Resource Han Rounded CN Bold (SIL OFL). Code, width, outlines, triangles; 1000 units to the em.\n' + '\n'.join(rows) + '\n', encoding='utf-8-sig', newline='\n')
    worst.sort()
    print(f'{len(chars)} characters, {points} points, {tris} triangles, {OUT.stat().st_size // 1024} KB. Worst match: ' + ' '.join(f'{c} {v:.3f}' for v, c in worst[:6]))


if __name__ == '__main__':
    main()
