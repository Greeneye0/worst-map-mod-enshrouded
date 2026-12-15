"""Run after make_traps.py and dungeon updates, from tools/resources.
Add switches, rail, fireball, electric and spike plate placements on interior floors to the existing TRP1 overlay.
The markers describe the track, not a moving pillar's current position.
"""
import pickle
import struct
from pathlib import Path
from collections import defaultdict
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
# Horizontal spike rollers run on vertical rails. Their end stops alone
# leave the dangerous space across the passage looking clear. Match both
# supports at the same height and project the span onto its lowest stop.
stops = defaultdict(set)
for (_,name),ps in spawns.items():
    if name.startswith('Prop_Trap_Rail_End'):
        for x,y,z in ps:
            stops[round(x,2),round(z,2)].add(round(y,2))
rollers = set()
for (_,name),ps in spawns.items():
    if name not in ('Animated_Pilars_Horizontal_6m','Animated_Pilars_Horizontal_8m'):
        continue
    radius = 3 if name.endswith('6m') else 4
    for x,y,z in ps:
        for dx,dz in ((1,0),(0,1)):
            ends = [stops[round(x+i*dx,2),round(z+i*dz,2)] for i in (-radius,radius)]
            heights = [h for h in ends[0] & ends[1] if abs(h-y)<=5]
            if not heights: continue
            low = min(heights)
            if tree.query((x,low,z))[0] > 2: continue
            rollers.add((x,low,z,dx,dz,radius))
bars = {tuple(np.float32((x+i*dx,y,z+i*dz))) for x,y,z,dx,dz,r in rollers
        for i in range(1-r,r)}
# Two perpendicular spans at the turn on Night Sanctum floor 3.
assert all((6660.5,781,1151+i) in bars and (6656+i,781,1155.5) in bars for i in range(-3,4))
print(len(rollers),'roller spans,',len(bars),'interior points')
points = sorted(set(points) | bars)
base = (data/'traps.bin').read_bytes()
magic,n = struct.unpack_from('<4sI',base)
end = 8+n*24
tag,ns = struct.unpack_from('<4sI',base,end)
assert magic==b'TRP1' and tag==b'SRC1' and len(base)==end+8+12*ns+4*n
existing = {(x,y,z) for kind,x,y,z,_,_ in struct.iter_unpack('<B3x5f',base[8:end]) if kind==4}
extra = [p for p in points if p not in existing]
# Keep existing trap indices and switch links stable. Append only new records.
records = [(4,0,x,y,z,x,z) for x,y,z in extra]
known = {(k,x,y,z) for k,x,y,z,_,_ in struct.iter_unpack('<B3x5f',base[8:end])}
cells = defaultdict(list)
for x,y,z in xyz.tolist():
    cells[x,z].append(y)

def lane(x,y,z):
    # Trace through occupied columns on this storey. Wall placements can
    # lie just inside the floor, so favour a solid back over a long tangent.
    candidates = []
    for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
        def floor(i):
            return any(abs(h-y)<=3 for h in cells.get((int(x+i*dx),int(z+i*dz)),()))
        run = 0
        while run<60 and floor(run+1.5):
            run += 1
        if run:
            candidates.append((not floor(-1.5),run,dx,dz))
    if not candidates: return None
    _,run,dx,dz = max(candidates)
    return x+(run+1)*dx,z+(run+1)*dz

types = {'Trap_Ground_Spike':1, 'Trap_Wall_Magmaball_A':2,
         'Trap_Wall_Electro':3, 'Trap_Wall_Electro_Slow':3,
         'Trap_Wall_Electro_AlwaysOn':3, 'Trap_Wall_Beam_Ancients':3}
for (_,name),ps in spawns.items():
    if name.startswith(('Prop_Logic_Button01','Prop_Logic_Button02','Prop_Logic_Button03','Prop_Logic_Lever')):
        kind = 11
    elif name.startswith(('Base_Logic_PressurePlate','Prop_Logic_PressurePlate','Prop_Logic_Pressureplate')):
        kind = 10
    elif name.startswith('Prop_Logic_Shootable'):
        kind = 12
    elif name in types:
        kind = types[name]
    else: continue
    for p in ps:
        x,y,z = map(float,np.float32(p))
        if (kind,x,y,z) in known or tree.query(p)[0]>(3 if kind==11 else 2): continue
        target = (x,z) if kind not in (2,3) else lane(x,y,z)
        if target is None: continue
        flag = 2 if 'AlwaysOn' in name or 'Beam' in name else 0
        records.append((kind,flag,x,y,z,*target))
        known.add((kind,x,y,z))

