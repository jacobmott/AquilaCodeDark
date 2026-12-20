"""Validate the actual dispatch and command chair views, then encode the turn."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local


def verify_chair(images, log, film):
    require("Result={Success} Name={Captain} Path={Aquila.Windows.Captain}" in log,
            "Expected a successful captain inspection")
    verify = "Captain verified | 4 views | dispatch, inspection, isolated return"
    require(f"{verify} | {len(images) if film else 0} film frames" in log, "Missing chair return")
    if not film:
        require([p.name for p in images] == [f"Captain{i}.png" for i in range(4)], "Missing captain views")
        return {}
    require(len(images) >= 180 and all(p.name == f"Chair{i:04d}.png" and not p.is_symlink()
                                       for i, p in enumerate(images)), "Incomplete chair recording")
    marks = [(int(k), int(i)) for k, i in re.findall(r"Captain angle \| (\d+) \| (\d+)", log)]
    require([k for k, _ in marks] == [0, 1, 2, 3] and marks[0][1] == 0 and
            marks[-1][1] == len(images)-1 and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check captain chapters")
    return dict(zip(("dispatch", "chair", "optic", "side"), (i for _, i in marks)))


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    cues = verify_chair(images, log, True)
    render(folder, "Chair", len(images), cues,
           list(zip(cues, ("Dispatch", "Command chair", "Optic", "Side view"))))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
