#!/usr/bin/env python3
"""Validate PS5 launch artwork/audio; fit ATRAC9 without re-encoding its frames."""
import argparse
import json
from pathlib import Path
import struct

MAX_SOUND_BYTES = 2 * 1024 * 1024
ATRAC9_GUID = bytes.fromhex('d242e147ba368d4d88fc61654f8c836c')


def require(condition, message):
    if not condition:
        raise ValueError(message)


def riff_chunks(data):
    require(len(data) >= 12 and data[:4] == b'RIFF' and data[8:12] == b'WAVE', 'Expected RIFF/WAVE ATRAC9')
    require(struct.unpack_from('<I', data, 4)[0] + 8 == len(data), 'RIFF size mismatch')
    chunks = []
    offset = 12
    while offset < len(data):
        require(offset + 8 <= len(data), 'Truncated RIFF chunk header')
        kind, size = struct.unpack_from('<4sI', data, offset)
        end = offset + 8 + size
        require(end + (size & 1) <= len(data), 'Truncated RIFF chunk')
        require(kind not in dict(chunks), 'Duplicate RIFF chunk: ' + repr(kind))
        chunks.append((kind, data[offset + 8:end]))
        offset = end + (size & 1)
    return chunks


def sound_info(data, check_size=True):
    chunks = dict(riff_chunks(data))
    require(all(key in chunks for key in (b'fmt ', b'fact', b'smpl', b'data')), 'Selection music needs fmt, fact, smpl and data')
    fmt, fact, smpl, audio = (chunks[key] for key in (b'fmt ', b'fact', b'smpl', b'data'))
    require(len(fmt) == 52 and fmt[24:40] == ATRAC9_GUID, 'Expected ATRAC9 extensible format')
    tag, channels, rate, byte_rate, block_size, bits = struct.unpack_from('<HHIIHH', fmt)
    require((tag, channels, rate, bits) == (65534, 2, 48000, 0), 'Selection music must be 48 kHz stereo ATRAC9')
    require(struct.unpack_from('<H', fmt, 18)[0] == 1024, 'Expected 1024 samples per ATRAC9 superframe')
    require(struct.unpack_from('<I', fmt, 40)[0] == 1, 'Unsupported ATRAC9 version')
    sizes = {bytes.fromhex('fe7405f0'): 192, bytes.fromhex('fe7407f0'): 256,
             bytes.fromhex('fe7409f0'): 320, bytes.fromhex('fe740bf0'): 384,
             bytes.fromhex('fe740df0'): 448, bytes.fromhex('fe740ff0'): 512}
    require(sizes.get(fmt[44:48]) == block_size, 'Unexpected ATRAC9 superframe configuration')
    require(byte_rate * 1024 == block_size * rate, 'ATRAC9 byte rate mismatch')
    require(len(audio) > 0 and len(audio) % block_size == 0, 'ATRAC9 data must contain complete superframes')
    require(len(fact) == 12 and len(smpl) == 60, 'Unexpected sample/loop metadata')
    samples, overlap, delay = struct.unpack('<3I', fact)
    require(samples > 0 and (overlap, delay) == (256, 256), 'Unexpected ATRAC9 delay/sample count')
    require(samples + delay <= len(audio) // block_size * 1024, 'Sample count exceeds encoded audio')
    loop = struct.unpack('<15I', smpl)
    require(loop[7] == 1 and loop[10] == 0 and loop[14] == 0, 'Selection music needs one infinite forward loop')
    require(loop[11:13] == (delay, delay + samples - 1), 'Whole-track loop bounds do not match audio')
    if check_size:
        require(len(data) <= MAX_SOUND_BYTES, f'snd0.at9 is {len(data)} bytes; PS5 limit is {MAX_SOUND_BYTES}')
    return {'bytes': len(data), 'samples': samples, 'seconds': samples / rate,
            'bitrate_kbps': byte_rate * 8 // 1000, 'superframe_bytes': block_size, 'loop': True}


def fit_sound(source, destination):
    data = source.read_bytes()
    info = sound_info(data, check_size=False)
    chunks = riff_chunks(data)
    if len(data) <= MAX_SOUND_BYTES:
        destination.write_bytes(data)
        return info
    audio = dict(chunks)[b'data']
    header_bytes = len(data) - len(audio)
    frames = (MAX_SOUND_BYTES - header_bytes) // info['superframe_bytes']
    require(frames > 0, 'No room for ATRAC9 frames')
    samples = min(info['samples'], frames * 1024 - 256)
    output = bytearray(b'WAVE')
    for kind, value in chunks:
        if kind == b'data':
            value = value[:frames * info['superframe_bytes']]
        elif kind == b'fact':
            value = struct.pack('<I', samples) + value[4:]
        elif kind == b'smpl':
            value = value[:48] + struct.pack('<I', 256 + samples - 1) + value[52:]
        output.extend(kind + struct.pack('<I', len(value)) + value + (b'\0' if len(value) & 1 else b''))
    result = b'RIFF' + struct.pack('<I', len(output)) + output
    info = sound_info(result)
    destination.write_bytes(result)
    return info


def check_artwork(folder):
    for name in ('pic0.dds', 'pic1.dds', 'pic2.dds'):
        path = folder / name
        if name == 'pic2.dds' and not path.exists():
            continue
        data = path.read_bytes()
        require(len(data) == 148 + 3840 * 2160, name + ': expected single-mip 4K BC7 DDS')
        require(data[:4] == b'DDS ' and data[84:88] == b'DX10', name + ': expected DX10 DDS')
        require(struct.unpack_from('<II', data, 12) == (2160, 3840), name + ': expected 3840x2160')
        require(struct.unpack_from('<I', data, 128)[0] == 98, name + ': expected BC7_UNORM')
    sound = folder / 'snd0.at9'
    return sound_info(sound.read_bytes()) if sound.exists() else {'sound': 'absent'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--check', type=Path, metavar='SCE_SYS')
    mode.add_argument('--fit-sound', type=Path, nargs=2, metavar=('INPUT', 'OUTPUT'))
    args = parser.parse_args()
    try:
        info = check_artwork(args.check) if args.check else fit_sound(*args.fit_sound)
    except (ValueError, OSError) as error:
        parser.exit(1, str(error) + '\n')
    print(json.dumps(info))


if __name__ == '__main__':
    main()
