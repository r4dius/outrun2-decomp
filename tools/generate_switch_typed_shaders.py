#!/usr/bin/env python3
"""Native programs of the Switch typed renderer (switch/source/switch_typed_frame.hpp).

The typed renderer replaces the D3D9 compatibility route: no register array, no blob list in a uniform, no per-draw
constant upload. Each native program keeps the retail arithmetic exactly (the translated EXE fragments of
switch/shaders/pc_{vs,ps11,ps14}_uber_*.glsl, specialised for one fragment list as tools/generate_pc_spec_shaders.py
does), and every constant register read is replaced by the NAMED field it carries in the typed records
(work/codex-cpu-review/typed-renderer-proposal/semantic-input-map.json; GPU layout switch/source/switch_typed_abi.hpp):
the pass block, the instance's transform / colour row / palette / texture-coordinate records, the material.
A register without a known semantic in the program's family is a generation error, never a zero or an alias.

Inputs: tools/switch_typed_programs.txt, one material descriptor and its retail program pair per line
    DESCRIPTOR  |  vs B B B ...  |  ps11|ps14 B B B ...
DESCRIPTOR (descriptor_key, optionally ended by "a ALPHA_TEST c CUBE_MASK"): the constant family (ModelCombiner, AmbientMaterial or VertexColourBlend: the pixel
constants and the c7/c8 meaning), then MaterialDesc::program and model_function, from which the program key is computed
exactly as typed_program_key (switch_typed_resources.cpp). Two pairs under one key stop the generation: the
descriptor misses a bit. The lines come from the material catalogue audit (the common producer's MaterialDesc for
every material of the banks, next to the retail program the compatibility route built for it), not from a census.

Outputs: switch/shaders/typed_KEY_{vsh,fsh}.glsl and the Switch program, compact model and uniform usage tables.

    python3 tools/generate_switch_typed_shaders.py OR2006C2C.EXE [CATALOGUE]

CATALOGUE defaults to tools/switch_typed_programs.txt (the checked-in copy of the current audit output).
"""
import hashlib
import os
import re
import struct
import sys
import tempfile
from pathlib import Path

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import generate_pc_shaders as pcs          # noqa: E402  (EXE image, blob parser, dcl tables)
import generate_pc_spec_shaders as spec    # noqa: E402  (blob-list specialisation, diagnostics stripping)

SHADERS = os.path.join(ROOT, 'switch', 'shaders')
INC = os.path.join(ROOT, 'switch', 'source', 'switch_typed_programs.inc')
UNIFORM_USAGE = os.path.join(ROOT, 'switch', 'source', 'switch_typed_uniform_usage.inc')
PROGRAMS = os.path.join(ROOT, 'tools', 'switch_typed_programs.txt')
EFFECTS = os.path.join(ROOT, 'tools', 'switch_typed_effects.txt')
COMPACT_PROGRAMS = os.path.join(ROOT, 'tools', 'switch_typed_compact_programs.txt')
COMPACT_INC = os.path.join(ROOT, 'switch', 'source', 'switch_typed_compact_programs.inc')
STATE_PROGRAMS = os.path.join(ROOT, 'tools', 'switch_typed_state_variants.txt')
STATE_INC = os.path.join(ROOT, 'switch', 'source', 'switch_typed_state_programs.inc')


def publish_text(path, text):
    target = Path(path)
    data = text.encode('utf-8')
    if target.exists() and target.read_bytes() == data:
        return
    temporary = tempfile.NamedTemporaryFile(dir=target.parent, delete=False)
    try:
        with temporary:
            temporary.write(data)
        os.replace(temporary.name, target)
    finally:
        Path(temporary.name).unlink(missing_ok=True)

# ---- GPU ABI (switch_typed_abi.hpp) ---------------------------------------------------------------------------------
ABI = r'''
struct TLight{vec4 diffuse,specular,ambient,position,direction,scaled_specular,range_falloff_theta_phi,attenuation,attenuation_terms,cone_terms;};
layout(std140,binding=0) uniform TPass{
    vec4 view[4],projection[4],view_projection[4],inverse_view[4],environment[4];vec4 world_position;TLight lights[5];
    vec4 fog_colour,fog_params,fog_vertex_terms;vec4 light_colour,ambient,ambient_lit,environment_diffuse,environment_ambient,lighting_scale;
    vec4 reflection_projection,reflection_colours[4];vec4 glow_bright_tint,glow_light_direction,glow_ambient_tint;
    vec4 flags,near_glass,viewport_fix,screen;}PS_;
struct TInstance{uvec4 a;uvec4 b;vec4 w;};
struct TTransform{vec4 clip[4];vec4 object_eye;vec4 object_light_directions[5],object_light_positions[5];uvec4 masks;};
struct TColour{vec4 diffuse,ambient,specular,emissive,power_exposure;vec4 material_light_specular[5],ambient_terms[3],layer_colours[6];vec4 final_stage_colour,lighting_scale;};
struct TLayer{vec4 ops,constant_a,constant_b,bump,bump_luminance;};
struct TMaterial{vec4 diffuse,ambient,specular,emissive,power_alpha;TLayer layers[3];vec4 reflection_colour,final_stage_colour,vertex_colour_a,vertex_colour_b,variant,stage_kinds;};
// The draw's records, bound per draw as uniform ranges of the submission tables (switch_typed_frame.cpp).
layout(std140,binding=2) uniform TInstanceRecord{TInstance I_;};
layout(std140,binding=3) uniform TTransformRecord{TTransform X_;};
layout(std140,binding=4) uniform TColourRecord{TColour K_;};
layout(std140,binding=5) uniform TMaterialRecord{TMaterial M_;};
// The draw's texture-coordinate record (4 matrices as shader rows) and palette (4 object-relative matrices), also
// uniform ranges: every per-draw input is read as a constant, as the retail programs read c[].
layout(std140,binding=6) uniform TTexCoordRecord{vec4 texcoords[16];};
layout(std140,binding=7) uniform TPaletteRecord{vec4 palette[16];};
'''
# Instance record: a = {transform, colour, palette_first, palette_count}, b = {texture_coordinates, flags, frame, pad}.

# D3DDECLUSAGE -> native vertex location (SwitchTypedResources TypedVertexLocation).
def location(usage, index):
    if usage in (0, 9):            # POSITION, POSITIONT
        return {0: 0, 1: 12}.get(index)
    if usage == 3:                 # NORMAL
        return {0: 1, 1: 13}.get(index)
    if usage == 10:                # COLOR
        return {0: 2, 1: 3}.get(index)
    if usage == 5:                 # TEXCOORD
        return 4 + index if index < 4 else (14 + index - 4 if index < 8 else None)
    return {1: 8, 2: 9, 6: 10, 4: 11}.get(usage) if index == 0 else None


def uniform_usage(text):
    """Bindings possibly read by the stage. Keep uses in every preprocessor branch."""
    text = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'\buniform\s+\w+\s*\{[^}]*\}\s*\w*\s*;', '', text)
    # The Switch may share one instance row across draws with equal flags
    # and weights. The other instance indices select CPU-side UBO records.
    known_instance_reads = r'\bI_\s*\.\s*(?:b\s*\.\s*y|w\s*\.\s*[xy])\b(?!\s*[.\[])'
    if re.search(r'\bI_\b', re.sub(known_instance_reads, '', text)):
        raise SystemExit('typed stage reads an instance field outside the shared row')
    bindings = {0: 'PS_', 2: 'I_', 3: 'X_', 4: 'K_', 5: 'M_', 6: 'texcoords', 7: 'palette'}
    return sum(1 << slot for slot, name in bindings.items() if re.search(r'\b' + name + r'\b', text))


def vec4_literal(img, va):
    words = [img.u32(va + 4 * i) for i in range(4)]
    return 'uintBitsToFloat(uvec4(%s))' % ','.join('0x%08xu' % w for w in words)


