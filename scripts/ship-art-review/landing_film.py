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
PLANNED = (
    ("fitting", "Walker deck entrance"), ("pair", "Both frames"), ("swap", "Swap weapons"),
    ("wings", "Air support"), ("brief", "Flight orders"), ("ready", "Launch plan"),
    *CHAPTERS[:4], ("field", "Clear the ramp"), ("sensor", "Siege artillery"),
    ("mine", "Air escort"), ("city", "Hold the firing line"), *CHAPTERS[8:],
)


APPROACH = (
    *PLANNED[:10], ("miner", "Mining robot"), ("turn", "Clear the ramp"),
    ("portal", "Mountain approach"), ("enter", "Enter the cave"), ("tunnel", "Underground"),
    ("face", "Iron seam"), ("cut", "Drill"), ("optic", "Cutter camera"), ("bin", "Load iron"),
)
HAUL = (
    ("back", "Reverse"), ("rear", "Rear camera"), ("loaded", "Loaded miner"),
    ("out", "Haul out"), ("daylight", "Exit"),
)
DRILL = (*APPROACH, *HAUL, ("returning", "Board"), *CHAPTERS[-4:])
SECOND = (
    *APPROACH, ("commit", "Order second run"), *HAUL, ("returning", "Unload"),
    ("counter", "Counterattack"), ("guard", "Defend"), ("again", "Second approach"),
    ("secondface", "Deeper seam"), ("secondcut", "Cut more iron"), ("secondbin", "Fill the bin again"),
    ("secondback", "Reverse"), ("secondout", "Haul out"), ("board", "Board"), *CHAPTERS[-4:],
)
FOREST = (
    *PLANNED[:10], ("forester", "Logging robot"), ("turn", "Leave the ramp"), ("grove", "Forest path"),
    ("clearing", "Clearing"), ("saw", "Saw camera"), ("fall", "Fell the tree"), ("trim", "Cut logs"),
    ("grip", "Lift log"), ("stack", "Stack logs"), ("haul", "Haul timber"), ("rack", "Rack camera"),
    ("trail", "Return trail"), ("board", "Board"), *CHAPTERS[-4:],
)


def verify_landing(images, log, film):
    count = len(images)
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log,
            "Expected a passed extraction run")
    result = re.findall(r"Landing verified \| (\d+) frames \| (\d+) crates \| (\d+) guards\b", log)
    require(len(result) == 1, "Expected one verified landing")
    frames, crates, guards = map(int, result[0])
    require(crates >= 2 and guards >= 1, "Expected two stored crates and one surviving guard at minimum")
    chapters = PLANNED if "Landing mark | fitting |" in log else CHAPTERS
    second = "-AquilaSecondRun" in log
    drill = "-AquilaIronMine" in log
    forest = "-AquilaForest" in log
    require(not second or drill, "Missing miner order for the second load")
    require(not (forest and drill), "Choose one surface worker")
    if forest:
        receipt = "Timber delivered | 2 timber | 0 iron | guard crates 2 | forest reload | forester reconnect"
        require(re.findall(r"Timber delivered \| [^\r\n]+", log) == [receipt] and "Iron delivered |" not in log,
                "Check timber delivery after extraction")
        chapters = FOREST
    elif drill:
        receipt = ("Iron delivered | 4 iron | second load | counterattack reload | guard crates 2" if second else
                   "Iron delivered | 2 iron | underground reload | guard crates 2 | miner reconnect")
        require(re.findall(r"Iron delivered \| [^\r\n]+", log) == [receipt], "Check iron delivery after extraction")
        chapters = SECOND if second else DRILL
    elif chapters is PLANNED:
        require("Opening verified | 8 m siege | 6.2 m flying | one pack" in log, "Missing deployment check")
    require(frames == count and (count >= 1200 if film else count == len(chapters)) and
            all(p.name == f"Land{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Incomplete landing recording")
    marks = [(key, int(i)) for key, i in re.findall(r"Landing mark \| (\w+) \| (\d+)\b", log)]
    require([key for key, _ in marks] == [key for key, _ in chapters] and marks[0][1] == 0 and
            marks[-1][1] < count and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check landing chapters")
    return dict(marks)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    stops = verify_landing(images, log, True)
    chapters = PLANNED if "fitting" in stops else CHAPTERS
    if "forester" in stops:
        chapters = FOREST
    elif "miner" in stops:
        chapters = SECOND if "commit" in stops else DRILL
    render(folder, "Land", len(images), stops, chapters)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
