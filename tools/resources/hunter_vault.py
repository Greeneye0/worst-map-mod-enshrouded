"""Run after prep.py and scan_world.py in tools/resources. Pass --bake to render."""
from pathlib import Path
import pickle, subprocess, sys
import numpy as np
from scipy.spatial import cKDTree
from scipy.sparse.csgraph import connected_components
from levels import Halls
from site_bake import rebuild

# A stale world index silently returns empty tiles after game updates.
from vox import tile
for tx in (32,33):
    if not tile(6,tx,14):
        raise RuntimeError('Missing Hunter Vault terrain. Refresh world.bin with prep.py before baking.')
H = Halls()
source, beacons, name = H.caves[29]
assert name == 'AncientDungeon_03_Hunter'
spawn = pickle.load(open('spawns.pkl','rb'))
pin, = [p for (_,n),ps in spawn.items() if n=='8kMapLabel_'+name for p in ps]
# Include the open approach, the upper temple and its covered chambers.
subprocess.run([sys.executable,'scan_vault.py','hunter','4060','1780','4350','1940','800','900','open'],check=True)
scan = np.load('vault_hunter_floors.npy')
old = np.load(source)
# Keep the surveyed cave and follow masonry with a narrow margin for
# broken floors and grassy paths. Exclude detached ruins to the west.
built = scan[scan[:,3]==2,:3]
near = cKDTree(built).query(scan[:,:3])[0] <= 3
cells = np.vstack((old,scan[near,:5]))
cells = cells[np.unique(cells[:,:3],axis=0,return_index=True)[1]]
tree = cKDTree(cells[:,:3])
graph = tree.sparse_distance_matrix(tree,4,output_type='coo_matrix')
_,cc = connected_components(graph,directed=False)
anchors = [[x,z,y] for (_,n),ps in spawn.items() if n.startswith(('LootChest_', 'Prop_Door_'))
           for x,y,z in ps if 4120<x<4335 and 1800<z<1922 and 817<y<890]
dist,idx = tree.query(anchors)
keep = np.r_[tree.query(old[:,:3])[1],idx[dist<3]]
cells = cells[np.isin(cc,cc[keep])]
x,z,y = cells[:,:3].T
# Separate the entrance storey and high galleries from the lava hall.
levels = np.searchsorted([859,872],y,side='right')
for px,pz,py,i in [(4322,1855,850,0),(4312,1869,851,0),(4161,1855,830,0),
                   (4318,1855,864,1),(4306,1855,884,2)]:
    assert np.min(np.linalg.norm(cells[levels==i,:3]-[px,pz,py],axis=1)) < 3,(px,pz,py)
assert x.min()>=4099 and x.max()<4349 and y.min()>783
rebuild(H,{49:(cells,levels,pin,None)},Path('../../build/hunter'),H.nb)

# Preserve existing trap indices and the parallel spike wiring table.
import struct
data = Path('../../data/traps.bin').read_bytes()
magic,n = struct.unpack_from('<4sI',data)
end = 8+24*n
tag,ns = struct.unpack_from('<4sI',data,end)
assert magic==b'TRP1' and tag==b'SRC1' and len(data)==end+8+12*ns+4*n
records = set(struct.iter_unpack('<B3x3f8x',data[8:end]))
# The Hunter complex is a cave in the level index, so make_traps.py's
# vault_v0? scan misses the doors on all three storeys.
add = []
for (_,nm),ps in sorted(spawn.items(),key=lambda item:item[0][1]):
    if nm.startswith(('Prop_Door_Large_Ancient','Prop_Door_Small_Ancient','Prop_Door_Huge_Ancient')):
        kind = 5
    elif nm == 'Prop_Logic_Button02_Indicator':
        kind = 11
    else:
        continue
    for x,y,z in ps:
        if not (4120<x<4335 and 1800<z<1922 and 817<y<890): continue
        rec = struct.pack('<BB2x5f',kind,int(kind==5 and 'Logic' in nm),x,y,z,x,z)
        key = struct.unpack('<B3x3f8x',rec)
        if key not in records:
            records.add(key)
            add.append(rec)
assert (5,4301.5,850,1869) in records and (5,4301.25,850,1840) in records
Path('../../build/hunter/traps.bin').write_bytes(struct.pack('<4sI',magic,n+len(add))+
    data[8:end]+b''.join(add)+data[end:]+bytes([255])*4*len(add))