def vertex_constant(k, family, img):
    """GLSL expression of vertex register c[k] in the named records (semantic-input-map.json rows)."""
    if k == 0:
        return vec4_literal(img, 0x625668)
    if k == 1:
        return vec4_literal(img, 0x625658)
    if k == 7:
        return 'M_.vertex_colour_a' if family == 'VertexColourBlend' else 'vec4(I_.w.x,I_.w.y,0.0,0.0)'
    if k == 8 and family == 'VertexColourBlend':
        return 'M_.vertex_colour_b'
    if k == 9:
        # Constant indices only: a uniform array indexed by a computed value reads the wrong row on the console GPU
        # (as the 2026-09-30 diagnostics found for c[] and the blob lists): the car paint took another reflection
        # colour on Switch only (race-3 2026-11-26, Windows bit-identical). Rows 1..4; larger sources never occur.
        source = '((int(M_.variant.y)>>8)&7)'
        return ('(%s==0?M_.reflection_colour:%s==1?PS_.reflection_colours[0]:%s==2?PS_.reflection_colours[1]:'
                '%s==3?PS_.reflection_colours[2]:PS_.reflection_colours[3])' % (source, source, source, source))
    simple = {10: 'PS_.reflection_projection', 12: 'PS_.fog_vertex_terms',
              16: 'K_.lighting_scale', 17: 'X_.object_eye', 18: 'K_.diffuse', 19: 'K_.ambient', 20: 'K_.emissive',
              26: 'PS_.environment_diffuse', 27: 'PS_.environment_ambient',
              28: 'PS_.lights[1].ambient', 29: 'PS_.lights[2].ambient', 30: 'PS_.lights[3].ambient', 31: 'PS_.lights[4].ambient',
              44: 'PS_.lights[1].attenuation_terms', 45: 'PS_.lights[2].attenuation_terms',
              46: 'PS_.lights[3].attenuation_terms', 47: 'PS_.lights[4].attenuation_terms',
              48: 'PS_.lights[1].cone_terms', 49: 'PS_.lights[2].cone_terms'}
    if k in simple:
        return simple[k]
    if 21 <= k <= 25:   # LightDiffuseOrScaledSpecular: the colour row's light-colour policy
        i = k - 21
        return '(K_.power_exposure.w!=0.0?PS_.lights[%d].scaled_specular:PS_.lights[%d].diffuse)' % (i, i)
    if 32 <= k <= 36:
        return 'K_.material_light_specular[%d]' % (k - 32)
    if 37 <= k <= 39:
        return 'X_.object_light_directions[%d]' % (k - 37)
    if 40 <= k <= 43:   # logical light slots 1..4
        return 'X_.object_light_positions[%d]' % (k - 40 + 1)
    if 64 <= k <= 67:
        return 'X_.clip[%d]' % (k - 64)
    if 68 <= k <= 83:
        return 'texcoords[%d]' % (k - 68)
    if 84 <= k <= 95:   # Slots 7..9 from palette_4111c0 occupy four registers each.
        return 'palette[%d]' % (k - 84)
    raise SystemExit('vertex register c%d has no named semantic in family %s' % (k, family))


def pixel_constant(k, family):
    if family in ('ModelCombiner', 'VertexColourBlend'):
        if 0 <= k <= 5:
            return 'K_.layer_colours[%d]' % k
        if k == 7:
            return 'K_.final_stage_colour'
    if family == 'AmbientMaterial' and 0 <= k <= 2:
        return 'K_.ambient_terms[%d]' % k
    if family == 'GlowBright' and 0 <= k <= 2:   # pc_glare 4152E0: tint, light direction, ambient tint (pass fields)
        return ('PS_.glow_bright_tint', 'PS_.glow_light_direction', 'PS_.glow_ambient_tint')[k]
    raise SystemExit('pixel register c%d has no named semantic in family %s' % (k, family))


def descriptor_key(fields):
    """(constant family, program key) of a material descriptor, as typed_program_key (switch_typed_resources.cpp):
    FAMILY KIND v VFAMILY FUNCTION CONFIG ARCADE DSF p COUNT [COP CARGS AOP AARGS CONST]*COUNT MASK FIXED EXT GLOW RESTORE ARCADE
    (numbers decimal or 0x hex)."""
    family, kind, v, *rest = fields
    if v != 'v':
        raise SystemExit('descriptor: %r' % fields)
    n = lambda x: int(x, 0)
    vfamily, function, config, arcade, dsf, p, count, *rest = rest
    if p != 'p':
        raise SystemExit('descriptor: %r' % fields)
    count = n(count)
    ops, tail = rest[:5 * count], rest[5 * count:]
    variants = None
    if len(tail) == 10 and tail[6] == 'a' and tail[8] == 'c':     # the material's alpha test and cube stages
        variants = [(n(tail[7]), n(tail[9]))]
        tail = tail[:6]
    if len(ops) != 5 * count or len(tail) != 6:
        raise SystemExit('descriptor: %r' % fields)
    h = 2166136261
    def byte(b):
        nonlocal h
        h = ((h ^ (b & 255)) * 16777619) & 0xFFFFFFFF
    def word(w):
        for k in range(4):
            byte(w >> (8 * k))
    byte(n(kind))
    byte(n(vfamily)); byte(n(function)); word(n(config)); byte(n(arcade)); byte(n(dsf))
    byte(count)
    for i in range(count):
        cop, cargs, aop, aargs, const = (n(x) for x in ops[5 * i:5 * i + 5])
        word(cop); word(cargs); word(aop); word(aargs); byte(const)
    for x in tail:
        byte(n(x))
    # Without the suffix (older catalogue): both alpha-test variants, every stage 2D.
    return family, h, variants or [(0, 0), (1, 0)]


def variant_key(base, alpha, cube):
    """typed_program_variant_key: the program of a material key with its alpha test (0: no discard, so the depth
    test runs before the shader) and its cube-map stages (bits 0..3: one fetch per stage, no runtime choice)."""
    h = base
    for b in (alpha & 1, cube & 15):
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h


def replace_constants(text, name, expr):
    def sub(m):
        return '(' + expr(int(m.group(1))) + ')'
    text = re.sub(r'\b%s\[(\d+)\]' % name, sub, text)
    if re.search(r'\b%s\[' % name, text):
        raise SystemExit('dynamic %s[] index left' % name)
    return text


def vertex_program(uber, blobs, dcls, family, img):
    text = spec.strip_vs_diagnostics(spec.specialise(uber, blobs, 'vs'))
    text = spec.sub_once(r'layout\(std140,binding=0\) uniform VsConstants\{vec4 C\[256\];vec4 P\[4\];\};\n', '', text, 'vs constants')
    # The ABI text goes in last (@@ABI@@): the field renames below must not touch it.
    text = spec.sub_once(r'layout\(std140,binding=2\) uniform VsFix\{vec4 clip_fix;\};\n', '@@ABI@@\n', text, 'vs fix')
    text = text.replace('clip_fix', 'PS_.viewport_fix')
    # Inputs: the program's declarations, at the native locations.
    text, n = re.subn(r'layout\(location=(\d+)\) in vec4 in_v\1;\n', '', text)
    if n != 16:
        raise SystemExit('vs inputs')
    inputs, copies = [], []
    for usage, index, reg in sorted(set(dcls)):
        loc = location(usage, index)
        if loc is None:
            raise SystemExit('vs input usage %d index %d has no native location' % (usage, index))
        inputs.append('layout(location=%d) in vec4 in_a%d;\n' % (loc, loc))
        copies.append('V[%d]=in_a%d;' % (reg, loc))
    text = text.replace('invariant gl_Position;\n', 'invariant gl_Position;\n' + ''.join(sorted(set(inputs))), 1)
    copy_line = re.compile(r'    V\[0\]=in_v0;.*\n    V\[8\]=in_v8;.*\n')
    if not copy_line.search(text):
        raise SystemExit('vs input copies')
    text = copy_line.sub(lambda m: '    for(int k=0;k<16;++k)V[k]=vec4(0.0);\n    ' + ''.join(copies) + '\n', text, 1)
    text = replace_constants(text, 'C', lambda k: vertex_constant(k, family, img))
    return text.replace('@@ABI@@\n', ABI.lstrip('\n'), 1)


