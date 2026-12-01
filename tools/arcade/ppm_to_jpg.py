#!/usr/bin/env python3
# Capture folders as high-quality JPEG (quality 95, 4:4:4): every *.ppm (or the Lindbergh loader's *.bmp,
# work/lindbergh/or2capture.c) under the given folders becomes
# a .jpg of the same name, the source is removed once the JPEG is written and reads back.
#   python ppm_to_jpg.py <folder>... [--skip substring]
import os, sys
from PIL import Image

if __name__ == '__main__':
    args = sys.argv[1:]; skip = [args[i + 1] for i, a in enumerate(args) if a == '--skip']
    folders = [a for i, a in enumerate(args) if a != '--skip' and (i == 0 or args[i - 1] != '--skip')]
    done = 0; freed = 0
    for top in folders:
        for root, _, files in os.walk(top):
            if any(s in root for s in skip): continue
            for f in sorted(files):
                if not f.endswith(('.ppm', '.bmp')): continue
                src = os.path.join(root, f); dst = src[:-4] + '.jpg'
                Image.open(src).convert('RGB').save(dst, quality=95, subsampling=0)
                Image.open(dst).verify()
                freed += os.path.getsize(src) - os.path.getsize(dst); os.remove(src); done += 1
    print(done, 'converted, %.1f GB freed' % (freed / 1e9))
