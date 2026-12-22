"""Encode the isolated Windows workshop review with its actual event times."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from recordings import local


CHAPTERS = (
    ("core", "Robot presses"), ("mill", "Workshop"), ("iron", "Iron from the hold"),
    ("press", "Cut the magazine"), ("drive", "Collect"), ("carry", "Delivery"),
    ("handoff", "Fighter jack"), ("loaded", "Loaded"), ("armed", "Assign crew"),
    ("combat", "Danger five"), ("fire", "Engagement"), ("loss", "Ship lost"),
    ("scout", "Scout recipe"), ("assembly", "Scout press"), ("hauler", "Hauler recipe"),
    ("rebuild", "Hauler press"), ("restored", "Both robots back"),
)


def encode(stamp):
    if not re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp):
        raise ValueError("Pass the isolated run timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    files = sorted(local(ROOT, folder / "frames").glob("*.png"))
    if ("Result={Success} Name={Workshop} Path={Aquila.Windows.Workshop}" not in log
            or "-AquilaWorkshopFilm" not in log or len(files) < 700
            or f"Workshop verified | {len(files)} frames" not in log
            or any(p.name != f"Mill{i:04d}.png" or p.is_symlink() for i, p in enumerate(files))):
        raise ValueError("Expected a complete workshop recording")
    marks = re.findall(r"Workshop mark \| (\w+) \| (\d+)", log)
    stops = {key: int(frame) for key, frame in marks}
    if ([k for k, _ in marks] != [k for k, _ in CHAPTERS] or stops["core"] != 0
            or list(stops.values()) != sorted(set(stops.values())) or stops["restored"] >= len(files)):
        raise ValueError("Check workshop chapter order")
    render(folder, "Mill", len(files), stops, CHAPTERS)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
