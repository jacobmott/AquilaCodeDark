"""Caption and encode an isolated crew trial. Never launches Aquila."""
import argparse
from bisect import bisect_right
from itertools import groupby
import json
import os
from pathlib import Path
import re
import struct
import subprocess
from tempfile import NamedTemporaryFile

from aquila_engine import ROOT, validate_result
from recordings import local, register


FPS = 30
TITLES = {
    "twins": "Pine landing",
    "twinGate": "Ramps down",
    "twoTrees": "Two trees at once",
    "twoCranes": "Loading side by side",
    "fourLogs": "Four logs aboard",
    "heavy": "{wood}   /   Heavy transport",
    "stronghold": "Enemy stronghold",
    "threeGates": "Three ramps open",
    "lanes": "Into the forest",
    "threeTrees": "Three trees at once",
    "defend": "Hold the road",
    "haul": "Back to the ship",
    "threeCranes": "Three cranes loading",
    "choice": "Leave or stay?",
    "leave": "Lift with six logs",
    "stay": "Same landing   /   Stay",
    "again": "Another load   /   Recall?",
    "secondExit": "Lift with twelve logs",
    "reinforce": "Enemy reinforcements",
    "nextCut": "Cut another load",
    "lastStand": "Stay for a third load",
    "breach": "Dropship under fire",
    "lost": "Ship and cargo lost",
}
MARKS = ("twins", "twoCranes", "heavy", "threeTrees", "choice", "leave", "stay", "secondExit", "lastStand", "breach", "lost")


