#!/usr/bin/env python3
# Arcade textures, the whole chain in one command (see README.md):
#   python make_arcade.py --pc <PC game folder> --arcade <Lindbergh or2g/disk0/Jennifer/data> [--work <folder>]
#                         [--table <arcade_texture_table.inc>] [--review]
# 1 extract_3d.py    the PC 3D textures            -> <work>/pc3d
# 2 arcade_match.py  match them to the arcade's     -> <work>/arcade/match.csv
# 3 arcade_verify.py check the larger matches       -> <work>/arcade/verified.csv
# 4 arcade_alpha.py  same pictures, other alpha     -> verified.csv
# 5 arcade_pack.py   the DDS pack (+ the C++ table) -> <work>/arcade-pack/textures/arcade
# --review: also arcade_dirs.py (side-by-side folders to check by eye) -> <work>/arcade/review
import argparse, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
a = argparse.ArgumentParser(description='Arcade (OutRun 2 SP SDX) textures for the PC port')
a.add_argument('--pc', required=True, help='the PC game folder (OutRun 2006: Coast 2 Coast)')
a.add_argument('--arcade', required=True, help='the Lindbergh data folder (or2g/disk0/Jennifer/data)')
a.add_argument('--work', default='arcade-work', help='output folder (default ./arcade-work)')
a.add_argument('--table', help='also write the game\'s table (src/enhancements/arcade_texture_table.inc)')
a.add_argument('--review', action='store_true', help='also the review folders')
a.add_argument('--far', choices=('sharp', 'arcade'), default='sharp',
               help='distant scenery: the largest copy (sharp) or the arcade\'s own distant copy (arcade)')
o = a.parse_args()
env = dict(os.environ, OR2_PC_GAME=os.path.abspath(o.pc), OR2_ARCADE_DATA=os.path.abspath(o.arcade),
           OR2_ARCADE_WORK=os.path.abspath(o.work), OR2_ARCADE_FAR=o.far)
steps = [['extract_3d.py'], ['arcade_match.py'], ['arcade_verify.py'], ['arcade_alpha.py'],
         ['arcade_pack.py'] + (['--table', os.path.abspath(o.table)] if o.table else [])]
if o.review:
    steps.append(['arcade_dirs.py'])
for s in steps:
    print('==', ' '.join(s), flush=True)
    r = subprocess.run([sys.executable, '-I', os.path.join(HERE, s[0])] + s[1:], env=env)
    if r.returncode:
        raise SystemExit('%s failed (%d)' % (s[0], r.returncode))
print('done:', os.path.join(os.path.abspath(o.work), 'arcade-pack' + ('' if o.far == 'sharp' else '-far'), 'textures', 'arcade'))
