# Carrier wings and the next hangar test

Round 386, December 12. Jake requested a session wrap. The source for rounds 288–385 reached <code>origin/main</code> in <code>ae6e36aaac</code>. The follow-up commit records the checkpoint and report. [Push and checks](../Testing/native-carrier-wings-publication.json) · [Exact round 385 checkpoint](../History/game-direction/20261212T215306Z.md) · [Archive hash](../History/game-direction/20261212T215306Z.json).

## Decision still open

Round 385 proposed a two-battle hangar test for Delta Tree and Glacier Tongue. Jake can approve or defer it. No implementation or test yet. Use isolated saves if approved. Start with two fighters. After one loss, park the damaged survivor in its own berth. Reload before repairs. Keep the empty berth, repair and rearm the survivor automatically, then launch only that fighter. Starting a fresh duel currently restores the wing.

[Report](http://127.0.0.1:8953/?agentreport=1&paseoAgent=75d49b37-c2d3-46e0-a76a-6cbe856b06fc) · [Last genuine answer](../../reports/game-direction/inbox/20261211T030358Z.json) chose both voices. Later direction came through chat. No answer to the hangar proposal.

## What Jake reviewed

Jake approved the round 383 fighter swarms and smoother turns in round 384. Each carrier starts with two fighters and can carry ten. Each fighter has its own conforming field, hull damage, 120 cannon rounds and four guided rounds. They bank around the other carrier and can engage nearby fighters. Returning survivors circle a busy gate. Airborne survivors regroup around a drifting carrier wreck. Each fighter loss leaves three painted sections. Campaign unlocks, replacements, persistent repairs and the separate art review remain open. [Flight checks](../Testing/native-carrier-fighter-swarm.json) · [Approval](../Testing/native-carrier-fighter-swarm-feedback.json) · [Editable sources](../Plans/ShipHulls/carrier-fighter-art-sources.json).

Both carrier wrecks keep seven painted sections after the fires cool. Jake accepted the breakup and engine-driven movement. Preserve 60 modular mounts in 30 mirrored pairs per ship, both fixed comparisons, 108% conforming fields and distinct impact effects. Smoke, heat and electrical arcs await separate review. [Carrier breakup](../Testing/native-carrier-wreckage.json) · [Helm](../Testing/native-carrier-combat-helm.json) · [Combat decisions](../../knowledge/combat-design.md).

Delta 5 and Glacier 6 have 19 offline lines each. Eager Delta and protective Glacier remember the encounter across views. I opens the intercom, J changes exterior channels, K visits the core and F opens the fitting table. First-contact recordings, their encounter cue and campaign skill modules remain open. Hold and Withdraw take priority. [Voices](../Testing/native-carrier-cast-intercom.json) · [Rooms](../Testing/native-carrier-intercom.json).

Preserve clean Glacier 269 and Delta 270, their editable studies 216 and 223, and all 60 gallery names. Keep Delta’s ten bow contacts on the original. Only the combat copy removes the sculpted bow pair. Hangars cover 21.1% and 22.2% of Delta’s and Glacier’s projected undersides. Preserve automatic crew travel, the focused pivot, independent camera angles, hull clearance and three-kilometre zoom. [Hangars](../Testing/native-carrier-hangars.json) · [Crew](../Testing/native-automatic-crew-walk-feedback.json) · [Controls](http://127.0.0.1:8953/carrier-controls.html).

## Checks and boundaries

The wrap rechecked twelve successful Windows reports, package and media hashes, local art records and both real journals. No fresh build or playthrough. The game and editor were closed. Both local services answered. Ordinary Windows 172 last ended in defeat, helm Hold, revision 151681, parent 151680. Check both journals before any authorized launch and never inject input.

The source push left 159 pre-existing local changes, including rounds 203–238. Keep them separate. The shared index was clear. No other session changes await Git after the handoff commit. Models, recordings, journals, inbox and build files stay local. The local startup checker still flags one missing Downloads guide in the older ship plan. [Decision history](../../reports/game-direction/DECISIONS.md).

The two fighter Studio jobs used 110 credits. Eight turret studies used 440. The ElevenLabs pass used 4,014. All approved batches are complete. No further spending, transfer, publication or deployment. Keep D&B paused and the business address private.

## Restart

[Copy the restart prompt](PROMPT_2026-12-12_carrier-wings.txt).

```text
Aquila Code Dark at D:/OtherProjects/AquilaCodeDark. Carrier session wrap, round 386.
Read AGENTS.md, Docs/TaskRoutes.md and Docs/Handoffs/HANDOFF_2026-11-15_game-direction.md in full.
Report http://127.0.0.1:8953/?agentreport=1&paseoAgent=75d49b37-c2d3-46e0-a76a-6cbe856b06fc (reports/game-direction/).
Last real inbox read was reports/game-direction/inbox/20261211T030358Z.json. Later direction came through chat.
Source reached origin/main in ae6e36aaac. Preserve 159 earlier local changes. Models, audio and Windows builds stay local.
Jake approved both fighter swarms and smoother turns. Twelve saved Windows checks passed. Game closed. Report 8953 and Research Console 8776 answered.
Next choice needs Jake’s approval. Test both carriers across two battles using separate saves, or defer.
Proposed only. Reload with one berth empty and one damaged fighter. Repair and rearm it automatically. Only that fighter launches again.
Preserve both real journals. Windows 172 last ended in defeat, helm Hold, revision 151681, parent 151680. Recheck before any authorized launch. Never inject input.
D&B paused. No further spend, transfer or publication authority.
Do not start any of this. Read, say where things stand, then wait.
```
