# Aquila on Unreal 5.9

Use the Epic Games Launcher build only. This checkout verified **5.9.0 CL 61469031** on December 12, 2026.
The [native guide](../../../native/Aquila/README.md) covers compilation and packaging. Use [verification](VALIDATION_REPORT.md) for evidence and limits.

## Before a level change

**Python can discard unsaved level edits by default on this build.** The editor MCP tool defaults to failing instead.
Specify the safe policy explicitly in both interfaces. If a load stops, keep the dirty packages and ask the owner how to proceed.

| Interface | Required setting for level loads |
| --- | --- |
| `EditorToolset.LevelToolset.LoadLevel` | `"unsavedChangesPolicy": "Fail"` |
| `unreal.LevelEditorSubsystem.load_level` | `unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.FAIL` |

## Connect to the intended editor

1. Run `pwsh -NoProfile -File scripts/native.ps1 -Action Check` in this repository. Verify Launcher 5.9, the editor receipt and project association. Never redirect this project to DuskForge.
2. Check for existing editor processes and unsaved work. For a new, authorized interactive session use `pwsh -NoProfile -File scripts/native.ps1 -Action Editor`. Automatic server startup stays off for this project.
3. Use the project client `aquila-editor` at `http://127.0.0.1:18953/mcp`. Keep the unauthenticated listener on loopback. Check the owning process. Require `unreal-mcp`, the expected editor PID, project file, installation directory, version and changelist. Stop on any mismatch. If a client hides metadata, run the local verification below.
4. Serialize calls to one editor. Reconnect after startup or tool registration changes. Keep other projects and simultaneous editors on their own ports. The separate `aquila-insights` stdio server is for trace analysis.

The project configurations live in `.codex/config.toml`, `.mcp.json` and `.cursor/mcp.json`. Preserve unrelated entries. Do not regenerate or overwrite client settings. Claude Code and Cursor must each have project approval before use.

## Discover only what the task needs

1. Read the current entry point schemas. In search mode, call `list_toolsets`, then `describe_toolsets` with `include_schemas: true` for relevant groups. Inspect specific operations through `describe_tools`. Dispatch through `call_tool`. Confirm access annotations. Discovery grants no execution authority.
2. Use `ToolsetRegistry.AgentSkillToolset.ListSkills` and pass exact live keys in `skillPaths` to `GetSkills`. Read relevant skills before unfamiliar work. Find source paths and triggers in [agent skills](AGENT_SKILLS.md).
3. Prefer native domain tools for supported editor operations. Use verified editor Python for batches, custom validation and uncovered options. Keep gameplay and performance-sensitive runtime work in C++. Keep editor tools out of shipping builds.
4. For Python, discover `editor_toolset.toolsets.python_scripting.PythonScriptingTools`. Call `read_me` once per conversation. Use `search_symbols` and `get_symbol` before `execute_python`. This installation exposes those four tools. It does not expose `grep_stubs`.

After resolving the symbols, use this read-only probe. Compare both paths and the reported version with the intended session.

```python
import sys
import unreal
{
    "python": sys.version,
    "engine": unreal.SystemLibrary.get_engine_version(),
    "project": unreal.Paths.convert_relative_path_to_full(unreal.Paths.get_project_file_path()),
    "engine_directory": unreal.Paths.convert_relative_path_to_full(unreal.Paths.engine_dir()),
    "symbols": len(dir(unreal)),
}
```

The final expression supplies the result. Printed output goes to the editor log. Use top-level imports, no star imports, and short calls. For dependent registered tools inside a script use `await call_tool(full_name, **arguments)` with verified names. Avoid blocking network or process calls in the editor.

## Editor and runtime boundaries

- Embedded Python is **3.13.17**. External helpers use **3.14**. Check extension compatibility before introducing packages. Use `isinstance` for reflected types. For PCG, resolve `PCGEditorSubsystem.execute_graph_instance` and its execution source before use.
- Use asset APIs, editor property setters and suitable transactions for interactive changes. Mark affected objects before edits. Check save results and read assets back. Never patch an asset binary. An unattended batch needs isolated inputs and outputs, clear ownership and permission for writes.
- Unattended editor jobs use `-AgentMode`, bounded waits and a fresh `-ResultFile`. Review the process code, reason, errors, suppressed dialogs, warnings and expected output. A successful cook can still substitute a material. Leave human play sessions interactive.
- Check both real journals before authorized launches. Use separate saves and never inject input. Access to performance, source control, asset download or test tools grants no permission to run them.

