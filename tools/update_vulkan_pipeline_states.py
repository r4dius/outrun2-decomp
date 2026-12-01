#!/usr/bin/env python3
"""Merge validated runtime pipeline keys into the portable startup catalogue.

Only state keys are distributed. Device-specific cache bytes are never copied.
"""
import argparse
from pathlib import Path
import struct
import zlib


def fnv(data):
    result = 0xcbf29ce484222325
    for byte in data:
        result = ((result ^ byte) * 0x100000001b3) & 0xffffffffffffffff
    return result


def state_keys(data, offset, count):
    keys = set()
    for key in struct.iter_unpack('<365I', data[offset:offset + count * 1460]):
        if (key[361] > 3 or key[362] not in (1, 2, 4)
                or key[363] > 1 or key[364] not in (37, 44)):
            raise ValueError('Invalid pipeline state')
        keys.add(key)
    if len(keys) != count:
        raise ValueError('Duplicate pipeline state')
    return keys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profiles', nargs='+', type=Path)
    parser.add_argument('--output', type=Path, default=Path(__file__).resolve().parents[1]
                        / 'ps5/title/vulkan_pipeline_states.zlib')
    args = parser.parse_args()
    data = zlib.decompress(args.output.read_bytes())
    magic, size, count = struct.unpack_from('<8sII', data)
    if magic != b'OR2VKPS1' or size != 1460 or len(data) != 16 + count * size:
        raise ValueError('Invalid portable catalogue')
    keys = state_keys(data, 16, count)
    before = len(keys)
    for path in args.profiles:
        data = path.read_bytes()
        magic, version, size, count, driver_bytes, _, checksum = struct.unpack_from('<8sIIIIQQ', data)
        if (magic != b'OR2VKPC2' or version != 2 or size != 1460 or count > 8192
                or len(data) != 40 + count * size + driver_bytes or fnv(data[40:]) != checksum):
            raise ValueError(f'Invalid runtime profile: {path}')
        keys.update(state_keys(data, 40, count))
    if not 0 < len(keys) <= 8192:
        raise ValueError('Portable catalogue exceeds the runtime limit')
    payload = struct.pack('<8sII', b'OR2VKPS1', 1460, len(keys))
    payload += b''.join(struct.pack('<365I', *key) for key in sorted(keys))
    args.output.write_bytes(zlib.compress(payload, 9))
    print(f'{len(keys)} portable states ({len(keys) - before} new); driver bytes excluded')


if __name__ == '__main__':
    main()
