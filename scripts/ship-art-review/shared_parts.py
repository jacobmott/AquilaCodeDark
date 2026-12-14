"""Check both uses of the last parts set against a banked set in independent Windows simulator saves."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re

from aquila_engine import ROOT, check, check_cook, check_package
from machine_shop import NAMES, inspect_graphics
from next_duel import digest, inspect_frames, launch, require

RUNS = ROOT / ".runtime/shared-parts"
ACTIONS = ("Fighter", "Turret", "Keep")
# Both fixed matchups yield one recovered fighter. Begin with one open deck slot.
TRIAL_GAPS = {"Delta": 59, "Glacier": 60}


def starting_slots(data, carrier):
    require(data["nextDuel"] == 3 and data["carrier"] == NAMES[carrier] and data["shop"] is True and
            data["duel"] == data["capacity"] == len(data["berths"]) == 2, "Wrong trial")
    require(data["partsMask"] == 3 and data["elapsedMs"] == data["jobMount"] == data["jobBerth"] == 0,
            "Expected unspent parts")
    require(len(data["emptyMounts"]) == 1 and 1 <= data["emptyMounts"][0] <= 60, "Expected one empty turret slot")
    require([b["berth"] for b in data["berths"]] == [1, 2] and sum(b["empty"] for b in data["berths"]) == 1,
            "Expected a single surviving fighter")
    berth = next(b["berth"] for b in data["berths"] if b["empty"])
    require(data["berths"][berth-1] == dict(berth=berth, empty=True) and data["berths"][2-berth]["hull"] > 0,
            "Invalid survivor or vacancy")
    return berth, data["emptyMounts"][0]


def inspect_choice(start, saved, carrier, action, complete):
    berth, slot = starting_slots(start, carrier)
    keep, fighter, turret = action == "Keep", action == "Fighter", action == "Turret"
    require(action in ACTIONS and (not keep or complete), "Invalid branch")
    expected = dict(start, jobBerth=berth if fighter else 0, jobMount=slot if turret else 0, shop=not complete,
                    partsMask=3 if keep else 1 if carrier == "Glacier" else 2,
                    elapsedMs=0 if keep else 26000 if complete else saved["elapsedMs"])
    if not complete:
        require(2000 <= saved["elapsedMs"] < 4000, "Wrong restart point")
    if complete and turret:
        expected["emptyMounts"] = []
    if complete and fighter:
        row = saved["berths"][berth-1]
        require(row["berth"] == berth and row["empty"] is False and row["hull"] > 0, "Missing new fighter")
        expected["berths"] = list(start["berths"])
        expected["berths"][berth-1] = row
    require(expected == saved, "Stock, survivor, elapsed time or the unselected vacancy changed")
    return expected["partsMask"]


def inspect_parts(action, folder, carrier, snapshot, reopen):
    check_cook(folder / "game.log")
    log = (folder / "game.log").read_text("utf-8-sig", errors="replace")
    require("Aquila native campaign started" not in log and "Aquila save:" not in log and
            re.search(r"Test Completed\. Result=\{Success\} Name=\{SharedParts\}", log), "Wrong test or unsuccessful run")
    saved = json.loads(snapshot.read_bytes())
    events = re.findall(r"LogAutomationController: (Parts (?:opened|next) [^\r\n]+)", log)
    require(events and f"{NAMES[carrier]} {action} |" in events[0], "Wrong carrier or action")
    if action == "Win":
        starting_slots(saved, carrier)
        images = {"win", "choice"}
    else:
        original = json.loads((folder.parent / "original.json").read_bytes())
        complete = reopen or action == "Keep"
        stock = inspect_choice(original, saved, carrier, action, complete)
        images = {"ordered"} if not complete else {"result", "next"}
        if reopen:
            images.add("cargo")
            previous = json.loads((folder.parent / "first" / snapshot.name).read_bytes())
            require(f"time {previous['elapsedMs']/1000:.3f}" in events[0], "Job restarted at a different time")
        if complete:
            new = int(action == "Fighter")
            slots = 59 + int(action == "Turret")
            require(len(events) == 2 and events[1] ==
                    f"Parts next | {action} | sorties {1+new} replacement {new} slots {slots} parts {stock}",
                    "Unexpected second duel")
    require(log.count("Shop order |") == int(action in ACTIONS[:2] and not reopen) and
            log.count("Shop delivered |") == int(reopen), "Duplicate order or delivery")
    graphics = inspect_graphics(log, "cargo result" if reopen else "ordered") if action == "Fighter" else None
    return dict(carrier=NAMES[carrier], action=action, reopened=reopen, events=events, graphics=graphics,
                save=snapshot.name, saveSHA256=digest(snapshot), images=inspect_frames(folder, images))


def compare(game, root, side, gap):
    def run(action, reopen=False):
        launch(game, root / action, "Simulator" if action == "Win" else "Menu", (side, 1), reopen,
               shop_review=lambda *args: inspect_parts(action, *args), parts=action, gap=gap if action == "Win" else 0)

    run("Win")
    source = root / "Win" / "NextDuel" / f"{side}.json"
    original = source.read_bytes()
    check_hash = digest(source)
    for choice in ACTIONS:
        checkpoint = root / choice / "NextDuel" / source.name
        checkpoint.parent.mkdir(parents=True)
        checkpoint.write_bytes(original)
        (root / choice / "original.json").write_bytes(original)
        require(digest(checkpoint) == check_hash, "Different starting win")
        run(choice)
        if choice != "Keep":
            run(choice, True)
        require(digest(source) == check_hash, "Original win changed")


def seed(folder, side):
    path = folder / "NextDuel" / f"{side}.json"
    if path.exists():
        return
    receipt = json.loads((ROOT / "Docs/Testing/native-shared-parts.json").read_bytes())
    row = receipt["carriers"][side]
    original = ROOT / row["original"]
    require(digest(original) == row["sha256"], "Shared parts win changed")
    data = original.read_bytes()
    starting_slots(json.loads(data), side)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("xb") as out:
        out.write(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, required=True)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--verify", choices=(*NAMES, "both"))
    action.add_argument("--play", choices=NAMES)
    parser.add_argument("--crew", action="store_true",
                        help="Start on foot with separate crew review progress for each carrier")
    parser.add_argument("--gap", type=int, choices=range(61), metavar="0..60",
                        help="Override the trial's starting vacancy, or 0 for an intact starting roster")
    args = parser.parse_args()
    if args.crew and not args.play:
        parser.error("--crew requires --play")
    check()
    game = args.game.resolve()
    check_package(game)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    if args.play:
        if args.gap is not None:
            parser.error("A starting vacancy is a test setting only")
        player = RUNS / ("crew-player" if args.crew else "player") / args.play
        seed(player, args.play)
        launch(game, player / stamp, "Simulator", visit=args.play, crew=args.crew)
        return
    for side in (NAMES if args.verify == "both" else [args.verify]):
        compare(game, RUNS / stamp / side, side, args.gap if args.gap is not None else TRIAL_GAPS[side])


if __name__ == "__main__":
    main()
