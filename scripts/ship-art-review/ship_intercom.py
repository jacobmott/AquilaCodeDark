"""Build the Windows intercom, record the two actual ship voices and verify isolated play checks."""
import argparse
from array import array
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import wave

from PIL import Image

from carrier_propulsion import ROOT, digest, package, run_test, write

OUT = ROOT / ".runtime/carrier-intercom-r360"
CHECKS = ("suite", "intercom", "helm", "player", "fixed", "barrels", "bridge")
STATIONS = ("outside", "bridge", "core", "ahead")


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def local(path):
    return path.relative_to(ROOT).as_posix()


def latest(mode):
    return max(path for path in (OUT / mode).glob("*Z") if path.is_dir())


def samples(run):
    log = (run / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    lines = dict(re.findall(r"LogAutomationController: Ship voice ([\w-]+) \| [^\r\n]+? \| peak \d+ \| ([^\r\n]+)", log))
    takes = {}
    for hull in ("delta", "glacier"):
        for station in STATIONS:
            name = f"{hull}-{station}"
            sound = run / "frames" / (name + ".wav")
            screen = sound.with_suffix(".png")
            with wave.open(str(sound), "rb") as clip:
                if (clip.getnchannels(), clip.getsampwidth(), clip.getframerate()) != (1, 2, 22050):
                    raise ValueError(f"Unexpected speech format in {sound}")
                count = clip.getnframes()
                pcm = array("h", clip.readframes(count))
            peak = max(map(abs, pcm))
            if count < 11025 or peak < 100 or not lines.get(name):
                raise ValueError(f"Missing dialogue in {sound}")
            with Image.open(screen) as im:
                if im.size != (1280, 720):
                    raise ValueError(f"Unexpected viewport in {screen}")
                if station == "core":
                    im.convert("RGB").save(screen.with_suffix(".jpg"), quality=92)
            takes[name] = {"text": lines[name], "wav": local(sound), "sha256": digest(sound), "rate_hz": 22050,
                           "sample_count": count, "peak": peak, "seconds": round(count/22050, 3),
                           "viewport": local(screen), "screen_sha256": digest(screen)}
            if station == "core":
                takes[name]["poster"] = local(screen.with_suffix(".jpg"))
    return takes


def ledger(run, takes):
    # Preserve the engine that captured the viewport even when reviewing an older run.
    log = (run / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    version = re.search(r"LogInit: Engine Version: (\d+\.\d+\.\d+)", log)
    if not version:
        raise ValueError(f"No engine version in {run / 'game.log'}")
    folder = ROOT / "Docs/Testing"
    now = datetime.now(timezone.utc).isoformat()
    audio, pictures = [], []
    for name, take in takes.items():
        base = f"aquila-r360-{run.parent.name}-{run.name}-{name}"
        sound = ROOT / take["wav"]
        screen = ROOT / take["viewport"]
        when = datetime.fromtimestamp(sound.stat().st_mtime, timezone.utc).isoformat()
        glacier = name.startswith("glacier")
        audio.append({"id": base + "-speech", "provider": "microsoft-windows-sapi", "capture_method": "api",
                      "audio_kind": "speech", "prompt": take["text"], "status": "succeeded", "created_at": when,
                      "recorded_at": now, "settings": {"rate": -1 if glacier else 0, "sample_rate_hz": take["rate_hz"],
                      "voice_requested": "en-US male" if glacier else "en-US female", "fallback": "system default"},
                      "request": {"method": "ISpVoice::Speak", "flags": "SPF_IS_NOT_XML", "text": take["text"]},
                      "outputs": [Path(os.path.relpath(sound, folder)).as_posix()],
                      "note": "Game mixer input captured after playback began during isolated Windows QA."})
        pictures.append({"id": base + "-viewport", "provider": "local-unreal-engine", "model": f"Unreal Engine {version[1]}",
                         "prompt": None, "status": "succeeded", "created_at": datetime.fromtimestamp(screen.stat().st_mtime, timezone.utc).isoformat(),
                         "settings": {"resolution": [1280, 720], "view": name}, "inputs": [],
                         "outputs": [Path(os.path.relpath(screen, folder)).as_posix()],
                         "note": "Native game viewport at the spoken line. No image prompt."})
    for schema, suffix, jobs in (("audio", "voices", audio), ("record", "views", pictures)):
        record = folder / f"r360-{run.parent.name}-{run.name}-{suffix}.ledger-record.json"
        if not record.exists():
            write(record, {"schema": f"asset-ledger.{schema}/1", "project": "aquila-code-dark-game", "jobs": jobs})


def record():
    proof = {"round": 360, "recorded_utc": datetime.now(timezone.utc).isoformat(),
             "scope": "One intercom per carrier in the unsaved Windows duel. Delta also answers in ordinary Match.",
             "controls": {"I": "open or close intercom", "1": "ask how the ship feels", "2": "ask why it turned",
                          "3": "reassure the ship", "J": "tune other ship from exterior", "M": "toggle speech",
                          "K": "visit core or return to bridge", "F": "open this core's weapons table"},
             "voices": "Authored lines, offline Windows speech, captions and three dialogue choices. Reassurance lasts one encounter.",
             "limits": "Captured audio is the speech handed to the playing game audio component. Physical speakers were muted during QA. Skill recovery and campaign progression remain design work.",
             "checks": {}}
    for mode in CHECKS:
        run = latest(mode)
        path = run / "report/index.json"
        stats = read(path)
        before = read(run / "journals-before.json")
        if not stats["succeeded"] or any(stats[k] for k in ("failed", "notRun", "inProcess")):
            raise ValueError(f"Inspect {path}")
        if before != read(run / "journals-after.json") or any((run / "Campaign").iterdir()):
            raise ValueError(f"Journal mismatch in {run}")
        proof["checks"][mode] = {"passed": stats["succeeded"], "report": local(path), "journals_matched": True}
        if mode in ("suite", "intercom"):
            log = (run / "game.log").read_text(encoding="utf-8-sig", errors="replace")
            rows = re.findall(r"LogAutomationController: ((?:Ship danger |Stock ship voices |Core walk )[^\r\n]+)", log)
            if len(rows) != (1 if mode == "suite" else 4):
                raise ValueError(f"Missing ship measurements in {run}")
            proof["checks"][mode]["observations"] = rows
        if mode == "intercom":
            proof["takes"] = samples(run)
            ledger(run, proof["takes"])
            proof["journals"] = {"revision": before["revision"], "parent": before["parent"],
                                 "before": local(run / "journals-before.json"), "after": local(run / "journals-after.json"),
                                 "candidate_files": 0}
    game = OUT / "package/Windows/Aquila/Binaries/Win64/Aquila.exe"
    proof["binary"] = {"path": local(game), "sha256": digest(game)}
    proof["shortcuts"] = [read(OUT / p)["name"] for p in ("simulator-shortcut.json", "power-shortcut.json", "shortcut.json")]
    write(ROOT / "Docs/Testing/native-carrier-intercom.json", proof)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("package", *CHECKS, "record"))
    mode = parser.parse_args().mode
    if mode == "package":
        OUT.mkdir(parents=True, exist_ok=True)
        package(OUT)
    elif mode == "record":
        record()
    else:
        run = run_test(mode, OUT)
        if mode == "intercom":
            ledger(run, samples(run))
