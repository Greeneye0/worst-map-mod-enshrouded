"""Rebuild overgrown Night Sanctums from the original cave scans. Run in tools/resources
with the original or already processed HAL4 data, cave trims, levels.py and the volume/detail bake tools.
Output is staged under build/night for validation before copying to data.
"""
from pathlib import Path
import os, pickle, struct, subprocess, sys
import numpy as np
from scipy.ndimage import label
from scipy.spatial import cKDTree
from levels import Halls
from floors import segment, _sheets

out = Path('../../build/night')
detail = out / 'detail'
detail.mkdir(parents=True, exist_ok=True)
H = Halls()
assert H.nd in (135,137)
# On a repeat bake, reuse the start of our appended beacon block.
base_count = H.nb
if H.nd == 137:
    base_count = struct.unpack_from('<I',H.d,H.dAt+32*21+24)[0]
    assert base_count+10 == H.nb and H.floors(134) and not H.floors(136)
spawn = pickle.load(open('spawns.pkl','rb'))
pins = [p for (_, name), ps in spawn.items() if name.startswith('8kMapLabel_AncientDungeon_NightTemple') for p in ps]
sites = {}
def rooms(c, anchor, sanctum):
    # Built rooms can sit above each other or be connected by ladders. Group
    # their footprints across short gaps, never across a long stretch of rock.
    built = c[c[:,3] == 2,:3]
    # A few exposed roof blocks can overlap a room in plan, a whole storey
    # above it. Only seed growth from blocks with nearby construction in 3D.
    # Smaller isolated steps can still be reached from an actual room below.
    if sanctum:
        support = cKDTree(built).query_ball_point(built, 10, return_length=True)
        built = built[support >= 6]
    base = built[:,:2].min(0)
    plan = np.zeros(built[:,:2].max(0)-base+1,bool)
    plan[tuple((built[:,:2]-base).T)] = True
    from scipy.ndimage import maximum_filter
    groups,_ = label(maximum_filter(plan, size=27))
    ids = groups[tuple((built[:,:2]-base).T)]
    seed = np.argmin(np.linalg.norm(built-np.array(anchor)[[0,2,1]],axis=1))
    core = built[ids == ids[seed]]
    # Grow through actual walkable neighbours. A missing column (a wall)
    # stops the walk. Allow rock and hazards inside rooms and at thresholds.
    cells = {tuple(r[:3]):r for r in c}
    front = set(map(tuple,core))
    seen = set(front)
    for _ in range(8):
        new = set()
        for x,z,y in front:
            for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
                for dy in (0,-1,1,-2,2):
                    q = (x+dx,z+dz,y+dy)
                    if q in cells:
                        if q not in seen: new.add(q)
                        break
        front = new
        seen.update(new)
    return np.array([cells[q] for q in sorted(seen)])

def add(d,c,pin,beacons,sanctum=True):
    clean = rooms(c,pin,sanctum)
    xyz = clean[:,:3].astype(np.int64)
    start = beacons[0] if beacons else pin
    heights = np.unique(xyz[:,2])
    cuts = heights[1:][np.diff(heights)>5]
    levels = np.searchsorted(cuts,xyz[:,2],side="right") if cuts.size else _sheets(xyz,segment(xyz,start))
    # Open at the local beacon or entrance, even if the previous site
    # included a different beacon on a different floor.
    tree = cKDTree(xyz)
    dist,idx = tree.query(np.array(start)[[0,2,1]])
    assert dist < 12,(d,dist)
    first = levels[idx]
    levels = np.where(levels==first,0,np.where(levels==0,first,levels))
    print(d,len(c),'->',len(clean),xyz.min(0),xyz.max(0),np.bincount(levels), 'anchor',round(dist,1),flush=True)
    sites[d] = (clean,levels,pin,beacons)

for i,entry in enumerate(H.caves):
    if 'NightTemple' not in entry[2]: continue
    d = 20+i
    c = np.load(entry[0])
    if (c[:,3]==2).mean() >= .6: continue
    pin = min(pins,key=lambda p: np.linalg.norm(np.array(p)[[0,2]]-np.array(entry[1][0] if entry[1] else entry[3])[[0,2]]))
    beacons = sorted(entry[1],key=lambda p:np.linalg.norm(np.array(p)-pin))
    if not beacons:
        first,count = struct.unpack_from('<2I',H.d,H.dAt+32*d+24)
        assert count == 1
        beacons = [struct.unpack_from('<3f',H.d,H.bAt+12*first)]
    add(d,c,pin,beacons[:1])
    if d==21:
        # The second beacon is in a separate complex across the ravine.
        add(136,c,beacons[1],[beacons[1]],sanctum=False)
