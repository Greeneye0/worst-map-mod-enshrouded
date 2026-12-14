from pathlib import Path
import os, struct, subprocess, sys
import numpy as np


def rebuild(H, sites, out, base_count):
    """Stage selected HAL4 and detail records. None retains a site's existing beacon range."""
    detail = out / 'detail'
    detail.mkdir(parents=True, exist_ok=True)
    jobs = []
    for d,(c,levels,pin,beacons) in sites.items():
        for i in np.unique(levels):
            xyz = c[levels==i,:3].astype(np.int32)
            jobs.append((d,i,xyz))
            print(d,i,len(xyz),xyz[:,2].min(),xyz[:,2].max(),flush=True)

    def bake(job):
        d,i,xyz = job
        tag = f'_{out.name}_{d}_{i}'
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
            if points is None:
                first,count = struct.unpack_from('<2I',records[d],24)
                assert first+count <= base_count
            else:
                first,count = len(beacons)//12,len(points)
                for point in points: beacons.extend(struct.pack('<3f',*point))
            records[d] = struct.pack('<6f2I',x.min(),z.min(),x.max()+1,z.max()+1,pin[0],pin[2],first,count)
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
    return jobs
