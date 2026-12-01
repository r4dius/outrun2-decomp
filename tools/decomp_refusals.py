#!/usr/bin/env python3
"""Refusal points of the native port: a condition followed by a stop (throw / fault / fail /
missing_value / latch) where the PC goes on. Each one is an assumption about the original ("only
events 9..12 reach 470560", "the quest table ends here", "7D33BC always points into the table").
Three of them broke races on 2026-10-17 (Heart Attack -> Time Attack, Time Attack STAGE).

The baseline (tools/decomp_refusals_baseline.txt) lists the reviewed points by
file | function | message-or-code. --check fails when a point is not in it: write the original's
behaviour instead, or add the line with the EXE evidence that the PC never goes there.

The text baseline keeps its legacy keys. Exact file/lexical-owner/full-code anchors
in decomp_refusals_legacy_scopes.json repair only historical neighbour-name drift.
They cannot approve new conditions, moves to other owners, or extra duplicates.

usage: decomp_refusals.py [--check] [--write-baseline] [--csv out.csv] [--kind context|bound|...]
"""
import argparse, collections, csv, glob, hashlib, json, os, re, sys
from cpp_refusal_scopes import Owners

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASELINE = os.path.join(ROOT, 'tools', 'decomp_refusals_baseline.txt')
IDENTITY_MIGRATIONS = os.path.join(ROOT, 'tools', 'decomp_refusals_legacy_scopes.json')
SKIP = ('bulk_tr', 'bulk_native', 'race_translated_x87', '_tr.cpp')
STOP = re.compile(r'(throw\s+[\w:]*\s*\(|throw\s+[\w:]+\{|missing_value\s*\(|\bfault\s*\(|->fault\s*=|\.fault\s*=|\bfail\s*\(|latch\s*\()')
COND = re.compile(r'\bif\s*\(')
FUNC = re.compile(r'^(?:[\w:<>,\s\*&]+?\s)?([\w:~]+)\s*\([^;]*\)\s*(?:const\s*)?(?:override\s*)?\{\s*$')


def kind_of(msg, code):
    low = (msg + ' ' + code).lower()
    if re.search(r'not ported|unported|no native|not reached|no port', low): return 'unported'
    if re.search(r'unmapped|not mapped', low): return 'unmapped'
    if re.search(r'another car|other car|not the |is not|outside events|outside the car|only |not a |caller|variant|mode \d', low): return 'context'
    if re.search(r'outside|past|larger|beyond|too |size|out_of_range|bound|overflow|count', low): return 'bound'
    return 'other'


def census(root=ROOT):
    files = sorted(f for f in glob.glob(os.path.join(root, 'src/platform/*.cpp')) + glob.glob(os.path.join(root, 'src/platform/*.inc'))
                   + glob.glob(os.path.join(root, 'src/driving/*.cpp')) if not any(s in f for s in SKIP))
    rows = []
    for f in files:
        rel = os.path.relpath(f, root).replace('\\', '/')
        with open(f, errors='replace') as stream:
            text = stream.read()
        owners, offset, cur = Owners(text), 0, '?'
        for i, l in enumerate(text.split('\n')):
            line_start, offset = offset, offset + len(l) + 1
            if not l.startswith((' ', '\t')):
                m = FUNC.match(l.strip())
                if m and not l.strip().startswith(('if', 'for', 'while', 'switch', 'return', 'else')): cur = m.group(1)
            if not (STOP.search(l) and COND.search(l)): continue
            msg = ' '.join(re.findall(r'"([^"]*)"', l))
            code = re.sub(r'\s+', ' ', l.strip())
            key = '%s | %s | %s' % (rel, cur, (msg or code)[:160])
            owner = owners.at(line_start + COND.search(l).start())
            rows.append({'kind': kind_of(msg, l), 'file': rel, 'line': i + 1, 'function': owner, 'legacy_function': cur, 'key': key, 'code': code[:200], 'full_code': code})
    return rows



def identity_migrations(path=IDENTITY_MIGRATIONS, baseline=BASELINE):
    """Only exact, multiplicity-bounded identities of already-reviewed guards."""
    if not os.path.exists(path):
        return []
    with open(path) as stream:
        data = json.load(stream)
    with open(baseline, 'rb') as stream:
        digest = hashlib.file_digest(stream, 'sha256').hexdigest()
    if data.get('schema') != 1 or data.get('baseline_sha256') != digest or not isinstance(data.get('guards'), list):
        raise ValueError('refusal identity migration does not bind the current legacy baseline')
    for row in data['guards']:
        if any(not isinstance(row.get(k), str) or not row[k] for k in ('file', 'scope', 'code', 'legacy_review_key')) or row['scope'] == '?' or row['legacy_review_key'].split(' | ', 1)[0] != row['file'] or not STOP.search(row['code']) or not COND.search(row['code']):
            raise ValueError('invalid reviewed refusal identity')
    return data['guards']


def unreviewed(rows, known, migrations=()):
    available = collections.Counter((m['file'], m['scope'], m['code']) for m in migrations if m['legacy_review_key'] in known)
    superseded = {m['legacy_review_key'] for m in migrations}
    new, migrated = [], []
    for row in rows:
        if row['key'] in known and row['key'] not in superseded:
            continue
        identity = row['file'], row['function'], row['full_code']
        if available[identity]:
            available[identity] -= 1
            migrated.append(row)
        else:
            new.append(row)
    return new, migrated


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--write-baseline', action='store_true')
    ap.add_argument('--csv')
    ap.add_argument('--kind')
    a = ap.parse_args()
    rows = census()
    by = {}
    for r in rows: by[r['kind']] = by.get(r['kind'], 0) + 1
    print('refusal points: %d (%s)' % (len(rows), ' '.join('%s=%d' % kv for kv in sorted(by.items()))))
    if a.csv:
        with open(a.csv, 'w', newline='') as o:
            w = csv.DictWriter(o, fieldnames=['kind', 'file', 'line', 'function', 'legacy_function', 'key', 'code', 'full_code']); w.writeheader()
            for r in rows:
                if not a.kind or r['kind'] == a.kind: w.writerow(r)
    if a.write_baseline:
        with open(BASELINE, 'w', newline='\n') as o:
            o.write('# Reviewed refusal points (tools/decomp_refusals.py): file | function | message-or-code\n')
            o.write('# A new line needs the EXE evidence that the PC never reaches the refused state.\n')
            for k in sorted({r['key'] for r in rows}): o.write(k + '\n')
        print('baseline written:', BASELINE); return 0
    known = set()
    if os.path.exists(BASELINE):
        for l in open(BASELINE, errors='replace'):
            l = l.rstrip('\n')
            if l and not l.startswith('#'): known.add(l.split(' :: ')[0])
    try:
        migrations = identity_migrations()
    except (OSError, ValueError, TypeError) as error:
        print('refusal identity evidence invalid: ' + str(error), file=sys.stderr)
        return 2
    new, migrated = unreviewed(rows, known, migrations)
    print('%d unchanged reviewed guards have corrected lexical identities' % len(migrated))
    for r in new: print('NEW %s:%d [%s] %s' % (r['file'], r['line'], r['kind'], r['code'][:160]))
    print('%d not in the baseline' % len(new))
    return 1 if (a.check and new) else 0


if __name__ == '__main__':
    sys.exit(main())
