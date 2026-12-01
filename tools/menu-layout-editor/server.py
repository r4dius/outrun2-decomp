"""Local workbench for the native pause menu components; no game settings are written."""
from __future__ import annotations
import argparse
import atexit
import copy
import hashlib
import io
import json
import math
import os
from pathlib import Path
import subprocess
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs
from PIL import Image
import settings_mockup
import platform_settings
import pause_proposal
import lettering
from screen_layout import ScreenLayout,pose_key

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
CACHE = REPO / 'work' / 'menu-layout-editor'
SCHEMA = 'outrun.pause-layout.v1'
FIELDS = {
 'window': [('x',107),('y',110),('width',406),('height',232),('minRows',8),('paddingTop',50.5),('paddingBottom',54.5)],
 'rows': [('x',24.5),('y',50.5),('width',351),('height',15),('step',16),('visible',24)],
 'label': [('x',10.5),('y',0),('width',0),('scaleX',1),('scaleY',1),('color',0x3f474a)],
 'value': [('x',202.5),('y',0),('width',151),('scaleX',1),('scaleY',1),('align',0),('color',0x3f474a)],
 'arrows': [('visible',1),('x',-12),('y',3)],
 'scrollbar': [('x',-10),('y',2),('width',9),('height',0)],
 'body': [('x',14),('y',38),('width',0),('height',0),('scaleX',1),('scaleY',1)],
 'slider': [('x',188.5),('y',7.5),('scaleX',1),('scaleY',1)],
 'footer': [('leftVisible',1),('rightVisible',1),('gap',8),('leftX',0),('rightX',0),('y',-38),('scaleX',1),('scaleY',1),('leftIconX',27),('rightIconX',-27),('iconY',-30),('iconSize',28)],
}
DEFAULTS = {f'{g}.{k}': v for g, fields in FIELDS.items() for k,v in fields}
def row(label, choices=None, opens=None):
    return dict(label=label, choices=choices or [], index=0, **({'opens':opens} if opens else {}))

def menus(catalog):
    items = {
      'pause': dict(title='Pause', family='pause', left='SELECT', rows=[row('RETURN TO GAME'),row('RETRY',opens='retry'),row('QUIT',opens='quit'),row('SETTINGS',opens='settings'),row('CONTROLS',opens='controls'),row('AUDIO OPTIONS',opens='audio'),row('ENHANCEMENTS',opens='enhancements')]),
      'settings': dict(title='Settings',family='options',left='RESET',rows=catalog[8],originalRows=catalog[13] if len(catalog)>13 else []),
      'controls': dict(title='Controls',family='options',left='RESET',rows=[row('CONFIGURATION',opens='configuration'),row('SENSITIVITY',['1','2','3','4','5','6','7','8','9','10'])]+catalog[5]),
      'audio': dict(title='Audio options',family='options',left='RESET',rows=[row('EFFECTS VOLUME',['8','9','10','0','1','2','3','4','5','6','7']),row('VEHICLE VOLUME',['8','9','10','0','1','2','3','4','5','6','7']),row('MUSIC VOLUME',['8','9','10','0','1','2','3','4','5','6','7'])]+catalog[6]),
      'custom-view': dict(title='Custom View',family='options',left='SAVE',rows=catalog[9]),
      'configuration': dict(title='Configuration',family='options',left='DEFAULT',rows=[dict(row(label),binding=True,condition='Input rebinding is an action, not a fixed choice list. Actual assignments belong to the selected device profile; this offline editor does not load that profile.') for label in ('ACCELERATE','BRAKE','STEERING','GEAR UP','GEAR DOWN','CHANGE VIEW','HORN')]),
      'retry': dict(title='Retry confirmation',family='dialog',left='YES',body=catalog[10][0]['label'],rows=[row(catalog[10][0]['label'])]),
      'quit': dict(title='Quit race confirmation',family='dialog',left='YES',body=catalog[10][0]['label'],rows=[row(catalog[10][0]['label'])]),
      'exit-game': dict(title='Exit game confirmation',family='message',left='',body=catalog[11][0]['label'],rows=[row(answer) for answer in catalog[11][0]['choices']],baseline=catalog[12]),
    }
    for ident,title,p in [('enhancements','Enhancements',0),('graphics','Graphics',1),('camera','Camera',2),('game','Game',3),('fixes','Fixes',4),('hd-packs','HD packs',7)]:
        data=copy.deepcopy(catalog[p]);
        for r in data:
            nav={'GRAPHICS':'graphics','CAMERA':'camera','GAME':'game','FIXES':'fixes','HD PACK':'hd-packs','EDIT CUSTOM VIEW':'custom-view'}
            if r['label'] in nav:r['opens']=nav[r['label']]
        items[ident]=dict(title=title,family='options',left='SELECT' if p in (0,7) else 'RESET',rows=data)
    items['controls']['rows'][1].update(kind=2,index=4,choices=[str(i) for i in range(1,10)])
    for r in items['audio']['rows'][:3]:r.update(kind=1,index=8,choices=[str(i) for i in range(11)])
    for r,frame in zip(items['pause']['rows'],[9,8,7,0,1,4]):r.update(sprite=0x2c00f5,frame=frame)
    return items

