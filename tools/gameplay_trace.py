"""Exact retained gameplay byte comparison. No normalizing or resynchronizing."""
from pathlib import Path
import argparse,struct,json,hashlib,collections

def inactive_contact_byte(a,b,car_size,offset):
 # 4F9450 copies complete temporary collision rows. An empty row keeps the
 # guest stack's old payload; the native frame initializes that payload.
 # Consumers 4F6640 / 4F69F0 skip a row by its active flag and FFFFFFFF id.
 # Keep the raw differences in the report. This classifies ONLY the payload,
 # never either guard, a live row, another component or an arbitrary pointer.
 if offset<16 or offset>=16+car_size:return False
 pos=offset-16
 for box in range(2):
  for side in range(2):
   for edge in range(4):
    base=0x378+box*0x1ec+side*0xd4+edge*0x34
    if base+4<=pos<base+0x2c and base+0x2c<=car_size:
     return all(struct.unpack_from('<II',v,16+base-4)==(0,0xffffffff) for v in (a,b))
 return False

def compare(a,b):
 def load(path):
  d=Path(path).read_bytes()
  if len(d)<28 or d[:8] not in (b'OR2LIVE1',b'OR2LIVE2'):raise ValueError('invalid or missing state trace header')
  version=1 if d[:8]==b'OR2LIVE1' else 2;header=28 if version==1 else 32
  if len(d)<header:raise ValueError('truncated header')
  dims=struct.unpack_from('<5I' if version==1 else '<6I',d,8)
  if dims[0]!=version or not all(0<n<2**24 for n in dims[1:]):raise ValueError('invalid dimensions')
  stride=16+sum(dims[1:])
  if len(d)==header or (len(d)-header)%stride:raise ValueError('empty or truncated state trace')
  return d,dims,stride,(len(d)-header)//stride,header
 x,dx,sx,nx,hx=load(a);y,dy,sy,ny,hy=load(b)
 if dx!=dy:raise ValueError('incompatible state layouts')
 names=['metadata','car','physics_body','history','event_flags']+(['race_manager'] if dx[0]==2 else []);widths=[16,*dx[1:]]
 bad=0;first=None;active_bad=0;first_active=None;inactive_bytes=0;counts=collections.Counter();route_changes=[];previous=None;wall_contacts=[];mode_changes=[];previous_mode=None;checkpoints=[];previous_clear=None
 for i in range(min(nx,ny)):
  lo=hx+i*sx;rx=x[lo:lo+sx];ry=y[lo:lo+sx];frame,mode,variant,tick=struct.unpack_from('<4I',rx)
  counts[(mode,variant)]+=1
  if mode!=previous_mode:mode_changes.append({'input':frame,'mode':mode,'variant':variant});previous_mode=mode
  if mode==16 and dx[2]>=0x690:
   contact_count=struct.unpack_from('<i',rx,16+dx[1]+0x68c)[0]
   if contact_count>0:wall_contacts.append({'input':frame,'tick':tick,'count':contact_count})
  if mode==16 and dx[1]>=0x6c:
   route=struct.unpack_from('<I',rx,16+0x68)[0]
   if route!=previous:route_changes.append({'input':frame,'tick':tick,'course_code':route});previous=route
  if dx[0]==2 and dx[5]==0x3b0:
   manager_offset=16+sum(dx[1:5]);clear=struct.unpack_from('<I',rx,manager_offset+0x300)[0]
   if mode==16 and previous_clear is not None and clear>previous_clear:
    checkpoints.append({'input':frame,'tick':tick,'stage_clear_count':clear,'previous':previous_clear})
   previous_clear=clear
  if rx!=ry:
   bad+=1
   changed=[j for j,(u,v) in enumerate(zip(rx,ry)) if u!=v]
   unclassified=[j for j in changed if not inactive_contact_byte(rx,ry,dx[1],j)]
   inactive_bytes+=len(changed)-len(unclassified)
   if unclassified:
    active_bad+=1
    if first_active is None:first_active={'record':i,'input':frame,'mode':mode,'variant':variant,'record_offset':unclassified[0]}
   if first is None:
    off=next(j for j,(u,v) in enumerate(zip(rx,ry)) if u!=v);base=0;component='unknown'
    for name,width in zip(names,widths):
     if off<base+width:component=name;break
     base+=width
    first={'record':i,'input':frame,'mode':mode,'variant':variant,'tick':tick,'component':component,'component_offset':off-base,'native_byte':rx[off],'original_byte':ry[off]}
 return {'status':'passed' if nx==ny and not bad else 'different','frames_native':nx,'frames_original':ny,'records_compared':min(nx,ny),'bytes_per_record':sx,'mismatching_records':bad,'active_state_status':'passed' if nx==ny and not active_bad else 'different','records_with_unclassified_differences':active_bad,'inactive_contact_payload_bytes':inactive_bytes,'first_active_divergence':first_active,'first_divergence':first,'source_sha256':{'native':hashlib.sha256(x).hexdigest(),'original':hashlib.sha256(y).hexdigest()},'mode_variant_coverage':[{'mode':m,'variant':v,'records':n} for (m,v),n in sorted(counts.items())],'native_checkpoints':checkpoints,'native_course_changes':route_changes,'native_mode_changes':mode_changes,'native_contact_frames':len(wall_contacts),'native_first_contact':wall_contacts[0] if wall_contacts else None,'comparison':'All retained car/body/history/event/manager bytes and frame metadata; exact, no normalization or output resynchronization. Original-entry execution still uses declared native platform/service boundaries.'}

if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('native',type=Path);p.add_argument('original',type=Path);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 try:d=compare(a.native,a.original)
 except (OSError,ValueError) as ex:d={'status':'unverified','error':str(ex)}
 a.out.write_text(json.dumps(d,indent=2)+'\n');print(json.dumps(d,indent=2));raise SystemExit(0 if d['status']=='passed' else 1 if d['status']=='different' else 2)
