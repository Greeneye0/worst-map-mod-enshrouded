# Rebuilds the level areas' borders and tint shapes in src/levels.h from the saved grid (levels_grid.npy, written by
# make_levels.py). Every edge between two cells of different areas, and between an area and the land's edge, is joined
# into chains that end where three or more meet; each chain is smoothed (its ends kept, so chains still meet) and
# thinned. The borders are the chains between two areas; the tint is the faces those chains close, cut into triangles,
# so tint and borders meet exactly (the user, 2026-12-13: the traced outlines left gaps, and the tint in 40 m squares
# was jagged against the smooth lines). The rest of levels.h (runs, labels) is kept as it is.
import re
import numpy as np
import mapbox_earcut as earcut

CELL = 40
grid = np.load('levels_grid.npy')  # [z from the south][x]
N = grid.shape[0]
def at(x, z): return int(grid[z, x]) if 0 <= x < N and 0 <= z < N else 0

# Edges between cell corners (x, z); drawn: between two areas (not the land's edge)
edges = {}
for z in range(-1, N):
    for x in range(-1, N):
        a = at(x, z)
        r, u = at(x + 1, z), at(x, z + 1)
        if a != r and (a or r): edges[((x + 1, z), (x + 1, z + 1))] = bool(a and r)
        if a != u and (a or u): edges[((x, z + 1), (x + 1, z + 1))] = bool(a and u)
adj = {}
for a, b in edges:
    adj.setdefault(a, []).append(b)
    adj.setdefault(b, []).append(a)
def key(a, b): return (a, b) if a < b else (b, a)
used = set()
chains = []  # (points, drawn)
def walk(start, nxt):
    line = [start, nxt]
    drawn = edges[key(start, nxt)]
    used.add(key(start, nxt))
    prev, cur = start, nxt
    while len(adj[cur]) == 2:
        n = adj[cur][0] if adj[cur][0] != prev else adj[cur][1]
        if key(cur, n) in used or edges[key(cur, n)] != drawn: break
        used.add(key(cur, n))
        line.append(n)
        prev, cur = cur, n
    return line, drawn
# chain ends: corners where three or more edges meet, or where a drawn border meets the land's edge
def is_end(v): return len(adj[v]) != 2 or edges[key(v, adj[v][0])] != edges[key(v, adj[v][1])]
for v in adj:
    if is_end(v):
        for n in adj[v]:
            if key(v, n) not in used: chains.append(walk(v, n))
for v in adj:
    for n in adj[v]:
        if key(v, n) not in used: chains.append(walk(v, n))

def smooth(pts, closed):
    p = np.array(pts, float)
    for _ in range(6):
        q = p.copy()
        if closed:
            q[:-1] = 0.25 * np.roll(p[:-1], 1, 0) + 0.5 * p[:-1] + 0.25 * np.roll(p[:-1], -1, 0)
            q[-1] = q[0]
        else:
            q[1:-1] = 0.25 * p[:-2] + 0.5 * p[1:-1] + 0.25 * p[2:]
        p = q
    return p
def thin(p, tol):  # Douglas-Peucker, ends kept
    if len(p) < 3: return list(range(len(p)))
    a, b = p[0], p[-1]
    d = b - a
    n = float(np.hypot(*d))
    v = p - a
    dist = np.hypot(*v.T) if n < 1e-9 else np.abs(d[0] * v[:, 1] - d[1] * v[:, 0]) / n
    i = int(dist[1:-1].argmax()) + 1
    if dist[i] <= tol: return [0, len(p) - 1]
    left, right = thin(p[:i + 1], tol), thin(p[i:], tol)
    return left[:-1] + [i + r for r in right]
def chaikin(p, closed, rounds=2):
    for _ in range(rounds):
        if len(p) < 3: break
        q = [] if closed else [p[0]]
        for a, b in zip(p, p[1:]):
            q.append(a * 0.75 + b * 0.25)
            q.append(a * 0.25 + b * 0.75)
        q.append(q[0] if closed else p[-1])
        p = np.array(q)
    return p
shaped = []  # (points in cells, float, drawn)
for line, drawn in chains:
    closed = line[0] == line[-1]
    p = smooth(line, closed)
    if closed and len(p) > 4:
        h = len(p) // 2
        keep = thin(p[:h + 1], 0.15)[:-1] + [h + k for k in thin(p[h:], 0.15)]
    else:
        keep = thin(p, 0.15)
    shaped.append((chaikin(p[keep], closed), drawn))

# Faces: walk the chains as a plane graph (each chain both ways), always taking the next chain clockwise at a corner
ends = {}
for i, (p, _) in enumerate(shaped):
    for d in (0, 1):
        q = p if d == 0 else p[::-1]
        s = tuple(np.round(q[0], 6))
        ang = np.arctan2(*(q[1] - q[0])[::-1])
        ends.setdefault(s, []).append((ang, i, d))
