#!/usr/bin/env python3
'''
Rewrite analysis scripts and headers written for FCCAnalyses v0.14.0 for the
analyzer library reorganisation.

Rewrites qualified analyzer names, `#include`s, add-on Python imports and
`using namespace` lines according to the migration map, and reports symbols
which were removed or which need a manual check. Without --in-place the
changes are only shown as a diff.

Usage: migrate_analysis.py [--in-place] [--map MAP] PATH [PATH ...]
'''

import argparse
import difflib
import re
import sys
from pathlib import Path

import yaml

PY_EXTS = ('.py',)
CPP_EXTS = ('.h', '.hh', '.hpp', '.hxx', '.c', '.cc', '.cpp', '.cxx', '.C')

# Python packages of the former add-ons
PY_IMPORTS = {
    'addons.FastJet.jetClusteringHelper': 'analyzers.Jets.jetClusteringHelper',
    'addons.ONNXRuntime.jetFlavourHelper': 'analyzers.Jets.jetFlavourHelper',
    'addons.TMVAHelper.TMVAHelper': 'analyzers.ML.TMVAHelper',
}
# Libraries of the former add-ons, now part of libFCCAnalyses
OLD_LIBS = ('libFastJet', 'libONNXRuntime', 'libTMVAHelper', 'libWeaver')


def default_map() -> Path:
    '''Locate the migration map in a source checkout or an installation.'''
    base = Path(__file__).resolve().parent.parent
    for cand in (base / 'doc/analyzer-reorganisation/analyzer-reorganisation.yaml',
                 base / 'share/migration/analyzer-reorganisation.yaml'):
        if cand.is_file():
            return cand
    return base / 'doc/analyzer-reorganisation/analyzer-reorganisation.yaml'


class Migrator:
    '''Apply the migration map to the text of one file.'''

    def __init__(self, doc: dict):
        self.headers = doc['headers']
        self.renames = []   # (old relative name, new relative name)
        self.removed = []
        self.namespaces = {}  # old namespace -> set of new namespaces
        self.aliases = {}     # FCCAnalyses::Vec_* type aliases, now in Core
        self.globals = {}     # global classes of the former add-ons
        for e in doc['symbols']:
            old, new = e['old_symbol'], e['new_symbol']
            if e['status'] == 'removed':
                self.removed.append(_rel(old))
                continue
            if old == new:
                pass
            elif '::' in _rel(old):
                self.renames.append((_rel(old), _rel(new)))
            elif _rel(old).startswith('Vec_') or _rel(old) == 'rp':
                self.aliases[_rel(old)] = _rel(new)
            else:
                self.globals[old] = new
            if '::' in old:
                self.namespaces.setdefault(_rel(old.rsplit('::', 1)[0]),
                                           set()).add(_rel(new.rsplit('::', 1)[0]))
        # longest names first, so that e.g. ReconstructedParticle2MC wins over
        # ReconstructedParticle
        self.renames.sort(key=lambda r: -len(r[0]))
        self._sym_re = re.compile(
            r'(?<![\w:])(FCCAnalyses::)?(' +
            '|'.join(re.escape(o) for o, _ in self.renames) + r')\b')
        self._new = dict(self.renames)

    def migrate(self, text: str, is_cpp: bool):
        '''Return the rewritten text and a list of warnings.'''
        warnings = []

        # #include lines, also inside Python strings
        def inc(m):
            prefix, opening, header, closing = m.groups()
            new = self.headers.get(header,
                                   self.headers.get('FCCAnalyses/' + header))
            if new is None:
                return m.group(0)
            if not new:
                warnings.append(f'header "{header}" was removed')
                return m.group(0)
            line_start = m.string.rfind('\n', 0, m.start()) + 1
            indent = m.string[line_start:m.start()]
            if not indent.strip():
                sep = '\n' + indent
            else:
                # inside a one-line string literal: use a "\n" escape
                sep = '\\n'
            quote_open = '\\"' if opening.startswith('\\') else '"'
            quote_close = '\\"' if closing.startswith('\\') else '"'
            return sep.join(f'{prefix}{quote_open}{h}{quote_close}' for h in new)
        text = re.sub(r'(#include\s*)(\\?["<])([\w/.]+)(\\?[">])', inc, text)

        # using namespace lines
        def using(m):
            ns = m.group(2)
            if ns.startswith('FCCAnalyses::'):
                ns = ns[len('FCCAnalyses::'):]
            new = self.namespaces.get(ns)
            if not new or ns == 'FCCAnalyses':
                return m.group(0)
            if len(new) > 1:
                warnings.append(f'"using namespace {m.group(2)}": its symbols '
                                f'are now in {", ".join(sorted(new))}')
                return m.group(0)
            return f'{m.group(1)}FCCAnalyses::{next(iter(new))}'
        text = re.sub(r'(using\s+namespace\s+)((?:FCCAnalyses::)?[\w:]+)(?=\s*;)',
                      using, text)

        # standalone scripts: declare the Core using-directive as the runners do
        if not is_cpp and 'using namespace FCCAnalyses::Core;' not in text:
            text = re.sub(
                r'^(\s*)(.*Declare\(\s*)(["\'])using namespace FCCAnalyses;\3(\s*\).*)$',
                r'\g<0>\n\1\2\3using namespace FCCAnalyses::Core;\3\4',
                text, flags=re.M)

        # qualified symbol names
        def sym(m):
            new = self._new[m.group(2)]
            if m.group(1):
                return 'FCCAnalyses::' + new
            if not is_cpp and new.startswith('Core::'):
                # the analysis runners declare "using namespace FCCAnalyses::Core;"
                new = new[len('Core::'):]
            return new
        text = self._sym_re.sub(sym, text)

        # type aliases: always when qualified, unqualified only in C++ (Python
        # strings rely on the Core using-directive); "rp" is too generic to
        # rewrite unqualified
        for old, new in self.aliases.items():
            text = re.sub(r'(?<![\w:])FCCAnalyses::' + old + r'\b',
                          'FCCAnalyses::' + new, text)
            if is_cpp and old != 'rp':
                text = re.sub(r'(?<![\w:./])' + old + r'\b', new, text)

        for old, new in self.globals.items():
            for m in re.finditer(r'(?<![\w:./])' + re.escape(old) + r'\b(?!\.h)', text):
                line = text.count('\n', 0, m.start()) + 1
                warnings.append(f'line {line}: {old} is now {new}')

        # Python helpers and libraries of the former add-ons
        for old, new in PY_IMPORTS.items():
            text = text.replace(old, new)
        for lib in OLD_LIBS:
            if re.search(r'["\']' + lib + r'["\']', text):
                warnings.append(f'{lib} is now part of libFCCAnalyses: remove '
                                'the gSystem.Load of it')

        for name in self.removed:
            for m in re.finditer(r'(?<![\w:])(?:FCCAnalyses::)?' + re.escape(name)
                                 + r'\b', text):
                line = text.count('\n', 0, m.start()) + 1
                warnings.append(f'line {line}: {name} was removed')
        return text, warnings


