"""Run the SDK comparison on a text save or a ZIP containing text gamestate."""
import argparse
import pathlib
import shutil
import subprocess
import tempfile
import zipfile


def compare(executable, game, save, report, scratch):
    command = [str(executable.resolve()), str(game.resolve())]
    if not zipfile.is_zipfile(save):
        return subprocess.run(command + [str(save.resolve()), str(report.resolve())], check=False).returncode
    scratch.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(save) as archive, tempfile.TemporaryDirectory(dir=scratch) as directory:
        states = [entry for entry in archive.infolist() if entry.filename == "gamestate"]
        if len(states) != 1 or states[0].file_size > 256 * 1024**2:
            raise ValueError("Expected one ZIP gamestate member no larger than 256 MiB")
        staged = pathlib.Path(directory) / "gamestate"
        with archive.open(states[0]) as source, staged.open("xb") as destination:
            magic = source.readline(16)
            if magic.rstrip(b"\r\n") != b"EU4txt":
                raise ValueError("ZIP gamestate must contain EU4txt")
            destination.write(magic)
            shutil.copyfileobj(source, destination)
        command += [str(staged), str(report.resolve())]
        metadata = [entry for entry in archive.infolist() if entry.filename == "meta"]
        if metadata:
            if len(metadata) != 1 or metadata[0].file_size > 1024**2:
                raise ValueError("Expected at most one ZIP meta member no larger than 1 MiB")
            staged_meta = pathlib.Path(directory) / "meta"
            with archive.open(metadata[0]) as source, staged_meta.open("xb") as destination:
                shutil.copyfileobj(source, destination)
            command.append(str(staged_meta))
        return subprocess.run(command, check=False).returncode


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("executable", "game", "save", "report", "scratch"):
        parser.add_argument(key, type=pathlib.Path)
    args = parser.parse_args()
    raise SystemExit(compare(args.executable, args.game, args.save, args.report, args.scratch))
