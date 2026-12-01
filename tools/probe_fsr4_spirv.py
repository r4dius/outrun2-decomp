#!/usr/bin/env python3
"""Compile archived FSR 4 INT8 kernels to SPIR-V; never claim GPU support.

The default checks the encoder and first neural block. --all checks every
network entry point for the 1080p quality model. Logs and JSON go under work.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sources', type=Path, required=True)
    parser.add_argument('--dxc', required=True)
    parser.add_argument('--validator', default='spirv-val')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--all', action='store_true')
    args = parser.parse_args()
    root = args.sources/'Kits/FidelityFX/upscalers/fsr4'
    source = root/'internal/shaders/fsr4_model_v07_i8_quality/passes_1080.hlsl'
    entries = re.findall(r'\[numthreads\([^\]]+\)\]\s*void\s+(\w+)', source.read_text())
    if not args.all:
        entries = [name for name in entries if name in ('fsr4_model_v07_i8_pass0', 'fsr4_model_v07_i8_pass1')]
    if not entries:
        raise RuntimeError('No INT8 compute entry points found')
    args.output.mkdir(parents=True, exist_ok=True)
    results = []
    for entry in entries:
        binary = args.output/(entry+'.spv')
        match = re.search(r'_pass(\d+)(_post)?$', entry)
        guard = 'MLSR_PASS_'+match[1]+('_POST' if match[2] else '')
        command = [args.dxc, '-spirv', '-fspv-target-env=vulkan1.1', '-fvk-use-dx-layout',
                   '-enable-16bit-types', '-HV', '2021', '-T', 'cs_6_6', '-E', entry,
                   '-D', guard+'=1', '-I', str(root/'dx12'), '-Fo', str(binary), str(source)]
        compiled = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        log = compiled.stdout.decode(errors='replace')
        dxil_checked = False
        static_assert_workaround = False
        if compiled.returncode and 'decl type StaticAssert unimplemented' in log:
            # DXC's SPIR-V emitter cannot emit the static-assert AST nodes.
            # Validate the unmodified source (including assertions) as DXIL
            # first; then remove only those already checked declarations.
            dxil = [arg for arg in command if arg not in ('-spirv', '-fspv-target-env=vulkan1.1', '-fvk-use-dx-layout')]
            dxil[dxil.index('-Fo')+1] = str(args.output/(entry+'.dxil'))
            validated_source = subprocess.run(dxil, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            dxil_checked = validated_source.returncode == 0
            log += '\nOriginal-source DXIL check:\n'+validated_source.stdout.decode(errors='replace')
            if dxil_checked:
                command += ['-D', '_Static_assert(A,B)=']
                compiled = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
                log += '\nSPIR-V with checked static assertions omitted:\n'+compiled.stdout.decode(errors='replace')
                static_assert_workaround = True
        checked = False
        if compiled.returncode == 0:
            validation = subprocess.run([args.validator,'--target-env','vulkan1.1',str(binary)], stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
            log += validation.stdout.decode(errors='replace')
            checked = validation.returncode == 0
        (args.output/(entry+'.log')).write_text(log)
        results.append({'entry': entry,'compiled': compiled.returncode == 0,'validated': checked,
                        'dxil_assertions_checked': dxil_checked,'static_assert_workaround': static_assert_workaround})
        print(entry+': '+('SPIR-V validated' if checked else 'FAILED'), flush=True)
    report = {'revision': '01446e6a74888bf349652fcf2cbf5f642d30c2bf',
              'model': 'fsr4_model_v07_i8_quality', 'target': 'vulkan1.1',
              'gpu_execution_tested': False, 'kernels': results}
    (args.output/'report.json').write_text(json.dumps(report,indent=2)+'\n')
    raise SystemExit(0 if all(item['validated'] for item in results) else 1)

if __name__ == '__main__':
    main()
