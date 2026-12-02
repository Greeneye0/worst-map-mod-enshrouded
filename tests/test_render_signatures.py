"""Regression: each native terrain/opacity lookup must resolve exactly once.
Run with python tests/test_render_signatures.py [game.exe ...].
The former PopUiClipRect signature matched an inline copy as well as the function.
"""
from pathlib import Path
import re
import sys

source = (Path(__file__).resolve().parents[1] / "src/map_key_panel.cpp").read_text(encoding="utf-8")
names = "DrawWorldMapCanvas|GetUiDrawList|PushUiClipRect|PopUiClipRect|PushUiOpacity|PopUiOpacity"
sites = re.findall(r'uint8_t\* (fn(?:' + names + r')) = FindUnique\("([^"]+)"\)', source)
assert len(sites) == 6, "Missing render signature coverage"
hint_source = (Path(__file__).resolve().parents[1] / "src/map_hints.inl").read_text(encoding="utf-8")
hint_sites = re.findall(r'auto\* (bar|one) = FindUnique\("([^"]+)"\)', hint_source)
assert len(hint_sites) == 2, "Missing native hint signature coverage"
sites += hint_sites
paths = sys.argv[1:] or [
    r"C:\temp\enshrouded-re\bin\enshrouded.exe",
    r"C:\Program Files (x86)\Steam\steamapps\common\Enshrouded\enshrouded.exe",
]
for path in paths:
    data = Path(path).read_bytes()
    for name, signature in sites:
        pattern = b"".join(b"." if byte == "??" else re.escape(bytes.fromhex(byte)) for byte in signature.split())
        matches = list(re.finditer(pattern, data, re.DOTALL))
        assert len(matches) == 1, f"{path}: {name}: expected 1 match, found {len(matches)}"
        if name == "one":
            # The entry renderer selects the supplied UiText with cmp [rdi+flag], bl;
            # je +12; movups [rbp-0x18], xmm4; mov [rbp-0x41], bl; movsd [rbp-8], xmm5.
            # Updating the entry stride alone left our flag at the old +0x1b.
            entry = data[matches[0].start():matches[0].start() + 0x300]
            flags = re.findall(rb"\x38\x5f(.)\x74\x0c\x0f\x11\x65\xe8\x88\x5d\xbf\xf2\x0f\x11\x6d\xf8", entry, re.DOTALL)
            assert len(flags) == 1, f"{path}: hint text flag instruction not found uniquely"
            writes = re.findall(r"e\[(0x[0-9a-f]+)\] = 1;", hint_source)
            assert len(writes) == 1 and int(writes[0], 16) == flags[0][0], (
                f"{path}: custom hint text flag {writes} differs from renderer +{flags[0][0]:#x}"
            )
    print(f"PASS: all {len(sites)} render/hint signatures unique and custom hint text flag matches in {path}")
