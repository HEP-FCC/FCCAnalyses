#!/usr/bin/env python3
'''
Compare two FCCAnalyses output ROOT files, or two directories of them (files
are matched by name), and report every difference.

Compared are:
  * TTrees: number of entries, branch names, column types and, for every
    numeric column (scalars, vectors and vectors of vectors of numbers), a
    fingerprint: element count, sum and position weighted sum.
    Columns of other types are compared by type and total uncompressed size.
  * Histograms: number of bins, entries and all bin contents.
  * TParameter-like objects: their values.

Intended for checking that a refactoring does not change analysis results.
Exits with a non-zero status if any difference is found.
'''

import argparse
import math
import os
import sys

import ROOT

ROOT.gROOT.SetBatch(True)

NUMERIC_TYPES = {
    'bool', 'Bool_t', 'char', 'Char_t', 'unsigned char', 'UChar_t',
    'short', 'Short_t', 'unsigned short', 'UShort_t',
    'int', 'Int_t', 'unsigned int', 'UInt_t',
    'long', 'Long_t', 'unsigned long', 'ULong_t',
    'long long', 'Long64_t', 'unsigned long long', 'ULong64_t',
    'float', 'Float_t', 'double', 'Double_t',
}

VECTOR_PREFIXES = ('ROOT::VecOps::RVec<', 'ROOT::RVec<', 'vector<',
                   'std::vector<')


def normalise_type(type_name: str, renames: dict[str, str]) -> str:
    '''
    Strip spaces and apply the user supplied type renames.
    '''
    result = type_name.replace(' ', '')
    for old, new in renames.items():
        result = result.replace(old.replace(' ', ''), new.replace(' ', ''))
    return result


def vector_depth(type_name: str) -> tuple[int, str]:
    '''
    Return how many vector levels wrap the type and the innermost type.
    '''
    depth = 0
    inner = type_name.strip()
    while True:
        for prefix in VECTOR_PREFIXES:
            if inner.startswith(prefix) and inner.endswith('>'):
                inner = inner[len(prefix):-1].strip()
                # Drop the allocator argument, if any
                if ',' in inner and inner.count('<') == 0:
                    inner = inner.split(',')[0].strip()
                depth += 1
                break
        else:
            return depth, inner


FINGERPRINT_HELPERS = '''
namespace compare_outputs {
template <typename T> double fp_count(const T &) { return 1.; }
template <typename T> double fp_sum(const T &x) { return double(x); }
template <typename T> double fp_wsum(const T &x) { return double(x); }

template <typename T> double fp_count(const ROOT::VecOps::RVec<T> &v) {
  return double(v.size());
}
template <typename T> double fp_sum(const ROOT::VecOps::RVec<T> &v) {
  double result = 0.;
  for (std::size_t i = 0; i < v.size(); ++i) { result += double(v[i]); }
  return result;
}
template <typename T> double fp_wsum(const ROOT::VecOps::RVec<T> &v) {
  double result = 0.;
  for (std::size_t i = 0; i < v.size(); ++i) {
    result += double(v[i]) * double(i + 1);
  }
  return result;
}

template <typename T>
double fp_count(const ROOT::VecOps::RVec<ROOT::VecOps::RVec<T>> &vv) {
  double result = 0.;
  for (const auto &v : vv) { result += double(v.size()); }
  return result;
}
template <typename T>
double fp_sum(const ROOT::VecOps::RVec<ROOT::VecOps::RVec<T>> &vv) {
  double result = 0.;
  for (const auto &v : vv) { result += fp_sum(v); }
  return result;
}
template <typename T>
double fp_wsum(const ROOT::VecOps::RVec<ROOT::VecOps::RVec<T>> &vv) {
  double result = 0.;
  for (std::size_t i = 0; i < vv.size(); ++i) {
    result += fp_wsum(vv[i]) * double(i + 1);
  }
  return result;
}
} // namespace compare_outputs
'''


