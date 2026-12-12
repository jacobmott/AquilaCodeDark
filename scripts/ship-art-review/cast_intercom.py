"""Prepare the local cast masters for Windows, or compare them with a packaged intercom."""
import argparse
from contextlib import ExitStack
from hashlib import sha1, sha256
import io
import json
import os
from pathlib import Path
import re
import tempfile
import wave
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
CAST = ROOT / "Docs/Testing/carrier-voice-recordings.json"
BANK = ROOT / "native/Aquila/Content/ShipVoices"
OUT = ROOT / ".runtime/carrier-cast-intercom-r372"


def game_masters(archive=None, optional=False):
    cast = json.loads(CAST.read_bytes())
    rows = [(ship, clip) for ship, role in cast["ships"].items() for clip in role["clips"] if clip["stage"] == "game"]
    bundle = archive or ROOT / cast["download"]["path"]
    if optional and not bundle.exists() and not any((ROOT / clip["master"]).exists() for _, clip in rows):
        return
    with ExitStack() as stack:
        opened = None
        for ship, clip in rows:
            path = ROOT / clip["master"]
            if archive is None and path.is_file():
                data = path.read_bytes()
            else:
                if opened is None:
                    opened = stack.enter_context(ZipFile(bundle))
                data = opened.read(f"dialogue/{ship}/{clip['key']}.wav")
            if sha256(data).hexdigest() != clip["master_sha256"]:
                raise ValueError(f"Cast master differs from the recording receipt: {ship} / {clip['cue']}")
            with wave.open(io.BytesIO(data), "rb") as master:
                if (master.getnchannels(), master.getframerate(), master.getsampwidth()) != (2, 44100, 3):
                    raise ValueError(f"Unexpected master format: {ship} / {clip['cue']}")
                raw = master.readframes(master.getnframes())
            # Preserve both channels, the full duration and gain. The procedural mixer takes signed 16-bit samples.
            pcm = bytearray(len(raw) // 3 * 2)
            pcm[0::2], pcm[1::2] = raw[1::3], raw[2::3]
            yield ship, clip, bytes(pcm)


def prepare(archive=None, optional=False):
    prepared = {}
    for ship, clip, pcm in game_masters(archive, optional):
        key = sha1(clip["caption"].encode("utf-8")).hexdigest()
        target = BANK / ship / (key + ".wav")
        if target in prepared:
            raise ValueError(f"Duplicate intercom cue: {ship} / {clip['caption']}")
        buffer = io.BytesIO()
        with wave.open(buffer, "wb") as sound:
            sound.setparams((2, 2, 44100, 0, "NONE", "not compressed"))
            sound.writeframes(pcm)
        prepared[target] = buffer.getvalue()
    for target, data in prepared.items():
        if target.is_file() and target.read_bytes() == data:
            continue
        target.parent.mkdir(exist_ok=True, parents=True)
        with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as tmp:
            tmp.write(data)
        try:
            os.replace(tmp.name, target)
        finally:
            Path(tmp.name).unlink(missing_ok=True)
    print(f"Prepared {len(prepared)} cast recordings." if prepared else "Cast masters absent. Using the available local voices.")


def verify():
    from carrier_propulsion import run_test
    from quote_ship_voices import game_lines

    reference = {(ship, clip["caption"]): pcm for ship, clip, pcm in game_masters()}
    for ship in ("delta", "glacier"):
        actual = {caption for role, caption in reference if role == ship}
        if actual != set(game_lines(ship)):
            raise ValueError(f"Recording coverage differs from the live intercom for {ship}")
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as scratch:
        expected = Path(scratch) / "reference.tsv"
        expected.write_text("".join(f"{ship}\t{sha1(pcm).hexdigest()}\t{caption}\n"
                                    for (ship, caption), pcm in reference.items()), encoding="utf-8")
        run = run_test("intercom", OUT, extra_args=[f"-AquilaCastReference={expected}"])
    log = (run / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    if not re.search(r"Cast library \| Delta 19 \| Glacier 19", log):
        raise ValueError("Packaged game did not check all 38 cast performances")
    takes = {}
    for name, caption in re.findall(r"LogAutomationController: Ship voice ([\w-]+) \| [^\r\n]+? \| peak \d+ \| ([^\r\n]+)", log):
        ship = name.split("-")[0]
        wav = run / "frames" / (name + ".wav")
        with wave.open(str(wav), "rb") as capture:
            if (capture.getnchannels(), capture.getsampwidth(), capture.getframerate()) != (2, 2, 44100):
                raise ValueError(f"Unexpected mixer format: {name}")
            pcm = capture.readframes(capture.getnframes())
        if pcm != reference[ship, caption]:
            raise ValueError(f"Playing component received the wrong performance: {name}")
        takes[name] = dict(caption=caption, seconds=round(len(pcm) / (44100 * 4), 3),
                           pcm_sha256=sha256(pcm).hexdigest(), wav=wav.relative_to(ROOT).as_posix())
    if set(takes) != {f"{ship}-{place}" for ship in ("delta", "glacier") for place in ("outside", "bridge", "core", "ahead")}:
        raise ValueError("Expected four gameplay captures on each carrier")
    (run / "cast-playback.json").write_text(json.dumps(takes, indent=2) + "\n", encoding="utf-8")
    print(f"All 38 takes resolved. Eight gameplay captures matched their cast masters. {run}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("prepare", "verify"))
    parser.add_argument("--archive", type=Path, help="Read the cast masters from the downloaded dialogue ZIP")
    parser.add_argument("--optional", action="store_true", help="Keep the local fallback when no masters are present")
    options = parser.parse_args()
    if options.action == "prepare":
        prepare(options.archive, options.optional)
    else:
        verify()
