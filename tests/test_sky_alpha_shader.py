"""Keep the sampled alpha-only shader tied to the original linked operations."""
from pathlib import Path
import importlib.util
import re

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('sky_alpha_generator', ROOT / 'tools/generate_switch_sky_alpha.py')
generator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(generator)
original = generator.SOURCE.read_text()
candidate = generator.OUTPUT.read_text()
assert candidate == generator.generate(original), 'Stale sampled sky-alpha shader'


def body(name):
    return re.search(r'void ' + name + r'\(\)\{.*?\n\}', original, re.S)[0]


assert 'R[0]=sample_stage(0,T[0]);' in body('f2')
assert 'R[4].xyz=(t0).xyz;' in body('f15') and 'R[4].w=' not in body('f15')
assert '((R[0]).wwww*(VC[0]).wwww)' in body('f37')
assert 'vec4 t1=(R[4]).wwww;' in body('f43') and 'R[0].w=(t1).w;' in body('f43')
assert candidate.count('texture(') == 1
assert 'texture(tex2d0,in_t0.xy).a*in_d0.a' in candidate
assert 'textureGrad' not in candidate and 'textureLod' not in candidate
assert candidate.index('texture(') < candidate.index('if(alpha_test.x'), 'Sampling became conditionally derivative-dependent'
assert 'in_d1' not in candidate and 'in_fog' not in candidate and 'exp(' not in candidate
assert 'discard;' in candidate and 'floor(clamp(c.a,0.0,1.0)*255.0+0.5)' in candidate
assert not re.search(r'\bPC\[|\bC\[', candidate), 'Interpolated alpha was replaced with a uniform or exposure value'
print('Sky sampled-alpha shader: original alpha operations, unconditional sampling and complete alpha test retained; RGB fog removed')