def pixel_program(uber, kind, blobs, family, alpha, cube, instance=True):
    text = spec.strip_ps_diagnostics(spec.specialise(uber, blobs, kind))
    if not alpha:   # no alpha test: no discard at all (early depth), as the _nd programs of the compatibility route
        text = spec.alpha_block(text, 0, 'typed ps')
    text = spec.sub_once(r'layout\(std140,binding=0\) uniform PsConstants\{vec4 PC\[8\];\};\n', '', text, 'ps constants')
    text = spec.sub_once(r'layout\(std140,binding=1\) uniform PsProgram\{[^\n]*\};\n', '', text, 'ps program')
    text = spec.sub_once(r'layout\(std140,binding=2\) uniform PsFixed\{[^\n]*\};\n', '@@ABI@@\n', text, 'ps fixed')
    # Stage kinds (2D / cube per sampled stage) are material state; bump matrices and luminance are layer fields.
    def stage_kind(m):
        stage = int(m.group(1)) * 4 + int(m.group(2))
        return '1' if stage < 4 and cube >> stage & 1 else '0'
    text = re.sub(r'stage_kind\[([01])\]\[([0-3])\]', stage_kind, text)
    # Stage n is the material's layer n (D3DTSS_BUMPENVMAT00..11 = bump, BUMPENVLSCALE/LOFFSET = bump_luminance.xy);
    # the uber shader packs two stages' luminance terms per vec4 (lum[n>>1]: even stage xy, odd stage zw).
    if re.search(r'\b(bump|lum)\[', text):
        helpers = ('vec4 typed_bump(int n){return n==0?M_.layers[0].bump:n==1?M_.layers[1].bump:n==2?M_.layers[2].bump:vec4(0.0);}\n'
                   'vec4 typed_lum(int h){return h==0?vec4(M_.layers[0].bump_luminance.xy,M_.layers[1].bump_luminance.xy):'
                   'vec4(M_.layers[2].bump_luminance.xy,0.0,0.0);}\n')
        text = re.sub(r'\bbump\[([^\]]+)\]', r'typed_bump(\1)', text)
        text = re.sub(r'\blum\[([^\]]+)\]', r'typed_lum(\1)', text)
        text = spec.sub_once(r'(vec4 sample_bump\()', helpers + r'\1', text, 'ps bump helpers')
    # Alpha test: the material's (reference 0..255, D3DCMP function, 8 = always); fog: the pass's, if the material fogs.
    text = text.replace('alpha_test.x!=0.0', 'M_.power_alpha.w!=8.0').replace('alpha_test.y', 'M_.power_alpha.z').replace('int(alpha_test.z)', 'int(M_.power_alpha.w)')
    text = text.replace('fog_params', 'TFOG_P').replace('fog_colour', 'TFOG_C')
    main = 'void main(){\n'
    # The material's fog, or the port's near fade (pc_render_flush near_states: black fog; mode 5 = the fade is the
    # alpha, 6 = it scales the alpha; FOGSTART NearFadeStart, FOGDENSITY 1/NearFadeLength, FOGEND the glass opacity or 1).
    records = ('    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;\n'
               '    if((I_.b.y&2u)!=0u){TFOG_P=vec4(6.0,PS_.near_glass.y,1.0/PS_.near_glass.z,1.0);TFOG_C=vec4(0.0,0.0,0.0,PS_.near_glass.x);}\n'
               '    else if((I_.b.y&4u)!=0u){TFOG_P=vec4((int(M_.variant.y)&128)!=0?6.0:5.0,PS_.near_glass.y,1.0/PS_.near_glass.z,1.0);TFOG_C=vec4(0.0,0.0,0.0,1.0);}\n')
    if not instance:   # sprite / effect draws bind no instance record: the material's fog only
        records = '    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;\n'
    text = spec.sub_once(r'void main\(\)\{\n', main + records, text, 'ps main')
    text = text.replace('@@ABI@@\n', '@@ABI@@\nvec4 TFOG_P,TFOG_C;\n', 1)   # the epilogue's fog, per pixel
    for left in (r'\bstage_kind\[', r'\bprogram\[', r'\binfo\.', r'\balpha_test\b', r'(?<!PS_\.)\bfog_params\b', r'(?<![.\w])fog_colour\b'):
        found = re.search(left, text)
        if found:
            at = found.start()
            raise SystemExit('ps uniform left: %s in %r' % (left, text[max(0, at - 60):at + 40]))
    text = replace_constants(text, 'PC', lambda k: pixel_constant(k, family))
    return text.replace('@@ABI@@\n', ABI.lstrip('\n'), 1)


EFFECT_SHADOW_VOLUME, EFFECT_SCREEN_COLOUR = 1, 2
EFFECT_GLOW_BRIGHT, EFFECT_GLOW_BLUR, EFFECT_GLOW_COMPOSITE, EFFECT_GLOW_ARCADE = 3, 4, 5, 6


def prune_pixel_inputs(pixel):
    """The pixel program declares only the interpolants it reads (Vulkan needs every input written by the vertex stage)."""
    reads = spec.reads(pixel)
    for k, name in enumerate(spec.VARYINGS):
        if reads >> k & 1:
            continue
        pixel = re.sub(r'layout\(location=%d\) in (vec4|float) in_%s;\n' % (k, name), '', pixel)
        pixel = re.sub(r'\b(TC|T|VC)\[\d\]=in_%s;' % name, '', pixel)
        if re.search(r'\bin_%s\b' % name, pixel):
            raise SystemExit('pixel input in_%s is read after all' % name)
    return pixel


def lean_glow_pixel(pixel, keep_fog=False):
    """The glare programs' epilogue without the paths 414F00 rules out: no fog (it turns fog off; the material never sets
    the fog bit) and no arcade colour / water / near-glass terms (screen_vertex writes zero t4 / t5 / t7, so their
    tests are false). The terms become constants and the interpolants they read are then pruned: same pixels, about
    0.7 ms less on a full-screen Switch composite. keep_fog: the particles' EXE program, whose world material can fog."""
    fog = '    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;\n'
    if pixel.count(fog) != 1:
        raise SystemExit('glow pixel: fog line')
    if not keep_fog:
        pixel = pixel.replace(fog, '    TFOG_P=vec4(0.0);TFOG_C=vec4(0.0);\n')
    for test in ('all(lessThan(in_t5,vec4(-15.0)))', 'all(lessThan(in_t5,vec4(-7.0)))', 'in_t4.w < -3.0', 'in_t4.w<-3.0'):
        pixel = pixel.replace(test, 'false')
    pixel = re.sub(r'if\(gl_FrontFacing&&false\)\{[^\n]*\}', '', pixel)
    return pixel


