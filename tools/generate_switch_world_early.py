"""Generate diagnostic read-only-depth companions without changing alpha/fog math."""
from pathlib import Path
import argparse
ROOT=Path(__file__).resolve().parents[1]
PAIRS=[('pc_spec_ps14_163_fsh.glsl','pc_world_early_generic_fsh.glsl'),
       ('pc_spec_ps14_163_k8017_fsh.glsl','pc_world_early_8017_fsh.glsl')]
def generate(text):
    if text.count('#version 460')!=1 or 'layout(early_fragment_tests)' in text:
        raise ValueError('Unexpected source shader version or early-test qualifier')
    if any(word in text for word in ('gl_FragDepth','gl_SampleMask','imageStore','atomic','buffer ')):
        raise ValueError('Read-only companion source has an unsupported side effect/export')
    if '#define OR2_SAMPLE_SHADING' in text:raise ValueError('Per-sample source is unsupported')
    return text.replace('#version 460','#version 460\nlayout(early_fragment_tests) in;',1)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check',action='store_true');args=p.parse_args()
    for source,target in PAIRS:
        target=ROOT/'switch/shaders'/target;expected=generate((ROOT/'switch/shaders'/source).read_text())
        if args.check:
            if not target.is_file() or target.read_text()!=expected:raise SystemExit('Stale world-early shader: '+str(target))
        else:target.write_text(expected)
if __name__=='__main__':main()
