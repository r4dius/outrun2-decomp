#!/usr/bin/env python3
"""Specialised PC shaders for the Switch backend.

The uber shaders (switch/shaders/pc_{vs,ps11,ps14}_uber_*.glsl, from
tools/generate_pc_shaders.py) run any created D3D9 shader: its blob list is
read from a uniform and dispatched through a switch over every EXE blob, up to
16 times per vertex/pixel. On the console GPU that costs ~57 ms per race frame
(measured 2026-10-01: 13 fps, fence wait 57 ms). For every program listed in
tools/pc_spec_programs.txt or the shared PC/arcade draw catalogue, this script writes a shader that calls the blob
functions of that program directly (same function bodies, same epilogue), and
switch/source/pc_spec_shaders.inc, the table SwitchD3D9Device uses to pick
it; programs not listed keep the uber shader.

The specialised shaders are only bound outside the console diagnostic modes, so
they carry none of the uber shaders' diagnostic branches (alpha_test.w,
clip_fix.w).

Draw-state variants (switch/source/pc_spec_variants.inc), one per state of the
shipped draw catalogue (src/platform/pc_draw_catalogue.inc, tools/draw_catalogue.py),
all loaded with the device at launch:
  * pixel programs with the alpha-test function, the fog mode and the 2D / cube
    kind of each sampled stage fixed (the generic shader picks them per pixel
    from uniforms);
  * vertex programs that write only the outputs their pixel shader reads (the
    generic one always writes 8 texture coordinates, 2 colours and the fog);
  * the fixed-function stage cascade under a vertex shader (pc_ffp_vsin_fsh)
    with every stage's operations, arguments, texture kind and coordinate index
    fixed (the generic shader loops over the stages and switches per argument).
A draw whose state has no variant keeps the generic specialised shader; every
variant computes what the generic shader computes in that state.

    python3 tools/generate_pc_spec_shaders.py
"""
import os
import hashlib
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'switch', 'shaders')
INC = os.path.join(ROOT, 'switch', 'source')
CATALOGUE = os.path.join(ROOT, 'src', 'platform', 'pc_draw_catalogue.inc')
KINDS = {'vs': ('pc_vs_uber_vsh.glsl', 'vsh', 0), 'ps11': ('pc_ps11_uber_fsh.glsl', 'fsh', 1),
         'ps14': ('pc_ps14_uber_fsh.glsl', 'fsh', 2)}


def input_fingerprint():
    paths = ['tools/generate_pc_spec_shaders.py', 'tools/pc_spec_programs.txt',
             'src/platform/pc_draw_catalogue.inc', 'switch/shaders/pc_ffp_vsin_fsh.glsl',
             'switch/shaders/pc_ffp_fsh.glsl']
    paths += ['switch/shaders/' + value[0] for value in KINDS.values()]
    digest = hashlib.sha256()
    for relative in paths:
        digest.update(relative.encode() + b'\0')
        with open(os.path.join(ROOT, relative), 'rb') as source:
            digest.update(source.read().replace(b'\r\n', b'\n'))
    return digest.hexdigest()
