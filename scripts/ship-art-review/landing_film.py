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
LOGGING = (
    *FOREST[:-4], ("unload", "Unload into the ship"), ("stowed", "Two logs in storage"),
    ("guardRoad", "Hold the road"), ("outAgain", "Second trip"), ("deepTrail", "Past the stump"),
    ("nextTree", "Second tree"), ("nextLogs", "Load the forester"), ("nextHaul", "Return with timber"),
    ("nextUnload", "Unload again"), ("fourLogs", "Four logs in storage"), ("lastRun", "Third trip"),
    ("farGrove", "Far clearing"), ("lastTree", "Third tree"), ("lastHaul", "Final load"),
    ("lastUnload", "Fill the rack"), ("fullRack", "Six logs aboard"), *CHAPTERS[-4:],
)


MINE_RETURN = (
    ("drop", "Mountain landing"), ("miner", "Deploy the drill"), ("mountain", "Mine entrance"),
    ("tunnel", "Follow the miner"), ("drill", "Cut the seam"), ("bin", "First load"),
    ("returning", "Back to the ship"), ("unload", "Ore hoist"), ("choose", "Risk a second trip"),
    ("gate", "Stronghold"), ("guards", "Defend the road"), ("deeper", "Drill deeper"),
    ("second", "Unload again"), ("choice", "Four iron aboard"), ("lift", "Call for pickup"),
    ("home", "Home with the iron"),
)
MINE_STAY = (
    ("choice", "Same four iron"), ("wave", "Another wave"), ("third", "Third trip"),
    ("breach", "Road overrun"), ("wreck", "Dropship lost"), ("home", "Return without iron"),
)


def mine_chapters(stay, danger, lost, cover=False):
    if not danger:
        return MINE_STAY if stay else MINE_RETURN
    chapters = (("approach", "Six logs available"), ("barricades", "Raise both walls"),
                ("reinforce", "Guard view"), ("incoming", "Incoming fire"),
                ("opposite", "Other flank")) if cover else ()
    chapters += (("second", "Second delivery"), ("choice", "Four iron aboard"))
    if stay:
        chapters += (("third", "One more trip"), ("thirdCut", "Cut deeper"), ("gateRush", "Heavy wave"),
                     ("line", "Guard line"), ("lastBin", "Last load"))
        if lost and lost < 2770:
            chapters += (("wreck", "Dropship lost"),)
        if not lost or lost + 90 > 2770:
            chapters += (("finalLift", "Smoke over the pad" if lost and lost < 2770 else "Fight through liftoff"),)
    else:
        chapters += (("lift", "Early pickup"),)
    if lost >= 2770:
        chapters += (("wreck", "Dropship lost"),)
    return chapters + (("home", "Back at port"),)


