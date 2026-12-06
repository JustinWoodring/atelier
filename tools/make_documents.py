#!/usr/bin/env python3
"""make_documents.py — the Salon's documents and engraved plates, from content/honours/*.md.

Each honours file is a Zola front-matter block and a body. The front matter drives everything here;
nothing about the documents is typed in this file except the museum labels.

  assets/docs/<id>.png             illuminated degrees and the charter, 1200×900 on aged parchment
  assets/docs/qattack_poster.png   first page of the poster PDF, ~1400 px tall
  assets/docs/cv.png               first page of the public CV
  assets/docs/manifest.json        one entry per honours file, for the engine
  assets/tex/atlas.png             engraved brass plates, 512×128, four to a row from y = 1024
  assets/tex/atlas.json            the plate rectangles, top-left origin (v grows downward)

  With --contact-sheet, also assets/docs/_contact_sheet.jpg: the documents at 600 px and every plate,
  for review. It is not part of the build's assets, so it is not written by default.

    python3 tools/make_documents.py [--contact-sheet]
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import tomllib
from functools import lru_cache

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
HONOURS = os.path.join(ROOT, 'content', 'honours')
JOURNALS = os.path.join(ROOT, 'content', 'journals')
DOCS = os.path.join(ROOT, 'assets', 'docs')
TEX = os.path.join(ROOT, 'assets', 'tex')
POSTER_PDF = os.path.join(JOURNALS, 'research', 'QATTACK_Poster', 'QATTACK_Poster.pdf')

BASKERVILLE = '/System/Library/Fonts/Supplemental/Baskerville.ttc'
BASKERVILLE_FACES = {'regular': 0, 'bold': 1, 'italic': 2, 'bolditalic': 3, 'semibold': 4, 'semibolditalic': 5}
LIBERATION_FACES = {
    'regular': 'Regular', 'bold': 'Bold', 'italic': 'Italic', 'bolditalic': 'BoldItalic',
    'semibold': 'Bold', 'semibolditalic': 'BoldItalic',
}

W, H = 1200, 900                                                     # a document
SS = 2                                                               # drawn at 2×, kept at 1×
ATLAS = 2048
PLATE_W, PLATE_H, PLATE_ROW_Y = 512, 128, 1024

INK = (52, 36, 20)                                                   # sepia ink on the page
INK_SOFT = (84, 62, 36)
GOLD = (158, 116, 42)
GOLD_LIGHT = (206, 166, 84)
SEAL_RGB = {'gold': (178, 138, 58), 'crimson': (126, 22, 32)}
RIBBON = (122, 22, 30)
RIBBON_SHADE = (84, 14, 20)

# the Salon's hanging order: the honours first, then the museum labels
HONOURS_ORDER = ['bs', 'ms', 'phd', 'quantumbr', 'privacify', 'roomie3', 'qattack', 'cv']
LABELS = [
    ('orrery', 'QUBIT SIMULATOR', 'the orrery · quantum, pedagogy'),
    ('cipher', 'AIPOLCTL', 'the cipher bureau · capability-gated IAM for agents'),
    ('station', 'SLATRON', 'TV scheduling and playback · revisited periodically'),
    ('cardindex', 'CAPIBARA', 'Archive · C library documentation'),
    ('autopilotv', 'AUTOPILOTV', 'Archive · desktop agent orchestration'),
    ('languages', 'LANGUAGES BY AFFECTION', 'Six specimens · read the catalogue'),
    ('brevets', 'BREVETS', 'the other projects · Lorefire · MicroQubit · bad-qubits'),
    ('bell-study', 'BELL STATE STUDY', 'Hadamard, then controlled-NOT'),
    ('journal', 'THE JOURNAL', "the keeper's writing · essays · research · now"),
    ('portrait', 'JUSTIN WOODRING', 'PhD researcher · quantum threat modeling · AI agent governance'),
    ('piano', 'THE PIANO', 'play — one chord to a key'),
    ('phonograph', 'THE PHONOGRAPH', 'rest — the camp keeps the music'),
    ('now', 'NOW', "the keeper's letter · updated when the picture changes"),
    ('seal', 'THE SEAL', 'PGP · AE4C 0E48 E246 DBB0 0427'),
    ('flag', 'THE EXPEDITION', 'sleep by the fire to leave'),
    ('dessendre', 'DESSENDRE', 'The Parlour · a world built with the engine'),
    ('dahlia-portrait', 'DAHLIA ALKADI', 'Biology educator'),
]

_pen = ImageDraw.Draw(Image.new('L', (4, 4)))


# ------------------------------------------------------------------ type
@lru_cache(maxsize=None)
def font(size, style='regular'):
    if os.path.isfile(BASKERVILLE):
        return ImageFont.truetype(BASKERVILLE, int(size), index=BASKERVILLE_FACES[style])
    # Pillow also searches the platform's font directories by filename.
    return ImageFont.truetype(f'LiberationSerif-{LIBERATION_FACES[style]}.ttf', int(size))


def smallcaps(text, size, style):
    """(glyph, font) pairs: capitals at full size, lower-case as capitals at four-fifths."""
    small = font(round(size * 0.80), style)
    return [(ch.upper(), small) if ch.islower() else (ch, font(size, style)) for ch in text]


def sc_width(pairs, tracking=0.0):
    if not pairs:
        return 0.0
    return sum(_pen.textlength(g, font=f) for g, f in pairs) + tracking * (len(pairs) - 1)


def fit_sc(text, maxw, size, style, tracking=0.0, minsize=12):
    while size > minsize and sc_width(smallcaps(text, size, style), tracking) > maxw:
        size -= 1
    return size


def draw_sc(d, cx, baseline, text, size, style, fill, tracking=0.0):
    pairs = smallcaps(text, size, style)
    x = cx - sc_width(pairs, tracking) / 2
    for g, f in pairs:
        d.text((x, baseline), g, font=f, fill=fill, anchor='ls')
        x += _pen.textlength(g, font=f) + tracking


def draw_line(d, cx, baseline, text, size, style, fill, maxw, minsize=12):
    """One centred line, shrunk to its measure."""
    while size > minsize and _pen.textlength(text, font=font(size, style)) > maxw:
        size -= 1
    d.text((cx, baseline), text, font=font(size, style), fill=fill, anchor='ms')


def wrap(text, f, maxw):
    lines, cur = [], ''
    for word in text.split(' '):
        trial = (cur + ' ' + word).strip()
        if not cur or _pen.textlength(trial, font=f) <= maxw:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    if cur:
        lines.append(cur)
    return lines


def monogram(title):
    """What a seal's matrix presses: the initials of a degree, the capitals of a brand."""
    if title[:1].islower():
        return title[0] + ''.join(ch for ch in title if ch.isupper())
    return ''.join(w[0] for w in title.split() if len(w) > 3)      # "Bachelor of Science" -> BS