def profile(menu_catalog=None):
    p=dict(schema=SCHEMA, units='640x480 authored menu units',defaults=DEFAULTS.copy(),
      families={'pause':{'window.x':135,'window.width':350,'window.minRows':0,'rows.x':9.5,'rows.width':325,'label.x':41},'options':{},'dialog':{'window.x':120,'window.width':380,'window.height':182}},
      menus={'controls':{'window.x':70,'window.width':500,'rows.x':61.5,'window.minRows':0,'window.paddingBottom':50.5,'slider.x':256.5},'audio':{'window.minRows':0},'custom-view':{'window.y':50,'window.height':232}},
      metadata={'scope':'race pause menus','renderer':'native window / font / row / sprite renderers',
       'editorRevision':3,'settingsRowsRevision':1,
       'sources':['src/platform/frontend_window.cpp','src/platform/frontend_list.cpp','src/platform/frontend_title_widgets.cpp','src/enhancements/settings_rows.cpp']})
    for ident,menu in (menu_catalog or {}).items():
        n=len(menu['rows'])
        if ident=='exit-game':p['menus'][ident]=menu['baseline'];continue
        if menu['family']=='dialog' or ident=='custom-view':continue
        height=(100+16*n) if ident=='controls' else (104+16*n) if ident in ('pause','audio') else (104+16*max(8,n))
        p['menus'].setdefault(ident,{})['window.height']=height
    return p


