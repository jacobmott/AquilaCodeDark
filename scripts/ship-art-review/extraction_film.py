"""Encode one verified Aquila.Windows.Extraction film run. Never launches a game."""
import argparse
import json
import re
import subprocess

from aquila_engine import ROOT, validate_result
from recordings import local, register

CHAPTERS = (
    ("menu", "PvE Extraction"), ("filters", "Speed and blast radius"), ("galaxy", "Danger one"),
    ("planet", "Choose a planet"), ("base", "Found a base and fit a cutter"), ("combat", "Wave one"),
    ("salvage", "Gather the wrecks"), ("repairs", "Service the ship"), ("extract", "Jump home"),
    ("return", "Unload the hold"), ("corvette", "Build the corvette"), ("treasure", "Treasure Room"),
    ("reveal", "Open the crate"),
)

TIMBER = (("arrival", "Heavy dropship"), ("ramps", "Three harvesters"),
          ("cut", "Felling trees"), ("load", "Loading the racks"),
          ("decision", "Call for pickup"), ("lift", "Liftoff under guard"),
          ("home", "Six logs sealed"), ("treasure", "Treasure Room"), ("reveal", "Open the haul"))


FLEET = (("fleet", "Two ships at one forest"), ("guards", "Split the guards"),
         ("ramps", "Four harvesters"), ("trail", "Separate trails"),
         ("cut", "Blue cuts near the shore"), ("gold", "Gold loads timber"),
         ("returning", "Back to both ships"), ("load", "Stow the logs"),
         ("decision", "Both holds ready"), ("lift", "Call Blue back"),
         ("orbit", "Gold keeps cutting"), ("road", "Defend the road"),
         ("second", "A second load"), ("lastCall", "Eight logs on Gold"),
         ("secondLift", "Call Gold back"), ("home", "Twelve logs sealed"),
         ("treasure", "Treasure Room"), ("reveal", "Open the haul"))


def fleet_stops(images, log):
    count = len(images)
    raw = re.findall(r"Extraction stop \| (\w+) \| (\d+)", log)
    stops = {key: int(frame) for key, frame in raw}
    frames = list(stops.values())
    if (not count or any(p.is_symlink() or p.name != f"Loop{i:04d}.png" for i, p in enumerate(images))
            or [k for k, _ in raw] != [k for k, _ in FLEET] or frames[0] != 0
            or frames != sorted(set(frames)) or frames[-1] >= count
            or not all(event in log for event in (
                "-AquilaFleet", "Result={Success} Name={Extraction}",
                "Forest fleet | Blue 4 in orbit | Gold active", "Forest fleet | Blue 4 Gold 8 | 12 logs",
                "Forest fleet | 12 sealed | 0 iron | port reload"))
            or not re.search(rf"Timber opened \| {count} frames \| \d+ crates \| 12 \w+ \|", log)):
        raise ValueError("Check both crews, independent recalls, recovery and sealed delivery")
    return stops


MODULES = (("modules", "Recovered modules"), ("recycler", "Install the recycler"),
           ("ready", "One minute later"), ("collect", "Collect supplies"))


STATION = (("flyport", "Free flight"), ("relay", "Freight dock")) + MODULES + (("corvette", "Shipyard"),)


def station_chapters(stops):
    tour = STATION
    if "yard" in stops:
        tour = tour[:-1] + (("yard", "Meet Pax"),)
        if "cutter" in stops:
            tour += (("cutter", "Cutter orbit"), ("escort", "Corvette orbit"), ("frigate", "Frigate orbit"),
                     ("flagship", "Research battleship"), ("flyby", "Across the beam"))
        elif "flyby" in stops:
            tour += (("escort", "Corvette"), ("frigate", "Frigate"),
                     ("flagship", "Research battleship"), ("flyby", "Fly past the battleship"))
        tour += (("machine", "Harvester orbit" if "cutter" in stops else "Harvester quote"), ("weld", "Build the harvester"),
                 ("keel", "Build the corvette"), ("corvette", "Take delivery"))
    if "pier" in stops:
        tour = tour[:1] + (("pier", "Service pier"),) + tour[1:]
    if "gantry" in stops:
        tour += (("gantry", "Inspect the ship"),)
    if "rackplan" in stops:
        tour += (("kestrel", "Armor and logger escort"), ("timberrun", "Armor under fire"),
                 ("rackplan", "Rack and logger escort"), ("rackrun", "Exposed hull"),
                 ("rampplan", "Rack and ramp guard"), ("ramprun", "Exposed logger"))
    elif "kestrel" in stops:
        tour += (("kestrel", "Fit Kestrel and post the guard"), ("timberrun", "Watch the timber run"))
    return tour


