"""Play back the four ordinary receiver-damage exchanges in an isolated Windows simulator."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re

import numpy as np
from PIL import Image

from boarding_review_run import ENGINE, ROOT, journals, run_log, write
from spatial_duel import OUT


def verify(*, probe=False):
    run = OUT / ("probe" if probe else "verify-power") / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    saves = run / "Campaign"
    saves.mkdir(parents=True)
    frames = run / "frames"
    if probe:
        game = [ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe", ROOT / "native/Aquila/Aquila.uproject", "-game", "-AquilaReceiverProbe"]
    else:
        game = [OUT / "package/Windows/Aquila.exe"]
    before = journals()
    write(run / "journals-before.json", before)
    print(run, flush=True)
    try:
        run_log([*game, "-AquilaMode=Simulator", "-AquilaWatchTurretDuel=GlacierTongue", "-AquilaReceiverTest=Power",
                 "-unattended", "-RenderOffscreen", "-windowed", "-ForceRes", "-ResX=1280", "-ResY=720",
                 "-nosound", "-NoSplash", "-NoCrashDialog", f"-UserDir={run/'User'}", f"-AquilaSaveDir={saves}",
                 f"-AquilaReceiverFrames={frames}", f"-ReportExportPath={run/'report'}", f"-ABSLOG={run/'game.log'}",
                 "-ExecCmds=Automation RunTests Aquila.Input.ReceiverDuel.BothShips",
                 "-TestExit=Automation Test Queue Empty"], run / "console.log")
    finally:
        after = journals()
        write(run / "journals-after.json", after)
        if before != after or any(saves.iterdir()):
            raise RuntimeError("Campaign journals changed during the isolated simulator test.")
    report = json.loads((run / "report/index.json").read_text(encoding="utf-8-sig"))
    if report["succeeded"] != 1 or report["failed"]:
        raise ValueError(f"Receiver test failed. See {run/'game.log'}")
    if not probe:
        encode(run)
    return run


def encode(run):
    log = (run / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    frames = run / "frames"
    results = {}
    for ship in ("delta", "glacier"):
        data = {}
        for case in ("casing", "power"):
            take = f"{ship}-{case}"
            match = re.search(rf"Receiver duel {take} \| contact ([\d.]+) \| watched before ([\d.]+) ([\d.]+) "
                              r"\| watched after ([\d.]+) ([\d.]+) \| neighbor after ([\d.]+) ([\d.]+) \| clock ([\d.]+)", log)
            if not match:
                raise ValueError(f"Missing firing times for {take}")
            t, a, b, c, d, e, f, end = map(float, match.groups())
            data[case] = dict(hit_seconds=t, before=[a,b], after=[c,d], neighbor_after=[e,f], checked_at=end)
        match = re.search(rf"Receiver arc frame {ship}-power \| (\d+)", log)
        if not match:
            raise ValueError(f"Missing spark frame for {ship}")
        frame = int(match[1])
        lit = np.asarray(Image.open(frames / f"{ship}-power-{frame:03}.png").convert("RGB"), dtype=np.int16)
        off = np.asarray(Image.open(frames / f"{ship}-power-arcs-off.png").convert("RGB"), dtype=np.int16)
        if lit.shape != (720,1280,3) or off.shape != lit.shape:
            raise ValueError(f"Unexpected viewport dimensions for {ship}")
        # Only the six wire segments were hidden at this instant; measure the change inside the struck turret.
        center = re.search(rf"Receiver framing {ship}-power mount 6 \| ([\d.]+) ([\d.]+)",log)
        x,y = (round(float(v)) for v in center.groups())
        region = np.s_[max(0,y-135):y+90,max(0,x-155):x+155]
        red,green,blue = lit[region].transpose(2,0,1)
        blue_gain = (lit[region]-off[region])[:,:,2]
        pixels = int(((blue_gain>12) & (blue-red>15) & (green-red>4)).sum())
        if pixels < 3:
            raise ValueError(f"Power sparks did not resolve on the opening {ship} camera: {pixels} pixels")
        data.update(arc_frame=frame, spark_pixels=pixels)
        results[ship] = data
        movie = run / f"{ship}-receiver.mp4"
        run_log(["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-framerate", "24",
                 "-i", frames / f"{ship}-casing-%03d.png", "-framerate", "24", "-i", frames / f"{ship}-power-%03d.png",
                 "-filter_complex", "hstack=inputs=2:shortest=1", "-an", "-c:v", "libx264", "-crf", "17",
                 "-pix_fmt", "yuv420p", "-movflags", "+faststart", movie], run / f"{ship}-encode.log",
                review=f"Carrier damage review, {ship}")
        run_log(["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", movie, "-vf",
                 f"select=eq(n\\,{frame})", "-frames:v", "1", "-q:v", "2", run / f"{ship}-receiver.jpg"],
                run / f"{ship}-poster.log")
    write(run / "receiver.json", results)
    print(json.dumps(results, indent=2), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", action="store_true", help="Check both loadouts in the editor without capturing frames.")
    parser.add_argument("--encode", type=Path, help="Recheck and encode an existing packaged capture.")
    args = parser.parse_args()
    if args.encode:
        encode(args.encode)
    else:
        verify(probe=args.probe)