# ------------------------------------------------------------------ parchment
def noise(w, h, cell, seed):
    rng = np.random.default_rng(seed)
    grid = rng.random((max(2, h // cell), max(2, w // cell))).astype(np.float32)
    im = Image.fromarray((grid * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
    return np.asarray(im).astype(np.float32) / 255.0


def foxing(w, h, seed, count=64):
    """Rust-coloured spots, more of them toward the edges — the damp gets in at the rim."""
    rng = np.random.default_rng(seed)
    sw, sh = w // 2, h // 2
    yy, xx = np.mgrid[0:sh, 0:sw].astype(np.float32)
    f = np.zeros((sh, sw), np.float32)
    for _ in range(count):
        cx, cy = rng.uniform(0, sw), rng.uniform(0, sh)
        if rng.random() < 0.6:                                    # the outer fifth of the sheet
            if rng.random() < 0.5:
                cx = rng.choice([rng.uniform(0, sw * 0.2), rng.uniform(sw * 0.8, sw)])
            else:
                cy = rng.choice([rng.uniform(0, sh * 0.2), rng.uniform(sh * 0.8, sh)])
        r = rng.uniform(1.5, 6.5)
        f += rng.uniform(0.05, 0.20) * np.exp(-((xx - cx) ** 2 + (yy - cy) ** 2) / (2 * r * r))
    f = np.clip(f, 0, 0.5)
    im = Image.fromarray((f * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
    return np.asarray(im).astype(np.float32) / 255.0


def parchment(w, h, seed):
    """Aged laid paper: cream and tan mottled together, strands along the sheet, foxing, a darker rim."""
    n = 0.5 * noise(w, h, 110, seed) + 0.3 * noise(w, h, 30, seed + 1) + 0.2 * noise(w, h, 6, seed + 2)
    n = np.clip(0.5 + (n - 0.5) * 1.6, 0, 1)                      # more contrast in the mottle, none in the hue
    cream, tan = np.array([243, 233, 208], np.float32), np.array([205, 180, 136], np.float32)
    a = cream * (1 - n[..., None] * 0.55) + tan * (n[..., None] * 0.55)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    fibre = Image.fromarray((np.random.default_rng(seed + 3).random((h // 40, w // 3)) * 255).astype(np.uint8))
    fibre = np.asarray(fibre.resize((w, h), Image.BICUBIC)).astype(np.float32) / 255.0
    a *= (0.98 + 0.04 * fibre)[..., None]                         # strands, drawn out along the sheet
    a *= (1 - 0.014 * (0.5 + 0.5 * np.cos(yy * (2 * np.pi / 5.5))))[..., None]   # laid lines of the mould
    f = foxing(w, h, seed + 4)[..., None]
    a = a * (1 - f) + np.array([134, 86, 44], np.float32) * f
    edge = np.minimum(np.minimum(xx, w - 1 - xx) / (w * 0.11), np.minimum(yy, h - 1 - yy) / (h * 0.11))
    edge = edge + (noise(w, h, 70, seed + 5) - 0.5) * 0.3         # the rim darkens unevenly
    a *= (0.80 + 0.20 * np.clip(edge, 0, 1))[..., None]
    return a


# ------------------------------------------------------------------ relief: wax and the blind socket
def seal_field(s, R, mono, mono_font, seed, wall, grain=0.0):
    """Height field of a seal's face, in a square of side s, radius R: a never-quite-circular edge with a
    wall of that width, the rim the press squeezes up, the matrix's ring and, for wax, its letters."""
    yy, xx = np.mgrid[0:s, 0:s].astype(np.float32)
    c = s / 2
    r = np.hypot(xx - c, yy - c)
    th = np.arctan2(yy - c, xx - c)
    rng = np.random.default_rng(seed)
    wob = sum(a * np.sin(f * th + p) for a, f, p in zip(rng.uniform(0.006, 0.02, 5), rng.uniform(4, 13, 5), rng.uniform(0, 6.28, 5)))
    body = np.clip((R * (1 + wob) - r) / wall + 0.5, 0, 1)
    h = 0.55 * body
    h += 0.35 * np.exp(-((r - 0.90 * R) / (0.045 * R)) ** 2) * body
    h += 0.12 * np.exp(-((r - 0.74 * R) / (0.018 * R)) ** 2) * body
    if mono:
        mask = Image.new('L', (s, s), 0)
        md = ImageDraw.Draw(mask)
        widths = [md.textlength(ch, font=mono_font) for ch in mono]
        track, x = mono_font.size * 0.08, c - (sum(widths) + mono_font.size * 0.08 * (len(mono) - 1)) / 2
        for ch, cw in zip(mono, widths):                          # letterspaced, as a matrix cuts them
            md.text((x, c), ch, font=mono_font, fill=255, anchor='lm')
            x += cw + track
        m = np.asarray(mask.filter(ImageFilter.GaussianBlur(0.7 * SS))).astype(np.float32) / 255.0
        h += 0.30 * m * (r < 0.70 * R) * body
    if grain:
        g = Image.fromarray((rng.random((s // 2, s // 2)) * 255).astype(np.uint8)).resize((s, s), Image.BICUBIC)
        h += grain * (np.asarray(g).astype(np.float32) / 255.0 - 0.5) * body
    return h, body


def shade(h, strength, spec=0.0, shininess=30):
    """Diffuse and specular light from the upper left on a height field: what gloss needs."""
    gy, gx = np.gradient(h)
    n = np.stack([-gx * strength, -gy * strength, np.ones_like(h)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    L = np.array([-0.45, -0.65, 0.62], np.float32)
    L /= np.linalg.norm(L)
    Hv = L + np.array([0, 0, 1], np.float32)
    Hv /= np.linalg.norm(Hv)
    return np.clip(n @ L, 0, 1), np.clip(n @ Hv, 0, 1) ** shininess * spec


def shade_paper(h, strength):
    """A matte relief: the surface darkens where it rises toward the light and lightens where it falls away."""
    gy, gx = np.gradient(h)
    return np.clip(1 - strength * (gx * -0.55 + gy * -0.83), 0.55, 1.35)


def seal_layer(R, mono, rgb, seed):
    """The wax seal as an RGBA layer of side 2(R + 10), and the soft shadow it throws on the paper."""
    s = int(2 * (R + 10) * SS)
    h, body = seal_field(s, R * SS, mono, font(int(R * 0.62 * SS), 'bold'), seed, wall=1.5 * SS, grain=0.06)
    diff, spec = shade(h, 7.0 * SS, spec=0.55, shininess=26)
    col = np.array(rgb, np.float32) * (0.50 + 0.70 * diff)[..., None] + spec[..., None] * 220 * np.array([1, 0.95, 0.85], np.float32)
    alpha = np.clip(body, 0, 1)
    shadow = Image.fromarray((alpha * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(3.5 * SS))
    sh = np.asarray(shadow).astype(np.float32) / 255.0
    sh = np.roll(np.roll(sh, int(4 * SS), 0), int(3 * SS), 1)
    return Image.fromarray(np.dstack([np.clip(col, 0, 255), alpha * 255]).astype(np.uint8), 'RGBA'), sh


def socket(paper, cx, cy, R, seed):
    """An empty, blind-embossed socket: the seal's matrix debossed into the paper — a wide bevel, the
    ring, no letters, no wax — and the paper rising a little at the rim."""
    s = int(2 * (R + 14) * SS)
    h, body = seal_field(s, R * SS, '', None, seed, wall=7 * SS)
    yy, xx = np.mgrid[0:s, 0:s].astype(np.float32)
    ridge = np.exp(-((np.hypot(xx - s / 2, yy - s / 2) - (R + 8) * SS) / (6 * SS)) ** 2)
    lit = shade_paper(-h + 0.05 * ridge, 6.0)
    mask = Image.fromarray((np.clip(body + ridge, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.0 * SS))
    m = (np.asarray(mask).astype(np.float32) / 255.0)[..., None]
    x0, y0 = int(cx * SS - s / 2), int(cy * SS - s / 2)
    patch = paper[y0:y0 + s, x0:x0 + s]
    paper[y0:y0 + s, x0:x0 + s] = patch * (1 - m) + patch * lit[..., None] * m


# ------------------------------------------------------------------ ornaments
def lozenge(d, cx, cy, r, fill):
    d.polygon([(cx, cy - r), (cx + r * 0.7, cy), (cx, cy + r), (cx - r * 0.7, cy)], fill=fill)


def double_rule(d, cx, y, half):
    """An engraved rule: the heavy line in gold with a catch-light, the hairline in ink, a lozenge at the centre."""
    d.rectangle([cx - half, y - SS, cx + half, y + 3 * SS - 1], fill=GOLD)
    d.line([(cx - half, y - SS), (cx + half, y - SS)], fill=GOLD_LIGHT, width=SS)
    d.line([(cx - half - 14 * SS, y + 6 * SS), (cx + half + 14 * SS, y + 6 * SS)], fill=INK, width=SS)
    lozenge(d, cx, y + SS, 6 * SS, GOLD)
    lozenge(d, cx, y + SS, 3 * SS, (236, 224, 196))


def leaf(d, x, y, length, width, angle, fill):
    t = np.linspace(0, 2 * np.pi, 24, endpoint=False)
    pts = np.stack([np.cos(t) * length / 2, np.sin(t) * width / 2], -1)
    rot = np.array([[np.cos(angle), -np.sin(angle)], [np.sin(angle), np.cos(angle)]])
    d.polygon([tuple(p) for p in pts @ rot.T + np.array([x, y])], fill=fill)


def wreath(d, cx, cy, r):
    """A small laurel wreath: a stem in two arcs from the bottom, leaves along it, a lozenge at the tie."""
    for side in (-1, 1):
        arc = [(cx + side * r * np.sin(np.radians(a)), cy - r * np.cos(np.radians(a))) for a in range(150, 36, -6)]
        d.line(arc, fill=GOLD, width=SS)
        for i in range(8):
            a = np.radians(148 - i * 14)
            x, y = cx + side * r * np.sin(a), cy - r * np.cos(a)
            leaf(d, x, y, 14 * SS, 5 * SS, np.arctan2(np.sin(a), side * np.cos(a)) + side * 0.55, GOLD)
    lozenge(d, cx, cy + r * 0.92, 6 * SS, GOLD)
    lozenge(d, cx, cy + r * 0.92, 3 * SS, (236, 224, 196))


def frame(d, w, h, crimson_hairline=False):
    """The page's own frame: a heavy ink rule, a gold one inside it, gold bosses at the corners."""
    d.rectangle([38 * SS, 38 * SS, w - 38 * SS, h - 38 * SS], outline=INK, width=2 * SS)
    d.rectangle([46 * SS, 46 * SS, w - 46 * SS, h - 46 * SS], outline=GOLD, width=SS)
    if crimson_hairline:
        d.rectangle([50 * SS, 50 * SS, w - 50 * SS, h - 50 * SS], outline=RIBBON, width=SS)
    for x in (46 * SS, w - 46 * SS):
        for y in (46 * SS, h - 46 * SS):
            lozenge(d, x, y, 7 * SS, GOLD)
            lozenge(d, x, y, 3 * SS, (236, 224, 196))


def ribbon(d, x0, y0, x1, y1, w0, w1, fork):
    """A ribbon from (x0,y0) to (x1,y1); a forked end is a cut ribbon's, a straight end an uncut one's."""
    ax, ay = x1 - x0, y1 - y0
    L = np.hypot(ax, ay)
    nx, ny = -ay / L, ax / L                                       # across the ribbon
    pts = [(x0 + nx * w0 / 2, y0 + ny * w0 / 2), (x0 - nx * w0 / 2, y0 - ny * w0 / 2)]
    if fork:
        k = w1 * 0.9 / L
        pts += [(x1 - nx * w1 / 2, y1 - ny * w1 / 2), (x1 - ax * k, y1 - ay * k), (x1 + nx * w1 / 2, y1 + ny * w1 / 2)]
    else:
        pts += [(x1 - nx * w1 / 2, y1 - ny * w1 / 2), (x1 + nx * w1 / 2, y1 + ny * w1 / 2)]
    d.polygon(pts, fill=RIBBON)
    d.line(pts[1:3], fill=RIBBON_SHADE, width=2 * SS)             # the shaded side
    d.line([pts[0], pts[-1]], fill=(170, 56, 60), width=SS)       # the lit side
    if not fork:
        d.line([(x0 + ax * 0.08, y0 + ay * 0.08), (x1, y1)], fill=(98, 16, 22), width=SS)   # the fold down an uncut band


# ------------------------------------------------------------------ the documents
SEAL_Y, SEAL_R, RIBBON_END = 704, 64, 842                          # the seal's place on every page


def page_with_seal(paper, sx, sy, R, mono, rgb, seed, spread):
    """A parchment array made a page, with a wax seal on two forked ribbon tails at (sx, sy)."""
    layer, shadow = seal_layer(R / SS, mono, rgb, seed)
    s = shadow.shape[0]
    x0, y0 = int(sx - s / 2), int(sy - s / 2)
    paper[y0:y0 + s, x0:x0 + s] *= (1 - 0.45 * shadow[..., None])
    im = Image.fromarray(np.clip(paper, 0, 255).astype(np.uint8), 'RGB')
    d = ImageDraw.Draw(im)
    ribbon(d, sx - 12 * SS, sy + R * 0.5, sx - spread * SS, RIBBON_END * SS, 26 * SS, 30 * SS, fork=True)
    ribbon(d, sx + 12 * SS, sy + R * 0.5, sx + spread * SS, RIBBON_END * SS, 26 * SS, 30 * SS, fork=True)
    im.paste(layer, (int(sx - layer.width / 2), int(sy - layer.height / 2)), layer)
    return im


def degree(meta):
    w, h = W * SS, H * SS
    cx = w / 2
    sx, sy, R = cx, SEAL_Y * SS, SEAL_R * SS
    sealed = meta.get('seal', 'none') != 'none'
    paper = parchment(w, h, 11)
    if sealed:
        im = page_with_seal(paper, sx, sy, R, monogram(meta['title']), SEAL_RGB[meta['seal']], 5, 54)
    else:
        socket(paper, sx / SS, sy / SS, R / SS, 5)
        im = Image.fromarray(np.clip(paper, 0, 255).astype(np.uint8), 'RGB')
        ribbon(ImageDraw.Draw(im), sx, sy + R + 4 * SS, sx, RIBBON_END * SS, 44 * SS, 44 * SS, fork=False)   # uncut: one band, off the roll
    d = ImageDraw.Draw(im)

    frame(d, w, h)
    wreath(d, cx, 84 * SS, 30 * SS)
    size = fit_sc(meta['institution'], w - 200 * SS, 36 * SS, 'regular', tracking=0.16 * 36 * SS)
    draw_sc(d, cx, 164 * SS, meta['institution'], size, 'regular', INK, tracking=0.16 * size)
    double_rule(d, cx, 182 * SS, 300 * SS)

    draw_line(d, cx, 226 * SS, 'this certificate is awarded to', 25 * SS, 'italic', INK_SOFT, w - 240 * SS)
    draw_line(d, cx, 320 * SS, 'Justin Woodring', 86 * SS, 'regular', INK, w - 200 * SS)
    d.line([(cx - 150 * SS, 340 * SS), (cx + 150 * SS, 340 * SS)], fill=INK, width=SS)
    lozenge(d, cx, 340 * SS, 5 * SS, GOLD)

    size = fit_sc(meta['title'], w - 160 * SS, 56 * SS, 'semibold', tracking=0.10 * 56 * SS)
    draw_sc(d, cx, 418 * SS, meta['title'], size, 'semibold', INK, tracking=0.10 * size)
    draw_line(d, cx, 472 * SS, meta['field'], 38 * SS, 'regular', INK, w - 200 * SS)
    y = 514 * SS
    if meta.get('detail'):
        f = font(26 * SS, 'italic')
        for line in wrap(meta['detail'], f, w - 240 * SS)[:2]:
            d.text((cx, y), line, font=f, fill=INK_SOFT, anchor='ms')
            y += 32 * SS
    y += 26 * SS
    size = fit_sc(meta['years'], w - 200 * SS, 28 * SS, 'regular', tracking=0.12 * 28 * SS)
    draw_sc(d, cx, y, meta['years'], size, 'regular', INK, tracking=0.12 * size)
    return im.resize((W, H), Image.LANCZOS)


def charter(meta):
    w, h = W * SS, H * SS
    cx = w / 2
    sx, sy, R = cx, (SEAL_Y + 4) * SS, (SEAL_R + 4) * SS
    im = page_with_seal(parchment(w, h, 23), sx, sy, R, monogram(meta['title']), SEAL_RGB['crimson'], 9, 56)
    d = ImageDraw.Draw(im)

    frame(d, w, h, crimson_hairline=True)
    wreath(d, cx, 96 * SS, 30 * SS)
    draw_sc(d, cx, 176 * SS, 'LETTERS PATENT', 24 * SS, 'regular', INK_SOFT, tracking=0.30 * 24 * SS)
    draw_line(d, cx, 258 * SS, meta['title'], 84 * SS, 'bold', INK, w - 200 * SS)
    draw_line(d, cx, 300 * SS, 'a community charter', 25 * SS, 'italic', INK_SOFT, w - 240 * SS)
    double_rule(d, cx, 322 * SS, 300 * SS)
    who = ' · '.join(x for x in (meta.get('field'), meta.get('institution')) if x)
    size = fit_sc(who, w - 200 * SS, 28 * SS, 'regular', tracking=0.14 * 28 * SS)
    draw_sc(d, cx, 376 * SS, who, size, 'regular', INK, tracking=0.14 * size)
    draw_line(d, cx, 428 * SS, 'To all to whom these presents shall come, greeting.', 23 * SS, 'italic', INK_SOFT, w - 200 * SS)
    f = font(30 * SS, 'regular')
    y = 484 * SS
    for line in wrap(meta['detail'], f, w - 240 * SS):
        d.text((cx, y), line, font=f, fill=INK, anchor='ms')
        y += 44 * SS
    if meta.get('years'):
        y += 14 * SS
        draw_sc(d, cx, y, meta['years'], 28 * SS, 'regular', INK, tracking=0.12 * 28 * SS)
    return im.resize((W, H), Image.LANCZOS)


def load_honours():
    out = []
    for name in os.listdir(HONOURS):
        if not name.endswith('.md'):
            continue
        with open(os.path.join(HONOURS, name), encoding='utf-8') as fh:
            _, fm, body = fh.read().split('+++', 2)
        meta = tomllib.loads(fm)
        meta['body'] = body.strip()
        meta.setdefault('id', name[:-3])
        out.append(meta)
    out.sort(key=lambda m: (HONOURS_ORDER.index(m['id']) if m['id'] in HONOURS_ORDER else len(HONOURS_ORDER), m['id']))
    return out


# ------------------------------------------------------------------ the affiche
def run(cmd):
    try:
        return subprocess.run(cmd, check=True, capture_output=True).returncode == 0
    except (subprocess.CalledProcessError, OSError):
        return False


def pdf_page(pdf, out, height=1400):
    """The first page as a PNG. Returns the renderer used, or None."""
    tmp = tempfile.mkdtemp(prefix='document.')
    try:
        png = os.path.join(tmp, 'sips.png')                        # sips rasterises PDF at 72 dpi only
        if run(['sips', '-s', 'format', 'png', pdf, '--out', png]) and Image.open(png).height >= height * 0.9:
            Image.open(png).convert('RGB').save(out, 'PNG', optimize=True)
            return 'sips'
        if run(['qlmanage', '-t', '-s', str(height), '-o', tmp, pdf]):   # Quick Look renders at the size asked
            thumb = os.path.join(tmp, os.path.basename(pdf) + '.png')
            if os.path.exists(thumb) and Image.open(thumb).height >= height * 0.9:
                Image.open(thumb).convert('RGB').save(out, 'PNG', optimize=True)
                return 'qlmanage'
        try:
            import fitz                                              # PyMuPDF, when installed
        except ImportError:
            return None
        with fitz.open(pdf) as doc:
            k = height / doc[0].rect.height
            pix = doc[0].get_pixmap(matrix=fitz.Matrix(k, k))
            Image.frombytes('RGB', (pix.width, pix.height), pix.samples).save(out, 'PNG', optimize=True)
        return 'PyMuPDF'
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ------------------------------------------------------------------ plates
def plate(title, subtitle):
    ps = 3                                                          # plate supersampling
    w, h = PLATE_W * ps, PLATE_H * ps
    yy = np.linspace(0, 1, h, dtype=np.float32)[:, None, None]
    a = np.array([176, 136, 60], np.float32) * (1 - yy) + np.array([102, 72, 30], np.float32) * yy
    brush = Image.fromarray((np.random.default_rng(5).random((h // 2, w // 24)) * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
    a = np.broadcast_to(a, (h, w, 3)) * (0.93 + 0.14 * (np.asarray(brush).astype(np.float32) / 255.0))[..., None]   # brushed brass
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    d.rectangle([3 * ps, 3 * ps, w - 3 * ps - 1, h - 3 * ps - 1], outline=(54, 36, 12), width=2 * ps)
    d.rectangle([6 * ps, 6 * ps, w - 6 * ps - 1, h - 6 * ps - 1], outline=(236, 206, 140), width=ps)
    for x in (6 * ps, w - 6 * ps - 1):                              # corner bosses
        for y in (6 * ps, h - 6 * ps - 1):
            lozenge(d, x, y, 3 * ps, (236, 206, 140))
    size = fit_sc(title, w - 36 * ps, 30 * ps, 'bold', tracking=ps, minsize=12 * ps)
    pairs = smallcaps(title, size, 'bold')
    x, base = (w - sc_width(pairs, ps)) / 2, 38 * ps
    for g, f in pairs:                                              # engraved: a dark cut with a light lower lip
        d.text((x, base + ps), g, font=f, fill=(236, 206, 140), anchor='ls')
        d.text((x, base), g, font=f, fill=(38, 26, 8), anchor='ls')
        x += _pen.textlength(g, font=f) + ps
    draw_line(d, w / 2, 84 * ps, subtitle, 19 * ps, 'italic', (46, 32, 10), w - 28 * ps, minsize=11 * ps)
    return im.resize((PLATE_W, PLATE_H), Image.LANCZOS)


def language_cards(im, rects):
    catalogue = os.path.join(ROOT, 'content', 'exhibits', 'languages.md')
    with open(catalogue, encoding='utf-8') as fh:
        cards = [line[3:].strip().split(' — ', 1) for line in fh if line.startswith('## ')]
    enamels = ((49, 83, 105), (142, 65, 37), (76, 64, 108), (125, 83, 39), (63, 93, 71), (44, 99, 108))
    assert len(cards) == len(enamels), 'the language cabinet has six mounts'
    for i, ((title, caption), enamel) in enumerate(zip(cards, enamels), 1):
        card = Image.fromarray(parchment(PLATE_W, PLATE_H, 635 + i).astype(np.uint8))
        d = ImageDraw.Draw(card)
        d.rectangle((6, 6, 505, 121), outline=GOLD, width=2)
        d.rectangle((11, 11, 500, 116), outline=GOLD_LIGHT)
        d.ellipse((25, 30, 93, 98), fill=enamel, outline=GOLD, width=2)
        d.ellipse((31, 36, 87, 92), outline=GOLD_LIGHT)
        lozenge(d, 59, 64, 15, GOLD_LIGHT)
        d.text((113, 65), title, font=font(56, 'bold'), fill=INK, anchor='ls')
        d.line((113, 74, 486, 74), fill=GOLD)
        d.text((113, 104), caption, font=font(25, 'italic'), fill=INK, anchor='ls')
        # The top of the atlas is vacant; leave a gutter on all sides for filtering.
        x, y = 16 + (i - 1) % 3 * (PLATE_W + 16), 16 + (i - 1) // 3 * (PLATE_H + 16)
        im.paste(card, (x, y))
        rects.append({'id': f'languages-{i}', 'u0': x / ATLAS, 'v0': y / ATLAS,
                      'u1': (x + PLATE_W) / ATLAS, 'v1': (y + PLATE_H) / ATLAS})


def atlas(honours):
    plates = [(m['id'], m['plate'], m['plate_sub']) for m in honours] + LABELS
    camp = os.path.join(ROOT, 'content', 'camp')
    for name in sorted(os.listdir(camp)):
        if name.endswith('.md'):
            with open(os.path.join(camp, name), encoding='utf-8') as fh:
                _, fm, _ = fh.read().split('+++', 2)
            meta = tomllib.loads(fm)
            plates.append((name[:-3], meta['title'], meta['description']))
    assert PLATE_ROW_Y + ((len(plates) + 3) // 4) * PLATE_H <= ATLAS, 'too many plates for the atlas'
    im = Image.new('RGB', (ATLAS, ATLAS), (20, 16, 12))
    rects = []
    for i, (pid, title, sub) in enumerate(plates):
        x, y = (i % 4) * PLATE_W, PLATE_ROW_Y + (i // 4) * PLATE_H
        im.paste(plate(title, sub), (x, y))
        u0, v0 = x / ATLAS, y / ATLAS
        rects.append({'id': pid, 'u0': u0, 'v0': v0, 'u1': u0 + PLATE_W / ATLAS, 'v1': v0 + PLATE_H / ATLAS})
    language_cards(im, rects)
    im.save(os.path.join(TEX, 'atlas.png'), 'PNG', optimize=True)
    with open(os.path.join(TEX, 'atlas.json'), 'w') as fh:
        json.dump({'size': ATLAS, 'plates': rects}, fh, indent=1)
        fh.write('\n')
    return im, rects


def contact_sheet(doc_images, atlas_im, rects):
    """Review sheet: the documents at 600 px wide (the engine's reading size) and every plate."""
    pad, tw = 16, 600
    thumbs = [im.resize((tw, round(im.height * tw / im.width)), Image.LANCZOS) for im in doc_images]
    rows = (len(rects) + 3) // 4
    sheet = Image.new('RGB', (4 * tw + 5 * pad, pad + max(t.height for t in thumbs) + pad + rows * (PLATE_H + 4) + pad), (20, 16, 12))
    for i, t in enumerate(thumbs):
        sheet.paste(t, (pad + i * (tw + pad), pad))
    for i, r in enumerate(rects):
        bounds = tuple(round(r[key] * ATLAS) for key in ('u0', 'v0', 'u1', 'v1'))
        sheet.paste(atlas_im.crop(bounds), (pad + (i % 4) * (PLATE_W + 4), pad + max(t.height for t in thumbs) + pad + (i // 4) * (PLATE_H + 4)))
    sheet.save(os.path.join(DOCS, '_contact_sheet.jpg'), 'JPEG', quality=88, optimize=True)


def main(review=False):
    os.makedirs(DOCS, exist_ok=True)
    os.makedirs(TEX, exist_ok=True)
    honours = load_honours()
    manifest, images = [], []
    for m in honours:
        entry = {'id': m['id'], 'kind': m['kind'], 'title': m['title']}
        if m['kind'] in ('degree', 'charter'):
            rel = f"docs/{m['id']}.png"
            im = degree(m) if m['kind'] == 'degree' else charter(m)
            im.save(os.path.join(ROOT, 'assets', rel), 'PNG', optimize=True)
        elif m['kind'] == 'poster' or 'source_pdf' in m:
            pdf = os.path.join(ROOT, m['source_pdf']) if 'source_pdf' in m else POSTER_PDF
            suffix = '_poster' if m['kind'] == 'poster' else ''
            rel = f"docs/{m['id']}{suffix}.png"
            out = os.path.join(ROOT, 'assets', rel)
            method = pdf_page(pdf, out)
            if method is None:
                sys.exit(f'could not rasterise {pdf}: sips, qlmanage and PyMuPDF all failed')
            with Image.open(out) as src:
                im = src.convert('RGB')
            print(f"{m['id']}: {method} -> assets/{rel}, {im.width}×{im.height}")
        else:
            im = None
        if im is not None:
            images.append(im)
            entry['image'] = rel
        entry['plate'] = m['id']
        if m.get('link'):
            entry['link'] = m['link']
        manifest.append(entry)
    with open(os.path.join(DOCS, 'manifest.json'), 'w', encoding='utf-8') as fh:
        json.dump({'documents': manifest}, fh, indent=1, ensure_ascii=False)
        fh.write('\n')
    atlas_im, rects = atlas(honours)
    if review:
        contact_sheet(images, atlas_im, rects)
        print('contact sheet: assets/docs/_contact_sheet.jpg')
    for e in manifest:
        kb = os.path.getsize(os.path.join(ROOT, 'assets', e['image'])) // 1024 if 'image' in e else 0
        print(f"{e['id']:<10} {e['kind']:<12} {e.get('image', '—'):<26}" + (f'{kb} KB' if kb else ''))
    print(f"atlas: {len(rects)} plates, {os.path.getsize(os.path.join(TEX, 'atlas.png')) // 1024} KB; manifest: {len(manifest)} documents")


if __name__ == '__main__':
    main(review='--contact-sheet' in sys.argv[1:])
