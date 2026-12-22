"""Local recording inventory. Writes metadata only. No cleanup or transfer operation."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import uuid


ROOT = Path(__file__).resolve().parents[2]
STORE = Path(".runtime/recordings")
VIDEO = set(".mp4 .m4v .webm .mov .mkv .avi .flv .wmv .mpeg .mpg .ogv .mxf .mts .m2ts .3gp .hevc".split())
EXPLICIT = VIDEO | set(".gif .apng .png .jpg .jpeg .webp .wav .flac .mp3 .m4a .ogg .opus .aac".split())
SKIP = {".git", ".venv", ".venv-tools", "node_modules", "__pycache__", "secrets"}


def local(root, path):
    """Keep even directory junctions and links into other projects out of this catalog."""
    path = Path(os.path.abspath(root / path))
    parts = path.relative_to(root).parts
    cursor = root
    for part in parts:
        cursor /= part
        if part.lower() in SKIP or cursor.is_symlink() or cursor.is_junction():
            raise ValueError(f"Excluded or linked path: {cursor}")
    return path


def fingerprint(path):
    with path.open("rb") as stream:
        before = os.fstat(stream.fileno())
        digest = hashlib.file_digest(stream, "sha256").hexdigest()
    after = path.stat()
    if not os.path.samestat(before, after) or (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
        raise RuntimeError(f"Recording changed while scanning: {path}")
    return digest, after


def write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(uuid.uuid4().hex + ".pending")
    with tmp.open("x", encoding="utf-8", newline="\n") as stream:
        json.dump(data, stream, indent=2, ensure_ascii=False)
        stream.write("\n")
    tmp.replace(path)


def register(paths, retention, purpose, *, root=ROOT):
    """Each batch has its own receipt. Concurrent recording jobs never overwrite one another."""
    if retention not in ("temporary", "keep") or not purpose.strip() or not paths:
        raise ValueError("Specify recordings, retention and purpose")
    files = []
    for name in paths:
        path = local(root, name)
        if path.suffix.lower() not in EXPLICIT or not path.is_file():
            raise ValueError(f"Expected a local recording: {name}")
        digest, info = fingerprint(path)
        files.append(dict(path=path.relative_to(root).as_posix(), sha256=digest, bytes=info.st_size))
    now = datetime.now(timezone.utc)
    receipt = dict(registeredUTC=now.isoformat(), retention=retention, purpose=purpose, files=files)
    key = now.strftime("%Y%m%dT%H%M%S%fZ") + "-" + uuid.uuid4().hex + ".json"
    write_json(local(root, STORE / "labels" / key), receipt)


def candidates(root, extra):
    folders = [root]
    while folders:
        with os.scandir(folders.pop()) as entries:
            for entry in entries:
                if entry.is_dir(follow_symlinks=False):
                    if entry.name.lower() not in SKIP and not entry.is_junction():
                        folders.append(entry.path)
                    continue
                if os.path.splitext(entry.name)[1].lower() not in VIDEO and entry.name not in extra:
                    continue
                if entry.is_file(follow_symlinks=False):
                    info = entry.stat(follow_symlinks=False)
                    if not getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
                        yield Path(entry.path)


def evidence(root, files):
    """Exact paths and hashes in test receipts are clues. Absence does not prove safe removal."""
    refs = {}
    for path in sorted(local(root, "Docs/Testing").glob("*.json")):
        if path.name.endswith((".ledger-record.json", ".ledger-draft.json")):
            continue
        text = local(root, path).read_text(encoding="utf-8-sig")
        for key in set(re.findall(r'"([^"\r\n]+)"', text)):
            if key in files:
                refs.setdefault(key, set()).add(path.relative_to(root).as_posix())
    return refs


def retired_reviews(root, missing):
    """Count completed removals only for the exact temporary registration.

    Keep the original labels. A change in content, a later registration or a
    replacement at the same path must still be visible to the next review.
    """
    retired = {}
    for path in sorted(local(root, STORE / "retired").glob("*.json")):
        receipt = json.loads(local(root, path).read_bytes())
        if receipt.get("schema") != 1 or not receipt.get("completedUTC") or not receipt.get("purpose"):
            raise ValueError(f"Invalid review removal receipt: {path}")
        for item in receipt["files"]:
            key = item["path"], item["sha256"]
            registration = missing.get(key)
            if (registration and registration["retention"] == "temporary"
                    and registration["registeredUTC"] == item["registeredUTC"]
                    and not os.path.lexists(root / item["path"])):
                retired[key] = item["bytes"]
    return retired


def inventory(root=ROOT):
    store = local(root, STORE)
    labels = {}
    for path in sorted(local(root, STORE / "labels").glob("*.json")):
        label = json.loads(local(root, path).read_bytes())
        for item in label["files"]:
            labels[item["path"], item["sha256"]] = label
    extra = {Path(name).name for name, _ in labels if Path(name).suffix.lower() not in VIDEO}
    files, copies, physical, reports = [], {}, {}, {}
    for path in sorted(candidates(root, extra)):
        name = path.relative_to(root).as_posix()
        digest, info = fingerprint(path)
        label = labels.pop((name, digest), {})
        if not label and path.suffix.lower() not in VIDEO:
            continue
        identity = (info.st_dev, info.st_ino) if info.st_ino else name
        first = physical.setdefault(identity, name)
        same = copies.setdefault(digest, name)
        parts = path.relative_to(root).parts
        if parts[0] == "reports" and "media" in parts:
            reports.setdefault(digest, []).append(name)
        entry = dict(path=name, sha256=digest, bytes=info.st_size,
                     modifiedUTC=datetime.fromtimestamp(info.st_mtime, timezone.utc).isoformat(),
                     retention=label.get("retention", "unclassified"), purpose=label.get("purpose"),
                     registeredUTC=label.get("registeredUTC"), links=info.st_nlink)
        if name != first:
            entry["hardLinkTo"] = first
        if name != same:
            entry["identicalTo"] = same
        files.append(entry)

    # Treat matching originals conservatively too. A report may need them on its next rebuild.
    refs = evidence(root, {f[k] for f in files for k in ("path", "sha256")})
    for item in files:
        if item["sha256"] in reports:
            item["reportMedia"] = reports[item["sha256"]]
        matches = refs.get(item["path"], set()) | refs.get(item["sha256"], set())
        if matches:
            item["testReceipts"] = sorted(matches)
    summary = dict(paths=len(files), distinctContents=len(copies), distinctFiles=len(physical),
                   bytesCountingHardLinksOnce=sum(f["bytes"] for f in files if "hardLinkTo" not in f),
                   unclassified=sum(f["retention"] == "unclassified" for f in files),
                   temporary=sum(f["retention"] == "temporary" for f in files),
                   keep=sum(f["retention"] == "keep" for f in files))
    retired = retired_reviews(root, labels)
    data = dict(summary=summary, files=files,
                retiredReviews=dict(paths=len(retired), bytes=sum(retired.values())),
                missingOrReplaced=[dict(path=name, sha256=digest)
                                   for name, digest in sorted(labels) if (name, digest) not in retired])
    write_json(store / "inventory.json", data)
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    choice = parser.add_mutually_exclusive_group()
    choice.add_argument("--review", nargs="+", type=Path, help="Exact files made for temporary review")
    choice.add_argument("--keep", nargs="+", type=Path, help="Exact files to preserve")
    parser.add_argument("--purpose", help="Task, round and reason for this recording")
    args = parser.parse_args()
    paths = args.review or args.keep
    if bool(paths) != bool(args.purpose):
        parser.error("Use --purpose together with --review or --keep")
    if paths:
        register(paths, "temporary" if args.review else "keep", args.purpose)
    result = inventory()
    print(json.dumps(result["summary"]))
    print("Completed review removals:", json.dumps(result["retiredReviews"]))
    print("Missing or replaced:", len(result["missingOrReplaced"]))
    print(STORE / "inventory.json")


if __name__ == "__main__":
    main()
