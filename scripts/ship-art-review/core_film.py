"""Verify the ship core, both robots and the same hold after travel."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local

CHAPTERS = (("dispatch", "Dispatch"), ("presses", "Your core"), ("assembly", "Two kits"),
            ("ready", "Robots ready"), ("vale", "Cargo order"), ("hold", "Treasure Room"),
            ("delivery", "Crate stored"), ("scout", "Scout camera"), ("orbit", "Follow the robot"))


def verify_core(images, log, film):
    count = len(images)
    require("Result={Success} Name={Core} Path={Aquila.Windows.Core}" in log and
            f"Core verified | {count} frames | 2 robots | 1 crate | scout linked | saved" in log,
            "Missing robot delivery, scout link or reload")
    require((count >= 450 if film else count == len(CHAPTERS)) and
            all(p.name == f"Core{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Incomplete core recording")
    marks = [(k, int(i)) for k, i in re.findall(r"Core mark \| (\w+) \| (\d+)", log)]
    require([k for k, _ in marks] == [k for k, _ in CHAPTERS] and marks[0][1] == 0 and
            marks[-1][1] < count and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check core chapters")
    return dict(marks)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    render(folder, "Core", len(images), verify_core(images, log, True), CHAPTERS)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
