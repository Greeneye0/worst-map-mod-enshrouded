"""Regression: every read of your position in clientWorld uses the game's x / y / z fields.
Run with python tests/test_client_world_layout.py [game.exe ...].
The game update of 2026-12-01 moved them by 0x50 (0x2c18 -> 0x2c68) without changing a signature, and the minimap
centred itself on the world's edge.
"""
from pathlib import Path
import re
import struct
import sys

source = (Path(__file__).resolve().parents[1] / "src/map_key_panel.cpp").read_text(encoding="utf-8")
reads = {int(v, 16) for v in re.findall(r"\b(?:clientWorld|cw) \+ (0x2c[0-9a-f]{2})\b", source)}
assert len(reads) >= 3, "Missing clientWorld position read coverage"
paths = sys.argv[1:] or [
    r"C:\temp\enshrouded-re\bin\enshrouded.exe",
    r"C:\Program Files (x86)\Steam\steamapps\common\Enshrouded\enshrouded.exe",
]
for path in paths:
    data = Path(path).read_bytes()
    # clientWorld's constructor: x, y, z (int64 32.32) zeroed one after the other, then a scale set to 1.0f
    matches = list(re.finditer(rb"\x89\xbb(.{4})\x48\x89\xbb(.{4})\x48\x89\xbb(.{4})\xc7\x83.{4}\x00\x00\x80\x3f",
                               data, re.DOTALL))
    assert len(matches) == 1, f"{path}: clientWorld position initializer: expected 1 match, found {len(matches)}"
    xyz = [struct.unpack("<I", matches[0].group(i))[0] for i in (1, 2, 3)]
    assert xyz[1] == xyz[0] + 8 and xyz[2] == xyz[0] + 16, f"{path}: unexpected position fields {[hex(v) for v in xyz]}"
    stale = sorted(hex(v) for v in reads - set(xyz))
    assert not stale, f"{path}: clientWorld reads {stale} are not the game's position {[hex(v) for v in xyz]}"
    print(f"PASS: clientWorld position reads use the game's {[hex(v) for v in xyz]} in {path}")
