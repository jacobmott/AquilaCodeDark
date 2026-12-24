"""Caption and encode a guarded five-forest recording. Never launches Aquila."""
import argparse
import json
import os
from pathlib import Path
import re
import struct
import subprocess

from aquila_engine import ROOT, validate_result
from recordings import local, register


FPS = 30
PER_SITE = 600
WOODS = ("Pine", "Cedar", "Redwood", "Silverwood", "Starwood")
ACCENTS = ("77DBC0", "FCBF73", "FA856B", "9DDEFF", "C5A5FF")
COUNT = PER_SITE * len(WOODS)
SURVEY = ROOT / "Docs/Testing/native-forest-scale.json"


def survey_rows(log):
    # The sixth survey stop returns to Pine and is not part of this film.
    rows = json.loads(SURVEY.read_bytes())["forestSurvey"][:len(WOODS)]
    if [(r["danger"], r["wood"]) for r in rows] != list(enumerate(WOODS, 1)):
        raise ValueError("Check the forest survey order")
    sites = re.findall(r"Forest world \| danger (\d) \| system (\d+) \| planet (\d+) \| (\w+)", log)
    terrain = re.findall(r"Forest terrain \| danger (\d) \| kind (\d) \| trees (\d+) \| dry ([\d.]+) m2", log)
    if sites and sites != [(str(r["danger"]), str(r["system"]), str(r["planet"]), r["wood"]) for r in rows]:
        raise ValueError("Captured forest sites differ from the survey")
    if terrain and terrain != [(str(r["danger"]), str(i), str(r["trees"]), f'{r["squareMetres"]:.2f}')
                               for i, r in enumerate(rows)]:
        raise ValueError("Forest area or tree count changed since the survey")
    return rows


def verify_frames(folder):
    files = sorted(local(ROOT, folder / "frames").glob("*.png"))
    if len(files) != COUNT:
        raise ValueError(f"Expected {COUNT} forest frames, found {len(files)}")
    header = b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" + struct.pack(">II", 1600, 900)
    for i, path in enumerate(files):
        if path.name != f"Stand{i:04d}.png" or path.is_symlink() or not path.is_file():
            raise ValueError(f"Missing or linked forest frame at {i}")
        with path.open("rb") as source:
            if source.read(len(header)) != header:
                raise ValueError(f"Expected a 1600 by 900 PNG at {path}")


def captions(rows):
    def font(filename):
        path = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts" / filename
        if not path.is_file():
            raise FileNotFoundError(path)
        return path.as_posix().replace(":", r"\:")

    bold, regular = font("segoeuib.ttf"), font("segoeui.ttf")
    filters = ["format=rgb24", "drawbox=x=30:y=790:w=314:h=82:c=0x09192A@0.91:t=fill"]
    for i, row in enumerate(rows):
        # Gate on integer input frames so each label changes on the chapter cut.
        active = f"enable='between(n,{i * PER_SITE},{(i + 1) * PER_SITE - 1})'"
        title = f'DANGER {row["danger"]}   /   {row["wood"].upper()}'
        detail = f'{row["squareMetres"] / 10000:.2f} ha   ·   {row["trees"]:,d} trees'
        filters.extend([
            f"drawbox=x=30:y=790:w=4:h=82:c=0x{ACCENTS[i]}:t=fill:{active}",
            f"drawtext=fontfile='{bold}':text='{title}':fontsize=21:fontcolor=0xF7FBFF:x=52:y=806:{active}",
            f"drawtext=fontfile='{regular}':text='{detail}':fontsize=19:fontcolor=0xC4D9E9:x=52:y=839:{active}",
        ])
    filters.extend(["scale=in_range=pc:out_range=tv:out_color_matrix=bt709", "format=yuv420p"])
    return ",".join(filters)


def chapters(rows):
    lines = [";FFMETADATA1"]
    for i, row in enumerate(rows):
        lines.extend(["[CHAPTER]", f"TIMEBASE=1/{FPS}", f"START={i * PER_SITE}",
                      f"END={(i + 1) * PER_SITE}", f'title=Danger {row["danger"]} / {row["wood"]}'])
    return ("\n".join(lines) + "\n").encode("utf8")


def encode(stamp):
    if not re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp):
        raise ValueError("Pass the isolated run timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    movie = local(ROOT, folder / "Aquila-Forests.mp4")
    receipt = local(ROOT, folder / "forest.json")
    for path in (movie, receipt):
        if path.exists():
            raise FileExistsError(path)
    validate_result(local(ROOT, folder / "result.json"), 0)
    log = local(ROOT, folder / "game.log").read_text("utf8", errors="replace")
    if ("Result={Success} Name={Extraction}" not in log or
            "Forest film | 3000 frames | five systems | no payout" not in log):
        raise ValueError("Expected a passed five-forest film run")
    rows = survey_rows(log)
    verify_frames(folder)
    options = dict(cwd=folder, creationflags=subprocess.CREATE_NO_WINDOW, timeout=1200)
    subprocess.run([
        "ffmpeg", "-v", "error", "-xerror", "-nostdin", "-n", "-framerate", str(FPS),
        "-start_number", "0", "-i", "frames/Stand%04d.png", "-f", "ffmetadata", "-i", "pipe:0",
        "-map", "0:v:0", "-map_chapters", "1", "-frames:v", str(COUNT), "-an", "-vf", captions(rows),
        "-c:v", "libx264", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
        "-crf", "15", "-preset", "fast", "-threads", "10", "-g", str(FPS), "-movflags", "+faststart",
        "-metadata", "title=Aquila | Five forests", movie.name,
    ], input=chapters(rows), check=True, **options)
    register([movie], "temporary", "Aquila five-forest walkthrough from an isolated Windows run.")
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
            or int(stream["nb_read_frames"]) != COUNT or stream["avg_frame_rate"] != f"{FPS}/1"
            or abs(float(stream["duration"]) - COUNT / FPS) > .001):
        raise ValueError("Check forest film codec, frames and duration")
    stops = {name.lower(): i * PER_SITE for i, name in enumerate(WOODS)}
    if len(probe["chapters"]) != len(stops):
        raise ValueError("Expected one chapter per forest")
    for chapter, start in zip(probe["chapters"], stops.values()):
        if (abs(float(chapter["start_time"]) - start / FPS) > .001
                or abs(float(chapter["end_time"]) - (start + PER_SITE) / FPS) > .001):
            raise ValueError("Check forest chapter boundaries")
    with receipt.open("x", encoding="utf8") as out:
        json.dump(dict(**stream, bytes=movie.stat().st_size, stops=stops, chapters=probe["chapters"]), out, indent=2)
    print(movie, stream, stops)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp", help="Timestamp printed by the guarded five-forest run")
    encode(parser.parse_args().stamp)