def fingerprint_expressions(column: str) -> list[str]:
    '''
    C++ expressions returning the element count, the sum and the position
    weighted sum of a numeric column (scalar, vector or vector of vectors).
    '''
    return [f'compare_outputs::fp_{kind}({column})'
            for kind in ('count', 'sum', 'wsum')]


def tree_summary(tree, renames: dict[str, str]) -> dict:
    '''
    Collect the comparable information about a TTree.
    '''
    summary = {'entries': int(tree.GetEntries()), 'columns': {}}

    branch_sizes = {}
    for branch in tree.GetListOfBranches():
        branch_sizes[branch.GetName()] = int(branch.GetTotBytes('*'))

    dframe = ROOT.RDataFrame(tree)
    results = {}
    for column in dframe.GetColumnNames():
        column = str(column)
        # Skip sub-branches of split objects, top level branches suffice
        if '.' in column:
            continue
        col_type = str(dframe.GetColumnType(column))
        depth, inner = vector_depth(col_type)
        info = {'type': normalise_type(col_type, renames)}
        if inner in NUMERIC_TYPES and depth <= 2:
            fp_name = f'compare_outputs_fp{len(results)}_'
            results[column] = [
                dframe.Define(f'{fp_name}{i}', expr).Sum(f'{fp_name}{i}')
                for i, expr in enumerate(fingerprint_expressions(column))]
        else:
            info['bytes'] = branch_sizes.get(column)
        summary['columns'][column] = info

    for column, sums in results.items():
        summary['columns'][column]['fingerprint'] = tuple(
            float(s.GetValue()) for s in sums)
    return summary


def hist_summary(hist) -> dict:
    '''
    Collect the comparable information about a histogram.
    '''
    nbins = hist.GetNcells()
    return {'class': hist.ClassName(),
            'entries': float(hist.GetEntries()),
            'contents': tuple(float(hist.GetBinContent(i))
                              for i in range(nbins))}


def file_summary(path: str, renames: dict[str, str]) -> dict:
    '''
    Walk a ROOT file and summarise every comparable object in it.
    '''
    summary = {}
    infile = ROOT.TFile.Open(path, 'READ')
    if not infile or infile.IsZombie():
        raise RuntimeError(f'Cannot open "{path}"!')

    def walk(directory, prefix):
        seen = set()
        for key in directory.GetListOfKeys():
            name = key.GetName()
            if name in seen:  # Only the highest cycle
                continue
            seen.add(name)
            obj = key.ReadObj()
            full_name = prefix + name
            if obj.InheritsFrom('TDirectory'):
                walk(obj, full_name + '/')
            elif obj.InheritsFrom('TTree'):
                summary[full_name] = tree_summary(obj, renames)
            elif obj.InheritsFrom('TH1'):
                summary[full_name] = hist_summary(obj)
            elif hasattr(obj, 'GetVal'):
                summary[full_name] = {'class': obj.ClassName(),
                                      'value': str(obj.GetVal())}
            else:
                summary[full_name] = {'class': obj.ClassName()}

    walk(infile, '')
    infile.Close()
    return summary


def close(a: float, b: float, rtol: float) -> bool:
    '''
    Float comparison treating two NaNs as equal.
    '''
    if math.isnan(a) and math.isnan(b):
        return True
    if rtol == 0.:
        return a == b
    return math.isclose(a, b, rel_tol=rtol, abs_tol=rtol)


