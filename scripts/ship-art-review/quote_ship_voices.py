"""Prepare Aquila's ship dialogue and quote it with Content Automation's ElevenLabs runner."""
import argparse
import hashlib
import json
import os
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "native/Aquila/Source/Aquila/AquilaShipMind.cpp"
PREVIEW = ("Captain, I'm still here. They hit my hull there. I turned the damaged side away. "
           "I can hear the shuttle now. Take your time. I'm listening.")
NEW_LINE = "Peregrine is back with six people aboard."
SHIPS = {
    "delta": ("Delta Tree", "Native US English. Adult woman, warm midrange. An attentive explorer speaking to one trusted captain. "
              "Curiosity lifts her pitch. When frightened her breath briefly catches, then she finds her words. "
              "Relief sounds like a small involuntary smile. Intimate, clear studio dialogue."),
    "glacier": ("Glacier Tongue", "Native US English. Mature man, low and clear. A patient observer with a dry warmth, "
                "speaking privately to his captain. Thoughtful pauses and precise enunciation. Under pressure he gets "
                "quieter, with resolve in the last few words. Natural studio dialogue."),
}
DIRECTIONS = {
    "delta": {"Hurt": "[nervous]", "Critical": "[scared]", "Ahead": "[excited]", "Safe": "[relieved]"},
    "glacier": {"Hurt": "[thoughtfully]", "Critical": "[quietly]", "Ahead": "[confident]", "Safe": "[relieved]"},
}
LITERAL = r'TEXT\(\s*("(?:\\.|[^"\\])*")\s*\)'
PAIR = re.compile(r'\bGlacier\s*\?\s*' + LITERAL + r'\s*:\s*' + LITERAL)


def game_lines(ship):
    """Resolve the ship-specific literals, excluding mood labels and deliberately silent responses."""
    code = SOURCE.read_text(encoding="utf-8")
    feelings = code.split("FAquilaShipMind::FeelingLine(bool Glacier) const", 1)[1].split("void FAquilaShipMind::Say(", 1)[0]
    answers = code.split("void FAquilaShipMind::Answer(", 1)[1]
    group = 1 if ship == "glacier" else 2

    def resolve(match):
        return f"TEXT({match.group(group)})"

    unique = dict.fromkeys(json.loads(s) for s in re.findall(LITERAL, PAIR.sub(resolve, feelings + answers)))
    unique.pop("", None)
    directed = {}
    for match in re.finditer(r'case (\w+):\s*return\s+' + PAIR.pattern, feelings):
        mood = match.group(1)
        if mood in DIRECTIONS[ship]:
            directed[json.loads(match.group(1 + group))] = DIRECTIONS[ship][mood]
    if len(directed) != len(DIRECTIONS[ship]):
        raise ValueError("Spoken mood branches changed. Review the ship's directions before quoting.")
    return {line: f"{directed[line]} {line}" if line in directed else line for line in unique}


def units(text):
    # The shared JavaScript runner guards each request using UTF-16 string length.
    return len(text.encode("utf-16-le")) // 2


def write(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def quote(client, out):
    runner = client / "scripts/voice-audition.mjs"
    out.mkdir(parents=True, exist_ok=True)
    proof = {"dialogue_sha256": hashlib.sha256(SOURCE.read_bytes()).hexdigest(),
             "runner_sha256": hashlib.sha256(runner.read_bytes()).hexdigest(), "ships": {}}
    for ship, (name, description) in SHIPS.items():
        lines = game_lines(ship)
        if NEW_LINE in lines or NEW_LINE in PREVIEW:
            raise ValueError("The casting check needs a sentence absent from the game and the preview.")
        scripts = {"line_" + hashlib.sha256(caption.encode()).hexdigest()[:16]: spoken for caption, spoken in lines.items()}
        totals = {}
        for stage, texts in (("design", {"audition": PREVIEW}), ("reading", {"new_sentence": NEW_LINE}), ("game", scripts)):
            cap = sum(map(units, texts.values()))
            folder = out / ship / stage
            folder.mkdir(parents=True, exist_ok=True)
            job = {"id": f"aquila-{ship}-{stage}", "execution_authorized": False, "max_attempts": 1,
                   "char_cap": cap, "output_dir": os.path.relpath(folder / "takes", client),
                   "output_format": "mp3_44100_128", "scripts": texts, "voices": []}
            if stage == "design":
                job["design"] = {"key": ship, "script": "audition", "model_id": "eleven_ttv_v3", "voice_description": description}
            else:
                # The audition must supply a saved speaker before a paid take can exist.
                job["voices"].append({"key": ship, "name": name, "voice_id": None, "model_id": "eleven_v4"})
            path = folder / "job.draft.json"
            write(path, job)
            result = subprocess.run(["node", str(runner), os.path.relpath(path, client), "--dry-run"],
                                    cwd=client, capture_output=True, encoding="utf-8", check=True)
            charges = re.findall(r"would (?:design voice|render \S+) \((\d+) chars(?: preview text)?,", result.stdout)
            if len(charges) != len(texts) or sum(map(int, charges)) != cap:
                raise ValueError(f"Shared runner disagreed with the draft quote for {name}, {stage}.")
            (folder / "dry-run.txt").write_text(result.stdout, encoding="utf-8")
            totals[stage] = cap
        proof["ships"][ship] = {"game_lines": len(lines), "directed_lines": len(DIRECTIONS[ship]), "credits": totals}
    proof["design_credits"] = sum(s["credits"]["design"] for s in proof["ships"].values())
    proof["total_credits"] = sum(sum(s["credits"].values()) for s in proof["ships"].values())
    proof["quote_only"] = True
    write(out / "quote.json", proof)
    return proof


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--client", type=Path, default=Path("D:/OtherProjects/content-automation"))
    parser.add_argument("--out", type=Path, default=ROOT / ".runtime/ship-voices-r362")
    args = parser.parse_args()
    print(json.dumps(quote(args.client.resolve(), args.out.resolve()), indent=2))
