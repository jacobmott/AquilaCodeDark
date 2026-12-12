# Launcher 5.8.4 and 5.9.0 comparison

December 12, 2026 · Launcher 5.9.0 · CL 61469031 · [Build, plugin fingerprint and sources](VALIDATION_REPORT.md)

Both disposable hosts used the same empty project name, editor map, explicit plugins, Win64, NullRHI and tool search. The two descriptors differed only in engine association. No game modules or game assets were attached. The active project has no path back to 5.8.

The baseline used Launcher 5.8.4 CL 58902052, port 18954, Python 3.11.8. The paired host used Launcher 5.9.0 CL 61469031, port 18955, Python 3.13.17. The 5.9 Aquila editor on 18953 returned the same full registry and mounted plugin names as the paired 5.9 host. Seven additional reflected types came from the Aquila host.

The 5.8 host advertised no instance identity. Its launcher executable, PID, local socket, editor log and embedded version identified it. It logged the missing GameFeatureData scan rule twice. Its registry was readable. Treat Game Features behavior as untested. Different default dependencies also affect the comparison. A missing key may reflect a rename, plugin state or host condition.

## Measured differences

| Item | 5.8.4 | 5.9.0 | Added | Removed | Changed | Unchanged |
| --- | --- | --- | --- | --- | --- | --- |
| MCP entry points | 3 | 4 | 2 | 1 | 2 | 0 |
| Toolsets | 53 | 120 | 95 | 28 | 14 | 11 |
| Tools including annotations | 836 | 2357 | 2070 | 549 | 287 | 0 |
| Tools excluding annotations | 836 | 2357 | 2070 | 549 | 287 | 0 |
| Input schemas | 836 | 2357 | 2070 | 549 | 287 | 0 |
| Output schemas | 836 | 2357 | 2070 | 549 | 145 | 142 |
| Skill keys and instruction hashes | 20 | 85 | 65 | 0 | 9 | 11 |
| Public Python entries | 54833 | 65949 | 11299 | 183 | 159 | 54491 |
| Callable headers | 17576 | 21205 | 3661 | 32 | 80 | 17464 |
| Python scripts | 677 | 902 | 477 | 252 | 50 | 375 |
| Mounted plugin names | 277 | 316 | 44 | 5 | 0 | 272 |

The [per-name comparison](UE_5_8_TO_5_9_DIFF.json) records the exact key groups, changed tool fields, access modes and changed Python headers. Comparison uses exact keys. Tool comparisons include documentation and schema descriptions. A changed field alone does not prove a breaking change. Output comparisons treat two missing schemas as an unchanged omission. Static script comparisons use paths, imports, descriptions and declared signatures.

All 287 common tools have unknown 5.8 access. That registry omitted access annotations. In 5.9 these split into 11 execute, 150 read, 126 write. Permission changes cannot be inferred. Current access is in [the tool directory](MCP_TOOLS.md).

Of those 287 input schema changes, 81 remain after dropping descriptions, titles, defaults and additional-property rules. In 27 cases the set of required top-level arguments changed. Recheck the complete current schema even when the name is familiar.

## Consequences for Aquila

- Use the four current editor entry points. The baseline exposed one singular toolset description call. The new editor takes batches and supports per-tool schema lookup. Insights has its own interface.
- Native Python lookup and script execution are present in the 5.9 catalog. Stub search was unavailable here. Verify every operation against the connected build.
- Treat Python and MCP level loading as separate interfaces. Choose the explicit fail policy in both. See the [safe workflow](README.md).
- The older Launcher install lacked the standalone Insights MCP executable. No prior service schema was available to compare.
- [Epic’s release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes) document Python 3.13.17 and experimental Insights MCP. Local measurements establish the counts above.

Baseline mounted plugin fingerprint (SHA-256 of sorted names)

7d627368ac78911f799efe5ec0a872dcab379a317c88307452793c5253b07233
