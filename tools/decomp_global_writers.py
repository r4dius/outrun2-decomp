#!/usr/bin/env python3
"""Game globals the matching source writes at run time that the native port reads but never feeds.

The matching decompilation (matching/src) names each PC global g_xxxxxx[_suffix] and shows which
functions write it. The native port reads PC globals two ways: by literal address (m.u32(0x7d2e80u))
or through a field named after the address (pause_780248). For every such read we look for a native
write of the same address: a literal store (put8/16/32/f(0x...)), an assignment to a field named
after it, or a writable mapping of a native field at that address (map(0x...,&field..)).
A global written by the game (outside its boot value) and read natively with no native writer is a
copy the port never updates: PcSceneRenderer::pause_780248 and the 43FB40 globals were such copies.

usage: decomp_global_writers.py [--check] [--all]
  --all lists every read-but-unwritten address, not only those the matching source writes.
Reviewed exceptions: tools/decomp_global_writers_allow.txt (address # reason).
"""
import glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLOW = os.path.join(ROOT, 'tools', 'decomp_global_writers_allow.txt')
GLOBAL_LO, GLOBAL_HI = 0x62a000, 0x9a0000           # .data / .bss of the Steam image
WRITE_OP = r'\s*(\[[^\]]*\])*\s*(?:\.\w+|->\w+)*\s*(=[^=]|\+\+|--|[-+|&^*/%]=|<<=|>>=)'


def matching_writers():
    w = {}
    func = re.compile(r'^\s*[\w\s\*:<>,&]*\b(FUN_[0-9a-f]{6}\w*|\w+::FUN_[0-9a-f]{6}\w*)\s*\(')
    for f in glob.glob(os.path.join(ROOT, 'matching', 'src', '**', '*.cpp'), recursive=True):
        cur = '?'
        for l in open(f, errors='replace'):
            m = func.match(l)
            if m and not l.rstrip().endswith(';'): cur = m.group(1)
            for g in re.finditer(r'\bg_([0-9a-f]{6})\w*', l):
                a = int(g.group(1), 16)
                if not GLOBAL_LO <= a < GLOBAL_HI: continue
                after = l[g.end():]; before = l[:g.start()]
                if re.match(WRITE_OP, after) or re.search(r'(\+\+|--)\s*$', before) or re.search(r'(memset|memcpy|strcpy|sprintf)\(\s*&?\s*$', before):
                    w.setdefault(a, set()).add(cur)
    return w


def native_text():
    pats = ('src/platform/*.cpp', 'src/platform/*.inc', 'src/platform/*.hpp', 'src/driving/*.cpp', 'src/driving/*.hpp',
            'src/runtime/*.cpp', 'src/enhancements/*.cpp', 'switch/source/*.cpp', 'ps5/source/*.cpp', 'linux/source/*.cpp',
            'windows/source/*.cpp', 'vita/source/*.cpp')
    out = []
    for p in pats:
        for f in glob.glob(os.path.join(ROOT, p)):
            if any(s in f for s in ('bulk_tr', '_tr.cpp', 'translations_absent')): continue
            out.append((os.path.relpath(f, ROOT).replace('\\', '/'), open(f, errors='replace').read()))
    return out


