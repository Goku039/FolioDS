"""Check Classic English button labels on disposable media at both display sizes."""
import argparse
import os
from pathlib import Path
import subprocess as sp
import tempfile

from PIL import Image


def routes():
    yield 'home nds;press start;wait 700;shot settings;press r;wait 700;shot tab'
    for i in range(8):
        yield ('home nds;press start;wait 700;'+('press r;wait 700;' if i>=4 else '')
               +'press right;wait 250;'*(i%4)+f'press a;wait 700;shot group{i}')
    yield ('home nds;press start;row Recovery folio_diagnose;frame;shot diag;press right;shot recovery;'
           'row Nintendo DS nds_emulator;frame;shot nds;row System language;frame;shot lang')
    yield ('row Network network;press a;wait 350;shot wifi;press b;press b;press b;row Recovery folio_check;shot device;'
           'press r;shot power;press l;row System folio_files;shot system')
    yield ('setupat name;shot keyboard;'
           'setupat color;shot color;setupat date;shot date;setupat time;shot time;setupat birthday;shot birthday')
    yield ('lib nds 0;wait 800;shot library;press x;wait 1;wait 500;shot open;press right;wait 1;wait 350;shot chip;'
           'press down;wait 1;wait 300;shot u1;press a;wait 250;shot options')
    yield 'wait 650;frame;touch 1 180 230;frame;shot chat'
    second='wait 650;frame;touch 1 600 450;frame;'
    third=second+'touch 1 590 230;frame;'
    yield second+'press a;shot play;press b;frame;touch 1 180 230;frame;shot tracker'
    yield second+'touch 1 420 230;frame;shot calendar'
    yield second+'touch 1 300 350;frame;shot puzzle;touch 1 530 30;frame;shot tutorial'
    yield second+'press a;frame;press x;frame;shot switcher'
    yield third+'press a;wait 500;shot review;press b;frame;press down;press a;frame;shot music;press b;frame;press right;press a;frame;shot studio'
    yield third+'press down;press down;press a;frame;shot hall'


def run(binary,theme,root,width):
    repo = Path(__file__).resolve().parents[2]
    for path in ('roms/nds','data','run'):
        (root/path).mkdir(parents=True,exist_ok=True)
    (root/'roms/nds/Alpine.nds').write_bytes(bytes(512))
    for script in routes():
        sp.run([binary,'--headless',str(root/f'{width}-'),'--size',f'{width}x{width*3//4}',
                '--assets',repo/'ui/assets/rnds','--banana',repo/'ui/assets/banana',
                '--systems',repo/'system/rootfs/etc/banana/systems.conf',
                '--roms',root/'roms','--data',root/'data','--theme',theme,'--script',script],
               env=dict(os.environ,BANANA_BOARD='rgds-plus',BANANA_RUN=str(root/'run'),
                        BANANA_ROOT=str(root),BANANA_DS_ROOT=str(root),BANANA_WIFI='/bin/false',FOLIO_TF2=str(root)),
               check=True, timeout=60, stdout=sp.DEVNULL)


# Each entry describes the y centre and horizontal ink windows for a
# button and its label in 640x480 layout units. Exclude panel borders.
back = [(124, 156, 161, 235), (409, 442, 446, 510)]
home = [(134, 168, 171, 225), back[1]]
confirm = [back[0], (402, 435, 439, 519)]
checks = {
    'settings': [(30, [(546,579,486,542)]), (450, home)],
    'wifi': [(29.5, [(480,514,518,600)]), (450.5, [(62,96,99,175)])],
    'tab': [(30, [(63,98,100,131)]), (450, home)],
    'keyboard': [(452.5, [(133,166,170,226), (415,448,452,504)])],
    'chat': [(452.5, [(141,175,178,220), (421,455,458,500)])],
    'group3': [(452.5, [(127,160,164,232), confirm[1]])],
    'options': [(448.5, [(66,99,103,152), (480,514,517,580)])],
    'library': [(450, [(40,72,78,121), (200,233,239,280), (348,381,387,452), (521,555,560,600)])],
    'music': [(450, [(49,81,88,134), (224,256,263,306), (417,449,455,573)])],
    'studio': [(450, [(36,68,74,118), (184,216,222,264), (332,364,371,440), (511,543,549,600)])],
    'hall': [(450, [(122,154,161,207), (427,459,466,525)])],
}
for i in (0,1,2,4,5,6,7):
    checks[f'group{i}'] = [(450, back)]
