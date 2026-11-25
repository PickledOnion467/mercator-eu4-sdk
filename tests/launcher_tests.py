import pathlib
import sqlite3
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from launcher import mount_zip, playset_rows


class LauncherTests(unittest.TestCase):
    def test_mount_and_reject_traversal(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = pathlib.Path(temporary)
            archive = root / "test.zip"
            with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as file:
                file.writestr("wrapped/descriptor.mod", "name=Fixture")
                file.writestr("wrapped/map/default.map", "width=2")
            self.assertEqual((mount_zip(archive, root / "payload") / "map/default.map").read_text(), "width=2")
            with zipfile.ZipFile(archive, "w") as file:
                file.writestr("../outside", "blocked")
            with self.assertRaises(ValueError):
                mount_zip(archive, root / "bad")
            self.assertFalse((root / "outside").exists())

    def test_playset_order_and_disabled_rows(self):
        with tempfile.TemporaryDirectory() as temporary:
            database = pathlib.Path(temporary) / "launcher.sqlite"
            with sqlite3.connect(database) as db:
                db.executescript("""
                    CREATE TABLE playsets(id,name,isRemoved,isActive);
                    CREATE TABLE playsets_mods(playsetId,modId,enabled,position);
                    CREATE TABLE mods(id,name,steamId,remoteSteamId,gameRegistryId,dirPath,archivePath);
                    INSERT INTO playsets VALUES('p','Fixture',0,1);
                    INSERT INTO mods(id,name) VALUES('a','A'),('b','B'),('c','Disabled');
                    INSERT INTO playsets_mods VALUES('p','b',1,4),('p','c',0,2),('p','a',1,0);
                """)
                db.commit()
            db.close()
            name, rows = playset_rows(database, None)
            self.assertEqual(name, "Fixture")
            self.assertEqual([row["name"] for row in rows], ["A", "B"])


if __name__ == "__main__":
    unittest.main()
