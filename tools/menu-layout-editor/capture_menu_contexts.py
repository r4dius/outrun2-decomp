"""Capture complete menu backgrounds and exact native sprite poses for the editor.

Requires the development Windows build. All annotated SPRANI lettering is omitted
for these captures; the editor replays only those labels over the untouched scene.
The fixed gameplay executable, capture lock, and save restoration are shared with
the font comparison campaign. No game installation or source asset is modified.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import time

import capture_font_menus as menus
from lettering import Lettering

ROOT = menus.ROOT
OUTPUT = ROOT / 'work/menu-layout-editor/game-contexts'
SCRATCH = ROOT / 'work/menu-layout-editor/context-capture'
# Retired captures go to an external folder the user empties (OR2_CLEANUP_DIR overrides it).
CLEANUP = Path(os.environ.get('OR2_CLEANUP_DIR', Path.home() / 'Documents/outrun2-decomp-a-supprimer'))


def retire(path):
    if not path.exists():
        return
    if path.is_symlink() or path.is_junction() or any(p.is_symlink() or p.is_junction() for p in path.rglob('*')):
        raise RuntimeError('Inspect intermediate link targets before retiring ' + str(path))
    CLEANUP.mkdir(parents=True, exist_ok=True)
    destination = CLEANUP / (path.name + '-' + str(time.time_ns()))
    # Keep the restore record alongside the retired folder, not inside its inputs.
    path.rename(destination)
    destination.with_suffix('.restore.json').write_text(json.dumps({
        'original': str(path), 'retired': str(destination),
        'reason': 'Replaced generated menu context campaign',
    }, indent=2) + '\n', encoding='utf-8')


def replay(name, actions, frames, target=0xffffffff, ticks=None):
    folder = SCRATCH / name
    folder.mkdir(parents=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith('OR2_')}
    env.update(OR2_HOST_SCRIPT=','.join(f'{t}-{t+2}:{k}' for t, k in actions),
               OR2_HOST_FRAMES=str(frames), OR2_HOST_FIXEDCLOCK='1',
               OR2_WINDOWS_HIDDEN='1', OR2_MUTE='1',
               OR2_HOST_CUSTOM_MENU_FONT='1', OR2_HOST_MENU_CONTEXT='1',
               OR2_HOST_MENU_BACKGROUND_SCENE=hex(target),
               OR2_D3D11_SCREENSHOT_DIR=str(folder),
               OR2_D3D11_SCREENSHOT_EVERY='60', OR2_WINDOWS_SIZE='1920x1080')
    if ticks:
        env.update(OR2_D3D11_SCREENSHOT_FROM=str(min(ticks)),OR2_D3D11_SCREENSHOT_TO=str(max(ticks)))
    with (folder / 'runtime.log').open('wb') as log:
        result = subprocess.run([str(menus.capture.STABLE_EXE)],
                                cwd=menus.capture.STABLE_HOME, env=env,
                                stdout=log, stderr=log, timeout=100)
    report = (folder / 'runtime.log').read_text(errors='replace')
    if result.returncode and not ('runtime rc=0' in report and
                                 re.search(r'Windows renderer frames=\d+ failed=0', report)):
        raise RuntimeError(f'{name}: exit {result.returncode}')
    if not list(folder.glob('*.pool.json')):
        raise RuntimeError('The game build does not provide native menu context captures')
    return folder


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--reuse', action='store_true', help='Rebuild catalog from an existing capture scratch folder')
    parser.add_argument('--reuse-discovery', action='store_true', help='Reuse discovery poses and capture only missing per-layer backgrounds')
    args = parser.parse_args()
    screens = json.loads((menus.OUT / 'game-screens.json').read_text())
    cases = {'main': (menus.START + [(400+i*120, 'RIGHT') for i in range(5)], 1100), **menus.cases}
    wanted = {Path(screen['after']).parts[1] for screen in screens}
    if not args.reuse and not args.reuse_discovery:
        with menus.capture.capture_lock():
            menus.capture.install_stable_executable()
            retire(SCRATCH)
            with menus.unchanged_runtime():
                for name, (actions, frames) in cases.items():
                    if name in wanted:
                        replay(name, actions, frames)
                        print('Captured', name, flush=True)
    catalog = Lettering(ROOT / 'work/enhancements/wingame')
    scenes = {scene['token']: scene for scene in catalog.scenes}
    targets={}
    for screen in screens:
        case=Path(screen['after']).parts[1]
        pose=SCRATCH/case/Path(screen['after']).with_suffix('.pool.json').name
        for instance in json.loads(pose.read_text()):
            if instance['token'] in scenes:
                targets.setdefault((case,instance['token']),set()).add(int(Path(screen['after']).stem.split('-')[1])*60)
    if not args.reuse:
        with menus.capture.capture_lock():
            menus.capture.install_stable_executable()
            with menus.unchanged_runtime():
                for (case,token),ticks in sorted(targets.items()):
                    name=f'{case}-{token:06x}'
                    if args.reuse_discovery and (SCRATCH/name).exists():continue
                    actions,_=cases[case]
                    replay(name,actions,max(ticks)+1,token,ticks)
                    print('Captured layer',name,flush=True)
    retire(OUTPUT);OUTPUT.mkdir(parents=True)
    contexts = []
    for screen in screens:
        source = SCRATCH / Path(screen['after']).parts[1] / Path(screen['after']).name
        pose = source.with_suffix('.pool.json')
        if not source.exists() or not pose.exists():
            raise RuntimeError('Missing captured background: ' + str(source))
        instances = [i for i in json.loads(pose.read_text()) if i['token'] in scenes]
        if not instances:
            continue  # Native text windows belong to the separate pause/options editor.
        case=Path(screen['after']).parts[1]
        for token in sorted({i['token'] for i in instances}):
            target=SCRATCH/f'{case}-{token:06x}'/source.name
            captured=json.loads(target.with_suffix('.pool.json').read_text())
            selected=[i for i in captured if i['token']==token]
            ident=screen['id']+f'-{token:06x}';background=ident+'.jpg'
            shutil.copy2(target,OUTPUT/background)
            widgets=json.loads(target.with_suffix('.widgets.json').read_text()) if case.startswith('showroom') else []
            contexts.append(dict(id=ident,screenId=screen['id'],title=screen['title'],
                                 background=background,original=screen['before'],
                                 instances=selected,hitInstances=[i for i in captured if i['token'] in scenes],widgets=widgets,
                                 labels=sorted(set(scenes[token]['labels'])|{catalog.by_key[w['key']]['id'] for w in widgets}),
                                 sourceFrame=int(source.stem.split('-')[1])*60,
                                 backgroundSha256=hashlib.sha256(target.read_bytes()).hexdigest()))
    (OUTPUT / 'catalog.json').write_text(json.dumps(dict(
        schema='outrun.menu-contexts.v1', baseline=catalog.base,
        executableSha256=hashlib.sha256(menus.capture.STABLE_EXE.read_bytes()).hexdigest(),
        captureResolution=[1920, 1080], contexts=contexts), indent=2) + '\n', encoding='utf-8')
    print(f'{len(contexts)} complete menu contexts -> {OUTPUT}', flush=True)


if __name__ == '__main__':
    main()
