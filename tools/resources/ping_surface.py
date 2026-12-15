"""Run from tools/resources with the extracted world.bin as argument."""
import ctypes
import struct
import sys
from pathlib import Path
import numpy as np
from kfclib import read_content

world = Path(sys.argv[1]).read_bytes()
scan = ctypes.CDLL(str(Path('voxscan.dll').resolve())).surface_tile
scan.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int]
offset = 0x1040 + 3 * 24  # L3, 4 m per cell
cols, rows, rel = struct.unpack_from('<IIi', world, offset + 8)
assert (cols, rows) == (20, 20)
grid = np.zeros((2560, 2560), '<u2')
for z in range(rows):
    for x in range(cols):
        start = offset + 16 + rel + 32 * (z * cols + x)
        raw = read_content(world[start:start+16])
        if not raw:
            continue
        mat = np.zeros((128,128), np.uint8)
        y = np.zeros_like(mat, dtype=np.uint16)
        size = scan(bytes(raw), len(raw), mat.ctypes.data, y.ctypes.data, 128)
        if size == 0:
            continue
        if size != 0x1010:
            raise ValueError((x,z,size))
        grid[z*128:(z+1)*128,x*128:(x+1)*128] = np.where(mat, (y+1)*4, 0)
assert 810 < grid[1429//4,3734//4] < 870
print('Coverage', np.count_nonzero(grid), 'home', grid[1429//4,3734//4], 'max', grid.max())
grid.tofile('../../data/ping_surface.bin')
