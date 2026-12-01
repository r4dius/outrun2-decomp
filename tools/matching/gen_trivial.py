#!/usr/bin/env python3
"""Write C++ for the one-instruction game functions (getters, constant returns,
empty bodies, tail calls into library code) into matching/src/game/trivial.cpp.

Only exact, unambiguous shapes are generated; everything else is left for
hand decompilation. Run `mtool.py diff` afterwards: the generated code is only
kept because it matches.
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mtool  # noqa: E402

REGION = os.environ.get('OR2_GEN_REGION', 'game')
OUT = os.path.join(mtool.MDIR, 'src', REGION, 'trivial.cpp' if REGION == 'game' else 'trivial_%s.cpp' % REGION)


def done_set():
    p = os.path.join(mtool.BUILD, 'results.json')
    if not os.path.exists(p):
        return set()
    import json
    return {int(k, 16) for k, v in json.load(open(p)).items() if v['ok']}


def handwritten():
    """Functions already defined in hand-written sources."""
    names = set()
    for src in mtool.sources():
        if src == OUT:
            continue
        for m in re.finditer(r'FUN_([0-9a-f]{6})\s*\(', open(src, encoding='latin1').read()):
            names.add(int(m.group(1), 16))
    return names


def main():
    exe = mtool.PE(mtool.cfg('exe', 'OR2_EXE'))
    funcs = mtool.load_functions()
    skip = handwritten()
    libsyms = {v: k for k, v in mtool.load_symbols().items()}
    decls, body, keeps = [], [], []
    objmethods = {}
    externs = set()
    for va in sorted(funcs):
        size, region = funcs[va]
        if region != REGION or va in skip or va in mtool.PROTECTION or size > 12:
            continue
        ins = mtool.disasm(exe.read(va, size), va)
        texts = [re.sub(r'\s+', ' ', t) for _, _, t in ins]
        name = 'FUN_%06x' % va
        code = None
        keep = False
        if texts == ['ret']:
            code = 'void %s()\n{\n}\n' % name
        elif len(texts) == 1 and re.match(r'ret 0x[0-9a-f]+$', texts[0]):
            n = int(texts[0].split()[1], 16) // 4
            args = ', '.join('int' for _ in range(n))
            code = 'void __stdcall %s(%s)\n{\n}\n' % (name, args)
            keep = True
        elif len(texts) == 2 and texts[1] == 'ret':
            t = texts[0]
            m = re.match(r'mov (eax|al|ax),(?:DWORD|BYTE|WORD) PTR ds:0x([0-9a-f]+)$', t)
            if m:
                ty = {'eax': 'int', 'al': 'char', 'ax': 'short'}[m.group(1)]
                g = 'g_%s' % m.group(2)
                externs.add('extern %s %s;' % (ty, g))
                code = '%s %s()\n{\n    return %s;\n}\n' % (ty, name, g)
            m = re.match(r'mov eax,0x([0-9a-f]+)$', t)
            if m:
                v = int(m.group(1), 16)
                if 0x596000 <= v < 0x1000000:
                    g = 'g_%06x' % v
                    externs.add('extern char %s[];' % g)
                    code = 'void *%s()\n{\n    return %s;\n}\n' % (name, g)
                else:
                    code = 'int %s()\n{\n    return %d;\n}\n' % (name, v if v < 0x80000000 else v - 0x100000000)
            if t == 'xor eax,eax':
                code = 'int %s()\n{\n    return 0;\n}\n' % name
            if t == 'or eax,0xffffffff':
                code = 'int %s()\n{\n    return -1;\n}\n' % name
            if t == 'xor al,al':
                code = 'bool %s()\n{\n    return false;\n}\n' % name
            if t == 'mov al,0x1':
                code = 'bool %s()\n{\n    return true;\n}\n' % name
            m = re.match(r'(lea|mov) eax,(?:DWORD PTR )?\[ecx(?:\+0x([0-9a-f]+))?\]$', t)
            if m:
                off = int(m.group(2) or '0', 16)
                cls = 'Obj_%06x' % va
                pad = '    char pad[0x%x];\n' % off if off else ''
                if m.group(1) == 'lea':
                    ft = 'int' if off % 4 == 0 else ('short' if off % 2 == 0 else 'char')
                    decls.append('struct %s\n{\n%s    %s field;\n\n    %s *%s();\n};\n' % (cls, pad, ft, ft, name))
                    code = '%s *%s::%s()\n{\n    return &field;\n}\n' % (ft, cls, name)
                    keeps.append('KEEP_METHOD(%s *, %s, %s, ())' % (ft, cls, name))
                else:
                    decls.append('struct %s\n{\n%s    int field;\n\n    int %s();\n};\n' % (cls, pad, name))
                    code = 'int %s::%s()\n{\n    return field;\n}\n' % (cls, name)
                    keeps.append('KEEP_METHOD(int, %s, %s, ())' % (cls, name))
            if t == 'mov eax,DWORD PTR [esp+0x4]':
                code = 'int %s(int value)\n{\n    return value;\n}\n' % name
                keep = True
        elif len(texts) == 2 and re.match(r'(xor eax,eax|xor al,al|mov al,0x1)$', texts[0]) and \
                re.match(r'ret 0x[0-9a-f]+$', texts[1]):
            n = int(texts[1].split()[1], 16) // 4
            args = ', '.join('int' for _ in range(n))
            ty, val = {'xor eax,eax': ('int', '0'), 'xor al,al': ('bool', 'false'),
                       'mov al,0x1': ('bool', 'true')}[texts[0]]
            code = '%s __stdcall %s(%s)\n{\n    return %s;\n}\n' % (ty, name, args, val)
            keep = True
        if len(texts) == 3 and texts[2] == 'ret':
            m1 = re.match(r'mov (eax|al),(?:DWORD|BYTE) PTR \[esp\+0x4\]$', texts[0])
            m2 = re.match(r'mov ds:0x([0-9a-f]+),(eax|al)$', texts[1])
            if m1 and m2 and m1.group(1) == m2.group(2):
                ty = 'int' if m1.group(1) == 'eax' else 'char'
                g = 'g_%s' % m2.group(1)
                externs.add('extern %s %s;' % (ty, g))
                code = 'void %s(%s value)\n{\n    %s = value;\n}\n' % (name, ty, g)
                keep = True
        if len(texts) == 3 and texts[2] == 'ret 0x4':
            m1 = re.match(r'mov (eax|al),(?:DWORD|BYTE) PTR \[esp\+0x4\]$', texts[0])
            m2 = re.match(r'mov (?:DWORD|BYTE) PTR \[ecx(?:\+0x([0-9a-f]+))?\],(eax|al)$', texts[1])
            if m1 and m2 and m1.group(1) == m2.group(2):
                ty = 'int' if m1.group(1) == 'eax' else 'char'
                off = int(m2.group(1) or '0', 16)
                cls = 'Obj_%06x' % va
                pad = '    char pad[0x%x];\n' % off if off else ''
                decls.append('struct %s\n{\n%s    %s field;\n\n    void %s(%s value);\n};\n' % (cls, pad, ty, name, ty))
                code = 'void %s::%s(%s value)\n{\n    field = value;\n}\n' % (cls, name, ty)
                keeps.append('KEEP_METHOD(void, %s, %s, (%s))' % (cls, name, ty))
        if len(texts) == 4 and texts[2:] == ['pop ecx', 'ret']:
            m1 = re.match(r'push 0x([0-9a-f]+)$', texts[0])
            m2 = re.match(r'call 0x([0-9a-f]+)$', texts[1])
            if m1 and m2 and int(m2.group(1), 16) in funcs:
                callee = 'FUN_%s' % m2.group(1)
                externs.add('void %s(int);' % callee)
                code = 'void %s()\n{\n    %s(%d);\n}\n' % (name, callee, int(m1.group(1), 16))
        if len(texts) == 2:
            m1 = re.match(r'mov ecx,0x([0-9a-f]+)$', texts[0])
            m2 = re.match(r'jmp 0x([0-9a-f]+)$', texts[1])
            if m1 and m2 and int(m2.group(1), 16) in funcs and int(m1.group(1), 16) >= 0x596000:
                callee = 'FUN_%s' % m2.group(1)
                cls = 'Global_%s' % m1.group(1)
                g = 'g_%s' % m1.group(1)
                objmethods.setdefault(cls, set()).add(callee)
                externs.add('extern struct %s %s;' % (cls, g))
                code = 'void %s()\n{\n    %s.%s();\n}\n' % (name, g, callee)
        if len(texts) == 1 and re.match(r'jmp 0x[0-9a-f]+$', texts[0]):
            tgt = int(texts[0].split()[1], 16)
            if tgt in libsyms and libsyms[tgt].startswith('_') and '@' not in libsyms[tgt]:
                cname = libsyms[tgt][1:]
                externs.add('extern "C" void %s();' % cname)
                code = 'void %s()\n{\n    %s();\n}\n' % (name, cname)
            elif tgt in funcs and funcs[tgt][1] == 'demonware':
                externs.add('void FUN_%06x();' % tgt)
                code = 'void %s()\n{\n    FUN_%06x();\n}\n' % (name, tgt)
        if code:
            body.append(code)
            if keep:
                keeps.append('KEEP_FUNCTION(%s)' % name)
    for cls in sorted(objmethods):
        ms = ''.join('    void %s();\n' % m for m in sorted(objmethods[cls]))
        decls.append('struct %s\n{\n%s};\n' % (cls, ms))
    with open(OUT, 'w', newline='\n') as f:
        f.write('// One-instruction functions (getters, constant returns, empty bodies).\n')
        f.write('// Generated by tools/matching/gen_trivial.py; kept because they match.\n')
        f.write('#include "matching.h"\n\n')
        f.write('\n'.join(sorted(externs)) + '\n\n')
        f.write('\n'.join(dict.fromkeys(decls)) + '\n')
        f.write('\n'.join(body) + '\n')
        f.write('\n'.join(keeps) + '\n')
    print('%d functions written to %s' % (len(body), os.path.relpath(OUT, mtool.ROOT)))


if __name__ == '__main__':
    main()
