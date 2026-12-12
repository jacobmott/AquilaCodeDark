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
from camera_pressure_hull import prepare_pressure_hull
from carrier_battery_deck import prepare_decks
from hangar_mesh import PORT, SOURCES, carve, prepare

OUT = ROOT / ".runtime/carrier-impacts-r323"
PROJECT = OUT / "Aquila/Aquila.uproject"
GAME = OUT / "package/Windows/Aquila.exe"


def package(out=OUT):
    project = out / "Aquila/Aquila.uproject"
    if project.is_file():
        shutil.copytree(ROOT / "native/Aquila/Source", project.parent / "Source", dirs_exist_ok=True)
    else:
        project = ROOT / "native/Aquila/Aquila.uproject"
    run_log([ENGINE / "Build/BatchFiles/RunUAT.bat", "BuildCookRun", f"-project={project}", "-noP4",
             "-platform=Win64", "-clientconfig=Development", "-ubtargs=-MaxParallelActions=3 -NoUBTMakefiles",
             "-build", "-cook", "-stage", "-pak", "-package",
             "-archive", f"-archivedirectory={out/'package'}", "-utf8output"], out / "package.log")


def build(out=OUT):
    project = out / "Aquila/Aquila.uproject"
    version = json.loads((ENGINE / "Build/Build.version").read_bytes())
    if [version[k] for k in ("MajorVersion", "MinorVersion", "PatchVersion")] != [5, 8, 4]:
        raise RuntimeError("The boarding build uses Unreal Engine 5.8.4")
    for folder in ("Content", "Config", "Source", "Shaders"):
        shutil.copytree(ROOT / "native/Aquila" / folder, project.parent / folder, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("BoardingReview"))
    config = json.loads((ROOT / "native/Aquila/Aquila.uproject").read_bytes())
    for plugin in ("PythonScriptPlugin", "EditorScriptingUtilities"):
        if not any(item["Name"] == plugin for item in config["Plugins"]):
            config["Plugins"].append(dict(Name=plugin, Enabled=True))
    write(project, config)
    run_log([ENGINE / "Build/BatchFiles/Build.bat","AquilaEditor","Win64","Development",f"-Project={project}",
             "-WaitMutex","-NoUBTMakefiles","-NoHotReloadFromIDE"], out / "editor-build.log")
    import_carriers(project, out)
    package(out)


def import_carriers(project, out, primary=False):
    out.mkdir(parents=True, exist_ok=True)
    ships = json.loads(SOURCES.read_bytes())["ships"]
    if primary and not any((ROOT / s["review_export"]["path"]).is_file() for s in ships.values()):
        print("Local reviewed hull exports absent. The foundation hulls are available.")
        return
    impacts = primary or out.name == "carrier-impacts-r323"
    volley = impacts or out.name in ("carrier-volley-r319", "carrier-energy-r320")
    if volley:
        from carrier_volley_parts import build as build_barrels
        build_barrels()
        if impacts:
            build_barrels(energy=True)
    if volley or out.name in ("carrier-flush-r315","carrier-stow-r316"):
        from carrier_battery_hull import record
        study = "carrier-stow-r316" if volley else out.name
        folder = ROOT / "Assets/ShipConcepts" / study
        decks = {name:record(folder / key / "deck.glb") for name,key in (("Delta","delta-tree"),("Glacier","glacier-tongue"))}
    else:
        columns = out.name in ("carrier-columns-r313","carrier-articulation-r314")
        decks = prepare_decks(out, ships, columns=columns) if columns or out.name == "carrier-batteries-r312" else {}
    write(out / "port-origins.json", PORT)
    for name, key in (("Delta","delta-tree"), ("Glacier","glacier-tongue")):
        prepare(decks.get(name, ships[key]["review_export"]), name, out, carve)
        prepare_pressure_hull(name, ships[key]["review_export"], out)
        if primary:
            from carrier_wreck_mesh import build as build_wreck
            build_wreck(name)
    plugins = ["-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities", "-AquilaPrepareReviewedCarriers"] if primary else []
    run_log([ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe", project, "-run=pythonscript",
             f"-script={Path(__file__).with_name('boarding_review_import.py').resolve()}", *plugins, "-unattended", "-NullRHI",
             "-nosound", "-NoSplash", "-NoCrashDialog", f"-UserDir={out/'import-user'}",
             f"-ABSLOG={out/'import.log'}"], out / "import-console.log")


