"""Conservative lexical owners for diagnostics, independent of neighbouring functions.

This labels common C++ function, class and lambda bodies; it is not an AST or
whole-program reachability analysis. Unrecognized/global bodies stay unknown.
Offsets and line numbers are preserved while comments/literals/directives hide.
"""
import bisect
import re


def masked_cpp(text):
    out = list(text)
    def hide(a, b):
        for n in range(a, b):
            if out[n] != '\n':
                out[n] = ' '
    i = 0
    while i < len(text):
        if text.startswith('//', i):
            end = text.find('\n', i)
            end = len(text) if end < 0 else end
        elif text.startswith('/*', i):
            end = text.find('*/', i + 2)
            end = len(text) if end < 0 else end + 2
        elif text.startswith('R"', i):
            opening = text.find('(', i + 2, i + 19)
            if opening < 0:
                i += 1
                continue
            terminal = ')' + text[i + 2:opening] + '"'
            end = text.find(terminal, opening + 1)
            end = len(text) if end < 0 else end + len(terminal)
        elif text[i] in ('"', "'"):
            quote, end = text[i], i + 1
            while end < len(text):
                if text[end] == '\\':
                    end += 2
                elif text[end] == quote:
                    end += 1
                    break
                else:
                    end += 1
        elif text[i] == '#' and not text[text.rfind('\n', 0, i) + 1:i].strip():
            end = text.find('\n', i)
            while end > 0 and text[end - 1] == '\\':
                end = text.find('\n', end + 1)
            end = len(text) if end < 0 else end
        else:
            i += 1
            continue
        hide(i, min(end, len(text)))
        i = end
    return ''.join(out)


def _body_owner(header):
    header = header.strip()
    ns = re.match(r'^(?:inline\s+)?namespace(?:\s+([A-Za-z_]\w*(?:::[A-Za-z_]\w*)*))?\s*$', header)
    if ns:
        return 'namespace', ns[1] or '<anonymous>'
    cl = re.match(r'^(?:template\s*<[^{}]*>\s*)?(?:class|struct)\s+([A-Za-z_]\w*)\b', header)
    if cl:
        return 'class', cl[1]
    # Ignore attributes; identify a lambda from its capture preceding arguments.
    lm = re.search(r'(?<!\[)\[(?!\[)[^\[\]]*\]\s*(?:<[^{};]*>)?\s*(?:\([^{}]*\))?\s*(?:(?:mutable|noexcept|constexpr|consteval)\s*)*(?:->\s*[\w:<>, &*]+)?$', header)
    if lm:
        name = re.search(r'\b([A-Za-z_]\w*)\s*=\s*$', header[:lm.start()])
        return 'function', '<lambda' + (':' + name[1] if name else '') + '>'
    # Constructor initializer lists belong to the constructor, not its last member.
    colon = re.search(r'(?<!:):(?!:)', header)
    if colon and ')' in header[:colon.start()]:
        header = header[:colon.start()]
    pairs, opens = [], []
    for i, ch in enumerate(header):
        if ch == '(':
            opens.append(i)
        elif ch == ')' and opens:
            pairs.append((opens.pop(), i))
    for opening, closing in reversed(pairs):
        suffix = header[closing + 1:].strip()
        if suffix and not re.fullmatch(r'(?:(?:const|volatile|override|final|noexcept)\b\s*|&&?\s*)+', suffix):
            continue
        op = re.search(r'operator\s*(?:\(\s*\)|\[\s*\]|[+*/%=!<>|&^-]+|[A-Za-z_][\w:]*)\s*$', header[:opening])
        if op:
            return 'function', re.sub(r'\s+', '', op[0])
        name = re.search(r'([A-Za-z_~][\w:~]*)\s*$', header[:opening])
        if not name:
            return None
        if name[1] in ('if', 'for', 'while', 'switch', 'catch', 'sizeof', 'alignof', 'decltype', 'noexcept', 'static_assert'):
            return None
        return 'function', name[1]
    return None


class Owners:
    def __init__(self, text):
        self.positions = [0]
        self.names = ['?']
        code, stack, start = masked_cpp(text), [], 0
        for event in re.finditer(r'[{};]', code):
            at, ch = event.start(), event[0]
            if ch == '{':
                stack.append(_body_owner(code[start:at]))
            elif ch == '}':
                if stack:
                    stack.pop()
            start = at + 1
            if ch != ';':
                owners = [x[1] for x in stack if x and x[0] in ('namespace', 'class', 'function')]
                active = any(x and x[0] == 'function' for x in stack)
                self.positions.append(at + 1)
                self.names.append('::'.join(owners) if active else '?')

    def at(self, offset):
        return self.names[bisect.bisect_right(self.positions, offset) - 1]