def block_address_alias_writes(text):
    """Conservative block-local immutable integer address aliases in native stores.

    A read through a pointer, a call result, mutable local, shadow or another
    function's local is not evidence of writing the referenced global. This
    extends the literal-address census; it is not whole-program alias analysis.
    """
    # Preserve offsets, but ignore comments/quoted diagnostic source examples.
    text = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                  lambda m: ''.join('\n' if x == '\n' else ' ' for x in m.group()), text)
    token = re.compile(
        r'(?P<decl>\b(?P<const>const[ \t]+)?(?P<type>(?:std::)?[A-Za-z_]\w*(?:[ \t]+(?:long|short|int|char))*)'
        r'(?:(?P<ptr>[ \t]*[*&])[ \t]*|[ \t]+)(?P<name>[A-Za-z_]\w*)[ \t]*(?P<init>=|;))'
        r'|(?P<write>\b(?:put8|put16|put32|puti|putf|p8|p16|p32|pf|put)\s*\()'
        r'|(?P<open>\{)|(?P<close>\})')
    scopes = [({}, True)]
    found = set()

    def lookup(name):
        for values, barrier in reversed(scopes):
            if name in values:
                return values[name]
            if barrier:
                break
        return set()

    def address_expr(expr):
        parts = re.findall(r'0x[0-9a-fA-F]+[uUlL]*|\d+[uUlL]*|[A-Za-z_]\w*|<<|>>|[()+*/%|&^~-]', expr)
        if ''.join(parts) != re.sub(r'\s+', '', expr):
            return set()
        # Track one address plus a scalar offset, never arbitrary taint.
        # e.g. base*0 or base^base does not write the original global.
        precedence = {'|': 1, '^': 2, '&': 3, '<<': 4, '>>': 4,
                      '+': 5, '-': 5, '*': 6, '/': 6, '%': 6}
        pos = 0

        def parse(minimum=1):
            nonlocal pos
            if pos == len(parts):
                return None
            part = parts[pos]
            pos += 1
            if part == '(':
                left = parse()
                if left is None or pos == len(parts) or parts[pos] != ')':
                    return None
                pos += 1
            elif re.fullmatch(r'0x[0-9a-fA-F]+[uUlL]*', part):
                value = int(part.rstrip('uUlL'), 16)
                left = {value} if GLOBAL_LO <= value < GLOBAL_HI else set()
            elif re.fullmatch(r'\d+[uUlL]*', part):
                left = set()
            elif re.fullmatch(r'[A-Za-z_]\w*', part):
                left = lookup(part)
            else:  # calls, casts, dereferences and unary forms are not proof
                return None
            while pos < len(parts) and precedence.get(parts[pos], 0) >= minimum:
                op = parts[pos]
                pos += 1
                right = parse(precedence[op] + 1)
                if right is None:
                    return None
                if op == '+' and not (left and right):
                    left = left or right
                elif op == '-' and not right:
                    pass
                elif left or right:
                    return None  # non-linear, cancelled or multiple addresses
            return left

        result = parse()
        return result if result is not None and pos == len(parts) else set()

    def function_body(at):
        # Only a nearby header can introduce this block. Bound the scan so
        # large generated dispatchers do not turn the census quadratic.
        prefix = re.sub(r'\b(?:const|noexcept|override|final)\s*$', '', text[max(0, at - 4096):at]).rstrip()
        if not prefix.endswith(')'):
            return False
        depth = 1
        j = len(prefix) - 2
        while j >= 0 and depth:
            depth += (prefix[j] == ')') - (prefix[j] == '(')
            j -= 1
        head = prefix[:j + 1].rstrip()
        word = re.search(r'(\w+)$', head)
        return not word or word.group() not in ('if', 'for', 'while', 'switch', 'catch')

    pos = 0
    while True:
        m = token.search(text, pos)
        if not m:
            break
        pos = m.end()
        if m.group('open'):
            scopes.append(({}, function_body(m.start())))
        elif m.group('close'):
            if len(scopes) > 1:
                scopes.pop()
        elif m.group('decl'):
            name = m.group('name')
            if m.group('init') == ';':
                scopes[-1][0][name] = set()
                continue
            # Find this declaration's semicolon, including complex initializers.
            # Such initializers are rejected by address_expr, but still shadow.
            depth, end = 0, pos
            while end < len(text):
                c = text[end]
                if c in '([{': depth += 1
                elif c in ')]}':
                    if not depth: break
                    depth -= 1
                if c == ';' and not depth: break
                end += 1
            expr = text[pos:end]
            integer = re.fullmatch(r'(?:std::)?(?:u?int(?:8|16|32|64)_t|u32|i32|uintptr_t|unsigned(?: int| long)?|int|long|auto)', m.group('type'))
            value = address_expr(expr) if m.group('const') and not m.group('ptr') and integer and len(scopes) > 1 else set()
            scopes[-1][0][name] = value
            if end < len(text) and text[end] == ';': pos = end + 1
        else:
            depth, end = 0, pos
            while end < len(text):
                c = text[end]
                if c == '(':
                    depth += 1
                elif c == ')':
                    if not depth: break
                    depth -= 1
                elif c == ',' and not depth: break
                end += 1
            found.update(address_expr(text[pos:end]))
    return found


