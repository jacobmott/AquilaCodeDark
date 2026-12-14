"""Launch the Windows simulator or verify two successive fights without injecting input."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import struct
import subprocess

from aquila_engine import ROOT, check, check_package, check_cook, validate_result
from boarding_review_run import digest, journals, write

RUNS = ROOT / ".runtime/next-duel"
DEFAULT = ROOT / ".runtime/native-package/Win64/Windows/Aquila.exe"


def require(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def inspect_run(folder, carrier, count, save, reopen):
    check_cook(folder / "game.log")
    log = (folder / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    require("Aquila native campaign started" not in log and "Aquila save:" not in log, "Unexpected campaign activity")
    data = json.loads(save.read_bytes())
    name = {"Delta": "Delta Tree", "Glacier": "Glacier Tongue"}[carrier]
    require(data["nextDuel"] in (1, 2, 3) and data["carrier"] == name and data["capacity"] == len(data["berths"]) == 2, "Wrong wing")
    if data["nextDuel"] >= 2:
        require(not data["shop"] and data["jobBerth"] == data.get("jobMount", 0) == 0 and
                data["partsMask"] == 3 and data["duel"] == 2,
                "Ordinary next duel changed workshop stock")
    mask = 0
    expected = {"menu" if reopen else "winner", "arrival", "ready", "second"}
    for index, row in enumerate(data["berths"]):
        require(row["berth"] == index + 1, "Berth renumbered")
        if row["empty"]:
            require(set(row) == {"berth", "empty"}, "Vacant berth carries a fighter")
            continue
        mask |= 1 << index
        require(0 < row["hull"] <= 20 and 0 <= row["shield"] <= 12, "Invalid fighter health")
        require(0 <= row["rounds"] <= 120 and 0 <= row["guided"] <= 4, "Invalid stores")
        if row["hull"] < 20 or row["shield"] < 12:
            expected.add("repair")
        if row["rounds"] < 120 or row["guided"] < 4:
            expected.add("rearm")
    require(mask.bit_count() == count, "Wrong number of survivors")
    verb = "reopened" if reopen else "saved"
    require(f"Next duel | {name} | {verb} | berths=2 mask={mask}" in log, "Missing checkpoint event")
    # The packaged game omits the editor's HTML export template. Require the exact completion event
    # as well as a clean agent result, and read the automation controller's own assertions.
    completed = re.findall(r"LogAutomationController: Display: Test Completed\. (.*)", log)
    require(completed == ["Result={Success} Name={NextDuel} Path={Aquila.Windows.NextDuel}"], "Unexpected test result")
    events = re.findall(r"LogAutomationController: ((?:Winner |Second duel ).*)", log)
    require(len(events) == (1 if reopen else 2), "Unexpected duel event count")
    second = next(m for m in events if m.startswith("Second duel |"))
    require(second.endswith(f"saved {mask} | flown {mask} | opponent 2"), "Second flight differs from saved wing")
    if not reopen:
        first = next(m for m in events if m.startswith("Winner "))
        require(re.match(rf"Winner {carrier} \| time [\d.]+ \| hull [\d.]+ \| mask {mask} \|", first), "Wrong winner")
    return dict(carrier=name, reopened=reopen, mask=mask, events=events, saveSHA256=digest(save),
                images=inspect_frames(folder, expected))


def inspect_frames(folder, expected):
    files = sorted((folder / "frames").glob("*.png"))
    require({f.stem for f in files} == expected, f"Missing views. Expected {sorted(expected)}")
    for frame in files:
        with frame.open("rb") as stream:
            header = stream.read(24)
        require(header[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", header[16:24]) == (1600, 900), str(frame))
    return {f.name: digest(f) for f in files}


def launch(game, root, mode, case=None, reopen=False, *, shop_review=None, visit=None, crew=False, parts=None, gap=0,
           gallery=None, graphics_workers=None):
    if gallery is not None:
        require(gallery in ("Early", "Late", "Immediate") and mode == "Simulator" and case and visit == case[0]
                and shop_review and not (crew or reopen or parts), "Expected an isolated gallery visit")
    if graphics_workers is not None:
        require(graphics_workers in (2, 4) and case and (gallery or crew), "Graphics limit is for delivery checks only")
    folder = root / ("reopen" if reopen else "first")
    folder.mkdir(parents=True)
    checkpoints = root / "NextDuel" if case else (root.parent if visit else RUNS / "player") / "NextDuel"
    args = [str(game), f"-AquilaMode={mode}", f"-AquilaDuelDir={checkpoints}",
            f"-AquilaSaveDir={folder / 'unused'}", f"-UserDir={folder / 'User'}", f"-abslog={folder / 'game.log'}",
            "-windowed", "-NoSplash", "-ForceRes", "-ResX=1600", "-ResY=900"]
    result = folder / "result.json"
    if visit:
        args += [f"-AquilaResumeWing={visit}", "-AquilaVisitShop"]
        if crew and not case:
            args.append("-AquilaCrewWalk")
    if case:
        test = "CrewRoute" if crew else "MachineShop" if shop_review else "NextDuel"
        if gallery:
            test = "Gallery"
            args.append(f"-AquilaGalleryTiming={gallery}")
        if graphics_workers:
            args.append(f"-ini:Engine:[SystemSettings]:r.pso.PrecompileThreadPoolSizeMax={graphics_workers}")
        if parts:
            require(parts in ("Win", "Fighter", "Turret", "Keep") and shop_review and not crew and not visit and
                    0 <= gap <= 60 and (not gap or parts == "Win"), "Invalid parts review")
            test = "SharedParts"
            args += [f"-AquilaParts={parts}", f"-AquilaPartsGap={gap}"]
        carrier, count = case
        save = checkpoints / f"{carrier}.json"
        prior = digest(save) if reopen else None
        (folder / "frames").mkdir()
        if gallery != "Immediate":
            args += ["-UseFixedTimeStep", "-FPS=30" if gallery else "-FPS=24"]
        args += ["-AgentMode", "-RenderOffscreen", "-nosound",
                 "-ExitTimeout=240", "-NoProgressTimeout=120", f"-ResultFile={result}",
                 f"-AquilaWinner={carrier}", f"-AquilaExpected={count}", f"-AquilaDuelFrames={folder / 'frames'}",
                 f"-ExecCmds=Automation RunTests Aquila.Windows.{test}; SoftQuit"]
    before = journals()
    require(before["linked"] and before["parent"] == before["revision"] - 1 and before["desktop"], "Review both real journals")
    write(folder / "before.json", before)
    print(folder, flush=True)
    try:
        code = subprocess.run(args, cwd=game.parent, timeout=300 if case else None,
                              creationflags=subprocess.CREATE_NO_WINDOW).returncode
    finally:
        after = journals()
        write(folder / "after.json", after)
        require(after == before, "Journal changes detected. Inspect before any further launch.")
    if not case:
        require(code == 0, f"Exit {code}")
        return
    validate_result(result, code)
    if graphics_workers:
        require(f"Set CVar [[r.pso.PrecompileThreadPoolSizeMax:{graphics_workers}]]" in
                (folder / "game.log").read_text("utf-8-sig", errors="replace"), "Graphics worker limit was not applied")
    if shop_review:
        snapshot = folder / save.name
        # A new winner in duel two can leave two carrier checkpoints.
        for checkpoint in checkpoints.glob("*.json"):
            with (folder / checkpoint.name).open("xb") as output:
                output.write(checkpoint.read_bytes())
        if reopen:
            require(prior == digest(root / "first" / save.name), "Job changed between processes")
        report = shop_review(folder, carrier, snapshot, reopen)
    else:
        require(not reopen or digest(save) == prior, "Reopening the wing changed the save")
        report = inspect_run(folder, carrier, count, save, reopen)
    report["journalsUnchanged"] = True
    write(folder / "verified.json", report)
    print("Passed", carrier, count, "restart" if reopen else "first run", report["events"], flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=DEFAULT)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--watch", action="store_true", help="Open the ordinary simulator")
    mode.add_argument("--menu", action="store_true", help="Open the menu to resume a saved wing")
    mode.add_argument("--verify", choices=("Delta", "Glacier", "both"), help="Check a duel and a fresh process")
    parser.add_argument("--survivors", choices=(0, 1, 2), type=int, help="Select a matchup with this expected outcome")
    opts = parser.parse_args()
    check()
    game = opts.game.resolve()
    check_package(game)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    if not opts.verify:
        launch(game, RUNS / "player" / stamp, "Menu" if opts.menu else "Simulator")
        return
    for side in (("Delta", "Glacier") if opts.verify == "both" else [opts.verify]):
        for n in ((1, 0, 2) if opts.survivors is None else [opts.survivors]):
            root = RUNS / stamp / (side + str(n))
            launch(game, root, "Simulator", (side, n))
            launch(game, root, "Menu", (side, n), reopen=True)


if __name__ == "__main__":
    main()
