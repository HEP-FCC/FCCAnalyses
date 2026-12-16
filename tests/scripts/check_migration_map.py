#!/usr/bin/env python3
'''
Check the analyzer migration map against the source tree.

1. Every new symbol and new header named in the map exists in analyzers/.
2. The Markdown guide is up to date with the map.
3. If the pre-reorganisation commit is available (not in shallow clones),
   every symbol declared in its analyzer headers is either unchanged or listed
   in the map.

Usage: check_migration_map.py [--map MAP] [--old-ref REF]
'''

import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

import yaml

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / 'doc/analyzer-reorganisation'))
from symbols import module_symbols  # noqa: E402

OLD_DIRS = ('analyzers/dataframe/FCCAnalyses', 'addons')
# opened through a FastJet macro which the symbol parser does not expand
MACRO_NAMESPACED = {'fastjet::contrib::ValenciaPlugin'}


def new_tree_symbols():
    root = REPO / 'analyzers'
    headers = [str(p.relative_to(root)) for p in root.rglob('*.h')
               if p.name != 'LinkDef.h']
    return module_symbols(root, headers)


def old_tree_symbols(ref: str):
    '''Symbols of the analyzer headers at a git ref, or None if unavailable.'''
    try:
        subprocess.run(['git', 'rev-parse', '--verify', '-q', ref + '^{commit}'],
                       cwd=REPO, check=True, capture_output=True)
    except (subprocess.CalledProcessError, FileNotFoundError):
        return None
    files = subprocess.run(['git', 'ls-tree', '-r', '--name-only', ref, *OLD_DIRS],
                           cwd=REPO, check=True, capture_output=True,
                           text=True).stdout.split()
    files = [f for f in files if f.endswith('.h') and not f.endswith('LinkDef.h')]
    with tempfile.TemporaryDirectory() as tmp:
        for f in files:
            dest = Path(tmp) / f
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(subprocess.run(['git', 'show', f'{ref}:{f}'], cwd=REPO,
                                            check=True, capture_output=True).stdout)
        return module_symbols(Path(tmp), files)


def main():
    parser = argparse.ArgumentParser(description=__doc__.strip().split('\n')[0])
    parser.add_argument('--map', type=Path,
                        default=REPO / 'doc/analyzer-reorganisation/analyzer-reorganisation.yaml')
    parser.add_argument('--old-ref',
                        help="git ref before the reorganisation (default: the map's old_version)")
    args = parser.parse_args()

    with open(args.map) as f:
        doc = yaml.safe_load(f)
    if args.old_ref is None:
        args.old_ref = doc['old_version']
    new = new_tree_symbols()
    errors = []

    for e in doc['symbols']:
        if e['status'] == 'removed':
            if e['new_symbol'] is not None:
                errors.append(f'{e["old_symbol"]}: removed but has a new symbol')
            continue
        if e['new_symbol'] not in new and e['new_symbol'] not in MACRO_NAMESPACED:
            errors.append(f'{e["old_symbol"]}: new symbol {e["new_symbol"]} not found')
        if not (REPO / 'analyzers' / e['new_header']).is_file():
            errors.append(f'{e["old_symbol"]}: new header {e["new_header"]} not found')
    for old_h, new_hs in doc['headers'].items():
        for h in new_hs:
            if not (REPO / 'analyzers' / h).is_file():
                errors.append(f'header map {old_h}: {h} not found')

    md = args.map.with_suffix('.md')
    generated = subprocess.run([sys.executable, str(REPO / 'doc/analyzer-reorganisation/generate_md.py'),
                                str(args.map)], check=True, capture_output=True,
                               text=True).stdout
    if not md.is_file() or md.read_text() != generated:
        errors.append(f'{md.name} is out of date: regenerate it with '
                      'doc/analyzer-reorganisation/generate_md.py')

    old = old_tree_symbols(args.old_ref)
    if old is None:
        print(f'note: {args.old_ref} not available, completeness not checked')
    else:
        listed = {e['old_symbol'] for e in doc['symbols']}
        for sym in sorted(old):
            if sym not in listed and sym not in new:
                errors.append(f'{sym}: declared at {args.old_ref} but neither '
                              'unchanged nor in the map')
        print(f'{len(old)} symbols at {args.old_ref}, {len(listed)} in the map')

    for err in errors:
        print('error:', err)
    if errors:
        sys.exit(1)
    print('migration map OK')


if __name__ == '__main__':
    main()
