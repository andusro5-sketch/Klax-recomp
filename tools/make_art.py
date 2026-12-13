#!/usr/bin/env python3
"""Draws the port's own artwork: icons, banners and RecompLauncher store art.

Everything here is original pixel art made from code, in the C64 palette: a starry night over a chequered floor,
a conveyor belt running in from the horizon with coloured tiles riding down it, and the port's emblem (a paddle
holding a stack of three tiles), with the title set in the port's own 5x7 font. No graphics from the game (or its box)
are used.
Output: art/, art/store/, and src/frontend/icon_data.h (the window icon).
"""
import math, os, random, re
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
OUT = os.path.join(ROOT, 'art'); STORE = os.path.join(OUT, 'store')
PAL = [0x000000, 0xFFFFFF, 0x883932, 0x67B6BD, 0x8B3F96, 0x55A049, 0x40318D, 0xBFCE72,
       0x8B5429, 0x574200, 0xB86962, 0x505050, 0x787878, 0x94E089, 0x7869C4, 0x9F9F9F]
BLACK, WHITE, RED, CYAN, PURPLE, GREEN, BLUE, YELLOW, ORANGE, BROWN, PINK, DGREY, GREY, LGREEN, LBLUE, LGREY = range(16)
def C(i, a=255): v = PAL[i]; return (v >> 16, (v >> 8) & 255, v & 255, a)
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]

# ---- the port's 5x7 font (src/hud/font.c) ----
FONT = {}
for m in re.finditer(r"\{'(\\'|.)',\s*\{([^}]*)\}\}", open(os.path.join(ROOT, 'src', 'hud', 'font.c')).read()):
    FONT[m.group(1).replace("\\'", "'")] = re.findall(r'"([.#]{5})"', m.group(2))

class Canvas:
    """a small low-resolution picture; every drawing call works in its pixels, scaled up at the end"""
    def __init__(s, w, h, bg=None):
        s.w, s.h = w, h; s.im = Image.new('RGBA', (w, h), C(bg) if bg is not None else (0, 0, 0, 0)); s.px = s.im.load()
    def put(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h: s.px[int(x), int(y)] = C(c) if isinstance(c, int) else c
    def rect(s, x0, y0, x1, y1, c):
        for y in range(int(y0), int(y1)):
            for x in range(int(x0), int(x1)): s.put(x, y, c)
    def disc(s, cx, cy, r, c, dither=None):
        for y in range(int(cy - r - 1), int(cy + r + 2)):
            for x in range(int(cx - r - 1), int(cx + r + 2)):
                if (x + .5 - cx) ** 2 + (y + .5 - cy) ** 2 <= r * r:
                    if dither is None or BAYER[y & 3][x & 3] < dither: s.put(x, y, c)
    def ellipse(s, cx, cy, rx, ry, c):
        for y in range(int(cy - ry - 1), int(cy + ry + 2)):
            for x in range(int(cx - rx - 1), int(cx + rx + 2)):
                if ((x + .5 - cx) / rx) ** 2 + ((y + .5 - cy) / ry) ** 2 <= 1: s.put(x, y, c)
    def up(s, k): return s.im.resize((s.w * k, s.h * k), Image.NEAREST)

def mix(cv, x, y, a, b, t):
    """dithered blend of palette colours a..b, t in 0..1"""
    cv.put(x, y, b if BAYER[y & 3][x & 3] < t * 16 else a)

def text(cv, x, y, s, fill_rows, sc=1, outline=BLACK, shadow=BLUE, spacing=1):
    """title text: per-row colours (a gradient down each letter), black outline and a drop shadow"""
    cells = set(); cx = x
    for ch in s:
        rows = FONT.get(ch.upper(), ['.....'] * 7)
        for gy, row in enumerate(rows):
            for gx, b in enumerate(row):
                if b == '#':
                    for dy in range(sc):
                        for dx in range(sc): cells.add((cx + gx * sc + dx, y + gy * sc + dy, gy))
        cx += (5 + spacing) * sc
    pts = {(a, b) for a, b, _ in cells}
    if shadow is not None:
        for a, b in pts:
            for d in range(1, max(2, sc // 2) + 1): cv.put(a + d, b + d, shadow)
    if outline is not None:
        for a, b in pts:
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1): cv.put(a + dx, b + dy, outline)
    for a, b, gy in cells: cv.put(a, b, fill_rows[min(gy, len(fill_rows) - 1)])
def text_w(s, sc=1, spacing=1): return len(s) * (5 + spacing) * sc - spacing * sc
TITLE_ROWS = [WHITE, YELLOW, YELLOW, YELLOW, ORANGE, ORANGE, BROWN]
SUB_ROWS = [WHITE, LBLUE, LBLUE, LBLUE, LBLUE, BLUE, BLUE]
TILE_COLS = [(RED, PINK), (YELLOW, WHITE), (GREEN, LGREEN), (BLUE, LBLUE), (PURPLE, PINK), (ORANGE, YELLOW)]

# ---- pieces ----
def stars(cv, top, bottom, rnd, n):
    for _ in range(n):
        x, y = rnd.randrange(cv.w), rnd.randrange(int(top), int(bottom))
        c = rnd.choice([WHITE, LGREY, GREY, LBLUE])
        cv.put(x, y, c)
        if c == WHITE and rnd.random() < .25:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)): cv.put(x + dx, y + dy, GREY)

