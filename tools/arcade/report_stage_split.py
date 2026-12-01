#!/usr/bin/env python3
# Arcade / PC report, in game: where each stage starts in a capture run, from the race HUD. The runs hold
# the timer (OR2_HOST_TIME_HOLD), so the TIME digits stay on "30" until a checkpoint gives time again:
# a stage starts at the first capture whose TIME digits leave "30" after a run of "30" ones. A capture shows
# the held "30" when its digits' colours match the template's, or when the tens digit's edges match it well
# (the colours change with the sky: sunset stages); runs of --min-run captures or fewer (2: a capture every
# 300 frames; signs hide the digits for longer at every 60) are noise and merged.
#   python report_stage_split.py <capture folder> <stage,stage,...> --template frame.jpg [--min-run 2]
# Prints "<stage> <first capture index> <last capture index>" per stage (the first stage from index 0).
import os, sys
import numpy as np
from PIL import Image

BOX = (0.457, 0.125, 0.594, 0.236)   # the TIME digits, as fractions of the frame (2560x1440: 1170,180..1520,340)
TENS = (0.457, 0.125, 0.525, 0.236)  # the tens digit only

def crop(im, box, size):
    w, h = im.size
    return im.crop((int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h))).resize(size)

def masks(path):
    im = Image.open(path).convert('RGB')
    a = np.asarray(crop(im, BOX, (175, 80)), dtype=np.int16)
    colour = (a[..., 0] > 170) & (a[..., 1] > 110) & (a[..., 2] < 110)   # the digits' yellow / orange
    g = np.asarray(crop(im.convert('L'), TENS, (88, 80)), dtype=np.float32)
    edge = (np.abs(np.diff(g, axis=0))[:, :-1] + np.abs(np.diff(g, axis=1))[:-1, :]) > 60
    return colour, edge

def iou(m, t):
    return (m & t).sum() / max(1, (m | t).sum())

def runs_of(flags):
    out, i = [], 0
    while i < len(flags):
        j = i
        while j < len(flags) and flags[j] == flags[i]: j += 1
        out.append((i, j)); i = j
    return out

if __name__ == '__main__':
    folder, stages = sys.argv[1], sys.argv[2].split(',')
    files = sorted(f for f in os.listdir(folder) if f.startswith('frame-') and f.endswith(('.jpg', '.ppm')))
    tc, te = masks(sys.argv[sys.argv.index('--template') + 1])
    min_run = int(sys.argv[sys.argv.index('--min-run') + 1]) if '--min-run' in sys.argv else 2
    ms = [masks(os.path.join(folder, f)) for f in files]
    held = [iou(c, tc) > 0.88 or iou(e, te) > 0.7 for c, e in ms]
    # the race end: from the first of three captures in a row without the TIME digits (goal, results)
    first = held.index(True) if True in held else 0
    end = len(files)
    for i in range(first, len(ms) - 2):
        if all(ms[j][0].mean() < 0.01 and iou(ms[j][1], te) < 0.08 for j in range(i, i + 3)):
            end = i; break
    held = held[:end]
    changed = True
    while changed:
        changed = False
        rs = runs_of(held)
        for k in range(1, len(rs) - 1):
            a, b = rs[k]
            if b - a <= min_run:
                held[a:b] = [not held[a]] * (b - a); changed = True; break
    starts = [0]
    for i in range(1, end):
        if held[i - 1] and not held[i] and i > starts[-1] + 5: starts.append(i)
    idx = lambda f: int(f.split('-')[1].split('.')[0])
    for k, st in enumerate(stages):
        a = starts[k] if k < len(starts) else None
        b = (starts[k + 1] - 1) if k + 1 < len(starts) else end - 1
        print(st, idx(files[a]) if a is not None else -1, idx(files[b]) if a is not None else -1)
