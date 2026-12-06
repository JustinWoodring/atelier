#!/usr/bin/env python3
"""fetch_assets.py — re-source every visual asset for the Atelier from CC0 / public-domain sources.

Invoked by tools/fetch_assets.sh. Every kept file is written download-to-temp → verify → rename,
so an interrupted run never leaves a torn file and a second run skips anything already complete.
All HTTP goes through curl: the Met's API turns python's own client away.
"""
from __future__ import annotations

import filecmp
import hashlib
import io
import json
import math
import os
import subprocess
import tempfile
import time
import urllib.parse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

from PIL import Image, ImageCms, ImageDraw, ImageFont, ImageOps

Image.MAX_IMAGE_PIXELS = None

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / 'assets'
PORTRAIT_SRC = Path.home() / 'Projects/justinwoodring-site/static/assets/alt-profile-comp.jpeg'
UA = 'AtelierAssetFetcher/1.0 (justinwoodring.com; asset pipeline; contact: justinwoodring.com)'
WORKERS = 8
MB = 1 << 20

# ---------------------------------------------------------------------------
# Poly Haven
# ---------------------------------------------------------------------------
# assets/tex/<base>_{diff,nor_gl,rough,arm}.jpg ← 2k JPG of Poly Haven texture <id>.
# marble_dark: Poly Haven has no dark marble; granite_tile is its one dark polished stone
# (large charcoal-black polished tiles) and is the stand-in for the black checker tiles.
TEXTURES = {
    'marble_white': 'marble_01',
    'marble_dark': 'granite_tile',
    'velvet': 'velour_velvet',
    'jacquard': 'quatrefoil_jacquard_fabric',
    'walnut': 'american_walnut_veneer',
    'walnut_dark': 'black_walnut_veneer_02',
    'parquet': 'herringbone_parquet',
    'wood_floor': 'old_wood_floor',
    'planks': 'dark_planks',
    'planks_brown': 'brown_planks_05',
    'slate_floor': 'slate_floor',
    'roof': 'roof_slates_02',
    'plaster': 'painted_plaster_wall',
    'plaster_grey': 'grey_plaster',
    'sandstone': 'large_sandstone_blocks',
    'cobble': 'cobblestone_floor_08',
    'ground': 'forrest_ground_01',
    'leaves': 'forest_leaves_04',
    'grass': 'grass_ground',
    'mud': 'brown_mud_leaves_01',
    'rock': 'dark_rock',
    'leather_red': 'leather_red_02',
    'leather': 'brown_leather',
    'bookcloth': 'book_pattern',
    'wallpaper': 'decrepit_wallpaper',
}
MAPS = {'diff': 'Diffuse', 'nor_gl': 'nor_gl', 'rough': 'Rough', 'arm': 'arm'}
# These two ship their colour as numbered variants instead of a single Diffuse map: coll1 is the
# deep red leather, col2 the red book cloth.
DIFFUSE_VARIANT = {'leather_red_02': 'coll1', 'book_pattern': 'col2'}
HDRI = 'satara_night'
HDRI_HDR = ASSETS / 'env' / 'satara_night_2k.hdr'
HDRI_PREVIEW = ASSETS / 'env' / 'satara_night_2k_tonemapped.jpg'
PREVIEW_SIZE = (2048, 1024)        # the 2k .hdr's own dimensions

# ---------------------------------------------------------------------------
# Paintings — public domain / CC0, long edge ≤ 2000 px, JPEG q90, ≤ 1.2 MB, sRGB
# ---------------------------------------------------------------------------
@dataclass(frozen=True)
class Work:
    id: str
    title: str
    artist: str
    year: int | str
    license: str
    credit: str
    commons: str | None = None        # File: title on Wikimedia Commons
    met: int | None = None            # Met object id (Open Access, CC0)
    met_image: str | None = None      # path of the original JPEG on images.metmuseum.org

    @property
    def source_url(self) -> str:
        if self.met is not None:
            return f'https://www.metmuseum.org/art/collection/search/{self.met}'
        return 'https://commons.wikimedia.org/wiki/' + self.commons.replace(' ', '_')


