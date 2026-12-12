"""Prepare, package or open the two-carrier turret fitting review."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

from boarding_review_run import ENGINE, ROOT, run_log
from hangar_run import launch as duel, package
from turret_trial import launch as trial


HERE=Path(__file__).resolve().parent
OUT=ROOT/".runtime/carrier-turret-design-r333/finished"
GAME=OUT/"package/Windows/Aquila.exe"


def build():
    from turret_concept_fit import ASSETS
    for ship in ("delta-tree","glacier-tongue"):
        for suffix in ("","kinetic-cannon","plasma-caster","pulse-repeater"):
            original=ASSETS/ship/suffix/"studio/model.glb"
            if not original.is_file(): raise FileNotFoundError(original)
    OUT.mkdir(parents=True,exist_ok=True)
    blender=Path(os.environ["ProgramFiles"])/"Blender Foundation/Blender 5.3/blender.exe"
    def script(name):
        subprocess.run([sys.executable,"-B","-X","utf8",str(HERE/name)],check=True,cwd=ROOT)
    def blend(name):
        run_log([blender,"-b","--factory-startup","--python-exit-code","1","--python",HERE/name],OUT/(name+".log"))
    # All source pictures and the eight Studio originals are project assets. These steps are local.
    script("turret_concept_fit.py")
    blend("turret_concept_blender.py")
    script("turret_studio_review.py")
    script("turret_studio_finish.py")
    blend("turret_studio_blender.py")
    script("turret_family_fit.py")
    blend("turret_family_blender.py")
    blend("turret_study_check.py")
    run_log([ENGINE/"Binaries/Win64/UnrealEditor-Cmd.exe",ROOT/"native/Aquila/Aquila.uproject",
             "-run=pythonscript",f"-script={HERE/'turret_studio_import.py'}","-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities",
             "-unattended","-NullRHI","-NoSplash","-nosound","-NoCrashDialog",f"-UserDir={OUT/'import-user'}",
             f"-ABSLOG={OUT/'import.log'}"],OUT/"import-console.log")
    package(OUT)


def verify():
    duel(False,"combat",out=OUT,study_fittings=True)
    for ship in ("delta","glacier"):
        trial(False,out=OUT/ship,game=GAME,glacier=ship=="glacier",exchange=True)
    for suite in ("volley","energy"):
        duel(False,suite,out=OUT,study_fittings=True)


if __name__=="__main__":
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument("action",choices=("build","verify","play"))
    args.add_argument("--ship",choices=("delta","glacier"),default="delta")
    options=args.parse_args()
    if options.action=="build": build()
    elif options.action=="verify": verify()
    else: trial(True,out=OUT/options.ship,game=GAME,glacier=options.ship=="glacier")
