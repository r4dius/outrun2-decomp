"""GPU integration checks for the actual generated Switch FXAA GLSL.

Requires numpy, moderngl, glcontext and an OpenGL 4.6 driver. This checks host
shader behavior, not Switch timing, deko3d execution or visual superiority.
"""
from pathlib import Path
import argparse
import importlib.util
import json
import re
import struct

import moderngl
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("fxaa_generator", ROOT / "tools/generate_switch_fxaa_quality.py")
generator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(generator)
console_spec = importlib.util.spec_from_file_location("fxaa_console_generator", ROOT / "tools/generate_switch_fxaa_console.py")
console_generator = importlib.util.module_from_spec(console_spec)
console_spec.loader.exec_module(console_generator)

VERTEX = """#version 460
void main(){
    vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));
    gl_Position=vec4(p*2.0-1.0,0.0,1.0);
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--baseline-directory", type=Path, help="Optional retained pre-change source tree")
    args = parser.parse_args()
    ctx = moderngl.create_standalone_context(require=460)
    programs = {}
    for preset in (10, 12):
        source = generator.quality_source(preset)
        assert source == (ROOT / f"switch/shaders/fxaa_quality{preset}_fsh.glsl").read_text()
        # Independent integration oracle: unmodified upstream luma/algorithm,
        # with RGBL packed by the texture-fetch adapter. Packing on the GPU
        # avoids CPU rounding differences at branch thresholds. This catches
        # missing direct-alpha reads in the production RGB-luma adaptation.
        marker = f"#define FXAA_QUALITY__PRESET {preset}\n"
        prefix = source.split(marker, 1)[0] + marker
        suffix = "\nvoid main(){" + source.rsplit("\nvoid main(){", 1)[1]
        header = generator.UPSTREAM.read_text().replace(
            "#define FxaaTexTop(t, p) textureLod(t, p, 0.0)",
            "#define FxaaTexTop(t, p) oracleRgbL(t, p)").replace(
            "#define FxaaTexOff(t, p, o, r) textureLodOffset(t, p, 0.0, o)",
            "#define FxaaTexOff(t, p, o, r) oracleRgbL(t, (p) + vec2(o) * (r))")
        helper = """
