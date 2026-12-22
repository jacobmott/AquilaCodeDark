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


def launch(game, mode, test=None, *, history=False, reopen=None, film=False, reel=False, dx11=False,
           reduced_motion=False, service=None, landing=False, contact=False, visits=False, wreck=False, refit=False,
           design=False, rescue=False, warning=False, depot=False, rebuild=False, waterfront=False, ferry=False,
           islands=False, observatory=False, drill=False, second=False, forest=False):
    extraction = test == "Aquila.Windows.Extraction"
    require(not second or (drill and landing), "A second load requires a landing with the miner")
    require(not drill or landing, "Use the landing review to dispatch the miner")
    require(not forest or (landing and not drill), "The forester needs a landing without a miner")
    if landing:
        require(extraction and mode == "Menu", "Landing review requires the extraction test from Menu")
    reviews = (visits, design, rescue, warning, depot, rebuild, waterfront, ferry, islands, observatory)
    if any(reviews):
        require(not contact and sum(reviews) == 1, "Choose one contact review")
        contact = True
    if contact:
        require(extraction and mode == "Menu" and not landing, "Use the separate Menu extraction test for first contact")
    if refit:
        require(extraction and mode == "Menu" and not (landing or contact or wreck), "Choose a single cutter review")
    if wreck:
        require(extraction and mode == "Menu" and not landing and not contact, "Choose a single extraction review")
    check()
    check_package(game)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    run = ROOT / ".runtime/fighter-arena" / stamp
    require(run.resolve() == run, "Unexpected link in arena folder")
    run.mkdir(parents=True)
    if service is not None or test == "Aquila.Windows.Service":
        require(test == "Aquila.Windows.Service" and mode == "Menu" and service and
                service[0] in ("Delta", "Glacier") and service[1] in ("Fighter", "Turret", "Keep") and
                not (service[1] == "Keep" and film), "Service needs a carrier and a choice. Film a delivery only.")
    core = test == "Aquila.Windows.Core"
    workshop = test == "Aquila.Windows.Workshop"
    if workshop:
        require(mode == "Menu", "Start workshop review in Menu")
    if core:
        require(mode == "Menu", "Open the core from dispatch")
    survey = test == "Aquila.Windows.RobotSurvey"
    if survey:
        require(mode == "Menu", "Start the robot survey on the dispatch deck")
    console = test == "Aquila.Windows.Console"
    movie = test == "Aquila.Windows.MovieNight"
    room = test == "Aquila.Windows.MemoryRoom"
    treasure = test == "Aquila.Windows.TreasureRoom"
    atlas = test == "Aquila.Windows.StarAtlas"
    require(not reel or treasure, "The short reel requires the Treasure Room test")
    film = film or reel
    require(not film or workshop or core or service or survey or console or room or treasure or atlas or extraction, "Choose a supported film test")
    require(not history or not test, "Playtest history cannot be used for automation")
    require(not reopen or (movie and reopen.parent == run.parent and reopen.is_dir()), "Invalid reopen test")
    profile = run.parent / "local-history" if history else reopen or run
    require(profile.resolve() == profile and all((profile / k).resolve() == profile / k
            for k in ("NextDuel", "ShipHistory", "Campaign", "Cargo", "Shipyards")), "Unexpected link in isolated profile")
    args = [str(game), f"-AquilaMode={mode}", f"-AquilaDuelDir={profile / 'NextDuel'}",
            f"-AquilaSaveDir={profile / 'Campaign'}", f"-UserDir={run / 'User'}",
            f"-abslog={run / 'game.log'}", "-windowed", "-NoSplash", "-ForceRes", "-ResX=1600", "-ResY=900"]
    if dx11:
        require(treasure, "Alternate renderer is only used for the isolated Treasure Room checks")
        args += ["-d3d11"]
    if reduced_motion:
        args += ["-AquilaReducedMotion"]
    frames = run / "frames"
    result = run / "result.json"
    process_timeout = None
    if test:
        frames.mkdir()
        names = ESCORT_TESTS if test == "escorts" else (test,)
        if workshop:
            args.append("-AquilaHistoryTest")
            if film:
                args.append("-AquilaWorkshopFilm")
        if service:
            args += [f"-AquilaServiceSide={service[0]}", f"-AquilaServiceJob={service[1]}"]
            if film:
                args += ["-AquilaServiceFilm"]
        if core:
            args.append("-AquilaHistoryTest")
            if film:
                args.append("-AquilaCoreFilm")
        if survey and film:
            args.append("-AquilaRobotFilm")
        if movie or room or treasure or atlas or extraction or console:
            args += ["-AquilaHistoryTest"]
            if refit:
                args.append("-AquilaRefitReview")
                if film:
                    args.append("-AquilaRefitFilm")
            elif wreck:
                args.append("-AquilaWreckReview")
                if film:
                    args.append("-AquilaWreckFilm")
            elif contact:
                args.append("-AquilaContactReview")
                if visits:
                    args.append("-AquilaVisitReview")
                if design:
                    args.append("-AquilaDesignReview")
                if rescue:
                    args.append("-AquilaRescueReview")
                # Later visits earn each earlier milestone on the same isolated profile.
                stages = (warning, depot, rebuild, waterfront, ferry, islands, observatory)
                if any(stages):
                    flags = ("-AquilaWarningReview", "-AquilaDepotReview", "-AquilaRebuildReview",
                             "-AquilaWaterfrontReview", "-AquilaFerryReview", "-AquilaIslandsReview",
                             "-AquilaObservatoryReview")
                    args.extend(flags[:stages.index(True) + 1])
                if film:
                    args.append("-AquilaContactFilm")
            elif landing:
                args.append("-AquilaLandingReview")
                if drill:
                    args.append("-AquilaIronMine")
                if second:
                    args.append("-AquilaSecondRun")
                if forest:
                    args.append("-AquilaForest")
                if film:
                    args.append("-AquilaLandingFilm")
            elif film and console:
                args += ["-AquilaConsoleFilm"]
            elif film and extraction:
                args += ["-AquilaExtractionTour"]
            elif film:
                args += ["-AquilaAtlasTour" if atlas else "-AquilaTreasureFilm" if treasure else "-AquilaMemoryFilm"]
                if reel:
                    args += ["-AquilaRewardReel"]
            if reopen:
                args += ["-ReopenHistory"]
        # Render contact speech into Unreal's offline mixer at the game frame rate.
        audio = ["-DeterministicAudio", "-EnableSound"] if contact else ["-nosound"]
        if observatory:
            exit_timeout, progress_timeout, process_timeout = (2520, 1200, 2700) if film else (540, 300, 600)
        elif islands:
            exit_timeout, progress_timeout, process_timeout = (1920, 900, 2100) if film else (420, 240, 480)
        elif ferry:
            exit_timeout, progress_timeout, process_timeout = (1560, 720, 1740) if film else (360, 180, 420)
        elif film:
            extended = treasure or atlas or service or core or workshop
            exit_timeout = 1140 if extraction else 720 if extended else 240
            progress_timeout, process_timeout = 480, 1320 if extraction else 900
        else:
            exit_timeout, progress_timeout, process_timeout = 240, 120, 300
        args += ["-AgentMode", "-RenderOffscreen", *audio, "-UseFixedTimeStep", "-FPS=30",
                 f"-ExitTimeout={exit_timeout}", f"-NoProgressTimeout={progress_timeout}", f"-ResultFile={result}",
                 f"-AquilaArenaFrames={frames}", f"-ExecCmds=Automation RunTests {'+'.join(names)}; SoftQuit"]
    before = protected_state()
    write(run / "before.json", before)
    print(run, flush=True)
    try:
        code = subprocess.run(args, cwd=game.parent, timeout=process_timeout,
                              creationflags=subprocess.CREATE_NO_WINDOW).returncode
    finally:
        after = protected_state()
        write(run / "after.json", after)
        images = sorted(frames.glob("*.png"))
        if (run / "Channel.wav").is_file():
            register([run / "Channel.wav"], "temporary", "Salt Reach in-game stereo dialogue mix")
            from contact_film import record_mix
            record_mix(run)
        if images:
            register(images, "temporary", "Workshop and replacements" if workshop else "AI core and robot assembly" if core else
                     "Automatic deck robot tour" if survey else
                     "Cutter refit trials" if refit else "Lost ship recovery" if wreck else "Return visits at Salt Reach" if visits else
                     "The submerged observatory" if observatory else "The outer islands" if islands else
                     "The first ferry home" if ferry else
                     "A peaceful landing" if waterfront else
                     "Rebuilding Salt Reach" if rebuild else "Hidden raider depot" if depot else
                     "Ambush warning from a rescued crew" if warning else
                     "Partner distress call" if rescue else "Cutter plans at Salt Reach" if design else
                     "First contact over Salt Reach" if contact else
                     "Salt Reach second iron run" if second else "Salt Reach underground iron run" if drill else
                     "Salt Reach forest run" if forest else
                     "Salt Reach landing review" if landing else
                     "Carrier service and parts" if service else "PvE extraction Windows checks" if extraction else
                     "Star Atlas Windows checks" if atlas else
                     "Treasure Room Windows checks" if treasure else
                     "Ship History Windows checks" if movie or room or console else "Carrier camera Windows checks" if test == "Aquila.Windows.CarrierCameras"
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
            (movie or service or not any((run / "NextDuel").glob("*"))) and not any((profile / "Campaign").glob("*")), "Unexpected save activity")
    if workshop:
        require(len(images) >= (700 if film else 10) and
                all(p.name == f"Mill{i:04d}.png" for i, p in enumerate(images)) and
                f"Workshop verified | {len(images)} frames" in log, "Incomplete workshop review")
    if core:
        from core_film import verify_core
        verify_core(images, log, film)
        require(len(list((profile / "Cargo").glob("*.aqc"))) == 2, "Missing core cargo snapshots")
    if survey:
        from robot_film import check_views
        check_views(images, log, film)
    if service:
        side, job = service
        from service_film import verify_service
        verify_service(run, log, images, side, job, film)
    if console:
        require(len(images) >= (300 if film else 10) and
                all(p.name == f"Desk{i:04d}.png" for i, p in enumerate(images)) and
                f"Console verified | {len(images)} frames" in log, "Incomplete simulator console review")
    if refit:
        from refit_film import verify_refit
        verify_refit(images, log, film)
    elif wreck:
        from wreck_film import verify_wreck
        verify_wreck(images, log, film)
    elif visits:
        from visit_film import verify_visits
        verify_visits(images, log, film)
    elif observatory:
        from contact_film import verify_observatory
        verify_observatory(images, log, film)
    elif islands:
        from contact_film import verify_islands
        verify_islands(images, log, film)
    elif ferry:
        from contact_film import verify_ferry
        verify_ferry(images, log, film)
    elif waterfront:
        from contact_film import verify_waterfront
        verify_waterfront(images, log, film)
    elif rebuild:
        from contact_film import verify_rebuild
        verify_rebuild(images, log, film)
    elif depot:
        from contact_film import verify_depot
        verify_depot(images, log, film)
    elif warning:
        from contact_film import verify_warning
        verify_warning(images, log, film)
    elif rescue:
        from contact_film import verify_rescue
        verify_rescue(images, log, film)
    elif contact:
        from contact_film import verify_contact
        verify_contact(images, log, film)
    elif landing:
        from landing_film import verify_landing
        stops = verify_landing(images, log, film)
        require(("commit" in stops) == second and ("miner" in stops) == drill and ("forester" in stops) == forest,
                "Recorded landing does not match the requested surface orders")
    elif extraction and film:
        if "Chart flight |" in log:
            flight = [p for p in images if p.stem.startswith("Flight")]
            require(len(flight) == 360 and "Chart flight | 360 frames" in log and
                    all(p.name == f"Flight{i:04d}.png" for i, p in enumerate(flight)), "Incomplete free flight")
            images = [p for p in images if not p.stem.startswith("Flight")]
        stops = ("menu", "universe", "filters", "galaxy", "planet", "base", "loadout", "combat", "salvage",
                 "repairs", "extract", "return", "corvette", "treasure", "reveal")
        require(len(images) > 900 and f"Extraction filmed | {len(images)} frames |" in log and
                all(p.name == f"Loop{i:04d}.png" for i, p in enumerate(images)) and
                all(f"Extraction stop | {key} |" in log for key in stops) and
                "Extraction launch | Xanen | Alneth 000108 | planet Iovos 2 |" in log and
                "Extraction home |" in log and "Extraction award |" in log, "Incomplete extraction playthrough")
    elif extraction:
        expected = {"menu", "frontier", "port", "combat", "service", "second", "jump", "return", "freight", "loss"}
        if "Chart scan |" in log:
            require("Chart scan | verified filters, cycling, chart rays, return and no matches" in log,
                    "Incomplete route search")
            expected.update(("finder", "systems", "survey", "destination", "empty"))
        if "Modules | installed, restored and removed local recycler, crates intact" in log:
            expected.update(("modules", "recycler"))
        if "Inlay | dispatch gate verified" in log:
            require("Inlay | dispatch objects, bridge, recycler face, outside edge, hover exit, no mutation" in log,
                    "Incomplete engraving checks")
            expected.add("gate")
        if "Station | eye level and arrival" in log:
            expected.add("pier")
            if "nine cameras" in log:
                expected.add("gantry")
        require("Extraction | verified two ports" in log and {p.stem for p in images} == expected,
                "Incomplete extraction route")
        if "Atlas | chart geometry ready" in log:
            # Text and translucent spirals can appear before the instanced stars.
            # With every threshold at 90 the center contains no bright results.
            from PIL import Image
            with Image.open(frames / "empty.png") as image:
                require(image.size == (1600, 900), "Unexpected survey dimensions")
                pixels = image.convert("RGB").load()
                stars = 0
                for y in range(150, 420):
                    for x in range(390, 1150):
                        r, _, b = pixels[x, y]
                        if b > 120 and r > 35 and b > 1.13 * r:
                            stars += 1
                require(stars > 20, "Missing chart stars on cold start")
        require(len(list((profile / "Shipyards").glob("*.aqy"))) == 2 and
                len(list((profile / "Cargo").glob("*.aqc"))) == 1, "Check expedition saves and cargo credits")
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
    parser.add_argument("--reduced-motion", action="store_true", help="Disable the inspection ring sweep for this launch")
    parser.add_argument("--reel", action="store_true", help="Record the four Treasure Room openings")
    parser.add_argument("--film", action="store_true", help="Film an isolated review, including service deliveries")
    parser.add_argument("--landing", action="store_true", help="Review the Salt Reach landing in the Menu extraction test")
    parser.add_argument("--drill", action="store_true", help="Send and follow the mine robot during --landing")
    parser.add_argument("--second", action="store_true", help="Risk a second load during --landing --drill")
    parser.add_argument("--forest", action="store_true", help="Send and follow the logging robot during --landing")
    parser.add_argument("--contact", action="store_true", help="Review the mine offer in the Menu extraction test")
    parser.add_argument("--visits", action="store_true", help="Share, deploy guards and rebuild trust over four trips")
    parser.add_argument("--design", action="store_true", help="Return to Salt Reach, trade for cutter plans and fit the design")
    parser.add_argument("--rescue", action="store_true", help="Answer a trading partner and bring two survivors home")
    parser.add_argument("--warning", action="store_true", help="Hear the rescued crew and steer clear of the minefield")
    parser.add_argument("--depot", action="store_true", help="Trace the raiders after the ambush and bring the cache home")
    parser.add_argument("--rebuild", action="store_true", help="Return the recovered supplies and revisit Salt Reach")
    parser.add_argument("--waterfront", action="store_true", help="Visit the restored waterfront in peace and resume orbit")
    parser.add_argument("--ferry", action="store_true", help="Reopen the ferry route and welcome the families home")
    parser.add_argument("--islands", action="store_true", help="Ride the ferry to the outer islands and back")
    parser.add_argument("--observatory", action="store_true", help="Sound both island bells and visit the submerged observatory")
    parser.add_argument("--wreck", action="store_true", help="Return with a replacement cutter to recover a lost crate")
    parser.add_argument("--refit", action="store_true", help="Compare regional cutter refits and launch the local design")
    parser.add_argument("--service", nargs=2, metavar=("CARRIER", "CHOICE"),
                        help="Delta or Glacier, then Fighter, Turret or Keep")
    parser.add_argument("--mode", choices=("Menu", "FighterArena", "Simulator"), default="FighterArena")
    parser.add_argument("--test", choices=("Aquila.Combat.FighterArena", "Aquila.Windows.FighterArena",
                                          "Aquila.Windows.CarrierCameras", "Aquila.Combat.BattleRecord",
                                          "Aquila.Combat.ArchiveScale", "Aquila.Windows.MemoryRoom",
                                          "Aquila.Combat.Cargo", "Aquila.Windows.TreasureRoom",
                                          "Aquila.Combat.OrbitBattle", "Aquila.Windows.StarAtlas",
                                          "Aquila.Combat.OrbitWaves", "Aquila.Combat.Shipyard",
                                          "Aquila.Windows.Extraction", "Aquila.Windows.MovieNight", "Aquila.Windows.Console", "Aquila.Windows.Service", "Aquila.Windows.RobotSurvey",
                                          "Aquila.Windows.Core", "Aquila.Combat.ShipMind", "Aquila.Windows.Workshop",
                                          "Aquila.Combat.Fabrication", "escorts"))
    options = parser.parse_args()
    if options.test == "Aquila.Windows.CarrierCameras" and options.mode == "FighterArena":
        parser.error("Carrier cameras require --mode Simulator or --mode Menu")
    if options.test in ("Aquila.Windows.Console", "Aquila.Windows.MovieNight", "Aquila.Windows.MemoryRoom",
                        "Aquila.Windows.StarAtlas", "Aquila.Combat.OrbitBattle",
                        "Aquila.Windows.Extraction", "Aquila.Combat.OrbitWaves", "Aquila.Combat.Shipyard",
                        "Aquila.Windows.TreasureRoom", "Aquila.Combat.Cargo", "Aquila.Windows.Workshop",
                        "Aquila.Combat.Fabrication") and options.mode != "Menu":
        parser.error("The archive and cargo tests start in Menu")
    launch(options.game.resolve(), options.mode, options.test, history=options.history, film=options.film,
           reel=options.reel, reduced_motion=options.reduced_motion, service=options.service, landing=options.landing,
           contact=options.contact, visits=options.visits, wreck=options.wreck, refit=options.refit,
           design=options.design, rescue=options.rescue, warning=options.warning, depot=options.depot,
           rebuild=options.rebuild, waterfront=options.waterfront, ferry=options.ferry, islands=options.islands,
           observatory=options.observatory, drill=options.drill, second=options.second, forest=options.forest)
