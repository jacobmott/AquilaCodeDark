# Fighters and carrier shops

## Round 41, December 13, 2026 local

[Unreal report](http://127.0.0.1:8984/?agentreport=1&paseoAgent=eb5ffb62-2d1b-46da-844a-648f95a088e3) · [40-second cut](http://127.0.0.1:8984/media/r41-Both.mp4) · [Delta Tree](http://127.0.0.1:8984/media/r41-Delta.mp4) · [Glacier Tongue](http://127.0.0.1:8984/media/r41-Glacier.mp4) · [Flight evidence](../Testing/native-fighter-movie.json) · [Architecture](../../knowledge/architecture.md#fighter-surface-studies). The [round 40 checkpoint](../History/aquila-unreal/20261214T004841Z.md) and [checksum](../History/aquila-unreal/20261214T004841Z.json) preserve the player tests and earlier decisions.

The [last real inbox reply](../../reports/aquila-unreal/inbox/20261213T235857Z.json) approved building and testing a separate Windows copy. Jake then asked in chat to play it and film it. Done with the normal effects. The question about hiding the shield stays in history. No comparison with effects disabled, no design changes and no pending question. Keep this report. On submission read the newest actual inbox file first, never write one.

## Player and recordings

- [Round 40 Windows game](../Testing/native-fighter-player.json) under <code>.runtime/fighters40/</code>. The local launchers <code>Delta.cmd</code> and <code>Glacier.cmd</code> start the crew walk from copies of the original wins. Normal progress stays in <code>player/&lt;carrier&gt;/NextDuel/</code>. See [controls](../../native/Aquila/README.md#open-hangars-and-occupied-cockpits). [Round 36](../Testing/native-shop-startup.json) and its progress remain separate.
- Epic Launcher 5.9.0 CL 61469031. Two automated simulator runs in the existing packaged game with separate saves. Both completed departure, return, reload, repair and second launch. Checkpoints match the prior 24 fps trials. Unreal wrote 1,688 consecutive frames for each side through <code>-DumpMovie</code> at 30 fixed steps per second. The exercise stages damage and advances open space travel at five times normal speed. Launch, approach and repairs run at normal speed. Interface hidden. Silent. No injected input. Manual controls, real-time performance, other PCs and Android untested.
- Each full flight lasts 56.27 seconds. The highlights take four segments from each with no retiming. Delta first, Glacier at 20 seconds. Watch the wings at 15 and 35 seconds. The damaged parts use older shapes until the refined hull returns in one frame. The full runs briefly lose the fighter around 22 seconds. The carrier blocks Delta, stars fill Glacier’s view. The faint blue outline behind Glacier remains unexplained. The shield still uses the older hull at 108% scale.

## Checks and ownership

Both real journals matched the earlier baseline before and after each launch. Windows 172 ended in defeat, helm Hold, revision 151681, parent 151680. Preserve both original simulator wins. Rechecked both players, 1,540 original assets, all 159 earlier local edits, 294 prior report media and inbox files and the shared index. No commit or push. HEAD and recorded origin/main remain <code>b00ae8aaf5</code>.

Local scripts, frames, logs and clips stay under <code>.runtime/film41/</code>. All three 1080p videos decoded locally. Asset Ledger captured all three. Report retained 40 earlier rounds. HTTP checks covered 276 media links, 33 video ranges, the six new files and 18 jump times. Paseo timed out opening a new tab twice. No tab appeared. The local inventory covers 15,436 paths including 3,376 new game frames, three clips and six report copies. 15,401 temporary and 35 keep. None missing or unclassified. No deletion.

Round 41 changes cover the movie receipt and three ignored local ledger records in <code>Docs/Testing/</code>, report builder, built page, architecture, backlog, root row, checkpoint and archive. Earlier unpublished work and question history stay intact. Startup check still flags an unrelated missing concept generator download in the hull guide.

## Stop boundary

Aquila and its editors closed. No Aquila job running. Leave unrelated editor sessions alone. Report 8984 and Research Console 8776 answered. Report 8953 had no listener. Recheck both real journals before each authorized launch. Never inject input. Use [Epic Launcher 5.9 only](../AI/Unreal/README.md). Verify project and live schemas. Fail on unsaved changes.

Keep seated pilots, open hangars and signs painted directly on walls. AI core rooms deferred. D&B paused. Jake chooses when to resume. Assets, recordings and builds stay local. No further launch, installation, spend, generation, deletion, transfer, deployment or publication authority.
