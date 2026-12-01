#!/usr/bin/env python3
"""Check the actual rendered joint bindings against all 50 reference timestamps.

The chest mesh follows bone 4, shoulders bone 5, pelvis bone 27, and shoes bones
32/37. The root must keep its original orientation. This catches an apparent
torso turn implemented by rotating the whole character or only the shoulders.
"""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('poses', type=Path)
    parser.add_argument('reference', type=Path)
    parser.add_argument('report', type=Path)
    args = parser.parse_args()
    data = json.loads(args.poses.read_text())
    reference = json.loads(args.reference.read_text())
    matrices = np.array(data['clips'][0]['matrices']).reshape((-1, 39, 4, 4))
    facing = math.pi if data['variant'] == 'etc' else 0
    def turn(v):
        x, y, z = v
        return np.array((x * math.cos(facing) + z * math.sin(facing), y,
                         -x * math.sin(facing) + z * math.cos(facing)))
    def unit(v):
        return v / np.linalg.norm(v)
    def difference(a, b):
        return math.degrees(math.acos(float(np.clip(np.dot(unit(a), unit(b)), -1, 1))))
    errors = {k: [] for k in ('rigid_chest', 'shoulders', 'pelvis', 'left_shoe', 'right_shoe',
                              'left_upper_arm', 'left_forearm', 'right_upper_arm', 'right_forearm')}
    root_error = 0
    trace = []
    for i, sample in enumerate(reference['samples']):
        frame = 60 + i * 6
        m = matrices[frame]
        up, right = unit(turn(sample['up'])), turn(sample['chest_right'])
        right = unit(right - up * np.dot(right, up))
        errors['rigid_chest'].append(difference(m[4, 2, :3], right))
        errors['shoulders'].append(difference(m[5, 2, :3], right))
        errors['pelvis'].append(difference(m[27, 2, :3], turn(sample['hip_right'])))
        root_error = max(root_error, float(np.abs(m[0, :3, :3] - matrices[0, 0, :3, :3]).max()))
        row = [i, i * 100, math.degrees(math.atan2(-right[2], right[0])),
               math.degrees(math.atan2(-m[4, 2, 2], m[4, 2, 0])),
               math.degrees(math.atan2(-turn(sample['hip_right'])[2], turn(sample['hip_right'])[0])),
               math.degrees(math.atan2(-m[27, 2, 2], m[27, 2, 0]))]
        for side, shoe in enumerate((32, 37)):
            actual = math.atan2(-m[shoe, 1, 0], -m[shoe, 1, 2])
            expected = sample['feet'][side][2] + facing
            delta = math.atan2(math.sin(actual - expected), math.cos(actual - expected))
            errors['left_shoe' if side == 0 else 'right_shoe'].append(abs(math.degrees(delta)))
            row += [math.degrees(expected), math.degrees(actual)]
            start = 14 if side == 0 else 23
            errors['left_upper_arm' if side == 0 else 'right_upper_arm'].append(
                difference(m[start + 1, 3, :3] - m[start, 3, :3], turn(sample['upper'][side])))
            errors['left_forearm' if side == 0 else 'right_forearm'].append(
                difference(m[start + 2, 3, :3] - m[start + 1, 3, :3], turn(sample['fore'][side])))
        trace.append(row)
    summary = {k: {'max_degrees': max(v), 'mean_degrees': sum(v) / len(v)} for k, v in errors.items()}
    passed = root_error < 1.e-5 and all(v['max_degrees'] < (3 if 'arm' in k else 1) for k, v in summary.items())
    report = {'status': 'pass' if passed else 'fail', 'variant': data['variant'],
              'pose_sha256': hashlib.sha256(args.poses.read_bytes()).hexdigest(),
              'reference_sha256': reference['source_sha256'], 'duration_ms': 5000,
              'reference_frames': 50, 'root_rotation_max_component_error': root_error, 'angular_errors': summary,
              'limits': 'Validates retargeting of the inferred landmark tracks, not ground-truth monocular depth or identical character proportions.'}
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    with args.report.with_suffix('.csv').open('w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(('frame', 'time_ms', 'chest_reference_deg', 'chest_game_deg', 'pelvis_reference_deg', 'pelvis_game_deg',
                         'left_shoe_reference_deg', 'left_shoe_game_deg', 'right_shoe_reference_deg', 'right_shoe_game_deg'))
        writer.writerows(trace)
    print(report['status'], data['variant'], {k: round(v['max_degrees'], 3) for k, v in summary.items()})
    raise SystemExit(0 if passed else 1)


if __name__ == '__main__':
    main()
