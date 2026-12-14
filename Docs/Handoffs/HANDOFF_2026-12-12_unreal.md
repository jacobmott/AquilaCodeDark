# Fighters and carrier shops

## Round 42 wrap, December 13, 2026 local

[Unreal report](http://127.0.0.1:8984/?agentreport=1&paseoAgent=eb5ffb62-2d1b-46da-844a-648f95a088e3) · [Source verification](../Testing/native-fighter-publication.json) · [Restart prompt](PROMPT_2026-12-13_fighters.txt) · [Exact round 41 checkpoint](../History/aquila-unreal/20261214T011914Z.md) · [Checksum](../History/aquila-unreal/20261214T011914Z.json).

The [last real inbox reply](../../reports/aquila-unreal/inbox/20261213T235857Z.json) approved a separate Windows copy. Jake then requested filming in chat with the game as it stood. Both requests are complete. Keep the [approved designs](../DECISIONS.md), seated pilots, open hangars and text on walls. The earlier question about a hidden shield view stays in history. No open report request. On submission read the newest real inbox file first. Never write one.

## Playable copies and evidence

- The [refined fighters](../Testing/native-fighter-finish.json) are in the [round 40 Windows game](../Testing/native-fighter-player.json). Local launchers <code>.runtime/fighters40/Delta.cmd</code> and <code>.runtime/fighters40/Glacier.cmd</code> start from copies of the original victories. Progress lives under <code>.runtime/fighters40/player/&lt;carrier&gt;/NextDuel/</code>. The [round 36 player](../Testing/native-shop-startup.json) and its progress stay separate. [Controls](../../native/Aquila/README.md#open-hangars-and-occupied-cockpits).
- Epic Launcher 5.9.0 CL 61469031. The 28 automated runs covered both walks, gallery entries, shop orders and restarts. All 22 comparable outcomes and 23 carrier files matched. The wrap rechecked existing logs, saves, 28 image comparisons, 165 game inputs and 1,560 local build assets. No launch during wrap. The build retains the earlier Fab dependency notice and automation logs contain Mass test name warnings. Manual controls, other PCs, performance and Android remain untested.
- [Highlights](http://127.0.0.1:8984/media/r41-Both.mp4) · [Delta Tree](http://127.0.0.1:8984/media/r41-Delta.mp4) · [Glacier Tongue](http://127.0.0.1:8984/media/r41-Glacier.mp4) · [Receipts](../Testing/native-fighter-movie.json). Normal shields, silent 1080p, 30 fixed steps per second, scripted damage and fivefold open space travel. The wrap rechecked every source frame and the playback copies. [Recording inventory](../../knowledge/storage.md#recordings) covers 15,436 paths, 15,401 temporary and 35 keep. Preserve the labels. Temporary grants no deletion authority.
- The wings change near 15 and 35 seconds in the highlights. Repair completion switches from older damaged pieces to the refined hull in one frame. The return camera briefly loses each fighter around 22 seconds in the full runs. The faint outline behind Glacier remains unexplained. Its shield uses the earlier hull at 108% scale. No comparison with shields hidden. [Surface study and flight observations](../../knowledge/architecture.md#fighter-surface-studies).

## Source and boundaries

Verified <code>43566e7cab</code> on <code>origin/main</code> for exactly 115 paths. This follow-up holds the handoff, prompt, archive, receipt, task row and local report update. Check the branch against its upstream on resume. Preserve all 159 prior changes, 12 tracked and 147 untracked. The hashes and publication checks stay under <code>.runtime/unreal-wrap42/</code>. No builds, art, inboxes, recordings or raw ledger records in Git. No deployment or backup.

All 47 tests passed in the project tools environment. Default Python lacked a dependency for one test. Six report scripts passed syntax checks. HTTP checks covered 276 media links and 33 video ranges. Paseo showed round 42 without a pending question. The tab disappeared before a separate browser playback check. Local video decoding passed. The startup checker flags one earlier missing download linked by the ship guide.

Aquila closed. Leave unrelated editor sessions alone. Both real journals still match revision 151681, parent 151680. Windows 172 ended in defeat, helm Hold. Use [Launcher 5.9 only](../AI/Unreal/README.md). Verify project, build and live schemas. Fail on unsaved changes. All approvals spent. No new work until Jake chooses.

## Restart prompt

```text
Aquila Code Dark at D:/OtherProjects/AquilaCodeDark. Unreal round 42. Fighter review wrapped.
Read AGENTS.md, Docs/TaskRoutes.md and Docs/Handoffs/HANDOFF_2026-12-12_unreal.md in full.
Report http://127.0.0.1:8984/?agentreport=1&paseoAgent=eb5ffb62-2d1b-46da-844a-648f95a088e3 (reports/aquila-unreal/).
Last real inbox read was reports/aquila-unreal/inbox/20261213T235857Z.json. Jake requested filming in chat.
Source 43566e7cab reached origin/main. Preserve 159 earlier changes. Keep builds, assets and recordings local.
Round 40 passed 28 automated Windows runs. Round 41 filmed both fighters with normal shields.
Manual controls, performance and Android untested. Aquila closed. No game job running.
Report 8984 and Research Console 8776 answered. No listener on 8953.
Epic Launcher 5.9 only. Recheck both real journals before each authorized launch. Never inject input. Preserve both original simulator wins.
Keep seated pilots, open hangars and wall lettering. AI core rooms deferred. D&B paused.
Jake chooses whether to stay paused or authorize one of these checks.
1. Compare the older damaged models with the refined fighters at repair completion.
2. Investigate the return camera losing each fighter.
3. Compare Glacier’s outline with shield glow on and off in an isolated copy.
No further launch, spend, generation, deletion, transfer, deployment or publication authority.
Do not start any of this. Read, say where things stand, then wait.
```