PAINTINGS = [
    Work('bocklin_isle_of_the_dead', 'Isle of the Dead (Die Toteninsel, first version)', 'Arnold Böcklin', 1880,
         'Public domain', 'Kunstmuseum Basel, via Wikimedia Commons',
         commons='File:Arnold Böcklin - Die Toteninsel I (Basel, Kunstmuseum).jpg'),
    Work('friedrich_sea_of_ice', 'The Sea of Ice (Das Eismeer)', 'Caspar David Friedrich', 1824,
         'Public domain', 'Hamburger Kunsthalle, via Wikimedia Commons',
         commons='File:Caspar David Friedrich - Das Eismeer - Hamburger Kunsthalle.jpg'),
    Work('friedrich_wanderer', 'Wanderer above the Sea of Fog', 'Caspar David Friedrich', 1818,
         'Public domain', 'Hamburger Kunsthalle, via Wikimedia Commons',
         commons='File:Caspar David Friedrich - Wanderer above the Sea of Fog.jpeg'),
    Work('wright_orrery', 'A Philosopher Lecturing on the Orrery', 'Joseph Wright of Derby', 1766,
         'Public domain', 'Derby Museum and Art Gallery, via Wikimedia Commons',
         commons='File:Wright of Derby, The Orrery.jpg'),
    Work('sargent_madame_x', 'Madame X (Madame Pierre Gautreau)', 'John Singer Sargent', 1884,
         'Public domain', 'The Metropolitan Museum of Art, New York, via Wikimedia Commons',
         commons='File:Madame X (Madame Pierre Gautreau), John Singer Sargent, 1884 (unfree frame crop).jpg'),
    Work('rembrandt_aristotle', 'Aristotle with a Bust of Homer', 'Rembrandt van Rijn', 1653,
         'CC0', 'The Metropolitan Museum of Art, New York', met=437394, met_image='ep/original/DP-30758-001.jpg'),
    Work('sargent_carolus', 'Carolus-Duran', 'John Singer Sargent', 1879,
         'Public domain', 'Clark Art Institute, Williamstown, via Wikimedia Commons',
         commons='File:Portrait of Carolus-Duran.jpg'),
    Work('boldini_lady', 'Marchesa Luisa Casati with a Greyhound', 'Giovanni Boldini', 1908,
         'Public domain', 'Private collection, via Wikimedia Commons',
         commons='File:Marchesa Luisa Casati, with a greyhound, by Giovanni Boldini.jpg'),
    Work('monet_sainte_adresse', 'Garden at Sainte-Adresse', 'Claude Monet', 1867,
         'CC0', 'The Metropolitan Museum of Art, New York, via Wikimedia Commons',
         commons='File:Garden at Sainte-Adresse MET DT48.jpg'),
    Work('tissot_october', 'October', 'James Tissot', 1877,
         'Public domain', "Musée d'Orsay, Paris, via Wikimedia Commons",
         commons='File:James Tissot - October.jpg'),
    Work('redon_cyclops', 'The Cyclops (Le Cyclope)', 'Odilon Redon', 'c. 1914',
         'Public domain', 'Kröller-Müller Museum, Otterlo, via Wikimedia Commons',
         commons='File:Odilon Redon - The Cyclops, c. 1914.jpg'),
    Work('whistler_mother', "Arrangement in Grey and Black No. 1 (Whistler's Mother)", 'James Abbott McNeill Whistler', 1871,
         'Public domain', "Musée d'Orsay, Paris, via Wikimedia Commons",
         commons="File:James Abbott McNeill Whistler - Portrait of the Artist's Mother - Google Art Project.jpg"),
    Work('degas_absinthe', "In a Café (L'Absinthe)", 'Edgar Degas', 1876,
         'Public domain', "Musée d'Orsay, Paris, via Wikimedia Commons",
         commons='File:Edgar Degas - In a Café - Google Art Project.jpg'),
    Work('wright_air_pump', 'An Experiment on a Bird in an Air Pump', 'Joseph Wright of Derby', 1768,
         'Public domain', 'The National Gallery, London, via Wikimedia Commons',
         commons='File:An Experiment on a Bird in an Air Pump by Joseph Wright of Derby, 1768.jpg'),
    Work('puvis_or_tapestry', 'The Sacred Grove, Beloved of the Arts and the Muses', 'Pierre Puvis de Chavannes', 1884,
         'Public domain', 'Art Institute of Chicago, via Wikimedia Commons',
         commons='File:Pierre Puvis de Chavannes - The Sacred Grove, Beloved of the Arts and the Muses - 1922.445 - Art Institute of Chicago.jpg'),
]

