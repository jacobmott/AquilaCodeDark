"""Package, test or open the ordinary carrier duel with the fitted twin in view."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re

import numpy as np
from PIL import Image

from boarding_review_run import ENGINE, ROOT, journals, run_log, write
from hangar_run import launch, package
from turret_trial import launch as run_trial


OUT = ROOT / ".runtime/carrier-turret-power-r353"
TEST = "Aquila.Input.SpatialTurretDuel.BothShips"


def prepare_fractures(project):
    ships = (("delta-tree", "Delta"), ("glacier-tongue", "Glacier"))
    required = [f"StaticMeshes/{part}{side}{index}.uasset" for side in ("A", "B")
                for part, indices in (("Stump", ("",)), ("Shard", range(3)), ("Chip", range(2))) for index in indices]
    required.append("Materials/Freshly_torn_alloy.uasset")
    if all((project.parent / "Content/Foundation/CarrierRig" / ship / (ship+"Fracture") / path).is_file()
           for _, ship in ships for path in required):
        return
    scripts = Path(__file__).resolve().parent
    art = ROOT / "Assets/ShipConcepts/carrier-barrel-fracture-r339"
    if not all((art / slug / (ship+"Fracture.glb")).is_file() for slug, ship in ships):
        blender = Path(os.environ["ProgramFiles"]) / "Blender Foundation/Blender 5.3/blender.exe"
        run_log([blender, "-b", "--factory-startup", "--python-exit-code", "1", "--python", scripts / "turret_fracture_blender.py"], OUT / "blender.log")
    run_log([ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe", project, "-run=pythonscript",
             f"-script={scripts / 'turret_fracture_import.py'}",
             "-unattended", "-NullRHI", "-nosound", "-NoSplash", "-NoCrashDialog", f"-UserDir={OUT/'import-user'}",
             f"-ABSLOG={OUT/'import.log'}"], OUT / "import-console.log")


def build_package():
    project = ROOT / "native/Aquila/Aquila.uproject"
    run_log([ENGINE / "Build/BatchFiles/Build.bat", "AquilaEditor", "Win64", "Development",
             f"-Project={project}", "-WaitMutex", "-NoUBTMakefiles", "-MaxParallelActions=3"], OUT / "editor-build.log")
    prepare_fractures(project)
    run_log([ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe", project, "-run=AquilaContent", "-ImpactMaterialOnly", "-DamageMaterialsOnly", "-ShieldMaterialsOnly",
             "-unattended", "-NullRHI", "-stdout", "-FullStdOutLogOutput"], OUT / "impact-material.log")
    package(OUT)


def check_angles(folder, ship):
    stats = {}
    for angle in ("quarter", "side", "above", "behind-hull", "without-hull"):
        def pixels(suffix):
            with Image.open(folder / f"{ship}-{angle}{suffix}.png") as frame:
                if frame.size != (1280, 720):
                    raise ValueError(f"Wrong viewport size for {ship} {angle}")
                return np.asarray(frame.convert("RGB"), dtype=np.int16)
        lit, control = pixels(""), pixels("-control")
        # Both captures contain the same sparks, deck and damaged barrel. Only the volume was hidden.
        stronger = (lit[:, :, 0] - control[:, :, 0] > 18) & (lit[:, :, 0] - lit[:, :, 2] > 25)
        count = int(stronger[180:540, 320:960].sum())
        if angle == "behind-hull":
            if count > 8:
                raise RuntimeError(f"Expected opaque ship plating in front of the {ship} impact: {count} warm pixels")
        elif count < 80:
            raise RuntimeError(f"Missing visible impact on {ship} from {angle}: {count} warm pixels")
        stats[angle] = count
    return stats


def barrel_effect_pixels(folder, ship):
    def pixels(stage, label):
        with Image.open(folder / f"{ship}-{stage}-{label}.png") as image:
            # Both test cameras frame the twin here. Ignore distant decks and the rest of the viewport.
            return np.asarray(image.convert("RGB").crop((420, 0, 1030, 525)), dtype=np.int16)

    results = {}
    for stage in ("venting", "after"):
        normal, no_vent, no_heat = (pixels(stage, label) for label in ("0", "vent-off", "heat-off"))
        gas = normal - no_vent
        warm_gas = (gas[:, :, 0] - gas[:, :, 2] > 19) & (gas[:, :, 0] > 15) & (normal[:, :, 0] > normal[:, :, 2] + 30)
        hot = (normal[:, :, 0] - no_heat[:, :, 0] > 20) & (normal[:, :, 0] - normal[:, :, 2] > 30)
        counts = dict(vent_pixels=int((np.abs(gas).max(axis=2) > 12).sum()),
                      flame_pixels=int(warm_gas.sum()), hot_rim_pixels=int(hot.sum()))
        if counts["vent_pixels"] < 70 or counts["hot_rim_pixels"] < 20:
            raise ValueError(f"Missing visible damage on {ship} at {stage}: {counts}")
        results[stage] = counts
    if results["venting"]["flame_pixels"] < 50 or results["after"]["flame_pixels"] > .10 * results["venting"]["flame_pixels"]:
        raise ValueError(f"Expected a brief flame followed by smoke and hot metal on {ship}: {results}")
    return results


def verify():
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    run = OUT / "verify" / stamp
    saves = run / "Campaign"
    saves.mkdir(parents=True)
    before = journals()
    write(run / "journals-before.json", before)
    print(run, flush=True)
    try:
        run_log([
            OUT / "package/Windows/Aquila.exe", "-AquilaMode=Simulator", "-AquilaDuelSetup",
            "-RenderOffscreen", "-unattended", "-NoCrashDialog", "-nosound", "-NoSplash",
            "-windowed", "-ForceRes", "-ResX=1280", "-ResY=720",
            f"-UserDir={run/'User'}", f"-AquilaSaveDir={saves}", f"-ABSLOG={run/'game.log'}",
            f"-AquilaSpatialFrames={run/'frames'}", f"-ReportExportPath={run/'report'}",
            f"-ExecCmds=Automation RunTests {TEST}", "-TestExit=Automation Test Queue Empty",
        ], run / "console.log")
    finally:
        after = journals()
        write(run / "journals-after.json", after)
        if before != after or any(saves.iterdir()):
            raise RuntimeError(f"Inspect journal comparison in {run}")
    report = json.loads((run / "report/index.json").read_text(encoding="utf-8-sig"))
    [result] = report["tests"]
    if result["fullTestPath"] != TEST or result["state"] != "Success" or result["errors"]:
        raise RuntimeError(f"Inspect duel results in {run}")
    pixels = {}
    for ship in ("delta", "glacier"):
        sightlines = sorted((run / "frames/clearance").glob(f"{ship}-*.png"))
        if [p.name for p in sightlines] != [f"{ship}-{i:03d}.png" for i in range(80)]:
            raise RuntimeError(f"Incomplete {ship} deck clearance sequence in {run}")
        for path in (sightlines[0], sightlines[-1]):
            with Image.open(path) as frame:
                if frame.size != (1280, 720):
                    raise ValueError(f"Wrong viewport size for {path}")
        shots = sorted((run / "frames").glob(f"{ship}-*.png"))
        if len(shots) < 72 or [p.name for p in shots] != [f"{ship}-{i:03d}.png" for i in range(len(shots))]:
            raise RuntimeError(f"Incomplete {ship} duel in {run}")
        pixels[ship] = check_angles(run / "frames/angles", ship)
        for stage in ("before", "pieces", "venting", "after"):
            for view in range(2):
                with Image.open(run / f"frames/angles/{ship}-{stage}-{view}.png") as frame:
                    if frame.size != (1280, 720):
                        raise ValueError(f"Incomplete fracture detail for {ship} {stage} {view}")
                    if stage == "after":
                        rgb = np.asarray(frame.convert("RGB"), dtype=np.int16)
                        fire = (rgb[:, :, 0] > 175) & (rgb[:, :, 0] - rgb[:, :, 2] > 80)
                        if fire.mean() > .02:
                            raise ValueError(f"The impact flash still obscures the torn edge on {ship}, view {view}")
        pixels[ship].update(barrel_effect_pixels(run / "frames/angles", ship))
    write(run / "angle-pixels.json", pixels)
    return run


def wire_effect_pixels(folder):
    views = []
    for name in ("wire-on", "wire-arc-off", "wire-smoke-off"):
        with Image.open(folder / (name + ".png")) as frame:
            views.append(np.asarray(frame.convert("RGB").crop((615, 125, 850, 395)), dtype=np.int16))
    normal, no_arc, no_smoke = views
    blue = (normal[:, :, 2] - no_arc[:, :, 2] > 28) & (normal[:, :, 2] > normal[:, :, 0] + 8)
    smoke = np.abs(normal - no_smoke).max(axis=2) > 12
    pixels = dict(arc_pixels=int(blue.sum()), smoke_pixels=int(smoke.sum()))
    if pixels["arc_pixels"] < 16 or pixels["smoke_pixels"] < 45:
        raise ValueError(f"Missing visible electrical damage in {folder}: {pixels}")
    return pixels


def verify_cutaways():
    for ship in ("delta", "glacier"):
        run = run_trial(False, out=OUT / ship, game=OUT / "package/Windows/Aquila.exe",
                        glacier=ship == "glacier", exchange=True)
        write(run / "wire-pixels.json", wire_effect_pixels(run / "frames"))


def verify_passage():
    run = OUT / "verify-passage" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    saves = run / "Campaign"
    frames = run / "frames"
    saves.mkdir(parents=True)
    before = journals()
    write(run / "journals-before.json", before)
    print(run, flush=True)
    test = "Aquila.Input.PhaseShieldPassage.BothShips"
    try:
        run_log([OUT / "package/Windows/Aquila.exe", "-AquilaMode=Simulator", "-AquilaDuelSetup",
                 "-RenderOffscreen", "-unattended", "-NoCrashDialog", "-nosound", "-NoSplash",
                 "-windowed", "-ForceRes", "-ResX=1280", "-ResY=720",
                 f"-UserDir={run/'User'}", f"-AquilaSaveDir={saves}", f"-ABSLOG={run/'game.log'}",
                 f"-AquilaPhaseFrames={frames}", f"-ReportExportPath={run/'report'}",
                 f"-ExecCmds=Automation RunTests {test}", "-TestExit=Automation Test Queue Empty"], run / "console.log")
    finally:
        after = journals()
        write(run / "journals-after.json", after)
        if before != after or any(saves.iterdir()):
            raise RuntimeError(f"Inspect journal comparison in {run}")
    report = json.loads((run / "report/index.json").read_text(encoding="utf-8-sig"))
    [result] = report["tests"]
    if result["fullTestPath"] != test or result["state"] != "Success" or result["errors"]:
        raise RuntimeError(f"Inspect shield passage results in {run}")
    evidence = {}
    for ship in ("glacier", "delta"):
        [control] = frames.glob(f"{ship}-control-*.png")
        lit = frames / control.name.replace("-control", "")
        with Image.open(lit) as on, Image.open(control) as off:
            if on.size != (1280, 720) or off.size != on.size:
                raise ValueError(f"Unexpected viewport in {frames}")
            a, b = (np.asarray(im.convert("RGB"), dtype=np.int16) for im in (on, off))
        change = a - b
        cool = (change[:,:,1] > 22) & (change[:,:,2] > 20) & (change[:,:,1]-change[:,:,0] > 8)
        y, x = np.where(cool)
        if len(x) < 24:
            raise ValueError(f"Missing visible cyan passage on {ship}: {len(x)} pixels")
        evidence[ship] = dict(cyan_pixels=len(x), control=control.name, lit=lit.name,
                              frames=len(list(frames.glob(f"{ship}-[0-9]*.png"))))
        profile, control_profile = (frames / f"{ship}-profile{suffix}.png" for suffix in ("", "-off"))
        with Image.open(profile) as powered, Image.open(control_profile) as unpowered:
            if powered.size != (1280, 720) or powered.size != unpowered.size:
                raise ValueError(f"Incomplete hull profile for {ship}")
            delta = np.asarray(powered.convert("RGB"), dtype=np.int16) - np.asarray(unpowered.convert("RGB"), dtype=np.int16)
        y, x = np.where((delta[:,:,2] > 15) & (delta[:,:,2]-delta[:,:,0] > 7))
        if len(x) < 3000:
            raise ValueError(f"Missing visible hull field for {ship}")
        # The full silhouette should be visible, with space around the bow and stern.
        left, right = np.percentile(x, [0.1, 99.9])
        top, bottom = np.percentile(y, [0.1, 99.9])
        if left < 18 or right > 1262 or top < 18 or bottom > 702:
            raise ValueError(f"Clipped powered field for {ship}")
        evidence[ship].update(profile=profile.name, profile_control=control_profile.name, profile_blue_pixels=len(x))
        run_log(["ffmpeg", "-hide_banner", "-loglevel", "error", "-framerate", "30",
                 "-i", frames / f"{ship}-%03d.png", "-an", "-c:v", "libx264", "-crf", "17",
                 "-pix_fmt", "yuv420p", "-movflags", "+faststart", run / f"{ship}-shield-passage.mp4"],
                run / f"{ship}-encode.log", review=f"Shield passage review, {ship}")
    # Preserve normal simulation time for the comparison with an absorbed round.
    run_log(["ffmpeg", "-hide_banner", "-loglevel", "error",
             "-framerate", "60", "-i", frames / "glacier-%03d.png",
             "-framerate", "60", "-i", frames / "delta-%03d.png", "-filter_complex", "hstack=inputs=2:shortest=1",
             "-an", "-c:v", "libx264", "-crf", "17", "-pix_fmt", "yuv420p", "-movflags", "+faststart",
             run / "phase-crossings.mp4"], run / "phase-comparison-encode.log", review="Shield comparison review")
    run_log(["ffmpeg", "-hide_banner", "-loglevel", "error", "-i", frames / evidence["glacier"]["lit"],
             "-i", frames / evidence["delta"]["lit"], "-filter_complex", "hstack=inputs=2", "-frames:v", "1",
             "-q:v", "2", run / "phase-crossings.jpg"], run / "phase-comparison-poster.log")
    write(run / "passage-pixels.json", evidence)
    return run


def check_impact_colors(run, view):
    frames = run / "frames"
    report = json.loads((run / "report/index.json").read_text(encoding="utf-8-sig"))
    entries = report["tests"][0]["entries"]
    evidence = {}
    for row in entries:
        contact = re.search(r"Impact (delta|glacier)-(shield|hull) \| frame (\d+) \| pixel ([\d.]+) ([\d.]+)", row["event"]["message"])
        if not contact:
            continue
        ship, surface = contact.group(1, 2)
        name = f"{ship}-{surface}"
        frame = int(contact[3]) + 2
        x, y = (round(float(contact[i])) for i in (4, 5))
        radius = 48 if view == "wide" else 165
        crop = (x-radius, y-radius, x+radius, y+radius)
        def colors(path):
            with Image.open(path) as image:
                return np.asarray(image.convert("RGB").crop(crop), dtype=np.int16)
        lit = colors(frames / f"{name}-{frame:03d}.png")
        off = colors(frames / f"{name}-volume-off.png")
        changed = np.abs(lit-off).max(axis=2) > 16
        red, green, blue = lit.transpose(2, 0, 1)
        cool = int((changed & (blue-red > 30) & (blue-green > 9)).sum())
        orange = int((changed & (red-blue > 42) & (red-green > 12)).sum())
        expected, other = (cool, orange) if surface == "shield" else (orange, cool)
        if expected < (6 if view == "wide" else 75) or expected < 2 * other:
            raise ValueError(f"{view} {name} flash at {x}, {y}: {cool} blue pixels, {orange} orange pixels")
        evidence[name] = dict(frame=frame, contact_pixel=[x,y], blue_pixels=cool, orange_pixels=orange)
    required = {f"{ship}-{surface}" for ship in ("delta","glacier") for surface in ("shield","hull")}
    if set(evidence) != required:
        raise ValueError(f"Missing impact checks in {run}")
    write(run / "impact-colors.json", evidence)
    for ship in ("delta","glacier"):
        # Both sides show live game frames at their original speed. Their first hits coincide.
        shield_frame = evidence[f"{ship}-shield"]["frame"]
        hull_frame = evidence[f"{ship}-hull"]["frame"]
        first = min(shield_frame, hull_frame)
        run_log(["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-framerate", "24",
                 "-start_number", str(shield_frame-first), "-i", frames / f"{ship}-shield-%03d.png",
                 "-framerate", "24", "-start_number", str(hull_frame-first), "-i", frames / f"{ship}-hull-%03d.png",
                 "-filter_complex", "hstack=inputs=2:shortest=1", "-an", "-c:v", "libx264", "-crf", "17", "-pix_fmt", "yuv420p",
                 "-movflags", "+faststart", run / f"{ship}-{view}.mp4"], run / f"{ship}-encode.log",
                review=f"Impact color review, {ship} {view}")
        run_log(["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", run / f"{ship}-{view}.mp4",
                 "-vf", f"select=eq(n\\,{first})", "-frames:v", "1", "-q:v", "2", run / f"{ship}-{view}.jpg"],
                run / f"{ship}-poster.log")
    return run


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("package", "verify", "verify-cutaways", "verify-launch", "verify-passage", "verify-impact-colors", "play"))
    parser.add_argument("--view", choices=("close","wide"))
    parser.add_argument("--ship", choices=("GlacierTongue", "DeltaTree"), default="GlacierTongue")
    args = parser.parse_args()
    action = args.action
    OUT.mkdir(parents=True, exist_ok=True)
    if action == "package":
        build_package()
    elif action == "verify":
        verify()
    elif action == "verify-cutaways":
        verify_cutaways()
    elif action == "verify-passage":
        verify_passage()
    elif action == "verify-impact-colors":
        for view in ([args.view] if args.view else ("close","wide")):
            check_impact_colors(launch(False, "impacts", out=OUT, impact_color_view=view), view)
    elif action == "verify-launch":
        for ship in ("GlacierTongue", "DeltaTree"):
            launch(False, "turret-duel", ship=ship, out=OUT, frame_shield_passage=True)
    else:
        launch(True, "turret-duel", ship=args.ship, out=OUT, frame_shield_passage=True)
