#!/usr/bin/env python3
"""Particle programs from an OR2_PARTICLE_STATE_CENSUS file.

Usage: particle_census_effects.py CENSUS [EFFECTS]

Reads the census (src/platform/native_race_effects.cpp ParticleCensus: one line per distinct D3D9 state of a particle
or tire-mark draw) and derives, for each state, the typed particle program pc_typed_particles.hpp material() selects:
the same canonical encoding (an argument the operation does not read is 0, RESULTARG 1 or 5, a disabled alpha
operation 1 without arguments, the coordinate set only on a textured stage). Prints the program lines
(tools/switch_typed_effects.txt syntax) with the draw count each one covers, the lines EFFECTS (default
tools/switch_typed_effects.txt) lacks, and the states material() refuses with its reason. Writes nothing.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EFFECTS = os.path.join(ROOT, 'tools', 'switch_typed_effects.txt')


def parse(line):
    m = re.match(r'(\d+) (.*)$', line.strip())
    if not m:
        return None
    count, rest = int(m.group(1)), m.group(2)
    fields = dict(re.findall(r'(\w+)=(\S+)', rest))
    return count, fields


def vertex_kind(fvf):
    return {0x142: 'world', 0x144: 'screen', 0x42: 'points'}.get(fvf)


def program(fields):
    """(line, None) or (None, reason): material() for one census state."""
    h = lambda x: int(x, 16)
    fvf = h(fields['fvf'])
    kind = vertex_kind(fvf)
    if kind is None:
        return None, 'FVF %x' % fvf
    if h(fields['vs']):
        return None, 'vertex shader'
    ps = fields['ps']
    if ps not in ('0', '95af9c'):
        return None, 'pixel shader other than 623830'
    rs = {int(k): h(v) for k, v in (x.split(':') for x in fields['rs'].split(','))}
    for state, why in ((52, 'stencil'), (206, 'separate alpha blend')):
        if rs.get(state):
            return None, why
    tex = fields['tex'].split(',')
    where = 'world' if kind == 'world' else 'screen'
    if ps == '95af9c':
        return 'program %s %d' % (where, 1 if tex[0] != '0' else 0), None
    if rs.get(29) and (fvf & 0x80) and fvf != 0x1d2:
        return None, 'specular'
    stages, mask = [], 0
    def args(op, a1, a2, a0):
        if op == 2:
            a2 = 0
        if op == 3:
            a1 = 0
        if op not in (25, 26):
            a0 = 0
        return (a1 & 255) | ((a2 & 255) << 8) | ((a0 & 255) << 16)
    for s in range(4):
        q = [h(x) for x in fields['tss%d' % s].split(',')]
        cop, ca1, ca2, aop, aa1, aa2, ca0, aa0, result, tci, ttf, constant = q
        if cop <= 1:
            break
        if ttf:
            return None, 'texture transform'
        if tci >> 16:
            return None, 'texture coordinate generation'
        if s >= 3 and any((a & 15) == 6 for a in (ca1, ca2, ca0, aa1, aa2, aa0)):
            return None, 'D3DTA_CONSTANT on stage 3'
        textured = tex[s] != '0'
        cargs = args(cop, ca1, ca2, ca0) | ((5 if result == 5 else 1) << 24)
        a = 1 if aop <= 1 else aop
        aargs = (0 if a == 1 else args(a, aa1, aa2, aa0)) | (((tci & 3) if textured else 0) << 24)
        if textured:
            mask |= 1 << s
        stages.append('%d 0x%08x %d 0x%08x' % (cop, cargs, a, aargs))
    return ('cascade %s %d %s' % (where, mask, ' '.join(stages))).rstrip(), None


def existing(path):
    lines = set()
    for raw in open(path):
        line = raw.split('#', 1)[0].split()
        if line:
            n = lambda x: '0x%08x' % int(x, 0) if x.startswith('0x') else str(int(x, 0))
            lines.add(' '.join(line[:2] + [str(int(line[2], 0))] + [n(x) for x in line[3:]]))
    return lines


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    have = existing(sys.argv[2] if len(sys.argv) == 3 else EFFECTS)
    programs, refused = {}, {}
    for raw in open(sys.argv[1]):
        if raw.startswith('#'):
            continue
        parsed = parse(raw)
        if not parsed:
            continue
        count, fields = parsed
        line, why = program(fields)
        zone = fields.get('zone', '?')
        if line:
            programs.setdefault(line, [0, set()])
            programs[line][0] += count
            programs[line][1].add(zone)
        else:
            refused.setdefault(why, [0, set()])
            refused[why][0] += count
            refused[why][1].add(zone)
    print('# programs (draws, zones)')
    for line, (count, zones) in sorted(programs.items(), key=lambda x: -x[1][0]):
        print('%s%s    # %d draws, zones %s' % (line, '' if line in have else '   # MISSING', count, ','.join(sorted(zones))))
    print('# refused (draws, zones)')
    for why, (count, zones) in sorted(refused.items(), key=lambda x: -x[1][0]):
        print('# %s: %d draws, zones %s' % (why, count, ','.join(sorted(zones))))


if __name__ == '__main__':
    main()
