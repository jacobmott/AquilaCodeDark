"""Check one loss, an interrupted recovery and a single banked crate."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local

CHAPTERS = (
    ("cargo", "First cutter"), ("hit", "Last stand"), ("lost", "Loss receipt"),
    ("chart", "Follow the signal"), ("rebuild", "Replacement cutter"), ("fit", "Check destination"),
    ("wreck", "Broken hull"), ("inspect", "Recovery order"), ("send", "Send shuttle"),
    ("inbound", "Crate inbound"), ("aboard", "Back aboard"), ("jump", "Jump home"),
    ("home", "Delivery"), ("receipt", "Secured"),
)


def verify_wreck(images, log, film):
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            "-AquilaWreckReview" in log and ("-AquilaWreckFilm" in log) == film,
            "Expected a successful wreck review")
    require(len(re.findall(r"Wreck hit \| cutter 1 \| wave [1-9]\d* \| 1 aboard", log)) == 1 and
            log.count("Wreck saved | 1433 264 1 | cutter 1 | grade 1 | 0 banked") == 1 and
            log.count("Wreck aboard | cutter 2 | ordered, inbound and docked reloads | 1 green | 0 banked") == 1 and
            log.count(f"Wreck verified | {len(images)} frames | 1 loss | 1 green banked | 9 supplies | 0 markers") == 1,
            "Incomplete loss or recovery")
    require((len(images) > 750 if film else len(images) == len(CHAPTERS)) and
            all(p.name == f"Wreck{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Missing recovery frames")
    marks = [(key, int(frame)) for key, frame in re.findall(r"Wreck mark \| (\w+) \| (\d+)", log)]
    require([k for k, _ in marks] == [k for k, _ in CHAPTERS] and marks[0][1] == 0 and
            marks[-1][1] < len(images) and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check recovery chapter order")
    return dict(marks)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    render(folder, "Wreck", len(images), verify_wreck(images, log, True), CHAPTERS)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