def migrate_centering(p, menu_catalog):
    """Flatten the short-lived editor centering flags into concrete positions."""
    p=copy.deepcopy(p)
    # Older authored drafts inherit new schema fields without losing their overrides.
    # Convert cached per-arrow layouts before validating the unified scrollbar schema.
    buckets=[p.get('defaults',{}),*p.get('families',{}).values(),*p.get('menus',{}).values()]
    for b in buckets:
        for key in list(b):
            if b[key] is None and (key in DEFAULTS or key.startswith('scrollArrows.')):del b[key]
    if any(any(k.startswith('scrollArrows.') for k in b) for b in buckets):
        for ident,menu in menu_catalog.items():
            f={**DEFAULTS,**p.get('defaults',{}),**p.get('families',{}).get(menu['family'],{}),**p.get('menus',{}).get(ident,{})}
            if not any(k.startswith('scrollArrows.') for k in f):continue
            target=p.setdefault('menus',{}).setdefault(ident,{})
            width=f.get('scrollArrows.width',0) or (f.get('scrollArrows.height',0)*9/8) or 9
            up=f.get('scrollArrows.upY',2);down=f.get('scrollArrows.downY',0)
            count=min(len(p.get('organization',{}).get(ident,menu['rows'])),max(1,int(f['rows.visible'])))
            converted={'x':f.get('scrollArrows.x',-10),'y':up,'width':width,
                       'height':0 if up==2 and down==0 else max(width*16/9,f['rows.step']*count+down-up+width*8/9)}
            for key,value in converted.items():
                if not any('scrollbar.'+key in b for b in (p.get('defaults',{}),p.get('families',{}).get(menu['family'],{}),target)):
                    target['scrollbar.'+key]=value
        for b in buckets:
            for key in list(b):
                if key.startswith('scrollArrows.'):del b[key]
    p['defaults']={**DEFAULTS,**p.get('defaults',{})}
    if p.get('metadata',{}).get('menuSet','current')=='current' and p.get('metadata',{}).get('settingsRowsRevision',0)<1:
        source=menu_catalog.get('settings',{}).get('rows',[])
        aa=next((i for i,r in enumerate(source) if r['label']=='ANTI-ALIASING'),None)
        edit=p.get('content',{}).get('settings')
        if aa is not None and edit:
            removed=aa+1
            if 'order' in edit and len(edit['order'])==len(source)+1:
                edit['order']=[i-(i>removed) for i in edit['order'] if i!=removed]
            edit['rows']={str(int(i)-(int(i)>removed)):r for i,r in edit.get('rows',{}).items() if int(i)!=removed}
            values=edit['rows'].get(str(aa),{})
            if values.get('choices')==['Off','FXAA','MSAA 2x','MSAA 4x']:
                values['choices']=source[aa]['choices'].copy()
        p.setdefault('metadata',{})['settingsRowsRevision']=1
    old_footer=p.get('metadata',{}).get('editorRevision',0)<3
    for ident,menu in menu_catalog.items():
        fields={**DEFAULTS,**p.get('defaults',{}),**p.get('families',{}).get(menu['family'],{}),**p.get('menus',{}).get(ident,{})}
        if not fields.get('window.autoHeight') and not any(fields.get(k) for k in ('window.centerX','window.centerY','rows.centerX','rows.centerY')):continue
        n=0 if menu['family']=='dialog' else min(len(menu['rows']),max(1,int(fields['rows.visible'])))
        block=max(0,n-1)*fields['rows.step']+fields['rows.height']
        height=(fields['rows.y']+max(0,max(n,int(fields['window.minRows']))-1)*fields['rows.step']+fields['rows.height']+fields['window.paddingBottom']) if fields.get('window.autoHeight') else fields['window.height']
        edit=p.setdefault('menus',{}).setdefault(ident,{})
        if fields.get('window.autoHeight'):edit['window.height']=height
        if fields.get('window.centerX'):edit['window.x']=(640-fields['window.width'])/2
        if fields.get('window.centerY'):edit['window.y']=(480-height)/2
        if fields.get('rows.centerX'):edit['rows.x']=(fields['window.width']-fields['rows.width'])/2
        if fields.get('rows.centerY'):
            edit['rows.y']=edit['window.paddingTop']=fields['rows.y']+(height-fields['rows.y']-fields['window.paddingBottom']-block)/2
            edit['window.height']=height
    for fields in [p.get('defaults',{}),*p.get('families',{}).values(),*p.get('menus',{}).values()]:
        for key in list(fields):
            if key.startswith('categories.'):fields.pop(key)
        for key in ('window.centerX','window.centerY','rows.centerX','rows.centerY','window.autoHeight'):fields.pop(key,None)
        if old_footer:
            if 'footer.leftX' in fields:fields['footer.leftX']-=45
            if 'footer.rightX' in fields:fields['footer.rightX']+=45
    if p.get('metadata',{}).get('editorRevision',0)<2 and 'exit-game' in menu_catalog:
        p.setdefault('menus',{}).setdefault('exit-game',menu_catalog['exit-game']['baseline'].copy())
    p.setdefault('metadata',{})['editorRevision']=3
    return p

