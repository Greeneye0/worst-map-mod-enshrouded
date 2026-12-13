"""Run after make_traps.py and dungeon updates, from tools/resources.
Add fixed rail placements on interior floors to the existing TRP1 overlay.
The markers describe the track, not a moving pillar's current position.
"""
import pickle
import struct
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree

data = Path('../../data')
out = Path('../../build/rails')
out.mkdir(parents=True, exist_ok=True)
halls = (data/'halls.bin').read_bytes()
z0, rows, runs, nd, nb = struct.unpack_from('<5I', halls, 4)
assert halls[:4] == b'HAL4'
at = 1048 + nd*32 + nb*12
row = np.frombuffer(halls, '<u4', rows+1, at)
at += row.nbytes
spans = np.frombuffer(halls, '<u2', runs*3, at).reshape(-1,3)
ids = np.frombuffer(halls, 'u1', runs, at+spans.nbytes)
# Only interiors added after the halls, vaults and spires, excluding Sky Isles.
interiors = [d for d in range(19,nd) if not halls[1048+32*d+31]]
keep = np.isin(ids, interiors)
z = np.repeat(np.arange(z0,z0+rows),np.diff(row))[keep]
x,length,yk = spans[keep].astype(int).T
dx = np.arange(length.sum()) - np.repeat(length.cumsum()-length,length)
xyz = np.repeat(np.column_stack((x,yk&4095,z)),length,axis=0)
xyz[:,0] += dx
tree = cKDTree(xyz + [.5,0,.5])
spawns = pickle.loads(Path('spawns.pkl').read_bytes())
rails = {tuple(np.float32(p)) for (_,name),ps in spawns.items()
         if name.startswith('Prop_Trap_Rail_') for p in ps}
# Allow the half-cell offset at wall edges and steps.
points = sorted(p for p in rails if tree.query(p)[0] <= 2)
base = (data/'traps.bin').read_bytes()
magic,n = struct.unpack_from('<4sI',base)
end = 8+n*24
tag,ns = struct.unpack_from('<4sI',base,end)
assert magic==b'TRP1' and tag==b'SRC1' and len(base)==end+8+12*ns+4*n
existing = {(x,y,z) for kind,x,y,z,_,_ in struct.iter_unpack('<B3x5f',base[8:end]) if kind==4}
extra = [p for p in points if p not in existing]
new = b''.join(struct.pack('<B3x5f',4,x,y,z,x,z) for x,y,z in extra)
result = magic+struct.pack('<I',n+len(extra))+base[8:end]+new+base[end:]+b'\xff'*4*len(extra)
# Both sides of the Night Sanctum corridor, floor 3.
corridor = {p for p in rails if 6676<=p[0]<=6684 and abs(p[1]-780)<1 and 1166<=p[2]<=1184}
assert corridor and corridor <= set(points)
print(len(points),'interior rails,',len(extra),'added,',len(corridor),'in the reported corridor')
(out/'traps.bin').write_bytes(result)