ART_EDGE, ART_QUALITY, ART_BYTES = 2000, 90, 1_200_000
COMMONS_WIDTHS = (960, 1280, 1920, 3840)   # standard thumbnail widths; Wikimedia throttles other sizes and originals
PD_LICENSES = ('public domain', 'cc0', 'pdm')

# ---------------------------------------------------------------------------
# HTTP
# ---------------------------------------------------------------------------
def curl(url: str, dest: Path | None = None) -> bytes | None:
    """GET url into memory, or into dest when given. Throttling and server hiccups are waited out."""
    for attempt in range(6):
        # HTTP/1.1 because Wikimedia's HTTP/2 stalls at 0 bytes for this client; the speed floor
        # turns a stalled transfer into a retry instead of a hang.
        cmd = ['curl', '-sSL', '--http1.1', '-A', UA, '--speed-limit', '1000', '--speed-time', '60',
               '--max-time', '900', url, '-w', '\n%{http_code}']
        if dest is not None:
            cmd += ['--output', str(dest)]
        cp = subprocess.run(cmd, capture_output=True)
        body, _, status = cp.stdout.rpartition(b'\n')
        status = status.strip()
        if cp.returncode == 0 and status == b'200':
            return None if dest is not None else body
        throttled = status == b'429'
        hiccup = status in (b'500', b'502', b'503', b'504') or cp.returncode in (28, 52, 56)
        if (throttled or hiccup) and attempt < 5:
            wait = (120 if throttled else 10) * (attempt + 1)
            print(f'  {urllib.parse.urlsplit(url).netloc} answered {status.decode() or cp.returncode}; '
                  f'retrying in {wait}s', flush=True)
            time.sleep(wait)
            continue
        detail = cp.stderr.decode(errors='replace').strip() or f'HTTP {status.decode(errors="replace")}'
        raise RuntimeError(f'curl {url}: {detail[:300]}')
    raise RuntimeError(f'curl {url}: still throttled')


def api(url: str) -> dict:
    return json.loads(curl(url))


def ph_files(asset_id: str) -> dict:
    return api(f'https://api.polyhaven.com/files/{asset_id}')


def ph_authors(asset_id: str) -> str:
    return ', '.join(api(f'https://api.polyhaven.com/info/{asset_id}')['authors']) or '—'


# ---------------------------------------------------------------------------
# Files
# ---------------------------------------------------------------------------
def md5_of(path: Path) -> str:
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'md5').hexdigest()


def write_atomic(dest: Path, data: bytes) -> None:
    dest.parent.mkdir(parents=True, exist_ok=True)
    part = dest.with_name(dest.name + '.part')
    part.write_bytes(data)
    os.replace(part, dest)


def fetch(url: str, dest: Path, size: int, md5: str | None = None) -> str:
    """Download url → dest unless dest already is exactly that file. Returns 'kept' or 'fetched'."""
    if dest.is_file() and dest.stat().st_size == size and md5 in (None, md5_of(dest)):
        return 'kept'
    dest.parent.mkdir(parents=True, exist_ok=True)
    part = dest.with_name(dest.name + '.part')
    curl(url, part)
    got = part.stat().st_size if part.is_file() else 0
    if got != size or (md5 and md5_of(part) != md5):
        part.unlink(missing_ok=True)
        raise RuntimeError(f'{dest.relative_to(ROOT)}: expected {size} bytes (md5 {md5}), server sent {got}')
    os.replace(part, dest)
    return 'fetched'



