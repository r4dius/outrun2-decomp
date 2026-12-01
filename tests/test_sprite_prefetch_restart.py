"""The sprite worker must process work after an explicit stop and restart."""
import os,subprocess,sys

env={**os.environ,'OR2_PACK_AHEAD_TRACE':'1','OR2_MUTE':'1',
     'SDL_AUDIODRIVER':'dummy','SDL_VIDEODRIVER':'dummy'}
result=subprocess.run([sys.argv[1],'restart'],env=env,capture_output=True,text=True,timeout=8)
assert result.returncode==0,(result.returncode,result.stdout,result.stderr)
completed=[line for line in result.stderr.splitlines() if line.startswith('[pack-ahead] ') and 'textures,' in line]
assert len(completed)==2,(completed,result.stderr)