def screen_vertex(reads, effect):
    """A pretransformed-quad vertex program (x, y, z, rhw; diffuse; texture sets 0..3, as FVF XYZRHW | DIFFUSE | TEXn)
    writing exactly the interpolants `reads` names: d0 the diffuse, t0..t3 the sets, t4..t7 zero (no arcade markers),
    d1 zero, fog 1. The mapping is the fixed-function one (PS_.screen) plus the pixel-centre fix of every program."""
    outputs, writes = [], []
    for k, name in enumerate(spec.VARYINGS):
        if not reads >> k & 1:
            continue
        if name == 'fog':
            outputs.append('layout(location=%d) out float out_fog;' % k); writes.append('out_fog=1.0;')
            continue
        outputs.append('layout(location=%d) out vec4 out_%s;' % (k, name))
        if name == 'd0':
            writes.append('out_d0=in_a2;')
        elif name in ('t0', 't1', 't2', 't3'):
            writes.append('out_%s=vec4(in_a%d.xy,0.0,1.0);' % (name, 4 + int(name[1])))
        else:
            writes.append('out_%s=vec4(0.0);' % name)
    inputs = ''.join('layout(location=%d) in vec4 in_a%d;\n' % (loc, loc) for loc in (0, 2, 4, 5, 6, 7))
    return ('#version 460\n// Pretransformed quad for effect %d (tools/generate_switch_typed_shaders.py). Do not edit.\n' % effect
            + ABI.lstrip('\n') + 'invariant gl_Position;\n' + inputs + '\n'.join(outputs) + '\n'
            'void main(){\n'
            '    const float w=1.0/in_a0.w;\n'
            '    vec4 oPos=vec4(((in_a0.x+PS_.screen.z)*PS_.screen.x-1.0)*w,(1.0-(in_a0.y+PS_.screen.w)*PS_.screen.y)*w,in_a0.z*w,w);\n'
            '    gl_Position=vec4(oPos.x+PS_.viewport_fix.x*oPos.w,oPos.y-PS_.viewport_fix.y*oPos.w,oPos.z,oPos.w);\n'
            '    ' + ''.join(writes) + '\n}\n')
EFFECT_KIND = 14   # typed::ProgramKind::Shadow
PARTICLE_KIND = 9  # typed::ProgramKind::Particles
EFFECT_PARTICLE_WORLD_CASCADE, EFFECT_PARTICLE_SCREEN_CASCADE, EFFECT_PARTICLE_WORLD_PROGRAM, EFFECT_PARTICLE_SCREEN_PROGRAM = 7, 8, 9, 10
PARTICLE_PROGRAM_BLOB = 54   # 623830, the particles' pixel program ([95AF9C], 41B550)


def world_vertex(reads, effect):
    """World particle vertices (FVF XYZ | DIFFUSE | TEX1 as typed::ParticleVertex: position, colour, uv) through the
    draw's transform record (clip = the fixed-function world x view x projection as shader rows), writing exactly the
    interpolants `reads` names: d0 the diffuse, t0 the set, the others zero, fog 1."""
    outputs, writes = [], []
    for k, name in enumerate(spec.VARYINGS):
        if not reads >> k & 1:
            continue
        if name == 'fog':
            outputs.append('layout(location=%d) out float out_fog;' % k); writes.append('out_fog=1.0;')
            continue
        outputs.append('layout(location=%d) out vec4 out_%s;' % (k, name))
        writes.append('out_d0=in_a2;' if name == 'd0' else 'out_t0=vec4(in_a4.xy,0.0,1.0);' if name == 't0' else 'out_%s=vec4(0.0);' % name)
    return ('#version 460\n// World particle vertices for effect %d (tools/generate_switch_typed_shaders.py). Do not edit.\n' % effect
            + ABI.lstrip('\n') + 'invariant gl_Position;\n'
            'layout(location=0) in vec4 in_a0;\nlayout(location=2) in vec4 in_a2;\nlayout(location=4) in vec4 in_a4;\n'
            + '\n'.join(outputs) + '\n'
            'void main(){\n'
            '    const vec4 p=vec4(in_a0.xyz,1.0);\n'
            '    vec4 oPos=vec4(dot(p,X_.clip[0]),dot(p,X_.clip[1]),dot(p,X_.clip[2]),dot(p,X_.clip[3]));\n'
            '    gl_Position=vec4(oPos.x+PS_.viewport_fix.x*oPos.w,oPos.y-PS_.viewport_fix.y*oPos.w,oPos.z,oPos.w);\n'
            '    ' + ''.join(writes) + '\n}\n')


def cascade_pixel(stages, mask, alpha):
    """The fixed-function stage cascade of a particle material (pc_typed_particles.hpp material()), unrolled as
    generate_pc_spec_shaders.ffp_variant over pc_ffp_fsh's operations, with the typed epilogue: the material's alpha
    test (alpha variant) and fog (the pass's, if the material fogs). TFACTOR is the material's final_stage_colour,
    D3DTSS_CONSTANT the stage's layer constant_a."""
    src = open(os.path.join(SHADERS, 'pc_ffp_fsh.glsl')).read()
    begin = src.index('    vec4 c=clamp(current,0.0,1.0);\n')
    tail = src[begin + len('    vec4 c=clamp(current,0.0,1.0);\n'):src.rindex('}')]
    def arg(a, s):
        k = a & 15
        r = {0: 'diffuse', 1: 'current', 2: 'texel', 3: 'tfactor', 4: 'specular', 5: 'temp'}.get(k)
        if k == 6:
            if s > 2:
                raise SystemExit('cascade: D3DTA_CONSTANT on stage %d' % s)
            r = 'M_.layers[%d].constant_a' % s
        if r is None:
            r = 'current'
        if a & 16:
            r = '(vec4(1.0)-%s)' % r
        if a & 32:
            r = 'vec4((%s).w)' % r
        return r
    lines, coords, specular = [], set(), False
    for s, (cop, cargs, aop, aargs) in enumerate(stages):
        ca1, ca2, ca0, result = cargs & 255, (cargs >> 8) & 255, (cargs >> 16) & 255, (cargs >> 24) & 255
        aa1, aa2, aa0, tci = aargs & 255, (aargs >> 8) & 255, (aargs >> 16) & 255, (aargs >> 24) & 255
        if mask >> s & 1:
            lines.append('    texel=texture(tex%d,in_t%d.xy);' % (s, tci)); coords.add(tci)
        else:
            lines.append('    texel=vec4(1.0);')
        args = [ca1, ca2] + ([ca0] if cop in (25, 26) else []) + ([aa1, aa2] + ([aa0] if aop in (25, 26) else []) if aop > 1 else [])
        specular |= any(a & 15 == 4 for a in args)
        lines.append('    {vec4 r;{vec4 a0=%s,p=%s,q=%s;r=clamp(%s,0.0,1.0);}' % (arg(ca0, s), arg(ca1, s), arg(ca2, s), spec.FFP_OPS.get(cop, 'p')))
        if aop <= 1:
            lines.append('     r.w=current.w;')
        elif cop == 24:
            lines.append('     r.w=r.x;')
        else:
            lines.append('     {vec4 a0=%s,p=%s,q=%s;r.w=clamp((%s).w,0.0,1.0);}' % (arg(aa0, s), arg(aa1, s), arg(aa2, s), spec.FFP_OPS.get(aop, 'p')))
        lines.append('     %s=r;}' % ('temp' if result == 5 else 'current'))
    if not alpha:
        tail = spec.alpha_block('    vec4 c;\n' + tail, 0, 'particle cascade')[len('    vec4 c;\n'):]
    tail = tail.replace('alpha_test.x!=0.0', 'M_.power_alpha.w!=8.0').replace('alpha_test.y', 'M_.power_alpha.z').replace('int(alpha_test.z)', 'int(M_.power_alpha.w)')
    tail = tail.replace('fog_params', 'TFOG_P').replace('fog_colour', 'TFOG_C')
    inputs = ['layout(location=0) in vec4 in_d0;']
    if specular:
        inputs.append('layout(location=1) in vec4 in_d1;')
    for tci in sorted(coords):
        inputs.append('layout(location=%d) in vec4 in_t%d;' % (2 + tci, tci))
    if 'in_fog' in tail:
        inputs.append('layout(location=%d) in float in_fog;' % spec.VARYINGS.index('fog'))
    text = ('#version 460\n'
            '// Particle stage cascade %s, textured stages %x (tools/generate_switch_typed_shaders.py). Do not edit.\n' % (
                ' '.join('%d/%08x/%d/%08x' % st for st in stages) or 'none', mask)
            + '\n'.join(inputs) + '\nlayout(location=0) out vec4 out_colour;\n@@ABI@@\n'
            + ''.join('layout(binding=%d) uniform sampler2D tex%d;\n' % (k, k) for k in range(4) if mask >> k & 1)
            + 'vec4 current,temp,texel,diffuse,specular,tfactor;\nvec4 TFOG_P,TFOG_C;\n'
            'void main(){\n'
            '    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;\n'
            '    diffuse=in_d0;specular=%s;current=diffuse;temp=vec4(0.0);tfactor=M_.final_stage_colour;\n' % ('in_d1' if specular else 'vec4(0.0)')
            + '\n'.join(lines) + '\n    vec4 c=clamp(current,0.0,1.0);\n' + tail + '}\n')
    for left in (r'\balpha_test\b', r'(?<!PS_\.)\bfog_params\b', r'\bkonst\b', r'\bmisc\b', r'\bflags\.'):
        found = re.search(left, text)
        if found:
            raise SystemExit('particle cascade: %s left in %r' % (left, text[max(0, found.start() - 60):found.start() + 40]))
    return text.replace('@@ABI@@\n', ABI.lstrip('\n'), 1)


