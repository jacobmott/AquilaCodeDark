"""Read the running Aquila 5.9 editor registry. No startup, tool execution or project writes."""
import argparse
import importlib.util
import json
from pathlib import Path
import re
import subprocess
import tempfile

from aquila_engine import ENGINE, PROJECT, ROOT, check

PORT = 18953


def listener(port):
    # Query the local socket before talking to an unauthenticated editor.
    command = f"""$c = @(Get-NetTCPConnection -LocalPort {int(port)} -State Listen -ErrorAction Stop)
if ($c.Count -ne 1 -or $c[0].LocalAddress -ne '127.0.0.1') {{ throw 'Expected one loopback listener' }}
Get-Process -Id $c[0].OwningProcess | Select-Object Id,Path | ConvertTo-Json -Compress"""
    proc = json.loads(subprocess.check_output(
        ["pwsh", "-NoProfile", "-NonInteractive", "-Command", command], text=True))
    binary = Path(proc["Path"])
    if binary.parent != ENGINE / "Binaries/Win64" or binary.name not in ("UnrealEditor.exe", "UnrealEditor-Cmd.exe"):
        raise RuntimeError("This port does not belong to the expected Launcher editor.")
    return proc["Id"]


def verify_identity(hello, project, pid, build):
    meta = hello.get("_meta", {}).get("com.epicgames.unrealengine/instance", {})
    version = f"{build['version']}-{build['changelist']}"
    server = hello.get("serverInfo", {})
    if (server.get("name") != "unreal-mcp" or server.get("version") != version
            or meta.get("engineVersion") != version or meta.get("engineChangelist") != build["changelist"]
            or meta.get("processId") != pid or Path(meta.get("projectFile", "")).resolve() != project.resolve()
            or Path(meta.get("engineDirectory", "")).resolve() != Path(build["engine"]).resolve()):
        raise RuntimeError("Wrong or unverifiable editor instance. Check process, project and build.")


def engine_client(port):
    path = ENGINE / "Extras/AgentTools/mcp/mcp_smoke.py"
    spec = importlib.util.spec_from_file_location("epic_mcp", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.Client(f"http://127.0.0.1:{port}/mcp", timeout=45)


def save(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def read(client, name, arguments, path):
    result = client.call(name, arguments)
    save(path, result)
    text = "\n".join(part["text"] for part in result["content"] if part.get("type") == "text")
    if result.get("isError"):
        raise RuntimeError(f"{name} failed. See {path}")
    return text


def names_from_list(text):
    # Descriptions can contain additional bulleted lists and unqualified examples.
    names = re.findall(r"^- ([\w.]+\.\w+):", text, re.MULTILINE)
    if not names or len(set(names)) != len(names):
        raise ValueError("Empty or ambiguous toolset list. Inspect the raw response.")
    return sorted(names)


def collect(client, project, pid, build, folder):
    hello = client.initialize()
    verify_identity(hello, project, pid, build)
    save(folder / "initialize.json", hello)
    meta = client.tools()
    save(folder / "entry-points.json", meta)
    schemas = {item["name"]: item["inputSchema"] for item in meta}
    if "include_schemas" not in schemas["describe_toolsets"]["properties"]:
        raise RuntimeError("Unexpected tool discovery schema.")
    names = names_from_list(read(client, "list_toolsets", {}, folder / "list.json"))
    result = {}
    errors = {}
    for index in range(0, len(names), 4):
        batch = names[index:index + 4]
        args = {"toolset_names": batch, "include_schemas": True}
        try:
            data = json.loads(read(client, "describe_toolsets", args, folder / f"batch-{index:03}.json"))
            errors.update(data.get("errors", {}))
            result.update(data["toolsets"])
        except (ValueError, KeyError, RuntimeError, OSError) as exc:
            errors[batch[0]] = str(exc)
    save(folder / "errors.json", errors)
    save(folder / "toolsets.json", result)
    if errors or sorted(result) != names:
        raise RuntimeError("Partial registry. Inspect errors and batches before using it.")
    return len(names), sum(len(t["tools"]) for t in result.values())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", default=PROJECT, type=Path)
    options = parser.parse_args()
    project = options.project.resolve(strict=True)
    build = check(project=project)
    pid = listener(PORT)
    parent = ROOT / ".runtime/unreal-catalog"
    parent.mkdir(parents=True, exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix="editor-", dir=parent))
    print(folder, flush=True)
    client = engine_client(PORT)
    try:
        print("Toolsets and tools:", *collect(client, project, pid, build, folder))
    finally:
        client.close()


if __name__ == "__main__":
    main()
