# Game techniques and practice dials for Aquila

December 22, 2026 · [Round 137](http://127.0.0.1:8984/) · [Try the timing drill](http://127.0.0.1:8984/media/salt-reach/index.html) · [Panel source](../../reports/aquila-unreal/timing/) · [Windows baseline](../Testing/native-forest-fleet.json)

## Game-wide review

When a feature changes how forces act, check [standing orders](../../knowledge/game-direction.md#standing-orders) at design and review. What should the AI core be able to set? Trace [giving the order through play](../../knowledge/game-direction.md#giving-orders-through-play) from the player’s action to the world’s response and the later behavior in the field. Can the player see the tradeoff and let the order stand? Separate player choices from developer tuning.

Apply the [shared feature question](../../AGENTS.md#game-features) and [diegetic design check](../../knowledge/interface-direction.md#diegetic-design-check) at design and review. If the player needs information, add one line to the existing review. Name the world cue, the HUD fallback or why none is needed, and the test with its result or remaining gap.

Jake clarified the scope after round 138. Use Hypercho throughout Aquila, including older systems and new work. Start with what the player needs to see, hear or do. Follow the problem through every relevant mode. Practice is a place to compare settings. Live play should benefit even when no panel is open.

Before design or code, check the matching live category and relevant entries with generic terms. Look for an existing implementation first. Apply the technique at the shared source of the action or its presentation where practical. For a meaningful tuning choice, note what a dial would control and when it takes effect. Compare the same action before and after, including nearby modes. Record the change or why the existing behavior fits. Keep source guidance, local choices, rendered observations and hands-on results distinct.

[Crew recall](PVE_EXTRACTION.md#crew-recall) uses the existing buffer, practice window and lift speed. Read acceptance and motion from the landing itself. Retain the four-second prompt where manual recall still works. For [committed extractions](../../knowledge/game-direction.md#extraction-commitments), check that no control, tuning change, camera switch or reload can alter a launched plan. Keep practice independent. Compare the [browser exercise](PVE_EXTRACTION.md#before-launch) with the [Windows contract](PVE_EXTRACTION.md#kestrel-in-unreal).

## Game dials in normal play

Round 141 adds fifty controls in nine groups. The original ten [Forest Practice dials](#windows-forest-defense) remain independent. [Windows controls](../../native/Aquila/README.md#game-dials-on-windows) · [Local evidence](../Testing/native-live-dials.json).

Round 144 adds **Welding sparks** for 51 live controls. Adjust the shipbuilder’s flare and spark count from 0 to 100% in 5% steps. Existing setups start at 100%. Reduced motion suppresses the effect. Prices, pickup and construction speed stay fixed. [Shipbuilder checks](../Testing/native-shipbuilder.json).

Round 145 adds **Ship flyby** in Travel, bringing the total to 52. Choose 5–15 seconds in one-second steps. Default 8. Progress stays continuous during changes. Reduced motion holds the outside view. Round 147 uses this same dial for all five automatic shipyard orbits. Older 50-row and 51-row setups receive defaults for the missing controls. [Full-size shipyard](PVE_EXTRACTION.md#full-size-ships-at-the-counter).

Use **F10** or **Insert**. The game keeps running. **Q** compares one row, **End** compares all 52, **Shift + number** stores the live setup. A row's handle keeps the trial setting even when the value shown switches to its default. Changing a dial resumes live settings. Guard targeting, firing speed, pickup deadlines and wave pace stay in practice. Personal preferences never reroll loot or change saved combat statistics.

| Group | What can change | When to compare |
| --- | --- | --- |
| Extraction · 6 | Gate warning, early recall, ground impacts, off-screen threat radius, climb framing and free look | In a campaign forest or mine, try 12 seconds for the warning. The gate and crew clock use the same lead. Early orders apply on the next press. Practice uses its own warning, order buffer and impact setting. |
| Orbit · 4 | Wave warning, reload preview, gun marker size and jump columns | Follow an orbital fight, then a quiet break. The diamond only closes when the weapon is ready. |
| Stations · 6 | Inspection glint, chart arrival time, core pulse, press lights, cargo shuttle easing and welding sparks | Watch a recipe progress or follow the dispatch shuttle. Quantities and arrival deadlines stay fixed. |
| Movement · 6 | Boarding buffer, camera recovery, robot corner preview and gaze response, mouse sensitivity and zoom step | Press F on approach or walk past a column. A queued order still needs the original entrance. |
| Travel · 6 | Taxi lead and response, ferry lead, fighter escort framing, deck travel and shipyard flyby | Compare the two ferry directions, a hangar turn and the manual fighter view. The extra fighter lead starts at zero. |
| Combat · 6 | Impact size, spark travel, fighter gun glow, turret reload lights, flight path width and bridge hit duration | Watch a close hit and an arena overview with paths shown. Damage stays unchanged. |
| Replay · 6 | Fighter and carrier camera holds, close pass lead, incoming fire lead, blast delay and camera travel | Use Movie Night in live or recorded combat. Lost subjects and emergencies can force an earlier cut. |
| Signals · 6 | Beacon and mine volumes, stereo width, alarm pitch, low-air warning and meeting voices | Listen to the next beep, compare both sides and set the voice level before hailing. |
| Contact · 6 | Gesture size, anticipation, hand settling, speech movement, listener dimming and reply camera lead | Choose before a voiced meeting. The panel closes during the call. Speech length stays unchanged. |

The [main rows](../../native/Aquila/Source/Aquila/AquilaTuneRows.inl) include [movement](../../native/Aquila/Source/Aquila/AquilaTuneTravel.inl), [combat](../../native/Aquila/Source/Aquila/AquilaTuneCombat.inl) and [contact](../../native/Aquila/Source/Aquila/AquilaTuneContact.inl). Each row defines the stable key, effect, units, bounds, step and original value. The [controller](../../native/Aquila/Source/Aquila/AquilaTuneController.cpp) shares one [bank](../../native/Aquila/Source/Aquila/AquilaTune.cpp) across modes. Reduced motion takes priority over extra movement. A personal setup affects only scenes that use the selected technique.

The [lookup card and its limits](#source-record) were checked again with the same OpenAI binding. Live categories included game feel, gameplay systems, game design, engine architecture, HUD, camera, animation, art direction, effects and audio. Relevant examples include [telegraphing](https://hypercho.com/dictionary/games/telegraphing), [input buffering](https://hypercho.com/dictionary/games/input-buffering), [camera smoothing](https://hypercho.com/dictionary/games/camera-smoothing) and [spatial audio](https://hypercho.com/dictionary/games/spatial-audio). The dictionary supplies technique ideas. The Combat Duel Lab informed comparison and preset controls. The actual ranges and their connections to live play are Aquila choices.

### Round 140 across player actions

The [coverage review](HYPERCHO_COVERAGE.md) follows 18 actions through current Windows play. Use it to find related modes before adding a control, cue or camera adjustment. Each row pairs a change with a way to judge it. The [Windows record](../Testing/native-systems.json) distinguishes scenes captured during play from automated checks and unobserved behavior.

### Round 139 in normal play

Checked ten live categories, including game feel, AI, animation, interface, effects and audio. The links below identify the dictionary techniques. The timing, controls and scoring weights are local design choices. Similar behavior that predates the lookup is listed separately.

| Player problem | Technique applied | How to judge it |
| --- | --- | --- |
| Miss the next attack while following a tool | [Telegraphing](https://hypercho.com/dictionary/games/telegraphing) and [off-screen indicators](https://hypercho.com/dictionary/games/off-screen-indicators) in [harvest views](../../native/Aquila/Source/Aquila/AquilaForester.cpp) | Watch for the three-second gate countdown in defended forests and mines. An arrow points toward a threatened ship outside the view. A nearby attacker means risk. A registered hit changes the message. |
| Two pads compete for attention | [Utility AI](https://hypercho.com/dictionary/games/utility-ai) applied to warning selection | Active hits take precedence. Proximity, damage and stowed loads rank the rest. Follow a saw, then return to the pads. The prompt should clear once the danger is visible or the ship is safe. Guard target changes stay in practice because old saves replay combat from orders. |
| A recall arrives a fraction early | [Input buffering](https://hypercho.com/dictionary/games/input-buffering) using the [landing clock](../../native/Aquila/Source/Aquila/AquilaAtlasCampaign.cpp) | J and N can hold an order for six simulation ticks before a legal pickup. Only a completed recall enters the save. Check both ships, an unqueued mine trip and a loss on the pickup tick. Buying supplies, jumping and sending another load stay explicit. |
| Hard to tell what took a hit | [Impact effects](https://hypercho.com/dictionary/games/impact-effects) in [ground defense](../../native/Aquila/Source/Aquila/AquilaStronghold.h), [orbital combat](../../native/Aquila/Source/Aquila/AquilaOrbitStage.cpp), [carrier stores](../../native/Aquila/Source/Aquila/AquilaCarrierStoresVisuals.cpp) and [ship duels](../../native/Aquila/Source/Aquila/AquilaCombatVisuals.cpp) | Compare wood chips and hull sparks. Orbital patrols share the raid’s shield ripples and hull spray. Glancing armor sparks run along the plate. Preserve reduced motion. |
| Selected ship vanishes during departure | [Camera look-ahead](https://hypercho.com/dictionary/games/camera-look-ahead) on [mine and logging departures](../../native/Aquila/Source/Aquila/AquilaLandingViews.cpp) | Follow the selected ship into its climb. Leave the wide view available to watch the crew staying behind. |
| Cannot tell if a gun can fire | [Cooldown](https://hypercho.com/dictionary/games/cooldown) and [anticipation](https://hypercho.com/dictionary/games/anticipation) | A diamond closes at the end of orbital reload. Fighter ports brighten before a new burst. Three strips track loaded arena turrets, including the shared Echo lockout. Readiness does not promise a shot or a hit. |
| A wave arrives while servicing a ship | [Diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) on the [orbital console](../../native/Aquila/Source/Aquila/AquilaAtlasDocks.cpp) | Count the pairs of amber chevrons beside the wave clock over the last five seconds. The camera stays free. |
| Hard to judge what a choice leaves in reserve | [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) in the [shipyard](../../native/Aquila/Source/Aquila/AquilaAtlasBerths.cpp) | Inspect a hull before ordering. Construction shows stock left after buying or the shortfall. Prices and deductions are unchanged. |
| Waiting for a delivery or a shuttle | [Diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) and [easing](https://hypercho.com/dictionary/games/easing-curves) in the [workshop](../../native/Aquila/Source/Aquila/AquilaShopInstruments.cpp) and [Treasure Room](../../native/Aquila/Source/Aquila/AquilaTreasureManifest.cpp) | The workshop highlights the active progress segment and counts down to handoff. The shuttle eases into each stop. Its display counts down the current phase. Delivery deadlines and rewards stay fixed. |

### What the Windows recordings show

In [round 139](../Testing/native-techniques.json), the third-wave warning stayed on screen as the view changed from the road to Gold’s ramp. The two ships returned four and eight logs. In orbit, small diamonds appeared next to the health bars at 0:34. At 1:37 the corvette showed eight supplies to build and eighteen left. The [earlier trip](../Testing/native-forest-fleet.json) showed eight to build and current stock of 26. Both orbital fights cleared in 443 frames with 100 hull and 89.3 shield.

These comparisons use shortened waits and scripted orders. They do not establish how an early key press feels. The off-screen bearing, five-second orbital warning and other modes still need their own visual checks.

### Existing applications and next comparisons

| Area reviewed | Existing technique to preserve | Useful follow-up |
| --- | --- | --- |
| [Navigation and scouting](../../native/Aquila/Source/Aquila/AquilaAtlasSearch.cpp) | Planet inspection previews both waves and system danger. | Compare route choices when travel time and the fleet needed at the destination appear together. |
| [AI core and robots](../../native/Aquila/Source/Aquila/AquilaCoreView.cpp) | Press, docking and delivery poses follow real build progress. | Compare the last part of the handoff at different speeds while preserving completion time. |
| [Treasure opening](../../native/Aquila/Source/Aquila/AquilaTreasureChamber.cpp) and sealed timber | The lock moves first, the lid overshoots and settles. Rarity stays hidden until opening. | Compare the duration of the reveal without changing loot or rerolling a receipt. |
| [Meetings and rescues](../../native/Aquila/Source/Aquila/AquilaAtlasContact.cpp) | A voice warns about the trap before play resumes. Keep controls out of meetings. | Listen for speech clarity before tuning audio ducking. A silent film cannot prove it. |
| [Exploration on foot](../../native/Aquila/Source/Aquila/AquilaWalkingCamera.cpp) and [replays](../../native/Aquila/Source/Aquila/AquilaMovieNight.cpp) | A camera sweep avoids walls. Replay shots anticipate crossings and ease into position. | Check narrow spaces and repeated passes. Avoid extra lead in confined quarters. |
| Future stations, fleets and galaxies | Follow the [empire goal](PVE_EXTRACTION.md#growing-an-empire). A return should change what the fleet can attempt. | Compare time to field another harvester against time to survive a harder landing. Endgame and prices remain open. |

The fixed durations here are Aquila choices. No additional tuning panel or campaign speed multipliers. [Round 158](#guard-targeting-at-salt-reach) compared guard priority alone before any campaign change.

For a future station, for example, show whether buying another dropship would leave enough stock for a second harvester. Compare two paths from the same starting fleet. Measure the time to field both ships and the cargo that gets home from a harder landing. Purchase prices and the endgame are still open.

## Windows forest defense

Jake chose [forest practice](../../reports/aquila-unreal/inbox/20261222T191815Z.json). Round 138 adds [Windows controls](../../native/Aquila/README.md#forest-practice-on-windows) using the real guards, harvesters, damage, dropships and cameras. The browser drill remains a timing sketch. Practice runs one Danger 1 landing with Siege and Flight. It excludes space combat and rewards. No changes to campaign defaults, purchases or wood quality.

### Techniques in play

| Technique and setup | What changes | How to judge it |
| --- | --- | --- |
| [Telegraphing](https://hypercho.com/dictionary/games/telegraphing) · 3 | The next wave drives the stronghold signal and countdown. The gate keeps its scheduled opening. | Follow the gate with F2. Compare zero and three seconds of warning. |
| [Input buffering](https://hypercho.com/dictionary/games/input-buffering) · 7 | Each ship holds a valid early order until pickup or expiry. Departure and loss clear it. Full racks leave automatically. | Call Gold just before the first load and check Blue stays. |
| [Utility AI](https://hypercho.com/dictionary/games/utility-ai) · 4 | Guards weigh drone progress toward the pads alongside distance, lane and role. A small bonus favors keeping the lock. | Watch F7. Corners mark targeted drones. The counter records new locks that differ from the ordinary choice. It does not count kills. |
| [Impact effects](https://hypercho.com/dictionary/games/impact-effects) · 3 | Hull and wall hits throw brief fragments at the point struck. Damage stays the same. | Put walls up with Y. Use F8 and Z. Switch the effect off with Q on its row. |
| [Cooldown](https://hypercho.com/dictionary/games/cooldown) · Guard fire | Change the interval set after the next guard shot. No change to damage per shot. | Watch one gun with F6. Compare hull and guards left over the same landing. |
| [Camera look-ahead](https://hypercho.com/dictionary/games/camera-look-ahead) · F3 and F4 | The selected ship gets room ahead of its nose during the climb. Camera travel uses lift progress so pausing and changing speed keep the shot aligned. | Compare the pads on F1 with Gold on F4. The pads view lets the ship leave early so the other crew stays visible. |
| [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) · 1 and 2 | Change only the automatic Gold order. Earlier pickup reduces exposure. | Check logs in orbit, wave reached and hull. An earlier arrival alone does not prove more cargo survived. |

Each new window reads the latest settings and three personal slots. Restart keeps the controls and clears the fight. Changes to crew and climb speeds affect work remaining. The first pickup stays at 36 seconds. Each new pickup sets its own window. Wave pace changes the remaining time until each gate. No change rewrites a completed delivery.

The off-screen warning proposed during the first trial now runs in the campaign. Practice keeps its own panel and values. The [game-wide review](#game-wide-review) records wider changes.

### Guard targeting at Salt Reach

[Round 158 recording](http://127.0.0.1:8984/media/r158-guards.mp4) · [Both landings and capture settings](../Testing/native-guard-targeting.json) · [Target selection](../../native/Aquila/Source/Aquila/AquilaWalkerBattle.cpp)

One matching Danger 1 landing per setting. No walls. The siege walker used its first shot of wave three against the enemy walker at 0% priority. At 300% it hit the drone heading for Gold. That drone fell at tick 1944. Gold kept 300 hull instead of 267. Blue kept 300 and both crews together recovered twelve logs in each run. The first five guards fell on the same schedule. The last fell at tick 2054 instead of 2083, 0.97 seconds sooner. Keep this setting in practice. The comparison gives no evidence that it saves guards.

**World cue and fallback.** From the road, watch the drone clear the gate or fall beside it. By Gold’s second pickup only one guard remained in either run. A retreat decision would need to come earlier. The existing guard count and hull values still matter when following a harvester. The silent replay at 0:46 shows the hit. Health bars below the footage are editing aids. No new game display. Reaction time from another camera remains unverified.

**Repeat in practice.** Select preset 1, then restart. For the second run use preset 1 again. Raise only Guard priority to 300% and restart. Keep automatic recall. Preset 4 alone does not set this maximum. The earlier showcase also raised firing speed and wave pace. No campaign, mining or other danger level ran in this comparison.

## One guard and two jobs

December 24, round 161 · [Play on the local deck](http://127.0.0.1:8984/media/escort/index.html) · [Standing orders](../../knowledge/game-direction.md#giving-orders-through-play) · [Source](../../reports/aquila-unreal/escort/flight.js)

**Design and review.** “Can the game world itself communicate what the player needs to know?” From above the open deck, decide which job one guard should take. No deadline. Pick up the hovering drone. Both landing rings respond. Place it beside the logger or Gold. It dips its nose and takes station before the attack. The player can leave it to act. Moving it again starts the same 12-second attack from the beginning.

**World cue and fallback.** The escort follows the logger. A ramp guard stays behind when the logger leaves. Two raiders approach. The drone turns to intercept one. Smoke marks the other hit. A new log on the moving truck or a stalled truck tells the result. The silent drill keeps the order and outcome in a live caption below the deck. No sound or color needed. Try predicting the interception before the shot, then look away and check the lasting result.

**Controls.** Drag the guard or tap it and then the vehicle. With the deck focused, 1 escorts the logger and 2 protects Gold. R replays, Space pauses or resumes and Esc cancels a pickup or resets the drill. Drag empty space or use the arrows to change view. Home recenters.

**Observed.** Viewed the parked deck, approach and both outcomes in Paseo via the [escort](http://127.0.0.1:8984/media/escort/index.html#logger) and [ramp](http://127.0.0.1:8984/media/escort/index.html#gold) links. Escort recovered another log at the cost of a hit to Gold. Guarding Gold left the logger disabled. Physical controls, assistive technology and recognition without captions still need hands-on review. No injected input or automated test scripts. This is a scripted comparison with original miniatures and locally installed Three.js. No Windows build, combat balance, saves or practice dials changed.

**Technique review.** The [dictionary lookup](#source-record) covered interface, AI, game feel and gameplay systems. Apply [diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) to placement, [anticipation](https://hypercho.com/dictionary/games/anticipation) to the nod and [telegraphing](https://hypercho.com/dictionary/games/telegraphing) to the approach. [Steering behaviors](https://hypercho.com/dictionary/games/steering-behaviors) informed the difference between following a moving unit and holding position. The trial uses fixed paths. The player chooses a duty. The existing guard priority dial still belongs to practice. If the action reads clearly, consider fighter escorts next. No wider adoption decided.

## What the drill measures

The [landing clock](../../native/Aquila/Source/Aquila/AquilaLanding.h) advances 30 times per second. [Recall and stow](../../native/Aquila/Source/Aquila/AquilaLanding.cpp) set the lift rules. [Gate openings](../../native/Aquila/Source/Aquila/AquilaWalkerBattle.cpp) depend on danger. [Round 136’s orders](../../native/Aquila/Source/Aquila/AquilaLandingTour.inl) give a repeatable start. Keep the two pads, Danger 1, Siege and Flight for the first Windows comparison.

| Event | Tick | Seconds from landing |
| --- | ---: | ---: |
| Drill starts | 960 | 32.00 |
| Waves two, three and four | 1040, 1870, 2200 | 34.67, 62.33, 73.33 |
| First pickup, four logs each | 1080 | 36.00 |
| Blue order and return | 1170, 1360 | 39.00, 45.33 |
| Gold’s second pickup, eight aboard | 1980 | 66.00 |
| Gold’s recorded order and return | 2025, 2215 | 67.50, 73.83 |
| Alternate Gold order and projected return | 1995, 2185 | 66.50, 72.83 |

Early call changes one number. Gold waits 0.5 seconds instead of 1.5. Each climb takes 190 ticks. With the original speeds, a one-second delay ties the gate exactly. The last winning tick for a recall is 2009. A wider pickup window alone does not shorten a climb. It can also postpone the next departure.

The goal of twelve logs **before** wave four belongs to the drill. In Windows, both ships actually survived the later return. The drill omits enemy targeting, damage, rewards and orbital combat. Its map is schematic. The arrival clock matches the baseline. Alternate times, warnings and early orders are experiments.

| Control | Applies | Compare |
| --- | --- | --- |
| Gold’s delay | Next automatic order after two loads | Enter orbit before or after the fourth wave |
| Climb speed | Remaining ascent | Time still exposed |
| Crew speed | Remaining work on repeat trips | Second load arrival |
| Pickup window | Next opening | Late calls versus longer time waiting |
| Early orders | Next manual call | Hold a slightly early request for that ship alone |
| Wave pace | Remaining time for incoming waves | Time between load and gate |
| Warning lead | Immediately | Notice the red gate while following a crew |

Use Original and Early call. Seven built-in setups occupy keys 1–7. Keys 8, 9 and 0 recall personal setups. Save and Undo operate in this browser. Undo does not rewind time. Copy settings gives Jake shareable text. Nothing is sent automatically. The current setup and three saved sets persist per browser origin when local storage is available. No bridge to the game, profile, inbox or other projects.

## What Combat Duel Lab said

Jake requested a direct consultation. The Duskforge Combat Duel Lab session replied December 22. Its [feature dial guide](<C:/UnrealProjects/duskforge/Docs/BestPractices/BESTPRACTICE_FEATURE_DIALS.md>) describes 22 dials in five groups. The owner of that session reported 29 tracked techniques, 20 in the practice window, none shipped. Four were built in its networked lab. Three were enabled by default. These statuses describe Duskforge. No independent build or playtest there.

The lab highlights the selected subject, shows a close view and a comparison without the effect, and offers slow motion. Arrows tune, Q toggles, Z slows, R starts over, and number keys compare setups. Saving persists setups in local files. A settings file reloads during play. It logs time, clicks, hits and adjustments. There is no replay score or undo history. Hits read current values. A swing already underway keeps the timing it started with. Defaults can be exceeded until a real engine limit. Its close-up light has a known issue when hiding marks.

Local references from the session include Combat Duel Lab rounds 974, 976, 977, 980 and 986, and the [shared panel header](<C:/UnrealProjects/duskforge/duskforge/Source/duskforge/Debug/FeatureDials/FeatureDials.h>). Its guide describes a module tied to Duskforge. No code or settings were imported. The drill uses independent browser controls, bounded trial speeds, undo, and a simple clock comparison. Duskforge’s launch and testing rules do not carry over.

## Which techniques fit

Round 137 candidates. The table above tracks the parts now in practice. Remaining ideas and trial values below are Aquila suggestions. No dictionary entry was imported.

| Priority and area | Candidate | Change and watch |
| --- | --- | --- |
| First · stronghold | [Telegraphing](https://hypercho.com/dictionary/games/telegraphing) | Start the gate warning before the next breach. Compare 0, 3 and 6 seconds. The existing [tower](../../native/Aquila/Source/Aquila/AquilaStronghold.h) signals after opening. |
| First · recall | [Input buffering](https://hypercho.com/dictionary/games/input-buffering) | Try 0, 0.2 and 0.5 seconds. Count early orders caught. Expire per ship and cancel on loss or departure. |
| First · guards | [Utility AI](https://hypercho.com/dictionary/games/utility-ai) | Add a threat weight to the existing distance, lane and role score. Show which target changed. Count flanking drones reaching the pad. |
| First · walls | [Line of sight](https://hypercho.com/dictionary/games/line-of-sight) | Compare wall height with the current 1.45 m. Trace the shot that hit a wall or cleared it. Keep actual blocked damage visible. |
| First · weapons | [Cooldown](https://hypercho.com/dictionary/games/cooldown) and [projectiles](https://hypercho.com/dictionary/games/projectile-weapons) | Compare reload and shell flight separately. Watch whether a drone leaves the impact area. |
| First · walkers | [Anticipation](https://hypercho.com/dictionary/games/anticipation) and [impact effects](https://hypercho.com/dictionary/games/impact-effects) | Mark the arm before contact and the object actually hit. Use a per-hit effect. Avoid stopping both crews during a strike. |
| First · extraction | [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) | Compare the [harder mine](../Testing/native-timber-barricades.json) with the same orders and cover. Log extraction, losses and time exposed separately. |
| Next · machines | [Local avoidance](https://hypercho.com/dictionary/games/local-avoidance) | Current machines have assigned tracks. Try separation only where additional workers converge. Watch for blocked ramps. |
| Next · cargo | [Secondary motion](https://hypercho.com/dictionary/games/secondary-motion) and [follow-through](https://hypercho.com/dictionary/games/follow-through) | Vary grapple settling. The rack must still fill on the real stow tick. |
| Next · camera | [Look ahead](https://hypercho.com/dictionary/games/camera-look-ahead), [smoothing](https://hypercho.com/dictionary/games/camera-smoothing) and [dead zone](https://hypercho.com/dictionary/games/camera-dead-zone) | Follow a cutting tool into a turn. Hold the camera until the next target matters. Keep reduced motion and manual views. |
| Next · remote threats | [Off-screen indicators](https://hypercho.com/dictionary/games/off-screen-indicators) | Tune the pad cue at the screen edge. Keep the saw visible. Suppress controls in orbital meetings. |
| Next · visible cargo | [Diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) and [silhouette](https://hypercho.com/dictionary/games/silhouette-readability) | Tune rack lights and roof marks. Identify both loads without color. Never reveal wood quality on the ground. |
| Next · orbit | [Steering](https://hypercho.com/dictionary/games/steering-behaviors) and [flocking](https://hypercho.com/dictionary/games/flocking) | Vary turn rate and separation independently. Count missed passes, collisions and unblocked launch paths. |
| Next · sound | [Dynamic mixing](https://hypercho.com/dictionary/games/dynamic-mixing), [spatial audio](https://hypercho.com/dictionary/games/spatial-audio) and [ambience](https://hypercho.com/dictionary/games/ambient-soundscape) | Vary saw volume during an alert and distance fade from each pad. Check speech clarity. Requires actual listening. |
| Later · forests | [Biome rules](https://hypercho.com/dictionary/games/biome-rules) and [tree spacing](https://hypercho.com/dictionary/games/poisson-disk-sampling) | Change clearances on the same planet. Preserve the smallest forest, the lake, approach routes and difficulty scaling. |
| Later · sites | [Shoreline waves](https://hypercho.com/dictionary/games/shoreline-waves), [value hierarchy](https://hypercho.com/dictionary/games/value-hierarchy) and [visual clutter](https://hypercho.com/dictionary/games/visual-clutter) | Vary surf, background contrast and settlement detail. The forest or mountain remains dominant. |
| Later · treasure | [Loot tables](https://hypercho.com/dictionary/games/loot-tables) and [random seeds](https://hypercho.com/dictionary/games/random-seeds) | Compare opened drops by danger in disposable runs. No rerolls of sealed deliveries. A single opening cannot validate odds. |
| Later · empire | [Core loop](https://hypercho.com/dictionary/games/core-loop), [difficulty curve](https://hypercho.com/dictionary/games/difficulty-curve) and [upgrade dependencies](https://hypercho.com/dictionary/games/skill-tree) | Tune purchase price, time to the next harvester and access to later stations. Compare time to build an armada per galaxy. Endgame undecided. |

## What to leave out for now

Hold [damage falloff](https://hypercho.com/dictionary/games/damage-falloff) until we can separate distance from guard aim and shot timing. Try [easing](https://hypercho.com/dictionary/games/easing-curves) on rack movement only if the last log looks abrupt. Never move the accounting tick to match a visual. Consider [object pooling](https://hypercho.com/dictionary/games/object-pooling) for repeated bursts only after measuring allocation cost. These are separate from the seven controls.

## Safe path into Windows

- Keep practice separate from the ordinary campaign. Use the same C++ mechanics and 30 Hz [fixed step](https://hypercho.com/dictionary/games/fixed-timestep). No artificial advantage, global hit stop, camera shake or invisible difficulty adjustment.
- [Landing replays](../../native/Aquila/Source/Aquila/AquilaOrbitWaves.cpp) reconstruct saved outcomes from orders. A live balance edit could invalidate existing saves. Use one disposable practice session. Never overwrite campaign constants, receipts, rewards or the original wins.
- Keep stable dial IDs, units, original values, bounds, apply timing and where to look together. Show the reference and current result. Let appearance change live. Freeze settings for active actions when retiming them could skip an event. Changes to maps, seed and purchases start a new run.
- Keep personal presets local and explicit. [Reload settings](https://hypercho.com/dictionary/games/hot-reload) at a safe boundary. Retain the last valid values on a bad read. Separate [saved setups](https://hypercho.com/dictionary/games/save-system) from campaign storage. Never promote a preset without Jake’s choice.
- Compare with one factor changed. Track the first threatened ship, guards left, hull, wall damage, recovered cargo, wave and time. Restart keeps settings. Reset restores the baseline. Cut the panel from shipping controls. Keep overlays and repeated effects within the [frame budget](https://hypercho.com/dictionary/games/frame-budget).
- On future changes, check the matching live category, record what fits and what was skipped, and name a way to compare. Avoid turning every number into a setting. Use Jake’s 5% timing rule for automated scripts.

## Source record

Question from Jake on December 22, 2026. Which techniques could improve existing and planned Aquila features, and should we adopt Combat Lab’s tuning approach?

Aquila’s [shared rule](../../AGENTS.md#game-dev-dictionary), [Codex hooks](../../.codex/hooks.json) and [Claude hooks](../../.claude/settings.json) point to category hints on prompts and edits. Configuration does not prove that a particular hook fired or that a lookup happened. The live API check is separate.

The shared HTTP client used this repo’s OpenAI binding and default source-inclusive searches. Queries were <code>hypercho</code>, <code>feature dials</code>, <code>telegraphing</code> and <code>harvester</code>. The latter two pointed to topic and tool indexes. No Aquila tuning defaults. Current lookup card, authored by Claude Code for Knowledge Hub, original evidence without technical review. Exact source <code>knowledge-hub://game-dev-reference/game-dev-dictionary</code>, record <code>s_822acb0055dadf94290180592fb804d5c47f3cecc5b69a438f90bff5ada68bfc</code>, bytes 0–3801, version and passage <code>sha256:7533809ee4624db8feee6d81f4cc4234b723e13d2663e3559e618ce78eaa9993</code>.

The second useful source was a thin vehicle index pointing at the same Duskforge dial guide the lab named. Source evidence only. <code>Tools/dashboard/data/rolodex.json</code>, record <code>s_af298fed221fa27081597995cc6e99355734fd87e2905c47399b624ab0228f14</code>, bytes 1024111–1026133, version <code>sha256:c4079a0a5397bdad3a9a9d99d5c2298712aa52f39558dbd867d11a79942f15e8</code>, passage <code>7aa052e06efa4eb20ff822ac3aca947fbe28c56f02933ff73a965b110a5e7c96</code>. The index does not establish vehicle or panel behavior.

[Hypercho Game Dev Dictionary](https://hypercho.com/dictionary) via its [category API](https://api.hypercho.com/dictionary/games?categories=1). All 411 titles in 28 categories screened. Forty individual implementation entries checked using generic terms only. No bulk text retained. Entries supply candidate techniques. Actual Aquila timing and measured results take priority. The game’s endgame and unbuilt progression remain open.
