"""Single 5.9 Launcher installation for Aquila, including standalone review runners."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
PROJECT = ROOT / "native/Aquila/Aquila.uproject"
VERSION = "5.9"
APP = "UE_" + VERSION
MANIFEST = Path(os.environ.get("ProgramData", "C:/ProgramData")) / "Epic/UnrealEngineLauncher/LauncherInstalled.dat"


def locate():
    # New Launcher installs may live under the Windows profile with no machine manifest.
    if sys.platform == "win32":
        import winreg
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Epic Games\Unreal Engine\Builds") as builds:
                return Path(winreg.QueryValueEx(builds, VERSION)[0]) / "Engine"
        except FileNotFoundError:
            pass
    if MANIFEST.is_file():
        entries = json.loads(MANIFEST.read_bytes())["InstallationList"]
        matches = [Path(e["InstallLocation"]) for e in entries if e["AppName"] == APP]
        if len(matches) > 1:
            raise RuntimeError(f"Multiple Launcher {VERSION} installations. Repair Epic's installation record.")
        if matches:
            return matches[0] / "Engine"
    return Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Epic Games" / APP / "Engine"


ENGINE = locate()


def check(engine=ENGINE, project=PROJECT):
    if json.loads(project.read_bytes()).get("EngineAssociation") != VERSION:
        raise RuntimeError(f"{project} must use Epic Launcher {VERSION}. Rebuild the review project.")
    for filename in ("Build/InstalledBuild.txt", "Build/Build.version", "Binaries/Win64/UnrealEditor.exe",
                     "Binaries/Win64/UnrealEditor-Cmd.exe", "Binaries/Win64/UnrealEditor.target",
                     "Build/BatchFiles/Build.bat", "Build/BatchFiles/RunUAT.bat",
                     "Plugins/Experimental/PythonScriptPlugin/PythonScriptPlugin.uplugin",
                     "Plugins/Experimental/ModelContextProtocol/ModelContextProtocol.uplugin",
                     "Plugins/Experimental/Toolsets/AllToolsets/AllToolsets.uplugin",
                     "Plugins/Experimental/Toolsets/EditorToolset/EditorToolset.uplugin"):
        if not (engine / filename).is_file():
            raise RuntimeError(f"Install or verify Unreal {VERSION} in Epic Games Launcher. Missing {engine / filename}")
    build = json.loads((engine / "Build/Build.version").read_bytes())
    editor = json.loads((engine / "Binaries/Win64/UnrealEditor.target").read_bytes())
    if (f"{build['MajorVersion']}.{build['MinorVersion']}" != VERSION
            or build["BranchName"] != "++UE5+Release-" + VERSION or build["Changelist"] <= 0
            or editor.get("BuildSettingsVersion") != "V8"
            or any(editor["Version"].get(k) != build[k] for k in
                   ("MajorVersion", "MinorVersion", "PatchVersion", "BranchName", "Changelist"))):
        raise RuntimeError(f"Expected matching Epic Launcher {VERSION} release and editor at {engine}")
    return dict(engine=str(engine), version=f"{VERSION}.{build['PatchVersion']}", changelist=build["Changelist"],
                insights=(engine / "Binaries/Win64/UnrealInsightsMCP.exe").is_file())


def check_package(launcher):
    # The bootstrap's version can differ from the actual game binary.
    if not Path(launcher).is_file():
        raise FileNotFoundError(launcher)
    binary = Path(launcher).parent / "Aquila/Binaries/Win64/Aquila.exe"
    if not binary.is_file():
        raise FileNotFoundError(binary)
    version = subprocess.check_output(
        ["pwsh", "-NoProfile", "-NonInteractive", "-Command",
         "$v=(Get-Item -LiteralPath $env:AQUILA_GAME_BINARY).VersionInfo; "
         '"$($v.ProductMajorPart).$($v.ProductMinorPart)"'],
        env={**os.environ, "AQUILA_GAME_BINARY": str(binary)}, text=True, creationflags=subprocess.CREATE_NO_WINDOW)
    if version.strip() != VERSION:
        raise RuntimeError(f"Repackage {binary} with Launcher {VERSION} before running it.")


def check_cook(log):
    # BuildCookRun can exit with success after substituting a default material.
    with Path(log).open(encoding="utf-8", errors="replace") as lines:
        for line in lines:
            if "Default Material will be used in game" in line or "first attempt crashed FXC" in line:
                raise RuntimeError(f"Shader compiler failure during cook. {line.strip()}")


def validate_result(path, exit_code):
    """A successful process alone can hide commandlet errors or unanswered dialogs."""
    if not path.is_file():
        raise RuntimeError(f"Editor exited with {exit_code} without writing {path}")
    result = json.loads(path.read_bytes())
    if (exit_code != 0 or result.get("exit_code") != exit_code or result.get("reason") != "ok"
            or result.get("log", {}).get("errors") != 0 or result.get("suppressed_dialogs")):
        raise RuntimeError(f"Review Unreal editor exit {exit_code} and result {path}")


def run_editor(project, arguments, *, output=None):
    """Bounded, unattended editor work. Never used for the interactive editor."""
    check(project=project)
    parent = ROOT / ".runtime/unreal-runs"
    parent.mkdir(parents=True, exist_ok=True)
    result = Path(tempfile.mkdtemp(dir=parent)) / "result.json"
    args = [ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe", project, *arguments,
            "-AgentMode", "-ExitTimeout=1800", "-NoProgressTimeout=420", f"-ResultFile={result}"]
    print(f"Unreal result: {result}", flush=True)
    proc = subprocess.run(list(map(str, args)), cwd=ROOT, stdout=output, stderr=subprocess.STDOUT,
                          creationflags=subprocess.CREATE_NO_WINDOW, timeout=1860)
    validate_result(result, proc.returncode)
    return result


if __name__ == "__main__":
    try:
        if sys.argv[1:2] == ["--headless"]:
            run_editor(PROJECT, sys.argv[2:])
        elif sys.argv[1:] == ["--insights"]:
            check()
            # Keep stdout exclusive to Epic's stdio server.
            sys.exit(subprocess.call([str(ENGINE / "Binaries/Win64/UnrealInsightsMCP.exe")]))
        else:
            print(json.dumps(check()))
    except (OSError, RuntimeError, KeyError, ValueError, subprocess.TimeoutExpired) as error:
        sys.exit(str(error))