def validate_profile(p):
    if not isinstance(p,dict) or p.get('schema')!=SCHEMA:raise ValueError('Unsupported layout format')
    for values in [p.get('defaults',{}),*p.get('families',{}).values(),*p.get('menus',{}).values()]:
        if not isinstance(values,dict):raise ValueError('Invalid property group')
        for key,value in values.items():
            if key not in DEFAULTS or not isinstance(value,(int,float)) or not math.isfinite(value) or abs(value)>16777215:raise ValueError('Invalid layout property: '+key)
    content=p.get('content',{})
    if not isinstance(content,dict):raise ValueError('Invalid menu content')
    for ident,edit in content.items():
        if not isinstance(edit,dict):raise ValueError('Invalid menu content: '+ident)
        if 'body' in edit and (not isinstance(edit['body'],str) or len(edit['body'])>512 or '\t' in edit['body']):raise ValueError('Invalid message text')
        order=edit.get('order',[])
        if not isinstance(order,list) or any(type(i) is not int or i<0 for i in order) or len(set(order))!=len(order):raise ValueError('Invalid row order')
        rows=edit.get('rows',{})
        if not isinstance(rows,dict):raise ValueError('Invalid menu rows')
        for source,fields in rows.items():
            if not source.isdigit() or not isinstance(fields,dict):raise ValueError('Invalid menu row')
            for key,value in fields.items():
                if key=='label':texts=[value]
                elif key=='choices' and isinstance(value,list) and len(value)<=256:texts=value
                else:raise ValueError('Invalid row text property')
                if any(not isinstance(t,str) or len(t)>512 or '\t' in t or '\n' in t or '\r' in t for t in texts):raise ValueError('Invalid row text')
    return p


def edited_menu(menu, edit, strict_choices=False):
    result=copy.deepcopy(menu)
    source=menu['rows'];order=edit.get('order',list(range(len(source))))
    if sorted(order)!=list(range(len(source))):raise ValueError('Row order must contain every original row once')
    changes=edit.get('rows',{})
    if any(int(key)>=len(source) for key in changes):raise ValueError('Unknown menu row')
    result['rows']=[{**source[i],**{k:v for k,v in changes.get(str(i),{}).items() if not strict_choices or k!='choices'}} for i in order]
    if result['family']=='dialog':result['body']=result['rows'][0]['label']
    if 'body' in edit:result['body']=edit['body']
    return result

