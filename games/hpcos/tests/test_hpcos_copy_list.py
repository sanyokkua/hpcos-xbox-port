# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""CoS's real copy list (games/hpcos/game.json, copy_rest: the disc root holds loose files), run through the shared tests
of tests/test_copy_disc.py.

Run: /usr/bin/python3 -IB -m unittest discover -s games/hpcos/tests -p 'test_*.py'
"""
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..", "..")
sys.path.insert(0, os.path.join(ROOT, "tests"))
import test_copy_disc as shared  # noqa: E402


class CosCopyList(shared.GameListTests):
    GAME = "hpcos"
    DISC = {
        "default.xbe": b"XBEH" + b"\x01" * 100,
        "EAMusic": {"a.asf": b"a"},
        "EASound": {"b.snd": b"b"},
        "langtext": {"c.bin": b"c"},
        "_USA": {"d.sdt": b"d"},
        "Burrow.geo": b"g" * 3000,
        "update.xbe": b"XBEH-update",
        "dashupdate.xbe": b"XBEH-dash",
        "$SystemUpdate": {"u.bin": b"u"},
    }
    COPIED = ["Burrow.geo", "EAMusic/a.asf", "EASound/b.snd", "_USA/d.sdt", "default.xbe", "langtext/c.bin"]
    FOLDER = (("default.xbe", b"X"), ("eamusic/a.asf", b"a"), ("EASOUND/b.snd", b"b"), ("langtext/c.bin", b"c"),
              ("_usa/d.sdt", b"d"), ("Loose.geo", b"g"), ("update.xbe", b"U"))
    FOLDER_COPIED = ["EASOUND/b.snd", "Loose.geo", "_usa/d.sdt", "default.xbe", "eamusic/a.asf", "langtext/c.bin"]
    REQUIRED = "langtext"

    def tool(self):
        return shared.COPY


if __name__ == "__main__":
    unittest.main()