def launch(visible, test="passenger", ship="DeltaTree", *, full_orbit=False, compare_upright=False, walk=False, out=OUT, study_fittings=False, frame_shield_passage=False, impact_color_view=None):
    game = out / "package/Windows/Aquila.exe"
    manual=test=="manual"
    stamp=datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    upright_comparison = not visible and test=="camera" and compare_upright and not full_orbit
    suite = "camera-upright" if upright_comparison else test
    if impact_color_view:
        if visible or test != "impacts" or impact_color_view not in ("close", "wide"):
            raise ValueError("Impact color captures use the isolated close or wide impact test.")
        suite = f"impact-colors-{impact_color_view}"
    dest=out / ("play" if visible else f"verify-{suite}") / stamp
    saves=dest / "Campaign"
    saves.mkdir(parents=True)
    before=journals()
    write(dest / "journals-before.json", before)
    print(dest, flush=True)
    combat = test in ("combat", "volley", "energy", "impacts", "turret-duel")
    mode = ["-AquilaMode=Simulator", "-AquilaDuelSetup"] if combat else [
        "-AquilaMode=Boarding", f"-AquilaBoardingShip={ship}", "-AquilaHangar"]
    if test == "turret-duel":
        mode = ["-AquilaMode=Simulator", f"-AquilaWatchTurretDuel={ship}"]
        if frame_shield_passage:
            mode.append("-AquilaFrameShieldPassage")
    args=[str(game), *mode, "-windowed",
          "-NoSplash", f"-UserDir={dest/'User'}", f"-AquilaSaveDir={saves}", f"-ABSLOG={dest/'game.log'}",
          "-ResX=1440","-ResY=810"]
    if full_orbit:
        args.append("-AquilaFullVerticalOrbit")
    if manual:
        args.append("-AquilaManualHangar")
    walking_start = walk or test in ("crew","walking")
    if walking_start:
        args.append("-AquilaBoardingStart=Walk")
    if visible:
        child=subprocess.Popen(args, cwd=game.parent, close_fds=True,
                               creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP)
        write(dest / "launch.json", dict(boot_pid=child.pid, utc=stamp, starting_ship=ship, combat_fitting="-AquilaDuelSetup" in mode,
              passenger=not combat and not manual and not walking_start, walking=walking_start,
              full_vertical_orbit=not combat and not manual, input_sent=False))
        return dest
    tests={"manual":"Aquila.Boarding.LowerHangar.BothShips","passenger":"Aquila.Boarding.PassengerSurvey.BothCarriers",
           "camera":"Aquila.Boarding.SurveyCameras.BothCarriers","walking":"Aquila.Boarding.WalkingOrbit.BothCarriers",
           "crew":"Aquila.Boarding.CrewWalk.BothCarriers","combat":"Aquila.Input.DuelBridge.Window",
           "volley":"Aquila.Input.CarrierVolley.BothShips", "energy":"Aquila.Input.CarrierVolley.Energy",
           "impacts":"Aquila.Input.CarrierVolley.Impacts","turret-duel":"Aquila.Input.SpatialTurretDuel.DirectLaunch"}
    test_name=tests[test]
    if test=="camera":
        if full_orbit:
            test_name="Aquila.Boarding.SurveyCameras.FullVerticalOrbit"
        elif upright_comparison:
            args.append("-AquilaCompareVerticalOrbit")
    if test in ("camera","walking","crew"):
        args.append("-AquilaReviewCameraInput")
    if test in ("volley", "energy", "impacts"):
        args.append(f"-AquilaVolleyFrames={dest/'frames'}")
        if impact_color_view:
            args.append("-AquilaImpactColorReview")
            if impact_color_view == "wide":
                args.append("-AquilaWideImpacts")
        if study_fittings:
            args.append("-AquilaVerifyStudyFittings")
    elif test=="combat":
        args.extend(("-AquilaCheckCarrierGuns", f"-AquilaDuelBridgeFrames={dest/'frames'}"))
    if test=="crew":
        # Advance the accelerated walking test by even frames while loading each carrier and saving its views.
        args.extend(("-benchmark","-fps=60"))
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
    return check_results(dest, test, test_name, upright_comparison)