def generic_cascade_pixel(sets, alpha):
    """The generic effect cascade (render/typed_effect_generic.hpp): any fixed-function stage cascade of an effect
    material, its stage words read from the material record (typed_gpu_abi.hpp: stage s < 3 in layers[s].bump, stage 3 in
    layers[0..1].bump_luminance.zw, count and textured mask in layers[2].bump_luminance.zw), the stages unrolled with
    constant indices; the same operations, argument rules and epilogue as cascade_pixel. `sets`: the texture sets the
    vertex supplies (1 world, 1..4 screen)."""
    src = open(os.path.join(SHADERS, 'pc_ffp_fsh.glsl')).read()
    begin = src.index('    vec4 c=clamp(current,0.0,1.0);\n')
    tail = src[begin + len('    vec4 c=clamp(current,0.0,1.0);\n'):src.rindex('}')]
    if not alpha:
        tail = spec.alpha_block('    vec4 c;\n' + tail, 0, 'generic cascade')[len('    vec4 c;\n'):]
    tail = tail.replace('alpha_test.x!=0.0', 'M_.power_alpha.w!=8.0').replace('alpha_test.y', 'M_.power_alpha.z').replace('int(alpha_test.z)', 'int(M_.power_alpha.w)')
    tail = tail.replace('fog_params', 'TFOG_P').replace('fog_colour', 'TFOG_C')
    ops = ''.join('    case %du:return %s;\n' % (k, v) for k, v in sorted(spec.FFP_OPS.items()))
    coord = ''.join('    if(t==%du)return in_t%d;\n' % (k, k) for k in range(1, sets)) + '    return in_t0;\n'
    stage = []
    for k in range(4):
        w = ('floatBitsToUint(M_.layers[%d].bump)' % k if k < 3 else
             'floatBitsToUint(vec4(M_.layers[0].bump_luminance.zw,M_.layers[1].bump_luminance.zw))')
        stage.append(
            '    if(count>%du){uvec4 w=%s;\n'
            '     uint ca1=w.y&255u,ca2=(w.y>>8)&255u,ca0=(w.y>>16)&255u,res=(w.y>>24)&255u;\n'
            '     uint aa1=w.w&255u,aa2=(w.w>>8)&255u,aa0=(w.w>>16)&255u,tci=(w.w>>24)&255u;\n'
            '     texel=((mask>>%du)&1u)!=0u?texture(tex%d,coord(tci).xy):vec4(1.0);\n'
            '     vec4 r=clamp(op_value(w.x,arg_value(ca0,%d),arg_value(ca1,%d),arg_value(ca2,%d)),0.0,1.0);\n'
            '     if(w.z<=1u)r.w=current.w;else if(w.x==24u)r.w=r.x;\n'
            '     else r.w=clamp(op_value(w.z,arg_value(aa0,%d),arg_value(aa1,%d),arg_value(aa2,%d)).w,0.0,1.0);\n'
            '     if(res==5u)temp=r;else current=r;}\n' % ((k, w, k, k) + (k,) * 6))
    inputs = ['layout(location=0) in vec4 in_d0;'] + ['layout(location=%d) in vec4 in_t%d;' % (2 + k, k) for k in range(sets)]
    if 'in_fog' in tail:
        inputs.append('layout(location=%d) in float in_fog;' % spec.VARYINGS.index('fog'))
    text = ('#version 460\n'
            '// Generic effect stage cascade, %d texture set(s) (tools/generate_switch_typed_shaders.py). Do not edit.\n' % sets
            + '\n'.join(inputs) + '\nlayout(location=0) out vec4 out_colour;\n@@ABI@@\n'
            + ''.join('layout(binding=%d) uniform sampler2D tex%d;\n' % (k, k) for k in range(4))
            + 'vec4 current,temp,texel,diffuse,specular,tfactor;\nvec4 TFOG_P,TFOG_C;\n'
            'vec4 coord(uint t){\n' + coord + '}\n'
            'vec4 arg_value(uint a,int s){\n'
            '    vec4 r;\n'
            '    switch(a&15u){\n'
            '    case 0u:r=diffuse;break;case 1u:r=current;break;case 2u:r=texel;break;case 3u:r=tfactor;break;\n'
            '    case 4u:r=specular;break;case 5u:r=temp;break;\n'
            '    case 6u:r=s==0?M_.layers[0].constant_a:s==1?M_.layers[1].constant_a:s==2?M_.layers[2].constant_a:current;break;\n'
            '    default:r=current;break;}\n'
            '    if((a&16u)!=0u)r=vec4(1.0)-r;\n'
            '    if((a&32u)!=0u)r=vec4(r.w);\n'
            '    return r;}\n'
            'vec4 op_value(uint o,vec4 a0,vec4 p,vec4 q){\n'
            '    switch(o){\n' + ops + '    default:return p;}\n}\n'
            'void main(){\n'
            '    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;\n'
            '    diffuse=in_d0;specular=vec4(0.0);current=diffuse;temp=vec4(0.0);tfactor=M_.final_stage_colour;\n'
            '    const uint count=floatBitsToUint(M_.layers[2].bump_luminance.z),mask=floatBitsToUint(M_.layers[2].bump_luminance.w);\n'
            + ''.join(stage) + '    vec4 c=clamp(current,0.0,1.0);\n' + tail + '}\n')
    for left in (r'\balpha_test\b', r'(?<!PS_\.)\bfog_params\b', r'\bkonst\b', r'\bmisc\b', r'\bflags\.'):
        found = re.search(left, text)
        if found:
            raise SystemExit('generic cascade: %s left in %r' % (left, text[max(0, found.start() - 60):found.start() + 40]))
    return text.replace('@@ABI@@\n', ABI.lstrip('\n'), 1)


EFFECT_PARTICLE_WORLD_GENERIC, EFFECT_PARTICLE_SCREEN_GENERIC = 11, 12


def generic_effect_programs():
    """[(key, vertex text, pixel text)]: the generic cascade for world quads (1 set) and screen quads (1..4 sets), both
    alpha-test variants; descriptor "Effect 9 v 1 <11|12> <sets> 0 0 p 0 15 1 0 0 0 0" (typed_effect_generic.hpp)."""
    out = []
    for world, sets_list in ((True, (1,)), (False, (1, 2, 3, 4))):
        effect = EFFECT_PARTICLE_WORLD_GENERIC if world else EFFECT_PARTICLE_SCREEN_GENERIC
        for sets in sets_list:
            fields = 'Effect %d v 1 %d %d 0 0 p 0 15 1 0 0 0 0' % (PARTICLE_KIND, effect, sets)
            base = descriptor_key(fields.split())[1]
            for alpha in (0, 1):
                pixel = generic_cascade_pixel(sets, alpha)
                reads = spec.reads(pixel)
                vertex = world_vertex(reads, effect) if world else screen_vertex(reads, effect)
                out.append((variant_key(base, alpha, 0), vertex, pixel))
    return out


