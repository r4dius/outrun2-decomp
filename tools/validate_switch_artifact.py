"""Check a normal NRO's symbols, test-handler exclusions and complete RomFS."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import struct
import subprocess


def digest(data):
    return hashlib.sha256(data).hexdigest()


def romfs_files(data):
    header = struct.unpack_from("<10Q", data)
    assert header[0] == 0x50, "Unexpected RomFS header"
    directories, files, payload = header[3], header[7], header[9]
    result = {}
    visited = set()

    def directory(offset, prefix):
        assert offset not in visited, "Cyclic directory table"
        visited.add(offset)
        _, _, child, file, _, size = struct.unpack_from("<6I", data, directories + offset)
        name = data[directories + offset + 24:directories + offset + 24 + size].decode("utf-8")
        path = prefix + (name + "/" if name else "")
        seen = set()
        while file != 0xFFFFFFFF:
            assert file not in seen, "Cyclic file table"
            seen.add(file)
            parent, following, start, length, _, size = struct.unpack_from("<IIQQII", data, files + file)
            assert parent == offset and payload + start + length <= len(data), "Invalid file extent"
            name = data[files + file + 32:files + file + 32 + size].decode("utf-8")
            assert path + name not in result, "Duplicate file"
            result[path + name] = digest(data[payload + start:payload + start + length])
            file = following
        seen = set()
        while child != 0xFFFFFFFF:
            assert child not in seen, "Cyclic sibling table"
            seen.add(child)
            directory(child, path)
            child = struct.unpack_from("<I", data, directories + child + 4)[0]

    directory(0, "")
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("nro", type=Path)
    parser.add_argument("elf", type=Path)
    parser.add_argument("romfs", type=Path)
    parser.add_argument("--readelf", default="aarch64-none-elf-readelf")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    data = args.nro.read_bytes()
    assert data[0x10:0x14] == b"NRO0", "Not an NRO"
    size = struct.unpack_from("<I", data, 0x18)[0]
    assert data[size:size + 4] == b"ASET", "Missing asset header"
    offset, length = struct.unpack_from("<QQ", data, size + 40)
    assert size + offset + length == len(data), "Incomplete/trailing asset data"
    embedded = romfs_files(data[size + offset:size + offset + length])
    expected = {p.relative_to(args.romfs).as_posix(): digest(p.read_bytes())
                for p in args.romfs.rglob("*") if p.is_file()}
    assert embedded == expected, "Embedded RomFS differs from the packaged files"
    notes = subprocess.check_output([args.readelf, "-n", str(args.elf)], text=True)
    build_id = re.search(r"Build ID: (\w+)", notes)[1]
    assert data[0x40:0x60].startswith(bytes.fromhex(build_id)), "ELF and NRO build IDs differ"
    forbidden = ["--test-script=", "--test-particle-mode=", "--test-gpu-phases="]
    assert not any(s.encode() in data for s in forbidden), "Test handler in normal NRO"
    result = {"nro_sha256": digest(data), "build_id": build_id,
              "elf_sha256": digest(args.elf.read_bytes()), "romfs_files": len(embedded),
              "romfs_hashes_match": True, "forbidden_test_handlers_absent": forbidden,
              "scope": "Artifact integrity only; no physical-console validation"}
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
