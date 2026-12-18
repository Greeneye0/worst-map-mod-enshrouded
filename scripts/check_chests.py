"""Release gate. Check the exact DLL or ZIP against the installed game."""
import os
from pathlib import Path
import subprocess
import sys

def check(artifact):
    audit=Path(os.environ.get("ENSHROUDED_PATCHCHECK", Path.home()/"EnshroudedMods/tools/patchcheck"))/"map_data.py"
    if not audit.is_file():
        raise SystemExit("Release blocked. Set ENSHROUDED_PATCHCHECK to the patchcheck tools directory.")
    result=subprocess.run([sys.executable, audit, "--chests-only", "--artifact", Path(artifact).resolve(),
                    "--src",Path(__file__).resolve().parents[1]/"src"])
    if result.returncode: raise SystemExit(result.returncode)

if __name__=="__main__":
    check(sys.argv[1])
