"""Verify the Switch FFP no-discard fallback without changing colour computation."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import shutil
import subprocess
from generate_switch_ffp_early import generate


def run(args):
    return subprocess.check_output([str(a) for a in args], stderr=subprocess.STDOUT, text=True)


def without_alpha_block(text):
    match = re.search(r"\bif\s*\(\s*alpha_test\s*\.\s*x", text)
    if not match:
        raise ValueError("Alpha-test block is missing from the legacy shader")
    start = match.start()
    begin = text.index("{", start)
    depth = 1
    end = begin + 1
    while depth:
        depth += (text[end] == "{") - (text[end] == "}")
        end += 1
    return text[:start] + text[end:]


def normalized(text):
    text = re.sub(r"layout\s*\(\s*early_fragment_tests\s*\)\s*in\s*;", "", text)
    return re.sub(r"\s+", "", text)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=Path)
    parser.add_argument("--uam", default="uam")
    parser.add_argument("--glslang", default="glslangValidator")
    parser.add_argument("--spirv-val", default="spirv-val")
    parser.add_argument("--spirv-dis", default="spirv-dis")
    parser.add_argument("--install", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    result = {"scope": "Shader structure and compiler validation; no physical-console speedup claim", "shaders": {}}
    install_paths = []
    for name in ("pc_ffp", "pc_ffp_vsin"):
        source = root / "switch/shaders" / (name + "_fsh.glsl")
        original = source.read_text()
        variants = {}
        preprocessed = {}
        for early in (False, True):
            label = "early" if early else "legacy"
            path = output / (name + "_" + label + ".frag")
            text = generate(original) if early else original
            path.write_text(text)
            preprocessed[label] = run([args.glslang, "-E", "-S", "frag", path])
            module = path.with_suffix(".dksh")
            tgsi = path.with_suffix(".tgsi")
            run([args.uam, "-s", "frag", "-o", module, "-t", tgsi, path])
            spirv = path.with_suffix(".spv")
            run([args.glslang, "-G", "-S", "frag", "--auto-map-bindings", "--auto-map-locations", "-o", spirv, path])
            run([args.spirv_val, "--target-env", "opengl4.5", spirv])
            assembly = run([args.spirv_dis, spirv])
            path.with_suffix(".spvasm").write_text(assembly)
            kills = len(re.findall(r"\bOpKill\b", assembly))
            forced_early = "EarlyFragmentTests" in assembly
            assert kills == (0 if early else 1), (name, label, kills)
            assert forced_early == early, (name, label, forced_early)
            variants[label] = {"bytes": module.stat().st_size, "sha256": hashlib.sha256(module.read_bytes()).hexdigest(),
                               "spirv_kills": kills, "early_fragment_tests": forced_early}
            if early and args.install:
                install_paths.append((module, root / "switch/romfs/shaders" / (name + "_nd_fsh.dksh")))
        assert normalized(without_alpha_block(preprocessed["legacy"])) == normalized(preprocessed["early"]), name
        deployed = root / "switch/romfs/shaders" / (name + "_fsh.dksh")
        variants["legacy_module_unchanged"] = hashlib.sha256(deployed.read_bytes()).hexdigest() == variants["legacy"]["sha256"]
        variants["colour_and_fog_source_unchanged"] = True
        variants["source_sha256"] = hashlib.sha256(source.read_bytes()).hexdigest()
        result["shaders"][name] = variants
    for source, destination in install_paths:
        shutil.copy2(source, destination)
    (output / "validation.json").write_text(json.dumps(result, indent=2))
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