vec4 oracleRgbL(sampler2D t, vec2 p){
    vec4 c=textureLod(t, or2ClampUv(p), 0.0);
    c.a=dot(c.rgb, vec3(0.299, 0.587, 0.114));
    return c;
}
"""
        oracle = prefix + helper + header + suffix
        for name, code in (("rgb", source), ("rgbl", oracle)):
            # ModernGL resolves #include even inside the upstream's commented
            # integration examples. GLSL itself discards these comments.
            code = re.sub(r"/\*.*?\*/|//[^\n]*", "", code, flags=re.S)
            program = ctx.program(vertex_shader=VERTEX, fragment_shader=code)
            programs[preset, name] = (program, ctx.vertex_array(program, []))
    for name, path in (("current", ROOT / "switch/shaders/fxaa_fsh.glsl"),
                       ("early", ROOT / "switch/shaders/fxaa_early_fsh.glsl"),
                       ("tight", ROOT / "switch/shaders/fxaa_tight_fsh.glsl")):
        program = ctx.program(vertex_shader=VERTEX, fragment_shader=path.read_text())
        programs[0, name] = (program, ctx.vertex_array(program, []))
    if args.baseline_directory:
        program = ctx.program(vertex_shader=VERTEX, fragment_shader=(args.baseline_directory / "switch/shaders/fxaa_fsh.glsl").read_text())
        programs[0, "baseline"] = (program, ctx.vertex_array(program, []))
    console_source = console_generator.console_source()
    assert console_source == (ROOT / "switch/shaders/fxaa_console_fsh.glsl").read_text()
    for name, code in (("rgb", console_source), ("rgbl", console_generator.console_source(oracle=True))):
        # Oracle retains the original RGBL decisions and packs sample alpha;
        # production computes RGB luma at decision points instead.
        code = re.sub(r"/\*.*?\*/|//[^\n]*", "", code, flags=re.S)
        program = ctx.program(vertex_shader=VERTEX, fragment_shader=code)
        programs[2, name] = (program, ctx.vertex_array(program, []))

    width, height = 83, 61
    rng = np.random.default_rng(0xFAA311)
    comparisons = 0
    max_error = 0.0
    changed_subpix = changed_preset = changed_thresholds = baseline_pixels = tight_pixels = 0
    console_pixels = console_changed = 0
    console_max_error = 0.0

    def draw(preset, mode, pixels, rect, output_size, subpix, thresholds=(0.125, 0.0312)):
        program, vao = programs[preset, mode]
        texture = ctx.texture((width, height), 4, pixels.astype("f4").tobytes(), dtype="f4")
        texture.filter = (moderngl.LINEAR, moderngl.LINEAR)
        texture.repeat_x = texture.repeat_y = False
        texture.use(0)
        target = ctx.texture(output_size, 4, dtype="f4")
        framebuffer = ctx.framebuffer(color_attachments=[target])
        framebuffer.use()
        ctx.viewport = (0, 0, *output_size)
        params = ctx.buffer(struct.pack("16f", 0, 0, *output_size, *rect, 1/width, 1/height, 0, 0, subpix, *thresholds, 0))
        params.bind_to_uniform_block(0)
        vao.render(vertices=3)
        result = np.frombuffer(framebuffer.read(components=4, dtype="f4"), dtype="f4").reshape(output_size[1], output_size[0], 4).copy()
        for resource in (params, framebuffer, target, texture):
            resource.release()
        assert np.isfinite(result).all()
        assert result.min() >= -1e-5 and result.max() <= 1.00001
        assert np.all(result[..., 3] == 1)
        return result

    # Full image; offset/aspect-like rectangle at 100% and reduced render
    # scale; one-pixel source to catch inverted clamps and border reads.
    cases = [((0, 0, width, height), (width, height)),
             ((7, 5, 37, 23), (37, 23)),
             ((7, 5, 37, 23), (74, 46)),
             ((9, 11, 1, 1), (17, 13))]
    for rect, output_size in cases:
        x, y, w, h = rect
        yy, xx = np.mgrid[:h, :w]
        for pattern in range(10):
            pixels = rng.random((height, width, 4), dtype="f4")
            interior = pixels[y:y+h, x:x+w, :3]
            if pattern == 0:
                interior[:] = (0.2, 0.4, 0.7)
            elif pattern == 1:
                interior[:] = ((xx * 2 + yy) % 17 < 7)[..., None]
            elif pattern == 2:
                interior[:] = ((xx + yy * 3) % 13 == 0)[..., None]
            elif pattern == 3:
                interior[:] = np.stack((xx % 2, yy % 2, (xx + yy) % 2), axis=-1)
            elif pattern == 4:
                interior[:] = 0.04 + rng.random(interior.shape, dtype="f4") * 0.005
            elif pattern == 5:
                interior[:] = np.where((xx > yy)[..., None], [0.9, 0.0, 0.0], [0.0, 0.0, 0.9])
            elif pattern == 6:
                interior[:] = np.clip(xx[..., None] / max(1, w-1), 0, 1)
            elif pattern == 8:
                interior[:] = 0
            elif pattern == 9:
                interior[:] = 1
            current = draw(0, "current", pixels, rect, output_size, 0.5)
            tight = draw(0, "tight", pixels, rect, output_size, 0.5)
            tight_pixels += int(np.count_nonzero(np.abs(tight-current) > 1e-5))
            if pattern in (0, 4, 8, 9):
                assert np.array_equal(tight, current), ("Tight changed low-contrast/flat content", rect, pattern)
            poison = 1.0-pixels
            poison[y:y+h, x:x+w, :3] = interior
            bounded = draw(0, "tight", poison, rect, output_size, 0.5)
            assert np.array_equal(tight, bounded), ("Tight source bounds/alpha", rect, pattern)
            for thresholds in ((0.125, 0.0312), (0.333, 0.0833), (0.063, 0.0078)):
                console = draw(2, "rgb", pixels, rect, output_size, 0.5, thresholds)
                expected = draw(2, "rgbl", pixels, rect, output_size, 0.5, thresholds)
                error = float(np.max(np.abs(console-expected)))
                console_max_error = max(console_max_error, error)
                assert error < 1e-6, ("Console vs upstream RGBL", rect, pattern, thresholds, error)
                bounded = draw(2, "rgb", poison, rect, output_size, 0.5, thresholds)
                assert np.array_equal(console, bounded), ("Console source bounds/alpha", rect, pattern)
                if pattern in (0, 8, 9):
                    assert np.max(np.abs(console-current)) < 1e-6, ("Console flat color", rect, pattern)
                console_pixels += output_size[0]*output_size[1]
                console_changed += int(np.count_nonzero(np.abs(console-current) > 1e-5))
            if args.baseline_directory:
                baseline = draw(0, "baseline", pixels, rect, output_size, 0.5)
                assert np.array_equal(current, baseline), ("default current shader changed", rect, pattern)
                baseline_pixels += output_size[0] * output_size[1]
            for thresholds in ((0.125, 0.0312), (0.333, 0.0833), (0.063, 0.0078)):
                reference = draw(0, "current", pixels, rect, output_size, 0.5, thresholds)
                early = draw(0, "early", pixels, rect, output_size, 0.5, thresholds)
                assert np.array_equal(reference, early), ("early exit", rect, pattern, thresholds)
            outputs = {}
            for preset in (10, 12):
                for subpix in (0.5, 0.75):
                    actual = draw(preset, "rgb", pixels, rect, output_size, subpix)
                    expected = draw(preset, "rgbl", pixels, rect, output_size, subpix)
                    error = float(np.max(np.abs(actual - expected)))
                    max_error = max(max_error, error)
                    assert error < 1e-6, (preset, rect, pattern, subpix, error)
                    comparisons += output_size[0] * output_size[1]
                    outputs[preset, subpix] = actual
                    if pattern == 0:
                        assert np.max(np.abs(actual[..., :3] - [0.2, 0.4, 0.7])) < 1e-6
                    # Changing scene alpha and every pixel outside the source
                    # rectangle must not change the post-AA RGB output.
                    poison = 1.0 - pixels
                    poison[y:y+h, x:x+w, :3] = interior
                    bounded = draw(preset, "rgb", poison, rect, output_size, subpix)
                    assert np.max(np.abs(actual - bounded)) < 1e-6, ("source bounds/alpha", rect, pattern)
            changed_subpix += int(np.count_nonzero(np.abs(outputs[10, 0.5] - outputs[10, 0.75]) > 1e-5))
            changed_preset += int(np.count_nonzero(np.abs(outputs[10, 0.5] - outputs[12, 0.5]) > 1e-5))
            for preset in (10, 12):
                for thresholds in ((0.333, 0.0833), (0.063, 0.0078)):
                    actual = draw(preset, "rgb", pixels, rect, output_size, 0.5, thresholds)
                    expected = draw(preset, "rgbl", pixels, rect, output_size, 0.5, thresholds)
                    assert np.array_equal(actual, expected), ("threshold controls", preset, rect, pattern)
                    changed_thresholds += int(np.count_nonzero(np.abs(actual - outputs[preset, 0.5]) > 1e-5))
    assert changed_subpix > 100 and changed_preset > 100, "Quality/subpixel controls have no effect"
    assert changed_thresholds > 100, "Threshold controls have no effect"
    assert tight_pixels > 100, "Tight trial has no visible effect on edge patterns"
    assert console_changed > 100, "Console trial has no effect on edge patterns"
    result = {"scope": "Host OpenGL GPU integration only; Switch hardware validation pending",
              "renderer": ctx.info["GL_RENDERER"], "compared_pixels": comparisons,
              "max_rgb_error_vs_upstream_rgbl": max_error,
              "subpix_changed_components": changed_subpix, "preset_changed_components": changed_preset,
              "threshold_changed_components": changed_thresholds, "default_current_pixels_equal_to_baseline": baseline_pixels,
              "tight_changed_components": tight_pixels,
              "console_compared_pixels": console_pixels, "console_max_rgb_error_vs_upstream_rgbl": console_max_error,
              "console_changed_components": console_changed,
              "flat_color_preserved": True, "source_rectangle_and_alpha_independent": True}
    if args.output:
        args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
