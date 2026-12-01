"""Screen-space placement over native lettering geometry (640 x 480 units)."""
from __future__ import annotations
import math
import re
from PIL import Image
from font9_mapping import encode_text

POSITION_ID=re.compile(r'^[0-9a-f]{6}@[-0-9a-z.:_]+/[0-9]+:[0-9]+$')


def pose_key(scene,frame,context=None):
    return f'{scene:06x}@'+(context if context else f'frame:{frame}')


def box(vertices):
    return [min(v[0] for v in vertices),min(v[1] for v in vertices),
            max(v[0] for v in vertices),max(v[1] for v in vertices)]


class ScreenLayout:
    def __init__(self,cache,lettering):
        self.cache=cache;self.lettering=lettering;self.ink={}

    def ink_box(self,q):
        """Map nontransparent texels, including atlas bearings, onto the screen."""
        v=q['vertices'];key=(q['texture'],*(round(c,8) for p in v for c in p[2:4]))
        if key not in self.ink:
            raw=(self.cache/f"{q['texture']}.rgba").read_bytes()
            w=int.from_bytes(raw[:4],'little');h=int.from_bytes(raw[4:8],'little')
            alpha=Image.frombytes('RGBA',(w,h),raw[8:]).getchannel('A')
            left=max(0,int(math.floor(min(p[2]for p in v)*w+1e-5)))
            top=max(0,int(math.floor(min(p[3]for p in v)*h+1e-5)))
            right=min(w,int(math.ceil(max(p[2]for p in v)*w-1e-5)))
            bottom=min(h,int(math.ceil(max(p[3]for p in v)*h-1e-5)))
            bounds=alpha.crop((left,top,right,bottom)).getbbox() if right>left and bottom>top else None
            self.ink[key]=None if bounds is None else [(left+bounds[0])/w,(top+bounds[1])/h,(left+bounds[2])/w,(top+bounds[3])/h]
        uv=self.ink[key]
        if uv is None:return box(v)
        p,a,b=v[:3];du1=a[2]-p[2];dv1=a[3]-p[3];du2=b[2]-p[2];dv2=b[3]-p[3]
        det=du1*dv2-du2*dv1
        if abs(det)<1e-12:return box(v)
        points=[]
        for u,t in [(uv[0],uv[1]),(uv[2],uv[1]),(uv[0],uv[3]),(uv[2],uv[3])]:
            s=((u-p[2])*dv2-(t-p[3])*du2)/det
            r=((t-p[3])*du1-(u-p[2])*dv1)/det
            points.append([p[0]+s*(a[0]-p[0])+r*(b[0]-p[0]),p[1]+s*(a[1]-p[1])+r*(b[1]-p[1])])
        return box(points)

    def decorate(self,quads,payload):
        counts={};elements={};context=self.lettering.context(payload)
        for q in quads:
            if 'label' not in q:continue
            label=self.lettering.labels[q['label']];scene=q.get('scene',payload['scene'])
            target=context
            if context and scene!=payload['scene']:
                target=next((c for c in self.lettering.contexts if c['screenId']==context['screenId'] and any(i['token']==scene for i in c['instances'])),context)
            pose=pose_key(scene,payload.get('frame',0),target['id']if target else None)
            group=(pose,label['id']);occurrence=0 if label.get('binding') else counts.get(group,0)
            if not label.get('binding'):counts[group]=occurrence+1
            ident=f"{pose}/{label['id']}:{occurrence}";q['element']=ident;q['inkBounds']=self.ink_box(q)
            entry=elements.setdefault(ident,dict(id=ident,label=label['id'],scene=scene,context=target['id']if target else None,occurrence=occurrence,quads=[],bounds=q['inkBounds'][:]))
            entry['quads'].append(q)
            b=entry['bounds'];c=q['inkBounds'];entry['bounds']=[min(b[0],c[0]),min(b[1],c[1]),max(b[2],c[2]),max(b[3],c[3])]
        for entry in elements.values():
            label=self.lettering.labels[entry['label']];current={**label,**payload['draft']['edits'].get(label['key'],{})}
            q=entry['quads'][0];p,a,b=q['vertices'][:3];w,h=q['localSize']
            ax=(b[0]-p[0])/w if abs(w)>1e-9 else 1;ay=(b[1]-p[1])/w if abs(w)>1e-9 else 0
            bx=(a[0]-p[0])/h if abs(h)>1e-9 else 0;by=(a[1]-p[1])/h if abs(h)>1e-9 else 1
            align=current['anchor']/2
            if label.get('binding'):
                sample=next((v['text']for v in context.get('widgets',[])if v['key']==label['key']),label['text'])if context else label['text']
                value=payload['draft']['edits'].get(label['key'],{}).get('text',sample)
                advance=int(sum(self.lettering.advances[c-32]for c in encode_text(value)if 32<=c<224)*current['capHeight']/(85/8)*current['scaleX'])
                offset=(current['inkWidth']-advance)*align;dx,dy=offset,0
                ax,ay,bx,by=1,0,0,1
            else:
                offset=(current['inkWidth']-q['localSize'][0])*align;dx,dy=offset*ax,offset*ay
            entry['origin']=[entry['bounds'][0]-dx,entry['bounds'][1]-dy]
            entry['basis']=[ax,ay,bx,by]
            entry['alignmentOffset']=[dx,dy]
        return elements

    def place(self,quads,payload,baselines):
        elements=self.decorate(quads,payload)
        for entry in elements.values():
            original=baselines.get(entry['id'],entry);label=self.lettering.labels[entry['label']]
            old=payload['draft']['edits'].get(label['key'],{});ax,ay,bx,by=original['basis']
            lx=old.get('x',label['x'])-label['x'];ly=old.get('y',label['y'])-label['y']
            default=[original['origin'][0]+ax*lx+bx*ly,original['origin'][1]+ay*lx+by*ly]
            position=payload['draft'].get('positions',{}).get(entry['id'],{})
            wanted=[position.get('x',default[0]),position.get('y',default[1])]
            dx,dy=wanted[0]-entry['origin'][0],wanted[1]-entry['origin'][1]
            for q in entry['quads']:
                for p in q['vertices']:p[0]+=dx;p[1]+=dy
                q['inkBounds']=[q['inkBounds'][0]+dx,q['inkBounds'][1]+dy,q['inkBounds'][2]+dx,q['inkBounds'][3]+dy]
            entry['bounds']=[entry['bounds'][0]+dx,entry['bounds'][1]+dy,entry['bounds'][2]+dx,entry['bounds'][3]+dy]
            entry['position']=dict(x=wanted[0],y=wanted[1]);entry['baseline']=dict(x=original['origin'][0],y=original['origin'][1])
        return [{k:v for k,v in e.items()if k not in ('quads','origin','alignmentOffset')}for e in elements.values()]
