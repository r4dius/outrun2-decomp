#!/usr/bin/env python3
"""Prepare PSP actors for the Vita's existing renderer, including their PSP draw tables.

Inputs are read only. The separate output directory is selected by vita_actor_pack.
GE vertices are expanded once offline; bones, weights, morph frames and texture
indices survive. This is a transport adapter, not a claim of a native GE/GXM path.
"""
from pathlib import Path
import argparse, collections, json, math, struct, sys, zlib

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'work/psp'))
from psp_pmt import Pmt
from psp_textures import decode as texture_decode
from convert_stage import dds_rgba, halve
from PIL import Image
from io import BytesIO

NONE = 0xffffffff
GRAPH = 0x57000000
PLAYER, RIVALS, TRAFFIC, CHARACTERS, SHARED = 1, 2, 4, 8, 16
ADDITIVE_OVERLAY = 0x80000000  # Vita-only material bit, interpreted by its flush overlay.
def words(d, a, n=1):
    x = struct.unpack_from('<%dI' % n, d, a)
    return x[0] if n == 1 else x
def floats(d, a, n): return struct.unpack_from('<%df' % n, d, a)
def raw(path):
    b = Path(path).read_bytes()
    try: return zlib.decompress(b)
    except zlib.error: return b
def gf(x): return struct.unpack('<f', struct.pack('<I', x << 8))[0]
class Buffer:
    def __init__(self): self.b = bytearray()
    def alloc(self, payload, align=4):
        self.b += bytes(-len(self.b) % align)
        at = len(self.b); self.b += payload; return at
    def put(self, at, *v): struct.pack_into('<%dI' % len(v), self.b, at, *v)
    def integers(self, *v): return self.alloc(struct.pack('<%dI' % len(v), *v))

class PE:
    def __init__(self, path):
        self.d = Path(path).read_bytes(); p = words(self.d, 60)
        self.base = words(self.d, p + 52)
        n = struct.unpack_from('<H', self.d, p + 6)[0]
        opt = struct.unpack_from('<H', self.d, p + 20)[0]
        self.sections = [words(self.d, p + 24 + opt + i * 40 + 8, 4) for i in range(n)]
    def read(self, a, n):
        for size, va, stored, off in self.sections:
            x = a - self.base - va
            if 0 <= x and x + n <= stored: return self.d[off+x:off+x+n]
        raise ValueError('PC address outside file: %x' % a)
    def u(self, a): return words(self.read(a, 4), 0)
    def string(self,a):
        b=bytearray()
        for k in range(512):
            c=self.read(a+k,1)
            if c==b'\0':return b.decode('ascii').lstrip('\\').replace('\\','/')
            b+=c
        raise ValueError('Unterminated PC asset path')

class ELF:
    def __init__(self, path):
        self.d = Path(path).read_bytes(); assert self.d[:7] == b'\x7fELF\x01\x01\x01'
        ph = words(self.d, 28); n = struct.unpack_from('<H', self.d, 44)[0]
        self.segments = [words(self.d, ph+i*32, 8) for i in range(n)]
    def read(self, a, n):
        for typ, off, va, pa, size, mem, flags, align in self.segments:
            if typ == 1 and va <= a and a+n <= va+size: return self.d[off+a-va:off+a-va+n]
        raise ValueError('PSP address outside file: %x' % a)
    def u(self, a): return words(self.read(a, 4), 0)
    def find(self, payload):
        out = []
        for typ, off, va, pa, size, mem, flags, align in self.segments:
            if typ != 1: continue
            at = off
            while (at := self.d.find(payload, at, off+size)) >= 0:
                if at % 4 == 0: out.append(va+at-off)
                at += 1
        return out