def particle_programs(uber):
    """[(key, vertex text, pixel text)] of tools/switch_typed_effects.txt, both alpha-test variants each."""
    out = []
    for raw in open(EFFECTS):
        line = raw.split('#', 1)[0].split()
        if not line:
            continue
        what, where, mask, *ops = line
        n = lambda x: int(x, 0)
        mask = n(mask)
        if where not in ('world', 'screen') or what not in ('cascade', 'program'):
            raise SystemExit('effects: %r' % raw)
        world = where == 'world'
        if what == 'cascade':
            if len(ops) % 4:
                raise SystemExit('effects: %r' % raw)
            stages = [tuple(n(x) for x in ops[i:i + 4]) for i in range(0, len(ops), 4)]
            effect = EFFECT_PARTICLE_WORLD_CASCADE if world else EFFECT_PARTICLE_SCREEN_CASCADE
            fields = 'Effect %d v 1 %d 0 0 0 p %d %s %d 1 0 0 0 0' % (PARTICLE_KIND, effect, len(stages),
                     ' '.join('%d %d %d %d 0' % st for st in stages), mask)
        else:
            if ops:
                raise SystemExit('effects: %r' % raw)
            effect = EFFECT_PARTICLE_WORLD_PROGRAM if world else EFFECT_PARTICLE_SCREEN_PROGRAM
            fields = 'Effect %d v 1 %d 0 0 0 p 0 %d 0 0 0 0 0' % (PARTICLE_KIND, effect, mask)
        base = descriptor_key(fields.split())[1]
        for alpha in (0, 1):
            if what == 'cascade':
                pixel = cascade_pixel(stages, mask, alpha)
            else:
                # The EXE particle program without the arcade / near-glass terms (its vertex functions write zero t4 / t5 /
                # t7); its fog stays (a world particle material can fog).
                pixel = prune_pixel_inputs(lean_glow_pixel(pixel_program(uber['ps11'], 'ps11', [PARTICLE_PROGRAM_BLOB], 'Effect', alpha, 0,
                                                                         instance=False), keep_fog=True))
            reads = spec.reads(pixel)
            vertex = world_vertex(reads, effect) if world else screen_vertex(reads, effect)
            out.append((variant_key(base, alpha, 0), vertex, pixel))
    return out


def effect_programs(uber, by_kind, img):
    """[(key, vertex text, pixel text)] of the effects' native programs (switch_typed_effects.hpp ids)."""
    def key(effect):
        return variant_key(descriptor_key(('Effect %d v 1 %d 0 0 0 p 0 0 0 0 0 0 0' % (EFFECT_KIND, effect)).split())[1], 0, 0)
    out = []
    # Car shadow volumes (pc_shadow_volume 421A90): the EXE's vertex program 623E38 (the clip transform only); colour
    # writes are off, the pixel stage writes nothing that is kept.
    blob = next(i for i, (va, _) in enumerate(by_kind['vs']) if va == 0x623E38)
    volume = spec.vs_outputs(vertex_program(uber['vs'], [blob], pcs.dcl_table(by_kind['vs'][blob][1]), 'Effect', img), 0, 'shadow vs')
    out.append((key(EFFECT_SHADOW_VOLUME), volume,
                '#version 460\n// Shadow volume pixel stage: colour writes are disabled by its material.\n'
                'layout(location=0) out vec4 out_colour;\nvoid main(){out_colour=vec4(0.0);}\n'))
    # Screen-space colour quads (the shadow resolve 4220F0, FVF XYZRHW | DIFFUSE): as the fixed-function cascade with
    # MODULATE(TEXTURE, DIFFUSE) and no texture bound (white), i.e. the vertex colour.
    screen = ('#version 460\n// Pretransformed colour quad (tools/generate_switch_typed_shaders.py, effect %d). Do not edit.\n'
              '@@ABI@@\ninvariant gl_Position;\n'
              'layout(location=0) in vec4 in_a0;\nlayout(location=2) in vec4 in_a2;\nlayout(location=0) out vec4 out_d0;\n'
              'void main(){\n'
              '    const float w=1.0/in_a0.w;\n'
              '    vec4 oPos=vec4(((in_a0.x+PS_.screen.z)*PS_.screen.x-1.0)*w,(1.0-(in_a0.y+PS_.screen.w)*PS_.screen.y)*w,in_a0.z*w,w);\n'
              '    gl_Position=vec4(oPos.x+PS_.viewport_fix.x*oPos.w,oPos.y-PS_.viewport_fix.y*oPos.w,oPos.z,oPos.w);\n'
              '    out_d0=in_a2;\n}\n' % EFFECT_SCREEN_COLOUR).replace('@@ABI@@\n', ABI.lstrip('\n'), 1)
    # Glare (pc_glare 4152E0 / 415630 / 415ED0) and the cabinet's bright pass: EXE ps.1.1 programs over pretransformed
    # quads (FVF 0x144 / 0x444), without alpha test or fog (414F00 turns both off).
    for effect, kind, blob, family in ((EFFECT_GLOW_BRIGHT, 12, 50, 'GlowBright'), (EFFECT_GLOW_BLUR, 13, 51, 'Effect'),
                                       (EFFECT_GLOW_COMPOSITE, 13, 52, 'Effect'), (EFFECT_GLOW_ARCADE, 12, 60, 'GlowBright')):
        pixel = prune_pixel_inputs(lean_glow_pixel(pixel_program(uber['ps11'], 'ps11', [blob], family, 0, 0, instance=False)))
        out.append((variant_key(descriptor_key(('Effect %d v 1 %d 0 0 0 p 0 0 0 0 0 0 0' % (kind, effect)).split())[1], 0, 0),
                    screen_vertex(spec.reads(pixel), effect), pixel))
    out.append((key(EFFECT_SCREEN_COLOUR), screen,
                '#version 460\nlayout(location=0) in vec4 in_d0;\nlayout(location=0) out vec4 out_colour;\n'
                'void main(){out_colour=clamp(in_d0,0.0,1.0);}\n'))
    out += particle_programs(uber)
    out += generic_effect_programs()
    return out


class _Const:
    """A constant vec4 of a vertex blob, kept as float32 bit patterns (folded back into GLSL bit-exactly)."""
    def __init__(self, bits):
        self.bits = tuple(bits)

    def value(self):
        return [struct.unpack('<f', struct.pack('<I', b))[0] for b in self.bits]

    @staticmethod
    def of(values):
        return _Const(struct.unpack('<I', struct.pack('<f', v))[0] for v in values)

    def sw(self, s):
        if len(s) != 4:
            raise ValueError(s)                                  # only whole-vec4 swizzles stay vec4 expressions
        return _Const(self.bits['xyzw'.index(c)] for c in s)

    def __neg__(self):
        return _Const(b ^ 0x80000000 for b in self.bits)

    def __mul__(self, k):
        if not isinstance(k, float):
            raise ValueError(k)
        return _Const.of([v * k for v in self.value()])

    def glsl(self):
        return 'uintBitsToFloat(uvec4(%s))' % ','.join('0x%08xu' % b for b in self.bits)


def _const_expression(text, consts):
    """Evaluates a translated blob expression built only from literal constants (uintBitsToFloat(uvec4(...))), the
    temporaries holding them, swizzles, negation and the _x2 / _x4 / _d2 result modifiers (exact float32 scalings); None when anything else
    (a register, a record, a function) takes part."""
    text = re.sub(r'uintBitsToFloat\(uvec4\((0x[0-9a-f]{8})u,(0x[0-9a-f]{8})u,(0x[0-9a-f]{8})u,(0x[0-9a-f]{8})u\)\)',
                  r'_Const((\1,\2,\3,\4))', text)
    text = re.sub(r'\)\.([xyzw]{1,4})\b', r").sw('\1')", text)
    for name in set(re.findall(r'\bt(\d+)\b', text)):
        if int(name) not in consts:
            return None
    text = re.sub(r'\bt(\d+)\b', r'_T[\1]', text)
    if re.search(r'[A-Za-z_][A-Za-z_0-9]*', re.sub(r"_Const|_T|\.sw|'[xyzw]+'|0x[0-9a-f]{8}", '', text)):
        return None
    try:
        result = eval(text, {'_Const': _Const, '_T': consts, '__builtins__': {}})
    except Exception:
        return None
    return result if isinstance(result, _Const) else None


