"""Regression: World position reads must follow the game's three coordinate fields.
Run with python tests/test_client_world_layout.py game.exe [game.exe ...].
The December 1 update moved the position by 0x50, not just the later World fields.
"""
from pathlib import Path
import re
import struct
import sys

source = (Path(__file__).resolve().parents[1] / "src/map_key_panel.cpp").read_text(encoding="utf-8")
reads = re.findall(r"\b(?:clientWorld|cw) \+ (0x2c[0-9a-f]{2})\b", source)
assert len(reads) >= 3, "Missing World position read coverage"
assert len(sys.argv) > 1, "Pass the supported client executable as an argument"
for path in sys.argv[1:]:
    data = Path(path).read_bytes()
    # The constructor zeroes X/Y/Z consecutively, then initializes the scale to 1.
    matches = list(re.finditer(
        rb"\x89\xbb(.{4})\x48\x89\xbb(.{4})\x48\x89\xbb(.{4})"
        rb"\xc7\x83(.{4})\x00\x00\x80\x3f", data, re.DOTALL
    ))
    assert len(matches) == 1, f"{path}: World position initializer not found uniquely"
    xyz = [struct.unpack("<I", matches[0][i])[0] for i in (1, 2, 3)]
    assert xyz == [xyz[0], xyz[0] + 8, xyz[0] + 16], f"{path}: unexpected coordinate stride {xyz}"
    stale = [offset for offset in reads if int(offset, 16) not in xyz]
    assert not stale, f"{path}: stale World position reads {stale}; game uses {[hex(x) for x in xyz]}"
    print(f"PASS: all {len(reads)} World position reads use the game's {[hex(x) for x in xyz]} in {path}")