def floor(cv, horizon, cx, rnd):
    """a chequered floor in perspective: squares get bigger towards the viewer"""
    h = cv.h - horizon
    for y in range(int(horizon), cv.h):
        z = (y - horizon + 1) / h                     # 0 at the horizon .. 1 at the bottom
        depth = 1 / (z + .06)                         # distance into the picture
        row = int(depth * 3.0)
        for x in range(cv.w):
            u = (x - cx) * depth / cv.w * 6.0
            col = int(math.floor(u)) + row
            c = BLUE if col & 1 else PURPLE
            if z < .1: c = BLACK if BAYER[y & 3][x & 3] > z * 160 else c   # fade into the dark at the horizon
            cv.put(x, y, c)

def belt(cv, horizon, cx, top_w, bot_w, phase=0.0):
    """the conveyor belt: a trapezoid from the horizon to the bottom, with rungs crossing it"""
    h = cv.h - horizon
    for y in range(int(horizon), cv.h):
        z = (y - horizon) / h
        half = (top_w + (bot_w - top_w) * z) / 2
        depth = 1 / (z + .08)
        rung = (depth * 2.2 + phase) % 1 < .18
        for x in range(int(cx - half) - 1, int(cx + half) + 2):
            if x < cx - half or x > cx + half: c = BLACK                               # its dark edge
            elif abs(x - (cx - half)) < 1.2 or abs(x - (cx + half)) < 1.2: c = LGREY    # rails
            else: c = GREY if rung else DGREY
            cv.put(x, y, c)

def tile(cv, cx, cy, w, h, cols):
    """one tile seen from the front and a little above: a rounded slab with a light top and a dark front"""
    main, light = cols
    x0, x1 = int(cx - w / 2), int(cx + w / 2)
    top = max(1, int(h * .35))
    for y in range(int(cy - h / 2), int(cy + h / 2)):
        for x in range(x0, x1):
            ry = y - (cy - h / 2)
            corner = (x - x0 < 1 or x1 - 1 - x < 1) and (ry < 1 or ry > h - 2)
            if corner and w > 4: continue
            c = light if ry < top else main
            if ry >= h - max(1, h * .18): c = BLACK if h > 5 else main
            cv.put(x, y, c)
    if w > 8: cv.rect(x0 + 2, int(cy - h / 2) + 1, x0 + max(3, int(w * .3)), int(cy - h / 2) + 2, WHITE)   # a glint

def paddle(cv, cx, cy, w, h):
    """the catching paddle: a flat tray with a dark rim"""
    cv.rect(cx - w / 2 - 1, cy - 1, cx + w / 2 + 1, cy + h + 1, BLACK)
    cv.rect(cx - w / 2, cy, cx + w / 2, cy + h, LGREY)
    cv.rect(cx - w / 2, cy + h * .55, cx + w / 2, cy + h, GREY)
    cv.rect(cx - w / 2 + 1, cy, cx + w / 2 - 1, cy + max(1, h * .2), WHITE)

def _emblem(cv, cx, cy, s):
    """the port's emblem on a 32-unit grid of size s: a paddle holding a stack of three tiles"""
    for i, k in enumerate((0, 1, 3)):                         # red, yellow, blue from the bottom up
        tile(cv, cx, cy + (6 - i * 7) * s, 22 * s, 7 * s, TILE_COLS[k])
    paddle(cv, cx, cy + 10 * s, 28 * s, 4 * s)
def outlined(cv, draw, *args, **kw):
    layer = Canvas(cv.w, cv.h); draw(layer, *args, **kw)
    a = layer.im.split()[3]; from PIL import ImageFilter
    ring = a.filter(ImageFilter.MaxFilter(3))
    dark = Image.new('RGBA', layer.im.size, C(BLACK)); dark.putalpha(ring)
    cv.im.alpha_composite(dark); cv.im.alpha_composite(layer.im); cv.px = cv.im.load()
def emblem(cv, cx, cy, s): outlined(cv, _emblem, cx, cy, s)

