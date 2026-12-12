"""Build and check the local Windows simulator's two combat helms."""
import argparse
from datetime import datetime, timezone
import json
import re

from carrier_propulsion import ROOT, digest, encode_view, package, run_test, write

OUT = ROOT / ".runtime/carrier-combat-helm-r358"
CHECKS = ("suite", "helm", "player", "fixed", "barrels", "bridge")


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def latest(mode):
    return max(path for path in (OUT / mode).glob("[0-9]*Z") if path.is_dir())


def record():
    result = {"round": 358, "recorded_utc": datetime.now(timezone.utc).isoformat(),
              "scope": "Planar engine-driven decisions on both ships in the unsaved Windows combat simulator.",
              "review": "Jake accepted the previous engine-driven motion. The new decisions await play review.",
              "observations": "Working guns report actual attempted shots. A hull strike marks a sector. A breached operational study twin marks its fitting. Shield-only contacts do not mark an opening.",
              "limits": "One component-resolved twin per fitted hull. Hull-sector hits confer no damage bonus. Vertical flight, engine damage and expedition integration remain open.",
              "checks": {}}
    for mode in CHECKS:
        run = latest(mode)
        path = run / "report/index.json"
        report = read(path)
        if not report["succeeded"] or any(report[key] for key in ("failed", "notRun", "inProcess")):
            raise ValueError(f"Inspect {path}")
        before = read(run / "journals-before.json")
        if before != read(run / "journals-after.json") or any((run / "Campaign").iterdir()):
            raise ValueError(f"Journal mismatch in {run}")
        result["checks"][mode] = {"passed": report["succeeded"], "report": path.relative_to(ROOT).as_posix(),
                                  "journals_matched": True}
        if mode == "helm":
            result["journals"] = {"revision": before["revision"], "parent": before["parent"],
                                  "before": (run/"journals-before.json").relative_to(ROOT).as_posix(),
                                  "after": (run/"journals-after.json").relative_to(ROOT).as_posix(), "candidate_files": 0}
            result["views"] = {ship: encode_view(run, ship, 144, frame) for ship, frame in (("delta", 26), ("glacier", 86))}
        if mode in ("helm", "suite"):
            log = (run/"game.log").read_text(encoding="utf-8-sig", errors="replace")
            measurements = re.findall(r"LogAutomationController: ((?:Combat helm |Helm clearance |Helm marked flank |Helm stock duel )[^\r\n]+)", log)
            if len(measurements) != (2 if mode == "helm" else 4):
                raise ValueError(f"Missing carrier measurements in {run}")
            result["checks"][mode]["measurements"] = measurements
        if mode == "player":
            result["cutoff_regression"] = read(run / "flight.json")["coast"]
            log = (run/"game.log").read_text(encoding="utf-8-sig", errors="replace")
            departure = re.search(r"Glacier ended ([\d.]+) m from its unpowered course", log)
            if not departure:
                raise ValueError(f"Missing independent engine check in {run}")
            result["cutoff_regression"]["glacier_departure_from_coast_m"] = float(departure[1])
    exe = OUT / "package/Windows/Aquila/Binaries/Win64/Aquila.exe"
    result["binary"] = {"path": exe.relative_to(ROOT).as_posix(), "sha256": digest(exe)}
    result["shortcuts"] = [read(OUT/name)["name"] for name in ("simulator-shortcut.json", "power-shortcut.json", "shortcut.json")]
    write(ROOT / "Docs/Testing/native-carrier-combat-helm.json", result)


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
        run_test(mode, OUT)