scan = pickle.load(open('caves_scan_65_130.pkl','rb'))
site = next(s for s in scan if s and s['beacon']==(5341.5,942.,2400.))
add(135,site['cells'],min(pins,key=lambda p:abs(p[0]-5351.56)+abs(p[2]-2400.34)),[site['beacon']])
jobs = []
for d,(c,levels,pin,beacons) in sites.items():
    for i in np.unique(levels):
        xyz = c[levels==i,:3].astype(np.int32)
        jobs.append((d,i,xyz))
        print(d,i,len(xyz),xyz[:,2].min(),xyz[:,2].max(),flush=True)

def bake(job):
    d,i,xyz = job
    tag = f'_night_{d}_{i}'
    env = dict(os.environ,MOCK_TAG=tag)
    site = out/f'{tag}.npy'
    target = detail/f'd{d}_f0_l{i}_a0.bin'
    if target.exists() and site.exists() and np.array_equal(np.load(site),xyz): return
    np.save(site,xyz)
    x,z,y = xyz.min(0)
    X,Z,Y = xyz.max(0)+1
    bounds = [x-16,z-16,X+16,Z+16,y-12,Y+16]
    def run(script,*args):
        subprocess.run([sys.executable,script,*map(str,args)],check=True,env=env,stdout=subprocess.DEVNULL)
    try:
        run('mock_volume.py',*bounds)
        run('mock_render.py',out,0,0,0,'--bake',str(target)+'.tmp','--site',site,'--band',y,Y,
            '--crop',x-6,z-6,X+6,Z+6,'--quiet')
        Path(str(target)+'.tmp').replace(target)
        print('baked',target,flush=True)
    finally:
        Path(f'mock_volume{tag}.npz').unlink(missing_ok=True)
