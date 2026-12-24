# Applying Hypercho across Aquila

December 22, 2026 · [Prior pass](FEATURE_DIALS.md#game-wide-review) · [Windows results](../Testing/native-systems.json) · [Play controls](../../native/Aquila/README.md#play)

Round 139 introduced campaign cues. Round 140 followed player actions through the current native game. The unit of review is a player decision or movement. A change made in a shared view can reach several modes. Separate simulations may need different implementations.

## Where the pass reached

| Player action | Source and change | How to tell |
| --- | --- | --- |
| Choose a destination | [Core loop](https://hypercho.com/dictionary/games/core-loop) and [upgrade prerequisites](https://hypercho.com/dictionary/games/skill-tree). The galaxy reader, planet gate and station share the local fleet, supplies and next hull goal. | Inspect a new galaxy, then a home port short on crates and another short on supplies. A full yard should say so. Patrols retain their original information. |
| Prepare a ship | [Risk and reward](https://hypercho.com/dictionary/games/risk-reward). The loadout previews the entire revised price, remaining stock or shortfall, including two supplies per fighter pack. Cargo pods preview capacity. | Try adding and unloading a pod. The preview uses a copy of the current plan. Inspecting it spends nothing. |
| Expand the armada | [Diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui). Construction checks berth availability. Expansion previews the new bay count and the regional weapon unlock. Shifts show the local effect of arriving freight. | Compare the last shift of a delivery at low and high stock. The two reclaimed supplies only apply below eight. |
| Move resources between bases | The destination shows its own next hull. Freight previews four supplies delivered, two fuel, both inventories and the installed relay’s travel time. The recycler calls out a full buffer and paused production. | Compare the same shipment with and without a relay. Storing a relay affects future journeys. A full tank cannot keep producing behind the scenes. |
| Repair between waves | [Cooldown](https://hypercho.com/dictionary/games/cooldown). The same service check drives the lamps, inlay and actual order. It accounts for spares, damage and exact time left after the job. | At 600 ticks the order is too late. At 601 a valid job can finish. Skipping the break shows what is coming. |
| Extract while crews are out | [Telegraphing](https://hypercho.com/dictionary/games/telegraphing). Compare a recall now against the next scheduled gate. Applies to defended mining, one logging crew, two dropships, orbit and practice. | Check **before**, **as** and **after**. A lead predicts timing only. A ship can still be hit. The jump control names outstanding ships and warns about an undelivered shuttle load. |
| Trade or rescue | [HUD](https://hypercho.com/dictionary/games/hud) and risk previews. Contact choices account for available cargo space. Rescue separates air from pickup progress. Mine warnings distinguish shield, hull and lethal damage. | Check a full hold and an expired rescue. Compare the four-second jump against a short fuse. Voice timing and the hidden meeting controls stay intact. |
| Follow a call | [Spatial audio](https://hypercho.com/dictionary/games/spatial-audio) and [procedural audio](https://hypercho.com/dictionary/games/procedural-audio). A stereo cue signals relative direction. Escape and blast use different sounds. | Compare left and right, then departure and escape. A silent recording cannot establish either cue. |
| Watch speakers | [Inverse kinematics](https://hypercho.com/dictionary/games/inverse-kinematics), [anticipation](https://hypercho.com/dictionary/games/anticipation) and [follow-through](https://hypercho.com/dictionary/games/follow-through). Both holograms bend at the elbow, prepare a gesture and settle it as the speaker changes. | Check arm lengths at maximum reach and the quieter listener. The models and dialogue are unchanged. |
| Board on foot | [Input buffering](https://hypercho.com/dictionary/games/input-buffering). A slightly early F can wait up to 0.15 seconds for the predicted lift or parked shuttle entrance. | Approach, stop short, then turn away. Actual entry is required. A different entrance must never inherit the press. |
| Walk around a carrier | [Camera smoothing](https://hypercho.com/dictionary/games/camera-smoothing) and [elapsed time](https://hypercho.com/dictionary/games/delta-time). The boom pulls in immediately on obstruction and eases out over free space. | Strafe past a column and reverse. Zoom and aim remain direct. Reduced motion skips the extra easing. |
| Pilot or watch a shuttle | [Camera look-ahead](https://hypercho.com/dictionary/games/camera-look-ahead) and [swept collision](https://hypercho.com/dictionary/games/continuous-collision-detection). Taxi framing tracks actual travel. The hangar requests the door ahead of arrival and checks the last ascent sweep. | Stop a wing at an obstacle. The camera should stop anticipating forward travel. Survey turnaround shows remaining time. |
| Visit a shore or follow a robot | Ferry views lead the actual crossing, including island and return journeys. Robot sight turns toward an upcoming corner. | Watch a turn and return trip. Reduced motion removes the extra lead. Confined viewpoints still respect their existing limits. |
| Fight with a carrier | [Value hierarchy](https://hypercho.com/dictionary/games/value-hierarchy) and telegraphing. The simulator prioritizes active core failure over victory. Both bridges identify the struck side. Shield charge, blocked guns and watched fighter supplies use combat data. | Inspect both carriers after a breach, during a delayed breakup and while a shield is rebuilding. Stored charge can build at different rates under fire. |
| Fight with a wing | Echo mounts include the nose weapon’s shared lockout and remaining missiles. Empty, blocked, offline and still aiming have different consequences. The practice bridge also shows load state. | Fire from the nose and inspect another Echo launcher. A Pulse turret still has its own magazine. |
| Follow an impact or replay | [Trail renderers](https://hypercho.com/dictionary/games/trail-renderers), [composition](https://hypercho.com/dictionary/games/composition) and [impact effects](https://hypercho.com/dictionary/games/impact-effects). Redirected seekers get violet bands. Replay shots use an incoming trajectory or impact side. Reduced motion limits debris and automatic zoom. | Compare a decoy diversion with a real impact. A camera cut should hold its chosen angle. Battle data and replay storage remain authoritative. |
| Build robots and ammunition | Press lights follow real progress. The core and mill show time to handoff and what each ingredient would leave or lack. | Compare the two replacement recipes and the magazine. Interrupt a paid job and confirm the charge happens once. |
| Dispatch and open treasure | Shuttle offers show travel time. The vacuum kit distinguishes eligible materials from timber and previews the remaining balance. | Check the kit with only timber, then five eligible units. Stored wood stays visible. Its species still stays secret until opening. |

## What appeared in play

The [recording and check log](../Testing/native-systems.json) keeps the build, labels, inputs, output hashes and exact chapter times. The table above names situations worth checking. Only the following examples were seen in these recordings.

| Windows review still | Direct observation |
| --- | --- |
| [Two crews](http://127.0.0.1:8984/media/r140-fleet.png) | At frame 979 each ship held four logs. The lift forecast showed 19.7 seconds before wave three. Blue took off and Gold continued. At frames 1884, 1899 and 1914 the timing crossed from 0.5 seconds before wave four to level, then 0.5 seconds after. Gold escaped with 267 hull. Blue kept 300. All six guards fell. Twelve logs survived the return and reload. Opening revealed pine. The old guard caption still uses the plural at one. |
| [Workshop](http://127.0.0.1:8984/media/r140-shop.png) | The first magazine took two iron. After the loss the scout required two iron and one silica, leaving four iron and no silica. The cargo robot took those last four iron plus two copper. Both presses lit up as work advanced. Both robots returned. |
| [First trip](http://127.0.0.1:8984/media/r140-first.png) | Fighter repair preview at frame 1570 showed a cost of one pack, 20 seconds and a margin of 92.9 seconds. The plural needed correction. The recycler preview at frame 2652 showed 26 supplies after collection. Reload confirmed 26. Building the corvette left eighteen. |
| [Repeat trip](http://127.0.0.1:8984/media/r140-trip.png) | The same fighter repair showed one pack in the singular. The first fight again ended after 443 frames at 100 hull and 89.3 shield. |

The first trip and workshop used DT. DU fixed supply, crate and pack labels and made a positive repair margin below 0.1 seconds visible. The forest and repeat trip used DU. Both full trips shortened waits. Recordings are silent. Sound, camera comfort, manual controls, unfilmed views, extended play and Android remain open.

## What stayed in place

* Gravity, weapons, loot probabilities, hull prices, mission progression, dialogue length and save formats keep their existing rules. Guard target weights and speed experiments remain in practice. Existing orders reconstruct saved battles.
* The machine shop already limits a set of parts to one job and counts down delivery. The Memory Room already separates recorded, live and verified results. Existing navigation filters, sealed crates and the orbital survey already provide feedback for those decisions.
* No new camera shake, combat slowdown or automatic difficulty scaling. They could hide simultaneous events or change the outcome of a timed defense. Current work targets the native Windows game. Legacy standalone comparison builds, the browser reference, Android and future systems do not count as tested coverage.

## How to continue

For each player decision, include the [diegetic design check](../../knowledge/interface-direction.md#diegetic-design-check) in the [normal feature review](FEATURE_DIALS.md#game-wide-review).

Use the [shared rule](../../AGENTS.md#game-dev-dictionary). For each change identify the player action, consumers of the same state, existing behavior and conditions that must cancel it. Read matching live categories and entries. Use generic terms. Record which source supplied the idea, which values Aquila chose and which situations were observed. Recheck an old use of the same action when adding a new one.

For a future station, compare how long the same two ships take to field, then how much survives a harder landing. Preserve one baseline and vary one factor. The practice dials cover lift speed and wave pace. The [game dials](FEATURE_DIALS.md#game-dials-in-normal-play) added in round 141 cover the boarding buffer, camera recovery, ferry lead, directional cue volume and related input and presentation choices.

The [Knowledge Hub lookup card and exact attribution](FEATURE_DIALS.md#source-record) still match the live source checked for this pass. Dictionary entries describe techniques. The timing thresholds, balances and comparisons in this project are Aquila decisions.
