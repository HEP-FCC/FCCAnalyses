'''
Extract the public symbols declared in analyzer headers.

Lists functions, structs/classes and type aliases together with their fully
qualified namespace. Overloads collapse into one symbol. Anonymous namespaces,
class members and function bodies are skipped.
'''

import re
from pathlib import Path


def _strip(text: str) -> str:
    '''Remove comments, string/char literals and preprocessor lines.'''
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\])'", "''", text)
    # join continued preprocessor lines, then drop them
    text = re.sub(r'\\\n', ' ', text)
    return re.sub(r'^\s*#[^\n]*', '', text, flags=re.M)


def _statement_symbol(stmt: str):
    '''Return (kind, name) declared by a namespace-scope statement.'''
    stmt = ' '.join(stmt.split())
    if not stmt:
        return None
    stmt = re.sub(r'^template\s*<.*?>\s*(?=[A-Za-z])', '', stmt)
    m = re.match(r'using\s+(\w+)\s*=', stmt)
    if m:
        return 'alias', m.group(1)
    m = re.match(r'(?:typedef\s+.*\s)(\w+)\s*$', stmt)
    if m:
        return 'alias', m.group(1)
    m = re.match(r'(?:struct|class)\s+(?:\w+\s+)*?(\w+)\s*(?:final\s*)?(?::[^;]*)?$', stmt)
    if m and '(' not in stmt:
        return 'type', m.group(1)
    if stmt.startswith(('using ', 'namespace ', 'extern ', 'static_assert')):
        return None
    head = stmt.split('(')[0] if '(' in stmt else None
    if head is None:
        return None
    m = re.search(r'(~?\w+|operator\s*\S+)\s*$', head)
    if not m or '::' in head.split()[-1]:
        return None
    name = m.group(1)
    if name in ('if', 'for', 'while', 'return', 'sizeof', 'decltype'):
        return None
    if re.search(r'=\s*[^=]', head):
        return 'variable', re.findall(r'(\w+)\s*=', head)[0]
    return 'function', name


def symbols(path: Path) -> dict:
    '''Return {qualified_name: kind} for the symbols declared in a header.'''
    text = _strip(path.read_text(errors='ignore'))
    out = {}
    # stack entries: namespace name ('' for anonymous) or None for other scopes
    stack = []
    stmt = ''
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == '{':
            s = ' '.join(stmt.split())
            m = re.match(r'(?:inline\s+)?namespace\s*([\w:\s]*)$', s)
            if m:
                parts = [p.strip() for p in m.group(1).split('::')] if m.group(1).strip() else ['']
                stack.append(parts)
            else:
                ns_scope = all(e is not None for e in stack)
                if ns_scope:
                    sym = _statement_symbol(s)
                    if sym and sym[0] in ('type', 'function'):
                        _add(out, stack, sym)
                stack.append(None)
                # skip the whole non-namespace block
                depth = 1
                j = i + 1
                while j < n and depth:
                    if text[j] == '{':
                        depth += 1
                    elif text[j] == '}':
                        depth -= 1
                    j += 1
                stack.pop()
                i = j
                # swallow trailing ';' of struct/class definitions
                stmt = ''
                continue
            stmt = ''
        elif c == '}':
            if stack:
                stack.pop()
            stmt = ''
        elif c == ';':
            if all(e is not None for e in stack):
                sym = _statement_symbol(stmt)
                if sym and sym[0] != 'variable':
                    _add(out, stack, sym)
            stmt = ''
        else:
            stmt += c
        i += 1
    return out


def _add(out, stack, sym):
    parts = [p for e in stack for p in e]
    if '' in parts:  # anonymous namespace
        return
    out['::'.join(parts + [sym[1]])] = sym[0]


def module_symbols(root: Path, headers) -> dict:
    '''Return {qualified_name: (kind, header)} for the given headers.'''
    out = {}
    for h in headers:
        for name, kind in symbols(root / h).items():
            out.setdefault(name, (kind, h))
    return out
