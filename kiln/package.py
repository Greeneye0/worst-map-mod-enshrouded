"""Build a Kiln import from the standard release, preserving the curated map data list."""
import json
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent.parent
version = json.loads((root / "mod.json").read_text())["version"]
standard = root / "dist" / f"The-Worst-Map-Mod-{version}.zip"
controls = root / "dist" / f"Worst-Map-Kiln-Controls-{version}.zip"
bundle = root / "dist" / f"The-Worst-Map-Mod-Kiln-{version}.zip"
prefix = "greeneye/unlock-map-markers/"
with ZipFile(standard) as base, ZipFile(controls) as companion, ZipFile(
    bundle.with_suffix(".tmp"), "w", ZIP_DEFLATED, compresslevel=1
) as out:
    for name in ("README.txt", "LICENSE"):
        out.writestr(name, base.read(name))
    for name in base.namelist():
        if name.startswith(prefix):
            out.writestr(name, base.read(name))
    if prefix+"mod-icon.png" not in base.namelist():
        out.writestr(prefix+"mod-icon.png", companion.read("mod-icon.png"))
    for name in ("WorstMapControls.dll", "kiln.mod.json", "mod-icon.png"):
        out.writestr("kiln/mods/worst-map-controls/" + name, companion.read(name))
with ZipFile(bundle.with_suffix(".tmp")) as check:
    assert check.testzip() is None
    assert check.read(prefix+"ping_surface.bin") == (root/"data/ping_surface.bin").read_bytes()
    assert check.read(prefix+"unlock-map-markers.dll") == (root/"bin/loader/unlock-map-markers.dll").read_bytes()
    for manifest in [prefix+"mod.json", "kiln/mods/worst-map-controls/kiln.mod.json"]:
        assert check.read(str(Path(manifest).with_name("mod-icon.png").as_posix())) == (root/"build/kiln-controls/mod-icon.png").read_bytes()
        assert json.loads(check.read(manifest))["version"] == version
bundle.with_suffix(".tmp").replace(bundle)
print(bundle)

