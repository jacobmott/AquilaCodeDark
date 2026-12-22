"""Check four isolated rescue trials and one paid, reloaded deployment."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local

CHAPTERS = (
    ("yard", "Fitting wrench"), ("stock", "Standard pursuit"), ("jump", "Jump under fire"),
    ("standard", "Standard result"), ("silk", "Silk drive"), ("drive", "Engines"),
    ("speed", "Pursuit results"), ("hold", "Standard defense"), ("fire", "Incoming fire"),
    ("baseline", "Defense result"), ("ice", "Shield link"), ("cover", "Jump with ice"),
    ("cooling", "Defense results"), ("quote", "Check price"), ("paid", "Installed"),
    ("hull", "Inspect the hull"), ("live", "Live deployment"),
)


def verify_refit(images, log, film):
    design = 2 if "-AquilaReducedMotion" in log else 1
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            "-AquilaRefitReview" in log and ("-AquilaRefitFilm" in log) == film,
            "Expected a successful refit review")
    require(log.count(f"Refit verified | {len(images)} frames | kit {design} | four trials free | "
                      "15 to 11 to 4 | installed on cutter 1") == 1, "Check refit cost and deployment")
    require((len(images) > 2000 if film else len(images) == len(CHAPTERS)) and
            all(p.name == f"Refit{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Missing cutter frames")
    marks = [(key, int(frame)) for key, frame in re.findall(r"Refit mark \| (\w+) \| (\d+)", log)]
    require([k for k, _ in marks] == [k for k, _ in CHAPTERS] and marks[0][1] == 0 and
            marks[-1][1] < len(images) and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check trial order")
    return dict(marks)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    render(folder, "Refit", len(images), verify_refit(images, log, True), CHAPTERS)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
