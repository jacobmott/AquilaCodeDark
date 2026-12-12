"""Build, verify, or play the isolated Delta Tree turret exercise on Windows."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import subprocess
from PIL import Image

from aquila_engine import ENGINE, check_package
from boarding_review_run import ROOT, journals, run_log, write
from hangar_run import package

OUT = ROOT / ".runtime/carrier-turret-trial-r332"
PROJECT = ROOT / "native/Aquila/Aquila.uproject"
GAME = OUT / "package/Windows/Aquila.exe"
HERE = Path(__file__).resolve().parent
MODE = ["-AquilaMode=Simulator", "-AquilaDuelSetup", "-AquilaTurretTrial"]


def build():
    blender = Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Blender Foundation/Blender 5.3/blender.exe"
    run_log([blender, "-b", "--factory-startup", "--python-exit-code", "1", "--python",
             HERE/"carrier_trial_shell.py"], OUT/"shell.log")
    run_log([ENGINE/"Binaries/Win64/UnrealEditor-Cmd.exe", PROJECT, "-run=pythonscript",
             f"-script={HERE/'carrier_trial_import.py'}",
             "-unattended", "-NullRHI", "-NoSplash", "-nosound", "-NoCrashDialog",
             f"-UserDir={OUT/'import-user'}", f"-ABSLOG={OUT/'import.log'}"], OUT/"import-console.log")
    package(OUT)


def launch(play, *, out=OUT, game=GAME, glacier=False, exchange=False):
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    dest = out / ("play" if play else "verify") / stamp
    saves = dest / "Campaign"
    saves.mkdir(parents=True)
    args = [str(game), *MODE, *(["-AquilaGlacierTurretTrial"] if glacier else []), "-windowed", "-NoSplash", "-ResX=1280", "-ResY=720",
            f"-AquilaSaveDir={saves}", f"-UserDir={dest/'User'}", f"-ABSLOG={dest/'game.log'}"]
    print(dest, flush=True)
    before = journals()
    write(dest/"journals-before.json", before)
    if play:
        check_package(game)
        child = subprocess.Popen(args, cwd=game.parent, close_fds=True,
                                 creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP)
        write(dest/"launch.json", dict(pid=child.pid, mode="Glacier turret trial" if glacier else "Delta turret trial", input_sent=False))
        return
    try:
        run_log([*args, "-RenderOffscreen", "-unattended", "-NoCrashDialog", "-nosound", "-ForceRes",
                 f"-AquilaTrialFrames={dest/'frames'}", f"-ReportExportPath={dest/'report'}",
                 "-ExecCmds=Automation RunTests Aquila.Input.TurretDamageTrial",
                 "-TestExit=Automation Test Queue Empty"], dest/"console.log")
    finally:
        after = journals()
        write(dest/"journals-after.json", after)
        if before != after or any(saves.iterdir()):
            raise RuntimeError(f"Inspect journal comparison in {dest}")
    result = json.loads((dest/"report/index.json").read_text(encoding="utf-8-sig"))
    [trial] = result["tests"]
    if trial["state"] != "Success" or trial["errors"]:
        raise RuntimeError(f"Inspect trial results in {dest}")
    cases = ("feed", "shield", "armor", "breach", "barrel", "power", "spill", "ignition")
    for case in cases + (("exchange",) if exchange else ()):
        count = 240 if case == "exchange" else 167 if case == "feed" else 112
        paths = sorted((dest/"frames").glob(case+"-*.png"))
        if [f.name for f in paths] != [f"{case}-{i:03d}.png" for i in range(count)]:
            raise RuntimeError(f"Incomplete {case} capture in {dest}")
    for filename in ("feed-000.png", "carrier-deck.png", "cutaway-controls.png"):
        with Image.open(dest/"frames"/filename) as frame:
            if frame.size != (1280, 720):
                raise RuntimeError(f"Unexpected frame size for {filename} in {dest}")
    print("All nine cases passed." if exchange else "All eight cases passed.", flush=True)
    return dest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("build", "verify", "play"))
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    if args.action == "build":
        build()
    else:
        launch(args.action == "play")
