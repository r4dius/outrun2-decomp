#!/usr/bin/env python3
# Arcade / PC report, in game: the frames of an off (PC) and an on (arcade) capture run taken at the same
# instants (arcade-flip.sh, fixed clock; PPM or JPEG frames) as JPEG pairs in <report>/ingame/<name>/{pc,arcade}_f<frame>.jpg.
#   python report_ingame.py <off folder> <on folder> <report folder> <name> <every> [--from k] [--info text]
import os, shutil, sys
from PIL import Image

if __name__ == '__main__':
    off, on, report, name, every = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], int(sys.argv[5])
    opt = lambda k, d: sys.argv[sys.argv.index(k) + 1] if k in sys.argv else d
    start = int(opt('--from', '0')); info = opt('--info', '')
    out = os.path.join(report, 'ingame', name); os.makedirs(out, exist_ok=True)
    if info:
        open(os.path.join(out, 'info.txt'), 'w').write(info)
    n = 0
    for f in sorted(os.listdir(off)):
        if not f.endswith(('.ppm', '.jpg')):
            continue
        k = int(f.split('-')[1].split('.')[0])
        if k < start or not os.path.exists(os.path.join(on, f)):
            continue
        for side, src in (('pc', off), ('arcade', on)):
            dst = os.path.join(out, '%s_f%05d.jpg' % (side, k * every))
            if f.endswith('.jpg'):
                shutil.copyfile(os.path.join(src, f), dst)   # already high-quality JPEG (ppm_to_jpg.py)
            else:
                Image.open(os.path.join(src, f)).convert('RGB').save(dst, quality=95, subsampling=0)
        n += 1
    print(name, n, 'pairs')
