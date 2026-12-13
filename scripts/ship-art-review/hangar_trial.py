"""Run the two-battle fighter exercise with a new save or reopen its pre-repair checkpoint."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import struct
import subprocess

from aquila_engine import ROOT, check, check_cook, check_package, validate_result
from boarding_review_run import digest, journals, write

TRIALS = ROOT / ".runtime/hangar-trials"
DEFAULT_GAME = ROOT / ".runtime/native-package/Win64/Windows/Aquila.exe"
STAGES = ("first", "return", "saved", "reloaded", "repair", "rearm", "ready", "second", "complete")
EVENT = re.compile(r"Hangar trial \| (?P<carrier>[^|]+) \| (?P<phase>\w+) \| berth=(?P<berth>\d+) "
                   r"hull=(?P<hull>[\d.]+) rounds=(?P<rounds>\d+) guided=(?P<guided>\d+) "
                   r"sorties=(?P<one>\d+),(?P<two>\d+) dockings=(?P<dockings>\d+) time=(?P<time>[\d.]+)")


def require(valid, message):
    if not valid:
        raise RuntimeError(message)


def verify(side, folder, save, reopen):
    # Some missing usage flags appear only when the packaged game draws a fragment.
    check_cook(folder / "game.log")
    log = (folder / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    require("Aquila native campaign started" not in log and "Aquila save:" not in log, "Unexpected campaign activity")
    events = [m.groupdict() for m in EVENT.finditer(log)]
    require([e["phase"] for e in events] == list(STAGES[3:] if reopen else STAGES), f"Unexpected event sequence: {events}")
    carrier, slot = ("Delta Tree", 2) if side == "Delta" else ("Glacier Tongue", 1)
    require(all(e["carrier"] == carrier and int(e["berth"]) == slot for e in events), "Berth identity changed")
    phases = {e["phase"]: e for e in events}
    data = json.loads(save.read_bytes())
    require(data["schema"] == 1 and data["carrier"] == carrier and len(data["berths"]) == 2, "Wrong checkpoint")
    occupied = data["berths"][slot - 1]
    require(data["berths"][2 - slot] == {"berth": 3 - slot, "empty": True} and occupied["berth"] == slot
            and occupied["empty"] is False and 0 < occupied["hull"] < 7 and 0 <= occupied["rounds"] < 120
            and 0 <= occupied["guided"] < 4, "Expected an empty berth and a damaged survivor")
    if not reopen:
        saved = phases["saved"]
        require(saved["one"] == saved["two"] == saved["dockings"] == "1", "Wrong first battle count")
    for name in (["reloaded", "repair"] if reopen else ["saved", "reloaded", "repair"]):
        require(all(float(phases[name][k]) == occupied[k] for k in ("hull", "rounds", "guided")), f"Mismatch at {name}")
    for name in ("reloaded", "repair", "rearm", "ready", "second"):
        e = phases[name]
        require(e["one"] == e["two"] == "0" and float(e["time"]) == 0, "Premature launch")
    require(float(phases["rearm"]["hull"]) == 20 and int(phases["rearm"]["rounds"]) == occupied["rounds"]
            and int(phases["rearm"]["guided"]) == occupied["guided"], "Service order changed")
    for name in ("ready", "second"):
        e = phases[name]
        require((float(e["hull"]), int(e["rounds"]), int(e["guided"])) == (20, 120, 4), "Incomplete service")
    final = phases["complete"]
    require((int(final["one"]), int(final["two"])) == (2 - slot, slot - 1) and int(final["rounds"]) < 120,
            "Second fight requires a single survivor back in action")
    frames = folder / "frames"
    expected = {"reloaded", "repair", "rearm", "ready", "launch", "complete"}
    if not reopen:
        expected.update(("first", "loss", "docked"))
    require({p.stem for p in frames.glob("*.png")} == expected, "Incomplete viewport capture")
    for path in frames.glob("*.png"):
        with path.open("rb") as stream:
            header = stream.read(24)
        require(header[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", header[16:24]) == (1600, 900), str(path))
    return dict(carrier=carrier, survivor=slot, coldReload=reopen, checkpointSha256=digest(save), events=events,
                frames={path.name: digest(path) for path in sorted(frames.glob("*.png"))})


def run(game, side, checkpoint=None, *, watch=False):
    check()
    check_package(game)
    run_id = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    folder = TRIALS / side / run_id
    directory = checkpoint.resolve() if checkpoint else folder / "HangarTrial"
    require(directory.name == "HangarTrial" and directory.is_relative_to((TRIALS / side).resolve()),
            "Reopen only the selected carrier's test directory")
    save = directory / f"{side}.json"
    prior = digest(save) if checkpoint else None
    frames = folder / "frames"
    frames.mkdir(parents=True)
    args = [str(game), "-AquilaMode=Simulator", f"-AquilaHangarTrial={side}", f"-AquilaSaveDir={directory}",
            f"-UserDir={folder / 'User'}", f"-abslog={folder / 'game.log'}", "-ForceRes", "-windowed",
            "-NoSplash", "-ResX=1600", "-ResY=900"]
    if checkpoint:
        args.append("-AquilaHangarReload")
    result = folder / "result.json"
    if not watch:
        args += ["-AgentMode", "-RenderOffscreen", "-nosound", "-ExitTimeout=240", "-NoProgressTimeout=120",
                 "-UseFixedTimeStep", "-FPS=24", f"-ResultFile={result}", f"-AquilaHangarFrames={frames}"]
    before = journals()
    require(before["linked"] and before["parent"] == before["revision"] - 1 and before["desktop"],
            "Inspect both real journals before starting")
    write(folder / "before.json", before)
    print("Running", side, "from checkpoint" if checkpoint else "from battle one", folder, flush=True)
    try:
        code = subprocess.run(args, cwd=game.parent, timeout=None if watch else 300,
                              creationflags=subprocess.CREATE_NO_WINDOW).returncode
    finally:
        after = journals()
        write(folder / "after.json", after)
        require(after == before, "Review journals before another run")
    if checkpoint:
        require(prior == digest(save), "Checkpoint changed during replay")
    if watch:
        require(code == 0, f"Game exited with code {code}")
    else:
        validate_result(result, code)
        report = verify(side, folder, save, bool(checkpoint))
        report.update(journalsUnchanged=True, engine=json.loads(result.read_bytes())["build"])
        write(folder / "verified.json", report)
        print("Verified", folder / "verified.json", flush=True)
    return directory


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("side", choices=("Delta", "Glacier"))
    parser.add_argument("--game", type=Path, default=DEFAULT_GAME)
    parser.add_argument("--reopen", type=Path, help="Existing HangarTrial directory")
    parser.add_argument("--watch", action="store_true", help="Play visibly until the window closes")
    opts = parser.parse_args()
    checkpoint_dir = run(opts.game.resolve(), opts.side, opts.reopen, watch=opts.watch)
    if not opts.watch and not opts.reopen:
        run(opts.game.resolve(), opts.side, checkpoint_dir)