for name in ('color','date','time','birthday'):
    checks[name] = [(452.5, confirm)]
for name in ('diag','recovery','nds','lang','system','device','power'):
    checks[name] = [(452.5, back)]

def check(root, width):
    scale = width / 640
    results = []
    def center(y, left, right, white=False):
        rect = tuple(round(v*scale) for v in (left, y-17, right, y+17))
        patch = im.crop(rect)
        bounds = patch.point(lambda v: 255 if (v>220 if white else v<85) else 0).getbbox()
        if not bounds or bounds[3]-bounds[1] < 7*scale:
            raise AssertionError(f'{name} missing ink in {rect} at {width}')
        return rect[1]+(bounds[1]+bounds[3])/2

    for name, rows in checks.items():
        im = Image.open(root/f'{width}-{name}-bot.png').convert('L')
        for y, pairs in rows:
            for a,b,c,d in pairs:
                key = center(y,a,b)
                label = center(y,c,d)
                results.append((name, a, label-key, key-y*scale))
    # The cartridge legend has light captions beside dark keys on the upper panel.
    for name in ('open','chip','u1'):
        im = Image.open(root/f'{width}-{name}-top.png').convert('L')
        for x in (418,540):
            key = center(461,x-16,x+16)
            label = center(461,x+18,x+90,True)
            results.append((name,x,label-key,key-461*scale))
    # Plain text buttons have no disk. Check against their own panel centre.
    for name in ('play','tracker','calendar','review'):
        im = Image.open(root/f'{width}-{name}-bot.png').convert('L')
        cy = 444 if name == 'review' else 450
        for a,b in ([(26,145),(180,415),(452,615)] if name=='review' else [(23,135),(182,297),(344,454),(511,615)]):
            results.append((name,a,center(cy,a,b)-cy*scale,0))
    for name, y, windows in (
            ('puzzle', 30, [(452,615)]), ('puzzle', 444, [(22,150),(182,360),(392,618)]),
            ('tutorial', 444, [(158,482)]), ('switcher', 444, [(22,150)]),
            ('switcher', 27, [(290,426)]), ('play', 27, [(253,444)]),
            ('review', 110, [(40,145),(496,598)]), ('review', 240, [(25,74),(566,615)])):
        im = Image.open(root/f'{width}-{name}-bot.png').convert('L')
        for a,b in windows:
            results.append((name,a,center(y,a,b)-y*scale,0))
    return results



# Control rectangles are (centre x, centre y, width) in DS layout units.
# Measure the whole visible legend, including the disk, against its own
# panel. Keep left-aligned titles and scrolling text out of this check.
def panels(name):
    if name == 'settings': yield 535,30,150
    if name == 'tab': yield 95,30,150
    if name == 'wifi':
        yield 534,29.5,180
        yield 119,450.5,194
    elif name == 'library':
        for x in (80,240,400,560): yield x,450,150
    elif name == 'options':
        for x in (109,531): yield x,448.5,182
    elif name == 'music':
        for x,w in ((91,162),(265,162),(494,272)): yield x,450,w
    elif name == 'studio':
        for x,w in ((77.5,135),(224.5,135),(387,168),(556.5,147)): yield x,450,w
    elif name == 'hall':
        for x in (164,476): yield x,450,242
    elif name in checks:
        for x in (180,460): yield x,checks[name][-1][0],200
    elif name in ('play','calendar','tracker'):
        for x,w in ((78,132),(237,160),(402.5,145),(558,140)): yield x,450,w
        if name == 'play': yield 348,27,208
    elif name == 'puzzle':
        yield 533.5,30,183
        yield 541,102,162
        for x,w in ((86,148),(270.5,199),(505,246)): yield x,444,w
    elif name == 'tutorial':
        yield 320,444,344
    elif name == 'switcher':
        yield 357.5,27,157
        yield 86,444,148
    elif name == 'review':
        for x,w in ((86,148),(299,256),(533,190)): yield x,444,w
        for x in (93,547): yield x,110,128
        for x in (49.5,590.5): yield x,240,67


