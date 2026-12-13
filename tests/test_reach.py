import sys
from pathlib import Path
import unittest

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools/resources'))
from audit_reach import classify, slices


class Reachability(unittest.TestCase):
    def test_routes(self):
        solid = np.ones((10,10,10), bool)
        solid[2:8,2:8,2:8] = False
        def state(anchors):
            labels, status = classify(solid, anchors)
            return status[labels[4,4,4]]
        self.assertEqual(state([]), 2)
        self.assertEqual(state([(4,4,4)]), 0)  # teleport
        self.assertEqual(state([(1,4,4)]), 0)  # door pivot
        solid[4,4,0:2] = False
        self.assertEqual(state([]), 1)  # shaft to edge

    def test_shape(self):
        xyz = np.array([[1,2,3],[1,2,5],[2,2,3],[3,2,4]])
        restored = {(x,z,y) for a,b,c,d,e,f in slices(xyz)
                    for x in range(a,d) for z in range(b,e) for y in range(c,f)}
        self.assertEqual(restored,set(map(tuple,xyz)))


if __name__ == '__main__':
    unittest.main()
