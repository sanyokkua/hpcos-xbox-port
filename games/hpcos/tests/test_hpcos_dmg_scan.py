# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""tests/dmg_scan.py refuses CoS's real disc layout (games/hpcos/game.json).

Run: /usr/bin/python3 -IB -m unittest discover -s games/hpcos/tests -p 'test_*.py'
"""
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..", "..")
sys.path.insert(0, os.path.join(ROOT, "tests"))
import test_dmg_scan as shared  # noqa: E402
from test_dmg_scan import APP, scan  # noqa: E402


class CosScan(shared.ScanCase):
    def test_coss_disc_layout_is_refused_through_its_game_json(self):
        self.kit()
        layout = scan.game_patterns.load(ROOT)
        for rel in ("extra/Burrow.geo", "extra/x.sdt", "extra/x.GDT", "extra/EAMusic/m.dat",
                    "extra/x.mus", "extra/x.mpf", "extra/x.asf"):
            scan.failed = False
            self.put(rel)
            failed, out = self.run_check(scan.check_names, [self.empty_disc], layout)
            self.assertTrue(failed, rel)
            os.remove(os.path.join(self.top, APP, rel))


if __name__ == "__main__":
    unittest.main()