def run_jobs(title: str, jobs) -> None:
    jobs = list(jobs)
    with ThreadPoolExecutor(WORKERS) as pool:
        results = list(pool.map(lambda job: (job[0], fetch(*job[1:])), jobs))
    fetched = [label for label, r in results if r == 'fetched']
    for label in fetched:
        print(f'  fetched {label}')
    print(f'{title}: {len(fetched)} fetched, {len(jobs) - len(fetched)} already complete')


# ---------------------------------------------------------------------------
# 1. Architecture textures
# ---------------------------------------------------------------------------
def textures() -> dict[str, str]:
    with ThreadPoolExecutor(WORKERS) as pool:
        files = dict(zip(TEXTURES.values(), pool.map(ph_files, TEXTURES.values())))

    def jobs():
        for base, ph_id in TEXTURES.items():
            for suffix, ph_map in MAPS.items():
                ph_map = DIFFUSE_VARIANT.get(ph_id, ph_map) if suffix == 'diff' else ph_map
                jpg = files[ph_id][ph_map]['2k']['jpg']
                yield f'{base}_{suffix}', jpg['url'], ASSETS / 'tex' / f'{base}_{suffix}.jpg', jpg['size'], jpg['md5']

    run_jobs('textures', jobs())
    # This script owns assets/tex/<base>_<map>.jpg; anything else there is a stale flattened copy.
    keep = {f'{base}_{suffix}.jpg' for base in TEXTURES for suffix in MAPS}
    for stale in (ASSETS / 'tex').glob('*'):
        if stale.is_file() and stale.suffix in ('.jpg', '.part') and stale.name not in keep:
            stale.unlink()
            print(f'  removed stale {stale.name}')
    with ThreadPoolExecutor(WORKERS) as pool:
        authors = dict(zip(TEXTURES, pool.map(ph_authors, TEXTURES.values())))
    return authors


# ---------------------------------------------------------------------------
# 2. Prop textures (1k glTF package)
# ---------------------------------------------------------------------------
def models() -> dict[str, str]:
    dirs = sorted(d for d in (ASSETS / 'models').iterdir() if d.is_dir())
    with ThreadPoolExecutor(WORKERS) as pool:
        files = dict(zip((d.name for d in dirs), pool.map(ph_files, (d.name for d in dirs))))

    def jobs():
        for d in dirs:
            include = files[d.name]['gltf']['1k']['gltf']['include']
            for rel, entry in include.items():
                if rel.startswith('textures/') and rel.endswith('.jpg'):
                    yield f'{d.name}/{rel}', entry['url'], d / rel, entry['size'], entry['md5']

    run_jobs('models', jobs())
    for d in dirs:
        referenced = {img['uri'] for img in json.loads((d / f'{d.name}_1k.gltf').read_text())['images']}
        packaged = {rel for rel in files[d.name]['gltf']['1k']['gltf']['include'] if rel.endswith('.jpg')}
        if referenced - packaged:
            print(f'  note {d.name}: referenced but not in the 1k package: {sorted(referenced - packaged)}')
    with ThreadPoolExecutor(WORKERS) as pool:
        authors = dict(zip((d.name for d in dirs), pool.map(ph_authors, (d.name for d in dirs))))
    return authors


# ---------------------------------------------------------------------------
# 3. Night sky
# ---------------------------------------------------------------------------
def preview_complete() -> bool:
    try:
        with Image.open(HDRI_PREVIEW) as im:
            return im.size == PREVIEW_SIZE
    except OSError:
        return False