def _constant_outputs(vertex):
    """The vertex output registers (oD[n] / oT[n]) every write of which, in the blobs main() calls, stores the same
    full-register literal constant; registers never written keep main()'s zero."""
    called = set(re.findall(r'\b(f\d+)\(\);', vertex[vertex.index('void main(){'):]))
    writes = {}
    for name, body in re.findall(r'void (f\d+)\(\)\{ // \w+\n(.*?)\n\}', vertex, re.S):
        if name not in called:
            continue
        consts = {}
        for statement in body.split('\n'):
            statement = statement.strip()
            m = re.fullmatch(r'vec4 t(\d+)=(.*);', statement)
            if m:
                value = _const_expression(m.group(2), consts)
                if value is not None:
                    consts[int(m.group(1))] = value
                continue
            for reg, n, mask in re.findall(r'\bo([DT])\[(\d)\](\.[xyzw]+)?\s*=(?!=)', statement):
                register = ('d' if reg == 'D' else 't') + n
                m = re.fullmatch(r'o[DT]\[\d\]=(.*);', statement)
                value = _const_expression(m.group(1), consts) if m and not mask else None
                writes.setdefault(register, []).append(value)
    outputs = {}
    for register in ['d0', 'd1', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7']:
        values = writes.get(register)
        if values is None:
            outputs[register] = _Const((0, 0, 0, 0))
        elif all(v is not None and v.bits == values[0].bits for v in values):
            outputs[register] = values[0]
    return outputs


def fold_constant_interpolants(vertex, pixel):
    """Exact specialisation of a model program pair: an interpolant whose vertex output is the same constant at every
    vertex (a register no blob of this program writes keeps main()'s zero; the port's arcade marker blob writes the
    literal -4 to oT[4]) is read by the pixel program as that constant (its declaration removed). The compiler then
    folds what depended on it - the arcade marker tests on t4 / t5, the back-colour swap on t5 / t6 / t7, constant colour
    inputs - and the vertex stage no longer writes it (vs_outputs keeps only what the pixel reads)."""
    outputs = _constant_outputs(vertex)

    def all_below(register, limit):
        value = outputs.get(register)
        return None if value is None else all(v < limit for v in value.value())

    for name in ['d0', 'd1', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7']:
        value = outputs.get(name)
        if value is None or not re.search(r'\bin_%s\b' % name, pixel):
            continue
        literal = value.glsl()
        if name in ('d0', 'd1'):
            literal = 'clamp(%s,0.0,1.0)' % literal            # out_dN=clamp(oD[N],0.0,1.0)
        elif name in ('t6', 't7'):
            back = all_below('t5', -7.0)                         # out_t6/t7 clamp on the arcade back-colour marker
            clamped = all(0.0 <= v <= 1.0 for v in value.value())
            if back is None and not clamped:
                continue
            if back:
                literal = 'clamp(%s,0.0,1.0)' % literal
        k = spec.VARYINGS.index(name)
        pixel = re.sub(r'layout\(location=%d\) in vec4 in_%s;\n' % (k, name), '', pixel)
        pixel = re.sub(r'\bin_%s\b' % name, literal, pixel)
    return pixel


def compact_model_rows(model_stages, written):
    rows = ['// Generated by tools/generate_switch_typed_shaders.py from tools/switch_typed_compact_programs.txt.']
    manifest = Path(COMPACT_PROGRAMS)
    if not manifest.exists():
        return rows
    seen = set()
    fog_variants = {'normal': 'false', 'disabled': 'true', 'vertex': '2u'}
    for line in manifest.read_text(encoding='ascii').splitlines():
        line = line.split('#', 1)[0].strip()
        if not line:
            continue
        key, layer, fog, original, compact = (field.strip() for field in line.split('|'))
        key, layer = int(key, 16), int(layer)
        reference = model_stages.get(key)
        if reference is None:
            continue  # A partial catalogue may omit this material.
        if reference != original.split():
            raise SystemExit(f'Compact program {key:08x}: reference stages changed')
        identity = key, layer, fog
        names = compact.split()
        if (identity in seen or layer not in (3, 5) or fog not in fog_variants or
                (layer != 3 and fog != 'normal') or len(names) != len(reference)):
            raise SystemExit(f'Invalid compact model selection: {line}')
        seen.add(identity)
        for name, suffix in zip(names, ('vsh', 'fsh', 'ss_fsh')):
            if not re.fullmatch(r'compact_[a-z0-9_]+_' + suffix, name):
                raise SystemExit(f'Invalid compact model stage: {name}')
            shader = Path(SHADERS) / (name + '.glsl')
            if name not in written:
                written[name] = uniform_usage(shader.read_text(encoding='ascii'))
        paths = [f'"romfs:/shaders/{name}.dksh"' for name in names]
        if len(paths) == 2:
            paths.append('nullptr')
        rows.append(f'{{0x{key:08x}u,{layer}u,{fog_variants[fog]},' + ','.join(paths) + '},')
    return rows


RECORDS_FOG = '    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;\n'


def specialise_state(pixel, alpha_function, fog_mode):
    """A model pixel program for one draw state, as the compatibility route's pixel_state_key variants: the material's
    alpha function (power_alpha.w: D3DCMP 1..7, 8 = no test) and the effective fog mode (fog_params.x of a fogged
    material: 0 none, 1 exp, 2 exp2, 3 linear, 4 vertex) become constants, and the near glass / near part branches go
    (the recorder selects these programs only for draws without that style). Exact: power_alpha.w and fog_params.x /
    .w (always 1, typed_gpu_abi) hold these values for every draw that selects the variant; the reference, the fog
    range and colour stay uniforms."""
    lines = pixel.split('\n')
    at = next((k for k, line in enumerate(lines) if line == RECORDS_FOG.rstrip('\n')), None)
    if at is None or not lines[at + 1].startswith('    if((I_.b.y&2u)!=0u)') or not lines[at + 2].startswith('    else if((I_.b.y&4u)!=0u)'):
        raise SystemExit('state variant: unexpected fog records')
    fog = 'vec4(0.0)' if fog_mode == 0 else 'vec4(%d.0,PS_.fog_params.yz,1.0)' % fog_mode
    lines[at:at + 3] = ['    TFOG_P=%s;TFOG_C=PS_.fog_colour;' % fog]
    pixel = '\n'.join(lines)
    pixel = pixel.replace('int(M_.power_alpha.w)', '%d' % alpha_function).replace('M_.power_alpha.w', '%d.0' % alpha_function)
    if 'M_.power_alpha.w' in pixel or 'I_.b.y' in pixel:
        raise SystemExit('state variant: state left in the program')
    return pixel


def state_variant_rows():
    """tools/switch_typed_state_variants.txt: 'key alpha fog' per line (states measured by OR2_TYPED_MODEL_PROGRAM_CENSUS,
    near style excluded). Unlisted states keep the generic program."""
    rows = []
    manifest = Path(STATE_PROGRAMS)
    if manifest.exists():
        for line in manifest.read_text(encoding='ascii').splitlines():
            line = line.split('#', 1)[0].strip()
            if line:
                key, alpha, fog = line.split()
                rows.append((int(key, 16), int(alpha), int(fog)))
    if len(set(rows)) != len(rows) or any(not 1 <= a <= 8 or not 0 <= f <= 4 for _, a, f in rows):
        raise SystemExit('invalid state variant manifest')
    return rows


# Development A/B: OR2_FOLD_ZERO_INTERPOLANTS=0 generates the unfolded model programs.
FOLD_ZERO_INTERPOLANTS = os.environ.get('OR2_FOLD_ZERO_INTERPOLANTS', '1') != '0'


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    catalogue = sys.argv[2] if len(sys.argv) == 3 else PROGRAMS
    data = open(sys.argv[1], 'rb').read()
    if hashlib.sha256(data).hexdigest() != pcs.EXPECTED_SHA256:
        raise SystemExit('unexpected OR2006C2C.EXE hash')
    img = pcs.Image(data)
    by_kind = {'vs': [], 'ps11': [], 'ps14': []}
    for va, toks in pcs.blobs(img):
        by_kind[pcs.VERSIONS[toks[0]]].append((va, toks))
    uber = {k: open(os.path.join(SHADERS, v[0])).read() for k, v in spec.KINDS.items()}
    programs, keys = [], {}
    if os.path.exists(catalogue):
        for line in open(catalogue):
            line = line.split('#')[0].strip()
            if not line:
                continue
            desc, vs, ps = line.split('|')
            family, base, variants = descriptor_key(desc.split())
            vs_kind, *vsb = vs.split()
            ps_kind, *psb = ps.split()
            if vs_kind != 'vs' or ps_kind not in ('ps11', 'ps14'):
                raise SystemExit('bad program line: %r' % line)
            for alpha, cube in variants:
                key = variant_key(base, alpha, cube)
                program = (family, tuple(int(b) for b in vsb), ps_kind, tuple(int(b) for b in psb), alpha, cube)
                if key in keys and keys[key] != program:
                    raise SystemExit('program key %08x names two programs (%r, %r): the descriptor misses a bit' % (key, keys[key], program))
                if key not in keys:
                    keys[key] = program
                    programs.append((key, family, list(program[1]), ps_kind, list(program[3]), alpha, cube))
    table = ['// Generated by tools/generate_switch_typed_shaders.py from tools/switch_typed_programs.txt. Do not edit.',
             '// {program key, vertex shader, fragment shader, per-sample fragment shader (alpha-tested programs)}']
    written, model_stages = {}, {}
    states = {}
    for key, alpha_function, fog_mode in state_variant_rows():
        states.setdefault(key, []).append((alpha_function, fog_mode))
    state_table = ['// Generated by tools/generate_switch_typed_shaders.py from tools/switch_typed_state_variants.txt. Do not edit.',
                   '// {program key, alpha function (8 = no test), fog mode, vertex, fragment, per-sample fragment}']
    for key, family, vs, ps_kind, psb, alpha, cube in programs:
        dcls = []
        for b in vs:
            dcls += pcs.dcl_table(by_kind['vs'][b][1])
        # The vertex program writes only the interpolants its pixel program reads (as the compatibility route's
        # output variants did): less varying traffic, same position (gl_Position is invariant).
        pixel = pixel_program(uber[ps_kind], ps_kind, psb, family, alpha, cube)
        full_vertex = vertex_program(uber['vs'], vs, dcls, family, img)

        def program_stages(pixel):
            reads = spec.reads(pixel)
            vertex = spec.vs_outputs(full_vertex, reads, 'typed vs')
            # The pixel program declares only what it reads, so both stages' interfaces match exactly (Vulkan requires
            # every fragment input to be a vertex output): unread inputs lose their declaration and their unused copy.
            for k, name in enumerate(spec.VARYINGS):
                if reads >> k & 1:
                    continue
                pixel = re.sub(r'layout\(location=%d\) in (vec4|float) in_%s;\n' % (k, name), '', pixel)
                pixel = re.sub(r'\b(TC|T|VC)\[\d\]=in_%s;' % name, '', pixel)
                if re.search(r'\bin_%s\b' % name, pixel):
                    raise SystemExit('pixel input in_%s is read after all' % name)
            stages = [(vertex, 'vsh'), (pixel, 'fsh')]
            # transparency_supersampling: an alpha-tested program also gets its per-sample pixel stage (the same source
            # with OR2_SAMPLE_SHADING defined: reading gl_SampleID runs it per MSAA sample), on multisampled back buffers.
            if alpha:
                if '#ifdef OR2_SAMPLE_SHADING' not in pixel:
                    raise SystemExit('alpha-tested program without its sample-shading block')
                stages.append((pixel.replace('#version 460\n', '#version 460\n#define OR2_SAMPLE_SHADING\n', 1), 'ss_fsh'))
            return [(text, 'typed_%s_%s' % (hashlib.sha256(text.encode()).hexdigest()[:12], suffix)) for text, suffix in stages]

        unfolded = program_stages(pixel)
        stages = program_stages(fold_constant_interpolants(full_vertex, pixel)) if FOLD_ZERO_INTERPOLANTS else unfolded
        # Programs share identical stages (one vertex program under several combiners and the reverse): each distinct
        # text is written once, named by its content, and loaded once by SwitchTypedPrograms.
        names = []
        for text, name in stages:
            if name not in written:
                publish_text(os.path.join(SHADERS, name + '.glsl'), text)
                written[name] = uniform_usage(text)
            names.append(name)
        sample = '"romfs:/shaders/%s.dksh"' % names[2] if alpha else 'nullptr'
        table.append('{0x%08xu,"romfs:/shaders/%s.dksh","romfs:/shaders/%s.dksh",%s},' % (key, names[0], names[1], sample))
        # tools/switch_typed_compact_programs.txt names its reference stages as generated before the folding.
        model_stages[key] = [name for _, name in unfolded]
        for alpha_function, fog_mode in sorted(states.pop(key, [])):
            if not alpha and alpha_function != 8:
                raise SystemExit('state variant %08x: alpha function on a program without the test' % key)
            state_pixel = specialise_state(pixel, alpha_function, fog_mode)
            if FOLD_ZERO_INTERPOLANTS:
                state_pixel = fold_constant_interpolants(full_vertex, state_pixel)
            state_names = []
            for text, name in program_stages(state_pixel):
                if name not in written:
                    publish_text(os.path.join(SHADERS, name + '.glsl'), text)
                    written[name] = uniform_usage(text)
                state_names.append(name)
            paths = ['"romfs:/shaders/%s.dksh"' % name for name in state_names] + ['nullptr'] * (3 - len(state_names))
            state_table.append('{0x%08xu,%du,%du,%s},' % (key, alpha_function, fog_mode, ','.join(paths)))
    # The effects producers' programs (not from the material catalogue): their materials name them by
    # ProgramKind::Shadow (14) and a fixed vertex function (AuthoredVertexFamily::Fixed = 1, function = the effect id).
    for key, vertex, pixel in effect_programs(uber, by_kind, img):
        if key in keys:
            raise SystemExit('effect program key %08x collides with a material program' % key)
        names = []
        for text, suffix in ((vertex, 'vsh'), (pixel, 'fsh')):
            name = 'typed_%s_%s' % (hashlib.sha256(text.encode()).hexdigest()[:12], suffix)
            if name not in written:
                publish_text(os.path.join(SHADERS, name + '.glsl'), text)
                written[name] = uniform_usage(text)
            names.append(name)
        table.append('{0x%08xu,"romfs:/shaders/%s.dksh","romfs:/shaders/%s.dksh",nullptr},' % (key, names[0], names[1]))
        programs.append(key)
    if states:
        raise SystemExit('state variants for unknown programs: %s' % ' '.join('%08x' % k for k in sorted(states)))
    compact = compact_model_rows(model_stages, written)
    masks = ['// Generated by tools/generate_switch_typed_shaders.py. Do not edit.\n']
    masks.extend('{"romfs:/shaders/%s.dksh",0x%02xu},\n' % item for item in sorted(written.items()))
    publish_text(UNIFORM_USAGE, ''.join(masks))
    publish_text(COMPACT_INC, '\n'.join(compact) + '\n')
    publish_text(STATE_INC, '\n'.join(state_table) + '\n')
    # Publish the table only after the files it names exist. A retained stage's
    # content-addressed path and timestamp stay stable during generation.
    publish_text(INC, '\n'.join(table) + '\n')
    for path in Path(SHADERS).glob('typed_*.glsl'):
        if path.stem not in written:
            path.unlink()
    print('%d distinct shader stages' % len(written))
    print('%d native programs' % len(programs))


if __name__ == '__main__':
    main()