def compare_summaries(ref: dict, new: dict, rtol: float,
                      ignore: set[str]) -> list[str]:
    '''
    Return a list of human readable differences.
    '''
    diffs = []
    for name in sorted(set(ref) | set(new)):
        if name in ignore:
            continue
        if name not in new:
            diffs.append(f'{name}: missing in new file')
            continue
        if name not in ref:
            diffs.append(f'{name}: only in new file')
            continue
        obj_ref, obj_new = ref[name], new[name]
        if 'columns' in obj_ref:
            if obj_ref['entries'] != obj_new['entries']:
                diffs.append(f'{name}: entries {obj_ref["entries"]} != '
                             f'{obj_new["entries"]}')
            cols_ref, cols_new = obj_ref['columns'], obj_new['columns']
            for col in sorted(set(cols_ref) | set(cols_new)):
                if col in ignore or f'{name}:{col}' in ignore:
                    continue
                if col not in cols_new:
                    diffs.append(f'{name}:{col}: missing in new file')
                    continue
                if col not in cols_ref:
                    diffs.append(f'{name}:{col}: only in new file')
                    continue
                c_ref, c_new = cols_ref[col], cols_new[col]
                if c_ref['type'] != c_new['type']:
                    diffs.append(f'{name}:{col}: type {c_ref["type"]} != '
                                 f'{c_new["type"]}')
                if 'fingerprint' in c_ref and 'fingerprint' in c_new:
                    if not all(close(a, b, rtol) for a, b in
                               zip(c_ref['fingerprint'],
                                   c_new['fingerprint'])):
                        diffs.append(f'{name}:{col}: values differ '
                                     f'{c_ref["fingerprint"]} != '
                                     f'{c_new["fingerprint"]}')
                elif c_ref.get('bytes') != c_new.get('bytes'):
                    diffs.append(f'{name}:{col}: size {c_ref.get("bytes")} '
                                 f'!= {c_new.get("bytes")} bytes')
        elif 'contents' in obj_ref:
            if obj_ref.get('contents') is None or \
               'contents' not in obj_new or \
               len(obj_ref['contents']) != len(obj_new['contents']):
                diffs.append(f'{name}: binning differs')
            elif not close(obj_ref['entries'], obj_new['entries'], rtol) or \
                    not all(close(a, b, rtol) for a, b in
                            zip(obj_ref['contents'], obj_new['contents'])):
                diffs.append(f'{name}: bin contents differ')
        elif obj_ref != obj_new:
            diffs.append(f'{name}: {obj_ref} != {obj_new}')
    return diffs


def pairs(ref: str, new: str) -> list[tuple[str, str, str]]:
    '''
    Match files to compare.
    '''
    if os.path.isfile(ref) and os.path.isfile(new):
        return [(os.path.basename(ref), ref, new)]
    if os.path.isdir(ref) and os.path.isdir(new):
        names = sorted(n for n in set(os.listdir(ref)) | set(os.listdir(new))
                       if n.endswith('.root'))
        return [(n, os.path.join(ref, n), os.path.join(new, n))
                for n in names]
    raise RuntimeError('Both arguments need to be files or directories!')


def main() -> int:
    '''
    Entry point.
    '''
    ROOT.gInterpreter.Declare(FINGERPRINT_HELPERS)
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('reference', help='reference file or directory')
    parser.add_argument('new', help='file or directory to check')
    parser.add_argument('--rtol', type=float, default=0.,
                        help='relative tolerance for values (default: exact)')
    parser.add_argument('--rename', action='append', default=[],
                        metavar='OLD=NEW',
                        help='treat type name OLD in the reference as NEW')
    parser.add_argument('--ignore', action='append', default=[],
                        metavar='NAME',
                        help='object or column (TREE:COLUMN) to skip')
    args = parser.parse_args()

    renames = dict(r.split('=', 1) for r in args.rename)

    n_diff = 0
    for name, ref_path, new_path in pairs(args.reference, args.new):
        if not os.path.exists(ref_path):
            print(f'{name}: only in new directory')
            n_diff += 1
            continue
        if not os.path.exists(new_path):
            print(f'{name}: missing in new directory')
            n_diff += 1
            continue
        diffs = compare_summaries(file_summary(ref_path, renames),
                                  file_summary(new_path, {}),
                                  args.rtol, set(args.ignore))
        if diffs:
            print(f'{name}: {len(diffs)} difference(s)')
            for diff in diffs:
                print(f'    {diff}')
            n_diff += len(diffs)
        else:
            print(f'{name}: identical')

    return 1 if n_diff else 0


if __name__ == '__main__':
    sys.exit(main())
