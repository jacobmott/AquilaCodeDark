"""Validate and encode a fresh, isolated carrier turnaround. Never starts a game."""
import argparse
import json
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local

CHAPTERS = (
    ("overview", "Counter"), ("stock", "Parts"), ("inspect", "Cost and destination"),
    ("order", "Order"), ("assembly", "Assembly"), ("transfer", "Delivery"),
    ("delivered", "Handoff"), ("bay", "Service bay"), ("berth", "Survivor"),
    ("service", "Turnaround"), ("ready", "Ready"), ("launch", "Next duel"),
)


def verify_service(run, log, images, side, job, film):
    require(side in ("Delta", "Glacier") and job in ("Fighter", "Turret", "Keep"), "Invalid job")
    require(not (film and job == "Keep"), "Filming requires a delivery")
    expected = 552 if film else 8
    require(len(images) == expected and all(p.name == f"Bay{i:04d}.png" and not p.is_symlink()
            for i, p in enumerate(images)), "Missing service frames")
    mask = 3 if job == "Keep" else 2 if side == "Delta" else 1
    wing, mounts = 1 + int(job == "Fighter"), 59 + int(job == "Turret")
    require(f"Service verified | {expected} frames | {side} | {job} | sorties {wing} | replacement {wing-1} | "
            f"mounts {mounts} | parts {mask}" in log, "Service result does not match the next duel")
    save = run / "NextDuel" / f"{side}.json"
    require(list(save.parent.iterdir()) == [save] and not save.is_symlink(), "Unexpected win files")
    data = json.loads(save.read_bytes().decode("utf-8-sig"))
    opened = re.findall(rf"Service opened \| {side} \| {job} \| berth (\d+) \| mount (\d+) \|", log)
    require(len(opened) == 1, "Expected one visit to the counter")
    berth, mount = map(int, opened[0])
    require(berth in (1, 2) and 1 <= mount <= 60, "Invalid service destination")
    require(data["partsMask"] == mask and data["shop"] is False and data["duel"] == 2 and
            data["elapsedMs"] == (0 if job == "Keep" else 26000) and
            data["jobBerth"] == (berth if job == "Fighter" else 0) and
            data["jobMount"] == (mount if job == "Turret" else 0) and
            data["emptyMounts"] == ([] if job == "Turret" else [mount]) and
            [(b["berth"], b["empty"]) for b in data["berths"]] ==
            [(i, i == berth and job != "Fighter") for i in (1, 2)], "Inspect saved service inventory")
    stops = [(k, int(t)) for k, t in re.findall(r"Service stop \| (\w+) \| (\d+)", log)]
    if film:
        require([k for k, _ in stops] == [k for k, _ in CHAPTERS] and stops[0][1] == 0 and
                all(a[1] < b[1] for a, b in zip(stops, stops[1:])) and stops[-1][1] < expected,
                "Check service chapters")
    return dict(stops)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    frames = local(ROOT, folder / "frames")
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    require("Result={Success} Name={Service} Path={Aquila.Windows.Service}" in log, "Review did not pass")
    m = re.search(r"Service verified \| \d+ frames \| (Delta|Glacier) \| (Fighter|Turret) \|", log)
    require(m, "Expected a completed delivery")
    images = sorted(frames.glob("*.png"))
    stops = verify_service(folder, log, images, *m.groups(), True)
    render(folder, "Bay", len(images), stops, CHAPTERS)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
