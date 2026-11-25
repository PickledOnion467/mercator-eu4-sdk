"""Read launcher playsets and mount ZIP mods in disposable SDK scratch directories."""

import argparse
import contextlib
import pathlib
import re
import shutil
import sqlite3
import stat
import subprocess
import tempfile
import zipfile


def mount_zip(archive, directory):
    """Stage regular files only, rejecting ambiguous names and archive traversal."""
    with zipfile.ZipFile(archive) as source:
        entries = source.infolist()
        if len(entries) > 300_000 or sum(e.file_size for e in entries) > 8 * 1024**3:
            raise ValueError(f"Archive exceeds SDK staging limits: {archive}")
        seen = set()
        for entry in entries:
            parts = entry.orig_filename.rstrip("/").split("/")
            if any(not part or part in (".", "..") or part.endswith((".", " "))
                   or re.search(r'[\\:\x00-\x1f*?"<>|]', part)
                   or pathlib.PureWindowsPath(part).is_reserved() for part in parts):
                raise ValueError(f"Unsafe ZIP name: {entry.orig_filename!r}")
            kind = stat.S_IFMT(entry.external_attr >> 16)
            if kind not in (0, stat.S_IFREG, stat.S_IFDIR):
                raise ValueError(f"Unsupported ZIP file type: {entry.filename}")
            key = "/".join(parts).casefold()
            if key in seen:
                raise ValueError(f"Duplicate ZIP path: {entry.filename}")
            seen.add(key)
            target = directory.joinpath(*parts)
            if entry.is_dir():
                target.mkdir(parents=True, exist_ok=True)
            else:
                target.parent.mkdir(parents=True, exist_ok=True)
                with source.open(entry) as content, target.open("xb") as output:
                    shutil.copyfileobj(content, output)
    if (directory / "descriptor.mod").is_file():
        return directory
    children = list(directory.iterdir())
    if len(children) == 1 and children[0].is_dir():
        return children[0]
    return directory


def playset_rows(database, name):
    # The launcher database stays read-only, including when its schema is unsupported.
    uri = database.resolve().as_uri() + "?mode=ro"
    with contextlib.closing(sqlite3.connect(uri, uri=True)) as db:
        db.row_factory = sqlite3.Row
        selected = db.execute(
            "SELECT id,name FROM playsets WHERE NOT isRemoved AND "
            + ("isActive=1" if name is None else "(id=? OR name=?)"),
            () if name is None else (name, name)).fetchall()
        if len(selected) != 1:
            raise ValueError("Expected exactly one matching launcher playset")
        rows = db.execute(
            "SELECT m.name,m.steamId,m.remoteSteamId,m.gameRegistryId,m.dirPath,m.archivePath,p.position "
            "FROM playsets_mods p JOIN mods m ON m.id=p.modId "
            "WHERE p.playsetId=? AND p.enabled=1 ORDER BY p.position,m.id",
            (selected[0]["id"],)).fetchall()
        positions = [row["position"] for row in rows]
        if None in positions or len(set(positions)) != len(positions):
            raise ValueError("Missing or ambiguous enabled playset positions")
        return selected[0]["name"], rows


def launcher_layer(row, user, workshop_roots):
    steam_id = row["steamId"] or row["remoteSteamId"]
    registry = row["gameRegistryId"] or ""
    registered = pathlib.Path(registry)
    external = user / registered if registered.parts and registered.parts[0] == "mod" and ".." not in registered.parts else None
    if steam_id and re.fullmatch(r"[0-9]+", str(steam_id)):
        for root in workshop_roots:
            payload = root / str(steam_id)
            if (payload / "descriptor.mod").is_file():
                return payload / "descriptor.mod", payload
    for field in ("archivePath", "dirPath"):
        if not row[field]:
            continue
        payload = user / pathlib.Path(row[field])
        if payload.exists():
            embedded = payload / "descriptor.mod"
            descriptor = external if external and external.is_file() else embedded
            return descriptor, payload
    raise ValueError(f"Cannot locate enabled mod: {row['name']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("preview", type=pathlib.Path)
    parser.add_argument("game", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    parser.add_argument("--scratch", type=pathlib.Path, required=True)
    parser.add_argument("--layer", nargs=2, type=pathlib.Path, action="append", default=[])
    parser.add_argument("--launcher-db", type=pathlib.Path)
    parser.add_argument("--playset")
    parser.add_argument("--workshop", type=pathlib.Path, action="append", default=[])
    parser.add_argument("--list", action="store_true", help="Resolve the layer order without loading a scenario")
    args = parser.parse_args()
    layers = []
    if args.launcher_db:
        name, rows = playset_rows(args.launcher_db, args.playset)
        print(f"Playset {name!r}: {len(rows)} enabled mods", flush=True)
        layers.extend(launcher_layer(row, args.launcher_db.parent, args.workshop) for row in rows)
    layers.extend(args.layer)
    if args.list:
        for descriptor, payload in layers:
            print(f"{descriptor.name}\t{payload.name}")
        return 0
    args.scratch.mkdir(parents=True, exist_ok=True)
    args.output.mkdir(parents=True, exist_ok=True)
    command = [str(args.preview.resolve()), str(args.game.resolve()), str(args.output.resolve())]
    with tempfile.TemporaryDirectory(prefix="eu4-zip-", dir=args.scratch) as temporary:
        for index, (descriptor, payload) in enumerate(layers):
            if payload.is_file():
                payload = mount_zip(payload, pathlib.Path(temporary) / str(index))
                if not descriptor.is_file():
                    descriptor = payload / "descriptor.mod"
            if not descriptor.is_file() or not payload.is_dir():
                raise ValueError(f"Missing descriptor or payload: {descriptor}, {payload}")
            command.extend(("--layer", str(descriptor.resolve()), str(payload.resolve())))
        return subprocess.run(command, check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())