class Native:
    def __init__(self, executable, data, exe_data, original_font=False):
        CACHE.mkdir(parents=True,exist_ok=True)
        env=os.environ.copy();env['OR2_EXE']=str(exe_data)
        self.log=(CACHE/'native.log').open('ab')
        self.process=subprocess.Popen([str(executable),str(data),str(CACHE)]+(['original'] if original_font else []),stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=self.log,text=True,bufsize=1,env=env,creationflags=0x08000000 if os.name=='nt' else 0)
        self.lock=threading.Lock();self.serial=0
        if self.process.stdout.readline().strip()!='READY':raise RuntimeError('Native preview could not start; see '+str(CACHE/'native.log'))
        self.send('CATALOG\t'+str(CACHE/'catalog.json'))
        self.menus=menus(json.loads((CACHE/'catalog.json').read_text()))
        self.choice_cache={}
        self.menus['settings']['platformChoices']={key:self.video_choices(key,{}) for key in platform_settings.PLATFORMS}
        self.mockup=settings_mockup.build(self.menus,profile(self.menus))
        self.platform_proposals={key:platform_settings.build(self.menus,profile(self.menus),key) for key in platform_settings.PLATFORMS}
        seed_path=CACHE/'ps5-settings-source.json'
        if seed_path.is_file():
            seed_bytes=seed_path.read_bytes();seed=json.loads(seed_bytes)
            self.platform_proposals={key:platform_settings.apply_seed(catalog,seed,hashlib.sha256(seed_bytes).hexdigest())
                                     for key,catalog in self.platform_proposals.items()}
        for catalog in self.platform_proposals.values():catalog['profile']=platform_settings.migrate_profile(catalog['profile'])
        self.lettering=lettering.Lettering(data)
        self.direct_proposals={}
        for key,catalog in self.platform_proposals.items():
            path=CACHE/platform_settings.draft_name(key)
            saved=json.loads(path.read_text()) if path.is_file() else catalog['profile']
            self.direct_proposals[key]=pause_proposal.build(catalog,saved)
        self.screen_layout=ScreenLayout(CACHE,self.lettering)
        self.lettering_poses={}
        self.lettering_batches=[]
    def catalog(self, menu_set, platform='ps5'):
        if menu_set==pause_proposal.MENU_SET:
            if platform not in self.direct_proposals:raise ValueError('Unknown platform')
            return self.direct_proposals[platform]
        if menu_set==settings_mockup.MENU_SET:return self.mockup
        if menu_set==platform_settings.MENU_SET:
            if platform not in self.platform_proposals:raise ValueError('Unknown platform')
            return self.platform_proposals[platform]
        if menu_set!='current':raise ValueError('Unknown menu set')
        return dict(menus=self.menus,profile=profile(self.menus))
    def send(self,line):
        self.process.stdin.write(line+'\n');self.process.stdin.flush()
        result=self.process.stdout.readline().strip()
        if result!='OK':raise RuntimeError(result or 'Native preview stopped')
    def video_choices(self,platform,selections,refresh=120):
        if platform not in platform_settings.PLATFORMS:raise ValueError('Unknown platform')
        if not isinstance(selections,dict) or len(selections)>128:raise ValueError('Invalid preview selections')
        if not isinstance(refresh,(int,float)) or not math.isfinite(refresh) or not 30<=refresh<=1000:raise ValueError('Invalid output refresh')
        clean={key:int(value) for key,value in selections.items()
               if isinstance(key,str) and key and len(key)<64 and all(c in 'abcdefghijklmnopqrstuvwxyz0123456789-' for c in key)
               and isinstance(value,(int,float)) and math.isfinite(value) and 0<=value<=1000}
        key=json.dumps([platform,clean,refresh],sort_keys=True)
        with self.lock:
            if key not in self.choice_cache:
                source=CACHE/'choices-request.tsv';destination=CACHE/'choices.json'
                source.write_text('platform\t'+platform+'\nrefresh\t'+str(refresh)+'\n'+''.join(k+'\t'+str(v)+'\n' for k,v in clean.items()))
                self.send('CHOICES\t'+str(source)+'\t'+str(destination))
                if len(self.choice_cache)>=128:self.choice_cache.clear()
                self.choice_cache[key]=json.loads(destination.read_text())
            return copy.deepcopy(self.choice_cache[key])
    def render(self,request):
        if request.get('menuSet') in (platform_settings.MENU_SET,pause_proposal.MENU_SET):request['profile']=platform_settings.migrate_profile(request['profile'])
        menu_set=request.get('menuSet','current');catalog=self.catalog(menu_set,request['profile'].get('metadata',{}).get('platform','ps5'));menu_catalog=catalog['menus']
        choice_updates={}
        if catalog.get('strictChoices'):
            catalog=copy.deepcopy(catalog)
            selections=request.get('previewChoices',{})
            choice_updates=self.video_choices(catalog['platform']['id'],selections,request.get('previewRefresh',120))
            for ident,index in selections.items():
                if ident in catalog['rowBank'] and ident not in choice_updates:
                    row=catalog['rowBank'][ident]
                    choice_updates[ident]=dict(choices=row['choices'],index=min(int(index),max(0,len(row['choices'])-1)),available=True)
            for ident,row in choice_updates.items():
                if ident in catalog['rowBank']:catalog['rowBank'][ident].update(choices=row['choices'],index=row['index'],available=row['available'])
        if catalog.get('rowBank'):menu_catalog=platform_settings.organized(catalog,request['profile'])
        p=validate_profile(migrate_centering(request['profile'],menu_catalog));menu=edited_menu(menu_catalog[request['menu']],p.get('content',{}).get(request['menu'],{}),catalog.get('strictChoices',False))
        fields=DEFAULTS.copy()
        for layer in [p.get('defaults',{}),p.get('families',{}).get(menu['family'],{}),p.get('menus',{}).get(request['menu'],{})]:
            fields.update(layer)
            if 'window.paddingTop' in layer and 'rows.y' not in layer:fields['rows.y']=layer['window.paddingTop']
        fields['window.paddingTop']=fields['rows.y']
        fields.update(selected=int(request.get('selected',0)),scroll=int(request.get('scroll',0)))
        fields['scrollbar.preview']=int(bool(request.get('previewScrollbar')))
        fields.update({'text.left':menu['left'],'text.right':'NO' if menu['family']=='dialog' else 'BACK','text.title':'','text.body':menu.get('body','')})
        fields['reference.pause']=int(menu_set=='current' and bool(request.get('native_reference')) and request['menu']=='pause')
        fields['rows.message']=int(menu['family']=='message')
        values=request.get('values',{});lines=[str(k)+'\t'+str(v).replace('\n',' ').replace('\t',' ') for k,v in fields.items()]
        for i,r in enumerate(menu['rows']):
            choices=r['choices'];index=int(r.get('index',0) if r.get('optionId') in choice_updates else values.get(str(i),r.get('index',0)))%len(choices) if choices else 0
            sprite=0  # Editable names always use the same native font as option values.
            lines.append('row\t'+r['label'].replace('\t',' ').replace('\n',' ')+'\t'+(choices[index].replace('\t',' ').replace('\n',' ') if choices else '')+'\t'+str(r.get('kind',0))+'\t'+str(index)+'\t'+str(len(choices))+'\t'+str(sprite)+'\t'+str(r.get('frame',0)))
        with self.lock:
            source=CACHE/'request.txt';destination=CACHE/'preview.json'
            source.write_text('\n'.join(lines)+'\n',encoding='utf-8');self.send(str(source)+'\t'+str(destination))
            result=json.loads(destination.read_text());result['fields']=fields
            result['leftAction']=menu['left']
            result['choiceUpdates']={ident:row for ident,row in choice_updates.items() if ident in catalog.get('rowBank',{})}
            result['textureRevision']=self.process.pid
            for raw in CACHE.glob('*.rgba'):
                png=raw.with_suffix('.png')
                if not png.exists() or png.stat().st_mtime_ns<raw.stat().st_mtime_ns:
                    b=raw.read_bytes();w=int.from_bytes(b[:4],'little');h=int.from_bytes(b[4:8],'little')
                    Image.frombytes('RGBA',(w,h),b[8:]).save(png)
            return result
    def close(self):
        if self.process.poll() is None:self.process.stdin.close();self.process.wait(timeout=5)
        self.log.close()
    def render_lettering(self,payload):
        request=self.lettering.request(payload)
        context=self.lettering.context(payload)
        if context and payload.get('original'):
            return dict(quads=[],elements=[],background=f"/game-contexts/original/{context['id']}.jpg",textureRevision='original',context=context['id'])
        with self.lock:
            source=CACHE/'lettering-request.tsv';destination=CACHE/'lettering-preview.json'
            def native(content):
                source.write_text(content,encoding='ascii')
                self.send('LETTERING\t'+str(source)+'\t'+str(destination))
                return json.loads(destination.read_text())
            key=pose_key(payload['scene'],payload.get('frame',0),context['id']if context else None)
            transient=set()
            if not payload.get('original') and key not in self.lettering_poses:
                reference={**payload,'draft':self.lettering.empty(),'original':False,'_hitTest':bool(context)}
                hits=[q for q in native(self.lettering.request(reference))['quads'] if 'label'in q and any(v[4]>>24 for v in q['vertices'])]
                for q in hits:
                    q['scene']=next((i['token']for i in context.get('hitInstances',context['instances'])if q['label']in next(s for s in self.lettering.scenes if s['token']==i['token'])['labels']),payload['scene'])if context else payload['scene']
                elements=self.screen_layout.decorate(hits,reference)
                self.lettering_poses[key]=dict(hits=copy.deepcopy(hits),elements=copy.deepcopy(elements))
                transient={q['texture']for q in hits if not self.lettering.labels[q['label']].get('binding')}
                if len(self.lettering_poses)>128:self.lettering_poses.pop(next(iter(self.lettering_poses)))
            result=native(request);self.serial+=1
            if context:
                result['quads']=[q for q in result['quads']if 'label'in q and any(v[4]>>24 for v in q['vertices'])]
                result.update(background=f"/game-contexts/{context['id']}.jpg",context=context['id'])
            if not payload.get('original'):
                for q in result['quads']:
                    if 'label'in q:q['scene']=payload['scene']
                reference=self.lettering_poses[key]
                result['elements']=self.screen_layout.place(result['quads'],payload,reference['elements'])
                result['hitQuads']=[q for q in copy.deepcopy(reference['hits'])if q.get('scene')!=payload['scene']]+[q for q in result['quads']if 'label'in q]
            else:result['elements']=[]
            # Native texture handles are monotonic for this process. Reuse an
            # atlas image across edits instead of decoding a new copy per draw.
            result['textureRevision']=str(self.process.pid)
            result['screen']=dict(width=640,height=480)
            used={q['texture']for q in result['quads']}
            for texture in used:
                raw=CACHE/f'{texture}.rgba';png=raw.with_suffix('.png')
                if not png.exists()or png.stat().st_mtime_ns<raw.stat().st_mtime_ns:
                    b=raw.read_bytes();w=int.from_bytes(b[:4],'little');h=int.from_bytes(b[4:8],'little')
                    Image.frombytes('RGBA',(w,h),b[8:]).save(png)
            self.lettering_batches.append({q['texture']for q in result['quads']if 'label'in q and not self.lettering.labels[q['label']].get('binding')})
            retired=transient-used-set().union(*self.lettering_batches)
            if len(self.lettering_batches)>16:retired|=self.lettering_batches.pop(0)-set().union(*self.lettering_batches)
            for texture in retired:
                for suffix in ('.rgba','.png'):(CACHE/f'{texture}{suffix}').unlink(missing_ok=True)
            return result

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--data',type=Path);parser.add_argument('--exe-data',type=Path);parser.add_argument('--preview-exe',type=Path);parser.add_argument('--port',type=int,default=0);parser.add_argument('--no-open',action='store_true');args=parser.parse_args()
    runtime=REPO/'work/ps5perf/20261112-startup-traffic-distance/runtime'
    data=args.data or (REPO/'work/enhancements/wingame')
    exe_data=args.exe_data or runtime/'OR2006C2C.cache'
    native=args.preview_exe or REPO/'work/arcade-report/lasv-dev-build/Release/menu_layout_preview.exe'
    service=Native(native.resolve(),data.resolve(),exe_data.resolve());atexit.register(service.close)
    class Handler(BaseHTTPRequestHandler):
        def reply(self,data,mime='application/json',status=200):
            if not isinstance(data,bytes):data=json.dumps(data).encode()
            self.send_response(status);self.send_header('Content-Type',mime);self.send_header('Content-Length',str(len(data)));self.send_header('Cache-Control','no-store');self.end_headers();self.wfile.write(data)
        def do_GET(self):
            path=urlparse(self.path).path
            if path=='/api/lettering/catalog':return self.reply(service.lettering.catalog(CACHE))
            if path.startswith('/game-contexts/'):
                original=path.startswith('/game-contexts/original/')
                ident=path.rsplit('/',1)[-1].removesuffix('.jpg')
                context=service.lettering.context_by_id.get(ident)
                if context:
                    file=(REPO/'work/menu-font-comparison'/context['original']) if original else service.lettering.context_root/context['background']
                    if file.is_file():return self.reply(file.read_bytes(),'image/jpeg')
            if path=='/api/catalog':
                query=parse_qs(urlparse(self.path).query)
                menu_set=query.get('menuSet',['current'])[0]
                platform=query.get('platform',['ps5'])[0]
                catalog=service.catalog(menu_set,platform);menu_catalog=catalog['menus']
                layout_file=pause_proposal.draft_name(platform) if menu_set==pause_proposal.MENU_SET else platform_settings.draft_name(platform) if menu_set==platform_settings.MENU_SET else 'layout-settings-mockup.json' if menu_set==settings_mockup.MENU_SET else 'layout.json'
                saved=None
                try:
                    saved=validate_profile(migrate_centering(platform_settings.migrate_profile(json.loads((CACHE/layout_file).read_text())),menu_catalog))
                    if menu_set==settings_mockup.MENU_SET and saved.get('metadata',{}).get('proposalRevision')!=catalog['profile']['metadata']['proposalRevision']:saved=None
                    if catalog.get('rowBank'):
                        if saved.get('metadata',{}).get('menuSet')!=menu_set:raise ValueError('Wrong menu draft')
                        if saved.get('metadata',{}).get('platform')!=platform:raise ValueError('Wrong platform draft')
                        platform_settings.organized(catalog,saved)
                except (ValueError,OSError,TypeError):saved=None
                return self.reply(dict(**catalog,saved_profile=saved,fields=FIELDS,menuSet=menu_set))
            if path.startswith('/textures/'):
                name=path.rsplit('/',1)[-1]
                if name[:-4].isdigit() and name.endswith('.png') and (CACHE/name).is_file():return self.reply((CACHE/name).read_bytes(),'image/png')
            if path.startswith('/buttons/'):
                rel=Path(path.removeprefix('/buttons/'));base=REPO/'assets/enhancements/buttons/custom';p=(base/rel).resolve()
                if p.is_relative_to(base.resolve()) and p.suffix=='.png' and p.is_file():return self.reply(p.read_bytes(),'image/png')
            if path=='/lettering':path='/lettering.html'
            if path in ('/','/index.html','/editor.js','/editor.css','/lettering.html','/lettering.js','/lettering.css'):
                file=HERE/('index.html' if path=='/' else path[1:]);return self.reply(file.read_bytes(),{'.html':'text/html; charset=utf-8','.js':'text/javascript; charset=utf-8','.css':'text/css; charset=utf-8'}[file.suffix])
            self.reply({'error':'Not found'},status=404)
        def do_POST(self):
            try:
                length=int(self.headers.get('Content-Length',0))
                if length>2000000:raise ValueError('Request too large')
                payload=json.loads(self.rfile.read(length))
                if self.path=='/api/lettering/render':return self.reply(service.render_lettering(payload))
                if self.path=='/api/lettering/validate':return self.reply(service.lettering.validate(payload))
                if self.path=='/api/lettering/save':
                    draft=service.lettering.validate(payload);destination=CACHE/'lettering-layout.json'
                    destination.write_text(json.dumps(draft,indent=2,ensure_ascii=False)+'\n',encoding='utf-8');return self.reply({'saved':str(destination)})
                if self.path=='/api/render':return self.reply(service.render(payload))
                if self.path=='/api/save':
                    if payload.get('metadata',{}).get('menuSet') in (platform_settings.MENU_SET,pause_proposal.MENU_SET):payload=platform_settings.migrate_profile(payload)
                    menu_set=payload.get('metadata',{}).get('menuSet','current');platform=payload.get('metadata',{}).get('platform','ps5');catalog=service.catalog(menu_set,platform);menu_catalog=catalog['menus']
                    if catalog.get('rowBank'):menu_catalog=platform_settings.organized(catalog,payload)
                    p=validate_profile(migrate_centering(payload,menu_catalog))
                    for ident,edit in p.get('content',{}).items():
                        if ident not in menu_catalog:raise ValueError('Unknown menu')
                        edited_menu(menu_catalog[ident],edit)
                    name=pause_proposal.draft_name(platform) if menu_set==pause_proposal.MENU_SET else platform_settings.draft_name(platform) if menu_set==platform_settings.MENU_SET else 'layout-settings-mockup.json' if menu_set==settings_mockup.MENU_SET else 'layout.json'
                    destination=CACHE/name;destination.write_text(json.dumps(p,indent=2)+'\n')
                    return self.reply({'saved':str(destination),'runtimeSourceUpdated':False})
                self.reply({'error':'Not found'},status=404)
            except Exception as e:self.reply({'error':str(e)},status=400)
        def log_message(self,*args):pass
    server=ThreadingHTTPServer(('127.0.0.1',args.port),Handler);url=f'http://127.0.0.1:{server.server_port}/'
    (CACHE/'server.json').write_text(json.dumps({'url':url,'pid':os.getpid()}));print(url,flush=True)
    if not args.no_open:webbrowser.open(url)
    try:server.serve_forever()
    except KeyboardInterrupt:pass
    finally:server.server_close()
if __name__=='__main__':main()
