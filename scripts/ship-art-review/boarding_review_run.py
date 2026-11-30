"""Build or verify the reviewed boarding ships in a separate local Windows project."""
import argparse
from datetime import datetime, timezone
from hashlib import sha256
import json
import os
from pathlib import Path
import shutil
import subprocess

from boarding_review_mesh import OUT, ROOT, SOURCES, prepare

ENGINE = Path("C:/Program Files/Epic Games/UE_5.8/Engine")
PROJECT = OUT / "Aquila/Aquila.uproject"
GAME = OUT / "package/Windows/Aquila.exe"
LIVE = ROOT / ".runtime/expedition-windows-r101/20261119T020630Z/Campaign"
DESKTOP = ROOT / ".runtime/combat-simulator-r119/package/Windows/Aquila/Saved/Campaign"


def write(path, value):
    path.write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def journals():
    with os.scandir(LIVE) as rows:
        entries = [(r.name, s.st_size, s.st_mtime_ns) for r in rows if r.name.endswith(".json") and (s := r.stat())]
    latest = LIVE / max(entries, key=lambda row: row[2])[0]
    tip = json.loads(latest.read_bytes())
    parent_path = LIVE / (tip["parentRevisionId"] + ".json")
    parent = json.loads(parent_path.read_bytes())
    inventory = sha256()
    for row in sorted(entries):
        inventory.update(repr(row).encode())
    return dict(live_count=len(entries), live_inventory=inventory.hexdigest(), revision=tip["sequence"],
                parent=parent["sequence"], linked=parent["revisionId"] == tip["parentRevisionId"],
                tip_sha256=digest(latest), parent_sha256=digest(parent_path), phase=tip["expedition"], helm=tip["order"],
                desktop={path.name: digest(path) for path in sorted(DESKTOP.glob("*.json"))})


def run_log(args, log):
    with log.open("wb") as out:
        subprocess.run([str(x) for x in args], cwd=ROOT, stdout=out, stderr=subprocess.STDOUT,
                       creationflags=subprocess.CREATE_NO_WINDOW, check=True)


def build():
    version = json.loads((ENGINE / "Build/Build.version").read_bytes())
    assert [version[k] for k in ("MajorVersion", "MinorVersion", "PatchVersion")] == [5, 8, 4]
    source = ROOT / "native/Aquila"
    for folder in ("Config", "Source", "Content"):
        shutil.copytree(source / folder, PROJECT.parent / folder, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("BoardingReview"))
    config = json.loads((source / "Aquila.uproject").read_bytes())
    for plugin in ("PythonScriptPlugin", "EditorScriptingUtilities"):
        if not any(entry["Name"] == plugin for entry in config["Plugins"]):
            config["Plugins"].append(dict(Name=plugin, Enabled=True))
    write(PROJECT, config)
    ships = json.loads(SOURCES.read_bytes())["ships"]
    for ship, name in (("delta-tree", "Delta"), ("glacier-tongue", "Glacier")):
        prepare(ships[ship]["review_export"], name)
    run_log([ENGINE / "Build/BatchFiles/Build.bat", "AquilaEditor", "Win64", "Development",
             f"-Project={PROJECT}", "-WaitMutex", "-NoHotReloadFromIDE"], OUT / "editor-build.log")
    run_log([ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe", PROJECT, "-run=pythonscript",
             f"-script={Path(__file__).with_name('boarding_review_import.py').resolve()}", "-unattended", "-NullRHI",
             "-nosound", "-NoSplash", "-NoCrashDialog", f"-UserDir={OUT/'import-user'}",
             f"-ABSLOG={OUT/'import.log'}"], OUT / "import-console.log")
    run_log([ENGINE / "Build/BatchFiles/RunUAT.bat", "BuildCookRun", f"-project={PROJECT}", "-noP4", "-platform=Win64",
             "-clientconfig=Development", "-build", "-cook", "-stage", "-pak", "-package", "-archive",
             f"-archivedirectory={OUT/'package'}", "-utf8output"], OUT / "package.log")


def verify():
    dest = OUT / datetime.now(timezone.utc).strftime("verify-%Y%m%dT%H%M%SZ")
    saves = dest / "Campaign"
    saves.mkdir(parents=True)
    before = journals()
    write(dest / "journals-before.json", before)
    print("Running the packaged boarding test.", dest, flush=True)
    try:
        run_log([GAME, "-AquilaMode=Boarding", "-AquilaBoardingShip=DeltaTree", "-AquilaReviewedBoarding",
                 f"-AquilaSaveDir={saves}", f"-UserDir={dest/'User'}", "-RenderOffscreen", "-unattended",
                 "-NoCrashDialog", "-NoSplash", "-nosound", "-windowed", "-ForceRes", "-ResX=1440", "-ResY=810",
                 f"-AquilaReviewFrames={dest/'frames'}", f"-ABSLOG={dest/'game.log'}", f"-ReportExportPath={dest/'report'}",
                 "-ExecCmds=Automation RunTests Aquila.Boarding.ReviewedFit.DeltaThenGlacier",
                 "-TestExit=Automation Test Queue Empty"], dest / "console.log")
    finally:
        after = journals()
        write(dest / "journals-after.json", after)
        if before != after or any(saves.iterdir()):
            raise RuntimeError("Journal comparison failed")
    report = json.loads((dest / "report/index.json").read_bytes().decode("utf-8-sig"))
    tests = report["tests"]
    log = (dest / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    expected = {f"{ship}-{view}.png" for ship in ("delta", "glacier")
                for view in ("ramp", "exterior", "berth", "airlock", "destination")}
    if (report["succeeded"] != 1 or report["failed"] or len(tests) != 1 or tests[0]["errors"]
            or log.count("Reviewed dock support seated") != 8 or "Aquila save:" in log
            or {p.name for p in (dest / "frames").glob("*.png")} != expected):
        raise RuntimeError(f"Inspect the boarding results in {dest}")
    print("Both routes passed.", dest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("build", "verify"))
    options = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    (build if options.action == "build" else verify)()
