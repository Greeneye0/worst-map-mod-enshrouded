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


def spire_decks():
    # Review only substantial surfaces. Keep narrow jump pads and
    # two-metre ledges connected to the route, even without stairs.
    lo = np.array([3456,1904,896])
    solid = terrain()(lo, np.array([3564,2012,1072]))
    anchors = np.floor(evidence().data).astype(int)-lo
    anchors = anchors[((anchors>=0)&(anchors<solid.shape)).all(axis=1)]
    floors = [(key,c) for key,c in grids(both=True) if key[0]==17]
    if len(floors)!=10:
        raise ValueError('Review changed Spire floor list')
    # Floor 3 has a sealed gallery with a recessed floor. A two-metre
    # step is not an exit when both surfaces share the same enclosed air.
    labels,_ = ndimage.label(~solid)
    component = labels[tuple(np.array([3522,1969,973])-lo)]
    air = labels==component
    cells = np.argwhere(air)
    if (not component or len(cells)!=2684 or (cells.min(0)==0).any() or
            (cells.max(0)==np.array(solid.shape)-1).any() or air[tuple(anchors.T)].any()):
        raise ValueError("Review Springlands gallery boundaries and anchors")
    ground = air[:,:,1:] & solid[:,:,:-1]
    for h in np.flatnonzero(ground.any(axis=(0,1))):
        yield (17,1,0),973,int(h+1+lo[2]),np.argwhere(ground[:,:,h])+lo[:2]
    # Both recesses beside the lava open into the room above, so an air
    # flood misses them. Follow each Y989 surface to its partitions.
    # Neither surface is present in the sampled walk grids.
    h = 989-lo[2]
    ids,_ = ndimage.label(solid[:,:,h-1] & ~solid[:,:,h] & ~solid[:,:,h+1])
    for z,count,lower,upper in (
            (1966,104,(3496,1962),(3519,1968)),
            (1951,80,(3504,1946),(3519,1952))):
        label = ids[3514-lo[0],z-lo[1]]
        cells = np.argwhere(ids==label)+lo[:2]
        if (not label or len(cells)!=count or tuple(cells.min(0))!=lower
                or tuple(cells.max(0))!=upper
                or any(y==h and ids[x,z]==label for x,z,y in anchors)):
            raise ValueError(f"Review Springlands lava-side recess at Z{z}")
        yield (17,2,0),993,989,cells
    for key,c in floors:
        base = int(c[:,2].min())
        for y in np.unique(c[:,2]):
            h = y-lo[2]
            def surface(i):
                return solid[:,:,i-1] & ~solid[:,:,i] & ~solid[:,:,i+1]
            ids,_ = ndimage.label(surface(h))
            q = c[c[:,2]==y,:2]-lo[:2]
            # Each floor sample covers four one-metre columns.
            labels = np.unique([ids[q[:,0]+dx,q[:,1]+dz] for dx in range(2) for dz in range(2)])
            for label in labels[labels!=0]:
                region = ids==label
                if region.sum()<20:
                    continue
                edge = ndimage.binary_dilation(region)
                if (edge & (surface(h-2)|surface(h+2))).any():
                    continue
                x,z = np.argwhere(region)[0]
                cells = isolated_deck(solid,anchors,(x,z,h))
                if cells is None:
                    continue
                # A solid foundation has no room to reveal beneath it.
                if not (~solid[cells[:,0],cells[:,1],h-12:h-2]).any():
                    continue
                yield key,base,int(y),cells+lo[:2]


def bake_spire_solids():
    # Pack vertical columns of occupied and cavity-only voxels. Keep
    # geometry beside playable cells, including the floors above a void.
    lo = np.array([3480,1928,960])
    solid = terrain()(lo,np.array([3536,1984,1056]))
    void = np.zeros_like(solid)
    ground = np.zeros_like(solid)
    for _,_,y,cells in spire_decks():
        h = y-lo[2]
        x,z = (cells-lo[:2]).T
        ground[x,z,h-1] = True
        # Stop on the first ceiling. Do not flood sideways through a
        # shaft or extend into another storey through an open column.
        air = ~solid[x,z,h:h+20]
        void[x,z,h:h+20] = np.logical_and.accumulate(air,axis=1)
    walk = np.zeros_like(solid)
    for key,cells in grids(both=True):
        if key[0]!=17:
            continue
        for x,z,y in cells-lo:
            if 0<=y<solid.shape[2] and 0<=x<56 and 0<=z<56:
                walk[x:x+2,z:z+2,y] = True
    # A two-metre sample can straddle the wall itself. Only its air
    # columns can establish a playable side of that wall.
    walk &= ~void & ~solid
    # Protect shared partitions on both sides and slab tops. Ignore
    # isolated decorative voxels in the cavity itself.
    # A tall room still owns its side of the wall above the normal cut.
    # Follow its air up to the first solid, never through the next slab.
    room = walk.copy()
    # Floor 8's lava pool is open room, even between the jump pillars.
    # Seed air at the landing height without creating walkable cells.
    pool = np.s_[3513-lo[0]:3527-lo[0],1946-lo[1]:1961-lo[1],1023-lo[2]]
    room[pool] |= ~solid[pool] & ~void[pool]
    for h in range(1,room.shape[2]):
        room[:,:,h] |= room[:,:,h-1] & ~solid[:,:,h] & ~void[:,:,h]
    protected = ndimage.maximum_filter(room,size=(3,3,1))
    protected[:,:,:-1] |= walk[:,:,1:]
    shell = ndimage.maximum_filter(void,size=(5,5,1))
    shell[:,:,1:] |= void[:,:,:-1]
    hidden = ground | (solid & shell & ~protected)
    rows = ['// audit_reach.py --spire-deck --write (X, Z, Y bits)']
    # Preserve the upper 64-bit columns. Pack the lower 32 metres of
    # solid and hidden flags together in one additional word per column.
    lower = np.concatenate((solid[:,:,:32],hidden[:,:,:32]),axis=2)
    for volume in (solid[:,:,32:],hidden[:,:,32:],lower):
        columns = np.packbits(volume,axis=2,bitorder='little').view('<u8').ravel()
        rows.append('{')
        for i in range(0,len(columns),4):
            rows.append('    '+', '.join(f'0x{n:016x}ULL' for n in columns[i:i+4])+',')
        rows.append('},')
    return '\n'.join(rows)+'\n'