def psp_car_tables(pc, psp):
    """Find by structure, then prove all thirty resource identities and 44 LOD roots."""
    original = pc.read(0x5b0cb8, 30*296)
    candidates = []
    for a in psp.find(struct.pack('<2I', 0x10000, 0x10004)):
        try:
            data = psp.read(a, len(original))
            if all(words(data, i*296) == words(original, i*296) for i in range(30)): candidates.append((a, data))
        except ValueError: pass
    assert len(candidates) == 1, ('PSP player layout candidates', candidates)
    player_addr, player = candidates[0]
    banks = [pc.u(pc.u(pc.u(pc.u(0x650500+i*68)))) >> 16 for i in range(44)]
    # Find F50's descriptor, its five-entry LOD list, then the array of 0x44-byte records.
    first = psp.find(struct.pack('<2I', banks[0]*65536+2, banks[0]*65536))
    roots = []
    for descriptor in first:
        for link in psp.find(struct.pack('<2I', descriptor, 0)):
            for lod in psp.find(struct.pack('<2I', link, link)):
                for rec in psp.find(struct.pack('<I', lod)):
                    try:
                        pointers = [psp.u(rec+i*68) for i in range(44)]
                        if all(psp.u(psp.u(psp.u(p))) >> 16 == banks[i] for i,p in enumerate(pointers)): roots.append((rec,pointers))
                    except (ValueError, struct.error): pass
    assert len(roots) == 1, ('PSP rival root candidates', roots)
    graph = Buffer(); result = []
    def obj_list(a):
        if not a: return 0
        data = bytearray()
        for i in range(1024):
            entry = psp.read(a+i*16, 16)
            if words(entry, 0) == NONE: data += struct.pack('<I', NONE); break
            data += entry
        else: raise ValueError('Unterminated PSP actor attachment list')
        return GRAPH+graph.alloc(data)
    for i, ptr in enumerate(roots[0][1]):
        links = []
        for lod in range(5):
            link = psp.u(ptr+lod*4)
            if not link: links.append(0); continue
            d, d2 = words(psp.read(link, 8), 0, 2)
            near = lod <= 1
            block = bytearray(psp.read(d, 160 if near else 56))
            assert words(block,0) >> 16 == banks[i]
            if near: struct.pack_into('<I', block, 156, obj_list(words(block,156)))
            newd = GRAPH+graph.alloc(block)
            newd2 = 0
            if d2:
                block = bytearray(psp.read(d2, 108 if near else 36))
                if near: struct.pack_into('<I',block,104,obj_list(words(block,104)))
                newd2 = GRAPH+graph.alloc(block)
            links.append(GRAPH+graph.integers(newd,newd2))
        result.append(GRAPH+graph.integers(*links))
    player = bytearray(player)
    # PSP flag-2 meshes are shadow-volume source triangles, not GE display lists.
    # The current Vita policy skips unconsumed PC volumes; do not feed a GE pointer
    # into that PC-only volume builder. Flat shadows remain ordinary PSP geometry.
    for i in range(30):
        struct.pack_into('<I', player, i*296+8, NONE)
        struct.pack_into('<I', player, i*296+16, NONE)
    return bytes(player), result, bytes(graph.b), dict(player_address=hex(player_addr), rival_records_address=hex(roots[0][0]), banks=banks)

def prove_actor_external_lists(psp):
    # MIPS instructions in the supplied PSP executable, not guesses from a PMT.
    proof={0x3c28:0x3c08df00,0x3c30:0x250800a2,0x3c48:0x3c082100,
           0x3c50:0x25080001,0x3c38:0x3c08e200,0x3c40:0x2508ffff,
           0x3d7c:0x0c0063e2,0x3d80:0x00e02825,0x3d88:0x0c0063e2,
           0x3d8c:0x34040001}
    for address,instruction in proof.items():
        assert psp.u(address)==instruction, ('PSP external-list builder changed',hex(address))
    return dict(builder='0x3b48..0x3d8c',registration='0x18f88',
                call0=dict(blend_enable=True,blend='0xa2',destination_fixed='0xffffff'),
                equation='destination + source * source_alpha',
                instructions={hex(k):hex(v) for k,v in proof.items()})

