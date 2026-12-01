#!/usr/bin/env python3
# Arcade / PC report, in game, one folder per stage: from capture runs (PC "_off" and arcade "_on" folders
# of allroutes.sh) and the stages each run went through, every stage takes the run with the most captures
# of it (report_stage_split.py cuts a run by stage), copied as <report>/ingame/<n>-<stage>/{pc,arcade}_f<frame>.jpg.
#   python report_ingame_stages.py <captures folder> <runs file> <report folder> <every> --template time30.jpg [--min-run n]
# runs file: one line per run, "<run name> <STAGE,STAGE,...>" (the run's folders: <name>_off, <name>_on).
import os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ORDER = ['PALM', 'LAKE', 'ALPI', 'CAST', 'FORE', 'DESE', 'CLOU', 'INDU', 'SNOW', 'GHOS', 'TULI', 'METR', 'RUIN', 'CAPE', 'IMPE',
         'BEAC', 'SANF', 'YOSE', 'NIAG', 'SEQU', 'GRAN', 'MACH', 'LASV', 'ALAS', 'AMAZ', 'EAST', 'MAYA', 'PRIN', 'NEWY', 'FLOR']

if __name__ == '__main__':
    caps, runs_file, report, every = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
    tpl = sys.argv[sys.argv.index('--template') + 1]
    best = {}
    for line in open(runs_file):
        p = line.split()
        if len(p) < 2: continue
        name, stages = p[0], p[1]
        off, on = os.path.join(caps, name + '_off'), os.path.join(caps, name + '_on')
        if not (os.path.isdir(off) and os.path.isdir(on)): continue
        out = subprocess.run([sys.executable, '-I', os.path.join(HERE, 'report_stage_split.py'), off, stages, '--template', tpl] + (['--min-run', sys.argv[sys.argv.index('--min-run') + 1]] if '--min-run' in sys.argv else []),
                             capture_output=True, text=True).stdout.split('\n')
        for l in out:
            q = l.split()
            if len(q) != 3 or q[1] == '-1': continue
            st, a, b = q[0], int(q[1]), int(q[2])
            if b - a + 1 > best.get(st, (0,))[0]:
                best[st] = (b - a + 1, name, a, b)
    root = os.path.join(report, 'ingame'); shutil.rmtree(root, ignore_errors=True); os.makedirs(root)
    for k, st in enumerate(ORDER, 1):
        if st not in best:
            print(st, 'not captured'); continue
        n, name, a, b = best[st]
        d = os.path.join(root, '%02d-%s' % (k, st.lower())); os.makedirs(d)
        open(os.path.join(d, 'info.txt'), 'w').write('%s: run %s, captures %d..%d (frames %d..%d, one every %d), MSAA 4x, D3D11; PC = MODELS PC + TEXTURES PC, arcade = MODELS Arcade + TEXTURES Arcade.' % (st, name, a, b, a * every, b * every, every))
        for i in range(a, b + 1):
            for side, folder in (('pc', name + '_off'), ('arcade', name + '_on')):
                src = os.path.join(caps, folder, 'frame-%04d.jpg' % i)
                if os.path.exists(src):
                    shutil.copyfile(src, os.path.join(d, '%s_f%05d.jpg' % (side, i * every)))
        print(st, name, n, 'captures')