def hdri() -> str:
    files = ph_files(HDRI)
    hdr = files['hdri']['2k']['hdr']
    print(f'  {fetch(hdr["url"], HDRI_HDR, hdr["size"], hdr["md5"])} satara_night_2k.hdr')
    # Poly Haven publishes its tonemapped preview only at 8k; the 2k one here is cut from it.
    if not preview_complete():
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / 'tonemapped.jpg'
            curl(files['tonemapped']['url'], src)
            with Image.open(src) as im:
                buf = io.BytesIO()
                im.resize(PREVIEW_SIZE, Image.Resampling.LANCZOS).save(buf, 'JPEG', quality=90, optimize=True)
            write_atomic(HDRI_PREVIEW, buf.getvalue())
            print('  fetched satara_night_2k_tonemapped.jpg')
    return ph_authors(HDRI)


# ---------------------------------------------------------------------------
# 4. Paintings
# ---------------------------------------------------------------------------
def commons_files(titles: list[str], width: int) -> dict[str, dict]:
    """imageinfo per title, its `thumburl` at width (the original itself once width exceeds the file)."""
    query = urllib.parse.urlencode(dict(action='query', titles='|'.join(titles), prop='imageinfo',
                                        iiprop='url|size|extmetadata', iiurlwidth=width, format='json'))
    result = api(f'https://commons.wikimedia.org/w/api.php?{query}')['query']
    renamed = {n['from']: n['to'] for n in result.get('normalized', [])}
    pages = {p['title']: p for p in result['pages'].values()}
    out = {}
    for title in titles:
        page = pages[renamed.get(title, title)]
        if 'imageinfo' not in page:
            raise RuntimeError(f'Wikimedia Commons has no file named {title!r}')
        out[title] = page['imageinfo'][0]
    return out


def to_srgb(im: Image.Image) -> Image.Image:
    im = im.convert('RGB')
    icc = im.info.get('icc_profile')
    if icc:
        profile = ImageCms.ImageCmsProfile(io.BytesIO(icc))
        if 'srgb' not in ImageCms.getProfileDescription(profile).lower():
            im = ImageCms.profileToProfile(im, profile, ImageCms.createProfile('sRGB'), outputMode='RGB')
    return im


def fit_painting(src: Path, dest: Path) -> None:
    im = to_srgb(ImageOps.exif_transpose(Image.open(src)))
    im.thumbnail((ART_EDGE, ART_EDGE), Image.Resampling.LANCZOS)
    for quality in range(ART_QUALITY, 39, -5):
        buf = io.BytesIO()
        im.save(buf, 'JPEG', quality=quality, optimize=True)
        if buf.tell() <= ART_BYTES:
            write_atomic(dest, buf.getvalue())
            return
    raise RuntimeError(f'{dest.name}: still over {ART_BYTES} bytes at JPEG quality 40')


def painting_complete(path: Path) -> bool:
    try:
        with Image.open(path) as im:
            im.verify()
        return path.stat().st_size > 50_000
    except OSError:
        return False


def paintings() -> None:
    todo = [w for w in PAINTINGS if not painting_complete(ASSETS / 'art' / f'{w.id}.jpg')]
    commons = {}
    titles = [w.commons for w in todo if w.commons]
    for width in (COMMONS_WIDTHS if titles else ()):
        # Smallest standard rendition that still covers the long edge.
        for title, info in commons_files(titles, width).items():
            if title not in commons and max(info['thumbwidth'], info['thumbheight']) >= ART_EDGE:
                commons[title] = info
    with tempfile.TemporaryDirectory() as tmp:
        for work in todo:
            if work.commons:
                info = commons[work.commons]
                license_ = info['extmetadata']['LicenseShortName']['value']
                if not any(tag in license_.lower() for tag in PD_LICENSES):
                    raise RuntimeError(f'{work.id}: {work.commons} is {license_!r}, not public domain / CC0')
                url = info['thumburl'].split('?')[0]
            else:
                url = f'https://images.metmuseum.org/CRDImages/{work.met_image}'
            src = Path(tmp) / f'{work.id}.jpg'
            curl(url, src)
            if work.commons:
                time.sleep(2)              # Commons throttles bursts
            fit_painting(src, ASSETS / 'art' / f'{work.id}.jpg')
            with Image.open(ASSETS / 'art' / f'{work.id}.jpg') as im:
                print(f'  fetched {work.id} {im.width}x{im.height} ← {url}')
    print(f'paintings: {len(todo)} fetched, {len(PAINTINGS) - len(todo)} already complete')
    manifest = {'works': [{k: getattr(w, k) for k in ('id', 'title', 'artist', 'year', 'source_url', 'license', 'credit')}
                          for w in PAINTINGS]}
    path = ASSETS / 'art' / 'manifest.json'
    data = (json.dumps(manifest, indent=2, ensure_ascii=False) + '\n').encode()
    if not path.is_file() or path.read_bytes() != data:
        write_atomic(path, data)


