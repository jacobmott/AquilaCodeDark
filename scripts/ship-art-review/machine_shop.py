"""Visit a simulator workshop or check the three-duel trial in separate Windows processes."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re

from aquila_engine import ROOT, check, check_cook, check_package
from next_duel import DEFAULT, digest, inspect_frames, launch, require

RUNS = ROOT / ".runtime/machine-shop"
NAMES = {"Delta": "Delta Tree", "Glacier": "Glacier Tongue"}


def seed(folder, carrier):
    """Use a copy of an earned one-loss checkpoint once. Never overwrite player progress."""
    dest = folder / "NextDuel" / f"{carrier}.json"
    if dest.exists():
        return
    receipt = json.loads((ROOT / "Docs/Testing/native-next-duel.json").read_bytes())
    row, = [c for c in receipt["cases"] if c["carrier"] == NAMES[carrier] and c["survivors"] == 1]
    original = (ROOT / row["checkpoint"]).read_bytes()
    require(hashlib.sha256(original).hexdigest() == row["checkpointHash"], "Original simulator wing changed")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with dest.open("xb") as stream:
        stream.write(original)


def inspect_job(carrier, data):
    berth = 2 if carrier == "Delta" else 1
    require(data["nextDuel"] in (2, 3) and data.get("jobMount", 0) == 0 and
            data["duel"] == data["capacity"] == len(data["berths"]) == 2 and
            data["shop"] is True and data["carrier"] == NAMES[carrier], "Wrong ship or shop")
    require(data["partsMask"] == berth and data["jobBerth"] == berth and 2000 <= data["elapsedMs"] < 4000,
            "Wrong parts, target or saved progress")
    require(data["berths"][berth-1] == {"berth": berth, "empty": True}, "Early delivery")
    other = data["berths"][2-berth]
    require(other["berth"] == 3-berth and other["empty"] is False and 0 < other["hull"] <= 20, "Missing survivor")
    return berth


def inspect_graphics(log, phases, *, immediate=False):
    ready = re.findall(r"LogAutomationController: Shop graphics ready \| meshes (\d+) polls (\d+) seconds ([\d.]+)", log)
    visible = re.findall(r"LogAutomationController: Shop graphics visible \| (\w+)", log)
    require(len(ready) == int(not immediate), "Missing or unexpected shop graphics wait")
    require(visible == phases.split() and "Missing delivery graphics" not in log and "Shop graphics timeout" not in log,
            "Incomplete delivery graphics checks")
    if immediate:
        return dict(visible=visible, waited=False)
    meshes, polls, seconds = ready[0]
    require(int(meshes) >= 5 and 0 <= float(seconds) <= 60., "Invalid shop graphics preparation")
    return dict(visible=visible, waited=True, meshes=int(meshes), polls=int(polls), seconds=float(seconds))


def inspect_shop(folder, carrier, snapshot, reopen):
    check_cook(folder / "game.log")
    log = (folder / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    require("Aquila native campaign started" not in log and "Aquila save:" not in log, "Unexpected campaign activity")
    completed = re.findall(r"LogAutomationController: Display: Test Completed\. (.*)", log)
    require(completed == ["Result={Success} Name={MachineShop} Path={Aquila.Windows.MachineShop}"], "Unexpected result")
    name = NAMES[carrier]
    job = json.loads((folder.parent / "first" / snapshot.name).read_bytes())
    berth = inspect_job(carrier, job)
    verb = "reopened" if reopen else "saved"
    require(f"Next duel | {name} | {verb} | berths=2 mask={3-berth}" in log, "Wrong winning roster")
    require(f"Shop clearances | {name} | envelope " in log and f"fits=1 | berth={berth}" in log, "No fit")
    require(log.count("Shop order |") == int(not reopen) and log.count("Shop delivered |") == int(reopen),
            "Duplicate or missing order or delivery")
    events = re.findall(r"Log(?:Temp: Display|AutomationController): (Shop .*)", log)
    if reopen:
        require(f"Shop resumed | time {job['elapsedMs']/1000:.3f} berth {berth} parts {berth}" in log, "Job restarted")
        require(f"Shop delivered | {name} | berth={berth} aboard=3" in log and
                "Shop second | sorties 2 replacement 1" in log and "Shop walk | distance " in log, "Missing handoff")
        winner, = re.findall(r"LogAutomationController: Shop third \| winner (.*?) parts \d+", log)
        if winner != name:
            other = next(key for key, title in NAMES.items() if title == winner)
            require(json.loads(snapshot.read_bytes())["elapsedMs"] == 26000, "Missing first carrier delivery")
            snapshot = folder / f"{other}.json"
        saved = json.loads(snapshot.read_bytes())
        require(saved["duel"] == 3 and saved["partsMask"] == berth and not saved["shop"] and
                saved["elapsedMs"] == saved["jobBerth"] == 0 and
                f"Shop third | winner {saved['carrier']} parts {berth}" in log, "Stock reset after second fight")
        expected = {"reopened", "gallery", "transfer", "crossed", "delivered", "second", "third"}
    else:
        require(f"Shop order | {name} | duel=2 berth={berth} parts={berth}" in log, "Wrong order")
        expected = {"winner", "empty", "assembly"}
    graphics = inspect_graphics(log, "gallery transfer crossed delivered" if reopen else "assembly")
    return dict(carrier=name, reopened=reopen, berth=berth, events=events, graphics=graphics, save=snapshot.name, saveSHA256=digest(snapshot),
                images=inspect_frames(folder, expected))


def inspect_route(folder, carrier, snapshot, reopen):
    require(not reopen, "Route review requires its own save")
    check_cook(folder / "game.log")
    log = (folder / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    require("Aquila native campaign started" not in log and "Aquila save:" not in log, "Unexpected campaign activity")
    completed = re.findall(r"LogAutomationController: Display: Test Completed\. (.*)", log)
    require(completed == ["Result={Success} Name={CrewRoute} Path={Aquila.Windows.CrewRoute}"], "Wrong test result")
    name = NAMES[carrier]
    berth = 2 if carrier == "Delta" else 1
    data = json.loads(snapshot.read_bytes())
    before = json.loads((folder.parent / "original.json").read_bytes())
    require(data["carrier"] == before["carrier"] == name and data["nextDuel"] in (2, 3) and
            data.get("jobMount", 0) == 0 and data["duel"] == 2 and
            data["partsMask"] == data["jobBerth"] == berth and data["elapsedMs"] == 26000 and
            data["shop"] is False and len(data["berths"]) == data["capacity"] == 2, "Incorrect delivery")
    require(before["berths"][berth-1]["empty"] and not any(row["empty"] for row in data["berths"]) and
            data["berths"][2-berth] == before["berths"][2-berth], "Wrong replacement or survivor")
    require(f"Shop site | {name} | fits=1" in log and log.count("Shop order |") == log.count("Shop delivered |") == 1,
            "Site, order or delivery missing")
    path = re.findall(r"LogTemp: Display: Crew (out|return) \| (.+?) \| stop (\d+) \| shop (.*)", log)
    expected = [("out", name, str(i)) for i in range(1, 7)] + [("return", name, str(i)) for i in range(6, -1, -1)]
    require([event[:3] for event in path] == expected, "Incomplete crew walk")
    events = re.findall(r"LogAutomationController: (Crew .*)", log)
    require(len(events) == 2 and events[1] == "Crew launch | total 2 replacement 1", "Missing launches")
    trip = re.fullmatch(rf"Crew round trip \| {name} \| distance ([\d.]+) step ([\d.]+) home ([\d.]+) \| berth {berth}", events[0])
    require(trip, "Missing walk measurements")
    distance, step, home = map(float, trip.groups())
    require(485. < distance < 650. and 0. < step <= .21 and home < .4, "Walk not continuous")
    graphics = inspect_graphics(log, "assembly cart crossing berth pilot")
    sightline = re.findall(r"Delivery view \| (\d+) clear frames \| back on foot", log)
    require(len(sightline) == 1 and int(sightline[0]) > 150, "Missing crew camera checks")
    views = {"station", "airlock", "shuttle", "ramp", "counter", "assembly", "cart", "crossing",
             "berth", "pilot", "restored", "descent", "home"}
    images = inspect_frames(folder, views)
    return dict(carrier=name, berth=berth, events=events, graphics=graphics, metres=distance, maxStep=step, home=home,
                stops=[p[-1] for p in path], images=images, saveSHA256=digest(snapshot))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=DEFAULT)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--visit", choices=NAMES, help="Visit a private copy of a one-loss save, retaining progress")
    mode.add_argument("--walk", choices=NAMES, help="Start from the crew station with a private simulator save")
    mode.add_argument("--check-route", choices=(*NAMES, "both"), help="Walk to the shop, order, return and launch")
    parser.add_argument("--graphics-workers", choices=(2, 4), type=int, help="Limit graphics preparation for --check-route")
    mode.add_argument("--verify", choices=(*NAMES, "both"), help="Check a delivery, restart and next two duels")
    args = parser.parse_args()
    if args.graphics_workers and not args.check_route:
        parser.error("--graphics-workers requires --check-route")
    check()
    game = args.game.resolve()
    check_package(game)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    walks = ROOT / ".runtime/crew-route"
    if args.walk:
        player = walks / "player" / args.walk
        seed(player, args.walk)
        launch(game, player / stamp, "Simulator", visit=args.walk, crew=True)
        return
    if args.check_route:
        for side in (NAMES if args.check_route == "both" else [args.check_route]):
            root = walks / stamp / side
            seed(root, side)
            (root / "original.json").write_bytes((root / "NextDuel" / f"{side}.json").read_bytes())
            launch(game, root, "Simulator", (side, 1), shop_review=inspect_route, visit=side, crew=True,
                   graphics_workers=args.graphics_workers)
        return
    if args.visit:
        player = RUNS / "player" / args.visit
        seed(player, args.visit)
        launch(game, player / stamp, "Simulator", visit=args.visit)
        return
    for side in (NAMES if args.verify == "both" else [args.verify]):
        root = RUNS / stamp / side
        launch(game, root, "Simulator", (side, 1), shop_review=inspect_shop)
        launch(game, root, "Menu", (side, 1), reopen=True, shop_review=inspect_shop)


if __name__ == "__main__":
    main()
