#!/usr/bin/env python3
"""Fail a runtime validation on reported port faults, missing services or frame stalls.

This complements original-code comparisons: a comparator may supply a service
which the real runtime forgot to bind. No baseline hides previously known errors.
It does not certify unobserved gameplay or infer physics faults from frame times.
"""
import argparse
import json
import re
from pathlib import Path


def inspect(text, frame_budget=1000 / 120):
    findings = []
    for number, line in enumerate(text.splitlines(), 1):
        kind = None
        if '[original fault]' in line:
            kind = 'original_reference_error'
        elif '[audit snapshot error]' in line:
            kind = 'incomplete_audit_observation'
        elif '[port fault]' in line or re.search(r'\blatched: (?:unmapped PC address|PC [0-9A-Fa-f]+:)', line):
            kind = 'port_fault'
        elif '[service] hole:' in line:
            kind = 'missing_service'
        elif '[stall]' in line and ('not ported:' in line or 'fault' in line or 'no progress' in line):
            kind = 'stalled_gameplay'
        elif '[error]' in line or re.search(r'Application exit code=[1-9]', line):
            kind = 'runtime_error'
        elif 'missing (first frame):' in line and re.search(r'\b[0-9a-f]{6}@[0-9]+x[1-9][0-9]*', line, re.I):
            kind = 'missing_service'
        elif re.search(r'(?:draw_faults|display_faults|texture_swaps_not_applied|unmapped|failed)=[1-9][0-9]*\b', line):
            kind = 'failed_runtime_work'
        match = re.search(r'other versions made ahead ([0-9.]+) ms', line)
        if match and float(match.group(1)) > frame_budget:
            kind = 'optional_texture_frame_stall'
        if kind:
            findings.append({'line': number, 'kind': kind, 'text': line.strip()})
    counts = {}
    for row in findings:
        counts[row['kind']] = counts.get(row['kind'], 0) + 1
    return {'clean': not findings, 'frame_budget_ms': frame_budget,
            'counts': counts, 'findings': findings}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--frame-budget-ms', type=float, default=1000 / 120)
    parser.add_argument('--out', type=Path)
    args = parser.parse_args()
    if args.frame_budget_ms <= 0:
        parser.error('frame budget must be positive')
    report = inspect(args.log.read_text(errors='replace'), args.frame_budget_ms)
    report['log'] = str(args.log)
    if args.out:
        args.out.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({key: value for key, value in report.items() if key != 'findings'}))
    return int(args.check and not report['clean'])


if __name__ == '__main__':
    raise SystemExit(main())