def _rel(symbol: str) -> str:
    '''Symbol name relative to the FCCAnalyses namespace.'''
    return symbol[len('FCCAnalyses::'):] if symbol.startswith('FCCAnalyses::') else symbol


def files(paths):
    for p in paths:
        p = Path(p)
        if p.is_dir():
            yield from (f for f in sorted(p.rglob('*'))
                        if f.suffix in PY_EXTS + CPP_EXTS and f.is_file())
        else:
            yield p


def main():
    parser = argparse.ArgumentParser(
        description=__doc__.strip().split('\n\n')[0].replace('\n', ' '))
    parser.add_argument('paths', nargs='+', metavar='PATH',
                        help='analysis files or directories')
    parser.add_argument('--map', type=Path, default=default_map(),
                        help='migration map (default: %(default)s)')
    parser.add_argument('-i', '--in-place', action='store_true',
                        help='rewrite the files instead of printing a diff')
    args = parser.parse_args()

    with open(args.map) as f:
        migrator = Migrator(yaml.safe_load(f))

    n_changed = n_warn = 0
    for path in files(args.paths):
        old = path.read_text()
        new, warnings = migrator.migrate(old, path.suffix in CPP_EXTS)
        for w in warnings:
            print(f'{path}: warning: {w}', file=sys.stderr)
        n_warn += len(warnings)
        if new == old:
            continue
        n_changed += 1
        if args.in_place:
            path.write_text(new)
        else:
            sys.stdout.writelines(difflib.unified_diff(
                old.splitlines(keepends=True), new.splitlines(keepends=True),
                str(path) if path.is_absolute() else f'a/{path}',
                str(path) if path.is_absolute() else f'b/{path}'))
    action = 'rewritten' if args.in_place else 'would be rewritten'
    print(f'{n_changed} file(s) {action}, {n_warn} warning(s)', file=sys.stderr)


if __name__ == '__main__':
    main()
