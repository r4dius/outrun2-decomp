# FXAA 3.11 source

`Fxaa3_11.h` is retained byte-for-byte from the Intel CMAA2 sample:

- Repository: https://github.com/GameTechDev/CMAA2
- Commit: `071c6b0857559f4e36f614362e6d2aab1b61938a`
- Path: `Projects/CMAA2/FXAA/Fxaa3_11.h`
- SHA256: `4834fada78774fc55726adeb717c53ca7324b66820df08ef773515cafb148aef`
- License: NVIDIA three-clause BSD, included in the header and the root notices.

The sample's separate-luminance extension is disabled. The generator in
`tools/generate_switch_fxaa_quality.py` checks the upstream hash and emits the
two self-contained GLSL files consumed by uam. It adapts the luminance function
and its two direct center-alpha reads to compute the same weighted RGB luma
from existing LDR samples. Alpha is not a luminance buffer in this renderer.
It also clamps all search samples to the current source rectangle, including
reduced render scales and aspect bars. These adaptations are explicit and do
not edit the retained upstream header.

The wrapper passes source texel size, runtime subpixel strength, contrast
threshold and dark cutoff. It retains the existing scene/composite pass,
sampler, uniform allocation and pre-HUD placement. No RGBL prepass, history,
motion vectors or additional scene targets are required.

# SMAA and CMAA2

`morphological-sources.json` pins the exact upstream files, URLs, commits and
SHA256 hashes. SMAA is from `iryoku/smaa` at
`71c806a838bdd7d517df19192a20f0c61b3ca29d`; CMAA2 is from `GameTechDev/CMAA2`
at `071c6b0857559f4e36f614362e6d2aab1b61938a`. Upstream files are unchanged.
The SMAA permissive license and CMAA2 Apache 2.0 license are retained beside
the sources and packaged in RomFS with the FXAA notice.

`tools/generate_switch_morphological_aa.py` emits SMAA 1x Medium wrappers using
the upstream GLSL path and unmodified area/search bytes. It translates the
single-sample CMAA2 Medium HLSL through glslang/SPIR-V/spirv-cross. The adaptation
is explicit: RGBA8 output, packed R8_UINT edges, no HDR/sRGB conversion, source
fetches clamped to the compact view boundary, out-of-view candidate/store guards,
list capacities supplied in control words 0..2, and guarded list appends with a
cumulative overflow count in word 13. Inactive diagnostic apostrophes are removed
to accommodate glslang's HLSL preprocessor. Final composition writes opaque
alpha, matching the existing FXAA compositor. Source gamma behavior within the
upstream CMAA2 edge detector is retained; console visual validation is pending.

The ordinary build uses checked-in GLSL; regeneration is an explicit tool step.
`switch/shaders/morphological-generated.json` records generated source hashes.
No temporal state or motion vectors are introduced. Runtime working allocations
are lazy, reflect the actual scene rectangle and are released on mode changes.