def verify_mine(images, log, stay, danger=None, cover=False):
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            all(f"-Aquila{k}" in log for k in ("IronMine", "SecondRun", "MineWatch")) and
            ("-AquilaHoldMine" in log) == stay, "Missing mine defense orders")
    require(images and all(not p.is_symlink() and p.name == f"Loop{i:04d}.png" for i, p in enumerate(images))
            and f"Landing verified | {len(images)} frames |" in log, "Check mine frames")
    fork = re.findall(r"Mine fork \| tick (\d+) \| wave (\d+) \| guards (\d+) \| hull (\d+) \| iron (\d+) \| orders (\d+) (\d+)", log)
    end = re.findall(r"Mine outcome \| tick (\d+) \| wave (\d+) \| guards (\d+) \| hull (\d+) \| iron (\d+) \| lost (\d+) \| recall (\d+)", log)
    require(len(fork) == len(end) == 1 and fork[0][0] == "1920" and fork[0][4:] == ("4", "1090", "1550")
            and int(fork[0][1]) == (2 if danger else 3) and int(fork[0][3]) > 0, "Check the second decision")
    if danger:
        system = {1: 264, 3: 282}[danger]
        require(f"-AquilaMineDanger={danger}" in log and
                f"Mine comparison | danger {danger} | star {system} | hull 3 | Siege Flight | delay 720" in log,
                "Check the chart, guards and battleship")
    require(("-AquilaTimberCover" in log) == cover, "Unexpected timber order")
    if cover:
        wall = re.findall(r"Mine cover \| issued 230 \| timber 2 \| blocked (\d+) \| walls (\d+) (\d+)", log)
        require(danger and "Mine wood | 3 harvesters | 6 sealed | opened 6 |" in log and len(wall) == 1,
                "Check timber delivery and purchase")
        blocked, left, right = map(int, wall[0])
        require(blocked > 0 and left <= 48 and right <= 48 and blocked + left + right == 96,
                "Cover must intercept real damage")
    tick, wave, guards, hull, iron, lost, recall = map(int, end[0])
    require((tick == 3000 and iron == 6 and hull > 0 and not recall) if stay and danger and not lost else
            (lost > 1920 and tick == lost + 90 and not (iron or hull or recall)) if stay else
            (recall == 1920 and tick == 2110 and iron == 4 and hull > 0 and not lost),
            "Check the mine pickup or wreck")
    require(re.findall(r"Mine delivered \| (\d+) iron \| \d+ crates \| reloaded", log) == [str(iron)],
            "Iron at the dock does not match the pickup")
    labels = mine_chapters(stay, danger, lost, cover)
    entries = re.findall(r"Extraction stop \| (\w+) \| (\d+)", log)
    marks = [int(at) for _, at in entries]
    require([k for k, _ in entries] == [k for k, _ in labels] and marks == sorted(set(marks)) and
            marks[0] == 0 and marks[-1] < len(images), "Check mine chapters")
    return dict(zip((k for k, _ in entries), marks))


def verify_crew(images, log):
    """Require both outcomes to start from the identical loaded ship and defense."""
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Crew filmed | {len(images)} frames | two dropships | forked landing | no payout" in log and
            images and all(p.name == f"Crew{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Incomplete convoy film")
    cases = [dict(zip(("danger", "machines", "first", "second", "stayed", "waves", "lost", "guards"), map(int, row)))
             for row in re.findall(r"Crew trial \| danger (\d) \| machines (\d) \| first (\d+) \| second (\d+) "
                                   r"\| stayed (\d+) \| waves (\d+) \| lost (\d+) \| guards (\d+)", log)]
    require(len(cases) == 10 and {(x["danger"], x["machines"]) for x in cases} ==
            {(d, n) for d in range(1, 6) for n in (2, 3)}, "Missing crew or danger level")
    split = re.search(r"Crew split \| danger (\d) \| (\w+) \| tick (\d+) \| lost (\d+) \| (\d+) shots", log)
    require(split is not None, "Missing branch point")
    danger, wood, tick, lost, count = split.groups()
    chosen = next(x for x in cases if x["danger"] == int(danger) and x["machines"] == 3)
    require(chosen["first"] == 6 and not chosen["stayed"] and chosen["lost"] == int(lost) > int(tick),
            "The fork needs a real escape and a loss")
    shots = re.findall(r"Crew shot \| (\w+) \| (\d+) \| (\d+) \| (\d+)", log)
    stops = {}
    cursor = 0
    for key, start, a, b in shots:
        require(key not in stops and int(start) == cursor and int(b) > int(a), "Crew film clock skipped")
        stops[key] = cursor
        cursor += int(b) - int(a)
    keys = ("twins", "twoTrees", "fourLogs", "heavy", "stronghold", "threeTrees", "defend", "threeCranes",
            "choice", "leave", "stay", "reinforce", "breach", "lost")
    require(cursor == len(images) and len(stops) == int(count) and
            tuple(k for k in stops if k in keys) == keys, "Missing crew shots")
    states = {int(frame): tuple(map(int, rest)) for frame, *rest in re.findall(
        r"Crew state \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+)", log)}
    require(all(i in states for i in stops.values()), "Missing crew state")
    fork = states[stops["leave"]]
    require(fork == states[stops["stay"]] and fork[0] == int(tick) + 1 and fork[1] == 3 and
            fork[-2] > 0 and fork[-1] == 6 and states[stops["fourLogs"]][-1] == 4, "Mismatched loaded ships")
    # The original trial lost all second loads. When a second pickup is shown,
    # compare the actual wreck branch to the same instant of the successful lift.
    if chosen["second"] or "secondExit" in stops:
        require(chosen["second"] == 12 and "secondExit" in stops and "lastStand" in stops and
                stops["stay"] < stops["secondExit"] < stops["lastStand"] < stops["breach"], "Missing second pickup")
        second = states[stops["secondExit"]]
        require(second[0] == fork[0] + 900 and second[1] == 3 and second[-2] > 0 and second[-1] == 12,
                "Second pickup needs another complete load")
        require(states[stops["lastStand"]] == second, "Mismatched second pickup")
    final = states[stops["lost"]]
    require(final[0] == int(lost) and final[2] > fork[2] and final[-2:] == (0, 0), "Loss must clear the load")
    return dict(cases=cases, danger=int(danger), wood=wood, decision=int(tick), loss=int(lost), stops=stops,
                firstWave=fork[2], lastWave=final[2], guards=fork[3], hull=fork[4])


