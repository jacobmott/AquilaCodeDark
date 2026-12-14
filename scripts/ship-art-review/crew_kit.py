"""Load a local Blender crew kit into an idle Aquila project. Verify saved meshes after restart."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path

from aquila_engine import ROOT, PROJECT, check, run_editor
from boarding_review_run import journals


def run(project, kit, folder, mode, baseline):
    check(project=project)
    folder.mkdir(parents=True)
    result = folder / "assets.json"
    os.environ.update(AQUILA_CREW_MODE=mode, AQUILA_CREW_PROJECT=str(project),
                      AQUILA_CREW_KIT=str(kit), AQUILA_CREW_READBACK=str(result))
    if journals() != baseline:
        raise RuntimeError("Journals changed before editor launch")
    try:
        with (folder / "console.log").open("xb") as log:
            run_editor(project, ["-run=pythonscript", f"-script={Path(__file__).with_name('crew_kit_import.py').resolve()}",
                                 "-unattended", "-NullRHI", "-nosound", "-NoSplash", "-NoCrashDialog",
                                 f"-UserDir={folder / 'user'}", f"-AquilaSaveDir={folder / 'saves'}",
                                 f"-ABSLOG={folder / 'editor.log'}", "-stdout", "-FullStdOutLogOutput"], output=log)
    finally:
        if journals() != baseline:
            raise RuntimeError("Journal change during crew kit check")
    assets = json.loads(result.read_bytes())
    if set(assets) != {"DeltaCrew", "GlacierCrew"} or any(len(rows) != 10 for rows in assets.values()):
        raise RuntimeError("Incomplete crew kit")
    print(mode, result, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kit", type=Path)
    parser.add_argument("--project", type=Path, default=PROJECT)
    parser.add_argument("--install", action="store_true", help="Import both kits once before verification")
    args = parser.parse_args()
    project, kit = args.project.resolve(strict=True), args.kit.resolve(strict=True)
    if project.name != "Aquila.uproject" or not project.is_relative_to(ROOT) or not kit.is_relative_to(ROOT):
        parser.error("Use this repo's local project, or an isolated build copy, and a local export.")
    baseline = journals()
    if not (baseline["linked"] and baseline["parent"] == baseline["revision"] - 1 and baseline["desktop"]):
        raise RuntimeError("Review both real journals")
    out = ROOT / ".runtime/crew-kit" / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    for side in ("Delta", "Glacier"):
        base = project.parent / "Content/Foundation/CarrierRig" / side / (side + "Crew")
        if args.install and base.exists():
            raise FileExistsError(base)
        for ext in (".glb", ".json"):
            if not (kit / (side + "Crew" + ext)).is_file():
                raise FileNotFoundError(side + "Crew" + ext)
    if args.install:
        run(project, kit, out / "import", "import", baseline)
    run(project, kit, out / "verify", "verify", baseline)


if __name__ == "__main__":
    main()
