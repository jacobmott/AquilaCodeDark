"""File-level compatibility checks only. No editor launch or real campaign reads."""
import ast
import json
from pathlib import Path
import sys
import tempfile
import tomllib
import unittest

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "scripts/ship-art-review"
sys.path.insert(0, str(TOOLS))
import aquila_engine as ue


class EngineTests(unittest.TestCase):
    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        self.engine = Path(td.name) / "Engine"
        self.build = dict(MajorVersion=5, MinorVersion=9, PatchVersion=1,
                          Changelist=12345, BranchName="++UE5+Release-5.9")
        for relative in ("Build/InstalledBuild.txt", "Binaries/Win64/UnrealEditor.exe",
                         "Binaries/Win64/UnrealEditor-Cmd.exe", "Build/BatchFiles/Build.bat",
                         "Build/BatchFiles/RunUAT.bat", "Plugins/Experimental/PythonScriptPlugin/PythonScriptPlugin.uplugin",
                         "Plugins/Experimental/ModelContextProtocol/ModelContextProtocol.uplugin",
                         "Plugins/Experimental/Toolsets/AllToolsets/AllToolsets.uplugin",
                         "Plugins/Experimental/Toolsets/EditorToolset/EditorToolset.uplugin"):
            path = self.engine / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.touch()
        self.write_version()

    def write_version(self):
        (self.engine/"Build/Build.version").write_text(json.dumps(self.build))
        (self.engine/"Binaries/Win64/UnrealEditor.target").write_text(
            json.dumps(dict(Version=self.build, BuildSettingsVersion="V8")))

    def test_launcher_patch(self):
        self.assertEqual(ue.check(self.engine)["version"], "5.9.1")

    def test_wrong_release(self):
        for minor in (8, 10):
            self.build.update(MinorVersion=minor, BranchName=f"++UE5+Release-5.{minor}")
            self.write_version()
            with self.assertRaises(RuntimeError):
                ue.check(self.engine)

    def test_source(self):
        self.build.update(Changelist=0, BranchName="UE5")
        self.write_version()
        with self.assertRaises(RuntimeError):
            ue.check(self.engine)

    def test_stale_editor(self):
        self.build["Changelist"] += 1
        (self.engine/"Build/Build.version").write_text(json.dumps(self.build))
        with self.assertRaises(RuntimeError):
            ue.check(self.engine)

    def test_missing_marker(self):
        (self.engine/"Build/InstalledBuild.txt").unlink()
        with self.assertRaises(RuntimeError):
            ue.check(self.engine)

    def test_success_with_fallback_material(self):
        log = self.engine / "cook.log"
        log.write_text("Success - 0 error(s), 0 warning(s)\nBUILD SUCCESSFUL\n")
        ue.check_cook(log)
        for warning in ("Failed to compile Material /Game/Test, Default Material will be used in game.",
                        "Cross-compiled shader to intermediate HLSL after first attempt crashed FXC"):
            log.write_text(warning + "\nBUILD SUCCESSFUL\n")
            with self.assertRaisesRegex(RuntimeError, "Shader compiler failure"):
                ue.check_cook(log)

    def test_stale_project(self):
        project = self.engine.parent / "Aquila.uproject"
        project.write_text('{"EngineAssociation":"5.8"}')
        with self.assertRaises(RuntimeError):
            ue.check(self.engine, project)

    def test_targets_and_plugins(self):
        for target in ("Aquila", "AquilaEditor"):
            rules = (ue.PROJECT.parent / f"Source/{target}.Target.cs").read_text()
            self.assertIn("BuildSettingsVersion.V8;", rules)
            self.assertIn("EngineIncludeOrderVersion.Unreal5_9;", rules)
        plugins = {p["Name"]: p for p in json.loads(ue.PROJECT.read_bytes())["Plugins"]}
        for name in ("PythonScriptPlugin", "ModelContextProtocol", "AllToolsets"):
            self.assertEqual(plugins[name]["TargetAllowList"], ["Editor"])
            self.assertTrue(plugins[name]["Enabled"])

    def test_project_clients(self):
        endpoint = "http://127.0.0.1:18953/mcp"
        clients = tomllib.loads((ROOT/".codex/config.toml").read_text())["mcp_servers"]
        self.assertEqual(clients["aquila-editor"]["url"], endpoint)
        self.assertEqual(clients["aquila-insights"]["cwd"], ".")
        self.assertEqual(clients["aquila-insights"]["args"][-1], "--insights")
        for file in (".mcp.json", ".cursor/mcp.json"):
            clients = json.loads((ROOT/file).read_bytes())["mcpServers"]
            self.assertEqual(clients["aquila-editor"]["url"], endpoint)
            self.assertEqual(clients["aquila-insights"]["args"][-1], "--insights")
        settings = (ue.PROJECT.parent/"Config/DefaultEditorPerProjectUserSettings.ini").read_text()
        self.assertIn("ServerPortNumber=18953", settings)
        self.assertIn("bAutoStartServer=False", settings)
        self.assertIn("-ModelContextProtocolPort=18953", (ROOT/"scripts/native.ps1").read_text())

    def test_importers(self):
        files = list(TOOLS.glob("*_import.py"))
        self.assertTrue(files)
        for path in files:
            with self.subTest(name=path.name):
                source = path.read_text(encoding="utf-8")
                ast.parse(source, filename=str(path), feature_version=(3, 13))
                self.assertNotIn("EditorAssetLibrary", source)
                self.assertIn("unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)", source)


if __name__ == "__main__":
    unittest.main()