def verify_forests(images, log, *, film=False):
    marker = ("Forest film | 3000 frames | five systems | no payout" if film else
              "Forest views | 36 frames | five systems and pine revisit | no payout")
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and marker in log,
            "Incomplete forest survey")
    require(len(images) == (3000 if film else 36) and
            all(p.name == f"Stand{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Missing forest views")
    sites = re.findall(r"Forest world \| danger (\d) \| system (\d+) \| planet (\d) \| (\w+)", log)
    geometry = re.findall(r"Forest terrain \| danger (\d) \| kind (\d) \| trees (\d+) \| dry ([\d.]+) m2", log)
    names = ("Pine", "Cedar", "Redwood", "Silverwood", "Starwood", "Pine")
    require(len(sites) == len(geometry) == (5 if film else 6), "Missing or extra forest sites")
    if not film:
        require(sites[0] == sites[-1] and geometry[0] == geometry[-1],
                "Restore both forest and wood after visiting another system")
    rows = []
    for i, ((danger, system, planet, name), (band, kind, trees, area)) in enumerate(zip(sites, geometry)):
        require(danger == band == str(i % 5 + 1) and name == names[i] and int(kind) == i % 5 and
                (int(system) + int(planet)) % 6 == 1, "Wrong ocean site or species")
        require(i in (0, 5) or (int(trees) > rows[-1]["trees"] and float(area) > rows[-1]["squareMetres"]),
                "A harder forest must have more land and more trees")
        rows.append(dict(danger=int(danger), system=int(system), planet=int(planet), wood=name,
                         trees=int(trees), squareMetres=float(area)))
    return rows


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
        repeat = "Landing mark | unload |" in log
        if repeat:
            receipt = "Timber delivered | 6 timber | 0 iron | guard crates 3 | forest reload | forester reconnect"
            checks = re.findall(r"Timber replay \| (\d+) \| 3 reserved \| no early payout", log)
            require(crates >= 3 and checks == ["1020", "1460", "1960", "2840"], "Check repeated timber trips")
        else:
            receipt = "Timber delivered | 2 timber | 0 iron | guard crates 2 | forest reload | forester reconnect"
        require(re.findall(r"Timber delivered \| [^\r\n]+", log) == [receipt] and "Iron delivered |" not in log,
                "Check timber delivery after extraction")
        chapters = LOGGING if repeat else FOREST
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
    if "-AquilaMineWatch" in log:
        stay = "-AquilaHoldMine" in log
        level = re.search(r"-AquilaMineDanger=(\d+)", log)
        danger = int(level[1]) if level else None
        cover = "-AquilaTimberCover" in log
        stops = verify_mine(images, log, stay, danger, cover)
        lost = int(re.search(r"Mine outcome .*? lost (\d+)", log)[1])
        render(folder, "Loop", len(images), stops, mine_chapters(stay, danger, lost, cover))
        return
    stops = verify_landing(images, log, True)
    chapters = PLANNED if "fitting" in stops else CHAPTERS
    if "forester" in stops:
        chapters = LOGGING if "unload" in stops else FOREST
    elif "miner" in stops:
        chapters = SECOND if "commit" in stops else DRILL
    render(folder, "Land", len(images), stops, chapters)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
