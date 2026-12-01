"""Compare equal-fetch compact FXAA variants against geometric coverage.

This is a host quality experiment, not a Switch performance measurement.
Requires numpy, Pillow and moderngl. Inputs use point-sampled opaque geometry;
the reference integrates the same shapes at 16x16 samples per pixel.
"""
from pathlib import Path
import argparse
import hashlib
import json
import struct

import moderngl
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
VERTEX = """#version 460
void main(){
    vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));
    gl_Position=vec4(p*2.0-1.0,0.0,1.0);
}
"""


def compact_source(radius=1.0, span=8.0, reduction=8.0):
    code = (ROOT / "switch/shaders/fxaa_early_fsh.glsl").read_text()
    for position in ("-1.0,-1.0", "1.0,-1.0", "-1.0,1.0", "1.0,1.0"):
        x, y = (float(v) * radius for v in position.split(","))
        code = code.replace(f"vec2({position})", f"vec2({x:.8f},{y:.8f})")
    code = code.replace("(0.25/8.0)", f"(0.25/{reduction:.8f})")
    return code.replace("vec2(-8.0),vec2(8.0)", f"vec2(-{span:.8f}),vec2({span:.8f})")


def fixtures(holdout=False):
    size, columns = 48, 12
    cases = []
    angles = (-83, -47, -17, 1, 7, 17, 27, 52, 67, 83, 89, 123) if holdout else (0, 5, 10, 15, 22.5, 30, 40, 45, 60, 75, 85, 90)
    phases = (-0.45, -0.2, 0.05, 0.3) if holdout else (-0.375, -0.125, 0.125, 0.375)
    for degrees in angles:
        for phase in phases:
            cases.append(("edge", degrees, phase, 0))
            cases.append(("line", degrees, phase, 0.75 if holdout else 1.25))
            cases.append(("line", degrees, phase, 3.25 if holdout else 2.5))
    cases += [("circle", 0, phase, radius) for phase in phases[:2]
              for radius in ((7.25, 11.5, 17.75) if holdout else (5.0, 13.0, 19.0))]
    rows = (len(cases) + columns - 1) // columns
    shape = (rows * size, columns * size)
    pixels, reference = np.zeros(shape, "f4"), np.zeros(shape, "f4")
    groups = np.full(shape, -1, "i4")
    yy, xx = np.mgrid[:size, :size].astype("f4")
    xx -= (size-1)*0.5
    yy -= (size-1)*0.5
    for i, (kind, degrees, phase, extent) in enumerate(cases):
        def inside(x, y):
            if kind == "circle":
                return (x-phase)**2 + (y-phase)**2 < extent**2
            angle = np.deg2rad(degrees)
            distance = x*np.cos(angle) + y*np.sin(angle) - phase
            return distance > 0 if kind == "edge" else np.abs(distance) < extent*0.5
        ys, xs = (i//columns)*size, (i%columns)*size
        bg, fg = ((.03, .2), (.65, .25), (.1, .9), (.7, .9))[i % 4] if holdout else (.1, .9)
        pixels[ys:ys+size, xs:xs+size] = bg+(fg-bg)*inside(xx, yy)
        coverage = np.zeros((size, size), "f4")
        for dy in (np.arange(16)+0.5)/16-0.5:
            for dx in (np.arange(16)+0.5)/16-0.5:
                coverage += inside(xx+dx, yy+dy)/256
        reference[ys:ys+size, xs:xs+size] = bg+(fg-bg)*coverage
        groups[ys+6:ys+size-6, xs+6:xs+size-6] = {"edge": 0, "line": 1, "circle": 2}[kind]
    # A nonzero background exercises luminance reduction without alpha luma.
    return pixels, reference, groups


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-directory", type=Path, required=True)
    args = parser.parse_args()
    args.output_directory.mkdir(parents=True, exist_ok=True)
    ctx = moderngl.create_standalone_context(require=460)
    pixels, reference, groups = fixtures()
    height, width = pixels.shape
    rgba = np.repeat(pixels[..., None], 4, axis=2)
    rgba[..., 3] = 1
    texture = ctx.texture((width, height), 4, rgba.tobytes(), dtype="f4")
    texture.filter = (moderngl.LINEAR, moderngl.LINEAR)
    texture.repeat_x = texture.repeat_y = False
    texture.use(0)
    target = ctx.texture((width, height), 4, dtype="f4")
    framebuffer = ctx.framebuffer(color_attachments=[target])
    framebuffer.use()
    ctx.viewport = (0, 0, width, height)
    params = ctx.buffer(struct.pack("16f", 0, 0, width, height, 0, 0, width, height,
                                    1/width, 1/height, 0, 0, .5, .125, .0312, 0))
    params.bind_to_uniform_block(0)

    def draw(code):
        program = ctx.program(vertex_shader=VERTEX, fragment_shader=code)
        vao = ctx.vertex_array(program, [])
        vao.render(vertices=3)
        output = np.frombuffer(framebuffer.read(components=4, dtype="f4"), "f4").reshape(height, width, 4).copy()
        assert np.isfinite(output).all() and np.all(output[..., 3] == 1)
        vao.release()
        program.release()
        return output[..., 0]

    results = []
    baseline = draw(compact_source())
    baseline_error = [(baseline[groups == g]-reference[groups == g])**2 for g in range(3)]
    for radius in (.5, .625, .75, .875, 1.0, 1.125):
        for span in (4., 6., 8.):
            for reduction in (4., 8., 16.):
                output = draw(compact_source(radius, span, reduction))
                mse = [float(np.mean((output[groups == g]-reference[groups == g])**2)) for g in range(3)]
                ratio = [m / float(np.mean(b)) for m, b in zip(mse, baseline_error)]
                results.append({"radius": radius, "span": span, "reduction": reduction,
                                "mse": mse, "relative_mse": ratio, "mean_relative_mse": float(np.mean(ratio))})
    results.sort(key=lambda r: r["mean_relative_mse"])
    best = results[0]
    candidate = draw(compact_source(best["radius"], best["span"], best["reduction"]))
    # Select the candidate with unchanged early-exit classification, regardless
    # of whether a different detection radius scores better in this fixture.
    selected = next(r for r in results if r["radius"] == 1.0)
    assert selected["span"] == 4.0 and selected["reduction"] == 4.0
    tight = draw((ROOT / "switch/shaders/fxaa_tight_fsh.glsl").read_text())
    assert np.array_equal(tight, draw(compact_source(1.0, 4.0, 4.0)))
    for name, data in (("point-sampled-input", pixels), ("coverage-reference", reference),
                       ("fxaa-early", baseline), ("best-compact", candidate), ("fxaa-tight", tight)):
        Image.fromarray(np.uint8(np.clip(data, 0, 1)*255)).save(args.output_directory / f"{name}.png")
    holdout, holdout_reference, holdout_groups = fixtures(True)
    assert holdout.shape == pixels.shape
    rgba[..., :3] = holdout[..., None]
    texture.write(rgba.tobytes())
    holdout_early = draw(compact_source())
    holdout_tight = draw((ROOT / "switch/shaders/fxaa_tight_fsh.glsl").read_text())
    holdout_ratios = []
    for g in range(3):
        mask = holdout_groups == g
        holdout_ratios.append(float(np.mean((holdout_tight[mask]-holdout_reference[mask])**2)
                                    /np.mean((holdout_early[mask]-holdout_reference[mask])**2)))
    source = ROOT / "switch/shaders/fxaa_early_fsh.glsl"
    report = {"scope": "Synthetic host quality only; no Switch timing or gameplay quality claim",
              "reference": "16x16 integrated coverage of opaque edges, thin lines and circles",
              "groups": ["edge", "line", "circle"], "renderer": ctx.info["GL_RENDERER"],
              "baseline_shader_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
              "maximum_texture_fetches": 9, "flat_region_texture_fetches": 5,
              "extra_passes": 0, "extra_images": 0, "results": results,
              "selected_unchanged_classifier": selected,
              "holdout_relative_mse": holdout_ratios,
              "holdout": "Unseen angles, phases, line widths, circle radii and brightness/polarity"}
    (args.output_directory / "comparison.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps({"best": best, "selected_unchanged_classifier": selected,
                      "holdout_relative_mse": holdout_ratios}, indent=2))


if __name__ == "__main__":
    main()