def chapters(stops):
    if any(k in stops for k in ("flyport", "relay", "fitting", "pier", "gantry")):
        # One return frame precedes free flight. Use one chapter for both.
        return (CHAPTERS[:5] + (("fitting", "Fit the cutter"),) + CHAPTERS[5:9]
                + station_chapters(stops) + CHAPTERS[-2:])
    if not any(key in stops for key, _ in MODULES):
        return CHAPTERS
    index = next(i for i, (key, _) in enumerate(CHAPTERS) if key == "corvette")
    return CHAPTERS[:index] + MODULES + CHAPTERS[index:]


def read_stops(log, count):
    entries = re.findall(r"Extraction stop \| (\w+) \| (\d+)", log)
    stops = {name: int(frame) for name, frame in entries}
    labels = chapters(stops)
    if len(entries) != len(stops) or stops.get("menu") != 0 or any(k not in stops for k, _ in labels):
        raise ValueError("Missing or duplicate extraction chapters")
    if "flyport" in stops and not (stops["extract"] < stops.get("return", -1) <= stops["flyport"]
            and stops.get("gantry", stops["corvette"]) < stops.get("dockend", -1) < stops["treasure"]):
        raise ValueError("Check station boundaries")
    bounds = [stops[k] for k, _ in labels] + [count]
    if any(a >= b for a, b in zip(bounds, bounds[1:])):
        raise ValueError("Check extraction chapter order")
    if f"Extraction filmed | {count} frames |" not in log or count <= 900:
        raise ValueError("Extraction run did not finish")
    return stops


PRACTICE = (("start", "Two ships"), ("signal", "Watch the gate"), ("buffer", "Early Gold order"),
            ("guard", "Drone defense"), ("original", "Original timing"), ("early", "Call one second earlier"))


def practice_stops(files, log):
    starts = [int(i) for i in re.findall(r"Practice shot \| (\d+) \|", log)]
    if (len(starts) != len(PRACTICE) or starts[0] != 0 or starts != sorted(set(starts)) or starts[-1] >= len(files)
            or f"Forest practice filmed | {len(files)} frames | {len(PRACTICE)} setups" not in log
            or any(p.name != f"Dials{i:04d}.png" or p.is_symlink() for i, p in enumerate(files))):
        raise ValueError("Incomplete forest practice capture")
    return {key: frame for (key, _), frame in zip(PRACTICE, starts)}