def timeline(log):
    filmed = re.findall(r"Crew filmed \| (\d+) frames \| two dropships \| forked landing \| no payout", log)
    split = re.findall(r"Crew split \| danger ([1-5]) \| (\w+) \| tick (\d+) \| lost (\d+) \| (\d+) shots", log)
    if "Result={Success} Name={Extraction}" not in log or len(filmed) != 1 or len(split) != 1:
        raise ValueError("Expected one successful crew trial")
    count = int(filmed[0])
    danger, wood, decision, death, shots = split[0]
    if wood not in ("Pine", "Cedar", "Redwood", "Silverwood", "Starwood"):
        raise ValueError("Unrecognized landing site")
    # Native playback records each cut and every tenth frame.
    stops, ticks, required = {}, {}, set(range(0, count, 10))
    end = 0
    for label, first, start, until in re.findall(r"Crew shot \| (\w+) \| (\d+) \| (\d+) \| (\d+)", log):
        first, start, until = int(first), int(start), int(until)
        if label not in TITLES or label in stops or first != end or until <= start:
            raise ValueError(f"Check crew shot {label} at frame {first}")
        stops[label], ticks[label] = first, start
        end = first + until - start
        required.update((first, end - 1))
    if end != count or len(stops) != int(shots) or tuple(k for k in stops if k in MARKS) != MARKS:
        raise ValueError("Incomplete crew timeline")
    if ticks["leave"] != int(decision) + 1 or ticks["stay"] != ticks["leave"] or ticks["lost"] != int(death):
        raise ValueError("Check the fork and destruction clocks")

    # Frame numbers always advance. Simulation ticks restart on the new landing
    # and on the second branch, and close-ups can replay an earlier moment.
    labels, starts = list(stops), list(stops.values())
    rows = []
    pattern = r"Crew state \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+)"
    for sample in re.findall(pattern, log):
        frame, tick, machines, wave, guards, hp, logs = map(int, sample)
        label = labels[bisect_right(starts, frame) - 1]
        if (frame >= count or (rows and frame <= rows[-1][0])
                or tick != ticks[label] + frame - stops[label]
                or machines != (2 if frame < stops["heavy"] else 3) or hp > 300):
            raise ValueError(f"Check crew state at frame {frame}")
        required.discard(frame)
        band = 1 if machines == 2 else danger
        hull = max(1, (hp + 1) // 3) if hp else 0
        title = TITLES[label].format(wood=wood)
        detail = f"{machines} harvesters   ·   Danger {band}   ·   Wave {wave}"
        status = f"{guards} guard{'s' if guards != 1 else ''}   ·   Hull {hull}%   ·   {logs} logs aboard"
        accent = ("FA856B" if label in ("breach", "lost") else "77DBC0" if label in ("leave", "secondExit")
                  else "FCBF73" if label in ("choice", "stay") else "9DDEFF")
        rows.append((frame, title, detail, status, accent))
    if required:
        raise ValueError("Missing crew state samples")
    return count, stops, rows


def verify_frames(folder, count):
    files = sorted(local(ROOT, folder / "frames").glob("*.png"))
    if len(files) != count:
        raise ValueError(f"Expected {count} crew frames, found {len(files)}")
    header = b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" + struct.pack(">II", 1600, 900)
    for i, path in enumerate(files):
        if path.name != f"Crew{i:04d}.png" or path.is_symlink() or not path.is_file():
            raise ValueError(f"Missing or linked crew frame at {i}")
        with path.open("rb") as source:
            if source.read(len(header)) != header:
                raise ValueError(f"Expected a 1600 by 900 PNG at {path}")


def captions(rows, count):
    def font(filename):
        path = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts" / filename
        if not path.is_file():
            raise FileNotFoundError(path)
        return path.as_posix().replace(":", r"\:")

    def spans(column):
        # Hold the latest observation only until the next change on that line.
        changes = [(next(group)[0], value) for value, group in groupby(rows, key=lambda row: row[column])]
        for (first, value), (end, _) in zip(changes, changes[1:] + [(count, None)]):
            yield value, f"enable='between(n,{first},{end - 1})'"

    bold, regular = font("segoeuib.ttf"), font("segoeui.ttf")
    filters = ["format=rgb24", "drawbox=x=30:y=742:w=414:h=130:c=0x09192A@0.91:t=fill"]
    for color, active in spans(4):
        filters.append(f"drawbox=x=30:y=742:w=4:h=130:c=0x{color}:t=fill:{active}")
    for col, face, size, color, y in ((1, bold, 24, "F7FBFF", 779),
                                      (2, regular, 20, "C4D9E9", 815),
                                      (3, regular, 20, "F7FBFF", 850)):
        for text, active in spans(col):
            filters.append(f"drawtext=fontfile='{face}':text='{text}':expansion=none:fontsize={size}:"
                           f"fontcolor=0x{color}:x=52:y={y}:y_align=baseline:{active}")
    filters.extend(["scale=in_range=pc:out_range=tv:out_color_matrix=bt709", "format=yuv420p"])
    return ",".join(filters)


def encode(stamp):
    if not re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp):
        raise ValueError("Pass the isolated run timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    movie = local(ROOT, folder / "Aquila-Crew.mp4")
    receipt = local(ROOT, folder / "crew.json")
    for path in (movie, receipt):
        if path.exists():
            raise FileExistsError(path)
    validate_result(local(ROOT, folder / "result.json"), 0)
    log = local(ROOT, folder / "game.log").read_text("utf8", errors="replace")
    count, stops, rows = timeline(log)
    verify_frames(folder, count)
    titles = {row[0]: row[1].replace("   /   ", " / ") for row in rows}
    cuts = [stops[label] for label in MARKS] + [count]
    lines = [";FFMETADATA1"]
    for start, end in zip(cuts, cuts[1:]):
        lines.extend(["[CHAPTER]", f"TIMEBASE=1/{FPS}", f"START={start}",
                      f"END={end}", f"title={titles[start]}"])
    options = dict(cwd=folder, creationflags=subprocess.CREATE_NO_WINDOW, timeout=1200)
    # A busy battle can exceed the Windows command-line length limit.
    with NamedTemporaryFile("w", dir=folder, suffix=".ffgraph", encoding="utf8", delete_on_close=False) as graph:
        graph.write(captions(rows, count))
        graph.close()
        subprocess.run([
            "ffmpeg", "-v", "error", "-xerror", "-nostdin", "-n", "-framerate", str(FPS),
            "-start_number", "0", "-i", "frames/Crew%04d.png", "-f", "ffmetadata", "-i", "pipe:0",
            "-map", "0:v:0", "-map_chapters", "1", "-frames:v", str(count), "-an",
            "-/filter:v", Path(graph.name).name, "-force_key_frames", ",".join(f"{n/FPS:.6f}" for n in cuts[:-1]),
            "-c:v", "libx264", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
            "-crf", "15", "-preset", "fast", "-threads", "10", "-g", str(FPS), "-movflags", "+faststart",
            "-metadata", "title=Aquila | Harvest crews", movie.name,
        ], input=("\n".join(lines) + "\n").encode("utf8"), check=True, **options)
    register([movie], "temporary", "Aquila crew trial from an isolated Windows run.")
    probe = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-count_frames", "-show_entries",
        "stream=codec_type,width,height,codec_name,avg_frame_rate,duration,nb_read_frames,pix_fmt:"
        "chapter=start_time,end_time:chapter_tags=title", "-of", "json", movie.name,
    ], **options))
    videos = [s for s in probe["streams"] if s["codec_type"] == "video"]
    if len(videos) != 1 or any(s["codec_type"] == "audio" for s in probe["streams"]):
        raise ValueError("Expected one silent video")
    stream = videos[0]
    if (stream["codec_name"] != "h264" or stream["pix_fmt"] != "yuv420p"
            or (stream["width"], stream["height"]) != (1600, 900)
            or int(stream["nb_read_frames"]) != count or stream["avg_frame_rate"] != f"{FPS}/1"
            or abs(float(stream["duration"]) - count / FPS) > .001):
        raise ValueError("Check crew film codec, frames and duration")
    if len(probe["chapters"]) != len(MARKS):
        raise ValueError("Missing crew chapters")
    for chapter, start, end in zip(probe["chapters"], cuts, cuts[1:]):
        if (abs(float(chapter["start_time"]) - start / FPS) > .001
                or abs(float(chapter["end_time"]) - end / FPS) > .001
                or chapter["tags"]["title"] != titles[start]):
            raise ValueError(f"Check crew chapter at frame {start}")
    with receipt.open("x", encoding="utf8") as out:
        json.dump(dict(**stream, bytes=movie.stat().st_size, stops=stops, chapters=probe["chapters"]), out, indent=2)
    print(movie, stream, stops)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp", help="Timestamp printed by the guarded crew run")
    encode(parser.parse_args().stamp)
