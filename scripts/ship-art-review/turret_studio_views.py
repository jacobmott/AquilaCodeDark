"""Register each elevation to its concept's plan before sending front, left and back to Studio."""
import hashlib
import json
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2] / "Assets/ShipConcepts/turret-design-r333"
CANVAS = 768


def subject(image):
    rgb = np.asarray(image)
    mask = (rgb.min(axis=2) < 226).astype(np.uint8)
    contours = cv2.findContours(mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)[0]
    x, y, w, h = cv2.boundingRect(max(contours, key=cv2.contourArea))
    return image.crop((x, y, x+w, y+h))


def prepare(sheet):
    folder = sheet.parent
    with Image.open(sheet) as source:
        source = source.convert("RGB")
        w, h = source.size
        crops = []
        for i, name in enumerate(("top", "side", "front", "rear")):
            col, row = i % 2, i // 2
            crop = source.crop((col*w//2, row*h//2, (col+1)*w//2, (row+1)*h//2))
            crops.append(subject(crop))
    top, side, front, rear = crops
    plan_scale = CANVAS*.80/max(top.width, top.height)
    views = [("front", front, top.height), ("left", side, top.width), ("back", rear, top.height)]
    target = folder / "studio"
    target.mkdir(exist_ok=True)
    outputs = []
    for role, cropped, span in views:
        width = round(span*plan_scale)
        height = round(cropped.height*width/cropped.width)
        assert 0 < height < CANVAS*.75, (sheet, role, width, height)
        resized = cropped.resize((width, height), Image.Resampling.LANCZOS)
        canvas = Image.new("RGB", (CANVAS, CANVAS), "white")
        canvas.paste(resized, ((CANVAS-width)//2, round(CANVAS*.70)-height))
        file = target / (role+".png")
        canvas.save(file)
        outputs.append(dict(role=role, file=file.name, size=[width, height],
                            sha256=hashlib.sha256(file.read_bytes()).hexdigest()))
    (target/"registration.json").write_bytes((json.dumps(dict(source="../orthographic.png", canvas=CANVAS,
        side_matches_plan_length=True, end_views_match_plan_beam=True, views=outputs), indent=2)+"\n").encode())


if __name__ == "__main__":
    for sheet in ROOT.rglob("orthographic.png"):
        prepare(sheet)
