"""Build the local Windows duel and audit engine force, coasting, exhaust and both journals."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import subprocess

from PIL import Image
from boarding_review_run import ENGINE, ROOT, digest, journals, run_log, write
from hangar_run import package

OUT = ROOT / ".runtime/carrier-engine-duel-r355"
PROJECT = ROOT / "native/Aquila/Aquila.uproject"


def run_test(mode, out=OUT, *, extra_args=()):
    run = out / mode / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    saves = run / "Campaign"
    saves.mkdir(parents=True)
    editor = ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe"
    game = out / "package/Windows/Aquila.exe"
    if mode == "suite":
        args, name = [editor, PROJECT, "-NullRHI"], "Aquila.Combat"
    else:
        args = [game, "-AquilaMode=Simulator", "-RenderOffscreen", "-windowed", "-ForceRes", "-ResX=1280", "-ResY=720"]
        if mode == "fixed":
            name = "Aquila.Input.ReceiverDuel.BothShips"
            args += ["-AquilaWatchTurretDuel=GlacierTongue", "-AquilaReceiverTest=Power", "-AquilaReceiverProbe",
                     f"-AquilaReceiverFrames={run/'frames'}"]
        elif mode == "barrels":
            name = "Aquila.Input.SpatialTurretDuel.DirectLaunch"
            args += ["-AquilaWatchTurretDuel=GlacierTongue", "-AquilaFrameShieldPassage"]
        elif mode == "bridge":
            name = "Aquila.Input.DuelBridge.Direct"
            args += ["-AquilaDuelAboard"]
        elif mode == "helm":
            name = "Aquila.Input.CarrierHelm.BothShips"
            args.append(f"-AquilaHelmFrames={run/'frames'}")
        elif mode == "intercom":
            name = "Aquila.Input.ShipIntercom.BothCarriers"
            args += ["-AudioMixer", f"-AquilaIntercomFrames={run/'frames'}"]
        else:
            name = "Aquila.Input.CarrierPropulsion.BothShips"
            args.append(f"-AquilaDriveFrames={run/'frames'}")
    before = journals()
    write(run / "journals-before.json", before)
    print(run, flush=True)
    try:
        audio = [] if mode == "intercom" else ["-nosound"]
        run_log([*args, *audio, *extra_args, "-NoSplash", "-unattended", "-NoCrashDialog", f"-UserDir={run/'User'}",
                 f"-AquilaSaveDir={saves}", f"-ABSLOG={run/'game.log'}", f"-ReportExportPath={run/'report'}",
                 "-ExecCmds=Automation RunTests "+name, "-TestExit=Automation Test Queue Empty"], run / "console.log")
    finally:
        after = journals()
        write(run / "journals-after.json", after)
        if before != after or any(saves.iterdir()):
            raise RuntimeError("The isolated duel or either existing journal changed saves.")
    report = json.loads((run / "report/index.json").read_text(encoding="utf-8-sig"))
    if not report["succeeded"] or report["failed"] or report["notRun"] or report["inProcess"]:
        raise ValueError(f"Inspect {run/'report/index.json'}")
    print(report["succeeded"], "passed", flush=True)
    if mode == "player":
        encode(run)
    return run


def encode_view(run, view, count, poster_frame=26):
    frames = sorted((run / "frames").glob(f"{view}-*.png"))
    if len(frames) != count:
        raise ValueError(f"{view} produced {len(frames)} frames, expected {count}")
    clip = run / f"{view}.mp4"
    run_log(["ffmpeg", "-y", "-v", "error", "-framerate", "24", "-i", run/"frames"/f"{view}-%03d.png",
             "-c:v", "libx264", "-preset", "fast", "-crf", "17", "-pix_fmt", "yuv420p",
             "-movflags", "+faststart", clip], run / f"encode-{view}.log",
            review=f"Carrier flight review, {view} camera")
    raw = subprocess.check_output(["ffprobe", "-v", "error", "-show_streams", "-of", "json", str(clip)])
    stream = json.loads(raw)["streams"][0]
    if (stream["width"], stream["height"], stream["avg_frame_rate"], int(stream["nb_frames"])) != (1280, 720, "24/1", count):
        raise ValueError(f"Unexpected stream for {view}")
    poster = run / f"{view}.jpg"
    with Image.open(frames[poster_frame]) as im:
        im.convert("RGB").save(poster, quality=91)
    return {"frames": count, "fps": 24, "size": [1280,720], "seconds": count/24,
            "clip": clip.relative_to(ROOT).as_posix(), "sha256": digest(clip), "poster": poster.relative_to(ROOT).as_posix()}


def encode(run):
    results = {view: encode_view(run, view, count) for view, count in (("wide", 240), ("delta", 240), ("glacier", 72))}
    log = (run / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    m = re.search(r"Engine coast \| speed ([\d.]+) m/s \| distance ([\d.]+) m \| spin ([-\d.]+) deg/s \| Glacier travel ([\d.]+) m", log)
    if not m:
        raise ValueError("Missing native coast measurement")
    write(run / "flight.json", {"views": results, "cut_seconds": 3, "restore_seconds": 7,
          "coast": dict(zip(("speed_mps","travel_m","yaw_deg_s","glacier_travel_m"), map(float,m.groups())))})


def record():
    def read(path):
        return json.loads(path.read_text(encoding="utf-8-sig"))

    def local(path):
        return path.relative_to(ROOT).as_posix()

    manifest = {"round": 355, "recorded_utc": datetime.now(timezone.utc).isoformat(),
                "scope": "Planar translation and yaw in the unsaved Windows combat simulator. Each outlet has its own delivered thrust.",
                "helm": "Automatic position-based course legs, velocity and heading feedback. Delta engine cut disables force and torque. Replay restores both drives.",
                "checks": {}}
    for mode in ("suite","player","fixed","barrels","bridge"):
        latest = max(path for path in (OUT/mode).glob("[0-9]*Z") if path.is_dir())
        report = latest/"report/index.json"
        stats = read(report)
        before = read(latest/"journals-before.json")
        if before != read(latest/"journals-after.json") or any((latest/"Campaign").iterdir()):
            raise ValueError(f"{mode} journal mismatch")
        if not stats["succeeded"] or any(stats[k] for k in ("failed","notRun","inProcess")):
            raise ValueError(f"{mode} missing a passing result")
        manifest["checks"][mode] = dict(passed=stats["succeeded"], report=local(report), journals_matched=True)
        if mode == "player":
            manifest.update(read(latest/"flight.json"))
            manifest["journals"] = dict(revision=before["revision"], parent=before["parent"], capture=local(latest/"journals-before.json"),
                                         after=local(latest/"journals-after.json"), candidate_files=0)
    game = OUT/"package/Windows/Aquila/Binaries/Win64/Aquila.exe"
    manifest["binary"] = {"path":local(game), "sha256":digest(game)}
    manifest["mounts"] = {}
    for ship, mains in (("delta-tree",6),("glacier-tongue",7)):
        source = ROOT/f"reports/game-direction/site/media/r316-{ship}.glb"
        manifest["mounts"][ship] = dict(stern=mains,bow=2,side=4,source=local(source),sha256=digest(source),
            placement="Normalized hull space. Main outlets use the rear faces of Delta's recessed amber cores or Glacier's aft housings. Maneuver outlets use the outermost triangle at each station.")
    manifest["shortcuts"] = [read(OUT/p)["name"] for p in ("simulator-shortcut.json","power-shortcut.json","shortcut.json")]
    manifest["review"] = "Packaged gameplay and individual exhaust views checked locally. Jake's review of the moving duel is pending."
    write(ROOT/"Docs/Testing/native-carrier-propulsion.json",manifest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["package","suite","player","fixed","barrels","bridge","encode","record"])
    parser.add_argument("--run", type=Path)
    opt = parser.parse_args()
    if opt.mode == "package":
        OUT.mkdir(parents=True, exist_ok=True)
        package(OUT)
    elif opt.mode == "encode":
        encode(opt.run)
    elif opt.mode == "record":
        record()
    else:
        run_test(opt.mode)
