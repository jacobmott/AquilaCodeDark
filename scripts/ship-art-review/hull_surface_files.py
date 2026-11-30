"""Paths to the immutable parent and each retained local surface trial."""
from hashlib import sha256
from pathlib import Path
import json


ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/"Assets/ShipConcepts/hull-surface-review-r266"
PARENT=ROOT/"Docs/Testing/research-battleship-dorsal-instruments.json"
CURRENT={"delta-tree":"final","glacier-tongue":"after"}


def model(ship,stage,kind="native"):
    if stage=="before":
        row=json.loads(PARENT.read_bytes())["ships"][ship]["model"][kind]
        file=ROOT/row["path"]
        if sha256(file.read_bytes()).hexdigest()!=row["sha256"]:
            raise ValueError("Parent differs: "+str(file))
        return file
    folder=OUT/ship if stage=="after" else OUT/ship/stage
    return folder/(ship+(".blend" if kind=="native" else ".glb"))
