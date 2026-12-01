"""Capture native menus with original and updated lettering, using one fixed game executable."""
from pathlib import Path
import sys,os,json,re,subprocess,contextlib
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'work/arcade-report/comparison-4way-20261108'))
import native_capture as capture
OUT=ROOT/'work/menu-font-comparison';OUT.mkdir(exist_ok=True)
START=[(150,'A'),(180,'A'),(210,'A'),(240,'A')]
def run(name,actions,frames=1200,original=False,keys=''):
 folder=OUT/('before' if original else 'after')/name;folder.mkdir(parents=True,exist_ok=True)
 env={k:v for k,v in os.environ.items() if not k.startswith('OR2_')}
 env.update(OR2_HOST_SCRIPT=','.join(f'{t}-{t+2}:{k}' for t,k in actions),OR2_HOST_FRAMES=str(frames),OR2_HOST_FIXEDCLOCK='1',OR2_WINDOWS_HIDDEN='1',OR2_MUTE='1',OR2_D3D11_SCREENSHOT_DIR=str(folder),OR2_D3D11_SCREENSHOT_EVERY='60',OR2_WINDOWS_SIZE='1920x1080')
 if original:env['OR2_HOST_ORIGINAL_MENU_FONT']='1'
 else:env['OR2_HOST_CUSTOM_MENU_FONT']='1'
 if keys:env['OR2_HOST_KEYS']=keys
 with (folder/'runtime.log').open('wb') as log:
  p=subprocess.run([str(capture.STABLE_EXE)],cwd=capture.STABLE_HOME,env=env,stdout=log,stderr=log,timeout=75)
 report=(folder/'runtime.log').read_text(errors='replace')
 if p.returncode and not ('runtime rc=0' in report and re.search(r'Windows renderer frames=\d+ failed=0',report)):
  raise RuntimeError(f'{name}: exit {p.returncode}')
 return folder
@contextlib.contextmanager
def unchanged_runtime():
 options=capture.STABLE_HOME/'options.ini';old=options.read_bytes();save=capture.STABLE_HOME/'savegame';backups={p:p.read_bytes() for p in save.glob('*') if p.is_file()}
 text=old.decode('utf-8-sig');changes={'api':'d3d11','resolution':'1920x1080','framerate':'unlimited','upnp':'0','server_notifications':'0','online_chat':'0','hd_pack':'off','vibration':'0'}
 for key,value in changes.items():
  text,n=re.subn(rf'(?im)^\s*{key}\s*=.*$',f'{key}={value}',text)
  if not n:text+=f'\n{key}={value}\n'
 try:options.write_text(text,encoding='utf-8');yield
 finally:
  options.write_bytes(old)
  for p in save.glob('*'):
   if p.is_file() and p not in backups:p.unlink()
  for p,b in backups.items():p.write_bytes(b)
right=lambda start,n,gap=120:[(start+i*gap,'RIGHT')for i in range(n)]
down=lambda start,n:[(start+i*40,'DOWN')for i in range(n)]
shop=[(400,'A')]+right(600,4)+[(1250,'A')]
opts=right(400,4,100)+[(950,'A')]
cases={'single':(START+[(400,'A')]+right(650,4,150),1400),
 'options-deep':(START+opts+[(1150,'A'),(1500,'B'),(1700,'DOWN'),(1800,'A'),(2150,'A'),(2500,'B'),(2700,'B'),(2900,'DOWN'),(3000,'A'),(3400,'B'),(3600,'DOWN'),(3700,'A')],4100),
 'showroom':(START+shop+[(1800,'A')],2300),
 'showroom-stages':(START+shop+[(1800,'DOWN'),(1900,'A')],2300),
 'showroom-goals':(START+shop+down(1800,2)+[(2000,'A')],2400),
 'showroom-music':(START+shop+down(1800,3)+[(2100,'A')],2500),
 'showroom-colors':(START+shop+down(1800,4)+[(2200,'A')],2600),
 'outrun-select':(START+[(400,'A'),(600,'RIGHT'),(800,'A'),(1200,'A'),(1600,'A'),(2000,'A')],2350),
 'time-attack':(START+[(400,'A')]+right(600,3)+[(1100,'A'),(1500,'A')],1850),
 'heart-attack':(START+[(400,'A')]+right(600,2)+[(1000,'A')],1500),
 'c2c-missions':(START+[(400,'A'),(600,'A'),(1050,'A')],1550),
 'rankings':(START+right(400,3,100)+[(900,'A'),(1200,'A')],1700),
 'license-chooser':(START+[(400,'B')],1100)}

def main():
 with capture.capture_lock():
  capture.install_stable_executable()
  with unchanged_runtime():
   for original in [True,False]:
    for name,(actions,frames) in {'main':(START+[(400+i*120,'RIGHT') for i in range(5)],1100),**cases}.items():
     run(name,actions,frames,original)
 print(OUT)
if __name__=='__main__':main()
