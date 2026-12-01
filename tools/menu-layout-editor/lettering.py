"""Editable native sprite lettering metadata and validated, portable drafts."""
from __future__ import annotations
import copy
import hashlib
import json
import math
from pathlib import Path
import struct
import zlib
from font9_mapping import encode_text
from screen_layout import POSITION_ID

HERE = Path(__file__).resolve().parent
SCHEMA = 'outrun.menu-lettering.v1'
LIMITS = {'x':(-2048,2048),'y':(-2048,2048),'capHeight':(1,128),
          'inkWidth':(0,2048),'anchor':(0,2),'lineStep':(1,256),
          'color':(0,0xffffff),'letterSpacing':(-10,64),
          'wordSpacing':(-10,256),'scaleX':(.1,8)}
INTEGER = {'x','y','capHeight','inkWidth','anchor','lineStep','color'}

class Lettering:
    def __init__(self, data):
        source=(HERE/'sprite_labels.json').read_bytes()
        widget_source=(HERE/'lettering_widgets.json').read_bytes()
        self.base=hashlib.sha256(source+widget_source).hexdigest()
        font=json.loads((HERE.parents[1]/'assets/enhancements/fonts/font9.json').read_text(encoding='utf-8'))
        self.advances=[glyph['advance']for glyph in font['glyphs']]
        self.labels=[]
        for index,label in enumerate(json.loads(source)):
            left,top,right,bottom=label['rect']
            self.labels.append(dict(id=index,key=f"{label['token']:08x}:"+','.join(map(str,label['rect'])),
                token=label['token'],rect=label['rect'],text=label['text'],
                x=label['ink'][0]-left,y=label['ink'][1]-top,
                capHeight=label['capHeight'],inkWidth=label.get('inkWidth',right-left),
                anchor=label.get('anchor',0),lineStep=label.get('lineStep',17),color=label['color'],
                letterSpacing=label.get('letterSpacing',0),wordSpacing=label.get('wordSpacing',0),
                scaleX=label.get('scaleX',1)))
        self.scenes=[]
        lookup={(label['token'],tuple(label['rect'])):label['id'] for label in self.labels}
        for bank,name,count in [(0x44,'SUMO_FE',224),(0x2c,'ETC',319)]:
            raw=zlib.decompress((data/f'Sprani/ani_SPRANI_{name}_CVT.sz').read_bytes())[4:]
            word=lambda p:struct.unpack_from('<I',raw,p)[0]
            for index in range(count):
                address=word(index*4);ids=set()
                for i in range(word(address+8)):
                    footage=word(address+12)+i*24
                    for j in range(word(footage+12)):
                        frame=word(footage+16)+j*20
                        rect=tuple(struct.unpack_from('<4f',raw,frame+4))
                        label=lookup.get(((bank<<16)|word(frame),rect))
                        if label is not None:ids.add(label)
                if not ids:continue
                root=word(address+4)+(word(address)-1)*36
                duration=struct.unpack_from('<f',raw,root+8)[0]
                frames=max(1,min(10000,int(duration)))
                title=' / '.join(self.labels[i]['text'].replace('\n',' ') for i in sorted(ids)[:3])
                self.scenes.append(dict(token=(bank<<16)|index,frame=min(60,(frames-1)//2),
                    frames=frames,labels=sorted(ids),title=title[:95]+f' [{bank:02x}:{index:03}]'))
        for widget in json.loads(widget_source):
            self.labels.append(dict(id=len(self.labels),token=0,rect=[0,0,0,0],**widget))
        self.by_key={label['key']:label for label in self.labels}
        # Frame 60 is a transition between AUTOMATIC and MANUAL, not a stable pose.
        for scene in self.scenes:
            if scene['token']==0x440045:scene['frame']=25
        self.context_root=HERE.parents[1]/'work/menu-layout-editor/game-contexts'
        self.contexts=[]
        path=self.context_root/'catalog.json'
        if path.exists():
            contexts=json.loads(path.read_text(encoding='utf-8'))
            if contexts.get('schema')=='outrun.menu-contexts.v1' and contexts.get('baseline')==self.base:
                self.contexts=contexts['contexts']
        self.context_by_id={c['id']:c for c in self.contexts}
        for scene in self.scenes:
            scene['contexts']=[c['id'] for c in self.contexts if any(i['token']==scene['token'] for i in c['instances'])]

    def context(self,payload):
        ident=payload.get('context')
        if ident is None:return None
        if ident not in self.context_by_id:raise ValueError('Unknown game context')
        context=self.context_by_id[ident]
        if not any(i['token']==payload['scene'] for i in context['instances']):raise ValueError('This menu layer is not present in that game context')
        return context

    def empty(self):return dict(schema=SCHEMA,base=self.base,units='640 x 480 game screen units',coordinateSystem='screen-640x480',edits={},positions={})

    def validate(self, draft):
        if not isinstance(draft,dict) or draft.get('schema')!=SCHEMA:raise ValueError('Unsupported lettering draft')
        if draft.get('base')!=self.base:raise ValueError('Draft targets a different label baseline; keep the file for manual reconciliation')
        edits=draft.get('edits',{})
        if not isinstance(edits,dict):raise ValueError('Invalid edits')
        result=self.empty()
        for key,fields in edits.items():
            if key not in self.by_key or not isinstance(fields,dict):raise ValueError('Unknown text element')
            clean={}
            for field,value in fields.items():
                if field=='text':
                    if not isinstance(value,str) or not value.strip() or len(value)>512 or value.count('\n')>8:raise ValueError('Text must contain 1–512 characters and at most nine lines')
                    encode_text(value)
                else:
                    if field not in LIMITS or type(value) not in (int,float) or not math.isfinite(value):raise ValueError('Invalid property: '+field)
                    low,high=LIMITS[field]
                    integral=field in INTEGER and not (field=='capHeight' and self.by_key[key].get('binding'))
                    if not low<=value<=high or integral and int(value)!=value:raise ValueError('Out-of-range property: '+field)
                clean[field]=value
            result['edits'][key]=clean
        positions=draft.get('positions',{})
        if not isinstance(positions,dict)or len(positions)>10000:raise ValueError('Invalid screen positions')
        for ident,fields in positions.items():
            if not isinstance(ident,str)or not POSITION_ID.fullmatch(ident)or not isinstance(fields,dict):raise ValueError('Invalid screen element')
            clean={}
            for field,value in fields.items():
                if field not in ('x','y')or type(value)not in (int,float)or not math.isfinite(value)or not -4096<=value<=4096:raise ValueError('Invalid screen coordinate')
                clean[field]=value
            if clean:result['positions'][ident]=clean
        return result

    def request(self, payload):
        draft=self.validate(payload['draft'])
        scene=next((s for s in self.scenes if s['token']==payload['scene']),None)
        if scene is None:raise ValueError('Unknown scene')
        frame=int(payload.get('frame',scene['frame']))
        if not 0<=frame<scene['frames']:raise ValueError('Frame outside this scene')
        lines=[f"scene\t{scene['token']} {frame}",f"original\t{int(bool(payload.get('original')))}"]
        context=self.context(payload)
        if context:
            for instance in context.get('hitInstances',context['instances']) if payload.get('_hitTest') else context['instances']:
                values=[instance['token'],instance['frame'],instance['layer'],*instance['matrix']]
                lines.append('instance\t'+' '.join(map(str,values)))
        for label in self.labels:
            current={**label,**draft['edits'].get(label['key'],{})}
            widget=None
            if label.get('binding'):
                widget=next((w for w in context.get('widgets',[]) if w['key']==label['key']),None) if context else None
                if widget is None:continue
                current={**current,'text':draft['edits'].get(label['key'],{}).get('text',widget['text'])}
            left,top,_,_=label['rect']
            values=[label['id'],current['x']+left,current['y']+top,current['capHeight'],current['inkWidth'],current['anchor'],current['lineStep'],current['color'],current['letterSpacing'],current['wordSpacing'],current['scaleX'],encode_text(current['text']).hex()]
            lines.append(('widget' if widget else 'label')+'\t'+' '.join(map(str,values)))
        return '\n'.join(lines)+'\n'

    def catalog(self, cache):
        saved=None
        try:saved=self.validate(json.loads((cache/'lettering-layout.json').read_text(encoding='utf-8')))
        except (ValueError,OSError,TypeError):pass
        return dict(labels=self.labels,scenes=self.scenes,baseline=self.empty(),saved=saved,
                    contexts=self.contexts,limits=LIMITS,integer=sorted(INTEGER))
