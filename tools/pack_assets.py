#!/usr/bin/env python3
"""pack_assets.py — makes the shipped assets/ from the originals in assets_src/:
  textures   the house sets the materials name (src/materials.cpp), re-encoded to a download budget:
             hero sets 2048 albedo / 1024 normal and arm; every other set 1024 / 512
  models     only the directories the world places (MODEL_DIRS in src/world.h), textures at 1024
  art        the paintings, long side 1600
  docs       the documents, PNG → JPEG at 1800 px
  env, bake  copied
Re-run after fetching originals or changing a hero set. Idempotent: a second run rewrites the same bytes.
  python3 tools/pack_assets.py            # pack
  python3 tools/pack_assets.py --model NAME  # pack just one model from assets_src/models/NAME
  python3 tools/pack_assets.py --report   # sizes only
"""
import fnmatch, pathlib, re, shutil, sys
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC, DST = ROOT / "assets_src", ROOT / "assets"
HERO = {"marble_white", "marble_dark", "parquet", "walnut", "walnut_dark", "wood_floor", "velvet", "lacquer"}
QUALITY = 80

def refs(path, pattern):
    return sorted(set(re.findall(pattern, path.read_text())))

def save_image(im: Image.Image, out: pathlib.Path, max_px: int, q=QUALITY):
    if max(im.size) > max_px:
        s = max_px / max(im.size)
        im = im.resize((max(1, round(im.width*s)), max(1, round(im.height*s))), Image.LANCZOS)
    out.parent.mkdir(parents=True, exist_ok=True)
    if out.suffix.lower() == ".png":
        im.save(out, "PNG", optimize=True)
    else:
        im.convert("RGB").save(out, "JPEG", quality=q, optimize=True, progressive=False, subsampling=0 if "nor_gl" in out.name else 2)

def pack_textures():
    used = refs(ROOT / "src/materials.cpp", r'"tex/([a-z_0-9]+\.jpg)"')
    total = 0
    for name in used:
        src = SRC / "tex" / name
        if not src.exists():
            print("missing", src); continue
        base = name.rsplit("_", 1)[0]
        px = 2048 if base in HERO else 1024
        if name.endswith(("nor_gl.jpg", "arm.jpg", "rough.jpg")):
            px = px // 2
        out = DST / "tex" / name
        with Image.open(src) as im:
            save_image(im, out, px)
        total += out.stat().st_size
    print(f"textures: {len(used)} files, {total/1048576:.1f} MB")

def pack_models(used):
    total = 0
    for d in used:
        if not (SRC / "models" / d / f"{d}_1k.gltf").is_file():
            sys.exit(f"models: expected assets_src/models/{d}/{d}_1k.gltf")
        for f in (SRC / "models" / d).rglob("*"):
            if not f.is_file(): continue
            out = DST / "models" / d / f.relative_to(SRC / "models" / d)
            out.parent.mkdir(parents=True, exist_ok=True)
            if f.suffix.lower() in (".jpg", ".jpeg", ".png"):
                with Image.open(f) as im:
                    save_image(im, out, 1024)
            else:
                shutil.copyfile(f, out)
            total += out.stat().st_size
    print(f"models: {len(used)} placed, {total/1048576:.1f} MB")

def pack_images(sub, px, q, to_jpg=False):
    total = 0
    for f in (SRC / sub).glob("*"):
        if f.suffix.lower() not in (".jpg", ".png", ".jpeg"): continue
        out = DST / sub / (f.stem + ".jpg" if to_jpg else f.name)
        with Image.open(f) as im:
            save_image(im, out, px, q)
        total += out.stat().st_size
    for f in (SRC / sub).glob("*.json"):
        (DST / sub).mkdir(parents=True, exist_ok=True)
        shutil.copyfile(f, DST / sub / f.name)
    print(f"{sub}: {total/1048576:.1f} MB")

def copy(sub, only=None):
    """copies a directory as is; `only` is a filename filter (fnmatch)"""
    if not (SRC / sub).exists(): return
    for f in (SRC / sub).rglob("*"):
        if not f.is_file() or (only and not fnmatch.fnmatch(f.name, only)): continue
        out = DST / sub / f.relative_to(SRC / sub)
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(f, out)

def report():
    for sub in sorted(DST.iterdir()):
        if sub.is_dir():
            n = sum(f.stat().st_size for f in sub.rglob("*") if f.is_file())
            print(f"{n/1048576:7.1f} MB  {sub.name}")

if __name__ == "__main__":
    args = sys.argv[1:]
    if args == ["--report"]:
        report(); sys.exit(0)
    if len(args) == 2 and args[0] == "--model" and re.fullmatch(r"[A-Za-z0-9_-]+", args[1]):
        pack_models([args[1]]); sys.exit(0)
    if args:
        sys.exit("usage: pack_assets.py [--report | --model NAME]")
    if not SRC.exists():
        sys.exit("assets_src/ not found: the originals live there; run tools/fetch_assets.sh first")
    dirs = refs(ROOT / "src/world.h", r'"([A-Za-z0-9_-]+)"')
    pack_textures(); pack_models([d for d in dirs if (SRC / "models" / d).is_dir()])
    pack_images("art", 1600, 82); pack_images("docs", 1800, 92, to_jpg=True)
    copy("env", "*.hdr"); copy("bake"); copy("tex", "atlas.*")
    for f in SRC.glob("*.md"):
        shutil.copyfile(f, DST / f.name)
    report()
