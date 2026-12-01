"""Derive a Switch-only early-test fallback from the shared FFP shader."""
from pathlib import Path
import re
import sys


def generate(source):
    alpha = re.compile(r"    if\(alpha_test\.x!=0\.0\)\{.*?        if\(!pass\)discard;\}\n", re.S)
    result, count = alpha.subn("", source)
    if count != 1 or result.count("#version 460") != 1:
        raise ValueError("Expected exactly one retained FFP alpha-test block and version")
    return result.replace("#version 460", "#version 460\nlayout(early_fragment_tests) in;", 1)


if __name__ == "__main__":
    source, destination = map(Path, sys.argv[1:])
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(generate(source.read_text()))
