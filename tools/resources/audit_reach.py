"""Run from tools/resources after prep and scan_world. Audit the shipped floor grids.
Only reviewed, fully enclosed components can enter the live 3D exclusion list.
"""
from functools import lru_cache
from pathlib import Path
import pickle
import struct

import numpy as np
from scipy import ndimage

DATA = Path('../../data')


def classify(solid, anchors):
    # Even a crawlspace, a drop or a shaft counts as a potential route.
    labels, count = ndimage.label(~solid)
    state = np.full(count + 1, 2, dtype=np.uint8)  # sealed
    for axis in range(3):
        state[np.take(labels, [0, -1], axis=axis)] = 1  # incomplete evidence
    # Protect neighbouring air too. Door and ladder origins can be in walls.
    for p in anchors:
        state[labels[tuple(slice(max(0, v-1), v+2) for v in p)]] = 0
    state[0] = 1
    return labels, state


def isolated_deck(solid, anchors, seed):
    """Review only. Open air above a wall need not provide a walking route."""
    x,z,y = seed
    if y < 2 or y+2 >= solid.shape[2]:
        return None
    def surface(h):
        return solid[:,:,h-1] & ~solid[:,:,h] & ~solid[:,:,h+1]
    ids, _ = ndimage.label(surface(y))
    if not ids[x,z]:
        return None
    deck = ids == ids[x,z]
    edge = ndimage.binary_dilation(deck)
    if (edge[[0,-1]].any() or edge[:,[0,-1]].any() or
            (edge & (surface(y-1) | surface(y+1))).any()):
        return None
    for i,j,h in anchors:
        if (0 <= i < edge.shape[0] and 0 <= j < edge.shape[1] and
                edge[i,j] and y-1 <= h <= y+2):
            return None
    return np.argwhere(deck)


def spire_deck():
    lo = np.array([3484,1932,984])
    solid = terrain()(lo, np.array([3536,1984,1024]))
    anchors = np.floor(evidence().data).astype(int)-lo
    cells = isolated_deck(solid, anchors, np.array([3499,1958,1009])-lo)
    if cells is None or len(cells) != 318:
        raise ValueError('Review changed Spire deck before updating the 3D preview')
    cells += lo[:2]
    return list(slices(np.column_stack((cells,np.full(len(cells),1009)))))


def evidence():
    points = [q for (_, name), group in pickle.load(open('spawns.pkl', 'rb')).items()
              if name.lower().startswith(('door','prop_door','prop_logic','base_logic','prop_trap',
                  'trap','hookshot','climbingwall','loot','prop_destructible','enemy','spawnpoint_poi'))
              or any(word in name.lower() for word in ('doorframe','teleport','ladder','grapple'))
              for q in group]
    points += [q['pos'] for q in pickle.load(open('serverzones.pkl', 'rb')) if q['pos']]
    data = (DATA/'halls.bin').read_bytes()
    n = struct.unpack_from('<I', data, 16)[0]
    first = 1048 + n*32
    for d in range(n):
        start, flags = struct.unpack_from('<II', data, 1048+d*32+24)
        for i in range(sum((flags >> shift) & 255 for shift in (0, 8, 16))):
            points.append(struct.unpack_from('<3f', data, first+(start+i)*12))
    from scipy.spatial import cKDTree
    return cKDTree(np.asarray(points)[:, [0, 2, 1]])


