"""Regression check for disconnected Hollow Halls rooms in packaged data (Windows)."""
import ctypes
from pathlib import Path
import struct

DATA = Path(__file__).resolve().parents[1] / "data"
# Hall, X, Z, floor Y. First point is the player's reported location.
SPOTS = [
    (2, 1507, 10016, 231), (2, 1507, 10019, 230),
    (0, 1198, 8821, 262), (2, 1529, 9752, 290), (2, 1208, 9960, 200),
    (2, 589, 10079, 124), (2, 496, 10215, 147), (3, 1550, 8399, 669),
    (4, 712, 8897, 634), (5, 1415, 9325, 356), (5, 506, 9502, 417),
    (5, 765, 9486, 354), (5, 596, 9888, 472),
    # Nomad lava beds with over 96 m of air. Check the actual player
    # column and the rounded HUD coordinates, plus the room interiors.
    (2, 887, 9934, 154), (2, 888, 9935, 153), (2, 910, 9934, 148),
    (2, 925, 9934, 151), (2, 280, 9935, 134), (2, 300, 9935, 143),
]


def check_plan(data, hall, x, z, y):
    z0, rows, runs, sites, beacons = struct.unpack_from("<5I", data, 4)
    xmin, zmin, xmax, zmax = struct.unpack_from("<4f", data, 1048 + hall * 32)
    assert xmin <= x < xmax and zmin <= z < zmax
    table = 1048 + sites * 32 + beacons * 12
    first, end = struct.unpack_from("<2I", data, table + 4 * (z-z0))
    start = table + 4 * (rows+1)
    for i in range(first, end):
        left, length, height = struct.unpack_from("<3H", data, start + 6*i)
        if left <= x < left + length and height & 4095 == y and data[start+6*runs+i] == hall:
            return
    raise AssertionError(("Missing floor", hall, x, z, y))


def matching_levels(data, hall, x, z, y):
    pos = 8
    for _ in range(struct.unpack_from("<I", data, 4)[0]):
        site, floor, level, x0, z0, w, h = struct.unpack_from("<7i", data, pos)
        pos += 28
        i, j = (x-x0)//2, (z-z0)//2
        if site == hall and 0 <= i < w and 0 <= j < h:
            low, high = struct.unpack_from("<HH", data, pos+4*(j*w+i))
            if low <= y <= high:
                yield floor, level
        pos += 4*w*h


def has_detail(path, x, z, y):
    data = path.read_bytes()
    magic, x0, z0, w, h, base, size = struct.unpack_from("<4s4ifI", data)
    assert magic == b"DET3" and size == w*h*6
    i, j = 2*(x-x0), 2*(z-z0)
    if not (0 <= i < w and 0 <= j < h):
        return False
    cab = ctypes.WinDLL("cabinet")
    handle = ctypes.c_void_p()
    raw = ctypes.create_string_buffer(size)
    written = ctypes.c_size_t()
    if not cab.CreateDecompressor(4, None, ctypes.byref(handle)):
        raise ctypes.WinError()
    try:
        if not cab.Decompress(handle, data[28:], ctypes.c_size_t(len(data)-28),
                              raw, ctypes.c_size_t(size), ctypes.byref(written)):
            raise ctypes.WinError()
    finally:
        cab.CloseDecompressor(handle)
    assert written.value == size
    # The chest itself may obscure a sample. Require a nearby visible surface.
    for row in range(max(0, j-3), min(h, j+5)):
        for col in range(max(0, i-3), min(w, i+5)):
            index = row*w + col
            height = base + struct.unpack_from("<H", raw, 4*w*h+2*index)[0]/16
            if raw[2*w*h+index] == b"\x00" and abs(height-y) <= 3:
                return True
    return False


def test_buried_rooms():
    plan = (DATA/"halls.bin").read_bytes()
    levels = (DATA/"detail/floors.bin").read_bytes()
    for spot in SPOTS:
        hall, x, z, y = spot
        check_plan(plan, *spot)
        matches = list(matching_levels(levels, *spot))
        assert matches, ("Missing level", spot)
        if hall == 2 and z in (9934, 9935):
            assert matches == [(0, 0)], ("Wrong lava bed level", spot, matches)
        if spot in SPOTS[:2]:
            assert matches == [(0, 1)], ("Nomad room and sarcophagus must share floor 2", spot, matches)
        assert any(has_detail(path, x, z, y) for f, l in matches
                   for path in (DATA/"detail").glob(f"d{hall}_f{f}_l{l}_a*.bin")), ("Missing detail", spot, matches)


if __name__ == "__main__":
    test_buried_rooms()
    print("PASS: buried rooms, floor selection and detailed geometry")
