# Aquila native Unreal · Session wrap

## Round 93 · Civilization checkpoint · December 19, 2026

[Round 92](../History/aquila-unreal/20261220T040621Z.md) · [Checksum](../History/aquila-unreal/20261220T040621Z.json) · [Civilizations](../Plans/PVE_EXTRACTION.md#civilizations-across-galaxies) · [Extraction](../Plans/PVE_EXTRACTION.md).

Jake chose civilizations in chat after round 91. The Milky Way has AI and digitized people. Another galaxy relies on living brains with minimal digital computing. A third merges minds with machines. Intelligence can differ even when hulls look alike. Psychic abilities and rescuing a navigator remain proposals. The player remains the ship’s AI core. No new playable civilizations.

Jake requested this wrap, commit and push after round 92. This checkpoint covers the design decision, plan, architecture note, report builder, question history, HTML, handoffs and three archived checkpoints. Round 93 verified over HTTP and in Paseo. No game changes, new launch or recording. No further publication authority. Keep all 159 earlier changes separate. The previous handoff <code>3d4884ca0b</code> and game source <code>852e939716</code> reached <code>origin/main</code>.

## Playable build · Round 88

[Checks](../Testing/native-walkers.json) · [Controls](../../native/Aquila/README.md#salt-reach-on-windows). Windows Start **Aquila – Extraction** uses <code>.runtime/arena67/buildAY/Windows/Aquila.exe</code>. Previous shortcut under <code>.runtime/arena67/round87-original.lnk</code>.

Press G above an ocean world. One fighter pack sends two rifle robots, two walkers and two gun drones. Follow the 8 m or 6.2 m walker with 7 or 8. Z siege, C assault, V flight, T auto. Each biped carries a scout. R recon, B recall, K one-way strike. WVE4 records up to 128 orders. Older trips keep their squads. Fixed roster, one shared site.

[Walkers](http://127.0.0.1:8984/media/r88-walkers.mp4) · [Station](http://127.0.0.1:8984/media/r88-station.mp4) · [Full trip](http://127.0.0.1:8984/media/r88-extraction.mp4). Silent automation, shortened extraction waits. Six survived with nine crates. Separate trip delivered eight. Two early test assumptions failed. Eight final Windows runs passed. Both journals and original victories unchanged. Verified 43 chapter jumps in Paseo.

## Previous trips

Jake wants a fresh [full playthrough](../Plans/PVE_EXTRACTION.md#repeat-the-playthrough) after every polish pass. Keep earlier comparisons. [Round 75](../Testing/native-orbital-scale.json) fixed shipyard scale and added a planetary horizon. [Round 73](../Testing/native-orbital-city.json) made the base interactive. [Round 72](../Testing/native-base-modules.json) added local production and faster freight. [Isolated save rules](../../knowledge/architecture.md#pve-extraction-on-windows). Older builds cannot use upgraded saves.

## Standing owner direction · December 17, 2026

Jake in chat after round 54. “No, no. What I'm saying is you don't you don't need to keep asking me. I approve. If you need to open the game and test something, go ahead.”

Standing approval for opening Aquila when needed for local tests. Do not ask per feature. This supersedes the earlier launch pause and per-feature limits. It does not start another task. An explicit read, report and wait remains a stop. No authority for spending, paid work, external generation, deletion, transfer, deployment, commits, pushes or publication. Keep assets, recordings and builds local.

Epic Games Launcher Unreal 5.9 only. Before each launch verify project, engine, build, both real journals and both original simulator wins. Use the guarded launcher and isolated saves. Never inject input. Refuse unsaved level changes explicitly. The live journal at revision 151681 links to 151680. The desktop journal is separate. Windows 172 ended in defeat with helm Hold. Keep the original victories intact.

## Earlier playable state and evidence

Windows Start **Aquila – Star Atlas** points to the guarded launcher with <code>.runtime/arena63/buildC/Windows/Aquila.exe</code>. Use the Extraction shortcut for current play. Older copies stay local. The simulator archive and cargo share an isolated personal profile. Leave the game closed until needed for an active request.

- [Rounds 43–47](../History/aquila-unreal/20261214T093409Z.md) and [48–50](../History/aquila-unreal/20261214T103108Z.md) cover the isolated fighter duel, loadouts, momentum, turret failures, shield impacts and hull damage.
- [Rounds 51–53](../History/aquila-unreal/20261217T061828Z.md) cover fighter and carrier cameras. A projected marker alone missed a black view. Inspect the ship and firing line.
- [Rounds 54–58](../History/aquila-unreal/20261217T092350Z.md) and [Enter Replay](../Testing/native-enter-replay.json) cover Movie Night, the Memory Room and free spectator movement. Checks compared outcomes across render intervals and restarts. The 100,000-record storage trial used synthetic records. Changing history requires a separate request.
- [Rounds 59–61](../History/aquila-unreal/20261218T045818Z.md) and [round 62](../Testing/native-treasure-reveal.json) cover the Treasure Room. Both DirectX 11 and 12 passed after fixing the graphics wait and checking projection clearance. Six grades, animated opening, rotating models and saved stock.
- [Round 63](../Testing/native-star-atlas.json) joins galaxy filters to system danger, planet travel, mining, local refits and contested salvage. All 12 automated Windows runs across three packages passed, including five on C. The 47.5-second tour delivered five crates. Raiders escaped with nine. Verified all 1,424 frames, the local video and 1,466 temporary files including report copies. The map is generated by sector. The route test sampled it.

Delivered crates and one-time claims survive quitting. Uncollected loot, local ore and refits last one session. Leaving orbit withdraws the fleet. Returning advances at most three minutes of missed salvage. Six specialties share existing hull models. Orbit combat runs separately and has no history recording. Guard against double claims across both dispatch routes.

Startup check still reports the unrelated missing concept generator download in the ship hull guide. Report local on port 8984. No game, build or recording job outstanding.

## Decisions and next choices

Harvested through December 19. See [decisions](../DECISIONS.md), [lessons](../../LESSONS.md), [architecture](../../knowledge/architecture.md#star-atlas-and-contested-orbits), [supply plan](../Plans/TREASURE_ROOM.md) and [backlog](../BACKLOG.md). No global memory edits. Preserve seated robot pilots, open hangars and wall lettering. Separate physical AI core room deferred. D&B paused. Earlier fighter repair comparison, return camera and Glacier outline remain open only if Jake requests one. [Round 42](../History/aquila-unreal/20261214T074641Z.md) preserves the earlier boundary. Do not resume work from historical approvals.

Last actual [inbox receipt](../../reports/aquila-unreal/inbox/20261213T235857Z.json). Later directions came through chat. Read the newest actual receipt after “submitted”. Never create one.

## Restart prompt

```text
Aquila Code Dark at D:/OtherProjects/AquilaCodeDark. Unreal round 93. Civilization checkpoint. Player is the AI core. Milky Way provisional. Last game build round 88.
Read AGENTS.md, Docs/TaskRoutes.md and Docs/Handoffs/HANDOFF_2026-12-12_unreal.md in full.
Report http://127.0.0.1:8984/?agentreport=1&paseoAgent=2765ab9c-492c-4afb-bd8e-a2b378ed7afd
Last real inbox read reports/aquila-unreal/inbox/20261213T235857Z.json. Chat chose digital, biological and cybernetic civilizations. No live question.
Windows Start Aquila – Extraction. Walker orders, scouts, older saves and full extraction checked. Game closed. No build or capture running.
Manual controls, audio, long runs and Android untested. Startup check still flags a missing download in the ship guide.
Epic Launcher 5.9 only. Check both journals and original wins before each launch. Never inject input.
Preserve 159 earlier changes. Keep builds, assets and recordings local. No new publication authority.
Jake wants a fresh full playthrough after every polish pass. Next choices remain open.
1. First contact between civilizations or walker roles before landing.
2. Persistent wrecks and regional refits.
3. A robot delivers ammunition from mill to fighter.
4. Replacement robot recipes and costs.
Do not start any of this. Read, say where things stand, then wait.
```
