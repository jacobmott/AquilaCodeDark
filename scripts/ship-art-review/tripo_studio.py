"""Prepare one Tripo Studio H3.5 request offline. Never upload, submit or spend."""
import argparse
import json
from pathlib import Path


def request(inputs, *, intent, quality="detailed", texture="detailed"):
    """Use an approved prompt or Studio input handles. Keep the same intent key on recovery."""
    if not isinstance(intent, str) or not intent.strip() or len(intent) > 128:
        raise ValueError("Supply a stable Studio idempotency key of 1 to 128 characters.")
    if quality not in ("standard", "detailed") or texture not in ("none", "standard", "detailed", "extreme"):
        raise ValueError("Unknown H3.5 geometry or texture tier.")
    if not isinstance(inputs, dict):
        raise ValueError("Expected an object of Studio inputs.")
    fields = set(inputs)
    if fields == {"prompt_text"}:
        tool = "tripo_text_to_model"
    elif fields in ({"image_key"}, {"image_id"}):
        tool = "tripo_image_to_model"
    elif "front" in fields and 2 <= len(fields) and fields <= {"front", "back", "left", "right"}:
        tool = "tripo_multiview_to_model"
    else:
        raise ValueError("Supply text, one image, or front plus another direction. Do not mix modes or add settings.")
    for field, value in inputs.items():
        limit = {"prompt_text": 2000, "image_id": 36}.get(field, 1024)
        if not isinstance(value, str) or not value.strip() or len(value) > limit:
            raise ValueError(f"Invalid {field}. Expected 1 to {limit} characters.")
        if field != "prompt_text" and (value.startswith(("/", "\\", "./", "../")) or "://" in value or value[1:2] == ":"):
            raise ValueError(f"{field} requires a Studio upload key or image ID.")
    args = dict(inputs, idempotency_key=intent, family="hd", model_version="v3.5-20261108",
                geometry_quality=quality, face_limit=5_000_000 if quality == "detailed" else 2_000_000,
                quad=False, texture=texture != "none")
    if args["texture"]:
        args.update(texture_quality=texture, pbr=True)
    return {"tool": tool, "arguments": args}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", type=Path, help="Local JSON with prompt_text, image_key, image_id, or named views")
    parser.add_argument("--intent", required=True, help="Stable key for this single proposed job")
    parser.add_argument("--quality", choices=("standard", "detailed"), default="detailed")
    parser.add_argument("--texture", choices=("none", "standard", "detailed", "extreme"), default="detailed")
    options = parser.parse_args()
    try:
        data = request(json.loads(options.inputs.read_bytes()), intent=options.intent,
                       quality=options.quality, texture=options.texture)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(json.dumps(data, indent=2, ensure_ascii=False))
