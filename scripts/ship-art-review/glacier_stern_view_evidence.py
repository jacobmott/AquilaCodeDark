"""Compare the same Glacier from level and elevated stern views, using saved renders."""
from datetime import datetime, timezone
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import os

from PIL import Image, __version__ as pillow_version

import glacier_port_blade_evidence as blade
from glacier_stern_evidence import BG, GOLD, MUTED, ROOT, TESTS, file, read, text, write


OUT = blade.OUT
CHECKS = TESTS / "research-battleship-glacier-stern-view.json"
BRIDGES = [(511, 486, 513), (526, 486, 513), (540, 486, 513)]
DOOR = [(704, 538, 556), (732, 537, 556), (756, 538, 557)]
REGIONS = {
    "outlets": (410, 180, 1230, 808),
    "keel": (686, 568, 1045, 811),
    "bridges": (393, 401, 686, 589),
    "doorway": (599, 467, 830, 588),
}


def count_sky(alpha, marks):
    return sum(alpha(x, y) < 128 for x, lo, hi in marks for y in range(lo, hi + 1))


def verify(parent, frames, measurements, lower):
    checked = {}
    for name, section, view in (("level", "working", "level"), ("raised", "working", "tilted"),
                                ("straight", "earlier", "tilted")):
        alpha = blade.alpha_for(parent, frames, name, "stern")
        mesh = measurements["comparison"][section][view]
        sky = count_sky(alpha, lower)
        bridges = count_sky(alpha, BRIDGES)
        outline = [next(y for y in range(830, 470, -1) if alpha(x, y) >= 128)
                   for x, _ in measurements["held_marks"]]
        if sky != mesh["lower_sky"].get("sky", 0) or abs(bridges - mesh["bridge_sky"]["sky"]) > 1:
            raise ValueError(f"The marked sky differs in the {name} render")
        if outline != mesh["outlines"]["held"]["rows"]:
            raise ValueError(f"The independent lower outline differs in the {name} render")
        checked[name] = dict(lower_sky=sky, bridge_sky=bridges, independent_outline_rows=outline)
    for stage, sample in (("straight", "working"), ("raised", "trial")):
        n = count_sky(blade.alpha_for(parent, frames, stage, "painting"), DOOR)
        if n != parent["samples"]["painting"][sample]["sky"]:
            raise ValueError(f"The {stage} painting measurements differ from the render")
        checked[stage]["painted_doorway_sky"] = n
    return checked


def comparison_board(parent, frames, data, lower, key):
    if key == "angle":
        title = "Glacier’s lower outline from the stern"
        groups = [
            ("Below the seven outlets", "stern", "outlets", lower),
            ("Lower hull edge at six independent points", "stern", "keel", None),
        ]
        stages = ("art", "level", "raised")
        labels = ("Stern drawing", "Working Glacier · level", "Same ship · 3.5° above level")
        legend = "Gold marks the drawing. Teal marks open sky or the measured hull edge. Coral marks covered sky."
    else:
        title = "What the middle crossing changes"
        groups = [
            ("Between the bridges · 3.5° above level", "stern", "bridges", BRIDGES),
            ("Beneath the lit doorway · original painting angle", "painting", "doorway", DOOR),
        ]
        stages = ("art", "straight", "raised")
        labels = ("Original artwork", "Earlier straight crossing", "Approved raised crossing")
        legend = "Gold marks drawn sky. Teal shows where sky stays open. Coral shows where the model covers it."
    width = 2 * blade.MARGIN + 3 * blade.CELL + 2 * blade.GAP
    heights = [round(blade.CELL * (b - t) / (r - l)) for _, _, k, _ in groups for l, t, r, b in [REGIONS[k]]]
    canvas = Image.new("RGB", (width, 179 + sum(h + 64 for h in heights)), BG)
    text(canvas, blade.MARGIN, 20, title, 38, bold=True)
    text(canvas, blade.MARGIN, 78, legend, 21)
    for column, label in enumerate(labels):
        text(canvas, blade.MARGIN + column * (blade.CELL + blade.GAP), 126, label, 22, MUTED, True)
    y = 172
    for (label, view, region, marks), height in zip(groups, heights, strict=True):
        text(canvas, blade.MARGIN, y, label, 23, bold=True)
        for index, stage in enumerate(stages):
            bounds = REGIONS[region]
            pic = blade.panel(parent, frames, stage, view, bounds)
            if marks is None:
                points = data["held_marks"]
                if stage != "art":
                    reading = data["level" if stage == "level" else "selected"]
                    points = zip((x for x, _ in points), reading["outlines"]["held"]["rows"], strict=True)
                for xy in points:
                    blade.tick(pic, bounds, xy, GOLD if stage == "art" else blade.SKY)
            else:
                alpha = None if stage == "art" else blade.alpha_for(parent, frames, stage, view)
                blade.draw_marks(pic, bounds, marks, alpha)
            canvas.paste(pic, (blade.MARGIN + index * (blade.CELL + blade.GAP), y + 36))
        y += height + 64
    stream = BytesIO()
    canvas.save(stream, "WEBP", quality=94, method=6)
    payload = stream.getvalue()
    path = OUT / f"stern-{key}-{sha256(payload).hexdigest()[:12]}.webp"
    if not path.exists():
        path.write_bytes(payload)
    return path


