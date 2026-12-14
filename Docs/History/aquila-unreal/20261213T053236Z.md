# Carrier simulator and shared parts

## Round 18 wrap, December 12, 2026 local

All three shop choices passed on both Windows carriers. Jake asked to wrap, commit and push before any visual work. [Source verification](../Testing/native-shared-parts-publication.json) · [Restart prompt](PROMPT_2026-12-12_shared-parts.txt) · [Unreal report](http://127.0.0.1:8984/?agentreport=1&paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4) · [Exact round 17 checkpoint](../History/aquila-unreal/20261213T043614Z.md) · [Checksum](../History/aquila-unreal/20261213T043614Z.json).

Last real inbox read [20261213T023326Z.json](../../reports/aquila-unreal/inbox/20261213T023326Z.json) approved the fighter prototype only. Chat after rounds 14 and 16 approved both crew walks and the shared parts trial. Historical questions can lack an inbox answer. Follow the [decision log](../DECISIONS.md). No pending request or unused approval.

Jake wants a later [visual discussion](../../knowledge/game-direction.md#fighter-and-interior-art-review). Compare both fighters up close and in motion. Check silhouettes, visible fittings and where the effects appear. Review hangars and shops along the crew route. Consider the AI core room. No art pass started. Discuss or defer when Jake chooses. [Backlog](../BACKLOG.md).

## Current build and evidence

- [Windows controls](../../native/Aquila/README.md#one-set-of-parts-for-two-jobs) · [Save rules](../../knowledge/architecture.md#shared-shop-parts) · [Six comparisons](../Testing/native-shared-parts.json). Local launchers <code>.runtime/parts17/Delta.cmd</code> and <code>.runtime/parts17/Glacier.cmd</code> use <code>.runtime/parts17/ready/Windows/Aquila.exe</code>. Each first visit copies a verified win. Keep originals and private player saves under <code>.runtime/shared-parts/</code>. Earlier launchers predate these choices.
- Each carrier has one parts set across three duels, even if the winner changes. Both initial wins lacked a turret vacancy. For the comparison, Delta Tree started with slot 59 empty and Glacier Tongue with slot 60 empty. Each lost a fighter during play. Delta lost berth two and Glacier lost berth one. Compare separate copies of each win.
- Order a fighter, order a turret or keep the parts. Both orders resumed at two seconds in fresh processes. Each charged once and filled only its selected gap after 26 seconds. Saving kept both gaps and the parts. Dispatch ends on deck. No freight lift, match inventory or price decision.
- [Two-battle exercise](../Testing/native-carrier-hangar-trial.json) · [Next duel](../Testing/native-next-duel.json) · [Shop prototype](../Testing/native-machine-shop.json) · [Connected walks](../Testing/native-shop-route.json). The first exercise forced a loss. Ordinary duels use actual survivors. Only the winning wing receives automatic service. Replay resets both sides. Crew routes use the airlock and gallery ramp. Each simulator moved one parked craft. The separate survey kept its stands.
- Round 17 rebuilt the primary editor and cooked Windows cleanly in isolation. All 1,453 original assets matched. All 32 combat checks passed. Two logged warnings from a network timeout and rejected saves. Direct shop checks and both crew routes passed. Both silent editor captures decoded fully without dropped frames. Manual input, shortcut clicks and Android remain untested.
- Wrap rechecked the packaged binary, source, logs, six saved choices, captures and journals without launching. All 44 tests passed again with <code>.venv-tools/Scripts/python.exe -B -X utf8 -m unittest discover -s scripts/tests</code>. System Python lacks a test dependency. [Lessons through round 17](../../LESSONS.md) cover timing, restarts, room fit and capture. Read saved time before the scene settles.

## Tools and local files

Use [Epic Launcher 5.9 only](../AI/Unreal/README.md), 5.9.0 CL 61469031 at verification. DuskForge is separate. Verify editor identity, project, build and live schemas. Use loopback port 18953. Explicitly fail on unsaved level changes. The Python default discards them. [Discovery and limits](../AI/Unreal/VALIDATION_REPORT.md) · [Setup push](../Testing/unreal-tripo-publication.json). Claude Code and Cursor approvals were pending at setup. [Tripo Studio H3.5](../../knowledge/integrations.md#tripo-studio-h35) used personal OAuth and offline schema checks. No new provider generation.

[Recording rule](../../knowledge/storage.md#recordings) · [Inventory test](../Testing/recording-inventory.json). Track every take and playback copy. Keep <code>.runtime/recordings/labels/</code>. Inventory at wrap covered 677 paths, 642 temporary and 35 keep. None missing or unclassified. Temporary does not authorize deletion.

## Publication and boundaries

Verified <code>fee77f65e0</code> on <code>origin/main</code> for 102 paths. This follow-up contains the wrap. Check the branch against the remote on resume. Earlier receipts describe local state at each test. Six shared files contributed only this session’s changes. Preserve all 159 earlier paths, 12 tracked and 147 untracked. Full list under <code>.runtime/unreal-wrap18/remaining-local-changes.txt</code>. No assets, inboxes, recordings or builds in Git.

Aquila game and editors closed. No game jobs or monitors left. Both real journals unchanged. Windows 172 ended in defeat, helm Hold, revision 151681, parent 151680. Recheck both before any authorized launch. Never inject input.

HTTP checks reached both reports and Research Console on 8984, 8953 and 8776. Paseo showed round 18 with no open question. The startup checker still flags an unrelated missing concept generator download linked from the hull guide.

All implementation and publication approvals spent. No further spend, generation, cleanup, transfers, publication or deployment. D&B remains paused.
