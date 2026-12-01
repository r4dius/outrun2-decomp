#!/usr/bin/env python3
"""Fetch pinned AMD sources into a private dependency directory, never src/.

Every file is verified against its Git blob SHA-1. No code is executed from
the download. FSR 3.1 uses SDK 1.1.4 (the public Vulkan implementation);
FSR 4 uses the archived 4.0.2 INT8 Quality model and fused pre/post passes.
"""
import argparse
import concurrent.futures
import hashlib
import json
from pathlib import Path
import urllib.request

REPO = 'GPUOpen-LibrariesAndSDKs/FidelityFX-SDK'
REVISIONS = {'3.1': 'c6efa6bf7f2027b3ec94f28578bb5965eabb9e55',
             '4': '01446e6a74888bf349652fcf2cbf5f642d30c2bf',
             # Direct3D 12: AMD's signed upscaler DLL (FSR 3.1, FSR 4 on RDNA 4) and the ffx-api headers.
             'dx12': 'v2.3.0'}

def read(url):
    request = urllib.request.Request(url, headers={'User-Agent': 'OutRun-FSR-source-fetch'})
    with urllib.request.urlopen(request, timeout=60) as response:
        return response.read()

def wanted(path, version):
    if path in ('LICENSE', 'LICENSE.txt', 'docs/license.md'):
        return True
    if version == 'dx12':
        return (path.startswith('Kits/FidelityFX/api/include/') or
                path in ('Kits/FidelityFX/upscalers/include/ffx_upscale.h', 'Kits/FidelityFX/upscalers/include/ffx_upscale.hpp',
                         'Kits/FidelityFX/signedbin/amd_fidelityfx_upscaler_dx12.dll',
                         'Kits/FidelityFX/signedbin/amd_fidelityfx_loader_dx12.dll',
                         'Kits/FidelityFX/signedbin/amd_fidelityfx_loader_dx12.lib'))
    if version == '3.1':
        return (path.startswith('sdk/include/FidelityFX/host/') or
                (path.startswith('sdk/include/FidelityFX/gpu/') and
                 ('/' not in path[len('sdk/include/FidelityFX/gpu/'):] or
                  path.startswith(('sdk/include/FidelityFX/gpu/fsr3upscaler/',
                                   'sdk/include/FidelityFX/gpu/fsr1/',
                                   'sdk/include/FidelityFX/gpu/spd/',
                                   'sdk/include/FidelityFX/gpu/frameinterpolation/',
                                   'sdk/include/FidelityFX/gpu/opticalflow/')))) or
                path.startswith(('sdk/src/components/fsr3upscaler/',
                                 'sdk/src/components/frameinterpolation/',
                                 'sdk/src/components/opticalflow/')) or
                path.startswith('sdk/src/shared/') or
                path == 'sdk/src/backends/vk/ffx_vk.cpp' or
                path.startswith(('sdk/src/backends/vk/shaders/fsr3upscaler/',
                                 'sdk/src/backends/vk/shaders/frameinterpolation/',
                                 'sdk/src/backends/vk/shaders/opticalflow/')) or
                path == 'sdk/src/backends/shared/ffx_shader_blobs.h')
    root = 'Kits/FidelityFX/upscalers/fsr4/'
    return (path.startswith(root + 'dx12/ml2code_runtime/') or
            path.startswith(root + 'internal/shaders/fsr4_model_v07_i8_quality/') or
            (path.startswith(root + 'internal/shaders/') and
             '/' not in path[len(root + 'internal/shaders/'):]) or
            path.startswith(root + 'include/') or
            path.startswith(root + 'internal/') or
            path.startswith(root + 'dx12/BuildFSR4') or
            path == root + 'dx12/ffx_provider_fsr4_dx12.cpp' or
            path == 'docs/techniques/super-resolution-ml.md')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--version', choices=REVISIONS, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    revision = REVISIONS[args.version]
    tree = json.loads(read(f'https://api.github.com/repos/{REPO}/git/trees/{revision}?recursive=1'))
    if tree.get('truncated'):
        raise RuntimeError('GitHub returned a truncated source tree')
    selected = [entry for entry in tree['tree'] if entry['type'] == 'blob' and wanted(entry['path'], args.version)]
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
            data = read(f'https://raw.githubusercontent.com/{REPO}/{revision}/{entry["path"]}')
            if not valid(data):
                raise RuntimeError(f'Git blob mismatch: {entry["path"]}')
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        return entry['path'], hashlib.sha256(data).hexdigest()
    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
        hashes = dict(pool.map(fetch, selected))
    (base / 'source-manifest.json').write_text(json.dumps(
        {'repository': REPO, 'revision': revision, 'version': args.version, 'sha256': hashes}, indent=2) + '\n')
    print(f'FSR {args.version}: verified {len(hashes)} files at {revision}', flush=True)

if __name__ == '__main__':
    main()
