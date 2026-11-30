"""Build, verify or open Peregrine's isolated survey flight on the two research carriers."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import shutil
import subprocess
import numpy as np
from PIL import Image

from boarding_review_run import ENGINE, ROOT, journals, run_log, write
from hangar_mesh import PORT, SOURCES, carve, prepare

OUT = ROOT / ".runtime/spectator-flight-r286"
PROJECT = OUT / "Aquila/Aquila.uproject"
GAME = OUT / "package/Windows/Aquila.exe"


def package():
    shutil.copytree(ROOT / "native/Aquila/Source", PROJECT.parent / "Source", dirs_exist_ok=True)
    run_log([ENGINE / "Build/BatchFiles/RunUAT.bat", "BuildCookRun", f"-project={PROJECT}", "-noP4",
             "-platform=Win64", "-clientconfig=Development", "-ubtargs=-MaxParallelActions=3",
             "-build", "-cook", "-stage", "-pak", "-package",
             "-archive", f"-archivedirectory={OUT/'package'}", "-utf8output"], OUT / "package.log")


def build():
    version = json.loads((ENGINE / "Build/Build.version").read_bytes())
    if [version[k] for k in ("MajorVersion", "MinorVersion", "PatchVersion")] != [5, 8, 4]:
        raise RuntimeError("The boarding build uses Unreal Engine 5.8.4")
    for folder in ("Content", "Config", "Source"):
        shutil.copytree(ROOT / "native/Aquila" / folder, PROJECT.parent / folder, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("BoardingReview"))
    config = json.loads((ROOT / "native/Aquila/Aquila.uproject").read_bytes())
    for plugin in ("PythonScriptPlugin", "EditorScriptingUtilities"):
        if not any(item["Name"] == plugin for item in config["Plugins"]):
            config["Plugins"].append(dict(Name=plugin, Enabled=True))
    write(PROJECT, config)
    write(OUT / "port-origins.json", PORT)
    ships = json.loads(SOURCES.read_bytes())["ships"]
    for name, key in (("Delta","delta-tree"), ("Glacier","glacier-tongue")):
        prepare(ships[key]["review_export"], name, OUT, carve)
    run_log([ENGINE / "Build/BatchFiles/Build.bat","AquilaEditor","Win64","Development",f"-Project={PROJECT}",
             "-WaitMutex","-NoHotReloadFromIDE"], OUT / "editor-build.log")
    run_log([ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe", PROJECT, "-run=pythonscript",
             f"-script={Path(__file__).with_name('boarding_review_import.py').resolve()}", "-unattended", "-NullRHI",
             "-nosound", "-NoSplash", "-NoCrashDialog", f"-UserDir={OUT/'import-user'}",
             f"-ABSLOG={OUT/'import.log'}"], OUT / "import-console.log")
    package()


def launch(visible, test="passenger", ship="DeltaTree"):
    manual=test=="manual"
    stamp=datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    dest=OUT / ("play" if visible else f"verify-{test}") / stamp
    saves=dest / "Campaign"
    saves.mkdir(parents=True)
    before=journals()
    write(dest / "journals-before.json", before)
    print(dest, flush=True)
    args=[str(GAME), "-AquilaMode=Boarding", f"-AquilaBoardingShip={ship}", "-AquilaHangar", "-windowed",
          "-NoSplash", f"-UserDir={dest/'User'}", f"-AquilaSaveDir={saves}", f"-ABSLOG={dest/'game.log'}",
          "-ResX=1440","-ResY=810"]
    if manual:
        args.append("-AquilaManualHangar")
    if visible:
        child=subprocess.Popen(args, cwd=GAME.parent, close_fds=True,
                               creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP)
        write(dest / "launch.json", dict(boot_pid=child.pid, utc=stamp, starting_ship=ship, passenger=not manual, input_sent=False))
        return dest
    tests={"manual":"Aquila.Boarding.LowerHangar.BothShips","passenger":"Aquila.Boarding.PassengerSurvey.BothCarriers",
           "camera":"Aquila.Boarding.SurveyCameras.BothCarriers"}
    test_name=tests[test]
    if test=="camera":
        args.append("-AquilaReviewCameraInput")
    try:
        run_log([*args,"-RenderOffscreen","-unattended","-NoCrashDialog","-nosound","-ForceRes",
                 f"-AquilaReviewFrames={dest/'frames'}", f"-ReportExportPath={dest/'report'}",
                 f"-ExecCmds=Automation RunTests {test_name}",
                 "-TestExit=Automation Test Queue Empty"], dest / "console.log")
    finally:
        after=journals()
        write(dest / "journals-after.json", after)
        if before!=after or any(saves.iterdir()):
            raise RuntimeError(f"Journals changed during verification: {dest}")
    report=json.loads((dest / "report/index.json").read_text(encoding="utf-8-sig"))
    views={"manual":("exterior","approach","open","hangar","berth","ramp","storage","crew"),
           "passenger":("seat-departure","seat-survey","seat-return","deck-departure","deck-return","deck-parked"),
           "camera":("seat-forward","seat-side","seat-aft","seat-past-aft","hangar-clearance","ride-orbit","ride-1200m","ride-3000m","spectator-free","spectator-berth","deck-overlook","carrier","carrier-below",
                     "follow-wide","follow-close","back-on-deck","crew-station")}[test]
    expected={f"{name}-{view}.png" for name in ("delta","glacier") for view in views}
    if (report["succeeded"]!=1 or report["failed"] or len(report["tests"])!=1 or report["tests"][0]["errors"]
            or report["tests"][0]["fullTestPath"]!=test_name or {p.name for p in (dest/"frames").glob("*.png")} != expected):
        raise RuntimeError(f"Inspect the hangar results in {dest}")
    if not manual:
        readings={}
        for filename in sorted(expected):
            with Image.open(dest/"frames"/filename) as frame:
                if frame.size!=(1440,810):
                    raise RuntimeError(f"Unexpected survey camera resolution: {filename}")
                scene=np.asarray(frame.convert("L"))[155:725,80:1360]
            readings[filename]=dict(bright_fraction=float((scene>32).mean()),contrast=float(scene.std()))
            if readings[filename]["contrast"]<5.:
                raise RuntimeError(f"Empty survey view: {filename}")
        write(dest/"frame-checks.json",readings)
        print("Both carriers passed the observer camera controls." if test=="camera" else
              "Both passenger rides and both uncrewed flights passed.",flush=True)
        return dest
    # Collision alone cannot detect a missing hull draw or a flight deck washed out by its floods.
    readings={}
    for ship in ("delta","glacier"):
        with Image.open(dest/"frames"/f"{ship}-approach.png") as approach:
            if approach.size!=(1440,810):
                raise RuntimeError("Unexpected approach camera resolution")
            hull=np.asarray(approach.convert("RGB"))[150:410,70:390].max(axis=2)
        with Image.open(dest/"frames"/f"{ship}-storage.png") as storage:
            floor=np.asarray(storage.convert("L"))[602:724,100:1340]
        readings[ship]=dict(visible_skin_fraction=float((hull>34).mean()),mean_deck_brightness=float(floor.mean()))
    write(dest/"frame-checks.json",readings)
    if any(row["visible_skin_fraction"]<.12 or not 10.<row["mean_deck_brightness"]<180. for row in readings.values()):
        raise RuntimeError(f"Inspect the cold-start exterior and hangar lighting in {dest}")
    print("Both packaged fly-in, walking and departure routes passed.", flush=True)
    return dest


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action",choices=("build","package","verify","play"))
    parser.add_argument("--test",choices=("all","both","passenger","manual","camera"),default="all",help="Select packaged verification coverage")
    parser.add_argument("--ship",choices=("DeltaTree","GlacierTongue"),default="DeltaTree",help="Starting carrier for interactive play")
    args=parser.parse_args()
    choice=args.action
    if args.test!="all" and choice!="verify": parser.error("--test applies to verify")
    if args.ship!="DeltaTree" and choice!="play": parser.error("--ship applies to play")
    OUT.mkdir(parents=True,exist_ok=True)
    if choice=="build": build()
    elif choice=="package": package()
    elif choice=="play": launch(True,ship=args.ship)
    else:
        for suite in ("camera","passenger","manual"):
            if args.test in ("all",suite) or (args.test=="both" and suite!="camera"):
                launch(False,test=suite)
