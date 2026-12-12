# Aquila editor audit

December 12, 2026. [Workflow](README.md) · [Paired editor comparison](UE_5_8_TO_5_9_DIFF.md) · [Earlier build and import checks](../../Testing/unreal-59-tripo.json)

## Identity

| Item | Verified value |
| --- | --- |
| Engine | Epic Launcher installed build 5.9.0, CL 61469031, branch `//UE5/Release-5.9` |
| Engine root | `%USERPROFILE%/Epic Games/UE_5.9/Engine` |
| Project | `D:/OtherProjects/AquilaCodeDark/native/Aquila/Aquila.uproject` |
| Audit host | Matching Aquila descriptor and C++ editor modules in `.runtime/ue59-check/integration/Aquila/` |
| Listener | `127.0.0.1:18953/mcp`, process 31632 during capture, closed afterward |
| Identity checks | Native `unreal-mcp` initialization matched the actual PID, editor directory, project file, version and changelist. Python confirmed project and engine. |
| Plugins | 969 installed descriptors found. Editor logged 316 mounted plugin names including ModelContextProtocol, AllToolsets, ToolsetRegistry, EditorToolset and PythonScriptPlugin. |
| Mounted name fingerprint | `9b3c0033c83445690b07d716c32eb549049896015fb6c07407d4fd10a08bafd7` |

The fingerprint hashes a sorted, unique, compact JSON array of the mounted names, encoded as UTF-8 with SHA-256. It detects differences in that name list. The changelist and live schemas cover separate questions. Mounted status does not prove a particular tool registered. [Explicit plugin declarations and complete mounted list](MCP_TOOLSETS.json).

## What ran

| Check | Result |
| --- | --- |
| Editor discovery | Four entry points. Requested 120 toolsets in 30 batches with schemas. Zero batch errors. All 2,357 full tool names unique. The independent reflected registry agreed on every group and count. |
| Access | 970 read, 1,297 write, 90 execute. All had input schemas and access annotations. Output schemas supplied for 1,692. The other 665 remain unspecified. |
| Agent skills | Retrieved instructions for all 85 returned keys. Recorded source paths, hints and instruction hashes. Eight more static definitions lacked matching public keys, including bases and tests. |
| Editor Python | Live read_me, search_symbols, 44 get_symbol lookups and a read-only execute_python probe. Embedded 3.13.17, 13,679 module names, 65,956 public entries including declared members. All direct Unreal references from ten importers resolved. |
| Asset inspection | Native GetAssetClass reported StaticMesh for the Delta fighter. A separate read-only commandlet loaded both carriers' existing fighter hulls and imported the five helper modules. |
| Headless mode | Aquila editor exited 0 with reason ok, zero errors, no suppressed dialogs and two warnings. One came from TextureGraph initialization and one from Epic's MCP licensing notice. The subsequent commandlet exited 0 with reason ok, zero errors or warnings and no suppressed dialogs. |
| Performance | Four PerfToolset groups containing 11 operations. Separate Insights MCP 1.7.6 returned four entry points, 11 groups and 47 trace operations. No trace opened or captured. |
| Project tests | 26 Python tests passed in the repository environment. New checks cover the handshake, multiline discovery, exit results, inventory consistency, importer dependencies and safe level loads. |
| Preservation | Both journal inventories matched before and after the editor sessions. Game closed. No input, gameplay test, asset edits, uploads, provider jobs, package installation or source control operations through MCP. |

The earlier migration built the editor and packaged Windows. This audit tested the revised unattended path with read-only operations. It did not rerun the asset-writing importers, generate a new package, test the desktop shortcuts, or run the game. No agent was asked to exercise every callable operation.

## Client and capability gaps

- Codex CLI resolved both project settings. The app server's workspace config read confirmed the same endpoint and Insights command. A separate discovery probe using these explicit project settings connected to both services. A bare, threadless status request returned no project entries. Check the active client's tools after reconnecting.
- Claude Code reported both project servers pending approval. Cursor reported both unapproved. No sign-in or trust setting changed. The active chat did not acquire the new native tools dynamically. The direct audit used Epic's installed MCP client.
- Search mode and explicit loopback startup were retained. No community bridge configured in Aquila. Inbound editor HTTP, outbound client features, separate Insights stdio, and the Assistant panel's ACP integrations have different roles. No Assistant-panel or outbound connection was tested.
- Python stub search was absent from this registry. No installed Sphinx build README or local generated module stub was found in the project locations checked. Use live reflection. No documentation dependencies installed.
- The editor mounted LoreCore and LoreSourceControl. No dedicated Lore-named MCP group appeared. Native source control helpers were visible. The Fab group appeared under the Fab plugin. No source control, account or catalog operation ran.
- The active Android installation still lacks the Launcher target. The repository startup checker also flags a pre-existing missing download in the ship hull guide, unrelated to this editor audit.

## Corrections to the supplied reference

The Python API and MCP do **not** share one default for loading levels. The installed header at `Engine/Source/Editor/LevelEditor/Public/LevelEditorSubsystem.h` and the live Python signature specify Discard. The MCP schema specifies Fail. No dirty-level experiment was necessary. [Both explicit settings](README.md#before-a-level-change).

The installed Python bridge lists four methods. The local tool schemas and engine Python module omit `grep_stubs`. The actual editor version resolves the older general scripting guide's Python version discrepancy. PCG symbol lookup returned `PCGEditorSubsystem.execute_graph_instance`. Its execution was outside this audit.

## Reproduce and interpret

Use [the read-only collection workflow](README.md#look-up-and-refresh). Run the following offline checks at the repository root.

```powershell
pwsh -NoProfile -File scripts/native.ps1 -Action Check
.venv-tools/Scripts/python.exe -B -X utf8 -m unittest discover -s scripts/tests -q
py -B scripts/check-startup-context.py --handoff Docs/Handoffs/HANDOFF_2026-12-12_unreal.md
```

Raw responses stay local under `.runtime/unreal-catalog/editor-ezce9ykl/`. The host logs, reflection, comparison hosts, Insights responses and readbacks stay under `.runtime/ue59-check/registry/`. These are machine-local receipts. Leave them out of shared prompts and Git.

The public inventory preserves tool names, input and output constraints, access annotations, reflected types and signatures.
Vendor descriptions and full skill instructions stay local. Use live schemas for descriptions. Property headers retain type information where available.
The wrap added a separate property file and a checksum test, bringing the repository suite to 27 tests.

The installed editor and its matching source headers establish build-specific facts. [Epic's MCP guide](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor) explains the editor transport. [Python with agents](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-python-with-ai-agents-in-unreal-engine) describes the bridge. [Release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes) cover the interpreter and Insights. The [general scripting guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python) and [Python reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/) can lag the live installation. [External agents](https://dev.epicgames.com/documentation/unreal-engine/run-external-ai-agents-in-the-unreal-assistant-panel-in-unreal-engine) describes ACP.
