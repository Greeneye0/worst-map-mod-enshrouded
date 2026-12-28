"""Check the actual release DLL, since the generated header alone can be newer."""
from pathlib import Path
import re
import struct
import sys

root = Path(__file__).resolve().parents[1]
dll = Path(sys.argv[1]) if len(sys.argv) > 1 else root / 'bin/loader/unlock-map-markers.dll'
binary = dll.read_bytes()
header = (root / 'src/ore_deposits.h').read_text(encoding='utf8')
row = int(re.search(r'kCapsulesFirst = ([0-9]+)', header)[1])
# Three placed props and five unique loose slots. Never pin the entire random pool.
sites = {(3669,1696,790), (4781,1298,647), (6203,2506,657), (7816,7919,975),
         (7825,7907,979), (7838,7930,974), (7841,7905,978), (7865,7902,981)}
table = header.split('kOreDeposits[kOreDepositCount] = {')[1].split('};')[0]
entries = [tuple(map(int, line.strip(' {},').split(','))) for line in table.splitlines() if line.strip()]
pins = [entry for entry in entries if entry[0] == row]
assert len(pins) == len(sites) and [entry for entry in entries if entry[0] >= row][:len(pins)] == pins, 'Check capsule count and trailing dedup range'
assert {(x,z,y) for _,x,z,y,_ in pins} == sites, 'Review changes to capsule sites'
assert b''.join(struct.pack('<HhhhH', *entry) for entry in pins) in binary, 'Stale capsule table in DLL'
assert struct.pack('<Q', 0xd8affcb097757598) in binary, 'Missing intact capsule model lookup'
print('PASS: eight distinct hourglass sites and intact model lookup in release DLL')
