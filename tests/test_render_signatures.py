"""Regression: each native terrain/opacity lookup must resolve exactly once.
Run with python tests/test_render_signatures.py [game.exe ...].
The former PopUiClipRect signature matched an inline copy as well as the function.
"""
from pathlib import Path
import re
import sys

source = (Path(__file__).resolve().parents[1] / "src/layout_table.cpp").read_text(encoding="utf-8")
names = (
    "kDrawWorldMapCanvas|kGetUiDrawList|kPushClip|kPopClip|"
    "kPushOpacity|kPopOpacity|kHintBar|kHintEntryBody"
)
sites = []
for m in re.finditer(r'constexpr char (' + names + r')\[\]\s*=\s*((?:"[^"]*"\s*)+);', source):
    sig = "".join(re.findall(r'"([^"]*)"', m.group(2)))
    sites.append((m.group(1), sig))
assert len(sites) == 8, f"Missing render/hint signature coverage: got {len(sites)}"
paths = sys.argv[1:] or [
    p for p in [
        r"C:\temp\enshrouded-re\bin\enshrouded.exe",
        r"C:\Program Files (x86)\Steam\steamapps\common\Enshrouded\enshrouded.exe",
    ] if Path(p).exists()
]
assert paths, "No enshrouded.exe binary found to check"
for path in paths:
    data = Path(path).read_bytes()
    for name, signature in sites:
        pattern = b"".join(b"." if byte == "??" else re.escape(bytes.fromhex(byte)) for byte in signature.split())
        matches = list(re.finditer(pattern, data, re.DOTALL))
        assert len(matches) == 1, f"{path}: {name}: expected 1 match, found {len(matches)}"
    print(f"PASS: all {len(sites)} render/hint signatures unique in {path}")
