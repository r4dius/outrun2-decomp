#!/usr/bin/env python3
"""Extract every frame of an owned GIF with local MediaPipe pose inference.

Install mediapipe and pillow in a separate tooling environment. Pass an explicit
Pose Landmarker model file. The source GIF is read-only; no input is uploaded.
Keep the raw results and confidence alongside any corrected animation tracks.
"""
import argparse
import hashlib
import importlib.metadata
import json
from pathlib import Path


def main():
    import mediapipe as mp
    import numpy as np
    from PIL import Image, ImageDraw
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference', type=Path)
    parser.add_argument('model', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--video', action='store_true')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    mode = mp.tasks.vision.RunningMode.VIDEO if args.video else mp.tasks.vision.RunningMode.IMAGE
    options = mp.tasks.vision.PoseLandmarkerOptions(
        base_options=mp.tasks.BaseOptions(model_asset_path=str(args.model.resolve())),
        running_mode=mode, num_poses=1, min_pose_detection_confidence=.35,
        min_pose_presence_confidence=.35, min_tracking_confidence=.35)
    gif = Image.open(args.reference)
    report = {'source_path': str(args.reference.resolve()), 'source_sha256': hashlib.sha256(args.reference.read_bytes()).hexdigest(),
              'model_sha256': hashlib.sha256(args.model.read_bytes()).hexdigest(),
              'mediapipe_version': importlib.metadata.version('mediapipe'), 'mode': 'video' if args.video else 'image', 'frames': []}
    elapsed, previews, durations = 0, [], []
    edges = [(11, 12), (11, 23), (12, 24), (23, 24), (11, 13), (13, 15), (12, 14), (14, 16),
             (23, 25), (25, 27), (24, 26), (26, 28), (27, 29), (29, 31), (28, 30), (30, 32), (7, 8)]
    with mp.tasks.vision.PoseLandmarker.create_from_options(options) as landmarker:
        for i in range(gif.n_frames):
            gif.seek(i)
            duration = gif.info.get('duration', 100)
            rgb = gif.convert('RGB').resize((gif.width * 2, gif.height * 2))
            image = mp.Image(image_format=mp.ImageFormat.SRGB, data=np.array(rgb))
            result = landmarker.detect_for_video(image, elapsed) if args.video else landmarker.detect(image)
            def serialize(points):
                return [[p.x, p.y, p.z, p.visibility, p.presence] for p in points]
            frame = {'index': i, 'timestamp_ms': elapsed, 'duration_ms': duration,
                     'landmarks': serialize(result.pose_landmarks[0]) if result.pose_landmarks else [],
                     'world': serialize(result.pose_world_landmarks[0]) if result.pose_world_landmarks else []}
            report['frames'].append(frame)
            draw = ImageDraw.Draw(rgb)
            points = frame['landmarks']
            if points:
                for a, b in edges:
                    draw.line((points[a][0] * rgb.width, points[a][1] * rgb.height,
                               points[b][0] * rgb.width, points[b][1] * rgb.height), fill=(70, 255, 150), width=3)
                for j in (11, 12, 13, 14, 15, 16, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32):
                    x, y = points[j][0] * rgb.width, points[j][1] * rgb.height
                    draw.ellipse((x - 4, y - 4, x + 4, y + 4), fill=(255, 180, 50))
                    draw.text((x + 5, y), str(j), fill='white')
            draw.text((8, 8), f'{elapsed / 1000:.1f}s / frame {i}', fill='white')
            previews.append(rgb)
            durations.append(duration)
            elapsed += duration
    report['duration_ms'] = elapsed
    (args.output / 'landmarks.json').write_text(json.dumps(report, indent=2) + '\n')
    previews[0].save(args.output / 'tracked-reference.gif', save_all=True, append_images=previews[1:], duration=durations, loop=0)
    print('Detected', sum(bool(f['world']) for f in report['frames']), 'of', len(report['frames']), 'frames')


if __name__ == '__main__':
    main()
