"""Verify the Salt Reach landing and encode its return to port."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local

CHAPTERS = (
    ("orbital", "Salt Reach from orbit"), ("drop", "Descent"), ("ramp", "Deploy the guards"),
    ("chase", "Infantry"), ("field", "Walkers and scouts"), ("sensor", "Siege artillery"),
    ("mine", "Close combat"), ("city", "Flight conversion"), ("flight", "Air support"),
    ("lift", "Cargo and liftoff"), ("return", "Return to orbit"), ("jump", "Jump home"), ("home", "Home port"),
)


def verify_landing(images, log, film):
    count = len(images)
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log,
            "Expected a passed extraction run")
    result = re.findall(r"Landing verified \| (\d+) frames \| (\d+) crates \| (\d+) guards\b", log)
    require(len(result) == 1, "Expected one verified landing")
    frames, crates, guards = map(int, result[0])
    require(crates >= 2 and guards >= 1, "Expected two stored crates and one surviving guard at minimum")
    require(frames == count and (count >= 1200 if film else count == len(CHAPTERS)) and
            all(p.name == f"Land{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Incomplete landing recording")
    marks = [(key, int(i)) for key, i in re.findall(r"Landing mark \| (\w+) \| (\d+)\b", log)]
    require([key for key, _ in marks] == [key for key, _ in CHAPTERS] and marks[0][1] == 0 and
            marks[-1][1] < count and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check landing chapters")
    return dict(marks)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    render(folder, "Land", len(images), verify_landing(images, log, True), CHAPTERS)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