def measure(im, x, y, w):
    scale = im.width/640
    left,top,right,bottom = [round(v*scale) for v in (x-w/2+5,y-17,x+w/2-5,y+17)]
    ink=im.crop((left,top,right,bottom)).point(lambda v: 255 if v<85 else 0)
    box=ink.getbbox()
    if not box or box[3]-box[1]<7*scale:
        raise AssertionError(f'Missing control at {x},{y}')
    return left+(box[0]+box[2])/2-x*scale,top+(box[1]+box[3])/2-y*scale


def key_letter(im,x,y,w):
    # The A/B/X/Y legends have a separate dark circle. Find its left edge,
    # then measure the light glyph inside the circle, excluding the rim.
    s=im.width/640
    left=round((x-w/2+5)*s)
    top=round((y-17)*s)
    tile=im.crop((left,top,round((x+w/2-5)*s),round((y+17)*s)))
    ink=tile.point(lambda v: 255 if v<85 else 0)
    l=ink.getbbox()[0]
    disk=ink.crop((l,0,l+round(34*s),tile.height)).getbbox()
    if not disk or not 28*s <= disk[2] <= 32*s or not 28*s <= disk[3]-disk[1] <= 32*s:
        raise AssertionError(f'Malformed key at {x},{y}')
    _,b,c,d=disk
    inset=round(5*s)
    glyph=tile.crop((l+inset,b+inset,l+c-inset,d-inset)).point(lambda v: 255 if v>200 else 0).getbbox()
    if not glyph or glyph[2]-glyph[0]<8*s or glyph[3]-glyph[1]<12*s:
        raise AssertionError(f'No key letter at {x},{y}')
    return (glyph[0]+glyph[2]+2*inset-c)/2,(glyph[1]+glyph[3]+2*inset-(d-b))/2


def check_controls(root, width):
    errors = []
    count = keys = views = 0
    # Text advance includes side bearings. Allow two layout pixels and
    # half a raster pixel horizontally, one device pixel vertically.
    xlimit = 2*width/640 + .5
    for name in sorted(set(checks) | {'play','tracker','calendar','review','puzzle','tutorial','switcher'}):
        with Image.open(root/f'{width}-{name}-bot.png') as source:
            im = source.convert('L')
        if im.size != (width, width*3//4):
            raise AssertionError(f'{name}: wrong panel size {im.size}')
        views += 1
        for x,y,w in panels(name):
            dx,dy = measure(im,x,y,w)
            if abs(dx)>xlimit or abs(dy)>1:
                errors.append(f'{name} control {x},{y} off centre by {dx:g},{dy:g}px')
            count += 1
            if name in ('music','studio','hall','library'):
                dx,dy = key_letter(im,x,y,w)
                if abs(dx)>.5 or abs(dy)>.5:
                    errors.append(f'{name} key {x},{y} off centre by {dx:g},{dy:g}px')
                keys += 1
    if errors:
        raise AssertionError(f'{width}: ' + '\n'.join(errors))
    if count < 93 or keys < 13:
        raise AssertionError('Incomplete control coverage')
    print(f'{width}: checked both axes on {count} controls and {keys} key letters in {views} views')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('theme', type=Path, help='Regenerated Classic folio-blue.json')
    args = parser.parse_args()
    failures = []
    for width in (640, 1024):
        with tempfile.TemporaryDirectory(prefix='folio-alignment-') as tmp:
            root = Path(tmp)
            run(args.binary.resolve(), args.theme.resolve(), root, width)
            check_controls(root, width)
            results = check(root, width)
        for name, x, delta, offset in results:
            # Device pixels, even at 1.6x. Independently rounded edges can differ by one.
            if abs(delta) > 1 or abs(offset) > 1:
                failures.append(f'{width} {name} x={x} label error {delta:g}px, key error {offset:g}px')
        print(f'{width}x{width*3//4} checked {len(results)} labels across {len(set(r[0] for r in results))} views')
    if failures:
        raise SystemExit('\n'.join(failures))


if __name__ == '__main__':
    main()
