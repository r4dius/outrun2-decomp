#!/usr/bin/env python3
"""Write C++ for simple game functions that still lack a definition:

  mov eax/al,[g_x]; ret                   -> getter
  jmp FUN_x                               -> forwarding call
  push esi; mov esi,ecx; call DTOR; ...   -> scalar deleting destructor
  push esi; mov esi,ecx; call BASE; vtable; one field -> derived constructor

into matching/src/game/getters.cpp and matching/src/game/deleting_dtors.cpp
(symbols for the generated classes go to matching/symbols_simple.csv).
Run `mtool.py diff` afterwards and drop what does not match.
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mtool  # noqa: E402

REGION = os.environ.get('OR2_GEN_REGION', 'game')
SUB = 'game' if REGION == 'game' else REGION
GETTERS = os.path.join(mtool.MDIR, 'src', SUB, 'getters.cpp' if REGION == 'game' else 'getters_%s.cpp' % REGION)
DTORS = os.path.join(mtool.MDIR, 'src', SUB, 'deleting_dtors.cpp' if REGION == 'game' else 'deleting_dtors_%s.cpp' % REGION)
SYMS = os.path.join(mtool.MDIR, 'symbols_simple.csv' if REGION == 'game' else 'symbols_simple_%s.csv' % REGION)


def defined():
    names = set()
    for src in mtool.sources():
        if src in (GETTERS, DTORS):
            continue
        text = open(src, encoding='latin1').read()
        for m in re.finditer(r'^[^ \n/].*\bFUN_([0-9a-f]{6})\s*\([^;\n]*\n\{', text, re.M):
            names.add(int(m.group(1), 16))
    own = set()
    if os.path.exists(SYMS):
        own = {int(l.split(',')[0], 16) for l in open(SYMS).read().splitlines()[1:] if l}
    for va in mtool.load_symbols().values():
        if va not in own:
            names.add(va)
    return names


def main():
    exe = mtool.PE(mtool.cfg('exe', 'OR2_EXE'))
    funcs = mtool.load_functions()
    skip = defined()
    externs, getters, dtors, syms = set(), [], [], []
    bases = set()
    for va in sorted(funcs):
        size, region = funcs[va]
        if region != REGION or va in skip or va in mtool.PROTECTION or size > 40:
            continue
        texts = [re.sub(r'\s+', ' ', t) for _, _, t in mtool.disasm(exe.read(va, size), va)]
        name = 'FUN_%06x' % va
        if len(texts) == 2 and texts[1] == 'ret':
            m = re.match(r'mov (eax|al),(?:DWORD PTR |BYTE PTR )?ds:0x([0-9a-f]+)$', texts[0])
            if m:
                ty = {'eax': 'int', 'al': 'char'}[m.group(1)]
                externs.add('extern %s g_%s;' % (ty, m.group(2)))
                getters.append('%s %s()\n{\n    return g_%s;\n}\n' % (ty, name, m.group(2)))
        if len(texts) == 1:
            m = re.match(r'jmp 0x([0-9a-f]+)$', texts[0])
            if m and int(m.group(1), 16) in funcs and funcs[int(m.group(1), 16)][1] == REGION:
                externs.add('void FUN_%s();' % m.group(1))
                getters.append('void %s()\n{\n    FUN_%s();\n}\n' % (name, m.group(1)))
        if len(texts) == 8 and texts[:2] == ['push esi', 'mov esi,ecx'] and \
                texts[5:] == ['mov eax,esi', 'pop esi', 'ret']:
            base = re.match(r'call 0x([0-9a-f]+)$', texts[2])
            vt = re.match(r'mov DWORD PTR \[esi\],0x([0-9a-f]+)$', texts[3])
            fld = re.match(r'mov DWORD PTR \[esi\+0x([0-9a-f]+)\],0x([0-9a-f]+)$', texts[4])
            if base and vt and fld:
                b = 'B_%s' % base.group(1)
                cls = 'C_%06x' % va
                off, val = int(fld.group(1), 16), int(fld.group(2), 16)
                if b not in bases:
                    bases.add(b)
                    dtors.append('struct %s\n{\n    %s();\n    virtual ~%s();\n};\n' % (b, b, b))
                    syms.append('%s,??0%s@@QAE@XZ' % (base.group(1), b))
                dtors.append('struct %s : %s\n{\n    char pad4[0x%x];\n    int field;\n\n'
                             '    __declspec(dllexport) %s();\n};\n' % (cls, b, off - 4, cls))
                dtors.append('%s::%s()\n{\n    field = %d;\n}\n'
                             % (cls, cls, val if val < 0x80000000 else val - 0x100000000))
                syms.append('%06x,??0%s@@QAE@XZ' % (va, cls))
                syms.append('%s,??_7%s@@6B@' % (vt.group(1), cls))
        if len(texts) == 11 and texts[:2] == ['push esi', 'mov esi,ecx'] and \
                texts[3] == 'test BYTE PTR [esp+0x8],0x1' and texts[10] == 'ret 0x4':
            dtor = re.match(r'call 0x([0-9a-f]+)$', texts[2])
            free = re.match(r'call 0x([0-9a-f]+)$', texts[6])
            if dtor and free:
                cls = 'D_%06x' % va
                dva, fva = int(dtor.group(1), 16), int(free.group(1), 16)
                if fva == 0x5801a7:
                    dtors.append('struct %s\n{\n    virtual ~%s();\n};\n' % (cls, cls))
                else:
                    dtors.append('struct %s\n{\n    virtual ~%s();\n    static void operator delete(void *p);\n};\n'
                                 % (cls, cls))
                    syms.append('%06x,??3%s@@SAXPAX@Z' % (fva, cls))
                dtors.append('void *matching_new_%06x()\n{\n    return new %s;\n}\n' % (va, cls))
                syms.append('%06x,??1%s@@UAE@XZ' % (dva, cls))
                syms.append('%06x,??_G%s@@UAEPAXI@Z' % (va, cls))
    with open(GETTERS, 'w', newline='\n') as f:
        f.write('// Plain getters and forwarding calls.\n// Generated by tools/matching/gen_simple.py; kept because they match.\n')
        f.write('#include "matching.h"\n\n' + '\n'.join(sorted(externs)) + '\n\n' + '\n'.join(getters))
    with open(DTORS, 'w', newline='\n') as f:
        f.write('// Scalar deleting destructors around an out-of-line destructor, and constructors\n')
        f.write('// that call a base constructor, set the vtable and one field.\n')
        f.write('// Generated by tools/matching/gen_simple.py; kept because they match.\n')
        f.write('// matching_new_* only make the compiler emit each vtable.\n#include "matching.h"\n\n')
        f.write('\n'.join(dtors))
    with open(SYMS, 'w', newline='\n') as f:
        f.write('va,name\n' + '\n'.join(syms) + '\n')
    print('%d getters/forwarders, %d classes' % (len(getters), len([d for d in dtors if d.startswith('struct')])))


if __name__ == '__main__':
    main()
