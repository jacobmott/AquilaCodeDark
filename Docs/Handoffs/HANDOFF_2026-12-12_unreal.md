# Unreal 5.9 and Tripo Studio H3.5

## Shared parts in both machine shops

Round 17, December 12 local. [Report and deliveries](http://127.0.0.1:8984/?agentreport=1&paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4) · [Earlier checkpoint](../History/aquila-unreal/20261213T035714Z.md) · [Hash](../History/aquila-unreal/20261213T035714Z.json). Jake approved the shared parts trial in chat after round 16. Last real inbox read [20261213T023326Z.json](../../reports/aquila-unreal/inbox/20261213T023326Z.json) covered the original fighter prototype only.

[Evidence and owned paths](../Testing/native-shared-parts.json) · [Controls](../../native/Aquila/README.md#one-set-of-parts-for-two-jobs) · [Save rules](../../knowledge/architecture.md#shared-shop-parts). Local shortcuts <code>.runtime/parts17/Delta.cmd</code> and <code>.runtime/parts17/Glacier.cmd</code> point to <code>.runtime/parts17/ready/Windows/</code>. Each first launch copies a verified win. Keep originals under <code>.runtime/shared-parts/</code> and all private player saves.

Both initial wins lacked a turret vacancy. The Windows comparison started Delta Tree with slot 59 open and Glacier Tongue with slot 60 open. Each duel cost its winner one fighter. All six branches passed. Each order used its carrier’s only set, resumed at two seconds in a fresh process and filled only the selected vacancy after 26 seconds. Saving kept both gaps and the parts. Delivery ends at deck dispatch. No freight lift or match changes.

Fixed a clipped count and a late sample in the restart test. Both crew routes and direct shop checks passed. All 32 editor combat and 44 Python checks passed. Clean Windows cook. Primary editor rebuilt. All 1,453 original assets unchanged. Automatic actions only. Manual input, shortcut clicks and Android untested. Both silent clips captured in Unreal 5.9 editor play from Windows job copies. Full decode, zero dropped frames. All 101 review files marked temporary. Paseo’s browser host was disconnected on open and retry. HTTP verified all twelve new files and sixteen earlier rounds. No open question.

Jake wants a later [art discussion](../../knowledge/game-direction.md#fighter-and-interior-art-review) covering both fighters, visible fittings and effects, hangars and machine shops. The AI core room is optional. No art pass approved.

Local and unstaged. Preserve all 247 starting paths, including the earlier 159. Earlier copies of mixed files under <code>.runtime/parts17/before/</code> and <code>.runtime/shop-choice16/before/</code>. Older backups listed in the archived checkpoint.

## Crew corridors and machine shops

Round 15. Jake liked the walks. Both [crew routes](../Testing/native-shop-route.json) pass through the airlock and up the gallery ramp. Delta Tree starts at Junction 01 and Glacier Tongue at the lift lobby. Each simulator layout moves one parked craft. The independent survey keeps its original stands. Earlier shortcuts under <code>.runtime/route15/</code> and <code>.runtime/shop13/</code> predate the second job. Preserve the [shop tests](../Testing/native-machine-shop.json), [prior checkpoint](../History/aquila-unreal/20261213T032751Z.md) and [hash](../History/aquila-unreal/20261213T032751Z.json).

## Recording inventory

Round 10, December 12 local time. Jake liked Next duel and asked in chat to track all recordings for later cleanup. [Recording rule and commands](../../knowledge/storage.md#recordings) · [Inventory checks and paths](../Testing/recording-inventory.json) · [Previous checkpoint](../History/aquila-unreal/20261213T021457Z.md) · [Archive hash](../History/aquila-unreal/20261213T021457Z.json).

Keep the receipt folder under <code>.runtime/recordings/labels/</code>. Refresh the inventory after recording and report builds. Three ship review scripts register their video exports automatically. Register native editor takes and report copies explicitly. Mark footage made for Jake to judge as temporary. Check original assets, links and evidence before any separately approved cleanup. No removal or transfer authorized.

The first scan covered 335 paths. Rounds 13, 15 and 17 marked every take, test view and report copy temporary. Preserve <code>.runtime/review-tracking-10/before/</code>.

## Next duel on Windows

Round 9. [Jake’s approval](../../reports/aquila-unreal/inbox/20261213T013026Z.json) · [Checks and saves](../Testing/native-next-duel.json) · [Player instructions](../../native/Aquila/README.md#next-duel-on-windows). Ordinary Next duel saves the winning wing before automatic service. The opponent starts with two fighters. Replay resets both wings. Draws cannot continue. The older launchers under <code>.runtime/duel8/</code> predate the shop.

## Earlier work

The [setup push](../Testing/unreal-tripo-publication.json) reached <code>origin/main</code> in <code>b9bc0e63ef</code>. The wrap followed in <code>ea35e29988</code>. Round 7 covered the [controlled hangar test](../Testing/native-carrier-hangar-trial.json). See the [carrier checkpoint and restart prompt](HANDOFF_2026-11-15_game-direction.md). Subsequent work stays local and unstaged. Preserve all 159 earlier paths and the shared index. Prior versions of mixed files are in <code>.runtime/duel8/before/</code>.

## Current setup

- [Aquila's editor workflow](../AI/Unreal/README.md) requires Epic Launcher 5.9 only. The installed editor and game receipts match 5.9.0 CL 61469031. DuskForge is separate. Claude already imports the approved shared rule.
- Verify the project, executable, PID and changelist before using editor MCP. Keep Aquila on loopback port 18953. Use the explicit fail policy when loading levels. Python defaults to discarding unsaved edits on this build.
- [Live discovery](../AI/Unreal/VALIDATION_REPORT.md) verified 120 toolsets, 2,357 operations and 85 skills. Embedded Python 3.13.17 exposes four bridge tools. Stub search is absent. Insights exposed 47 operations. No trace ran. Codex project settings and explicit discovery passed. Claude Code and Cursor reported pending project approvals.
- [Studio setup](../../knowledge/integrations.md#tripo-studio-h35) uses personal OAuth and H3.5 Preview. The local proposal defaults to detailed geometry up to five million triangles and 4K PBR textures. The four installed Tripo skill files matched the pinned revision. Git holds the pin, checksums and restore steps. Codex discovered 39 tools. All 32 offline examples matched saved schemas. No new generation, price check, credit use or upload.

## Checks at the earlier setup wrap

- [Build and tests](../Testing/unreal-59-tripo.json) include a clean Windows cook and 28 passing editor combat checks. Two logged network probes timed out. Epic Fab still logs a dependency warning. The archive at <code>.runtime/ue59-check/package/Windows/Aquila.exe</code> stayed local. Existing shortcuts still point to earlier builds. No new gameplay or rendering claim. Launcher lacks the Android target.
- Both existing fighters were imported on an isolated copy before the later script hardening. All ten importers passed static checks. The revised read-only runner loaded five helper modules and both fighter meshes. No later asset write test. All 27 repository Python tests passed at wrap. The paired older host lacked a Game Features scan rule. The startup checker still flags an unrelated missing concept generator download in the hull guide.
- The source commit passed the Git guard, whitespace check and hook. A private index isolated the session changes, including only our hunks in two shared notes. All 159 earlier paths remained local. The unabridged engine reference stays under <code>.runtime/ue59-check/registry/local-reference/</code>. Shared manifests preserve schema structure and omit vendor descriptions.

## Boundaries

Aquila's game and editor closed. Both journals unchanged. Windows 172 last ended in defeat, helm Hold, revision 151681, parent 151680. Recheck both before any authorized launch. Never inject input.

Shared parts, shop and crew walk approvals spent. Await direction before expanding it or changing matches. The prior wrap approval covered only those two commits. No further publication, spending, generation, transfers or deployment approved. Keep assets, recordings and builds local. D&B remains paused.
