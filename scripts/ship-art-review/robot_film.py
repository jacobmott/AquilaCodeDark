"""Check the dispatch route and encode two autonomous deck assignments."""
import argparse
import re

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local


def chapter_marks(images, log, film):
    marks = [(ship+"-"+stage, int(i)) for ship, stage, i in re.findall(
        r"Robot frame \| (Delta|Glacier) \| (ramp|aisle|post) \| (\d+)", log)]
    names = {ship+"-"+stage for ship in ("Delta", "Glacier") for stage in ("ramp", "aisle", "post")}
    require(all(log.count(f"Robot at post | {ship} |") == 1 for ship in ("Delta", "Glacier")),
            "Both robot assignments must finish")
    if film:
        require(f"Robot survey returned | {len(images)} film frames" in log and
                all(p.name == f"Drive{i:04d}.png" for i, p in enumerate(images)), "Incomplete robot film")
        require(len(marks) == 6 and {k for k, _ in marks} == names and marks[0][1] == 0 and
                all(a[1] < b[1] for a, b in zip(marks, marks[1:])) and marks[-1][1] == len(images)-1,
                "Robot chapters do not match the drive")
        require([name.split("-")[1] for name, _ in marks] == ["ramp", "aisle", "post"] * 2 and
                marks[0][0].split("-")[0] == marks[1][0].split("-")[0] == marks[2][0].split("-")[0],
                "Check the robot route order")
    else:
        require(len(images) == 6 and {p.stem for p in images} == names, "Missing robot view")
    return dict(marks)


def check_views(images, log, film):
    from PIL import Image, ImageChops

    marks = chapter_marks(images, log, film)
    views = [images[i] for i in marks.values()] if film else images
    for path in views:
        with Image.open(path) as image:
            require(image.size == (1600, 900), "Unexpected survey resolution")
            view = image.resize((320, 180)).convert("L").crop((98, 35, 222, 159))
            # A wall and a dark ceiling can have high contrast even before the robot appears.
            edges = ImageChops.difference(view, ImageChops.offset(view, 1, 0)).histogram()
            require(sum(edges[12:]) >= 300, f"Check the robot and deck in {path.name}")
    return marks


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    require("Result={Success} Name={RobotSurvey} Path={Aquila.Windows.RobotSurvey}" in log,
            "Expected a successful survey")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    require(not any(p.is_symlink() for p in images), "Unexpected linked frame")
    stops = check_views(images, log, True)
    render(folder, "Drive", len(images), stops, [(k, k.replace("-", " ")) for k in stops])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