def encode(stamp):
    if not re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp):
        raise ValueError("Pass the isolated run timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    frames = local(ROOT, folder / "frames")
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    if "Result={Success} Name={ForestPractice} Path={Aquila.Windows.ForestPractice}" in log:
        files = sorted(frames.glob("*.png"))
        render(folder, "Dials", len(files), practice_stops(files, log), PRACTICE)
        return
    if "Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" not in log:
        raise ValueError("Expected a passed extraction run")
    files = sorted(frames.glob("*.png"))
    if "Chart flight |" in log:
        flyby = [p for p in files if p.name.startswith("Flight")]
        if (len(flyby) != 360 or "Chart flight | 360 frames" not in log
                or any(p.name != f"Flight{i:04d}.png" or p.is_symlink() for i, p in enumerate(flyby))):
            raise ValueError("Incomplete flight frames")
        files = files[len(flyby):]
        render(folder, "Flight", 360, {"galaxies": 0, "stars": 180},
               (("galaxies", "Galaxies"), ("stars", "Star systems")))
    if any(p.name != f"Loop{i:04d}.png" or p.is_symlink() for i, p in enumerate(files)):
        raise ValueError("Incomplete frame sequence")
    count = len(files)
    if "-AquilaFleet" in log:
        render(folder, "Loop", count, fleet_stops(files, log), FLEET)
        return
    if "Crew recovered |" in log:
        raw = re.findall(r"Extraction stop \| (\w+) \| (\d+)", log)
        stops = {k: int(v) for k, v in raw}
        frames = list(stops.values())
        if (len(raw) != len(TIMBER) or list(stops) != [k for k, _ in TIMBER] or frames[0] != 0
                or frames != sorted(set(frames)) or frames[-1] >= count
                or f"Timber opened | {count} frames" not in log
                or "Crew recovered | 3 harvesters | 6 logs" not in log):
            raise ValueError("Check crew, seal and reveal")
        render(folder, "Loop", count, stops, TIMBER)
        return
    stops = read_stops(log, count)
    render(folder, "Loop", count, stops, chapters(stops))
    if "flyport" in stops:
        first, end = stops["flyport"], stops["dockend"]
        tour = station_chapters(stops)
        cues = {key: stops[key] - first for key, _ in tour}
        render(folder, "Loop", end - first, cues, tour, first=first, excerpt=True)
    elif "modules" in stops:
        first = max(stops["return"], stops["modules"] - 40)
        end = min(stops["corvette"], stops["collect"] + 76)
        cues = {"dock": 0, **{key: stops[key] - first for key, _ in MODULES}}
        render(folder, "Loop", end - first, cues, (("dock", "Return to port"),) + MODULES,
               first=first, excerpt=True)


def render(folder, prefix, count, stops, labels, *, first=0, excerpt=False, frame_store=None, with_frames=False):
    if with_frames and frame_store is None:
        raise ValueError("Saving alongside the frames needs a verified frame store")
    source = folder / "frames"
    if frame_store is not None:
        spec = json.loads((folder / "frame-store.json").read_bytes())
        if (not frame_store.is_absolute() or frame_store.resolve() != frame_store
                or spec != {"root": frame_store.as_posix(), "folder": folder.name}):
            raise ValueError("Frame store must match this walkthrough")
        source = local(frame_store, frame_store / folder.name / "frames")
        if not source.is_dir():
            raise ValueError("Missing walkthrough frames")
    observatory = prefix == "Call" and "dive" in stops
    islands = prefix == "Call" and "islands" in stops
    ferry = prefix == "Call" and "reunion" in stops
    if excerpt and "yard" in stops and "flyport" not in stops:
        name, tag, title_text = "Shipyard", "shipyard", "Meet Pax at the shipyard"
    elif excerpt and "robots" in stops:
        name, tag, title_text = "Robots", "robots", "Service pier"
    elif excerpt and "flyport" in stops:
        name, tag, title_text = "Station", "station", "Home port"
    elif excerpt:
        name, tag, title_text = "Modules", "modules", "Base modules"
    elif prefix == "Mill":
        name, tag, title_text = "Workshop", "workshop", "Fighter workshop"
    elif prefix == "Refit":
        name, tag, title_text = "Refit", "refit", "Regional cutter trials"
    elif prefix == "Wreck":
        name, tag, title_text = "Wreck", "wreck", "Lost ship recovery"
    elif prefix == "Visit":
        name, tag, title_text = "Visits", "visits", "Return to Salt Reach"
    elif observatory:
        name, tag, title_text = "Contact", "contact", "The submerged observatory"
    elif islands:
        name, tag, title_text = "Contact", "contact", "The outer islands"
    elif ferry:
        name, tag, title_text = "Contact", "contact", "The first ferry home"
    elif prefix == "Call" and "waterfront" in stops:
        name, tag, title_text = "Contact", "contact", "A peaceful landing"
    elif prefix == "Call" and "restored" in stops:
        name, tag, title_text = "Contact", "contact", "Rebuilding Salt Reach"
    elif prefix == "Call" and "depot" in stops:
        name, tag, title_text = "Contact", "contact", "The hidden raider depot"
    elif prefix == "Call" and "mines" in stops:
        name, tag, title_text = "Contact", "contact", "The crew calls back"
    elif prefix == "Call":
        name, tag, title_text = "Contact", "contact", "Mayday over Salt Reach" if "tether" in stops else "First contact"
    elif prefix == "Land" and "forester" in stops:
        name, tag, title_text = "Landing", "landing", "Timber from the Salt Reach forest"
    elif prefix == "Land" and "commit" in stops:
        name, tag, title_text = "Landing", "landing", "Second iron run at Salt Reach"
    elif prefix == "Land":
        name, tag, title_text = "Landing", "landing", "Iron mine at Salt Reach" if "miner" in stops else "Salt Reach"
    elif prefix == "Core":
        name, tag, title_text = "Core", "core", "Living ship"
    elif prefix == "Chair":
        name, tag, title_text = "Captain", "captain", "Captain at dispatch"
    elif prefix == "Drive":
        name, tag, title_text = "Survey", "survey", "Robot survey"
    elif prefix == "Bay":
        name, tag, title_text = "Service", "service", "Carrier service"
    elif prefix == "Dials":
        name, tag, title_text = "Practice", "practice", "Forest practice"
    elif prefix == "Loop" and "fleet" in stops:
        name, tag, title_text = "Fleet", "fleet", "Two dropships at one forest"
    elif prefix == "Loop" and "choice" in stops:
        name, tag, title_text = ("Breach", "breach", "Staying for more iron") if "wreck" in stops else (
            "Mine", "mine", "Holding the mine")
    elif prefix == "Loop" and "decision" in stops:
        name, tag, title_text = "Timber", "timber", "Opening the timber haul"
    elif prefix == "Loop":
        name, tag, title_text = "Extraction", "clip", "PvE Extraction"
    else:
        name, tag, title_text = "Flight", "flight", "Star flight"
    movie = (source.parent if with_frames else folder) / f"Aquila-{name}.mp4"
    movie_path = str(movie) if with_frames else movie.name
    metadata = folder / ("chapters.txt" if tag == "clip" else f"{tag}-chapters.txt")
    bounds = [stops[k] for k, _ in labels] + [count]
    with metadata.open("x", encoding="utf8") as out:
        print(";FFMETADATA1", file=out)
        for i, (_, title) in enumerate(labels):
            print("[CHAPTER]", "TIMEBASE=1/30", f"START={bounds[i]}", f"END={bounds[i+1]}",
                  f"title={title}", sep="\n", file=out)
    timeout = 1200 if observatory else 900 if islands or ferry else 600
    options = dict(cwd=folder, creationflags=subprocess.CREATE_NO_WINDOW, timeout=timeout)
    sound_input, sound_output = [], ["-an"]
    if prefix == "Call" and "reply" in stops:
        sound_input = ["-i", "Channel.wav"]
        delay = round(stops["contact"] * 1000/30)
        sound_output = ["-map", "2:a:0", "-af", f"adelay={delay}:all=1,apad,atrim=duration={count/30:.6f}",
                        "-c:a", "aac", "-b:a", "192k"]
    subprocess.run([
        "ffmpeg", "-v", "error", "-xerror", "-nostdin", "-n", "-framerate", "30", "-start_number", str(first),
        "-i", str(source / f"{prefix}%04d.png"), "-f", "ffmetadata", "-i", metadata.name, *sound_input,
        "-map", "0:v", "-map_chapters", "1", "-frames:v", str(count), *sound_output,
        "-vf", "scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p",
        "-c:v", "libx264", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
        "-crf", "15", "-preset", "fast", "-threads", "10", "-g", "30", "-movflags", "+faststart",
        "-metadata", f"title=Aquila | {title_text}", movie_path,
    ], check=True, **options)
    register([movie], "temporary", f"Aquila {title_text}. Polish review from a fresh isolated profile.",
             root=frame_store if with_frames else ROOT)
    probe = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-select_streams", "v:0", "-count_frames", "-show_entries",
        "stream=width,height,codec_name,avg_frame_rate,duration,nb_read_frames,pix_fmt:chapter=start_time",
        "-of", "json", movie_path,
    ], **options))
    stream = probe["streams"][0]
    if (int(stream["nb_read_frames"]) != count or (stream["width"], stream["height"]) != (1600, 900)
            or abs(float(stream["duration"]) - count/30) > .001 or stream["avg_frame_rate"] != "30/1"
            or len(probe["chapters"]) != len(labels)
            or any(abs(float(c["start_time"]) - b/30) > .001 for c, b in zip(probe["chapters"], bounds))):
        raise ValueError("Check encoded frames, duration and chapters")
    with (folder / f"{tag}.json").open("x", encoding="utf8") as out:
        json.dump(dict(**stream, bytes=movie.stat().st_size, stops=stops), out, indent=2)
    print(movie, stream, stops)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp", help="Timestamp printed by the guarded film run")
    encode(parser.parse_args().stamp)