# ---------------------------------------------------------------------------
# 5. The keeper's portrait (the owner's own photograph)
# ---------------------------------------------------------------------------
def portrait() -> None:
    dest = ASSETS / 'art' / 'portrait.jpg'
    if not PORTRAIT_SRC.is_file():
        raise RuntimeError(f'portrait source missing: {PORTRAIT_SRC}')
    if not (dest.is_file() and filecmp.cmp(PORTRAIT_SRC, dest, shallow=False)):
        write_atomic(dest, PORTRAIT_SRC.read_bytes())
        print('  fetched portrait')
    print('portrait: complete')


# ---------------------------------------------------------------------------
# 6. Attribution
# ---------------------------------------------------------------------------
def sources(tex_authors: dict[str, str], model_authors: dict[str, str], hdri_authors: str) -> None:
    lines = [
        '# Asset sources', '',
        'Every asset here is CC0 or public domain. Gathered by `tools/fetch_assets.sh`.', '',
        '## Architecture textures', '',
        'Poly Haven, 2k JPG (`_diff`, `_nor_gl`, `_rough`, `_arm`), licence CC0.', '',
        '| Base name | Poly Haven id | Authors | License |', '|---|---|---|---|',
    ]
    for base, ph_id in TEXTURES.items():
        variant = f' (`{DIFFUSE_VARIANT[ph_id]}` colour map)' if ph_id in DIFFUSE_VARIANT else ''
        lines.append(f'| `{base}` | [{ph_id}](https://polyhaven.com/a/{ph_id}){variant} | {tex_authors[base]} | CC0 |')
    lines += [
        '', '## Models', '',
        'Poly Haven, 1k glTF (`assets/models/<id>/`), licence CC0.', '',
        '| Model | Authors | License |', '|---|---|---|',
    ]
    lines += [f'| [{m}](https://polyhaven.com/a/{m}) | {model_authors[m]} | CC0 |' for m in model_authors]
    lines += [
        '', '## Sky', '',
        f'| File | Poly Haven id | Authors | License |', '|---|---|---|---|',
        f'| `env/satara_night_2k.hdr` | [{HDRI}](https://polyhaven.com/a/{HDRI}) | {hdri_authors} | CC0 |',
        '| `env/satara_night_2k_tonemapped.jpg` (2k preview cut from Poly Haven\'s 8k tonemapped JPG) | '
        f'[{HDRI}](https://polyhaven.com/a/{HDRI}) | {hdri_authors} | CC0 |',
        '', '## Paintings', '',
        '`assets/art/<id>.jpg`, long edge 2000 px, JPEG quality 90. All works are public domain; '
        'the Met images are CC0.', '',
        '| Id | Title | Artist | Year | Source | License |', '|---|---|---|---|---|---|',
    ]
    lines += [f'| `{w.id}` | {w.title} | {w.artist} | {w.year} | [{w.credit}]({w.source_url}) | {w.license} |'
              for w in PAINTINGS]
    lines += [
        '', '## Foyer portraits', '',
        '`art/portrait.jpg` is the owner\'s own photograph, copied unchanged from justinwoodring.com.', '',
        '`art/dahlia-portrait.jpg` is Dahlia Alkadi’s graduation photograph, supplied by Justin Woodring for '
        'display in the Atelier. Personal photograph; not covered by the engine’s MIT license.', '',
    ]
    write_atomic(ASSETS / 'SOURCES.md', ('\n'.join(lines)).encode())