def terrain():
    import vox
    import scanlib
    types = pickle.load(open('types.pkl', 'rb'))
    kind = next(t['qhash'] for t in types if t['qual']=='keen::VoxelWorldResource')
    key = bytes.fromhex('dbea9f50604c5f429c7cdeeefd9b6920') + struct.pack('<I', kind)
    offset = vox.kfc.index(key, vox.resource_keys_off) - vox.resource_keys_off
    assert offset % 32 == 0
    vox.W = bytes(vox.get_res_guid_and_blob(offset//32)[1])

    @lru_cache(12)
    def tile(x,z):
        data = vox.tile(6, x, z)
        if not data:
            return None
        import ctypes
        for capacity in (400000, 800000, 1600000):
            buf = np.empty(capacity, scanlib.REC)
            n = scanlib.dll.scan_tile(bytes(data), len(data), bytes([0]+[1]*255),
                                      buf.ctypes.data, capacity)
            if 0 <= n < capacity:
                return buf[:n].copy()
        raise ValueError('truncated terrain scan')

    def volume(lo, hi):
        # Unavailable tiles stay open. No missing data can seal a component.
        solid = np.zeros(tuple(hi-lo), bool)
        for tx in range(lo[0]//128, (hi[0]-1)//128+1):
            for tz in range(lo[1]//128, (hi[1]-1)//128+1):
                r = tile(tx,tz)
                if r is None:
                    continue
                pos = np.column_stack((r['gx'],r['gz'],r['y'])).astype(int)*4+[tx*128,tz*128,0]
                keep = ((pos>=lo)&(pos<hi)).all(axis=1)
                bits = np.ascontiguousarray(r['mask'][keep]).view(np.uint8).reshape(-1,8)
                i,b = np.nonzero(np.unpackbits(bits, axis=1, bitorder='little'))
                xyz = pos[keep][i]-lo
                solid[xyz[:,0]+(b&3), xyz[:,1]+(b>>4), xyz[:,2]+((b>>2)&3)] = True
        return solid
    return volume


def grids():
    with open(DATA/'detail/floors.bin','rb') as f:
        magic, count = struct.unpack('<4sI', f.read(8))
        assert magic == b'FLR1'
        for _ in range(count):
            d,p,l,x,z,w,h = struct.unpack('<7i', f.read(28))
            grid = np.frombuffer(f.read(w*h*4),'<u2').reshape(h,w,2)
            j,i = np.where(grid[:,:,0]!=65535)
            if d != 134 and len(i):  # open islands
                yield (d,p,l), np.column_stack((x+2*i,z+2*j,grid[j,i,0]))


# Only approve an exact component signature after checking for secret routes.
# (site, part, file level), half-open XZY bounds, volume in cubic metres.
REVIEWED = {((17,3,1), (3512,1938,1031,3527,1957,1038), 1298)}


def slices(xyz):
    # Merge adjacent columns with the same vertical span and depth.
    # Never include the playable space below a sloping ceiling.
    spans = {}
    for x,z,y in xyz.tolist():
        spans.setdefault((x,z), []).append(y)
    rows = {}
    for (x,z), ys in spans.items():
        for group in np.split(ys, np.flatnonzero(np.diff(ys)!=1)+1):
            rows.setdefault((z,int(group[0]),int(group[-1])+1), []).append(x)
    for (z,lo,hi), xs in rows.items():
        for run in np.split(xs, np.flatnonzero(np.diff(xs)!=1)+1):
            yield int(run[0]),z,lo,int(run[-1])+1,z+1,hi


def audit(sites=None):
    volume, tree = terrain(), evidence()
    totals = np.zeros(3, dtype=int)
    seen = set()
    approved = []
    for key, cells in grids():
        if sites and key[0] not in sites:
            continue
        chunks, groups = np.unique(cells//[96,96,48], axis=0, return_inverse=True)
        for group in range(len(chunks)):
            c = cells[groups.ravel()==group]
            lo = c.min(0)//4*4-12
            hi = c.max(0)//4*4+16
            solid = volume(lo, hi)
            ids = tree.query_ball_point((lo+hi)/2, max(hi-lo)/2+2, p=np.inf)
            pts = np.floor(tree.data[ids]).astype(int)-lo
            labels,state = classify(solid,pts[((pts>=0)&(pts<hi-lo)).all(axis=1)])
            hits = labels[tuple((c-lo).T)]
            totals += np.bincount(state[hits], minlength=3)
            for k in np.unique(hits[state[hits]==2]):
                xyz = np.argwhere(labels==k)+lo
                box = (*map(int, xyz.min(0)), *map(int, xyz.max(0)+1))
                if (key,box) not in seen:
                    seen.add((key,box))
                    print(*key,*box,len(xyz),flush=True)
                    if (key,box,len(xyz)) in REVIEWED:
                        approved.append((key,list(slices(xyz))))
    print('supported, uncertain, sealed', *totals)
    return approved


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument('--write', action='store_true')
    parser.add_argument('--reviewed-only', action='store_true')
    parser.add_argument('--spire-deck', action='store_true')
    args = parser.parse_args()
    if args.spire_deck:
        rows = spire_deck()
        if args.write:
            Path('../../src/live_deck.inc').write_text(
                '// audit_reach.py --spire-deck --write\n' +
                ''.join(f'    {{{x}, {end}, {z}}},\n' for x,z,_,end,_,_ in rows))
        else:
            print(rows)
        raise SystemExit(0)
    rows = audit({k[0] for k,_,_ in REVIEWED} if args.reviewed_only else None)
    if args.write:
        if len(rows) != len(REVIEWED):
            raise SystemExit("Reviewed geometry changed. Inspect the affected components before baking.")
        out = Path('../../src/live_sealed.inc')
        out.write_text('// Generated by tools/resources/audit_reach.py --write\n' +
                       ''.join('    {' + ', '.join(map(str,row)) + '},\n' for key,parts in sorted(rows) for row in [(*key,*r) for r in parts]))
