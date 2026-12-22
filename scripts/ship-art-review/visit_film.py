"""Verify four separate Salt Reach trips, including their intervening reloads."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local

CHAPTERS = (
    ("yard", "Fitting deck"), ("first", "First contact"), ("split", "Equal shares"),
    ("share", "Sign"), ("welcome", "Second visit"), ("bonus", "Extra ore"),
    ("guards", "Deploy guards"), ("wary", "Third visit"), ("repair", "Their terms"),
    ("peace", "Make peace"), ("restored", "Fourth visit"), ("reward", "Trust restored"),
    ("trusted", "Shipment"), ("home", "Final return"),
)


def verify_visits(images, log, film):
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log,
            "Expected a passed extraction run")
    result = re.findall(r"Visits verified \| (\d+) frames \| (\d+) crates \| 4 trips \| 4 reloads", log)
    require(len(result) == 1, "Expected one four-trip review")
    frames, cargo = map(int, result[0])
    who = "Mera" if "-AquilaReducedMotion" in log else "Choir"
    orders = re.findall(r"Visit order \| (\d) \| (\w+) \| (\w+) \| (\d+) ore \| (\d+) hold \| (\d+) pack", log)
    returns = re.findall(r"Visit home \| (\d) \| (\d+) stored \| (\d+) supplies", log)
    require(len(orders) == len(returns) == 4, "Incomplete settlement history")
    total, supplies = 0, 15
    for i, (order, home) in enumerate(zip(orders, returns)):
        leg, speaker, action, ore, crates, pack = order
        require(int(leg) == int(home[0]) == i+1 and speaker == who and
                action == ("share", "guards", "peace", "trusted")[i], "Unexpected order")
        require((pack == "0" and int(crates) >= 2) if i == 1 else
                (pack == "1" and crates == "1" and int(ore) == (1, None, 0, 2)[i]), "Wrong settlement")
        total += int(crates)
        supplies += int(crates)+int(ore)-(2 if i == 1 else 0)
        require(total == int(home[1]) and supplies == int(home[2]), "Incorrect cumulative manifest")
    require(total == cargo and frames == len(images) and (frames > 1100 if film else frames == len(CHAPTERS)) and
            all(p.name == f"Visit{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Incomplete return recording")
    marks = [(k, int(i)) for k, i in re.findall(r"Visit mark \| (\w+) \| (\d+)", log)]
    require([k for k, _ in marks] == [k for k, _ in CHAPTERS] and marks[0][1] == 0 and
            marks[-1][1] < frames and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check return chapters")
    return dict(marks)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    stops = verify_visits(images, log, True)
    render(folder, "Visit", len(images), stops, CHAPTERS)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
