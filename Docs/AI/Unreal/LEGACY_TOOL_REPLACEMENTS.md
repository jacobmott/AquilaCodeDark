# Which automation to use

December 12, 2026 · Launcher 5.9.0 · CL 61469031 · [Build and plugin fingerprint](VALIDATION_REPORT.md)

| Aquila work | Classification | Current workflow and limits |
| --- | --- | --- |
| Asset class, tags, dependencies and search | Native replacement candidate | Use the live AssetToolset for one-off inspections. GetAssetClass returned a StaticMesh for the existing Delta fighter. |
| Simple mesh, texture, audio or table import | Native replacement candidate | The relevant editor toolsets expose ImportFile. Inspect the specific schema. No production write test or parity result. |
| Carrier, fighter and turret importers | Complementary | All ten use EditorAssetSubsystem. Keep batch AssetImportTask and the importer-specific fitting, material, socket, collision and geometry checks. Native file import alone has no proven parity. |
| Material and mesh preparation | Complementary | Use verified editor tools for individual changes. Keep AquilaContent and the C++ generators for project-specific geometry, shader authoring and package saves. |
| Review builds and packaging | Complementary | The PowerShell wrapper and Python runners resolve the same Launcher install. UnrealBuildTool and AutomationTool still build and cook. Reject shader compiler crashes and default material substitution. |
| Unattended editor scripts and tests | Complementary | Shared agent-mode runner verifies a fresh result file, process status and dialogs. Preserve separate test exports, save checks and content readbacks. |
| Journal inventories, isolated test folders and provenance | Unique | Keep local before-and-after checks, receipt links and hashes. Staging a whole project for isolation does not permit modifying individual asset binaries. |
| Blender conversion, audio preparation and Studio proposals | Unique | Keep provider boundaries, local conversion and fitting records outside the editor. No provider execution follows from this audit. |
| Profiling | Needs further verification | Four PerfToolset groups and the separate Insights registry were available. Evaluate specific queries against an authorized trace before replacing any analysis. |
| Actor, level, graph, UI and test operations | Needs further verification | Check current skills and access modes. No live level change, UI input, destructive operation, source control action or game launch tested. |
| Game runtime and packaged checks | Unique | Keep C++ gameplay. Editor Python belongs to the editor. Do not enable shipping MCP or infer runtime availability from editor schemas. |

No custom integrations deleted. No replacement claim rests solely on a tool name.
Use [the project script list](PYTHON_SCRIPTS.md) to find the specific implementation and [safe workflow](README.md) before changing it.