def main():
    mw = matching_writers()
    files = native_text()
    reads, writes, mapped = {}, set(), []
    rd = re.compile(r'\.\s*(?:u8|i8|u16|i16|u32|i32|f32|at|bytes)\s*\(\s*0x([0-9a-fA-F]{6})u?\b')
    wr = re.compile(r'\.\s*(?:put8|put16|put32|puti|putf|p8|p16|p32|pf)\s*\(\s*0x([0-9a-fA-F]{6})u?\b|\b(?:p8|p16|p32|pf|put)\s*\(\s*0x([0-9a-fA-F]{6})u?\b')
    mp = re.compile(r'\bmap(?:_word)?\s*\(\s*(?:\w+\s*,\s*)?0x([0-9a-fA-F]{6})u?\s*,([^;]*?)\)\s*;')
    field = re.compile(r'\b\w+_([0-9a-f]{6})(?:_\w+)?\b')
    for path, t in files:
        writes.update(block_address_alias_writes(t))
        for m in rd.finditer(t):
            a = int(m.group(1), 16)
            if GLOBAL_LO <= a < GLOBAL_HI: reads.setdefault(a, path + ':' + str(t.count('\n', 0, m.start()) + 1))
        for m in wr.finditer(t):
            a = int(m.group(1) or m.group(2), 16); writes.add(a)
        for m in mp.finditer(t):
            a = int(m.group(1), 16); rest = m.group(2)
            sz = re.findall(r',\s*(0x[0-9a-fA-F]+|\d+)u?\s*$', rest.strip())
            mapped.append((a, int(sz[0], 0) if sz else 0x4000))   # a .size() / sizeof span: up to 16 KiB
        for m in field.finditer(t):
            a = int(m.group(1), 16)
            if not GLOBAL_LO <= a < GLOBAL_HI: continue
            after = t[m.end():m.end() + 40]; before = t[max(0, m.start() - 40):m.start()]
            if re.match(WRITE_OP, after) or re.search(r'(\+\+|--|&)\s*[\w.>\-\[\]]*$', before) \
               or re.match(r'\s*\.\s*(fill|assign|data|begin|swap|at|resize)\b', after) or re.search(r'memcpy\(\s*[\w.>\-\[\]]*$', before):
                writes.add(a)
            else:
                reads.setdefault(a, path + ':' + str(t.count('\n', 0, m.start()) + 1))
    allow = {}
    if os.path.exists(ALLOW):
        for l in open(ALLOW, errors='replace'):
            l = l.split('#', 1)
            k = l[0].strip()
            if k: allow[int(k, 16)] = l[1].strip() if len(l) > 1 else ''
    def covered(a): return a in writes or any(b <= a < b + s for b, s in mapped)
    bad = []
    for a in sorted(reads):
        if covered(a) or a in allow: continue
        if a not in mw and '--all' not in sys.argv: continue
        bad.append(a)
    for a in bad:
        who = ', '.join(sorted(mw.get(a, set()))[:4]) or '(no matching writer)'
        print('%06X read at %s; matching writers: %s' % (a, reads[a], who))
    print('%d globals read natively, %d written by the matching source and never fed natively (outside the allow list)' % (len(reads), len(bad)))
    return 1 if ('--check' in sys.argv and bad) else 0


if __name__ == '__main__':
    sys.exit(main())
