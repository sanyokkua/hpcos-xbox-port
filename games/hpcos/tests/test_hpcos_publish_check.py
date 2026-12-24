# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""tools/publish_check.sh refuses CoS's real disc layout (games/hpcos/game.json).

Run: /usr/bin/python3 -IB -m unittest discover -s games/hpcos/tests -p 'test_*.py'
"""
import os
import shutil
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..", "..")
sys.path.insert(0, os.path.join(ROOT, "tests"))
import test_publish_check as shared  # noqa: E402


class CosPublishCheck(shared.PublishCase):
    def test_coss_disc_layout_is_still_caught(self):
        shutil.copytree(os.path.join(shared.REPO, "games", "hpcos"), os.path.join(self.root, "games", "hpcos"),
                        ignore=shutil.ignore_patterns("*.c", "*.cpp", "*.h", "tests"))
        rels = ("EAMusic/m.dat", "EASound/s.dat", "langtext/t.dat", "_USA/a.dat", "_UK/a.sdt", "Burrow.geo", "x.GDT",
                "x.sdt", "x.snd", "x.mus", "x.mpf", "x.asf", "x.xbx", "x.fat", "x.scc", "x.dbg")
        for rel in rels:
            self.write(rel)
        code, fails = self.check()
        self.assertEqual(code, 1)
        for rel in rels:
            self.assertTrue(any(l.endswith(rel) for l in fails), (rel, fails))


if __name__ == "__main__":
    unittest.main()
