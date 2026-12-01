#!/usr/bin/env python3
"""Install the pinned official Linux DXC build used for FSR 4 SPIR-V shaders."""
import argparse,hashlib,tarfile,urllib.request
from pathlib import Path
VERSION='v1.9.2609'
ASSET='linux_dxc_2026_09_28.x86_x64.tar.gz'
SHA256='96faadc7f5c282d2ffda49804beb4c3ee38127bc252b723234e3c5cdf7aa39a1'
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
    root=args.output.resolve();root.mkdir(parents=True,exist_ok=True);archive=root/ASSET
    if not archive.is_file() or hashlib.sha256(archive.read_bytes()).hexdigest()!=SHA256:
        request=urllib.request.Request(f'https://github.com/microsoft/DirectXShaderCompiler/releases/download/{VERSION}/{ASSET}',headers={'User-Agent':'OutRun-FSR-build'})
        with urllib.request.urlopen(request,timeout=60) as response:data=response.read()
        if hashlib.sha256(data).hexdigest()!=SHA256:raise RuntimeError('DXC archive SHA-256 mismatch')
        archive.write_bytes(data)
    # The data extraction filter rejects paths escaping the destination and
    # unsafe links. The compiler is executed only later by the shader build.
    with tarfile.open(archive) as tar:tar.extractall(root,filter='data')
    (root/'bin/dxc').chmod(0o755)
    print(f'DXC {VERSION}: verified and installed in {root}')
if __name__=='__main__':main()
