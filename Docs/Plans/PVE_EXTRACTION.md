# PvE extraction and galaxy home bases

December 18, 2026 · Unreal round 67 · [Windows controls](../../native/Aquila/README.md#pve-extraction-on-windows) · [Evidence](../Testing/native-extraction.json) · [Local report](http://127.0.0.1:8984/)

## Growing an empire

As fleets grow, use [standing orders](../../knowledge/game-direction.md#standing-orders) to let the player direct forces away from the current camera.

Jake’s direction, December 22, 2026. You play the AI core. Grow an empire across star systems and galaxies. Each galaxy has its own home base and armada. Build more stations, commission more ships and upgrade them. Bring back enough from each expedition to build and improve the next fleet faster. A stronger fleet lets you tackle harder operations and reach more systems. The endgame remains open.

Keep the growth visible in the field. Early on, one machine leaves one dropship. Later you can watch two crews work at once. A good return should change what you can send on a future trip. New station placement and further fleet growth remain open.

## Before launch

December 24, round 162 · [Mission rule](../../knowledge/game-direction.md#extraction-commitments) · [Play the local exercise](http://127.0.0.1:8984/media/escort/mission.html) · [Source](../../reports/aquila-unreal/escort/mission.js)

**Round 163.** The dropship formerly called Gold is now **Kestrel** in both exercises. Keep gold for cargo. Look above the ramp for the ship’s name. The caption names the dropship and its fitting. Selecting armor replaces the cargo rack in its one mount. The guard order stays independent. The name changes no outcome. Windows and historical observations below retain the original name.

**Scope.** Jake liked the [placement exercise](FEATURE_DIALS.md#one-guard-and-two-jobs). The new mission separates placement from launch. The older exercise stays available for free rehearsal. This browser comparison uses miniature equipment, fixed paths and trial damage. It does not read or modify campaign data.

**Design and review.** Can the game world itself communicate what the player needs to know? From the deck, choose a planet, which job needs the guard and which equipment Gold can afford to leave behind. There is no timer before launch. The drone takes station, a single fitting moves onto Gold and a physical lever becomes available. The small globe returns to route selection. Once launched, the lever retracts. The player can follow the attack, the cargo and the climb. No recall or refit until the result.

**Controls and fallback.** Tap a planet, place the drone, fit armor or cargo and pull or tap the lever. With focus, 1 or 2 selects a planet, then a guard job. A or C equips Gold. Esc goes back before launch. Enter launches once ready and returns to planning after the result. Drag empty space or use the arrows to observe. Home centers the view. A caption outside the scene repeats the threat, equipment, job and eventual result. The larger bomber, guard movement, damage, ramp and ascent work silently. Keep the outcome available after an off-camera hit.

**Tradeoff.** Gold already holds two logs. It automatically takes the last cut if possible and leaves. An escort saves the logger. A ramp guard saves Gold but leaves the logger exposed. Armor absorbs the bomber and leaves room for three logs. A cargo rack holds five. [Atlas](../../native/Aquila/Source/Aquila/AquilaAtlasData.cpp) examples use galaxy zero, systems 4 and 5, zero-based planets 3 and 2. Kedom 4 has a light bomber. On Thalsir 3, an unguarded ship needs armor. These attacks and counts illustrate the rule. No wood type revealed.

**Observed.** Paseo displayed both planets. With the guard escorting on Thalsir 3, the [cargo run](http://127.0.0.1:8984/media/escort/mission.html?watch=cargo) lost the entire hold. The [armor run](http://127.0.0.1:8984/media/escort/mission.html?watch=armor) reported three logs in orbit. The [editable plan](http://127.0.0.1:8984/media/escort/mission.html?plan=cargo) showed the prelaunch warning. Observations used prepared links. No injected inputs or automated tests. Recheck manual controls, attempts to override orders, accessibility and resume by hand. A tab remembers a flight on page exit where browser storage permits. The exercise has no account inventory or cross-tab enforcement.

**Windows still differs.** The existing [Blue and Gold recall](#crew-recall), mining orders, walls and live dials still work. For a future campaign pass, resolve return rules, extra loads, supplies and cover before dispatch. Carry those choices through the mission and reloads. Keep crew status, liftoff, arrival and the safe jump distinct. This drill ends at orbit. No Windows changes made.

**Sources.** The [Knowledge Hub reference](FEATURE_DIALS.md#source-record) provided lookup instructions. The loadout query returned plugin indexes. Local rules came from Jake. Live Hypercho lookups covered game design, AI, interface and gameplay systems. [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) informs the single mount. [Finite state machine](https://hypercho.com/dictionary/games/finite-state-machine) separates selection, fitting, flight and result. [Diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) informs the lever and fitting. [Telegraphing](https://hypercho.com/dictionary/games/telegraphing) moves the critical warning ahead of the last decision.

### Fitting deck cues

Round 164 · [Both choices open](http://127.0.0.1:8984/media/escort/mission.html?site=thalsir) · [Guard](http://127.0.0.1:8984/media/escort/mission.html?site=thalsir&focus=guard) · [Armor](http://127.0.0.1:8984/media/escort/mission.html?site=thalsir&focus=armor) · [Cargo rack](http://127.0.0.1:8984/media/escort/mission.html?site=thalsir&focus=cargo) · [Source](../../reports/aquila-unreal/escort/guidance.js)

**Design and review.** Can the game world itself communicate what the player needs to know? From the open deck before launch, recognize the two choices, who accepts each one, and what a click will change. No deadline. Both guard exercises show paths to the logger and Kestrel on hover or pickup. In the mission, a single cradle groups armor and cargo. A single path leads to the illuminated clamps on Kestrel. The fitted part leaves an empty marked socket. The lever appears after both choices. No change to the mission lock.

**Fallback.** The caption gives the remaining choice, who gets the fitting, capacity and what gets replaced. Tapping the drone holds the targets open. Tapping a part confirms the destination while it fits. Keep keyboard shortcuts, visible clamps and static paths with reduced motion. Check both jobs, change the fitting without moving the guard, then look for the lever. Hands-on mouse, touch and keyboard checks remain open. No injected input or automated test scripts.

**Observed in Paseo.** The guard preview lit both vehicles. The armor preview lit Kestrel and its roof jaws beside the paired choices. Some arrows blended into the hull, so the final pass added dark edges, softened the hull light and separated the swap paths. The cargo caption reported five logs without armor. The background browser did not provide a fresh image for the last contrast adjustment.

**References.** The [lookup card](FEATURE_DIALS.md#source-record) led to live Hypercho categories for interface, game feel, art direction and gameplay systems. The affordance search returned a plugin register. Local choices adapt [leading lines](https://hypercho.com/dictionary/games/leading-lines) to target paths, [value hierarchy](https://hypercho.com/dictionary/games/value-hierarchy) to lit recipients and [diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) to physical clamps. The [shared review](FEATURE_DIALS.md#game-wide-review) applies to future fitting and assignment features.

### Choice feedback

Round 165 · [Open fitting deck](http://127.0.0.1:8984/media/escort/mission.html?site=thalsir) · [Armor and logger escort](http://127.0.0.1:8984/media/escort/mission.html?demo=armor) · [Rack and ramp defense](http://127.0.0.1:8984/media/escort/mission.html?demo=ramp) · [Source](../../reports/aquila-unreal/escort/demonstration.js)

**Design.** Can the game world itself communicate what the player needs to know? From the deck before committing, tell what changed and who has cover. There is no countdown. Heavy plates settle over Kestrel’s engines. The alternative rack opens two empty cradles. Each extra log goes into its own cradle only after a successful cut. Keep the fitted shape through ascent. The guard turns out and fires twice at a practice target by its assigned vehicle. No risk or reward for the drill. The center dock always takes the drone back. Only the separate left lever or Enter commits the mission.

**Review.** Can the game world itself communicate what the player needs to know? Missed the movement or muted the game? Look for the changed hull, empty fitting cradle, guard position, floor ring and raised handle. Keep the caption for the exact trade, order, danger and lock. Reduced motion skips the drill and deploys the gear immediately. Compare both assignments, swap gear without moving the guard, return it to the center and check that launch goes away. Confirm that assigning a guard never starts a raid. Preserve existing combat and cargo rules. Windows unchanged.

**References.** [Lookup](FEATURE_DIALS.md#source-record) and [shared review](FEATURE_DIALS.md#game-wide-review). Checked live Hypercho entries for [silhouette readability](https://hypercho.com/dictionary/games/silhouette-readability), [diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui), [anticipation](https://hypercho.com/dictionary/games/anticipation), [recoil](https://hypercho.com/dictionary/games/recoil), [follow-through](https://hypercho.com/dictionary/games/follow-through) and [procedural animation](https://hypercho.com/dictionary/games/procedural-animation). Adapted them to moving plates, telescoping bays, turning, firing and settling on watch. The fitting choices and practice target are local designs. Keep the standing rule for future rooms. No new campaign dials.

**Evidence.** Paseo showed the armored and expanded cargo configurations, dedicated launch stand, guard dock and assignment captions. The ramp preview reached the practice fire caption. The first stand overlapped a wheel and the drone covered the ship name. Shortened the lever and raised the ramp post. Final pages loaded and showed the correct orders, but the background tab returned no new image. Final spacing, shot timing and hands-on play remain unverified. No injected input or automated test scripts.

### Kestrel in Unreal

Round 166 · [Windows controls](../../native/Aquila/README.md#kestrel-timber-contracts) · [Contract rules](../../native/Aquila/Source/Aquila/AquilaKestrel.h) · [Deck and flight](../../native/Aquila/Source/Aquila/AquilaKestrel.cpp) · [World cues](../../native/Aquila/Source/Aquila/AquilaKestrelArt.inl)

The [browser deck](#choice-feedback) informed a short timber contract at each founded base. Press **K** in PvE Extraction. The contract supplies the dropship Kestrel, one logger and one guard. A wreck loses this haul. It does not cost an owned hull. The two-stripe crew now uses Kestrel in Windows too. Existing open expeditions, mining and Forest Practice keep their live orders.

**Design.** Can the game world itself communicate what the player needs to know? From the planning deck, compare two worlds and decide where one guard can do most good. No countdown. On Kedom 4 a light bomber can damage Kestrel. On Thalsir 3 the heavy bomber can destroy it. Both worlds also send a raider after the logger.

| Guard post | Fitting | Kedom 4 | Thalsir 3 |
| --- | --- | --- | --- |
| Logger | Armor | 3 logs | 3 logs |
| Logger | Rack | 5 logs | Ship and load lost |
| Ramp | Either | 2 logs | 2 logs |

These are fixed outcomes for this first contract. The guard stops one attacker. A lost logger leaves only the first pair aboard. One lever starts a 16-second raid. From that point, watch or move the camera. Only the saved plan and clock resume. No refit, recall or developer dial can change the outcome. One intact delivery earns one sealed Timber Crate. Open it in the Treasure Room to learn the species.

**Review.** Can the game world itself communicate what the player needs to know? Look for paths to both guard posts and lit clamps over one hull. Plates close over the engines or two extra bays unfold. The drone shoots beside its chosen charge. Its center dock stays separate from the left launch handle. A missed animation still leaves the fitted shape and guard in view. Keep the deck caption for danger, capacity, assignment and result. Keys duplicate the choices. Reduced motion skips the firing drill and seats fittings immediately.

**Technique sources.** [Game-wide review](FEATURE_DIALS.md#game-wide-review) and [live lookup route](FEATURE_DIALS.md#source-record). Adapted Hypercho’s [diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) and [silhouette readability](https://hypercho.com/dictionary/games/silhouette-readability) to the fitting deck. [Anticipation](https://hypercho.com/dictionary/games/anticipation), [recoil](https://hypercho.com/dictionary/games/recoil) and [follow-through](https://hypercho.com/dictionary/games/follow-through) inform the guard drill. [Telegraphing](https://hypercho.com/dictionary/games/telegraphing) and [risk and reward](https://hypercho.com/dictionary/games/risk-reward) inform the bomber warning. [States](https://hypercho.com/dictionary/games/finite-state-machine) and [saving](https://hypercho.com/dictionary/games/save-system) inform launch, resume and recovery. Timings, targets, load counts and journal rules are Aquila decisions.

**Observed in Windows.** [Evidence](../Testing/native-kestrel.json) · [Kestrel cut](http://127.0.0.1:8984/media/r166-deck.mp4) · [Full trip](http://127.0.0.1:8984/media/r166-trip.mp4). Two fresh campaigns used direct game orders, isolated saves and shorter waits. In the first, water hid the second line of the field caption. The second showed the warning, loading and return instructions above the new edge. Both guard posts fired practice shots. The Kedom 4 run resumed at 7.2 seconds with a rack and logger escort. Five logs reached orbit in one sealed delivery. Opening the crate revealed pine. Reload kept the five logs. Both journals and original wins matched. No injected input or separate test scripts.

**Still open.** Try returning the drone, changing the guard and leaving mid-flight by hand. Check manual aiming, text at steep angles, a missed warning while muted, reduced motion, speakers, longer sessions and Android. Keep the current package for new saves. Earlier builds cannot read an active contract or the new odd-sized timber hauls.

### Thalsir under fire

Round 167 · [Deck and flight](../../native/Aquila/Source/Aquila/AquilaKestrel.cpp) · [Orders](../../native/Aquila/README.md#kestrel-timber-contracts) · [Capture route](../../native/Aquila/Source/Aquila/AquilaExtractionTour.inl)

**Design.** Can the game world itself communicate what the player needs to know? Before pulling the lever, decide which vehicle can take the unopposed hit. From the planning camera, the guard drill shows who has cover. It left the other half of that decision unclear. The old lever hint also displaced the bomber warning precisely where players committed.

The deck now previews the one attacker left over after interception. It uses the same model and size difference as flight. Arrows lead to the exposed vehicle. An arc over the armor matches the shield in combat. A single bar means a survivable hit. A cross marks the vehicle that will be lost. Text on the front edge keeps the consequences readable when muted. Hovering over launch preserves the warning. Reduced motion uses a static path. Launch remains voluntary. There is no timer before launch, no new dial and no change to what a flight earns.

**Technique review.** [Lookup record](FEATURE_DIALS.md#source-record) · [Shared review](FEATURE_DIALS.md#game-wide-review). Checked the live gameplay systems, UI and game feel categories. Adapted [telegraphing](https://hypercho.com/dictionary/games/telegraphing) to the last moment the AI core can act. [Diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) informed the threat on the model. [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) prompted checking what the rack can bring home. Keep attack timing unchanged. Slowing a replay for review must never alter the mission clock. Other open expeditions retain their live warning and recall rules.

**Review.** Can the game world itself communicate what the player needs to know? The [paired flights](http://127.0.0.1:8984/media/r167-compare.mp4) show the arc on the right engine before a shield flash in flight. Switching to the rack puts a cross on that engine. The launch rail keeps the warning about losing ship and cargo. Posting the guard at the ramp moves the cross to the logger and changes the prediction to two logs. Both cues are visible from the starting camera. No reliance on color or sound. Manual recognition from a rotated view remains open.

**Observed in Windows.** [Full trip](http://127.0.0.1:8984/media/r167-trip.mp4) · [Evidence](../Testing/native-thalsir.json). One fresh campaign, three Thalsir 3 contracts in order. All three resumed at 7.2 seconds. The armored escort run recovered three logs. With the rack and the same escort, the wreck added no cargo and left the prior crate intact. Keeping the rack and moving the guard to the ramp saved two logs. The first crate revealed pine. After reload, three pine logs were in stock and two logs were still sealed. The middle flight appears twice in the comparison. These are fixed outcomes for the three orders. They do not measure random odds or predict free expeditions.

The [existing film route](../../scripts/ship-art-review/fighter_arena.py) accepts <code>--kestrel-comparison</code> only as part of an isolated full extraction film. The default film still visits Kedom 4. Both routes use the player’s order functions. Neither establishes manual input behavior. No extra test scripts.

### The last cut

Round 168 · [Play the local mine](http://127.0.0.1:8984/media/mine/index.html) · [Orders](../../reports/aquila-unreal/mine/orders.js) · [Flight](../../reports/aquila-unreal/mine/sortie.js) · [Windows comparison](#timber-barricades)

**Design.** Can the game world itself communicate what the player needs to know? At the cutaway mine, decide when Kestrel should leave. No countdown before launch. Compare two or three pairs of iron. Hover to preview. Click or tap a stack to lock the jaws around it. Look along the rails for the last cut. Count the empty bays that appear on Kestrel. Tap the globe to change mines. One ring marks Danger 1 and three rings mark Danger 3. A protective arc or a bomber line and cross show whether the crew can escape. Text retains trip count, yield, impact and orbit times when the camera misses the cues. The left lever commits both decisions.

Press **1** for early lift, **2** for a deep cut and **P** to swap mines. **Esc** clears the order before launch. **Enter** launches, then resets only after the result. Drag or use arrow keys to look. **Home** recenters. **Space** pauses in flight. No live recall, equipment swaps or extra loads. The page keeps an active order in tab storage where available. Embedded and full-size exercises are separate. Watch links have independent, temporary orders.

**Review.** Can the game world itself communicate what the player needs to know? In Paseo, the first bench hid the labels and a post hid the drill. Moved the stencils forward and cut away the near post. Read the revised labels and both warnings. Watched a loaded miner back out, the hoist place a pair, the ramp close and iron remain visible during ascent. Arrival and destruction have separate captions. The local clock is compressed. Each trip takes six seconds after two seconds of descent. A two-second climb still leaves cargo exposed.

| Mine | Bomber strike | Orbit after two trips at 16 s | Orbit after three trips at 22 s |
| --- | --- | --- | --- |
| Danger 1 | 25 s | [Four iron safe](http://127.0.0.1:8984/media/mine/index.html?watch=short) | [Six iron safe](http://127.0.0.1:8984/media/mine/index.html?watch=quiet) |
| Danger 3 | 21 s | [Four iron safe](http://127.0.0.1:8984/media/mine/index.html?watch=early) | [Ship and six iron lost during lift](http://127.0.0.1:8984/media/mine/index.html?watch=deep) |

These are observations of prepared browser runs. The background tab screenshot was unavailable, so review used live canvas frames and page snapshots. No injected input. Manual placement, camera changes, motion preferences, small screens, pause and reload still need hands-on checks. Test scripts remain paused. No Windows build, save, campaign reward or recording changed.

**Technique review.** [Lookup record](FEATURE_DIALS.md#source-record) · [Game-wide review](FEATURE_DIALS.md#game-wide-review). Checked the live design, gameplay systems, interface, art direction and game feel categories. Adapted [risk and reward](https://hypercho.com/dictionary/games/risk-reward) from the two existing mine outcomes. [Diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) and [leading lines](https://hypercho.com/dictionary/games/leading-lines) connect samples, rail and hold. [Telegraphing](https://hypercho.com/dictionary/games/telegraphing) carries the timber contract warning to the last point where orders can change. The exercise uses the same timing calculation for preview and flight. Timing is illustrative. No live tuning dial. The [Windows mine](#iron-from-the-mountain) and open forest trips retain live commands and four-second prompts. Review this interaction with Jake before adapting the contract to Unreal.

## Meet the shipbuilder

Round 144 · [Windows controls](../../native/Aquila/README.md#ordering-ships-on-windows) · [Local evidence](../Testing/native-shipbuilder.json)

Jake wants a place to compare ships, see prices, speak to a builder and wait for construction. Pax, the gesturing robot, gives written quotes at the observation deck. Choose any class, including locked hulls. Compare capacity, crew, price, requirements and remaining supplies before paying. One paid order per galaxy. Leave and return to collect it. The clock uses local UTC. Build times of 6, 8, 10 and 12 seconds are provisional. Ship prices and unlocks stay unchanged.

The first logging upgrade is a permanent extra harvester for this galaxy. Four supplies and five seconds are trial settings. A cutter can send two, a corvette or frigate three. The research battleship already carries three. The one-machine order and two-ship crew keep their original limits. Compare trips to the same timber target before changing costs.

Hypercho [diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) informed the model rail and assembly cradle. [Core loop](https://hypercho.com/dictionary/games/core-loop) informed spending an expedition's return on the next crew. [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) informed showing the remaining budget before purchase. Pax, prices and times are local choices. [Source record](FEATURE_DIALS.md#source-record).

### Floating shop

Round 152 · [Windows controls](../../native/Aquila/README.md#ordering-ships-on-windows) · [Local evidence](../Testing/native-floating-yard.json)

Jake’s update replaces the stands and overhead structure below. A marked floor defines the shop. Pax, five models and the tools float. The little station leads home. The truss buys expansion. Keep the full-size comparison visible while reading a quote.

**Design and [review](FEATURE_DIALS.md#game-wide-review)** · [Can the game world itself communicate what the player needs to know?](../../knowledge/interface-direction.md#diegetic-design-check) The player chooses a model, judges size and decides whether to ask Pax. No deadline. Follow the same miniature from its starting position to the bright edge. Grow it only when clear. Keep the planet, two service ships, measured rail and exact quote. Only the separate handle commits supplies. If distracted or muted, replay with F or read the quote with H. Reduced motion skips the launch and orbit movement. The existing flyby dial controls the whole pass.

The first trip exposed a jump on the battleship launch. Distance alone hid the floor while the camera could still see it. Keep drawing it through the expansion. During the quote, move the crate and station ring clear of Pax.

**Review result** · The second Windows trip showed the deck receding alongside the growing battleship. Sampled silent frames of all five choices kept the model visible. The two quotes showed the exact remaining stock. Harvester and corvette survived reload with 14 supplies. Manual aim, comfort, reduced motion and audio remain unchecked.

[Hypercho anticipation](https://hypercho.com/dictionary/games/anticipation) informed the recoil before launch. [Easing curves](https://hypercho.com/dictionary/games/easing-curves) informed the handoff to orbit. [Scale reference](https://hypercho.com/dictionary/games/scale-reference) informed keeping the deck edge visible during departure. Timings and paths are local choices. [Source record](FEATURE_DIALS.md#source-record).

### Open workshop

Round 151 · [Windows controls](../../native/Aquila/README.md#ordering-ships-on-windows) · [Trip and recording](../Testing/native-pax-workshop.json)

Jake’s correction after round 150 applies across interfaces. An array of controls can still look flat when every part uses real geometry. Place equipment according to the work people do here. Check depth during an approach, a turn and a change of focus.

Browse the model stands from the aisle. Pick one to fly around its full-size counterpart. Read dimensions along the physical berth. Approach Pax to see the exact cost, construction time and remaining balance on one paper slip. Payment requires a separate action at the winch. Return to browsing without paying. A paid order keeps building while the crew works elsewhere.

[Review](FEATURE_DIALS.md#game-wide-review) · [Standing check](../../knowledge/interface-direction.md#diegetic-design-check). No deadline to spend or collect. Stands retract as the player steps forward. The clamp holds the terms in place. The working handle, remaining seconds and pickup wording show when to collect. Keep the keyboard alternatives and reduced motion. No timed warning required. A muted player looking away can still return to Pax. The recorded trip covers both orders and reload. Manual aim and reading comfort from other angles remain open.

[Hypercho composition](https://hypercho.com/dictionary/games/composition), [visual clutter](https://hypercho.com/dictionary/games/visual-clutter) and [diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) informed the open sightline and separate activities. [PlayCraft controls](https://playcraft.space/gallery/patterns/diegetic-controls/) informed the moving handle. Locations and animation are local choices. [Lookup provenance](FEATURE_DIALS.md#source-record).

### Pax’s order desk

Round 150, before the open workshop. Jake chose the counter after round 149. Decide what to spend before confirming at the counter. Read the ticket from the counter after the outside view ends. There is no deadline to buy. A separate dish requests the quote. The ticket identifies the ship, cost, build time and supplies left. The lever drops after payment. A strip fills under the ticket as the hull takes shape. At completion the lever rises for collection. Picking a model never pays for it. A paid order keeps building while you browse.

[Feature review](FEATURE_DIALS.md#game-wide-review) · [Diegetic design check](../../knowledge/interface-direction.md#diegetic-design-check). Pax’s ticket and lever show the order state. The action label, balance, timer and key hints stay visible when muted. No extra HUD warning needed because purchase and pickup can wait until the player looks back. Reduced motion skips ticket and lever travel. Existing flyby and welding dials still apply. The [Windows trip](../Testing/native-pax-counter.json) covers two orders and the saved result. Hands-on target selection, interruption and comfort remain open.

[Hypercho’s diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) informed the mechanical controls. [Value hierarchy](https://hypercho.com/dictionary/games/value-hierarchy) informed the contrasting quote. The examples in [PlayCraft controls](https://playcraft.space/gallery/patterns/diegetic-controls/) and [in-world records](https://playcraft.space/gallery/patterns/diegetic-document/) informed separate physical confirmation and a readable ticket. The desk layout and motion are local choices.

## Full-size ships at the counter

Jake, December 22. Keep the ship at its original size in open space behind the builder. Round 145 used the working dock's ship models. Moving the moorings between selections made the ships look nearly equal in size.

Jake, after round 145. Show the difference while talking to Pax. The flyby was optional in round 146. That version put all four ships on one mooring. A lit measuring rail shows each hull length and its equivalent in 5.5-metre harvesters. That comparison describes length only. Check the order card for crew and cargo limits. Pax and the harvester shared the near deck until [round 150](#paxs-order-desk). Choosing the machine leaves a cutter in sight. [Windows comparison](../Testing/native-shipyard-scale.json).

Jake, after round 146. Pick a floating model to start a moving view. Round 147 keeps only selectors miniature. The outside camera approaches a full-size ship or harvester. The planet, ruler, specs and two yellow service ships appear together. Each service ship measures 20 m. On the harvester pass the pair takes the farther lane. The ruler gives length independent of perspective. The counter still compares all four hulls from one position. [Controls](../../native/Aquila/README.md#ordering-ships-on-windows) · [Five orbits and fresh trip](../Testing/native-shipyard-orbits.json).

The December 22 live dictionary review covered art direction, interface and post-processing. [Scale reference](https://hypercho.com/dictionary/games/scale-reference) informed the two escorts and ruler. [Silhouette readability](https://hypercho.com/dictionary/games/silhouette-readability) informed spacing between the floating models. [Cinematic camera](https://hypercho.com/dictionary/games/cinematic-camera) informed the eased arc. [Composition](https://hypercho.com/dictionary/games/composition) informed the open space around the subject for specs. The exact distances and timing are local choices.

Hypercho [scale reference](https://hypercho.com/dictionary/games/scale-reference) suggested a companion of known size. [Composition](https://hypercho.com/dictionary/games/composition) and [silhouette readability](https://hypercho.com/dictionary/games/silhouette-readability) informed the clear sky and low counter. [Cinematic camera](https://hypercho.com/dictionary/games/cinematic-camera) informed the inspection path. Round 146 adds [leading lines](https://hypercho.com/dictionary/games/leading-lines) from the service platform and a [physical display](https://hypercho.com/dictionary/games/diegetic-ui) on the berth. The hull lengths come from Aquila. [Lookup source](FEATURE_DIALS.md#source-record).

## Crew recall

Round 156 · [Recording and safeguards](../Testing/native-crew-recall.json) · [Feature review](FEATURE_DIALS.md#game-wide-review) · [Pickup cues](../../knowledge/interface-direction.md#blue-and-gold-pickup)

The player can risk another trip or recall an individual crew within four seconds. From a worker, both pads, a guard or orbit, **J** addresses Blue and **N** addresses Gold. Switching crews is a separate action. An early press within the existing buffer can be queued. A queued order has no effect on the ramp or the answer until accepted. If the window closes, the crew continues. A full hold leaves automatically.

While the machines return, a treaded marshal waits on the guard ramp. Only the addressed ship answers by raising the marshal’s signal arms. The marshal rolls into the guard bay as the ramp folds. Loaded harvesters are already inside. The six armed guards still have to cover the climb. The ship’s rising exhaust and altitude show departure. Neither proves recovery.

The two mechanical indicators on the pilot’s armrests repeat the latch and climb when the pad is out of view. One or two stripes identify each crew independently of color. Cargo appears on a cradle only when that ship reaches orbit. The other crew remains independent. The jump is still required to keep the haul.

**Design and review.** Can the game world itself communicate what the player needs to know? The marshal and ramp can answer locally. From the other camera, keep readable names, countdowns, the appropriate key, acceptance, loss and per-ship cargo. Crew orders never depend on a color or sound. The existing four-second prompt and precise values stay available. [Hypercho’s in-world cues](https://hypercho.com/dictionary/games/diegetic-ui) informed the crew and mechanical indicators. [Anticipation](https://hypercho.com/dictionary/games/anticipation) informed the arm signal before ascent. The [offscreen warning](https://hypercho.com/dictionary/games/off-screen-indicators) still identifies a threatened transport. Shared timing also applies to single defended harvests, mines and practice. The existing practice and buffer controls still own the timing. No new dial can make the cargo look safe early.

**Observed in the Windows recording.** With sound off and Gold selected, called Blue at tick 1170. Gold still had one second to decide. Selected Blue separately at tick 1181. Blue acknowledged, retracted its ramp, rose at tick 1221 and reached orbit at 1360 with four logs. Gold returned to work. From orbit, called Gold at tick 2025. It lifted at 2076 with only Blue’s four logs recovered. The last eight arrived at 2215. All six guards fell. Blue kept 300 hull points and Gold kept 267. The jump and port reload preserved twelve sealed logs. Opening the haul revealed pine.

The first recording showed poor contrast in shadow and a ramp rising before the robot cleared the hinge. The second used unlit captions, separated the bridge arms from the jump control and left the ramp down for the first 15 ticks of boarding. Arrival times stayed fixed. Compared the actual forest and orbit frames. No separate playthrough of a destroyed lift, input buffer expiry, reversed crews, mine or practice. Manual reaction time, color-independent recognition and reduced motion remain hands-on checks.

## Two dropships at one forest

Round 136 · [Windows controls](../../native/Aquila/README.md#two-dropships-on-windows) · [Windows recordings and results](../Testing/native-forest-fleet.json)

The research battleship can send Blue and Gold on a single landing order. Each carries two harvesters. Both crews use the same forest and fight a single stronghold. Split the existing six guards between the two ramps. A guard already on the ground when the order arrives stays on its route. The two infantry positions can use the same timber walls.

Reserve one cargo space per trip, with two or three trips per ship. Four free spaces book two trips each. With five, Blue gets the extra trip. With six, both can make three. Each completed trip adds four logs to that dropship. A recall releases unused space immediately. Enemies can hit a ship during liftoff.

Credit each ship separately when it clears the fight. Losing one ship costs its own load. A safe jump delivers the recovered logs as one sealed forest haul. A flagship loss still costs everything aboard. Keep the wood kind hidden until the player opens the crate. Hull requirements, crew counts, booking limits and keys are provisional.

In the filmed Danger 1 run, Blue returned four logs while Gold continued. Gold came back with eight after its second trip. Both crews reached orbit by wave four with no guards left. The Treasure Room revealed twelve pine logs. This run included orbital combat and started with enough progress and supplies to build the battleship.

In separate ground fights, keep Siege and Flight fixed, remove orbital attackers and turn off automatic collection. Try each ship first. Jumping as soon as one ship cleared the fight saved four logs. Waiting for the second ship’s second load saved twelve. Waiting for its third load cost that ship and left four logs aboard the flagship. The outcome can change with other walker orders and danger levels.

## Timber barricades

Round 134 · [Windows controls](../../native/Aquila/README.md#timber-barricades-on-windows) · [Windows recordings and results](../Testing/native-timber-barricades.json)

Take the same research battleship with Siege and Flight to two contested mines in Xanen. Order a third trip before the second unload. Compare recalling at 64 seconds with staying. Keep both walker roles and the drill orders fixed. The systems have different orbital encounters. Compare iron separately from orbital cargo.

Bring four logs from the Treasure Room to the next landing. The first order buys a reusable kit. Spend the most common stock first. Keep sealed hauls and their reveal order intact. The kit raises two timber walls, one in front of each infantry position. Each has 48 points of durability. A direct shot that crosses the wall spends its remaining strength first. Excess damage carries through. An attacker firing over the wall or targeting the ship bypasses the timber. The first price, reuse rule, wall strength and deployment window are tuning choices.

Commit ownership with the wood debit before saving the landing order. Reopening a landing reconstructs wall damage from the deployment tick and the combat replay. An interrupted sortie save can never charge for the same kit twice.

Both ships got four iron home after the early recall. The third load changed the outcome.

| Third load | Without cover | With both walls |
| --- | --- | --- |
| Danger 1 | Six iron, no guards, 256 of 300 hull points | Six iron, three guards, full hull |
| Danger 3 | Wave four destroyed the dropship and all six iron | Same loss 1.6 seconds later |

The two walls stopped 96 damage at each mine. This comparison covers Siege and Flight on one battleship at two sites.

## One harvester versus two

December 23, 2026 · Round 154 · [Field record](../Testing/native-harvester-comparison.json) · [Two local comparisons](http://127.0.0.1:8984/)

At Danger 1 Salt Reach, each stock cutter started with two free cargo spaces and six guards using Siege and Flight. No timber walls. Each crew had to return four logs. The second machine cost four supplies at Pax’s yard. Reloaded after collection. One isolated run per condition. The clock starts on descent. All three loads survived the subsequent jump.

| Crew | Four logs aboard | First rise | Safe in orbit | Guards left | Dropship damage |
| --- | ---: | ---: | ---: | ---: | ---: |
| One, normal patrol | 66 s | 68.4 s | 73 s | 6 | 0 |
| Two, normal waves | 36 s | 37.7 s | 42.3 s | 4 | 0 |
| One, experimental waves | 66 s | 68.4 s | 73 s | 0 | 22 |

The pair took the first recall opportunity. Both singles completed two trips automatically. First rise comes from the ship’s movement curve. Orbit comes from recovered timber in the game log. Instant game orders omit reaction time. The clocks and counts appear only in the recordings.

The normal two-trip solo order brings a patrol. The larger order brings waves and lets enemies hit the dropship. For the third recording only, the solo crew faced the larger crew’s rules. Guard health and count, enemy count, wave and hull health agreed across 635 shared frames. The pair escaped before wave three. Waiting for the second load under those waves cost the remaining four guards and 22 hull points.

[Hypercho review](FEATURE_DIALS.md#game-wide-review) · [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) · [Difficulty curve](https://hypercho.com/dictionary/games/difficulty-curve). Before deployment the player chooses speed and exposure. During the four-second pickup window, the loading bay shows what is aboard. Ramp closure confirms departure has started. Neither guarantees safe recovery. Keep the exact pickup prompt when following a worker or watching from orbit. Muted play and manual recall timing remain unverified. Price, warnings and combat rules unchanged.

## Defending a larger harvest

Round 131 · [Deployment and recall](../../native/Aquila/README.md#forest-on-windows)

The campaign ties crew size to the active hull. Keep the one-machine run on **L**. **J** uses two machines on the corvette or frigate and three on the research battleship. Extra harvesters bring more timber in the same number of crates. If another trip remains, you have four seconds after unloading to press **J** for pickup. Continue fighting through liftoff. Losing the dropship forfeits every log and leaves the ship in orbit under player control. Save the booked trips, actual returning trips, recall tick and damage history so reloading preserves that decision.

December 22, 2026 · Round 129 · [Trial evidence](../Testing/native-crew-trial.json)

Jake wants larger dropships to carry several harvesters. Give each machine its own tree and a clear path back to its bay. The army that lands with them has a job throughout the harvest. Show it holding the road even when the camera follows a worker.

The existing road battle and extra patrol on longer jobs were intentional. Jake’s proposed next step gives the enemy a stronghold. System danger sets its strength. Reinforcements keep coming in stronger waves, as in orbit. Each extra load gives the enemy more time to break through. Leave with what the crew has secured or risk losing the dropship and its entire load. Apply that choice to logging and mining.

**Local forest trial.** Two- and three-bay dropships use separate ramps, matching lights, parallel tracks and a rack for each machine. One tree yields two logs. A return order is available for four seconds after each of the first two unloads. The ship remains vulnerable while departing. Keeping the guards, damage and elapsed time identical at the decision makes the two outcomes comparable.

The trial uses a separate Windows package. It tests the ground fight without orbital attackers or campaign writes. The player’s current shortcut and saves still use the single-worker rules. The trial sizes, wave intervals, armor, three-trip ceiling and recall window are provisional. Mine defense, fleet ownership, replacement costs and campaign controls remain open.

**Observed in the revised trial.** Both crews recovered a first load at every danger level. A second pickup succeeded at Danger 1 and 2. At Danger 2 in the cedar forest, the three harvesters escaped with six logs or twelve. Staying for a third load lost the ship on every road. The two crews used the same starting protection at each site. Equipment and orders differed across sites.

## Loading timber at a forest landing

December 21, 2026 · Rounds 123–126 · [Jake’s direction](../DECISIONS.md) · [Current Windows behavior](#timber-from-the-forest)

**Smallest operation.** One dropship and one forester working the Salt Reach shoreline set the starting scale. The current three-trip limit belongs to that setup. Larger operations will use more machines and ships.

The dropship stays on the ground while logging robots make repeated trips. Each robot brings logs back, unloads into ship storage and leaves empty for another tree. The ship returns once it has enough timber. A few visible logs aboard can stand for a much larger load. Apply that principle to other stored goods where useful. The player should recognize what the ship carries without counting every item.

Upgrades let the operation grow. A planet could have several forests with different scenery and different chances of finding each wood. The load target, capacity, fleet controls and upgrade costs remain open.

Keep the water at Salt Reach and set the settlement farther back in the logging view. Give the forest roughly three to four times its original area. It should dominate the approach and the view from the ground. At a mine, give that prominence to the mountain and cave. Mountains can vary between sites.

**What stands beside the forest today.** The [brine pump and salt works](../../native/Aquila/Source/Aquila/AquilaShoreColony.h) belong to Salt Reach. The [landing scene](../../native/Aquila/Source/Aquila/AquilaLandingScene.cpp) uses the same settlement for both jobs. The [road guns](../../native/Aquila/Source/Aquila/AquilaWalkerBattle.cpp) can fire and take damage. Neither the settlement nor the guns are built by the arriving robots. A robot-built base was a question, not a decision.

## Forest size and wood rarity

Round 131 · [Opening a timber haul](TREASURE_ROOM.md#opening-a-timber-haul)

Each recovered haul has one kind of wood. These initial odds apply to deliveries. Forest shape and color remain local scenery. The wood can vary across return trips.

| System danger | Lower grade | Higher grade |
| --- | --- | --- |
| 1 | 90% pine | 10% cedar |
| 2 | 65% pine | 35% cedar |
| 3 | 55% cedar | 45% redwood |
| 4 | 45% redwood | 55% silverwood |
| 5 | 35% silverwood | 65% starwood |

Round 127 · [Survey and stock](../../native/Aquila/README.md#forest-on-windows) · [Site checks](../Testing/native-forest-scale.json)

**Round 130 direction.** Keep the load visible. Reveal the wood only when the player [opens the haul in the Treasure Room](TREASURE_ROOM.md#opening-a-timber-haul) aboard the main ship. System danger still affects forest size and chances of rare wood.

**Round 127 playable behavior.** The star system already sets [danger](../../native/Aquila/Source/Aquila/AquilaAtlasData.cpp) for every planet in it. The ocean planet’s address determines which wood the forester will cut. The chart identifies that wood before launch. Each trip on the same site harvests the same kind, even after a reload. The machine carries the color and grain of the harvested tree through to the ship’s rack.

| System danger | Target area relative to the starter forest | Wood across ocean sites |
| --- | --- | --- |
| 1 | 1× | Pine only |
| 2 | 1.5× | 65% pine, 35% cedar |
| 3 | 2× | 55% cedar, 45% redwood |
| 4 | 3× | 45% redwood, 55% silverwood |
| 5 | 4× | 35% silverwood, 65% starwood |

The coast extends away from the settlement and the landing pad. Dry land measured 2.14, 3.26, 4.28, 6.46 and 8.78 hectares in the five test landings. These targets, names and odds are provisional. The starter operation still carries up to three pairs of logs. Extra ships, workers and multiple forest sites per planet remain future work.

**Provisional guard protection.** At Danger 5, all 16 pairs of starting walker orders lost the road during a three-trip job. Six pairs held with 20% more guard health. For new logging jobs above Danger 1 the corvette now adds 5% health, the frigate 15% and the research battleship 20%. The cutter, other jobs and saved jobs already underway keep their original health. Enemy strength stays the same.

Earlier timber and pending deliveries count as pine. Completed deliveries keep their species in stock. Crew sizes, larger holds, upgrade costs and recipes remain open.

## Timber from the forest

Round 125 · [Controls](../../native/Aquila/README.md#forest-on-windows) · [Repeat trips](../Testing/native-repeat-logging.json) · [Original forest run](../Testing/native-forest.json)

The guards at Salt Reach protect the road to both work sites. During descent, the core can assign one robot to the free berth. Pick the forester for timber or the miner for iron. Without an order, the guards continue their usual landing. One fighter pack covers the landing and the selected worker.

The Danger 1 coastal forest covers about 3.6 times its round 121 area above water. The settlement sits farther back during logging. The machine cuts one tree per trip, carries two logs back and places them on the ship’s rack. Watch the straps close over each pair. When there is room for more, the machine leaves empty and drives past the previous stump to the next tree. Changing to a walker or returning to orbit leaves the harvest running.

The first ship reserves one cargo space per trip, up to three, respecting salvage and wreck recovery already in transit. The first trip takes 43 seconds from deployment. Each extra tree adds 30 seconds. A longer job draws one patrol during the first unload. At pickup, a held road earns one sealed crate and two timber per trip. Early departure, defeat or ship loss forfeits the load. A safe jump delivers a sealed haul. Open it in the Treasure Room to add the logs to stock for [guard cover](#timber-barricades).

The saved trip count and landing clock reconstruct the trees, machine, rack and defenders. Earlier forest saves keep their 40-second deadline and previous reward. The three-trip cap, patrol and timing are initial tuning choices.

## Iron from the mountain

Round 132 · [Defended mine controls](../../native/Aquila/README.md#mountain-mine-on-windows)

Jake approved the logging crew’s defense and pickup choices for mining. The same drill returns to the vein up to three times. Each stroke reaches deeper. A hoist transfers the iron into a visible bin. The guards and dropship take damage across trips. Heavy ground waves arrive sooner in higher danger systems. Larger ships give the guards longer to hold the approach.

Reserve one or two crates when the drill deploys. Each trip adds one iron per crate. On the surface, **N** orders the next trip. **J** during the four-second window after either of the first two unloads overrides that order and starts the climb. It also works in orbit. Without another order, automatic pickup completes at 44, 72 or 100 seconds. The drill needs no extra fighter stores. A breach can cost the ship its entire haul even during liftoff. Other orbital cargo stays at risk until the flagship jumps home.

### Earlier mine saves

Rounds 119 and 120 · [Controls](../../native/Aquila/README.md#mountain-mine-on-windows) · [First load](../Testing/native-mountain-mine.json) · [Second load](../Testing/native-second-load.json)

Jake chose the mountain mine first. At Salt Reach the core can send a wheeled miner with the existing guard deployment. Follow the machine as it leaves the ramp, turns off the road, enters the tunnel and cuts into an iron vein. Switch to its tool camera or direct a walker outside. The miner reverses out with the ore in its bin. The guard fight and the orbital raid continue.

Dispatch during the first ten seconds. One trip takes 40 seconds from the guard order. As the first bin fills, the player can press **N** on a surface camera. The miner unloads, returns underground and cuts deeper into the same seam. Two drones, an assault walker and a rifle robot arrive from the east. Damaged guards and spent scouts stay that way. The dropship waits until 64 seconds for a single pickup. The second trip costs no extra fighter stores.

Reserve space for incoming salvage before checking the two ground slots. Each crate that fits adds one iron per load to workshop stock. A second run doubles the iron and risks both loads. Only a safe extraction banks it. The sealed crates retain their own rewards. The deadline, yield and controls are provisional. Other deposits remain open.

## Planetary areas and unit cameras

December 21, 2026 · Round 117 · [Owner direction](../DECISIONS.md) · [Current landing controls](../../native/Aquila/README.md#salt-reach-on-windows)

Jake wants detailed places wherever the AI core sends units. Build the resource fields they work, the routes they cross and, during an attack, the parts of a city or military base they can reach. No whole planet is required. A city visible across the bay can stay distant until a unit approaches. Give the player a live view there through that unit’s cameras.

The current game has one coastal battlefield. Its fixed views and free camera can show the road before a robot arrives. The earlier request for a free camera was to follow the action. My proposal is to keep local framing around a deployed unit. Moving the camera alone should never uncover another area. Losing the only scout over a ridge should end that view. Switch to a surviving unit or back to orbit. Switching views must leave the battle running.

### Places where robots work

December 21, 2026 · Round 118 · [Jake’s direction](../DECISIONS.md) · [Ship cargo](TREASURE_ROOM.md)

Keep the set small. A unit camera should show where the resource comes from, how the robot gathers it and what it carries away. These are places to use where they fit a world. No requirement to put every area on every planet.

| Area | What the player sees through a unit |
| --- | --- |
| Forest | Robots cut down trees and haul out wood. |
| Mountain mine | Robots enter a cave, mine a deposit and carry the load back outside. One kind of mine can supply different minerals. |
| Lake | Robots draw water from the lake and fill tanks. |
| Ocean | Robots could catch fish for food. |
| City | A normal inhabited city. Its relationship with the player can vary. |
| Optional military base | A separate defended site if the planet needs one. |

**First job.** [Follow the miner](#iron-from-the-mountain) from the dropship into the cave and decide whether to risk a second load.

Iron, copper, silica, titanium, water and nutrients are the six graded materials in the [ship’s stores](../../native/Aquila/Source/Aquila/AquilaCargo.cpp). [Timber](#timber-from-the-forest) travels separately. Fish could supply nutrients. Sealed crate rewards remain separate from materials the player watches robots collect.

### Earlier proposal for a patrol at Salt Reach

Follow one shipment. The mine normally sends ore down a road to the city’s freight docks. A military base overlooks the road. A dropship can see the dock cranes and traffic from the air. A scout crossing the ridge shows the base gate opening and a patrol heading toward the mine.

The core could extract with the first load before the patrol arrives, or send walkers to block the road while the second loads. Taking the base could stop further patrols. Reaching the city would open the freight yard and its defended entrances. The harbor can keep working when the player leaves it alone. All these choices would happen during an ordinary expedition.

If a base is added, try one patrol on the mine road. Check that the scout changes what the player can see, the patrol changes the pickup decision and only cargo aboard survives extraction. The city assault, exact rewards and any lasting territorial changes remain open.

## Combat and extraction first

December 21, 2026 · Round 115 · [Owner direction](../DECISIONS.md)

Jake wants development to focus on fighting and the main gameplay loop. Favor changes that improve ordinary expeditions from fitting out through combat, salvage, extraction and preparing for the next run. Keep quests occasional. Leave the existing visits available and defer the navigator idea.

The last [automated expedition](../Testing/native-observatory.json) cleared its first wave with full hull, 89.3% shields and 0% fighter strength. That is one result. My proposed next step is a fighter recall order during extraction combat. Compare pressing the attack with pulling the wing back in the same encounter. Check fighter survival, damage to the flagship, salvage delivered and time to clear. Keep aiming automatic. No new order has been approved or built.

## The submerged observatory

Round 114 · [Controls](../../native/Aquila/README.md#the-submerged-observatory-on-windows) · [Checks](../Testing/native-observatory.json)

The two bells open a hatch next to the bridge. The order is up to the player. Playing the same bell twice leaves the hatch closed. Let Aquila watch the answer, dive immediately once the doors clear or go back to the ferry. Keep both voices and all conversation in orbit.

The descent passes through a series of hoops. Beyond them a lens sits among glowing corals and passing fish. Activating the lens unfolds a stylized six-planet projection with a halo around the current world. The six notes, appearance, timings and controls are provisional. The display gives no supplies or cargo and does not change course. The visit ends on leaving for orbit. Keep the ferry route saved.

## The outer islands

Round 113 · [Controls](../../native/Aquila/README.md#the-outer-islands-on-windows) · [Checks](../Testing/native-islands.json)

Once a town runs its ferry again, Aquila can ask the crew about the islands during the next orbital call. Keep all dialogue above the planet. After landing, allow boarding on the next open ramp. Let the first arrivals reach their families first. The player can cancel while waiting, leave from either shore or continue exploring without a deadline.

At the island jetty the ferry waits. The lighthouse and the grove each sound a different note when their view is selected. Sound both in either order to hear a short reply and light up the bridge and water. The effect lasts for that shore visit. The two landmarks, controls, music and timing are provisional. Preserve the trade option, cargo, supplies and orbit clock.

## The first ferry home

Round 112 · [Controls](../../native/Aquila/README.md#the-first-ferry-home-on-windows) · [Checks](../Testing/native-ferry.json)

Neri and Kes can ask Aquila to light the pier beacon. Keep the conversation in orbit. After landing at the town Aquila helped repair, let the player decide whether to guide families home. Save the decision when the beacon lights. The captain finishes the crossing even if Aquila leaves early. Return visits show regular service and the families already ashore.

Keep the pier clear of controls. A pair of tones signals the boat. Its horn answers over the water. Bring it alongside before the ramp opens. Two adults and two children walk to relatives waiting on the pier. Leave them there when the ferry departs. A second signal follows the boat without starting another homecoming.

The crossing adds no supply charge or cargo reward. Existing trades and the paused orbit remain available. The families, timing and beacon control are provisional.

## A peaceful landing

Round 111 · [Controls](../../native/Aquila/README.md#a-peaceful-landing-on-windows) · [Checks](../Testing/native-waterfront.json)

On a later friendly flight to the repaired mine, the rescued crew invites Aquila down. Keep both speakers in orbit over the planet with no controls on screen. Allow either a visit or the usual ore deal. A visitor can leave, call again and trade. Signing for ore closes the invitation for that flight.

Follow an unarmed shuttle to a lit pier. See the sea wall or the moving relay dish, the neighbours on the steps and the whole harbour. Keep the view clear. Offer a guided sequence, four selectable views and free flight. Reduced motion uses fixed cameras. Let the player leave at any time. These views and the provisional figures can change after playtesting.

Pause orbital combat until the shuttle returns. Keep the orbit checkpoint, avoid starting ground combat and grant no reward. The visit can be repeated. Only the settlement’s repair and existing relationship unlock it.

## Rebuilding Salt Reach

Round 110 · [Controls](../../native/Aquila/README.md#rebuilding-salt-reach-on-windows) · [Checks](../Testing/native-rebuilding.json)

The recovered cache buys a choice. Jump safely to keep five supplies or call the crew to return them. During the voiced orbital meeting, show what was damaged between the two projections. Close the opening in the Tide Choir’s sea wall or raise the mast that links the relay engineers to their islands. Bring the house lights back in sequence. Leave controls off screen. Reduced motion shows the finished repair immediately.

Confirmation delivers the complete shipment. The town keeps it through a later ship loss. A safe jump does not also pay the five. Previously banked caches allow a later contribution of five available port supplies. This gives round 109 saves the same decision. One beneficiary per partner at each regional port. Remember the exact planet even if relations change. Reuse the waterfront on the surface and when visiting again. The specific projects, amount and later contribution remain provisional.

## Tracking the raiders

Round 109 · [Controls](../../native/Aquila/README.md#tracking-raiders-on-windows) · [Checks](../Testing/native-raider-depot.json)

Use what the survivor knows about the ambush. Neri hears two echoes in the interference. Kes traces the drives through the relay. Talk in orbit above the planet, with the same two animated holograms and no controls on screen. Accept the ordinary ore deal or follow their lead. A prior warning at this regional port also opens the trail on later friendly visits to that partner.

Only the next violet signal shows. Stop at each to locate the depot. Two rising tones lead to the loading bay. Docking removes the cache from the gantry. Its lights turn green. Combat and normal collection stay live. The supplies are at risk until the jump completes. On loss or an early jump, ask for the trail again. Two scans and five supplies per partner per regional port are provisional.

## The crew calls back

Round 108 · [Controls](../../native/Aquila/README.md#escaping-the-ambush-on-windows) · [Checks](../Testing/native-crew-warning.json)

Let rescued crew repay Aquila in person. On the next friendly launch to that partner’s mines in this region, a survivor interrupts with a warning. Neri is one of the singers. Kes worked on the relay. Keep the opening free of controls, with the same two holograms over the planet. Freeze the battle until the call ends.

Raiders planted three charges around the entry point. Eight seconds to move out of the red ring. Blue lights mark an escape course. The player can steer a different way or risk a four-second jump. The alarm pitch falls when the ship clears the ring. Hold other calls, landings and service until detonation. A ship touching the boundary takes the same 45 damage as a ship inside. Deduct shields first. Keep the ordinary enemies active.

The survivor answers differently after a hit or a clean escape. Keep the previous terms for trade. The encounter settles once per partner and region, even on retreat or loss. No additional supplies or salvage from this event. Names, timing, damage and frequency remain provisional.

## A trading partner calls for help

Round 107 · [Controls](../../native/Aquila/README.md#answering-a-distress-call-on-windows) · [Checks](../Testing/native-partner-rescue.json)

A trusted settlement can ask for help after its cutter plans reach your port. Let the partner speak first above the planet. Keep the ore deal available until the player accepts. Show the controls on the bridge. Pause the entire fight while either hologram speaks or the player decides.

The Tide Choir hears two singers in a drifting pod. Mera has lost contact with two relay engineers. Give the ship 18 seconds to approach and hold for three uninterrupted seconds. Leave weapons active so holding position under fire matters. Air, the beam and boarding all use combat time. A second call after pickup lets Aquila confirm both passengers made it aboard.

Passengers take no cargo room. Only a successful return pays four local supplies. The partner remembers that rescue across friendly mines at this port. Allow retries after failure. Each partner pays once per region. Timing, reward and reach remain provisional.

## Trading for cutter plans

Round 106 · [Controls](../../native/Aquila/README.md#trading-for-cutter-plans-on-windows) · [Checks](../Testing/native-design-trade.json)

Give a peaceful return visit a choice with a lasting effect. Keep the usual two ore for immediate supplies or leave them with the settlement for its cutter plans. Both deals include a sealed crate. The Tide Choir shares its ice shield to protect shuttles. Mera offers the silk drive for faster pursuit. Skip offers the shipyard already knows.

Aquila asks for terms above the planet. Keep controls on the bridge, outside the conversation. Only a signed deal places the plans aboard. Losing the ship leaves the ordinary wreck and costs the plans. A safe jump teaches that regional port the design. It can now fit the design at the usual price after a trial. Offers, price and regional scope are provisional.

## Regional cutter refits

December 20, 2026 · Round 102 · [Windows controls](../../native/Aquila/README.md#cutter-trials-on-windows) · [Checks](../Testing/native-cutter-refits.json)

Jake chose a free comparison before purchase. The dock runs a simulated recovery at the same wreck. Keep the incoming wave, cutter, shuttle, orders and starting damage the same when comparing equipment. Track the time the shuttle docks, how much hull the cutter loses and whether the crate makes it home. A practice failure leaves the real fleet and cargo alone.

Silk ports such as Xanen make lighter drives for pursuit. Ice ports build radiators for shield recovery and shuttle protection while holding position. Every port can demonstrate both. Installation costs four local supplies on the selected cutter. The hardware stays with that serial until the ship is destroyed. The existing city weapon remains separate. These numbers and the local purchase rule are provisional.

## Civilizations across galaxies

December 19, 2026 · Unreal round 92 · Jake’s direction in chat, expanding round 89. The player remains the ship’s AI core. Three galaxies illustrate different paths for intelligence. A dominant civilization can coexist with other inhabitants.

| Civilization | Where thought happens | What that means aboard ship |
| --- | --- | --- |
| Digital · Milky Way | Native AI and digitized humans share a largely synthetic civilization. Little biological life remains. | The core operates the ship through sensors, robot pilots, automated yards, walkers and scouts. The player’s personal origin stays open. |
| Biological | Living brains do the computing. Digital computers are absent or rudimentary. | Some humans could be born with specialized abilities for navigation or coordination. Cables can link them to the ship. Telepathy could let people share senses. Mind control is a separate possibility. |
| Cybernetic | Living minds and digital systems develop together. Both participate in thought. | A pilot could remember, perceive and act through a combination of nerves and processors. A powered suit alone tells us little about that relationship. |

Jake’s earlier proposal for living hulls and weapons remains open. A biological civilization can also build a metal ship. Local materials still shape construction, travel, weapons and repairs. The robot crew decision applies to our fleet. No new playable origins or galaxy names are assigned in the build.

**One example for discussion.** A scout discovers a safe passage home just before the carrier is lost. Our core could transmit its map. A biological navigator might share the route directly with another mind. A cybernetic navigator might remember the stars while an implant remembers the exact path between them. A rescue crew would need both. These are story possibilities. Existing ship loss, cargo and replay rules stay unchanged.

The earlier repair example also remains open. A living hull might consume some of the harvest to regrow armor before another wave. That cost could change when a crew decides to extract.

**Variation.** Let local materials explain why a technology works. Vary what different settlements build from those materials. Keep discoveries recognizable on return. [The current atlas](../../native/Aquila/Source/Aquila/AquilaAtlasData.cpp) pairs a resource, hull and weapon across six specialties. It has no civilization assignments yet. No galaxy renamed or saves changed.

### First contact at Salt Reach

December 20, 2026 · Round 96 · [Windows controls](../../native/Aquila/README.md#first-contact-on-windows) · [Checks](../Testing/native-contact.json)

The digital ship core can hail a local delegate before deploying guards. The Tide Choir speaks through living minds. Mera speaks for a linked biological and digital pair. The two signals come from visiting groups at different ocean mines. Neither assigns a civilization to a whole galaxy. Names, signals and the terms below are provisional.

The two parties can split the shipment. Each side gets one crate and one ore in the agreement. Only the ship's half enters play. The ship needs one free slot beyond returning salvage. It keeps its fighter stores and gives up the ground sortie. The alternative remains a fight for up to two crates at the cost of one fighter pack. Either choice leaves orbital hostiles and the risk of ship loss intact.

The channel pauses the orbital clock. Closing an unsigned offer resumes the previous situation. Signing records the cargo immediately in the exposed hold. Extract to bank it. One agreement per expedition. The earlier per-wave split remains a separate report experiment.

### Speaking above the planet

December 20, 2026 · Round 99 · [Windows controls](../../native/Aquila/README.md#first-contact-on-windows)

Jake wants every negotiation between civilizations staged in space above the other party’s planet. The AI core and delegate appear as animated holograms and speak aloud. No visible interface during the meeting. Keep instructions outside the scene. The player chooses what the core agrees to. A conversation never spends cargo on its own.

The current encounters cover the Tide Choir and Mera at contested mines. Different return greetings carry the earlier choice into the conversation. The core asks for the terms, hears the price, then gives its word only if the player confirms. The player can break contact at any point. A signed offer remains binding.

**Later art pass · December 20, 2026.** Jake approved the meeting scene. Replace the temporary hologram models for Aquila, the Tide Choir and Mera with more detailed characters. Keep the spoken exchange, gestures, camera framing and clear view of the planet.

### Return to Salt Reach

December 20, 2026 · Round 97 · [Windows terms](../../native/Aquila/README.md#return-visits-on-windows) · [Four-trip checks](../Testing/native-settlement-memory.json)

The delegate reports what became of the ore. The Tide Choir held back the tide. Mera brought her relay back online. Each delegate offers an extra ore next time. Send guards and that settlement closes the crossing or cuts the link. Leave them all the ore once to restore trade. Every agreement still includes one sealed crate.

Only that mine remembers. The last signed bargain or guard deployment counts even on defeat or early extraction. Nothing changes on a visit spent entirely in orbit without a deal. These amounts are initial tuning. Lasting treaties, counteroffers, ownership and playable origins remain open.

### Recovering a lost shipment

December 20, 2026 · Round 98 · [Windows controls](../../native/Aquila/README.md#recovering-a-lost-ships-cargo-on-windows) · [Recovery checks](../Testing/native-wreck-recovery.json)

Losing a ship leaves its signal in orbit. Follow the gold rings on the chart to the same galaxy, system and planet. A replacement ship can send its shuttle to recover one sealed crate from the broken hull. The highest grade aboard survives. If the hold was empty, the shuttle packs a gray crate of scrap. The old hull stays retired. No ore, robots, equipment or supplies pass directly to the replacement.

The signal persists until the crate docks and the expedition ends. Jumping while it is inbound leaves the signal. After docking, a second loss puts only the best crate on the new wreck. Recover one ship per trip in loss order at that planet. Ordinary debris and simulator claims remain separate. The yield, order and standard drift position within each orbit are provisional.

## Robot crews

December 19, 2026. [You are the ship’s AI core](../../knowledge/architecture.md#you-are-the-ships-ai-core). You choose the destination, loadout, priorities and departure. You control flight, combat, recovery, processing and repairs through machines. Show your work through moving tools, loaded clamps and equipment left on deck. Keep explanations on inspection marks.

Build robots from the [core at dispatch](../../native/Aquila/README.md#ai-core-on-windows). See through the scout or send the cargo robot to Vale. Fighter pilots are also robots. Water remains cargo. The mining kit protects equipment.

The pier robot holds a case while recovered equipment awaits installation. Fitting the last loose module empties its clamps. The survey robot doubles as a movable camera.

December 20, 2026. The [fighter workshop](../../native/Aquila/README.md#fighter-workshop-on-windows) connects materials from opened crates to an optional orbital sortie. The cargo robot brings the magazine to the lead fighter. Losing that fighter costs its scout pilot. Losing the deployed ship costs both robots. Replace losses at the original presses. Starter kits stay free. The ground squad and simulator keep their own rules. Prices and heavy shot strength are provisional.

## Polish passes

Jake asked for visual and functional polish after watching the round 68 trip. The order below follows that playthrough. Round 69 covered the search and survey. [Round 71](../Testing/native-deep-space.json) moved galaxy and star selection into three-dimensional space.

| Scene | What the player should be able to judge |
| --- | --- |
| [Chart and survey](../Testing/native-chart-polish.json) | Which destinations meet every limit, what the first two waves contain, and how much each planet yields. |
| [Home base and fitting](#the-station-is-the-interface) | What each machine does, which stores are packed and which district to approach. |
| Wave combat | Who is firing, which systems take hits, and how a fighter loss changes the defense. |
| Recovery and repairs | What is still in the wrecks, in transit or aboard, and how much time each repair costs. |
| Extraction and return | What can still be lost during the jump and how the surviving ship and cargo reach port. |
| Treasure Room | Which recovered crate is opening, what came out and how that reward changes the next trip. |

### Simulator and archive

Round 79 applies the same inspection mark to the separate Windows simulator. [Carrier controls, fitting, wing equipment and replay checks](../Testing/native-simulator-instruments.json). The historical shelf uses individual ship identities. An opponent on the shelf represents one stored duel. The extraction trip still runs separately and has no battle recording in the ship archive.

### Carrier turnaround

Jake approved the physical service bay and machine shop after round 80. The [carrier simulator](../../native/Aquila/README.md#carrier-service-and-machine-shop) lets one set of parts fill one missing berth or mount. Departing without an order saves that set. Assembly and dispatch are visible in the room. Inspection cannot place an order. The extraction ship still uses the stores packed at its home port. No conversion between these two systems.

## Repeat the playthrough

Jake wants to watch the full trip after every polish pass. Use the same route when possible. Start with a fresh isolated Windows profile. Compare against the earlier recorded timings and results. Link earlier footage only while it remains available. [Clear temporary footage after Jake watches it](../../knowledge/storage.md#recordings). Show the change in context, then finish the run through the Treasure Room. If the change falls outside this path, show it separately too. Preserve the outcome the game produces, even if the cutter is lost or the loot changes.

The [deep space pass](../Testing/native-deep-space.json) adds two six-second flights to the same recording run. The encoder keeps these in a separate movie so the main trip stays synchronized. Show both films when reviewing chart movement.

The [original trip](../Testing/native-extraction-film.json) and [chart polish run](../Testing/native-extraction-polish-film.json) use speed 70+, blast radius 50+, Xanen, danger one, Alneth 000108 and Iovos 2. Found the base, take the first cutter, fight the opening wave, salvage, service the ship, mine, extract and build the corvette if unlocked. Open one earned crate and verify stock after reload.

Use the current Windows development package. Verify project, Launcher 5.9, both real journals and both original victories before each launch. Run the [guarded test](../../scripts/ship-art-review/fighter_arena.py) in Menu mode with a fresh isolated profile. Never inject input. The [tour](../../native/Aquila/Source/Aquila/AquilaExtractionTour.inl) takes the capture path only during explicit Windows automation.

```powershell
py -3.14 -B scripts/ship-art-review/fighter_arena.py --game $verifiedGame --mode Menu --test Aquila.Windows.Extraction --film
py -3.14 -B scripts/ship-art-review/extraction_film.py $runTimestamp
```

Use the timestamp printed by the passing test. The [encoder](../../scripts/ship-art-review/extraction_film.py) creates an MP4 with chapters and a separate list of actual event times. Compare the new times with the earlier run before linking playback controls. If timing changes, match scenes by event or offer separate players. Check the new pictures, the actual rewards and the local report video. Follow [recording inventory rules](../../knowledge/storage.md#recordings) for all takes and report copies.

## Orbital scale

Jake approved the scale recommendations after round 74. The station needs to feel large from the deck as well as from above. One metre in the design takes one local drawing unit at home. Use the same hull length when a ship moves between active and reserve berths. Keep the small selection models distinct from the ships.

| Reference | Current dimensions |
| --- | --- |
| Robots and transit | A survey robot stands about 1.78 m tall. A twin car train links the hub and rim. |
| Main ring | 1,152 m between opposite truss centres. Attached piers, sails and towers extend beyond it. |
| Cutter, corvette and frigate | 226 m, 322 m and 552 m nominal lengths. Fittings may extend beyond the hull. These three are provisional. |
| Research battleship | 1,280 m, matching the [approved boarding length](../../knowledge/game-direction.md). |
| Planet | 6,200 km reference radius, 430 km reference altitude. A visual model for near orbit. |

The same size rules cover all nine station cameras. Extraction combat still uses its tactical ship sizes. The robots and rover on the service pier give a scale reference. Further robot jobs, a physical descent, and unique planetary geography are separate work. [Implementation](../../knowledge/architecture.md#orbital-horizon) · [Recorded route](../Testing/native-orbital-scale.json).

Live technique checks on December 19 · Hypercho [scale reference](https://hypercho.com/dictionary/games/scale-reference), [composition](https://hypercho.com/dictionary/games/composition), [aerial perspective](https://hypercho.com/dictionary/games/aerial-perspective) and [set dressing](https://hypercho.com/dictionary/games/set-dressing). Knowledge Hub original lookup card as cited below. OpenAI first-page searches for planet scale and motion parallax returned no calibrated Aquila dimensions. The camera geometry discussion in the original camera reveals report distinguishes camera translation from rotation when comparing foreground and distant motion. Source <code>s_8c49041c29b5b0d5a5fee92c266898a0269c561da5c9b7009fc7ff3c0edacf5b</code>, version <code>sha256:3ffd9b33e93a01e3bf2f6cec0e550eb40c5b67fba34d977e86e30c7ab3c3bc34</code>, bytes 19540–21396. These are technique references. The measurements come from the game.

## Inspection by touch

Jake, December 19. The small pulsing **T** was the original placeholder for an engraving. Jake approved the circled **i** after round 77. Weld it to the part. It must follow the part's movement, perspective and size. Leave the rest of the part usable without text. The player should recognise an idle machine by its shape, lamps and motion. Hovering over the mark exposes a name, cost, effect or live measurement. The words close when the pointer leaves unless pinned. Never cover a moving target with a label.

Keep inspection separate from activation. The recycler is the reference. Its loose mill gives the install action and production rate. Its fitted housing explains removal. Its adjacent tank shows production progress and explains collection. Use the same rule for new rooms and subsequent conversions of older screens. The desktop [controls](../../native/Aquila/README.md#engraved-controls) and [interaction code](../../knowledge/architecture.md#engraved-controls) describe this pass. The [diegetic interface entry](https://hypercho.com/dictionary/games/diegetic-ui) was checked live on December 19. This particular engraving and trigger came from Jake.

### Finding object information

December 19 · [Round 77 local comparison](http://127.0.0.1:8984/). Jake saw the T as a letter and missed the invitation to read. Round 78 replaces the placeholder across the Windows extraction route. The report compares marks on the same still. The original setting shows the captured T without its live pulse. Both settings share the same preview interactions.

Approved in chat after round 77. Inset a high-contrast circled lowercase i. Leave the glyph fixed. Give the selected machine’s rim one soft swell. Brighten only the nearest rim on approach. Hold it steady while the reader is open. Skip movement under reduced motion. Hover for details. Click the mark to pin them, click again or press Escape to close. Keep the part’s action separate. Never spend resources by asking for information.

[Nielsen Norman Group](https://www.nngroup.com/articles/info-tips-bad/) reports a distinction between information and support symbols. Xbox covers [visible focus](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/113) and [distracting motion](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/117). [Fluent](https://fluent2.microsoft.design/components/web/react/core/infolabel/usage) describes persistent information on selection. The [Windows version](../Testing/native-inspection-rings.json) gives the sweep 0.95 seconds. The report trial also accepts keyboard focus. In the game use the pointer. No comparative player test here. Give fresh players one mark each and ask how much the recycler produces. Compare unaided discovery, time and accidental activation.

## The station is the interface

Jake, December 18, after round 72. A mesh that follows the lens can still look like a flat menu. Prefer a recognisable object with shape, finish, motion and fill level. Let the player visit, select and operate the actual part. Apply this visual rule to future screens. Keep numerical text for brief inspection, price and risk when needed.

The first conversion covers the full home port, from the empty berth through construction, fitting, equipment, cargo collection, freight, navigation and departure. Select a district from the arrival view or open the central ring for five miniature models. Fly freely or move between [nine cameras](../../native/Aquila/README.md#station-cameras). Ship operations and rewards still use the same yard transactions.

The mill's outside wall has six collars. A rising amber band shows unfinished work. Completed bands turn green. The tank releases a moving cargo case when collected. Check the port from more than one direction. A moving camera should leave every machine behind. Watch the [Windows route](../Testing/native-orbital-city.json) separately from the older chart, battle and room screens. Their remaining panels need their own passes.

Technique checks on December 18 · Hypercho [diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui), [moving cameras](https://hypercho.com/dictionary/games/cinematic-camera), [focal length](https://hypercho.com/dictionary/games/focal-length) and [surface roughness](https://hypercho.com/dictionary/games/roughness). The timing, meshes and camera mounts are project choices. Knowledge Hub original lookup card <code>s_822acb0055dadf94290180592fb804d5c47f3cecc5b69a438f90bff5ada68bfc</code>, version <code>sha256:7533809ee4624db8feee6d81f4cc4234b723e13d2663e3559e618ce78eaa9993</code>, bytes 1775–3801. First-page searches for diegetic interfaces and camera orbits gave no tested placement for this port. The camera research introduction was a prompt, not test data.

## Base modules

Jake's direction, December 18. Some recovered loot belongs in a specific socket at a galaxy's home base. Installing it can start production at a stated rate or switch on a local service. The player should see the change and know what the hardware does before fitting it.

The first Windows version awards hardware alongside sealed cargo at successful extraction. Each base recovers each type once. Keep all normal crate rewards. Loss, freight, retries and duplicate finds give no extra equipment. The player can remove a module without destroying it.

| Socket | First qualifying extraction here | While installed |
| --- | --- | --- |
| Industry | Green or higher | Recycler produces one local supply per real minute and holds six. Collect in port. |
| Logistics | Blue or higher | Relay cuts new outbound freight from two shifts to one. Cost and amount stay fixed. |

A first blue shipment qualifies for both. A gray-only load earns neither. The thresholds, output, offline accrual, capacity and socket count are prototype choices. [Player controls](../../native/Aquila/README.md#base-modules).

### Ideas to test later

| Possible loot | Where it fits | Decision to test |
| --- | --- | --- |
| Condenser | Processing | Recover industrial water per hour or reserve power for another subsystem. |
| Fabricator | Workshop | Convert local ore into fighter parts or turret magazines. Stop when inputs or storage run out. |
| Salvage scanner | Operations | Reveal the next wave's likely wreck value before risking another fight. |
| Repair gantry | Dry dock | Spend local stock to service one returning hull at a time. |

Keep these as proposals until the systems they support exist. Decide whether upgrades compete for sockets, whether duplicates improve a module and how rarity affects output. Measure production against expedition earnings before expanding it. A full recycler currently covers all but one supply of a stock cutter's seven-supply departure. Passive production cannot award crate milestones.

Reference check · [Loot tables](https://hypercho.com/dictionary/games/loot-tables), [save systems](https://hypercho.com/dictionary/games/save-system) and [in-world interfaces](https://hypercho.com/dictionary/games/diegetic-ui). Output and freight tuning are local choices.

## Playable Windows mode

Jake requested both designs in the game after round 66. Open **Aquila – Extraction** and select **PvE Extraction**. The linked controls describe the live rules. Earlier examples below preserve the design studies. They use different timing, rewards and fleets.

The real-time mode has an expanding orbital city and a local fleet per settled galaxy. The starter cutter has six fitting bays. Founding a base issues its first hull and 15 supplies. The next classes require eight, sixteen and thirty locally secured crates respectively plus the construction cost. Intergalactic freight moves supplies. It cannot unlock ships by bypassing local excursions. The city's third level fits the regional weapon.

In orbit, two robotic teams work while the ship and fighters engage enemies. Clearing the group earns a 120-second break. Each service consumes a matching store and advances the orbit by 20 seconds. These timings replace the four fixed orders in the prototype. Extraction takes four seconds, with combat still active. Escaping secures sealed boxes in the shared Treasure Room and supplies in the origin galaxy. A loss retires the deployed ship. Dock work lets an empty fleet recover.

The automated route took an unmodified cutter through the first group, serviced fighters, shields and guns, and started wave two. It suspended a jump, reloaded and brought home eight crates plus five ore. A different base lost a cutter on danger five and built a replacement. Exact economics, damage and timing are initial tuning. The three-level city, freight and supplies are intentionally compact. Ships have local serials. The campaign has no orbital replays, persistent abandoned wreck fields, robot upkeep or walkable city interiors.

## Jake's direction

Aquila is a PvE extraction shooter. The player equips a large ship like a character for an expedition. The long-term project is a space city with its own fleet in each chosen galaxy. Each galaxy requires its own operational home base. Ships, workshops, inventory and refits depend on that base. Deliberately slow or expensive transfers let established bases help new ones without making local development optional.

Plan a destination from safety. Select a galaxy, a system and a planet. Commit one ship. Start small and earn the large research battleship. Fighters and the salvage shuttle travel aboard it. Allocate capacity to fighter resupply, turret ammunition, shield charges, hull repairs and cargo expansion. What remains in port is safe. Destruction costs the deployed ship and everything aboard. Use a spare hull or build a new one locally. A failed expedition leaves the player's other ships, stock and city intact.

This changes the goal of the earlier standalone match. The loss of a single hull can end an excursion while the player's city continues. Existing match, training and history modes keep their current rules. No conversion of earlier saves is implied.

## Inhabited worlds and robot armies

December 20, 2026 · Round 95 · [Walker staging deck](../../native/Aquila/README.md#salt-reach-on-windows) · [Checks](../Testing/native-landing-plans.json)

The core can choose each walker's opening job at an ocean base before launch. Two physical previews show the mounted weapon or extended wings. Both frames accept Auto, Siege, Assault or Air support. The choice belongs to this expedition. It does not change armor, height, scouts or the one-pack deployment cost. A planned flier walks clear of the ramp before taking off. Live commands still work. No manufacturing costs, negotiations or permanent territory changes are attached to these orders.

December 19, 2026 · Round 88 · [Walker controls](../../native/Aquila/README.md#salt-reach-on-windows) · [Checks](../Testing/native-walkers.json)

New deployments use a pair of large bipeds in place of the tanks. The 8 m frame starts with a siege cannon. The 6.2 m frame starts with a rotary gun and a blunt striking weapon. Both fold their legs while unfolding wings for air support. The two rifle robots and both heavy walkers each carry one scout. Two independent flying drones accompany them. The player can change a heavy robot’s role during the battle. Selecting a different weapon system preserves its height, damage and scout.

A scout can mark the opposing battery, provide support fire and return to the back of the parent robot. A one-way strike uses up that scout. Siege shells take time to arrive. The first breakable building is a three-layer firing position on each side. The rest of the settlement remains intact. A melee attack deals damage on contact during the swing if the target stays close. New orders are part of the saved excursion.

December 19, 2026 · Round 87 · [Mixed squad](../Testing/native-mixed-squad.json)

Both formations field two humanoid rifle robots, two tracked tanks and two drones. Rifle robots lead the drop and fan out to the sides. Tanks keep the road. Drones lift clear of the ramp, bank above the squad and engage at the greatest range. Each class has its own armor, shot damage and firing interval. The spectator can follow any survivor or switch to its optics. A lost drone falls before it becomes a wreck. The cost and extraction rules stay the same. The player cannot yet choose the mix.

December 19, 2026 · Round 86 · [Landing controls](../../native/Aquila/README.md#salt-reach-on-windows)

Start with one defended deposit. The AI core spends a fighter pack for six guard robots. On ocean worlds a dropship lands outside Salt Reach. Tracked guards fan out between the pad and the mine. Six raiders approach from the city. View the battle from either side, ride with the guards or leave a mounted camera to fly over the site. The same battle keeps running when you switch back to orbit.

The site pays once when the dropship returns, up to two danger-grade crates after reserving inbound salvage. They remain at risk aboard the ship. Quitting from orbit suspends the squad with the trip. A jump leaves unfinished work behind. Once a trip ends, the site resets. The squad uses a standard loadout and the same coastal scene across ocean worlds. Manufacturing, reinforcements and persistent diplomacy remain open.

December 19, 2026 · Round 85 · [Local planning trial](http://127.0.0.1:8984/) · [Rules](../../reports/aquila-unreal/shore.js) · [Checks](../../reports/aquila-unreal/shore.test.cjs)

Jake proposed that a local civilization could control access to a resource. The ship’s AI could build a robot army to guard extraction, seize territory or fight a longer war that could destroy a civilization. An inhabited world need not be hostile. Scouting should distinguish uninhabited deposits, contested mines and the territory of a civilization. Keep mining possible on ordinary worlds without an army.

**Proposed game direction.** Let the core issue objectives while machines move and fight autonomously. A swarm of landers descending through the atmosphere would connect orbit to the ground. Follow one down, look through a guard’s eye or pull back to watch the whole front. Orders should attach to the mine, landing pad and foundry on the planet. The orbital clock keeps running whichever camera you use. Before a drop, show who controls the ground, how long the shuttle takes and when the next wave arrives.

A battlefield victory settles control of a site. Conquering the world or destroying a civilization could take several expeditions. A surviving settlement might rebuild or send a fleet. Wiping out a civilization could end resistance while permanently losing access to its workshops and trade. Keep that outcome a deliberate campaign decision. Leave the exact defeat rule, rebuilding and the connection to the [earlier rival concept](../../knowledge/game-direction.md#one-computer-rival) open.

**Round 85, separate report trial.** Its island city needs minerals for sea walls. Sharing earns a crate per wave. Defending a private claim earns two if the line holds. Two assault squads can occupy the foundry. That costs the first pickup, adds one incoming hit per wave and raises later pickups to three. Occupation ends on withdrawal. No lasting diplomacy, civilization destruction or planet changes in this example.

Four kits buy guard squads, two assault squads as a pair, or shield capacity. Fighters intercept two hits in orbit or add two defense on the surface. The trial resolves each wave and pickup together. Extract between waves with the crates aboard, up to ten. A destroyed ship secures nothing. Real-time extraction during combat remains part of the Windows design. No changes to game saves, starter robots, campaign balance or the Windows build.

The [test](../../reports/aquila-unreal/shore.test.cjs) explores 405 distinct decision states, including their last event, and 1,248 accepted actions. It checks immediate extraction at each state, the four-kit limit, losses, cargo capacity, terminal states, forecasts and reset. These are rule checks. Balance and playability need player testing.

Reference terms checked live in Hypercho’s dictionary · [Risk and reward](https://hypercho.com/dictionary/games/risk-reward) · [Advance warning](https://hypercho.com/dictionary/games/telegraphing) · [In-world controls](https://hypercho.com/dictionary/games/diegetic-ui). The example and all values are local proposals.

## Waves over a planet

Jake's direction after round 65 supersedes the original trial's free research ship. The exact starter is open. Planetary visits have an initial wave. System danger determines its makeup and how later waves escalate. Longer stays yield more planetary resources and more wrecks to collect. After each wave, give the ship a short window to repair the ship and fighters. Allow an extraction attempt from arrival onward, including during combat. Only the ship that returns secures cargo.

**Recommendation.** Show the first two groups at the dock. In orbit, show the inbound group and time remaining. Let higher ship classes overpower familiar routes. Keep the wave schedule independent of the ship chosen. Put opportunistic looters inside the announced group so players can trust the repair window. The first two minutes after clearing a wave give the player four choices in this example.

| Time remaining | Opportunity |
| --- | --- |
| Two minutes | A wave of five scouts leaves five small wrecks. The miners are still working. |
| Thirty seconds | Three collection orders later, eight crates sit aboard. Six scouts and a gunship are coming. |
| Extract now | Secure eight, enough for the first corvette in the trial. |
| Wait unprotected | Collect a ninth, then lose the cutter even if you try to escape after that first hit. |
| Spend the last order on shields | Ride out the first pass and leave with nine. Finish the fight while salvaging to leave with ten. |

These are [model](../../reports/aquila-unreal/waves.js) outcomes at danger one with the balanced cutter. Time advances only on orders. Each fight takes two 30-second passes. Four service orders fit between waves. Mining delivers at 30 seconds and once per minute thereafter, subject to space. Wreck collections take an order and can run under fire. Every class of enemy leaves cargo. Service kits restore hull, fighters, shields or ammunition. Leaving during combat takes one reduced hit. Leaving in the break is safe. No new cargo arrives during departure.

The sample shipyard builds cutters, corvettes, frigates and research battleships for 4, 8, 16 and 30 secured crates respectively. Each new class unlocks the next build option. A lost ship leaves other hulls and local progress intact. Dock shifts can fund a cutter after total loss. This trial uses one base, five sample systems, three fits and free refills at home. Travel, freight, individual combat physics and persistent saves are outside this model. Reopening resets it. Exact hull names, wing sizes, rewards and times remain open.

[Checks](../../reports/aquila-unreal/waves.test.cjs) compare mid-fight extraction, successful service, lethal delay, capacity, rebuilding, unlocks, enemy fleets and loss. Across 5,000 seeded trips, 63,940 possible departures were checked against their displayed damage, including 37,156 in service windows. These counts test the rules, not player success rates. General references checked for [difficulty](https://hypercho.com/dictionary/games/difficulty-curve) and [advance warning](https://hypercho.com/dictionary/games/telegraphing). Encounter numbers are proposals.

## A first trip

On the dock, the player sees the assigned hull, its open bays and the supplies that will stay behind. An extra pod physically occupies the same mounting space as a repair locker. A projection over the loading ramp shows where the ship will go and what is exposed. The ship's inventory becomes the one source of truth for the excursion.

In orbit, a shuttle delivers four crates. The Treasure Room holds them behind seals marked **In transit**. Rival salvage craft approach the wreck. A second trip might fill the hold. The last shield charge might also be the only way to survive the jump home. Keep flight and turret control autonomous. Give the player decisions about cargo, supplies, retreat and extraction.

At the home dock the seals clear, the robots unload the crates, and the player can open them. Spend recovered material locally on supplies, a better yard or a spare ship. A replacement has a new identity. The lost hull keeps its own history.

## Suggested rules to test

| Moment | Proposal |
| --- | --- |
| First visit | Allow scouting on the map. Require founding a local dock before launch. Decide later how the founding kit arrives. |
| Loadout | Let local workshops pack supplies. Unused stores return with a surviving ship. |
| Retreat | Leave the immediate firefight. Repairs spend carried material. The haul remains exposed. Raiders still work the field. |
| Extract | Survive the departure. Only arrival at the origin base releases cargo and surviving equipment. |
| Destruction | Retire the old hull and its carried inventory once. A wreck cannot duplicate cargo credited at home. |
| Empty fleet | Allow local dock work using scrap. It must be possible to build the next ship without first owning one. |
| Freight | Reserve stock at dispatch, charge freight separately and deliver once after travel. Keep regional manufacturing tied to local technology. |

## Development boundary

The earlier [round 65 model](../../reports/aquila-unreal/extraction.js) runs only in the report tab. It compresses automatic engagements into turns with visible damage forecasts. It uses two sample galaxies, two routes per base, a temporary research hull, a six-bay fit, one supply unit type and automatic repairs at home. Each crate stands in for two supplies. An extra bay costs ten supplies. A ship costs eight. Freight sends four supplies at a cost of six and takes two completed excursions or dock shifts. All values are examples. Closing or reloading the report resets the trial. This is not a game save.

The [checks](../../reports/aquila-unreal/extraction.test.cjs) cover extraction, losing eight crates, using a spare, rebuilding, local yard growth, travel restrictions, freight and 50,000 repeatable actions. They test accounting in the model. They establish no balance target or performance claim.

The native mode uses a separate [campaign journal](../../knowledge/architecture.md#pve-extraction-on-windows). The original Star Atlas still credits at shuttle return. Do not migrate simulator wins or a sandbox site into a deployment.

Reference check · [Core loop](https://hypercho.com/dictionary/games/core-loop), [risk and reward](https://hypercho.com/dictionary/games/risk-reward) and [save systems](https://hypercho.com/dictionary/games/save-system). General design references only. Jake's direction sets the rules. Costs, encounter damage and recovery options still need playtesting.
