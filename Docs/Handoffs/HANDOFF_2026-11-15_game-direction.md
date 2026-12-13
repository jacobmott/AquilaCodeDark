# Carrier wings and Next duel

## Latest game work in Unreal round 9

Jake [approved Next duel](../../reports/aquila-unreal/inbox/20261213T013026Z.json) in Unreal round 8 and chat. Both simulator carriers now keep the fighters that came home. Empty berths stay empty. Only the winner’s surviving fighters receive service and launch. Replay resets both sides. Twelve Windows runs covered two, one and no survivors, including restarts. [Unreal checkpoint](HANDOFF_2026-12-12_unreal.md) · [Tests and paths](../Testing/native-next-duel.json) · [Recording](http://127.0.0.1:8984/?agentreport=1&paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4) · [Prior checkpoint](../History/game-direction/20261213T015408Z.md) · [Archive hash](../History/game-direction/20261213T015408Z.json).

## Earlier controlled hangar test

Round 387, December 12, 2026. Jake [approved the two-battle test](../../reports/game-direction/inbox/20261213T003132Z.json) in round 386. Both carriers passed on Launcher 5.9.0 CL 61469031. [Local report](http://127.0.0.1:8953/?agentreport=1&paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4) · [Windows checks](../Testing/native-carrier-hangar-trial.json) · [Exact prior checkpoint](../History/game-direction/20261213T004446Z.md) · [Archive hash](../History/game-direction/20261213T004446Z.json).

Each carrier used a separate test save. A scripted hit after both fighters engaged set up the loss and damage. The survivor used the normal gate. After a fresh process reopened each pre-repair save, the correct berth was still empty. Delta Tree retained fighter two. Glacier Tongue retained fighter one. Each returned with 25% hull, 96 rounds and two guided rounds. Automatic service restored full hull in six seconds and 120 rounds plus four guided rounds in another four. Only the survivor launched. Battle two stopped at its first burst.

Four final Windows runs finished without warnings or errors. All 29 editor combat checks and 31 Python tests passed. The first package exposed four runtime material substitutions. Rebuilding those materials in an isolated copy cleared them. All 1,453 primary content files stayed unchanged. The test receipt records editor warnings and negative save checks. [How to watch or prepare another build](../../native/Aquila/README.md). Local launchers <code>.runtime/hangar386/Watch-Delta.cmd</code> and <code>Watch-Glacier.cmd</code> use the clean package. Keyboard controls untested. No injected input.

A fresh ordinary duel still restores its wing. Campaign support, acquisition and replacements require separate direction. No pending request. The test approval is spent.

## What Jake reviewed

Jake approved the round 383 fighter swarms and smoother turns in round 384. Each carrier starts with two fighters and can carry ten. Each fighter has its own conforming field, hull damage, 120 cannon rounds and four guided rounds. They bank around the other carrier and can engage nearby fighters. Returning survivors circle a busy gate. Airborne survivors regroup around a drifting carrier wreck. Each fighter loss leaves three painted sections. Campaign unlocks, replacements, campaign repairs and the separate art review remain open. [Flight checks](../Testing/native-carrier-fighter-swarm.json) · [Approval](../Testing/native-carrier-fighter-swarm-feedback.json) · [Editable sources](../Plans/ShipHulls/carrier-fighter-art-sources.json).

Both carrier wrecks keep seven painted sections after the fires cool. Jake accepted the breakup and engine-driven movement. Preserve 60 modular mounts in 30 mirrored pairs per ship, both fixed comparisons, 108% conforming fields and distinct impact effects. Smoke, heat and electrical arcs await separate review. [Carrier breakup](../Testing/native-carrier-wreckage.json) · [Helm](../Testing/native-carrier-combat-helm.json) · [Combat decisions](../../knowledge/combat-design.md).

Delta 5 and Glacier 6 have 19 offline lines each. Eager Delta and protective Glacier remember the encounter across views. I opens the intercom, J changes exterior channels, K visits the core and F opens the fitting table. First-contact recordings, their encounter cue and campaign skill modules remain open. Hold and Withdraw take priority. [Voices](../Testing/native-carrier-cast-intercom.json) · [Rooms](../Testing/native-carrier-intercom.json).

Preserve clean Glacier 269 and Delta 270, their editable studies 216 and 223, and all 60 gallery names. Keep Delta’s ten bow contacts on the original. Only the combat copy removes the sculpted bow pair. Hangars cover 21.1% and 22.2% of Delta’s and Glacier’s projected undersides. Preserve automatic crew travel, the focused pivot, independent camera angles, hull clearance and three-kilometre zoom. [Hangars](../Testing/native-carrier-hangars.json) · [Crew](../Testing/native-automatic-crew-walk-feedback.json) · [Controls](http://127.0.0.1:8953/carrier-controls.html).

## Checks and boundaries

Aquila game and editor closed. Both journals matched before and after every run. Ordinary Windows 172 last ended in defeat, helm Hold, revision 151681, parent 151680. Recheck both real journals before any authorized launch. Never inject input. Desktop shortcuts unchanged. Paseo displayed rounds 387 and 7 with no open question. Both pages and Research Console answered over HTTP. All twelve report images matched the restart captures.

Earlier carrier source reached <code>origin/main</code> in <code>ae6e36aaac</code>. [Push and checks](../Testing/native-carrier-wings-publication.json). This exercise remains local and unstaged. Preserve all 159 earlier changes and the shared index. The [test receipt](../Testing/native-carrier-hangar-trial.json) lists owned and mixed paths under <code>localWork</code>. Earlier versions of mixed files are in <code>.runtime/hangar386/before/</code>. Models, audio, real saves, inbox, media and Windows builds stay local. Startup checker still flags the earlier missing Downloads guide in the ship plan.

The two fighter Studio jobs used 110 credits. Eight turret studies used 440. The ElevenLabs pass used 4,014. All approved batches are complete. No further spending, generation, transfer, publication or deployment. Keep D&B paused and the business address private.

## Restart

```text
Aquila Code Dark at D:/OtherProjects/AquilaCodeDark. Carrier round 387 and Next duel in Unreal round 9.
Read AGENTS.md, Docs/TaskRoutes.md and Docs/Handoffs/HANDOFF_2026-11-15_game-direction.md in full.
For Next duel read Docs/Handoffs/HANDOFF_2026-12-12_unreal.md and Docs/Testing/native-next-duel.json.
Latest report http://127.0.0.1:8984/?agentreport=1&paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4 (reports/aquila-unreal/).
Last Unreal inbox read was reports/aquila-unreal/inbox/20261213T013026Z.json. Jake approved Next duel. Complete.
Twelve Windows runs covered both winners with two, one and zero survivors. Unreal recorded live play. Manual controls untested.
Report http://127.0.0.1:8953/?agentreport=1&paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4 (reports/game-direction/).
Last carrier inbox read was reports/game-direction/inbox/20261213T003132Z.json. Both passed the earlier controlled loss test.
Game and editor closed. Reports 8953 and 8984 and Research Console 8776 answered. Both real journals unchanged.
Recheck both journals before any authorized launch. Never inject input. Keep 159 earlier changes separate from the local, unstaged work.
See Docs/Testing/native-carrier-hangar-trial.json for paths and evidence. Campaign changes and replacements need separate direction.
D&B paused. No new spending, generation, transfer or publication authority.
Do not start any of this. Read, say where things stand, then wait.
```
