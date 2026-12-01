#!/usr/bin/env python3
"""Fetch the pinned NVIDIA DLSS SDK subset into a private dependency directory, never src/.

The DLSS SDK is distributed under the NVIDIA RTX SDKs license (LICENSE.txt in
the output): it must not be committed to this repository. The release zips
ship nvngx_dlss.dll / libnvidia-ngx-dlss.so next to the program, with the
NVIDIA notice. Every file is verified against its Git blob SHA-1; no code from
the download is executed by this script.

Usage: fetch_dlss_sdk.py --output work/deps/dlss
"""
import argparse
import concurrent.futures
import hashlib
import json
from pathlib import Path
import urllib.request

REPO = 'NVIDIA/DLSS'
REVISION = 'v310.9.1'

def read(url):
    request = urllib.request.Request(url, headers={'User-Agent': 'OutRun-DLSS-sdk-fetch'})
    with urllib.request.urlopen(request, timeout=300) as response:
        return response.read()

def wanted(path):
    return (path in ('LICENSE.txt', 'doc/DLSS_Programming_Guide_Release.pdf') or
            (path.startswith('include/') and path.endswith('.h')) or
            path in ('lib/Windows_x86_64/x64/nvsdk_ngx_d.lib', 'lib/Windows_x86_64/rel/nvngx_dlss.dll',
                     'lib/Windows_x86_64/rel/nvngx_dlssg.dll',   # DLSS Frame Generation
                     'lib/Linux_x86_64/libnvsdk_ngx.a', 'lib/Linux_x86_64/rel/libnvidia-ngx-dlss.so.310.9.1',
                     'lib/Linux_x86_64/rel/libnvidia-ngx-dlssg.so.310.9.1'))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    tree = json.loads(read(f'https://api.github.com/repos/{REPO}/git/trees/{REVISION}?recursive=1'))
    if tree.get('truncated'):
        raise RuntimeError('GitHub returned a truncated source tree')
    selected = [e for e in tree['tree'] if e['type'] == 'blob' and wanted(e['path'])]
    base = args.output.resolve()
    base.mkdir(parents=True, exist_ok=True)
    def fetch(entry):
        target = (base / entry['path']).resolve()
        if not target.is_relative_to(base):
            raise RuntimeError('Unsafe source path')
        def valid(data):
            return hashlib.sha1(b'blob ' + str(len(data)).encode() + b'\0' + data).hexdigest() == entry['sha']
        data = target.read_bytes() if target.is_file() else b''
        if not valid(data):
            data = read(f'https://raw.githubusercontent.com/{REPO}/{REVISION}/{entry["path"]}')
            if not valid(data):
                raise RuntimeError(f'Git blob mismatch: {entry["path"]}')
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        return entry['path'], len(data)
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        files = list(pool.map(fetch, selected))
    manifest = {'repository': REPO, 'revision': REVISION, 'files': {p: s for p, s in sorted(files)}}
    (base / 'source-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', newline='\n')
    print(f'DLSS SDK {REVISION}: {len(files)} files, {sum(s for _, s in files)} bytes in {base}')

if __name__ == '__main__':
    main()