# ---------------------------------------------------------------------------
# Contact sheet: every `_diff` and every painting, labelled, ≤ 1800 px wide
# ---------------------------------------------------------------------------
def contact_sheet() -> None:
    cols, tile, label_h, header_h = 6, 300, 24, 36
    font = ImageFont.load_default(size=18)
    items = [(ASSETS / 'tex' / f'{base}_diff.jpg', base) for base in TEXTURES]
    items += [(ASSETS / 'art' / f'{w.id}.jpg', w.id) for w in PAINTINGS] + [(ASSETS / 'art' / 'portrait.jpg', 'portrait')]
    rows = math.ceil(len(items) / cols)
    sheet = Image.new('RGB', (cols * tile, header_h + rows * (tile + label_h)), (24, 20, 18))
    draw = ImageDraw.Draw(sheet)
    draw.text((12, 9), 'Atelier assets: textures (_diff) and paintings', fill=(235, 225, 205), font=font)
    for i, (path, name) in enumerate(items):
        x, y = (i % cols) * tile, header_h + (i // cols) * (tile + label_h)
        with Image.open(path) as im:
            im = ImageOps.contain(im.convert('RGB'), (tile, tile), Image.Resampling.LANCZOS)
            sheet.paste(im, (x + (tile - im.width) // 2, y + (tile - im.height) // 2))
        draw.text((x + 8, y + tile + 2), name, fill=(235, 225, 205), font=font)
    buf = io.BytesIO()
    sheet.save(buf, 'JPEG', quality=85)
    path = ASSETS / '_contact_sheet.jpg'
    if not path.is_file() or path.read_bytes() != buf.getvalue():
        write_atomic(path, buf.getvalue())
        print('  wrote _contact_sheet.jpg')


# ---------------------------------------------------------------------------
# Report
# ---------------------------------------------------------------------------
def report() -> None:
    print('\nREPORT')
    for folder in ('tex', 'models', 'env', 'art'):
        files = [p for p in (ASSETS / folder).rglob('*') if p.is_file()]
        print(f'  assets/{folder}: {len(files)} files, {sum(p.stat().st_size for p in files) / MB:.1f} MB')
    for base in TEXTURES:
        maps = [suffix for suffix in MAPS if (ASSETS / 'tex' / f'{base}_{suffix}.jpg').is_file()]
        print(f'  tex {base} ← {TEXTURES[base]}: {len(maps)}/4 maps')
    for d in sorted((ASSETS / 'models').iterdir()):
        jpgs = len(list((d / 'textures').glob('*.jpg')))
        print(f'  model {d.name}: {jpgs} jpgs')
    hdr = ASSETS / 'env' / 'satara_night_2k.hdr'
    print(f'  hdri: {hdr.stat().st_size / MB:.1f} MB' if hdr.is_file() else '  hdri: MISSING')
    for w in PAINTINGS:
        path = ASSETS / 'art' / f'{w.id}.jpg'
        if path.is_file():
            with Image.open(path) as im:
                print(f'  art {w.id}: {im.width}x{im.height}, {path.stat().st_size // 1024} KB — {w.source_url}')
        else:
            print(f'  art {w.id}: MISSING')


def main() -> None:
    ASSETS.mkdir(exist_ok=True)
    tex_authors = textures()
    model_authors = models()
    hdri_authors = hdri()
    paintings()
    portrait()
    sources(tex_authors, model_authors, hdri_authors)
    contact_sheet()
    report()


if __name__ == '__main__':
    main()