seen = set()
cycles = []
for i in range(len(shaped)):
    for d in (0, 1):
        if (i, d) in seen: continue
        ring, ci, cd = [], i, d
        while (ci, cd) not in seen:
            seen.add((ci, cd))
            q = shaped[ci][0] if cd == 0 else shaped[ci][0][::-1]
            ring.extend(q[:-1])
            e = tuple(np.round(q[-1], 6))
            back = np.arctan2(*(q[-2] - q[-1])[::-1])
            # the next chain: the first one clockwise from the way back (keeps the face on the left)
            best = min(ends[e], key=lambda t: ((back - t[0]) % (2 * np.pi)) or 2 * np.pi)
            ci, cd = best[1], best[2]
        cycles.append(np.array(ring))
def area2(r): return float(np.sum(r[:, 0] * np.roll(r[:, 1], -1) - np.roll(r[:, 0], -1) * r[:, 1]))
def inside(pt, r):
    x, y = pt
    xs, ys = r[:, 0], r[:, 1]
    xs2, ys2 = np.roll(xs, -1), np.roll(ys, -1)
    c = ((ys > y) != (ys2 > y)) & (x < (xs2 - xs) * (y - ys) / np.where(ys2 - ys == 0, 1e-12, ys2 - ys) + xs)
    return bool(c.sum() % 2)
def label(r):  # the area on its left: the grid's most common value a little inside each edge
    votes = {}
    for a, b in zip(r, np.roll(r, -1, 0)):
        d = b - a
        n = float(np.hypot(*d))
        if n < 1e-6: continue
        m = (a + b) / 2 + np.array([-d[1], d[0]]) / n * 0.45
        v = at(int(np.floor(m[0])), int(np.floor(m[1])))
        votes[v] = votes.get(v, 0) + n
    return max(votes, key=votes.get) if votes else 0
faces = [r for r in cycles if area2(r) > 0]
holes = [r for r in cycles if area2(r) < 0]
facesInfo = [(r, label(r)) for r in faces]
holeOf = {k: [] for k in range(len(faces))}
for h in holes:
    best, bestA = None, None
    for k, (r, _) in enumerate(facesInfo):
        if inside(h[0] + (h[1] - h[0]) * 0.5, r) and abs(area2(r)) > abs(area2(h)) * 0.999 and (bestA is None or abs(area2(r)) < bestA):
            if not (len(r) == len(h) and np.allclose(np.sort(r, 0), np.sort(h, 0))):
                best, bestA = k, abs(area2(r))
    if best is not None: holeOf[best].append(h)
levels = sorted(int(v) for v in np.unique(grid) if v)
index = {v: i for i, v in enumerate(levels)}
verts, tris = [], []
for k, (r, v) in enumerate(facesInfo):
    if not v: continue
    rings = [r] + holeOf[k]
    flat = np.concatenate(rings).astype(np.float64)
    endsIdx = np.cumsum([len(x) for x in rings]).astype(np.uint32)
    t = earcut.triangulate_float64(flat, endsIdx)
    base = len(verts)
    verts.extend((int(round(x * CELL)), int(round(z * CELL))) for x, z in flat)
    for j in range(0, len(t), 3):
        tris.append((index[v], base + int(t[j]), base + int(t[j + 1]), base + int(t[j + 2])))
lines = [p for p, drawn in shaped if drawn]
pts = [(int(round(x * CELL)), int(round(z * CELL))) for p in lines for x, z in p]
print('chains', len(shaped), 'borders', len(lines), 'border points', len(pts), 'faces', len(faces), 'holes', len(holes),
      'tint vertices', len(verts), 'triangles', len(tris))
assert len(verts) < 65536

src = open('../../src/levels.h', encoding='utf-8').read()
first, items = 0, []
for p in lines:
    items.append('{0, %d, %d}' % (first, len(p)))
    first += len(p)
new = ('constexpr size_t kLevelOutlineCount = %d;\n' % len(lines) +
       'constexpr LevelOutline kLevelOutlines[kLevelOutlineCount] = {%s};\n' % ', '.join(items) +
       'constexpr int16_t kLevelOutlinePoints[%d][2] = {%s};\n' % (len(pts), ', '.join('{%d, %d}' % p for p in pts)) +
       '// The tint: the areas as triangles over the same smoothed edges, {area, three corners in kLevelTintPoints}\n' +
       'struct LevelTriangle { uint8_t area; uint16_t a, b, c; };\n' +
       'constexpr size_t kLevelTintPointCount = %d, kLevelTriangleCount = %d;\n' % (len(verts), len(tris)) +
       'constexpr int16_t kLevelTintPoints[kLevelTintPointCount][2] = {%s};\n' % ', '.join('{%d, %d}' % p for p in verts) +
       'constexpr LevelTriangle kLevelTriangles[kLevelTriangleCount] = {%s};\n' % ', '.join('{%d, %d, %d, %d}' % t for t in tris))
src = re.sub(r'// The tint: the areas as triangles.*?constexpr LevelTriangle kLevelTriangles\[kLevelTriangleCount\] = \{.*?\};\n', '', src, flags=re.S)
src2, n = re.subn(r'constexpr size_t kLevelOutlineCount = \d+;\n.*?constexpr int16_t kLevelOutlinePoints\[\d+\]\[2\] = \{.*?\};\n', new, src, flags=re.S)
assert n == 1
src2 = src2.replace('kLevelOutlinePoints[first .. first + count)\n', 'kLevelOutlinePoints[first .. first + count) (make_level_borders.py)\n')
open('../../src/levels.h', 'w', newline='\n').write(src2)