if '--bake' in sys.argv:
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(bake,jobs))
# Replace just the selected runs and grids. Keep unrelated dungeon IDs stable.
def write_halls():
    data = H.d
    records = [data[pos:pos+32] for pos in range(H.dAt,H.bAt,32)]
    at = H.bAt + H.nb*12
    beacons = bytearray(data[H.bAt:H.bAt+12*base_count])
    offsets = np.frombuffer(data,'<u4',H.rows+1,at)
    z = np.repeat(np.arange(H.z0,H.z0+H.rows),np.diff(offsets))
    at += offsets.nbytes
    runs = np.frombuffer(data,'<u2',H.runs*3,at).reshape(-1,3)
    ids,mat = np.frombuffer(data,'u1',offset=at+runs.nbytes).reshape(2,-1)
    keep = ~np.isin(ids,list(sites))
    batches = [np.column_stack((z,runs,ids,mat))[keep]]
    for d in sorted(sites):
        cells,_,pin,points = sites[d]
        x,z,y,k,m = cells[:,:5].astype(int).T
        if d == len(records): records.append(None)
        records[d] = struct.pack('<6f2I',x.min(),z.min(),x.max()+1,z.max()+1,pin[0],pin[2],len(beacons)//12,len(points))
        for point in points: beacons.extend(struct.pack('<3f',*point))
        ordered = np.stack((z,y|(k<<12),m,x),1)[np.lexsort((x,m,y,k,z))]
        starts = np.flatnonzero(np.r_[True,np.any(np.diff(ordered,axis=0)!=[0,0,0,1],axis=1)])
        rz,yk,rm,rx = ordered[starts].T
        batches.append(np.column_stack((rz,rx,np.diff(np.r_[starts,len(x)]),yk,np.full(len(rx),d),rm)))
    a = np.concatenate(batches)
    a = a[np.lexsort(a.T[::-1])]
    counts = np.bincount(a[:,0]-H.z0,minlength=H.rows)
    assert len(counts)==H.rows
    header = b'HAL4'+struct.pack('<5I',H.z0,H.rows,len(a),len(records),len(beacons)//12)
    (out/'halls.bin').write_bytes(header+data[24:H.dAt]+b''.join(records)+beacons+
        np.r_[0,counts.cumsum()].astype('<u4').tobytes()+a[:,1:4].astype('<u2').tobytes()+a[:,4:].T.astype('u1').tobytes())

def write_levels():
    src = Path('../../data/detail')
    lines = [s for s in (src/'levels.txt').read_text().splitlines() if int(s.split()[0]) not in sites]
    data = (src/'floors.bin').read_bytes()
    records = {}
    pos = 8
    while pos<len(data):
        d,f,i,_,_,w,h = struct.unpack_from('<7i',data,pos)
        end = pos+28+4*w*h
        if d not in sites: records[d,f,i] = data[pos:end]
        pos = end
    assert pos==len(data)
    for d,i,xyz in jobs:
        x,z,y = xyz.T
        lines.append(f'{d} 0 {i} {y.min()} {y.max()+1}')
        x0,z0 = x.min()//2*2,z.min()//2*2
        ix,iz = (x-x0)//2,(z-z0)//2
        w,h = ix.max()+1,iz.max()+1
        lo = np.full((h,w),65535,np.uint16)
        hi = np.zeros_like(lo)
        np.minimum.at(lo,(iz,ix),y)
        np.maximum.at(hi,(iz,ix),y)
        hi[lo==65535] = 65535
        records[d,0,i] = struct.pack('<7i',d,0,i,x0,z0,w,h)+np.stack((lo,hi),-1).astype('<u2').tobytes()
    assert len(lines)==len(records)
    lines.sort(key=lambda s:tuple(map(int,s.split()[:3])))
    (detail/'levels.txt').write_text('\n'.join(lines)+'\n')
    (detail/'floors.bin').write_bytes(b'FLR1'+struct.pack('<I',len(records))+b''.join(records[key] for key in sorted(records)))
write_halls()
write_levels()
def verify():
    # Exercise the cave branch of DungeonOfMarker with actual map labels.
    s = (out/'halls.bin').read_bytes()
    z0,rows,runs,nd,nb = struct.unpack_from('<5I',s,4)
    ds = [struct.unpack_from('<6f2I',s,H.dAt+32*i) for i in range(nd)]
    at = H.dAt+32*nd+12*nb+4*(rows+1)
    assert len(s)==at+8*runs
    y = np.frombuffer(s,'<u2',3*runs,at)[2::3]&4095
    ids = np.frombuffer(s,'u1',runs,at+6*runs)
    lo,hi = np.full(256,9999),np.zeros(256)
    np.minimum.at(lo,ids,y)
    np.maximum.at(hi,ids,y)
    matches = set()
    barber = [p for (_,name),ps in spawn.items() if name.startswith('8kMapLabel_AncientDungeon_06_Barber') for p in ps]
    for x,y,z in pins+barber:
        hits = [d for d,(a,b,c,e,*_) in enumerate(ds) if d>=19 and a-20<=x<=c+20 and b-20<=z<=e+20 and lo[d]-40<=y<=hi[d]+40]
        assert len(hits)==1,(x,y,z,hits)
        matches.update(hits)
    assert len(matches)==30 and 135 in matches and 136 not in matches
    assert ds[21][2]<ds[136][0] and ds[21][-1]==ds[136][-1]==1
    # Detached rock shelf over the entrance corridor. Check the
    # player lookup tolerance (2 m in plan, 3 m vertically), plus the plan.
    cells,levels,_,_ = sites[21]
    x,z,y = cells[:,:3].T
    assert not np.any((x>=6730)&(x<=6742)&(z>=1195)&(z<=1206)&(y>=775)&(y<=788))
    assert np.all(x[levels==2]<6720) and np.sum(levels==2)==836
    assert np.any((x==6740)&(z==1200)&(levels==0))
    assert ds[134]==struct.unpack_from('<6f2I',H.d,H.dAt+134*32)
    if '--bake' in sys.argv:
        for d,i,xyz in jobs:
            data = (detail/f'd{d}_f0_l{i}_a0.bin').read_bytes()
            magic,x,z,w,h = struct.unpack_from('<4s4i',data)
            assert magic==b'DET3' and len(data)>28
            assert x<xyz[:,0].min() and z<xyz[:,1].min() and x+w/2>xyz[:,0].max()+1 and z+h/2>xyz[:,1].max()+1,(d,i,x,z,w,h)
    print('Verified 30 distinct Night Sanctums and unchanged archipelago record')
verify()
