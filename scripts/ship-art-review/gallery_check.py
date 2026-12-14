"""Verify Windows gallery deliveries from copies of the two saved simulator wins."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re

from aquila_engine import ROOT, check, check_cook, check_package
from machine_shop import NAMES, inspect_graphics
from next_duel import digest, inspect_frames, launch, require
from shared_parts import seed, starting_slots

TIMINGS = ("Immediate", "Early", "Late")
PHASES = "assembly cart crossing turn berth pilot restored"


def inspect_gallery(timing, folder, carrier, snapshot, reopen):
    require(not reopen and timing in TIMINGS, "Expected a fresh gallery visit")
    check_cook(folder / "game.log")
    log = (folder / "game.log").read_text("utf-8-sig", errors="replace")
    require("Aquila native campaign started" not in log and "Aquila save:" not in log, "Unexpected campaign activity")
    require(re.findall(r"LogAutomationController: Display: Test Completed\. (.*)", log) ==
            ["Result={Success} Name={Gallery} Path={Aquila.Windows.Gallery}"], "Wrong gallery test or result")
    events = re.findall(r"LogAutomationController: (Gallery .*)", log)
    require(len(events) == 2, "Missing gallery timing")
    entry = re.fullmatch(rf"Gallery entry \| {timing} ([\d.]+)", events[0])
    end = re.fullmatch(rf"Gallery complete \| {timing} \| first assembly ([\d.]+) \| delivery wall ([\d.]+)", events[1])
    expected = 4 if timing == "Early" else 19
    require(entry and expected <= float(entry[1]) <= expected + .26 and end, "Gallery timing changed")
    assembly, elapsed = map(float, end.groups())
    require(0 < assembly < 9 and (timing != "Immediate" or 25.75 <= elapsed <= 27.5), "Unexpected assembly or delivery time")
    graphics = inspect_graphics(log, PHASES, immediate=timing == "Immediate")
    original = json.loads((folder.parent / "original.json").read_bytes())
    berth, _ = starting_slots(original, carrier)
    saved = json.loads(snapshot.read_bytes())
    require(log.count("Shop order |") == log.count("Shop delivered |") == 1 and
            f"Shop delivered | {NAMES[carrier]} | berth={berth} aboard=3" in log, "Wrong delivery")
    row = saved["berths"][berth-1]
    require(row["berth"] == berth and row["empty"] is False and row["hull"] > 0, "Missing replacement")
    berths = list(original["berths"])
    berths[berth-1] = row
    require(saved == dict(original, jobBerth=berth, partsMask=berth, elapsedMs=26000, berths=berths),
            "Wrong stock, survivor or order clock")
    return dict(carrier=NAMES[carrier], timing=timing, events=events, graphics=graphics,
                firstAssemblySeconds=assembly, deliveryWallSeconds=elapsed,
                images=inspect_frames(folder, set(PHASES.split())), saveSHA256=digest(snapshot))


def run(game, root, carrier, timing, workers=None):
    seed(root, carrier)
    original = root / "NextDuel" / (carrier + ".json")
    with (root / "original.json").open("xb") as out:
        out.write(original.read_bytes())
    launch(game, root, "Simulator", (carrier, 1), visit=carrier, gallery=timing, graphics_workers=workers,
           shop_review=lambda *args: inspect_gallery(timing, *args))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, required=True)
    parser.add_argument("--carrier", choices=(*NAMES, "both"), default="both")
    parser.add_argument("--timing", choices=(*TIMINGS, "all"), default="all")
    parser.add_argument("--graphics-workers", type=int, choices=(2, 4), help="Optional test process limit")
    args = parser.parse_args()
    check()
    game = args.game.resolve()
    check_package(game)
    root = ROOT / ".runtime/gallery-check" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    for carrier in (NAMES if args.carrier == "both" else [args.carrier]):
        for timing in (TIMINGS if args.timing == "all" else [args.timing]):
            run(game, root / carrier / timing, carrier, timing, args.graphics_workers)


if __name__ == "__main__":
    main()