## Play and capture

Verified with the installed Launcher 5.9.0 editor. Start only an authorized isolated simulator session. Recheck both journals, port ownership and the editor identity above. Keep rendering enabled. No input injection. Use a separate user folder and simulator saves. Use <code>-AquilaMode=Simulator</code> and an absolute <code>-AquilaDuelDir</code> ending in <code>NextDuel</code>. To review an existing simulator checkpoint directly, add <code>-AquilaResumeWing=Delta</code> or <code>-AquilaResumeWing=Glacier</code>.

1. Discover the current schemas for <code>EditorToolset.EditorAppToolset</code> and <code>SceneCaptureToolset.SceneCaptureToolset</code>. Load the live Scene Capture Diagnostics skill. Reuse no earlier world or recording identifiers.
2. Check <code>IsPIERunning</code>. Leave an existing user session alone. For your own new session use <code>StartPIE</code> with <code>options.bSimulate=false</code>, <code>playMode=PlayMode_InEditorFloating</code> and <code>warmupSeconds=1.25</code> inside the options object. Confirm play started.
3. Use <code>ListWorlds</code>. Select the intended capturable PIE world. Pass its returned <code>world</code> object and <code>maxResolution</code> to <code>CaptureGameViewport</code>. Save the returned PNG image block. Check dimensions, warnings and HUD visibility. Metadata records request time. Use gameplay logs for exact events.
4. Check <code>ListViewportRecordings</code>. For a clip, pass <code>source=GameViewport</code>, the same world, frame rate, resolution and duration limit inside <code>StartViewportRecording</code> options. Use only its returned recording identifier with <code>StopViewportRecording</code>. The red border indicates recording. Check frame count, dropped frames, warnings and the finalized local MP4. Preserve its original timestamps.
5. Stop only your own play session with <code>StopPIE</code>. Verify it stopped. When closing an owned editor, keep <code>bDiscardUnsavedChanges=false</code> on <code>ExitEditor</code>. That ends the server. A later session-close request can race shutdown. Verify the process result and both journals.
6. [Register each recording](../../../knowledge/storage.md#recordings) using the returned filesystem path. Include rejected takes and report copies. Mark footage made for Jake to judge as temporary. Keep the capture receipt.

[Windows test and editor capture record](../../Testing/native-next-duel.json). Editor screenshots and video show the rendered view. The packaged checks independently verify persistence and launches.

## Look up and refresh

| Need | Local artifact |
| --- | --- |
| Search editor and Insights operations | [Tool directory](MCP_TOOLS.md) |
| Entry points, mounted plugins and tool groups | [Toolsets](MCP_TOOLSETS.json) |
| Input, available output and access metadata | [Schema fields](MCP_TOOLS.json) |
| Engine and project Python | [Script directory](PYTHON_SCRIPTS.md), [symbol index](PYTHON_API_INDEX.json) and [reflected properties](PYTHON_PROPERTIES.json) |
| Discovered skills and sources | [Skill directory](AGENT_SKILLS.md) |
| Historical comparison | [Matched editor results](UE_5_8_TO_5_9_DIFF.md) |
| Existing automation and replacement limits | [Workflow decisions](LEGACY_TOOL_REPLACEMENTS.md) |

The shared index retains schema structure and omits vendor descriptions. The complete local reference resides under
`.runtime/ue59-check/registry/local-reference/` on the audit machine. Use live discovery for the full current descriptions.
After an engine, plugin or project change, keep the current inventory until the new capture passes checks.
With the intended editor running, run `py -3.14 -B -X utf8 scripts/ship-art-review/unreal_catalog.py`.
The reader checks ownership and handshake, then saves responses to a new ignored directory. For a verified isolated copy, supply its exact project file with `--project`.
Review the error record, compare names and counts against the live registry, and repeat relevant skill, Python and Insights discovery. The reader refreshes raw editor responses only.
Keep raw data local. Refresh the reviewed manifests together and run the [validation checks](VALIDATION_REPORT.md) before relying on a new snapshot.