# ---- whole pictures ----
def landscape(w, h, seed=11, title=None, sub=None, focus=0.68, items=True):
    rnd = random.Random(seed); cv = Canvas(w, h, BLACK)
    horizon = int(h * (0.55 if title else 0.42))
    stars(cv, 0, horizon - 2, rnd, w * h // 220)
    cx = w * focus
    floor(cv, horizon, cx, rnd)
    bw = min(w * .34, h * .62)
    belt(cv, horizon, cx, bw * .12, bw, phase=rnd.random())
    if items:   # tiles riding down the belt, bigger as they come nearer
        hb = h - horizon
        for z, k in ((.1, 4), (.26, 2), (.46, 5)):
            y = horizon + z * hb
            half = (bw * .12 + (bw - bw * .12) * z) / 2
            tile(cv, cx, y, half * 1.5, max(2, half * .45), TILE_COLS[k])
        es = max(.3, bw / 58)
        emblem(cv, cx, h - 14 * es, es)
    if title:
        sc = max(1, min(int(w * 0.45 / text_w(title, 1)), int(h * 0.32 / 7)))
        tx = int(w * 0.05); ty = int(h * 0.08)
        text(cv, tx, ty, title, TITLE_ROWS, sc)
        if sub:
            s2 = max(1, min(sc // 2, int(w * 0.6 / max(text_w(l, 1) for l in sub))))
            for i, line in enumerate(sub):
                text(cv, tx + sc // 2, ty + 9 * sc + i * 10 * s2, line, SUB_ROWS, s2, shadow=None)
    return cv

def _rounded(full, n, radius):
    cv = Canvas(n, n)
    mask = Image.new('L', (n, n), 0); ImageDraw.Draw(mask).rounded_rectangle([0, 0, n - 1, n - 1], radius=radius, fill=255)
    cv.im.paste(full.im, (0, 0), mask)
    return cv

def icon64():
    rnd = random.Random(5); full = Canvas(64, 64, BLACK)
    stars(full, 0, 22, rnd, 14)
    floor(full, 24, 32, rnd)
    emblem(full, 32, 30, 1.45)
    cv = _rounded(full, 64, 11)
    ImageDraw.Draw(cv.im).rounded_rectangle([0, 0, 63, 63], radius=11, outline=C(BLACK), width=1)
    return cv.im

def icon_small(n):
    """16-32 px: the emblem alone reads best"""
    rnd = random.Random(5); full = Canvas(32, 32, BLACK)
    floor(full, 12, 16, rnd)
    emblem(full, 16, 15, 0.8)
    return _rounded(full, 32, 6).im.resize((n, n), Image.NEAREST if 32 % n == 0 else Image.BOX)

def logo(k=5):
    t, sc = 'KLAX', 4
    w = text_w(t, sc) + 4 * sc; h = 7 * sc + 4 * sc
    cv = Canvas(w, h)
    text(cv, 2 * sc, sc, t, TITLE_ROWS, sc)
    return cv.up(k)

def main():
    os.makedirs(STORE, exist_ok=True)
    big = icon64()
    sizes = {n: (icon_small(n) if n <= 32 else big.resize((n, n), Image.NEAREST if n % 64 == 0 else Image.BOX)) for n in (16, 24, 32, 48)}
    for n in (64, 128, 256, 512): sizes[n] = big.resize((n, n), Image.NEAREST)
    for n, im in sizes.items():
        if n <= 256: im.save(os.path.join(OUT, f'icon_{n}.png'))
    sizes[256].save(os.path.join(OUT, 'klax.ico'), sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)],
                    append_images=[sizes[n] for n in (16, 24, 32, 48, 64, 128)])
    sizes[512].save(os.path.join(STORE, 'icon_512.png'))
    landscape(320, 160, title='KLAX', sub=['UNOFFICIAL NATIVE PC PORT', 'OF THE 1990 C64 CLASSIC']).up(4).convert('RGB').save(os.path.join(OUT, 'social_preview.png'))
    landscape(320, 80, title='KLAX', sub=['NATIVE PC PORT - CYCLE-EXACT C64'], focus=0.8).up(4).convert('RGB').save(os.path.join(OUT, 'readme_banner.png'))
    landscape(960, 540, focus=0.62).up(4).convert('RGB').save(os.path.join(STORE, 'backdrop_3840x2160.png'))
    g = landscape(230, 108, title='KLAX', focus=0.76).up(4).crop((0, 0, 920, 430)); g.convert('RGB').save(os.path.join(STORE, 'grid_920x430.png'))
    logo().save(os.path.join(STORE, 'logo.png'))
    im = sizes[64]; px = im.load()                     # window icon for SDL (the .exe icon is klax.ico)
    with open(os.path.join(ROOT, 'src', 'frontend', 'icon_data.h'), 'w') as f:
        f.write('/* GENERATED by tools/make_art.py: the window icon, 64x64 RGBA (the port\'s own drawing). */\n')
        f.write('static const unsigned char klax_icon_rgba[64 * 64 * 4] = {\n')
        for y in range(64): f.write('    ' + ','.join('%d,%d,%d,%d' % px[x, y] for x in range(64)) + ',\n')
        f.write('};\n')
    print('written to', OUT)

if __name__ == '__main__': main()
