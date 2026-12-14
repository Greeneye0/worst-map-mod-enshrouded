"""Run from tools/resources. Read-only assessment of shipped maps vs game terrain."""
import csv
import prop_floors
import sys
from pathlib import Path
import numpy as np
from audit_reach import DATA, terrain, grids, evidence, classify


def sky(volume, bands):
    # No ceiling, enclosure, or route to the mainland required.
    c = np.load('vault_islands_trim.npy')[:, :3].astype(int)
    matches = np.zeros(len(c), bool)
    tiles, groups = np.unique(c[:, :2]//128, axis=0, return_inverse=True)
    for i, (tx, tz) in enumerate(tiles):
        r = volume.tile(tx, tz)
        if r is None:
            continue
        idx = np.flatnonzero(groups.ravel()==i)
        x, z, y = c[idx].T
        # Merge all material masks per 4m block and query just the three
        # metres of each sampled floor (support, feet and head).
        blocks = np.zeros((32,32,max(int(r['y'].max()),int(y.max()+2)//4)+1), np.uint64)
        np.bitwise_or.at(blocks,(r['gx'],r['gz'],r['y']),r['mask'])
        def occupied(h):
            mask = blocks[x%128//4,z%128//4,h//4]
            bit = ((x%4)+4*(h%4)+16*(z%4)).astype(np.uint64)
            return (mask >> bit)&1 != 0
        # float_islands.py rounds heights down to even metres.
        matches[idx] = ((occupied(y-1) & ~occupied(y) & ~occupied(y+1)) |
                        (occupied(y) & ~occupied(y+1) & ~occupied(y+2)))
    assigned = np.zeros(len(c), int)
    for k,(lo,hi) in bands.items():
        if k[0]==134:
            take = (c[:,2]>=lo)&(c[:,2]<hi)
            assigned += take
            yield (*k,'open',take.sum(),0,(take&matches).sum(),0,0,0,0)
    assert np.all(assigned==1)


def scan(volume, tree, cells, boards, key, details):
    # Check all four columns under a 2m sample. Keep floor support
    # separate from whether a route might be cleared by digging.
    totals = np.zeros(6, dtype=int)
    chunks, groups = np.unique(cells//[96,96,48], axis=0, return_inverse=True)
    for group in range(len(chunks)):
        c = cells[groups.ravel()==group]
        lo, hi = c.min(0)//4*4-12, c.max(0)//4*4+16
        solid, rubble = volume(lo, hi)
        ids = tree.query_ball_point((lo+hi)/2, max(hi-lo)/2+2, p=np.inf)
        pts = np.floor(tree.data[ids]).astype(int)-lo
        anchors = pts[((pts>=0)&(pts<hi-lo)).all(axis=1)]
        x,z,y = (c-lo).T
        x = x[:,None]+[0,0,1,1]
        z = z[:,None]+[0,1,0,1]
        y = y[:,None]
        valid = solid[x,z,y-1] & ~solid[x,z,y] & ~solid[x,z,y+1]
        def status(mask):
            labels, state = classify(mask, anchors)
            return np.where(valid, state[labels[x,z,y]], 3).min(axis=1)
        before = status(solid)
        after = status(solid & ~rubble) if rubble.any() else before
        cleared = (before==2)&(after<2)
        placed = 0
        for i in np.flatnonzero(cleared | (after>=2)):
            u,v,h = map(int,c[i])
            reason = 'rubble' if cleared[i] else 'enclosed' if after[i]==2 else 'unconfirmed'
            if after[i]==3 and (u,v,h) in boards:
                reason = 'boardwalk'
                placed += 1
            details.writerow((*key,u,v,h,reason))
        totals += [placed,(before!=3).sum(),(after==0).sum(),(after==1).sum(),
                   cleared.sum(),(after==2).sum()]
    return totals


def main(path):
    bands = {}
    for line in (DATA/'detail/levels.txt').read_text().splitlines():
        d,p,l,lo,hi = map(int,line.split())
        bands[d,p,l] = lo,hi
        assert (DATA/f'detail/d{d}_f{p}_l{l}_a0.bin').exists()
    volume = terrain(materials=True)
    tree = evidence()
    seen = set()
    boards = {(int(x)//2*2,int(z)//2*2,int(y))
              for x,z,y in prop_floors.cells_of(prop_floors.tiles())}
    with open(path,'w',newline='') as out, Path(path).with_suffix('.points.csv').open('w',newline='') as pts:
        details = csv.writer(pts)
        details.writerow('site part level x z y reason'.split())
        writer = csv.writer(out)
        writer.writerow('site part level type samples boardwalk supported anchored uncertain rubble_reopened enclosed_review'.split())
        for row in sky(volume,bands):
            writer.writerow(row)
            seen.add(row[:3])
        for key,c in grids(both=True):
            # Count identical endpoints only once.
            n = len(c)//2
            c = np.vstack((c[:n], c[n:][c[n:,2]!=c[:n,2]]))
            writer.writerow((*key,'grid',len(c),*scan(volume,tree,c,boards,key,details)))
            out.flush()
            seen.add(key)
        assert seen==bands.keys()
    print(len(seen),'records checked')


if __name__=='__main__':
    main(sys.argv[1])
