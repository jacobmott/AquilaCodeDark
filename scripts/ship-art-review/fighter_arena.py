"""Local Windows duels. Each launch gets fresh simulator and campaign folders."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import subprocess

from aquila_engine import ROOT, check, check_cook, check_package, validate_result
from boarding_review_run import digest, journals, write
from next_duel import require
from recordings import register

ESCORT_TESTS = ("Aquila.Combat.FighterWings", "Aquila.Combat.FighterRoutes",
                "Aquila.Combat.FighterSwarm", "Aquila.Combat.CarrierStores")


def protected_state():
    state = journals()
    require(state["linked"] and state["parent"] == state["revision"] - 1 and state["desktop"],
            "Inspect both real journals before launch")
    wins = json.loads((ROOT / "Docs/Testing/native-shared-parts.json").read_bytes())["carriers"]
    require(len(wins) == 2 and all(digest(ROOT / win["original"]) == win["sha256"] for win in wins.values()),
            "Original simulator wins changed")
    return state


def check_frames(frames, mode):
    from PIL import Image

    opening = {"Menu": "menu", "Simulator": "carrier", "FighterArena": "direct"}[mode]
    expected = {opening, "exchange", "pass", "delta", "glacier", "result"}
    log = (frames.parent / "game.log").read_text("utf-8-sig", errors="replace")
    if "start | equipment enabled" in log:
        expected.update(("equipment", "belly"))
    if "equipment enabled | fighter effects" in log:
        expected.update(("turrets", "shield", "offline", "breakup", "wings", "contact"))
    if "fighter effects | momentum" in log:
        expected.update(("vertical", "scar"))
    if "momentum | spectator cameras" in log:
        expected.update(("deltaPilot", "glacierPilot", "glance", "orbit", "wingView", "rearView", "bellyView", "disabledView"))
    if "spectator cameras | tracking" in log:
        expected.update(("trackOrbit", "trackPass", "trackTurret", "trackGlacier"))
    require({p.stem for p in frames.glob("*.png")} == expected, "Incomplete arena capture")
    for name in expected - {"menu", "carrier"}:
        with Image.open(frames / f"{name}.png") as image:
            require(image.size == (1600, 900), "Unexpected arena dimensions")
            # Exclude all HUD pixels. A visible Slate score alone can hide a blank 3D view.
            view = image.crop((0, 155, 1600, 790)).convert("L")
            require(sum(view.histogram()[32:]) > 1000, f"Check visible fighters in {name}")


def check_carrier_frames(frames):
    from PIL import Image

    expected = {side + view for side in ("delta", "glacier") for view in ("Bridge", "Orbit", "Turret", "Fighter")}
    require({p.stem for p in frames.glob("*.png")} == expected, "Incomplete carrier views")
    for name in expected:
        with Image.open(frames / f"{name}.png") as image:
            require(image.size == (1600, 900), "Unexpected carrier dimensions")
            middle = image.crop((0, 155, 1600, 535)).convert("L")
            require(sum(middle.histogram()[32:]) > 1000, f"Check the carrier view in {name}")


def check_packs(directory, expected):
    """Check the actual framing and lengths independently from the in-game reader."""
    files = sorted(directory.glob("*.aqpack"))
    require(not list(directory.glob("*.aqdemo")), "New battles should be packed")
    lengths = []
    for path in files:
        data = path.read_bytes()
        pos = 0
        while pos < len(data):
            header = data[pos:pos+8]
            size = int.from_bytes(header[4:6], "little")
            require(len(header) == 8 and header[:4] == b"AQP1" and
                    int.from_bytes(header[6:8], "little") == 65535-size and
                    0 < size <= 1024 and pos + 8 + size <= len(data), "Incomplete battle pack")
            lengths.append(size)
            pos += 8 + size
    require(sorted(lengths) == sorted(expected), "Unexpected battle lengths")
    return files


def launch(game, mode, test=None, *, history=False, reopen=None, film=False, reel=False, dx11=False):
    check()
    check_package(game)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    run = ROOT / ".runtime/fighter-arena" / stamp
    require(run.resolve() == run, "Unexpected link in arena folder")
    run.mkdir(parents=True)
    movie = test == "Aquila.Windows.MovieNight"
    room = test == "Aquila.Windows.MemoryRoom"
    treasure = test == "Aquila.Windows.TreasureRoom"
    atlas = test == "Aquila.Windows.StarAtlas"
    require(not reel or treasure, "The short reel requires the Treasure Room test")
    film = film or reel
    require(not film or room or treasure or atlas, "Choose a room or Star Atlas review for capture")
    require(not history or not test, "Playtest history cannot be used for automation")
    require(not reopen or (movie and reopen.parent == run.parent and reopen.is_dir()), "Invalid reopen test")
    profile = run.parent / "local-history" if history else reopen or run
    require(profile.resolve() == profile and all((profile / k).resolve() == profile / k
            for k in ("NextDuel", "ShipHistory", "Campaign", "Cargo")), "Unexpected link in isolated profile")
    args = [str(game), f"-AquilaMode={mode}", f"-AquilaDuelDir={profile / 'NextDuel'}",
            f"-AquilaSaveDir={profile / 'Campaign'}", f"-UserDir={run / 'User'}",
            f"-abslog={run / 'game.log'}", "-windowed", "-NoSplash", "-ForceRes", "-ResX=1600", "-ResY=900"]
    if dx11:
        require(treasure, "Alternate renderer is only used for the isolated Treasure Room checks")
        args += ["-d3d11"]
    frames = run / "frames"
    result = run / "result.json"
    if test:
        frames.mkdir()
        names = ESCORT_TESTS if test == "escorts" else (test,)
        if movie or room or treasure or atlas:
            args += ["-AquilaHistoryTest"]
            if film:
                args += ["-AquilaAtlasTour" if atlas else "-AquilaTreasureFilm" if treasure else "-AquilaMemoryFilm"]
                if reel:
                    args += ["-AquilaRewardReel"]
            if reopen:
                args += ["-ReopenHistory"]
        args += ["-AgentMode", "-RenderOffscreen", "-nosound", "-UseFixedTimeStep", "-FPS=30",
                 "-ExitTimeout=720" if film and (treasure or atlas) else "-ExitTimeout=240",
                 "-NoProgressTimeout=480" if film else "-NoProgressTimeout=120", f"-ResultFile={result}",
                 f"-AquilaArenaFrames={frames}", f"-ExecCmds=Automation RunTests {'+'.join(names)}; SoftQuit"]
    before = protected_state()
    write(run / "before.json", before)
    print(run, flush=True)
    try:
        code = subprocess.run(args, cwd=game.parent, timeout=900 if film else 300 if test else None,
                              creationflags=subprocess.CREATE_NO_WINDOW).returncode
    finally:
        after = protected_state()
        write(run / "after.json", after)
        images = sorted(frames.glob("*.png"))
        if images:
            register(images, "temporary", "Star Atlas Windows checks" if atlas else
                     "Treasure Room Windows checks" if treasure else
                     "Ship History Windows checks" if movie or room else "Carrier camera Windows checks" if test == "Aquila.Windows.CarrierCameras"
                     else "Fighter arena Windows checks")
        require(after == before, "Journal changes detected. Inspect before any further launch.")
    if not test:
        require(code == 0, f"Exit {code}")
        return
    validate_result(result, code)
    check_cook(run / "game.log")
    log = (run / "game.log").read_text("utf-8-sig", errors="replace")
    for name in names:
        require(f"Result={{Success}} Name={{{name.split('.')[-1]}}} Path={{{name}}}" in log, f"Missing pass for {name}")
    require("Aquila native campaign started" not in log and "Aquila save:" not in log and
            (movie or not any((run / "NextDuel").glob("*"))) and not any((profile / "Campaign").glob("*")), "Unexpected save activity")
    if atlas:
        require("Star Atlas | verified" in log, "Incomplete orbit test")
        stops = {"universe", "galaxy", "planet", "mine", "fight", "salvage", "repair", "clear"}
        if film:
            require(len(images) > 600 and f"Star Atlas | filmed {len(images)} frames" in log and
                    all(p.name == f"Chart{i:04d}.png" for i, p in enumerate(images)) and
                    all(f"Atlas stop | {key} |" in log for key in stops), "Incomplete atlas tour")
        else:
            require({p.stem for p in images} == stops | {"menu"}, "Incomplete Star Atlas route")
        check_packs(profile / "ShipHistory", [593])
        require(len(list((profile / "Cargo").glob("*.aqc"))) == 2, "Missing Atlas cargo snapshots")
    if treasure:
        if film:
            require(len(images) == (917 if reel else 2115) and f"Treasure Room | filmed {len(images)} frames" in log and
                    all(p.name == f"Hold{i:04d}.png" for i, p in enumerate(images)), "Incomplete Treasure Room film")
        else:
            require("Treasure Room | verified" in log and {p.stem for p in images} ==
                    {"arrival", "inbound", "sealed", "opening", "jackpot", "stock"}, "Incomplete cargo review")
        check_packs(profile / "ShipHistory", [593])
        require(len(list((profile / "Cargo").glob("*.aqc"))) == 2, "Missing cargo snapshots")
    if room:
        check_packs(profile / "ShipHistory", [95, 593])
        require("Memory Room | verified both" in log, "Incomplete room test")
        if film:
            require(all((frames / f"Wall{i:04d}.png").is_file() for i in range(510)), "Incomplete wall review")
    if movie:
        files = check_packs(profile / "ShipHistory", [95, 593, 593])
        require(log.count("Ship history | Replay complete") == 3 and "Movie Night test | verified 3" in log,
                "Replay results did not match")
        require(len(images) == (3 if reopen else 6), "Missing history frames")
        if not reopen:
            snapshot = {p: digest(p) for p in files + list((profile / "NextDuel").glob("*.json"))}
            launch(game, mode, test, reopen=profile)
            require(all(digest(p) == expected for p, expected in snapshot.items()), "Playback changed the archive or win")
    if test == "Aquila.Windows.FighterArena":
        require("Fighter arena | graphics ready" in log and "Arena finished |" in log, "Incomplete arena run")
        check_frames(frames, mode)
    if test == "Aquila.Windows.CarrierCameras":
        require("Carrier cameras | orbit " in log and log.count("Carrier seats | side ") >= 2,
                "Incomplete carrier checks")
        check_carrier_frames(frames)
    print("Passed", test, len(images), "frames")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, required=True)
    parser.add_argument("--history", action="store_true", help="Keep the personal simulator archive between manual sessions")
    parser.add_argument("--reel", action="store_true", help="Record the four Treasure Room openings")
    parser.add_argument("--film", action="store_true", help="Film the isolated Star Atlas, Treasure Room or Memory Room review")
    parser.add_argument("--mode", choices=("Menu", "FighterArena", "Simulator"), default="FighterArena")
    parser.add_argument("--test", choices=("Aquila.Combat.FighterArena", "Aquila.Windows.FighterArena",
                                          "Aquila.Windows.CarrierCameras", "Aquila.Combat.BattleRecord",
                                          "Aquila.Combat.ArchiveScale", "Aquila.Windows.MemoryRoom",
                                          "Aquila.Combat.Cargo", "Aquila.Windows.TreasureRoom",
                                          "Aquila.Combat.OrbitBattle", "Aquila.Windows.StarAtlas",
                                          "Aquila.Windows.MovieNight", "escorts"))
    options = parser.parse_args()
    if options.test == "Aquila.Windows.CarrierCameras" and options.mode == "FighterArena":
        parser.error("Carrier cameras require --mode Simulator or --mode Menu")
    if options.test in ("Aquila.Windows.MovieNight", "Aquila.Windows.MemoryRoom",
                        "Aquila.Windows.StarAtlas", "Aquila.Combat.OrbitBattle",
                        "Aquila.Windows.TreasureRoom", "Aquila.Combat.Cargo") and options.mode != "Menu":
        parser.error("The archive and cargo tests start in Menu")
    launch(options.game.resolve(), options.mode, options.test, history=options.history, film=options.film, reel=options.reel)
