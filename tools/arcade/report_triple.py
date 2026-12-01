#!/usr/bin/env python3
# Arcade / PC / Lindbergh report: per stage, the Lindbergh captures (work/lindbergh/stage.py, the real arcade
# game) lined up with the PC captures of the same place (report_ingame_stages.py folders: pc_f*.jpg = PC
# models and textures, arcade_f*.jpg = the port with the arcade ones), then sheets of rows
#   port with arcade data | PC | Lindbergh
# The place is found from the pictures: the scenery band (between the HUD and the car), grey, the 16:9 PC
# frame cut to the arcade's 5:3, 64x24, its gradients normalised (the lighting differs); a monotonic
# alignment (dynamic time warping) of the Lindbergh sequence on the port's arcade captures, both driven
# from the stage start, at their own speeds.
#   python report_triple.py <ingame folder> <lindbergh folder> <out folder> [--every 5] [--rows 6] [--only stage] [--lb-start 3900]
# <ingame folder>/<nn>-<stage>/, <lindbergh folder>/<stage>/frame-*.jpg; out: <out>/<nn>-<stage>/sheet-NN.jpg
# and match.txt (Lindbergh capture, port capture, distance).
import os, sys
import numpy as np
from PIL import Image, ImageDraw

BAND = (0.22, 0.62)   # rows kept, as fractions of the height
SIZE = (64, 24)

def feature(path, aspect):
    im = Image.open(path).convert('L')
    w, h = im.size
    cw = min(w, int(round(h * aspect)))   # the 5:3 middle of a wider frame
    x0 = (w - cw) // 2
    im = im.crop((x0, int(BAND[0] * h), x0 + cw, int(BAND[1] * h))).resize(SIZE, Image.BILINEAR)
    a = np.asarray(im, dtype=np.float32)
    g = np.concatenate([np.diff(a, axis=0)[:, :-1].ravel(), np.diff(a, axis=1)[:-1, :].ravel()])
    g -= g.mean()
    return g / (np.linalg.norm(g) + 1e-6)

def align(dist):
    """The monotonic path through dist (n x m) of least total cost from (0, 0) to (n-1, any): for each row,
    the column it matches (steps: next row same column, next row later columns up to 4 ahead)."""
    n, m = dist.shape
    cost = np.full((n, m), np.inf); back = np.zeros((n, m), dtype=np.int64)
    cost[0, :max(1, m // 10)] = dist[0, :max(1, m // 10)]   # the starts may differ a little
    for i in range(1, n):
        for j in range(m):
            lo = max(0, j - 4)
            k = lo + int(np.argmin(cost[i - 1, lo:j + 1]))
            cost[i, j] = cost[i - 1, k] + dist[i, j]; back[i, j] = k
    j = int(np.argmin(cost[-1])); path = [j]
    for i in range(n - 1, 0, -1):
        j = int(back[i, j]); path.append(j)
    return path[::-1]

def labelled(path, text, w):
    im = Image.open(path).convert('RGB')
    im = im.resize((w, w * im.height // im.width))
    d = ImageDraw.Draw(im); d.rectangle((0, 0, w, 18), fill=(0, 0, 0)); d.text((5, 3), text, fill=(255, 255, 0))
    return im

if __name__ == '__main__':
    ingame, lb, out = sys.argv[1:4]
    every = int(sys.argv[sys.argv.index('--every') + 1]) if '--every' in sys.argv else 5
    rows = int(sys.argv[sys.argv.index('--rows') + 1]) if '--rows' in sys.argv else 6
    only = sys.argv[sys.argv.index('--only') + 1] if '--only' in sys.argv else None
    # the frame the Lindbergh race starts at (stage.py RACE + 100: 3900 with the Dino chosen, 3400 for the F50 runs)
    lb_start = int(sys.argv[sys.argv.index('--lb-start') + 1]) if '--lb-start' in sys.argv else 3900
    W = 640; H = W * 3 // 5
    for d in sorted(os.listdir(ingame)):
        stage = d.split('-', 1)[-1]
        if only and stage != only: continue
        sd, ld = os.path.join(ingame, d), os.path.join(lb, stage)
        if not os.path.isdir(sd) or not os.path.isdir(ld): continue
        arc = sorted(f for f in os.listdir(sd) if f.startswith('arcade_f'))
        pcs = {f[len('arcade_'):]: f for f in arc if os.path.exists(os.path.join(sd, 'pc_' + f[len('arcade_'):]))}
        arc = [f for f in arc if f[len('arcade_'):] in pcs]
        lbs = sorted(f for f in os.listdir(ld) if f.startswith('frame-') and f.endswith('.jpg'))
        # the Lindbergh race: from the capture its run's dump frame names (OR2LB_STAGES, stage.py: race start + 100)
        lbs = lbs[lb_start // 60 - 2:]
        if len(arc) < 5 or len(lbs) < 5: continue
        A = np.stack([feature(os.path.join(sd, f), 5 / 3) for f in arc])
        L = np.stack([feature(os.path.join(ld, f), 5 / 3) for f in lbs])
        dist = 1.0 - L @ A.T
        path = align(dist)
        od = os.path.join(out, d); os.makedirs(od, exist_ok=True)
        with open(os.path.join(od, 'match.txt'), 'w') as f:
            f.write('lindbergh port distance\n')
            for i, j in enumerate(path): f.write('%s %s %.3f\n' % (lbs[i], arc[j], dist[i, j]))
        picks = list(range(0, len(lbs), every))
        for s in range(0, len(picks), rows):
            part = picks[s:s + rows]
            sheet = Image.new('RGB', (3 * W, len(part) * H), (0, 0, 0))
            for r, i in enumerate(part):
                j = path[i]; fa = arc[j]; fp = 'pc_' + fa[len('arcade_'):]
                for c, (p, t) in enumerate(((os.path.join(sd, fa), '1. port, arcade data  %s' % fa[len('arcade_'):-4]),
                                            (os.path.join(sd, fp), '2. PC  %s' % fa[len('arcade_'):-4]),
                                            (os.path.join(ld, lbs[i]), '3. Lindbergh  %s  (match %.2f)' % (lbs[i][:-4], dist[i, j])))):
                    im = labelled(p, t, W)
                    y0 = (im.height - H) // 2 if im.height > H else 0
                    sheet.paste(im.crop((0, y0, W, y0 + H)) if im.height > H else im, (c * W, r * H))
            sheet.save(os.path.join(od, 'sheet-%02d.jpg' % (s // rows + 1)), quality=88)
        print(stage, len(lbs), 'Lindbergh', len(arc), 'port captures, mean distance %.3f' % float(np.mean([dist[i, j] for i, j in enumerate(path)])))