def main():
    parent, port = read(blade.PARENT), read(blade.CHECKS)
    measurement_path = OUT / "stern-view.json"
    data = read(measurement_path)
    frames = {
        "art": {k: ROOT / parent["artwork"][k]["path"] for k in ("stern", "painting")},
        "level": {"stern": ROOT / parent["frames"]["trial"]["stern"]["path"]},
        "raised": {"stern": OUT / "rear-view-stern.png", "painting": ROOT / parent["frames"]["trial"]["painting"]["path"]},
        "straight": {"stern": OUT / "straight-rear-view-stern.png", "painting": ROOT / parent["frames"]["working"]["painting"]["path"]},
    }
    source_models = {k: {f: record[f] for f in ("native", "exchange")}
                     for k, record in (("raised", parent), ("straight", parent["working"]))}
    sources = [rec for pair in source_models.values() for rec in pair.values()]
    for stage in ("working", "trial"):
        sources.append(parent["frames"][stage]["painting"])
    sources.extend([parent["frames"]["trial"]["stern"], parent["artwork"]["stern"], parent["artwork"]["painting"]])
    for rec in sources:
        if file(ROOT / rec["path"]) != rec:
            raise ValueError("Reviewed input changed: " + rec["path"])
    lower = port["registration"]["lower_stern"]["marks"]
    rendered = verify(parent, frames, data, lower)
    boards = {k: comparison_board(parent, frames, data, lower, k) for k in ("angle", "crossing")}
    token = sha256("".join(file(p)["sha256"] for p in boards.values()).encode()).hexdigest()[:12]
    sidecar = OUT / f"stern-view-boards-{token}.ledger-record.json"
    if not sidecar.exists():
        inputs = [p for group in frames.values() for p in group.values()] + [measurement_path, blade.CHECKS]
        job = dict(id="aquila-259-stern-comparisons-" + token, provider="local", model="Pillow " + pillow_version,
                   prompt=None, status="succeeded", created_at=datetime.now(timezone.utc).isoformat(),
                   settings=dict(credits=0, crops=REGIONS), outputs=[p.name for p in boards.values()],
                   inputs=[dict(path=Path(os.path.relpath(p, OUT)).as_posix()) for p in inputs])
        write(sidecar, dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))
    browser = OUT / "blade-stern-browser-check.json"
    browser_evidence = {}
    if browser.is_file():
        result = read(browser)
        expected_boards = port["boards"] | {k: file(p) for k, p in boards.items()}
        expected_models = {"working": port["parent"], **port["models"]}
        if result["errors"] or {k: r["sha256"] for k, r in result["boards"].items()} != {
                k: r["sha256"] for k, r in expected_boards.items()}:
            raise ValueError("The browser record does not match the six comparison boards")
        if {k: r["sha256"] for k, r in result["models"].items()} != {
                k: r["exchange"]["sha256"] for k, r in expected_models.items()}:
            raise ValueError("The browser record does not match the three reviewed models")
        browser_evidence["browser_check"] = file(browser)
    write(CHECKS, dict(round=259, local_date="2026-11-29", local_credits=0, ship="glacier-tongue",
                       authority="Jake asked to keep going with Glacier. Local camera and sightline review.",
                       prior_reviews=[file(blade.CHECKS), file(blade.PARENT)], models=source_models,
                       frames={s: {v: file(p) for v, p in group.items()} for s, group in frames.items()},
                       boards={k: file(p) for k, p in boards.items()}, rendered=rendered, detail=file(measurement_path),
                       fit_marks=data["fit_marks"], independent_marks=data["held_marks"], central_marks=data["central_marks"],
                       lower_sky_marks=lower, stern_bridge_marks=BRIDGES, painting_marks=DOOR,
                       camera=data["camera"], angles_tested=[v["angle"] for v in data["trials"]],
                       beam_rate=data["beam_rate"], models_compared=data["comparison"],
                       crossing_screen=data["earlier_crossing_screen"],
                       recipes=[file(Path(__file__).with_name("glacier_stern_view_check.py").resolve()), file(Path(__file__).resolve())],
                       receipts=[file(p) for p in (OUT / "rear-view-renders.ledger-record.json",
                                                   OUT / "straight-rear-view-renders.ledger-record.json", sidecar)],
                       **browser_evidence, interpretation="Camera elevation is inferred. The level view remains a second check. "
                                      "The central keel tip falls 59 pixels short at the fitted angle."))


if __name__ == "__main__":
    main()