def vertex_layout(t):
    assert not t & 0x801800, 'Through/indexed PSP actor vertices unsupported'
    types = dict(uv=t&3, colour=(t>>2)&7, normal=(t>>5)&3, pos=(t>>7)&3, weight=(t>>9)&3)
    wc = ((t>>14)&7)+1 if types['weight'] else 1
    frames = ((t>>18)&7)+1
    assert wc <= 4 and frames <= 4
    off=0; alignment=1; fields={}
    for name,count in [('weight',wc),('uv',2),('colour',1),('normal',3),('pos',3)]:
        typ=types[name]
        size=({0:0,4:2,5:2,6:2,7:4}[typ] if name=='colour' else {0:0,1:1,2:2,3:4}[typ])
        if not size: continue
        off=(off+size-1)//size*size; fields[name]=(off,count,size,typ);off+=count*size;alignment=max(alignment,size)
    one=(off+alignment-1)//alignment*alignment
    assert 'pos' in fields
    return fields,one,frames,wc

def vertices(p, st, count):
    t=st[0x12];fields,one,frames,wc=vertex_layout(t)
    uvs=[gf(st.get(c,default)) for c,default in [(0x48,0x3f8000),(0x49,0x3f8000),(0x4a,0),(0x4b,0)]]
    fvf=0x110+(2 if wc==1 else 2+wc*2)+(0x40 if 'colour' in fields else 0)
    streams=[bytearray() for _ in range(frames)]
    for i in range(count):
        for frame in range(frames):
            base=16+st[1]+(i*frames+frame)*one
            def get(name):
                off,n,size,typ=fields[name];fmt={1:'b',2:'h',4:'f'}[size]
                if name in ('uv','weight') and size<4: fmt=fmt.upper()
                v=struct.unpack_from('<%d%s'%(n,fmt),p.d,base+off)
                div=({1:128.,2:32768.}.get(size,1) if name in ('uv','weight') else {1:127.,2:32767.}.get(size,1))
                return [x/div for x in v]
            pos=get('pos');normal=get('normal') if 'normal' in fields else [0,1,0]
            if st.get(0x51,1): normal=[-x for x in normal]
            w=get('weight') if wc>1 else []
            if w: assert abs(sum(w)-1)<.025, ('PSP skin weights do not sum to one',w)
            # PSP stores every weight; D3D XYZBn implies the final one.
            # Keep authored first weights exactly, including fixed-point rounding.
            vals=pos+w[:-1]+normal
            assert all(math.isfinite(x) for x in vals)
            dst=streams[frame];dst+=struct.pack('<%df'%len(vals),*vals)
            if 'colour' in fields:
                off,n,size,typ=fields['colour'];v=int.from_bytes(p.d[base+off:base+off+size],'little')
                from psp_textures import clut_colour
                rgba=clut_colour({4:0,5:1,6:2,7:3}[typ],v)
                dst+=bytes((rgba[2],rgba[1],rgba[0],rgba[3]))
            uv=get('uv') if 'uv' in fields else [0,0]
            dst+=struct.pack('<2f',uv[0]*uvs[0]+uvs[2],uv[1]*uvs[1]+uvs[3])
    return (fvf,len(streams[0])//count,frames),streams

def ge_draws(p, start, default_pass):
    st={0x21:default_pass,0xdf:0x32,0x51:1};out=[];active=set()
    def walk(pc, depth=0):
        assert depth<=16 and pc not in active
        active.add(pc);entry=pc
        for _ in range(50000):
            x=p.w(pc);c=x>>24;a=x&0xffffff
            if c==11: active.remove(entry);return
            if c==10:
                if a<=2:
                    # PSP BOOT 3B48..3D8C constructs/registers these lists.
                    # CALL 0 enables ABE and ALPHA=A2, E1=FFFFFF: SrcAlpha + One.
                    # Ignoring its blend state makes the reflection overwrite paint.
                    st['external']=a
                    if a==0:
                        st['texture']='environment';st[0x1e]=1;st[0x21]=1;st[0xdf]=0xa2;st[0xe1]=0xffffff
                    elif a==1:
                        st[0xdf]=0x32;st[0x1e]=0
                else:
                    assert a%4==0 and a+20<=len(p.d)
                    if p.w(a)>>24==0x1e: st['texture']=a;st['external']=None
                    walk(a,depth+1)
            else: st[c]=a
            if c==4:
                assert (a>>16)&7 in (3,4,5), 'Unsupported PSP actor primitive'
                assert 0x12 in st and 1 in st
                out.append((a&65535,(a>>16)&7,dict(st)))
            pc+=4
        raise ValueError('PSP GE list without RET')
    walk(start);return out

def cube_dds():
    # Zero contribution for additive reflection until a real reflection is bound.
    # R12's opaque grey placeholder painted every car grey.
    d=bytearray(dds_rgba(4,4,[(4,4,bytes([0,0,0,0])*16)]))
    struct.pack_into('<I',d,112,0xfe00)
    return bytes(d[:128])+bytes(d[128:])*6

def compact_dds(levels):
    """Standard DDS BC1/BC3. GXM retains these blocks in GPU memory."""
    alpha=any(x!=255 for x in levels[0][2][3::4])
    fmt='DXT5' if alpha else 'DXT1';blocks=[];header=None
    for w,h,rgba in levels:
        image=Image.frombytes('RGBA',(w,h),rgba)
        if not alpha:image=image.convert('RGB')
        out=BytesIO();image.save(out,format='DDS',pixel_format=fmt);data=bytearray(out.getvalue())
        assert data[:4]==b'DDS ' and data[84:88]==fmt.encode()
        assert len(data)==128+max(1,(w+3)//4)*max(1,(h+3)//4)*(16 if alpha else 8)
        if alpha:
            # Improve alpha endpoints independently of RGB. The bundled encoder
            # can lose thin PSP masks; the explicit 0/255 mode often preserves
            # their few authored alpha levels exactly, at the same GPU byte size.
            block=0
            for by in range(0,h,4):
                for bx in range(0,w,4):
                    values=[rgba[(min(h-1,by+y)*w+min(w-1,bx+x))*4+3] for y in range(4) for x in range(4)]
                    data[128+block*16:136+block*16]=alpha_block(values);block+=1
        if header is None:header=bytearray(data[:128])
        blocks.append(data[128:])
    flags=words(header,8)|0x20000
    struct.pack_into('<I',header,8,flags);struct.pack_into('<I',header,20,len(blocks[0]));struct.pack_into('<I',header,28,len(levels))
    struct.pack_into('<I',header,108,0x1000|(0x400008 if len(levels)>1 else 0))
    return bytes(header)+b''.join(blocks)

def alpha_block(values):
    lo,hi=min(values),max(values);inner=[a for a in values if 0<a<255]
    pairs=[(hi,lo),(min(inner),max(inner)) if inner else (0,255)]
    best=None
    for a,b in pairs:
        palette=[a,b]
        if a>b:palette += [((7-i)*a+i*b)//7 for i in range(1,7)]
        else:palette += [((5-i)*a+i*b)//5 for i in range(1,5)]+[0,255]
        index={x:min(range(8),key=lambda i:abs(palette[i]-x)) for x in set(values)}
        error=sum((palette[index[x]]-x)**2 for x in values)
        if best is None or error<best[0]:
            bits=sum(index[x]<<(3*i) for i,x in enumerate(values))
            best=(error,bytes((a,b))+bits.to_bytes(6,'little'))
    return best[1]

def convert(path, aliases=None):
    p=Pmt(raw(path));p.h2=0 if not p.h3 else p.h2;tables=[p.w(p.objects_n*56+i*4) for i in range(p.textures_n)]
    assert len(set(tables))==len(tables)
    ti={a:i for i,a in enumerate(tables)};textures=[]
    for a in tables:
        w,h,rgba,fmt,swz=texture_decode(p,a)
        assert len(rgba)==w*h*4
        levels=[(w,h,rgba)]
        # The actual PMT loader requests four levels. An incomplete chain makes
        # D3DX decode the ENTIRE compressed texture to RGBA to generate them.
        # Supply every requested mip, including rectangular/tiny final levels.
        while len(levels)<4 and max(levels[-1][:2])>1: levels.append(halve(*levels[-1]))
        textures.append(compact_dds(levels))
    env=len(textures);textures.append(cube_dds())
    objects=[];stats=collections.Counter()
    for oi,o in enumerate(p.objects):
        nodes=p.nodes(o);groups=collections.OrderedDict();materials=[];colours=[];material_map={};prims=[];meshes=[]
        for mesh in p.meshes(o):
            selected=collections.defaultdict(lambda:[[],[]])
            for pas in range(2):
                if not mesh[pas]: continue
                dl=mesh[2+pas]
                if dl&2:
                    stats['shadow_source_meshes']+=1;continue
                for count,primitive,st in ge_draws(p,dl&~1,pas):
                    if count<3:continue
                    layout,streams=vertices(p,st,count)
                    if layout not in groups:groups[layout]=dict(streams=[bytearray() for _ in streams],indices=[],draws=[],vertex_map={})
                    gi=list(groups).index(layout);group=groups[layout]
                    tex=st.get('texture');textured=bool(st.get(0x1e,1))
                    environment=tex=='environment' and textured
                    texid=env if environment else ti[tex] if textured and tex is not None else NONE
                    col=tuple(st.get(c,default) for c,default in [(0x56,0x7f7f7f),(0x55,0x7f7f7f),(0x54,0),(0x58,255)])
                    wrap=st.get(0xc7,0)
                    if environment:wrap=0x101
                    layer=0x20000|((3 if wrap&1 else 1)<<10)|((3 if wrap&256 else 1)<<13)
                    layer|=8 if environment else 0x100 # cube texgen or regular diffuse UVs
                    blend=st.get(0xdf,0x32)
                    assert blend in (0x32,0xa2), ('Unsupported actor blend',hex(blend))
                    if blend==0xa2:assert st.get(0xe1)==0xffffff, 'Nonwhite fixed destination blend'
                    flags=(0x1400 if blend==0xa2 else 0x5400)|(2 if not st.get(0x1d,1) else 0)
                    if environment:flags|=ADDITIVE_OVERLAY
                    key=(texid,col,layer,flags)
                    if key not in material_map:
                        ci=len(colours);colours.append(col);material_map[key]=len(materials)
                        materials.append([ci,flags,layer,0,0,0,texid,0x22400,0,0,0,NONE,0x22400,0,0,0,NONE,0x22400,0,0,0,NONE])
                    mi=material_map[key]
                    # Actors in this archive use strips. The retail generic PMT
                    # flush always issues strips, regardless of the range tag.
                    assert primitive==4, 'Actor transport requires triangle strips'
                    inds=[];stride=layout[1]
                    for vi in range(count):
                        keybytes=b''.join(stream[vi*stride:(vi+1)*stride] for stream in streams)
                        index=group['vertex_map'].get(keybytes)
                        if index is None:
                            index=len(group['streams'][0])//stride;assert index<65536
                            group['vertex_map'][keybytes]=index
                            for dst,source in zip(group['streams'],streams):dst+=source[vi*stride:(vi+1)*stride]
                        inds.append(index)
                    di=len(group['draws']);group['draws'].append((mi,inds))
                    selected[gi][pas].append(di)
                    stats['source_draws']+=1;stats['source_vertex_references']+=count;stats['weighted_draws']+=layout[0]&14!=2;stats['morph_draws']+=layout[2]>1
            first=len(prims)
            for gi,passes in sorted(selected.items()):
                group=list(groups.values())[gi];merged=[]
                for pas,drawids in enumerate(passes):
                    batches=collections.OrderedDict();sequence=0;last=None
                    for di in drawids:
                        mi,indices=group['draws'][di]
                        # Opaque draws may share state; alpha keeps authored order.
                        if pas and mi!=last:sequence+=1
                        key=(mi,sequence if pas else 0);last=mi
                        dest=batches.setdefault(key,[])
                        if dest:
                            if len(dest)&1:dest.append(dest[-1])
                            dest.extend((dest[-1],indices[0]))
                        dest+=indices
                    ids=[]
                    for (mi,_),indices in batches.items():ids.append(len(group['draws']));group['draws'].append((mi,indices))
                    merged.append(ids)
                prims.append((gi,merged))
            meshes.append((first,len(prims)-first))
        objects.append(dict(nodes=nodes,groups=groups,materials=materials,colours=colours,prims=prims,meshes=meshes,
                            matrices=p.d[16+o[13]:16+o[13]+o[12]*64]))
    if aliases is not None:objects=[objects[i] for i in aliases]
    packed,info=write_model(objects,textures)
    return packed,dict(psp_objects=p.objects_n,psp_textures=p.textures_n,environment_slot=env,compressed_texture_bytes=sum(len(t)-128 for t in textures[:-1]),**info,**stats)

def write_model(objects,textures):
    s=Buffer();v=Buffer();oc=len(objects);tc=len(textures)
    s.integers(0,oc,tc,0,0,0);obj=s.alloc(bytes(60*oc));s.alloc(bytes(4*(tc+1)));xpr=s.alloc(b'XPR0'+bytes(8));tr=s.alloc(bytes(20*tc))
    for i,t in enumerate(textures):off=v.alloc(t,128);s.put(tr+i*20,0x40001,off,0,0,len(t)-128)
    texbytes=len(v.b)
    vertexbytes=0;draw_records=0;unique_vertices=0
    for oi,ob in enumerate(objects):
        q=[0]*15;hdr=s.alloc(bytes(52));q[5]=q[6]=hdr
        q[7]=s.alloc(b''.join(struct.pack('<I4f9I',n['flags'],*n['centre'],n['radius'],n['lod_bias']&NONE,n['animation'],n['matrix'],n['child'],n['sibling'],*n['mesh']) for n in ob['nodes']))
        q[8]=s.alloc(b''.join(struct.pack('<2I',*m) for m in ob['meshes']))
        groups=list(ob['groups'].items());ordered=[];primdata=[];ranges=[]
        for _,g in groups:g['indices']=[]
        for gi,passes in ob['prims']:
            first=[];counts=[]
            for p in passes:
                first.append(len(ordered) if p else NONE);counts.append(len(p))
                for di in p:
                    mi,indices=groups[gi][1]['draws'][di];g=groups[gi][1];start=len(g['indices']);g['indices']+=indices
                    count=len(indices)-2
                    ordered.append((0,mi,len(ranges),1,0,0,0,0));ranges.append((6,start,count,count))
            primdata.append((gi,first[0],first[1],counts[0],counts[1]))
        q[9]=s.alloc(b''.join(struct.pack('<5I',*p) for p in primdata))
        q[10]=s.alloc(b''.join(struct.pack('<8I',*d) for d in ordered))
        q[11]=s.alloc(b''.join(struct.pack('<4I',*r) for r in ranges))
        q[13]=s.alloc(b''.join(struct.pack('<22I',*m) for m in ob['materials']))
        q[14]=len(s.b)
        def rgb(x):return [(x&255)/127.,((x>>8)&255)/127.,((x>>16)&255)/127.]
        for dm,am,em,alpha in ob['colours'] or [(0x7f7f7f,0x7f7f7f,0,255)]:
            s.alloc(struct.pack('<17fI',*rgb(dm),(alpha&255)/255.,*rgb(am),0,0,0,0,0,*rgb(em),0,20,0))
        q[12]=s.alloc(bytes(44*len(groups)));q[3]=s.alloc(bytes(24*len(groups)*len(ob['materials'])))
        q[2]=s.alloc(bytes(16*len(groups)));q[1]=s.alloc(bytes(4*len(groups)))
        for gi,(layout,g) in enumerate(groups):
            fvf,stride,frames=layout;vb=len(g['streams'][0]);ib=len(g['indices'])*2;vertexbytes+=vb*frames;unique_vertices+=vb//stride
            s.put(q[12]+gi*44,frames,0,0,0,0,0,ib,vb,fvf,stride,2 if frames>1 else 0)
            for fi,data in enumerate(g['streams']):
                off=v.alloc(data,16);desc=s.integers(0,off,0);s.put(q[2]+gi*16+fi*4,desc)
            off=s.alloc(struct.pack('<%dH'%len(g['indices']),*g['indices']),16);desc=s.integers(0,off,0);s.put(q[1]+gi*4,desc)
        q[4]=s.alloc(ob['matrices'] or bytes(64),16)
        s.put(hdr,q[7],q[4],q[8],q[9],q[10],q[11],q[12],q[13],q[14],len(groups),len(ordered),len(ob['materials']),max(1,len(ob['colours'])))
        s.put(obj+oi*60,*q)
        draw_records+=len(ordered)
    s.put(xpr+4,12+tc*20+texbytes,12+tc*20)
    data=struct.pack('<4I',oc,tc,len(s.b),len(v.b))+s.b+v.b
    return zlib.compress(data,9),dict(objects=oc,textures=tc,system_bytes=len(s.b),video_bytes=len(v.b),vertex_bytes=vertexbytes,unique_vertices=unique_vertices,draw_records=draw_records,raw_bytes=len(data))

def build(args):
    args.output.mkdir(parents=True,exist_ok=True)
    pc=PE(args.pc/'OR2006C2C.EXE');psp=ELF(args.boot)
    player,lods,graph,tableinfo=psp_car_tables(pc,psp)
    report=dict(table_proof=tableinfo,external_list_proof=prove_actor_external_lists(psp),files={});assets=[];hands=[];cube_keys={}
    header=(ROOT/'src/platform/frontend_vehicle_data.hpp').read_text()
    import re
    names=re.findall(r'"(CARS/obj_plcar_[^"]+)"',header)
    assert len(names)==30
    ids=[words(player,i*296)>>16 for i in range(30)]
    allnames=[]
    for i,n in enumerate(names):allnames.append((n,PLAYER,ids[i],pc.u(0x5b2fe4+i*8)))
    # The first object's resource identity identifies the exact bank of each rival.
    for i,n in enumerate(names):
        rc=n.lower().replace('obj_plcar_','obj_rc_').replace('f430sp_t','f430_t').replace('360m_t','360sp_t')
        allnames.append((rc,RIVALS,tableinfo['banks'][i],0))
    allnames.append(('Cars/obj_othcar_pmt.sz',TRAFFIC,14,0))
    # Resource IDs are read from the PC's character load records, not guessed.
    chars={}
    for i in range(64):
        a=0x654860+i*16;path=pc.u(a)
        if not path:break
        text=bytearray()
        for k in range(256):
            c=pc.read(path+k,1)
            if c==b'\0':break
            text+=c
        name=text.decode('ascii').lstrip('\\').replace('\\','/')
        res=pc.u(a+8)
        if res:chars[res]=name
    # Match registered PMTs from resource path table / known fixed character banks.
    pmts={};fallback=[]
    for res,binname in chars.items():
        candidate=Path(pc.string(pc.u(0x633558+res*4))).name.lower()
        if (args.psp/'Chr'/candidate).exists():pmts[res]=candidate
        else:fallback.append(dict(resource=hex(res),descriptor=binname,model=candidate,reason='No matching PMT in PSP archive; keep PC model and its matching PC descriptor together'))
    for res,name in pmts.items():allnames.append(('Chr/'+name,CHARACTERS,res,0))
    allnames += [('DRIVER/obj_driver_rival_pmt.sz',CHARACTERS,0xbc,0),('DRIVER/obj_driver_special_pmt.sz',CHARACTERS,0xc8,0),('DRIVER/obj_driver_galusa_pmt.sz',CHARACTERS,0xc9,0)]
    files={f.relative_to(args.psp).as_posix().lower():f for d in ['Cars','Chr','DRIVER','Common'] for f in (args.psp/d).glob('*')}
    for name,category,res,cube in allnames:
        source=files[name.lower()];aliases=None
        if res==0xbc:aliases=[1,0,0,0,2,2,2,2,3,3,3,3,3]
        data,stats=convert(source,aliases)
        rel=name.lower();dest=args.output/rel;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
        report['files'][rel]=stats;assets.append((category,res,cube,stats['environment_slot'],rel))
        if category==CHARACTERS and name.lower().startswith('chr/'):
            pcfile=next(f for f in (args.pc/'Chr').glob('*') if f.name.lower()==source.name.lower())
            old=words(raw(pcfile),0);new=stats['psp_objects']
            if old!=new:
                for k in range(4):hands.append((res*65536+old-4+k,res*65536+new-4+k))
    for res,name in chars.items():
        if res not in pmts:continue
        # Matching skeletons are shared, but PSP piece and inverse-bind lists differ.
        source=files.get(name.lower())
        if source is None: raise ValueError('Missing PSP character descriptor '+name)
        rel=name.lower();dest=args.output/rel;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(source.read_bytes());assets.append((CHARACTERS,0,0,0,rel))
    # Find each PSP array by all thirty bank identities, as with the LOD tables.
    # Palette indices differ too, so comparing pixels or PC alternate IDs is wrong.
    colour=[]
    def find_colour_array(banks,first_index):
        candidates=[];key=banks[0]*65536+first_index
        for row in psp.find(struct.pack('<2I',key,key)):
            for li in psp.find(struct.pack('<I',row)):
                for array in psp.find(struct.pack('<I',li)):
                    try:
                        ptrs=[psp.u(array+j*4) for j in range(30)]
                        if all(psp.u(psp.u(p))>>16==banks[i] for i,p in enumerate(ptrs)):candidates.append((array,ptrs))
                    except ValueError:pass
        assert len(candidates)==1, ('PSP colour array candidates',candidates)
        return candidates[0]
    palette_map={}
    for address,banks,first_index in [(0x64d120,ids,16),(0x683980,tableinfo['banks'][:30],9)]:
        array,ptrs=find_colour_array(banks,first_index)
        report.setdefault('colour_table_proof',[]).append(dict(pc_pointer_table=hex(address),psp_pointer_table=hex(array)))
        for i,li in enumerate(ptrs):
            pc_list=pc.u(address+i*4)
            for k in range(128):
                row=psp.u(li+k*4)
                if not row:break
                vals=tuple(psp.u(row+j*4) for j in range(9))
                if address==0x64d120:
                    pcrow=pc.u(pc_list+k*4);assert pcrow
                    pcvals=tuple(pc.u(pcrow+j*4) for j in range(9))
                    for new,old in zip(vals[1:],pcvals[1:]):
                        if new>>16==0xbb:
                            assert old>>16==0xbb
                            assert new not in palette_map or palette_map[new]==old, ('Inconsistent PSP/PC paint palette',hex(new),hex(old))
                            palette_map[new]=old
                colour.append((pc_list,vals[0],vals))
    # Keep the PC's common paint palette so a PC player and PSP rivals can coexist.
    # Only these tiny colour swatches are shared; every actor keeps its PSP textures.
    colour=[(li,key,tuple(palette_map.get(v,v) for v in vals)) for li,key,vals in colour]
    report['shared_paint_palette_map']={hex(k):hex(v) for k,v in palette_map.items()}
    b=Buffer();b.alloc(b'OR2ACT12');b.integers(1,len(assets),len(graph),len(hands),len(colour))
    b.alloc(player);b.integers(*lods);b.alloc(graph)
    for old,new in hands:b.integers(old,new)
    for listid,key,alts in colour:b.integers(listid,key,len(alts),*alts)
    for category,res,cube,slot,path in assets:
        encoded=path.encode();b.integers(category,res,cube,slot,len(encoded));b.alloc(encoded,1)
        b.alloc(b'',4)
    (args.output/'metadata.bin').write_bytes(b.b)
    report.update(assets=len(assets),hand_remaps=hands,colour_rows=len(colour),graph_bytes=len(graph),pc_fallbacks=fallback,transport='offline PSP geometry/texture adapter to existing PC-format renderer; PSP assembly/LOD descriptors retained')
    (args.output/'report.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(dict(assets=len(assets),models=len(report['files']),graph_bytes=len(graph),colour_rows=len(colour),hand_remaps=len(hands))))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ['pc','psp','boot','output']:parser.add_argument('--'+name,type=Path,required=True)
    build(parser.parse_args())