def check_results(dest, test, test_name, upright_comparison=False):
    report=json.loads((dest / "report/index.json").read_text(encoding="utf-8-sig"))
    if test == "turret-duel":
        [result] = report["tests"]
        if result["fullTestPath"] != test_name or result["state"] != "Success" or result["errors"]:
            raise RuntimeError(f"Inspect the direct turret duel launch in {dest}")
        return dest
    if test in ("volley", "energy", "impacts"):
        [result] = report["tests"]
        if result["fullTestPath"] != test_name or result["state"] != "Success" or result["errors"]:
            raise RuntimeError(f"Inspect the carrier firing results in {dest}")
        takes = {"delta-twin":36, "glacier-twin":36, "delta-kinetic":40, "glacier-kinetic":40,
                 "crossfire":151, "fleet":138}
        if test == "energy":
            takes = {"delta-plasma":52, "delta-pulse":52, "glacier-plasma":52, "glacier-pulse":52,
                     "energy-duel":252, "energy-fleet":138}
        if test == "impacts":
            takes = {f"{ship}-{surface}":34 for ship in ("delta","glacier") for surface in ("shield","armor","hull")}
        for name, count in takes.items():
            for frame in range(count):
                path = dest / "frames" / f"{name}-{frame:03d}.png"
                with Image.open(path) as image:
                    sample = np.asarray(image.convert("L").resize((80,45)))
                    if image.size != (1440,810) or np.count_nonzero(sample > 28) < 12:
                        raise RuntimeError(f"Empty or incomplete firing capture in {path}")
        return dest
    if test == "combat":
        outcome = report["tests"][0] if len(report["tests"]) == 1 else {}
        if outcome.get("fullTestPath") != test_name or outcome.get("state") != "Success":
            raise RuntimeError(f"Inspect the combat fitting and bridge results in {dest}")
        shots = ["delta-fitting", "fitting", "delta-mount", "glacier-mount"]
        if dest.parents[1].name in ("carrier-stow-r316","carrier-volley-r319","carrier-energy-r320","carrier-impacts-r323"):
            messages = [entry["event"]["message"] for entry in outcome["entries"]]
            if not any("all 120 turrets disappeared" in message for message in messages):
                raise RuntimeError(f"The duel did not complete its firing and stowing cycle in {dest}")
            shots.extend(("delta-cruise", "glacier-cruise"))
        for shot in shots:
            with Image.open(dest/"frames"/(shot + ".png")) as frame:
                if frame.size != (1440, 810):
                    raise ValueError(f"Unexpected combat view size in {shot}")
        return dest
    views={"manual":("exterior","approach","open","hangar","berth","ramp","storage","crew"),
           "walking":("walking-ramp","walking-side","walking-airlock","walking-interior"),
           "crew":("crew-ramp","crew-aisle","crew-station"),
           "passenger":("seat-departure","seat-survey","seat-return","deck-departure","deck-return","deck-parked"),
           "camera":("seat-forward","seat-side","seat-aft","seat-past-aft","hull-contact","hangar-clearance","rotation-stop","rotation-wide","ride-orbit","ride-1200m","ride-3000m","spectator-free","spectator-berth","deck-overlook","carrier","carrier-below",
                     "follow-wide","follow-close","follow-turned","back-on-deck","crew-station")}[test]
    if upright_comparison:
        views+=("orbit-limit-roof","orbit-limit-keel")
    elif test=="camera":
        views+=("orbit-stern","orbit-roof","orbit-inverted","orbit-keel")
    expected={f"{name}-{view}.png" for name in ("delta","glacier") for view in views}
    if len(report["tests"])!=1:
        raise RuntimeError(f"Unexpected number of hangar tests in {dest}")
    outcome=report["tests"][0]
    warnings=[entry["event"]["message"] for entry in outcome["entries"] if entry["event"]["type"]=="Warning"]
    shader_timing_only=warnings and all(w.startswith("LogShaderLibrary: Spent ") and "blocking wait for shader preload" in w for w in warnings)
    passed=report["succeeded"]==1 or (report.get("succeededWithWarnings")==1 and shader_timing_only)
    if (not passed or report["failed"] or outcome["errors"] or outcome["state"]!="Success"
            or outcome["fullTestPath"]!=test_name or {p.name for p in (dest/"frames").glob("*.png")} != expected):
        raise RuntimeError(f"Inspect the hangar results in {dest}")
    if test!="manual":
        if test=="camera" and not upright_comparison:
            from check_carrier_orbit import check_run, check_turn_path
            from check_passenger_orbit import check_ride
            check_run(dest)
            check_turn_path(dest)
            check_ride(dest)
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
        print("Both carriers passed the automatic crew assignment and manual handback." if test=="crew" else
              "Both carriers passed the walking orbit route." if test=="walking" else
              "Both carriers passed the observer camera controls." if test=="camera" else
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
    parser.add_argument("action",choices=("build","prepare","package","verify","play","duel"))
    parser.add_argument("--test",choices=("all","both","passenger","manual","camera","walking","crew","combat","volley","energy","impacts"),default="all",help="Select packaged verification coverage")
    parser.add_argument("--walk",action="store_true",help="Observe the crew member's automatic walk from Peregrine’s ramp.")
    parser.add_argument("--ship",choices=("DeltaTree","GlacierTongue"),default="DeltaTree",help="Starting carrier for play or the camera test")
    parser.add_argument("--full-orbit",action="store_true",help="Legacy full-orbit switch. In camera verification it also runs the upright comparison.")
    args=parser.parse_args()
    choice=args.action
    if args.test!="all" and choice!="verify": parser.error("--test applies to verify")
    if args.walk and choice!="play": parser.error("--walk applies to play")
    if args.ship!="DeltaTree" and not (choice=="play" or (choice=="verify" and args.test in ("camera","walking","crew"))):
        parser.error("--ship applies to play or a camera verification")
    out=OUT
    out.mkdir(parents=True,exist_ok=True)
    if choice=="build": build(out)
    elif choice=="prepare": import_carriers(ROOT/"native/Aquila/Aquila.uproject", ROOT/".runtime/native-carrier-prep", primary=True)
    elif choice=="package": package(out)
    elif choice=="duel": launch(True,test="combat",out=out)
    elif choice=="play": launch(True,ship=args.ship,full_orbit=args.full_orbit,walk=args.walk)
    else:
        if args.full_orbit and args.test in ("all","camera"):
            launch(False,test="camera",ship=args.ship,compare_upright=True,out=out)
        for suite in ("crew","walking","camera","passenger","manual","combat","volley","energy","impacts"):
            if args.test in ("all",suite) or (args.test=="both" and suite in ("passenger","manual")):
                launch(False,test=suite,ship=args.ship,full_orbit=args.full_orbit)