VERSIONS = {0xFFFE0101: 'vs', 0xFFFF0101: 'ps11', 0xFFFF0104: 'ps14'}
# Vertex outputs / pixel inputs (switch_d3d9.cpp reads masks): bit 0 d0, 1 d1, 2..9 t0..t7, 10 fog.
VARYINGS = ['d0', 'd1', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7', 'fog']
ALL_READS = (1 << len(VARYINGS)) - 1
MATERIAL_KNOWN = 1 << 15
ALPHA_CMP = {2: 'a<ref', 3: 'a==ref', 4: 'a<=ref', 5: 'a>ref', 6: 'a!=ref', 7: 'a>=ref'}
# D3D9 render-state / texture-stage-state indices
RS_ALPHATESTENABLE, RS_ALPHAFUNC, RS_FOGENABLE, RS_SPECULARENABLE, RS_FOGTABLEMODE = 15, 25, 28, 29, 35


def specialise(text, blobs, kind):
    head, sep, rest = text.partition('void run(int id){switch(id){')
    if not sep:
        raise SystemExit('uber shader without run()')
    funcs = {}
    for m in re.finditer(r'^void f(\d+)\(\)\{.*?^\}\n', head, re.S | re.M):
        funcs[int(m.group(1))] = (m.start(), m.end())
    if not funcs:
        raise SystemExit('uber shader without blob functions')
    first = min(s for s, _ in funcs.values())
    last = max(e for _, e in funcs.values())
    kept = ''.join(head[funcs[b][0]:funcs[b][1]] for b in sorted(set(blobs)))
    main = rest[rest.index('void main(){'):]
    calls = ''.join('f%d();' % b for b in blobs)
    if kind == 'vs':
        main, n = re.subn(r'    if\(P\[0\]\.x>=0\.0\)run\(.*\n', '    ' + calls + '\n', main)
    else:
        main, n = re.subn(r'    if\(program\[0\]\.x>=0\)run\(.*\n', '    ' + calls + '\n', main)
    if n != 1:
        raise SystemExit('dispatch line not found')
    banner = '// Specialised from %s for blobs %s (tools/generate_pc_spec_shaders.py). Do not edit.\n' % (
        KINDS[kind][0], ' '.join(map(str, blobs)))
    result = banner + head[:first] + kept + head[last:] + main
    if kind != 'vs':
        # The material epilogue also inspects the program list (arcade paint
        # specular and secondary lighting). It is as constant as the calls
        # above: do not repeat uniform searches for every covered pixel.
        def program_component(match):
            index = int(match[1]) * 4 + 'xyzw'.index(match[2])
            return str(blobs[index] if index < len(blobs) else -1)
        result = re.sub(r'program\[([0-3])\]\.([xyzw])', program_component, result)
    return result


def vertex_material_flags(text, blobs):
    """Constant material sentinels, with c0.w == 1; unknown writers keep the generic path."""
    functions = {int(m[1]): m[0] for m in re.finditer(
        r'^void f(\d+)\(\)\{.*?^\}\n', text, re.S | re.M)}
    colour, back = 0, 0
    for blob in blobs:
        body = functions[blob]
        address = re.search(r'// ([0-9A-F]+)', body)[1]
        if re.search(r'oT\[4\](?:\.[xyzw]+)?=', body):
            colour = 1 if address == '7F000100' else None
        if re.search(r'oT\[5\](?:\.[xyzw]+)?=', body):
            back = 2 if address in ('7F000080', '7F0000A0') else 6 if address == '7F0000E0' else None
    return None if colour is None or back is None else colour | back


def material_variant(text, flags):
    """The same material operations, with the vertex program's constant flags folded."""
    for expression, bit in (('in_t4.w < -3.0', 1), ('in_t4.w<-3.0', 1),
                            ('all(lessThan(in_t5,vec4(-7.0)))', 2),
                            ('all(lessThan(in_t5,vec4(-15.0)))', 4)):
        text = text.replace(expression, 'true' if flags & bit else 'false')
    return text


def sub_once(pattern, repl, text, what, flags=0):
    out, n = re.subn(pattern, repl, text, flags=flags)
    if n != 1:
        raise SystemExit('%s: %d matches' % (what, n))
    return out


def strip_ps_diagnostics(text):
    """The pixel epilogue without the console diagnostic modes (alpha_test.w is 0 outside them)."""
    text = sub_once(r'    // Console diagnostic \(alpha_test\.w[^\n]*\n((    if\(alpha_test\.w[^\n]*\n)+)', '', text, 'ps diagnostics')
    return sub_once(r'if\(alpha_test\.x!=0\.0&&alpha_test\.w!=1\.0\)\{', 'if(alpha_test.x!=0.0){', text, 'ps alpha test')


def strip_vs_diagnostics(text):
    """The vertex epilogue without the console diagnostic modes (clip_fix.w is 0 outside them).
    gl_Position is invariant: the variants of a program that write fewer outputs compute the
    same position bit for bit (multi-pass draws compare depths for equality)."""
    text = sub_once(r'    // Console diagnostic 6 \(clip_fix\.w\)[^\n]*\n    if\(clip_fix\.w==6\.0\)[^\n]*\n', '', text, 'vs diagnostic 6')
    text = sub_once(r'    if\(clip_fix\.w==7\.0\)\{[^\n]*\n[^\n]*\}\n    if\(clip_fix\.w==8\.0\)\{[^\n]*\n[^\n]*\}\n', '', text, 'vs diagnostics 7 8')
    if 'clip_fix.w' in text or 'alpha_test.w' in text:
        raise SystemExit('a diagnostic branch remains')
    return sub_once(r'(layout\(std140,binding=2\) uniform VsFix\{vec4 clip_fix;\};\n)', r'\1invariant gl_Position;\n', text, 'vs invariant')


COPY = r'\b(TC|T|VC)\[(\d)\]=in_(\w+);'


def reads(text):
    """Mask of the interpolated inputs a pixel shader reads (declarations aside): an input copied
    into a register array (T[n]=in_tn) counts when that element is used anywhere else."""
    body = '\n'.join(l for l in text.split('\n') if not re.match(r'layout\(location=\d+\) in ', l))
    rest = re.sub(COPY, '', body)
    mask = sum(1 << k for k, v in enumerate(VARYINGS) if re.search(r'\bin_%s\b' % v, rest))
    for array, n, v in re.findall(COPY, body):
        if re.search(r'\b%s\[%s\]' % (array, n), rest):
            mask |= 1 << VARYINGS.index(v)
    return mask


def sampled_stages(text):
    """Stages a specialised pixel program samples (constant stage arguments of its blob functions)."""
    mask = 0
    for m in re.finditer(r'\bsample_(?:stage|bump|vspec)\((\d)', text):
        mask |= 1 << int(m.group(1))
    return mask


def alpha_block(text, func, what):
    """The alpha test for one D3DCMPFUNC (0: off / ALWAYS, no discard)."""
    m = re.search(r'    if\(alpha_test\.x!=0\.0\)\{float a=(.*?);float ref=alpha_test\.y;int f=int\(alpha_test\.z\);\n'
                  r'        bool pass=[^\n]*\n        if\(!pass\)discard;\}\n', text)
    if not m:
        raise SystemExit('alpha test block not found in %s' % what)
    body = '' if func == 0 else '    {float a=%s;float ref=alpha_test.y;if(!(%s))discard;}\n' % (m.group(1), ALPHA_CMP[func])
    text = text[:m.start()] + body + text[m.end():]
    text = re.sub(r'#ifdef OR2_SAMPLE_SHADING\n.*?#endif\n', '', text, flags=re.S)
    if func == 0 and 'discard' in text:
        raise SystemExit('a discard remains in %s' % what)
    return text


def fog_block(text, mode, what):
    """The fog for one mode of push_ps_fixed (fog_params.x: 0 off, 1..3 table, 4 vertex, 5..6 near
    fade): the branch of the generic chain that mode takes."""
    m = re.search(r'    if\(fog_params\.x!=0\.0\)\{([^\n]*)\n        int mode=int\(fog_params\.x\);\n(.*?)(        f=clamp\(f,0\.0,1\.0\);[^\n]*\n)', text, re.S)
    if not m:
        raise SystemExit('fog block not found in %s' % what)
    if mode == 0:
        return text[:m.start()] + text[m.end():]
    taken = None
    for line in m.group(2).split('\n'):
        line = line.strip()
        if not line:
            continue
        c = re.match(r'(?:else )?if\(mode(==|>=)(\d)\)(.*)$', line)
        if c:
            if taken is None and (mode == int(c.group(2)) if c.group(1) == '==' else mode >= int(c.group(2))):
                taken = c.group(3)
        elif line.startswith('else '):
            if taken is None:
                taken = line[5:]
        else:
            raise SystemExit('fog chain line not understood in %s: %s' % (what, line))
    if taken is None:
        raise SystemExit('fog mode %d not in the chain of %s' % (mode, what))
    body = '    {%s\n        const int mode=%d;\n        %s\n%s' % (m.group(1), mode, taken, m.group(3))
    return text[:m.start()] + body + text[m.end():]


def stage_kinds(text, cubes, what):
    """sample_stage with each stage's texture kind fixed (bit n of cubes: stage n is a cube)."""
    def one(m):
        n = int(m.group(1))
        return '    if(n==%d)return %s;' % (n, 'texture(texcube%d,c.xyz)' % n if cubes >> n & 1 else 'texture(tex2d%d,c.xy)' % n)
    out, k = re.subn(r'    if\(n==(\d)\)return stage_kind\[\d\]\[\d\]==1\?texture\(texcube\d,c\.xyz\):texture\(tex2d\d,c\.xy\);', one, text)
    if k != 6:
        raise SystemExit('sample_stage lines not found in %s' % what)
    return out


def vs_outputs(text, mask, what):
    """A vertex program writing only the outputs in mask."""
    for k, v in enumerate(VARYINGS):
        if mask >> k & 1:
            continue
        text = sub_once(r'layout\(location=%d\) out (vec4|float) out_%s;\n' % (k, v), '', text, '%s out_%s' % (what, v))
        text = sub_once(r'out_%s=[^;]*;' % v, '', text, '%s out_%s write' % (what, v))
    return re.sub(r'\n    \n', '\n', text)


def catalogue():
    """Draw entries of the shipped catalogue: programs, render states, stage states, texture kinds."""
    out = []
    for line in open(CATALOGUE, encoding='utf-8'):
        m = re.match(r'\s*"([0-9a-f ]+)"', line)
        if not m:
            continue
        w = [int(x, 16) for x in m.group(1).split()]
        if len(w) < 7 or w[0] != 1 or w[1] not in (1, 2):
            continue
        at = 6
        at += 1 + 2 * w[at]
        at += 4

        def program():
            nonlocal at
            v = w[at]
            at += 1
            if not v:
                return None
            nb = w[at]
            blobs = tuple(w[at + 1:at + 1 + nb])
            at += 1 + nb
            at += 1 + w[at]
            at += 1
            return (VERSIONS[v], blobs)
        vs, ps = program(), program()
        rs = w[at:at + 256]
        at += 256
        st = [w[at + 33 * k:at + 33 * k + 33] for k in range(8)]
        at += 8 * 33
        tex = w[at:at + 16]
        out.append({'vs': vs, 'ps': ps, 'rs': rs, 'st': st, 'tex': tex})
    return out


def alpha_key(rs):
    return rs[RS_ALPHAFUNC] if rs[RS_ALPHATESTENABLE] and rs[RS_ALPHAFUNC] != 8 else 0


def fog_key(rs):
    return (rs[RS_FOGTABLEMODE] or 4) if rs[RS_FOGENABLE] else 0


def ffp_key(e):
    """switch_d3d9_spec.cpp ffp_key: per stage colour/alpha ops and arguments, result,
    coordinate index, texture kind; a disabled stage ends the list with its COLOROP."""
    key = []
    for s in range(4):
        t = e['st'][s]
        if t[1] <= 1:
            key.append(t[1])
            break
        key += [t[1], t[2], t[3], t[4], t[5], t[6], t[26], t[27], t[28], t[11] & 3, e['tex'][s]]
    return tuple(key + [1 if e['rs'][RS_SPECULARENABLE] else 0, alpha_key(e['rs']), fog_key(e['rs'])])


# The cascade's arguments and operations written out (arg_value / op_value of pc_ffp*_fsh.glsl, the
# same expressions): with constant cases uam kept the switch statements as loops with constant
# predicates and read the interpolants again in every case (R3, envydis, 2026-11-04).
FFP_ARGS = {0: 'diffuse', 1: 'current', 2: 'texel', 3: 'tfactor', 4: 'specular', 5: 'temp'}
FFP_OPS = {3: 'q', 4: 'p*q', 5: 'p*q*2.0', 6: 'p*q*4.0', 7: 'p+q', 8: 'p+q-vec4(0.5)', 9: '(p+q-vec4(0.5))*2.0',
           10: 'p-q', 11: 'p+q-p*q', 12: 'mix(q,p,diffuse.w)', 13: 'mix(q,p,texel.w)', 14: 'mix(q,p,tfactor.w)',
           15: 'p+q*(1.0-texel.w)', 16: 'mix(q,p,current.w)', 18: 'p+vec4(p.w)*q', 19: 'p*q+vec4(p.w)',
           20: 'p+vec4(1.0-p.w)*q', 21: '(vec4(1.0)-p)*q+vec4(p.w)',
           24: 'vec4(4.0*dot(p.xyz-vec3(0.5),q.xyz-vec3(0.5)))', 25: 'a0+p*q', 26: 'a0*p+(vec4(1.0)-a0)*q'}


def ffp_arg(a, s):
    r = FFP_ARGS.get(a & 15, 'konst[%d]' % s if a & 15 == 6 else 'current')
    if a & 16:
        r = '(vec4(1.0)-%s)' % r
    if a & 32:
        r = 'vec4((%s).w)' % r
    return r


def ffp_variant(text, key, what, source='pc_ffp_vsin_fsh'):
    """pc_ffp_vsin_fsh (or pc_ffp_fsh, the same cascade) with the stage cascade of key unrolled."""
    lines = ['void main(){', '    T[0]=in_t0;T[1]=in_t1;T[2]=in_t2;T[3]=in_t3;',
             '    diffuse=in_d0;specular=in_d1;current=diffuse;temp=vec4(0.0);']
    if source == 'pc_ffp_vsin_fsh':
        lines[-1]='    diffuse=in_d0;specular=in_d1;if(gl_FrontFacing&&all(lessThan(in_t5,vec4(-7)))){diffuse=in_t6;specular.rgb=in_t7.rgb;}current=diffuse;temp=vec4(0.0);'
    at = 0
    used_args, coords = set(), set()
    for s in range(4):
        cop = key[at]
        if cop <= 1:
            at += 1
            break
        cop, ca1, ca2, aop, aa1, aa2, ca0, aa0, result, tci, kind = key[at:at + 11]
        at += 11
        texel = 'texture(tex%d,T[%d].xy)' % (s, tci) if kind == 1 else 'texture(cube%d,T[%d].xyz)' % (s, tci) if kind == 2 else 'vec4(1.0)'
        lines.append('    texel=%s;' % texel)
        if kind in (1, 2):
            coords.add(tci)
        used_args |= {a & 15 for a in (ca0, ca1, ca2)} | ({a & 15 for a in (aa0, aa1, aa2)} if aop > 1 and cop != 24 else set())
        a0, p, q = ffp_arg(ca0, s), ffp_arg(ca1, s), ffp_arg(ca2, s)
        lines.append('    {vec4 r;{vec4 a0=%s,p=%s,q=%s;r=clamp(%s,0.0,1.0);}' % (a0, p, q, FFP_OPS.get(cop, 'p')))
        if aop <= 1:
            lines.append('     r.w=current.w;')
        elif cop == 24:
            lines.append('     r.w=r.x;')
        else:
            lines.append('     {vec4 a0=%s,p=%s,q=%s;r.w=clamp((%s).w,0.0,1.0);}' % (ffp_arg(aa0, s), ffp_arg(aa1, s), ffp_arg(aa2, s), FFP_OPS.get(aop, 'p')))
        lines.append('     %s=r;}' % ('temp' if result == 5 else 'current'))
    specular, alpha, fog = key[at:at + 3]
    if specular:
        lines.append('    current.rgb+=specular.rgb;')
    lines.append('    vec4 c=clamp(current,0.0,1.0);')
    m = re.search(r'    vec4 c=clamp\(current,0\.0,1\.0\);\n(.*)\}\n$', text, re.S)
    if not m:
        raise SystemExit('cascade epilogue not found in %s.glsl' % source)
    tail = alpha_block(fog_block(m.group(1), fog, what), alpha, what)
    main = '\n'.join(lines) + '\n' + tail + '}\n'
    # Inputs read: the diffuse colour (the cascade's start), the specular one when added or an
    # argument, each textured stage's coordinates, the vertex fog in fog mode 4.
    r = 1 | (2 if specular or 4 in used_args else 0) | (1 << VARYINGS.index('fog') if fog == 4 else 0)
    for tci in coords:
        r |= 1 << (2 + tci)
    head = text[:text.index('void main(){')]
    head = sub_once(r'vec4 sample_cube\(int s\)\{.*?\n\}\nvec4 sample_stage\(int s\)\{.*?\n\}\n', '', head, 'ffp samplers', re.S)
    banner = '// Specialised from ' + source + '.glsl for the stage state %s (tools/generate_pc_spec_shaders.py). Do not edit.\n' % (
        ' '.join(map(str, key)))
    return banner + head + main, r


def write(name, text):
    with open(os.path.join(SRC, name + '.glsl'), 'w', newline='\n') as f:
        f.write(text)


def main():
    fingerprint = '// Inputs SHA-256: ' + input_fingerprint()
    programs = []
    with open(os.path.join(ROOT, 'tools', 'pc_spec_programs.txt')) as f:
        for line in f:
            line = line.split('#')[0].split()
            if not line:
                continue
            kind, blobs = line[0], [int(x) for x in line[1:]]
            if kind not in KINDS or not 1 <= len(blobs) <= 16:
                raise SystemExit('bad program line: %r' % line)
            if (kind, blobs) not in programs:
                programs.append((kind, blobs))
    # Retain census indices, then include every program actually used by the
    # shared PC/arcade catalogue. A new arcade program must not silently fall
    # back to the per-pixel uber interpreter on a clean console build.
    draws = catalogue()
    for draw in draws:
        for program in (draw['vs'], draw['ps']):
            if not program:
                continue
            kind, blobs = program
            if not 1 <= len(blobs) <= 16:
                raise SystemExit('catalogued program exceeds the shader instruction list')
            candidate = (kind, list(blobs))
            if candidate not in programs:
                programs.append(candidate)
    index = {(k, tuple(b)): i for i, (k, b) in enumerate(programs)}
    for name in os.listdir(SRC):
        if name.startswith('pc_spec_') and name.endswith('.glsl'):
            os.remove(os.path.join(SRC, name))
    uber = {k: open(os.path.join(SRC, v[0])).read() for k, v in KINDS.items()}
    table = ['// Generated by tools/generate_pc_spec_shaders.py from the census and PC/arcade catalogue. Do not edit.', fingerprint,
             '// {kind (0 vs, 1 ps11, 2 ps14), blob count, blobs, romfs path}']
    texts, info, material_flags = {}, {}, {}
    for i, (kind, blobs) in enumerate(programs):
        name = 'pc_spec_%s_%d_%s' % (kind, i, KINDS[kind][1])
        text = specialise(uber[kind], blobs, kind)
        text = strip_vs_diagnostics(text) if kind == 'vs' else strip_ps_diagnostics(text)
        texts[i] = text
        if kind == 'vs':
            material_flags[i] = vertex_material_flags(uber[kind], blobs)
        write(name, text)
        nd = ''
        if kind != 'vs':
            # The same program without the alpha test's discard, bound while the alpha test is off
            # (SwitchD3D9Device::spec_pixel_shader): a shader that can discard runs with late
            # depth testing, so every pixel of occluded geometry was shaded; without it the GPU
            # rejects them before the shader (early Z). Same output: with the test off the block
            # below never discards.
            ndname = 'pc_spec_%s_%d_nd_%s' % (kind, i, KINDS[kind][1])
            stripped = alpha_block(text, 0, ndname)
            write(ndname, stripped.replace('(tools/generate_pc_spec_shaders.py)', '(tools/generate_pc_spec_shaders.py, no alpha-test discard)', 1))
            nd = ',"romfs:/shaders/%s.dksh"' % ndname
            info[i] = (sampled_stages(text), reads(text), reads(stripped))
        table.append('{%d,%d,{%s},"romfs:/shaders/%s.dksh"%s},' % (
            KINDS[kind][2], len(blobs), ','.join(map(str, blobs)), name, nd))
    with open(os.path.join(INC, 'pc_spec_shaders.inc'), 'w', newline='\n') as f:
        f.write('\n'.join(table) + '\n')

    # Draw-state variants of the catalogue's draws.
    variants = ['// Generated by tools/generate_pc_spec_shaders.py from src/platform/pc_draw_catalogue.inc. Do not edit.', fingerprint,
                '// {type, spec, a, b, romfs path}: type 0 a pixel program\'s sampled stages (a) and the inputs its',
                '// generic / no-discard shaders read (b: generic | no-discard << 16); type 1 a pixel variant for',
                '// the state key a (alpha function | fog mode << 4 | cube stages << 8) reading b; type 2 a vertex',
                '// variant writing only the outputs b.']
    for i, (sampled, r, rnd) in sorted(info.items()):
        variants.append('{0,%d,%d,%d,nullptr},' % (i, sampled, r | rnd << 16))
    for i, flags in sorted(material_flags.items()):
        if flags is not None:
            variants.append('{3,%d,0,%d,nullptr},' % (i, flags))
    ps_variants, vs_needs, ffp_keys, ffp_up_keys = {}, set(), {}, {}
    for e in draws:
        vs = index.get(e['vs']) if e['vs'] else None
        if e['ps']:
            p = index.get(e['ps'])
            if p is None:
                continue
            af, fog = alpha_key(e['rs']), fog_key(e['rs'])
            if af not in ALPHA_CMP and af != 0 or fog > 6:
                fs_reads = info[p][1]
            else:
                cubes = sum(1 << k for k in range(6) if e['tex'][k] == 2) & info[p][0]
                # Course / direction / C2C transitions can change fog independently
                # of the material. The capture catalogue cannot enumerate every such
                # pairing; retain specialised programs for every supported fog mode.
                for fog_mode in range(7):
                    key = af | fog_mode << 4 | cubes << 8
                    if (p, key) not in ps_variants:
                        what = 'pc_spec_%s_%d_k%x_fsh' % (programs[p][0], p, key)
                        text = alpha_block(fog_block(stage_kinds(texts[p], cubes, what), fog_mode, what), af, what)
                        text = text.replace('(tools/generate_pc_spec_shaders.py)', '(tools/generate_pc_spec_shaders.py, alpha function %d, fog mode %d, cube stages %x)' % (af, fog_mode, cubes), 1)
                        ps_variants[(p, key)] = (what, text, reads(text))
                    fs_reads = ps_variants[(p, key)][2]
                    if vs is not None:
                        vs_needs.add((vs, fs_reads))
                    flags = material_flags.get(vs)
                    if flags is not None:
                        material_key = key | MATERIAL_KNOWN | flags << 12
                        if (p, material_key) not in ps_variants:
                            what = 'pc_spec_%s_%d_k%x_fsh' % (programs[p][0], p, material_key)
                            text = material_variant(ps_variants[(p, key)][1], flags)
                            ps_variants[(p, material_key)] = (what, text, reads(text))
                        if vs is not None:
                            vs_needs.add((vs, ps_variants[(p, material_key)][2]))
        elif vs is not None:
            key = ffp_key(e)
            if key[-2] not in ALPHA_CMP and key[-2] != 0 or key[-1] > 6:
                continue
            if key not in ffp_keys:
                what = 'pc_spec_ffp_%d_fsh' % len(ffp_keys)
                text, r = ffp_variant(open(os.path.join(SRC, 'pc_ffp_vsin_fsh.glsl')).read(), key, what)
                ffp_keys[key] = (what, text, r)
            fs_reads = ffp_keys[key][2]
        else:
            # DrawPrimitiveUP without shaders (fixed-function vertices and stages: full-screen quads,
            # sprites, the 2D layer): pc_ffp_fsh's cascade unrolled the same way.
            key = ffp_key(e)
            if (key[-2] in ALPHA_CMP or key[-2] == 0) and key[-1] <= 6 and key not in ffp_up_keys:
                what = 'pc_spec_ffpup_%d_fsh' % len(ffp_up_keys)
                text, r = ffp_variant(open(os.path.join(SRC, 'pc_ffp_fsh.glsl')).read(), key, what, 'pc_ffp_fsh')
                ffp_up_keys[key] = (what, text, r)
            continue
        if vs is not None and fs_reads != ALL_READS:
            vs_needs.add((vs, fs_reads))
    for (p, key), (what, text, r) in sorted(ps_variants.items()):
        write(what, text)
        variants.append('{1,%d,%d,%d,"romfs:/shaders/%s.dksh"},' % (p, key, r, what))
    for v, mask in sorted(vs_needs):
        what = 'pc_spec_vs_%d_o%x_vsh' % (v, mask)
        write(what, vs_outputs(texts[v], mask, what).replace('(tools/generate_pc_spec_shaders.py)', '(tools/generate_pc_spec_shaders.py, outputs %x)' % mask, 1))
        variants.append('{2,%d,0,%d,"romfs:/shaders/%s.dksh"},' % (v, mask, what))
    with open(os.path.join(INC, 'pc_spec_variants.inc'), 'w', newline='\n') as f:
        f.write('\n'.join(variants) + '\n')
    ffp = ['// Generated by tools/generate_pc_spec_shaders.py from src/platform/pc_draw_catalogue.inc. Do not edit.', fingerprint,
           '// {reads, key length, key (switch_d3d9_spec.cpp ffp_key), romfs path}: the stage cascade under a vertex shader.']
    for key, (what, text, r) in ffp_keys.items():
        write(what, text)
        ffp.append('{%d,%d,{%s},"romfs:/shaders/%s.dksh"},' % (r, len(key), ','.join(map(str, key)), what))
    with open(os.path.join(INC, 'pc_ffp_variants.inc'), 'w', newline='\n') as f:
        f.write('\n'.join(ffp) + '\n')
    ffp_up = ['// Generated by tools/generate_pc_spec_shaders.py from src/platform/pc_draw_catalogue.inc. Do not edit.', fingerprint,
              '// {reads, key length, key (switch_d3d9_spec.cpp ffp_key), romfs path}: the stage cascade of',
              '// DrawPrimitiveUP without shaders (pc_ffp_fsh).']
    for key, (what, text, r) in ffp_up_keys.items():
        write(what, text)
        ffp_up.append('{%d,%d,{%s},"romfs:/shaders/%s.dksh"},' % (r, len(key), ','.join(map(str, key)), what))
    with open(os.path.join(INC, 'pc_ffp_up_variants.inc'), 'w', newline='\n') as f:
        f.write('\n'.join(ffp_up) + '\n')
    print('specialised programs: %d; variants: %d pixel, %d vertex, %d stage cascade, %d DrawPrimitiveUP cascade' % (
        len(programs), len(ps_variants), len(vs_needs), len(ffp_keys), len(ffp_up_keys)))


if __name__ == '__main__':
    main()
