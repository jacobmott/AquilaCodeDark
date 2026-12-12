"""Offline checks for 5.9 engine isolation, editor automation and discovery snapshots."""
import ast
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "scripts/ship-art-review"
DOCS = ROOT / "Docs/AI/Unreal"
sys.path.insert(0, str(TOOLS))
import aquila_engine as ue
import unreal_catalog as catalog


class CatalogTests(unittest.TestCase):
    def test_instance_identity(self):
        build = dict(version="5.9.0", changelist=1234, engine=str(ue.ENGINE))
        meta = dict(engineDirectory=build["engine"], projectFile=str(ue.PROJECT),
                    engineVersion="5.9.0-1234", engineChangelist=1234, processId=9)
        hello = dict(serverInfo=dict(name="unreal-mcp", version=meta["engineVersion"]),
                     _meta={"com.epicgames.unrealengine/instance": meta})
        catalog.verify_identity(hello, ue.PROJECT, 9, build)
        for field, value in (("engineChangelist", 0), ("engineVersion", "wrong"),
                             ("processId", 8), ("projectFile", "Other.uproject"), ("engineDirectory", ".")):
            before = meta[field]
            meta[field] = value
            with self.subTest(field=field), self.assertRaises(RuntimeError):
                catalog.verify_identity(hello, ue.PROJECT, 9, build)
            meta[field] = before
        with self.assertRaises(RuntimeError):
            catalog.verify_identity({}, ue.PROJECT, 9, build)

    def test_multiline_toolset_descriptions(self):
        sample = "- Editor.Tools: Graph description\n- Node: a node\n- example: pins\n- module.name.Tools: More"
        self.assertEqual(catalog.names_from_list(sample), ["Editor.Tools", "module.name.Tools"])
        for bad in ("", sample + "\n- Editor.Tools: duplicate"):
            with self.assertRaises(ValueError):
                catalog.names_from_list(bad)

    def test_result_checks(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "result.json"
            with self.assertRaises(RuntimeError):
                ue.validate_result(path, 0)
            good = dict(exit_code=0, reason="ok", log=dict(errors=0), suppressed_dialogs=[])
            path.write_text(json.dumps(good))
            ue.validate_result(path, 0)
            with self.assertRaises(RuntimeError):
                ue.validate_result(path, 3)
            for change in (dict(reason="timeout"), dict(log=dict(errors=1)), dict(exit_code=124),
                           dict(suppressed_dialogs=["unsaved work"])):
                path.write_text(json.dumps(good | change))
                with self.assertRaises(RuntimeError):
                    ue.validate_result(path, 0)

    def test_snapshot_integrity(self):
        sets = json.loads((DOCS / "MCP_TOOLSETS.json").read_bytes())
        registry = json.loads((DOCS / "MCP_TOOLS.json").read_bytes())
        self.assertEqual(sets["build"], registry["build"])
        self.assertTrue(sets["build"]["version"].startswith(ue.VERSION + "."))
        self.assertFalse(sets["errors"])
        tools = registry["tools"]
        names = [name for row in sets["toolsets"].values() for name in row["tools"]]
        self.assertEqual(sorted(names), sorted(tools))
        for name, data in tools.items():
            self.assertEqual(data["name"], name)
            self.assertIn("inputSchema", data)
            self.assertIn("accessMode", data["annotations"])
        self.assertEqual(sets["insightsToolsets"], {k: sorted(v) for k, v in registry["insights"].items()})
        policy = tools["EditorToolset.LevelToolset.LoadLevel"]["inputSchema"]["properties"]["unsavedChangesPolicy"]
        self.assertIn("Fail", policy["enum"])

    def test_importer_dependencies(self):
        index = json.loads((DOCS / "PYTHON_API_INDEX.json").read_bytes())
        for file in TOOLS.glob("*_import.py"):
            script = ast.parse(file.read_text(encoding="utf-8"))
            for node in ast.walk(script):
                if isinstance(node, (ast.Import, ast.ImportFrom)):
                    self.assertIn(node, script.body, file)
                    self.assertNotIn("*", [x.name for x in node.names])
                if isinstance(node, ast.Attribute):
                    path = ast.unparse(node)
                    if path.startswith("unreal.") and "(" not in path:
                        self.assertIn(path[7:], index["liveLookups"], file)
                if isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute):
                    if node.func.attr == "load_level":
                        self.assertTrue(any(kw.arg == "unsaved_changes_policy" and
                                            ast.unparse(kw.value) == "unreal.LevelEditorUnsavedChangesPolicy.FAIL"
                                            for kw in node.keywords), file)
            for node in ast.walk(script):
                if isinstance(node, ast.Expr) and isinstance(node.value, ast.Call):
                    self.assertNotEqual(getattr(node.value.func, "attr", ""), "save_loaded_asset", file)

    def test_reflected_properties(self):
        index = json.loads((DOCS / "PYTHON_API_INDEX.json").read_bytes())
        ref = index["reflectedProperties"]
        content = (DOCS / ref["file"]).read_bytes()
        self.assertEqual(hashlib.sha256(content).hexdigest(), ref["sha256"])
        properties = json.loads(content)
        self.assertEqual(properties["build"], index["build"])
        self.assertEqual(len(properties["reflected"]), ref["count"])
        self.assertFalse(index["reflected"].keys() & properties["reflected"].keys())
        self.assertTrue(all(entry[0] == "property" for entry in properties["reflected"].values()))


if __name__ == "__main__":
    unittest.main()
