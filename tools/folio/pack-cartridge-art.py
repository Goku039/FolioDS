"""Build a portable Folio DS cartridge folder from local scans. No network or game files."""
import argparse
from collections import defaultdict
from pathlib import Path
import re
import shutil
import tempfile
from PIL import Image


def pack(sources, target, index):
    names = defaultdict(set)
    for code, name in re.findall(r'\{"([A-Z0-9]{4})","([^"]+)"\}', index.read_text()):
        names[name.lower()].add(code)
    folder = target / 'Folio' / 'Cartridge Art'
    folder.mkdir(parents=True, exist_ok=True)
    existing = {p.stem.upper() for p in folder.iterdir() if p.suffix.lower() in ('.png','.jpg','.jpeg')}
    saved = skipped = 0
    for source in sources:
        if not source.is_dir():
            raise ValueError(f'Expected a folder of cartridge fronts: {source}')
        for path in sorted(source.iterdir()):
            if path.is_symlink() or not path.is_file() or path.suffix.lower() not in ('.png','.jpg','.jpeg'):
                continue
            codes = names.get(path.name.lower(), set())
            if re.fullmatch('[A-Z0-9]{4}', path.stem.upper()):
                codes = {path.stem.upper()} - {'AAAA','PASS'}
            if not codes:
                skipped += 1
                continue
            try:
                if not 32 <= path.stat().st_size <= 4*1024**2:
                    raise ValueError
                with Image.open(path, formats=['JPEG','PNG']) as im:
                    w,h = im.size
                    if not (120 <= min(w,h) and max(w,h) <= 2048 and 82*h <= 100*w <= 103*h):
                        raise ValueError
                    im.load()
                    ext = '.png' if im.format == 'PNG' else '.jpg'
            except (OSError, ValueError, Image.DecompressionBombError):
                skipped += 1
                continue
            for code in sorted(codes-existing):
                dest = folder / (code+ext)
                # Never replace a chosen front, including one with a different extension.
                with tempfile.NamedTemporaryFile(dir=folder, delete=False) as tmp:
                    staging = Path(tmp.name)
                try:
                    shutil.copyfile(path, staging)
                    if not dest.exists():
                        staging.rename(dest)
                        saved += 1
                        existing.add(code)
                finally:
                    staging.unlink(missing_ok=True)
    return saved, skipped


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('target', type=Path, help='Output root for Folio/Cartridge Art')
    ap.add_argument('sources', type=Path, nargs='+', help='Folders of code-named cartridge fronts or original LaunchBox image IDs')
    args = ap.parse_args()
    index = Path(__file__).with_name('folio_fronts.inc')
    if not index.is_file():
        index = Path(__file__).resolve().parents[2]/'ui/src/folio_fronts.inc'
    added, rejected = pack(args.sources, args.target, index)
    print(f'{added} new fronts, {rejected} unsupported or invalid files. Kept existing choices.')
