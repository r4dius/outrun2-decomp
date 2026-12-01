#!/bin/bash
# host_tree.sh [DEST]: the host_nro check tree (~/or2perf by default) with the Vita's modified copies:
# the repo's src/, switch/source, tests and CMakeLists synced, vita/opt/patches (+ host/) applied,
# vita/opt/src added, render_worker.cpp added to the host targets. Then: ninja host_nro in DEST/build-prof.
set -e
R=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
D=${1:-$HOME/or2perf}
rsync -rl --checksum --delete "$R/src/" "$D/src/"; rsync -rl --checksum "$R/switch/source/" "$D/switch/source/"; rsync -rl --checksum "$R/tests/" "$D/tests/"   # no -t: changed files get a new mtime (ninja rebuilds)
cp "$R/CMakeLists.txt" "$D/CMakeLists.txt"
python3 "$R/vita/opt/apply_patches.py" "$R" "$D" --host
cp -r "$R/vita/opt/src/." "$D/src/"   # platform/, runtime/
cp -r "$R/vita/opt/host_src/." "$D/src/"   # the ATRAC3 decoder stub (no FFmpeg on the host)
python3 - "$D/CMakeLists.txt" <<'PY'
import sys
p=sys.argv[1]; s=open(p,'rb').read().decode()
s=s.replace('src/platform/pc_render_flush.cpp ','src/platform/pc_render_flush.cpp src/platform/render_worker.cpp ')
s=s.replace('  src/platform/pc_render_flush.cpp\r\n','  src/platform/pc_render_flush.cpp src/platform/render_worker.cpp\r\n')
s=s.replace('  src/platform/pc_render_flush.cpp\n','  src/platform/pc_render_flush.cpp src/platform/render_worker.cpp\n')
# the Vita sources the patched files call (vita/opt/src, host_src)
s+=('\nif(TARGET host_nro)\n  target_sources(host_nro PRIVATE src/platform/vita_audio_lock.cpp src/platform/vita_audio_options.cpp'
    ' src/platform/vita_at3_stub.cpp src/platform/psp_stage_data.cpp src/platform/psp_stage_runtime.cpp src/platform/vita_actor_pack.cpp)\nendif()\n')
open(p,'wb').write(s.encode())
PY