def bake_decks():
    # Y1013 is already handled by the live cut over the teleport room.
    reviewed = {(989,80),(989,104),(971,56),(973,271),(993,736),(1001,173),(1009,318),(1013,232),
                (1023,86),(1023,154),(1031,40)}
    rows = ['// audit_reach.py --spire-deck --write']
    for key,base,y,cells in spire_decks():
        print(key,y,len(cells),cells.min(0),cells.max(0))
        reviewed.remove((y,len(cells)))
        if y==1013:
            continue
        x,z = map(int,cells.min(0))
        w,h = map(int,cells.max(0)-[x,z]+1)
        if max(w,h)>64:
            raise ValueError('Deck exceeds 64x64 mask')
        bits = [0]*h
        for i,j in cells:
            bits[j-z] |= 1<<int(i-x)
        rows.append(f'    {{{base}, {y}, {x}, {z}, {w}, {h}, {{')
        for i in range(0,h,4):
            rows.append('        '+', '.join(f'0x{b:x}ULL' for b in bits[i:i+4])+',')
        rows.append('    }},')
    if reviewed:
        raise ValueError(f'Review missing Spire decks {reviewed}')
    return '\n'.join(rows)+'\n'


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


def terrain(materials=False):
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
        if materials:
            rubble = np.zeros_like(solid)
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
                cells = (xyz[:,0]+(b&3), xyz[:,1]+(b>>4), xyz[:,2]+((b>>2)&3))
                solid[cells] = True
                if materials:
                    # A mixed metre can contain a narrow removable plug.
                    # Only relax for connectivity, never for floor support.
                    mask = rubble_ids[r['mat'][keep][i]]
                    rubble[tuple(v[mask] for v in cells)] = True
        return (solid, rubble) if materials else solid
    if materials:
        names = pickle.loads(Path('material_names.pkl').read_bytes())
        rubble_ids = np.array(['rubble' in names.get(i, '').lower() for i in range(256)])
    volume.tile = tile
    return volume


def grids(both=False):
    with open(DATA/'detail/floors.bin','rb') as f:
        magic, count = struct.unpack('<4sI', f.read(8))
        assert magic == b'FLR1'
        for _ in range(count):
            d,p,l,x,z,w,h = struct.unpack('<7i', f.read(28))
            grid = np.frombuffer(f.read(w*h*4),'<u2').reshape(h,w,2)
            j,i = np.where(grid[:,:,0]!=65535)
            if d != 134 and len(i):  # open islands
                cells = np.column_stack((x+2*i,z+2*j,grid[j,i,0]))
                if both:
                    cells = np.vstack((cells,np.column_stack((x+2*i,z+2*j,grid[j,i,1]))))
                yield (d,p,l), cells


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
    volume, tree = terrain(materials=True), evidence()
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
            solid, rubble = volume(lo, hi)
            ids = tree.query_ball_point((lo+hi)/2, max(hi-lo)/2+2, p=np.inf)
            pts = np.floor(tree.data[ids]).astype(int)-lo
            # Never approve a sealed cavity based on removable material.
            labels,state = classify(solid & ~rubble,pts[((pts>=0)&(pts<hi-lo)).all(axis=1)])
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
        rows = bake_decks()
        if args.write:
            Path('../../src/live_deck.inc').write_text(rows)
            Path('../../src/live_spire_solids.inc').write_text(bake_spire_solids())
        raise SystemExit(0)
    rows = audit({k[0] for k,_,_ in REVIEWED} if args.reviewed_only else None)
    if args.write:
        if len(rows) != len(REVIEWED):
            raise SystemExit("Reviewed geometry changed. Inspect the affected components before baking.")
        out = Path('../../src/live_sealed.inc')
        out.write_text('// Generated by tools/resources/audit_reach.py --write\n' +
                       ''.join('    {' + ', '.join(map(str,row)) + '},\n' for key,parts in sorted(rows) for row in [(*key,*r) for r in parts]))
