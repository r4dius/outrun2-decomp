"""Verify the evidence receipt before promoting a rendering candidate."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

REQUIRED_SWITCH = {
    "intro", "bloom", "shadows", "asset_swap", "capture", "panel", "transition"
}


def validate(receipt, base):
    errors = []

    def verify(item, label):
        path = Path(item.get("path", ""))
        if not path.is_absolute():
            path = base / path
        expected = item.get("sha256", "")
        if len(expected) != 64 or not path.is_file():
            errors.append(f"{label}: missing file or SHA256")
            return
        with path.open("rb") as source:
            actual = hashlib.file_digest(source, "sha256").hexdigest()
        if actual != expected:
            errors.append(f"{label}: SHA256 differs from the tested file")

    artifact = receipt.get("artifact", {})
    if receipt.get("build_kind", "normal") != "normal":
        errors.append("diagnostic builds cannot be promoted to a normal rendering reference")
    verify(artifact, "binary")
    if not receipt.get("build_id"):
        errors.append("matching symbol build ID is required")
    sources = receipt.get("sources", [])
    if not sources:
        errors.append("touched source hashes are required")
    for source in sources:
        verify(source, "source")
    if receipt.get("platform") != "switch":
        errors.append("this receipt checker currently defines the Switch matrix only")
    scenarios = receipt.get("scenarios", {})
    for name in sorted(REQUIRED_SWITCH):
        result = scenarios.get(name, {})
        if result.get("status") != "pass":
            errors.append(f"{name}: {result.get('status', 'missing')}")
            continue
        if result.get("binary_sha256") != artifact.get("sha256"):
            errors.append(f"{name}: result belongs to another binary")
        evidence = result.get("evidence", [])
        if not evidence:
            errors.append(f"{name}: evidence is required")
        for item in evidence:
            verify(item, f"{name} evidence")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("receipt", type=Path)
    args = parser.parse_args()
    try:
        errors = validate(json.loads(args.receipt.read_text(encoding="utf-8")), args.receipt.resolve().parent)
    except (OSError, ValueError, TypeError) as error:
        print(f"Invalid rendering receipt: {error}", file=sys.stderr)
        return 1
    if errors:
        print("Not eligible for validated-reference promotion:", file=sys.stderr)
        for error in errors:
            print(f"- {error}", file=sys.stderr)
        return 1
    print("Binary, sources and required scenario evidence match the validated receipt.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