# The wall button beyond the two moving pillars in the Night Sanctum.
assert (11,4605.5,748.25,2698.0) in known
# Match the original generator's SRC1 links for switch-controlled plates.
wiring = pickle.loads(Path('wiring.pkl').read_bytes())
def key(p): return tuple(round(v,1) for v in p)
receivers = {key(o[1:4]):o[5] for o in wiring}
senders = defaultdict(list)
for o in wiring:
    for sig in o[4]: senders[sig].append(o)
def roots(sig,seen=()):
    if sig in seen: return
    for o in senders[sig]:
        if o[5]:
            for parent in o[5]: yield from roots(parent,seen+(sig,))
        else: yield key(o[1:4])

offset = end+8+12*ns
sources = [key(p) for p in struct.iter_unpack('<3f',base[end+8:offset])]
links = bytearray(base[offset:])
for k,_,x,y,z,_,_ in records:
    indices = []
    if k==1:
        for sig in receivers.get(key((x,y,z)),()):
            for source in roots(sig):
                if source not in sources: sources.append(source)
                idx = sources.index(source)
                if idx not in indices: indices.append(idx)
    links.extend(struct.pack('<2H',*(indices+[65535,65535])[:2]))
new = b''.join(struct.pack('<BB2x5f',*r) for r in records)
result = (magic+struct.pack('<I',n+len(records))+base[8:end]+new+
          tag+struct.pack('<I',len(sources))+base[end+8:offset]+
          b''.join(struct.pack('<3f',*p) for p in sources[ns:])+links)
assert len(result)==16+28*(n+len(records))+12*len(sources)
# Recover horizontal 4 m sections from the spacing between piece centres.
# A neighbouring 1 m piece is 2.5 m away, another long piece is 4 m away.
longs = {tuple(np.float32(p)) for (_,name),ps in spawns.items()
         if name.startswith('Prop_Trap_Rail_Straight_4m') for p in ps}
def axis(p):
    x,y,z = p
    for dx,dz in ((1,0),(0,1)):
        if all(any((x+i*dx*r,y,z+i*dz*r) in group for r,group in ((2.5,rails),(4,longs)))
               for i in (-1,1)):
            return dx,dz
    return 0,0

result = bytearray(result)
# The live horizontal attachment reports its centre. Keep both half-spans
# in the two unused rail bytes so the whole roller can light up together.
spans_by_center = {tuple(np.float32((x,y,z))):(dx*r,dz*r) for x,y,z,dx,dz,r in rollers}
assert len(spans_by_center)==len(rollers)
assert spans_by_center[6680,745,1242.5]==(4,0)
assert all(spans_by_center[x,745,1247]==(0,4) for x in (6675.5,6684.5))
tracks = set()
for j in range(n+len(records)):
    at = 8+j*24
    if result[at]!=4: continue
    p = struct.unpack_from('<3f',result,at+4)
    if p in spans_by_center:
        struct.pack_into('<BB',result,at+2,*spans_by_center[p])
    if p not in longs: continue
    dx,dz = axis(p)
    x,y,z = p
    if dx or dz:
        struct.pack_into('<2f',result,at+16,x+2*dx,z+2*dz)
        tracks.add((x,y,z,dx,dz))
print(len(tracks),'long rails')
assert sum(6653<x<6667 and 1236<z<1250 and y==744 for x,y,z,dx,dz in tracks)==10
all_traps = list(struct.iter_unpack('<B3x5f',result[8:end+len(new)]))
fire = [(x,y,z,ex,ez) for k,x,y,z,ex,ez in all_traps
        if k==2 and 6675<x<6685 and abs(y-744)<1 and 1220<z<1232]
assert len(fire)==4 and all(z==ez and min(x,ex)<6677 and max(x,ex)>6683 for x,y,z,ex,ez in fire),fire
from collections import Counter
print('New trap counts',Counter(r[0] for r in records),'switches',len(sources),'lanes',fire)
# Both sides of the Night Sanctum corridor, floor 3.
corridor = {p for p in rails if 6676<=p[0]<=6684 and abs(p[1]-780)<1 and 1166<=p[2]<=1184}
assert corridor and corridor <= set(points)
print(len(points),'interior rail points,',len(corridor),'in the reported corridor')
(out/'traps.bin').write_bytes(result)
