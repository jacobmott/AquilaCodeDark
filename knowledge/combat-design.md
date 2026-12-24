# Combat design discussion

2026-11-15. Combat vision agreed; first projectile encounter implemented. Exact balance and broader systems remain open.

## Extraction priority

Jake put fighting and the [main extraction loop](../Docs/Plans/PVE_EXTRACTION.md#combat-and-extraction-first) first on December 21, 2026. Keep quests occasional. The [carrier simulator](#combat-helm-in-the-windows-simulator) already supports recall. In extraction, [fighters](../native/Aquila/Source/Aquila/AquilaOrbitBattle.cpp) pursue enemies independently of the flagship's hold order. Preserve automatic targeting.

## Guard targeting

[Two matched landings at Salt Reach](../Docs/Plans/FEATURE_DIALS.md#guard-targeting-at-salt-reach) separated ship protection from guard survival. The existing practice dial favors drones attacking an exposed dropship. At 300% it saved Gold three hits. Neither crew kept a guard alive. No change to campaign targeting. If trying a retreat, compare the four surviving guards before wave three with the lone guard at Gold’s recall.

## Fitting the reviewed carriers

**Next duel** is available after a single carrier wins a moving simulator fight, outstanding shots clear and its returning fighters land. The winner carries its wing and any open slots into the next fight. Keep numbered gaps through repeated wins. A carrier with no fighters fights alone. Each carrier has its own latest pre-service simulator save. Reopening it repeats service without changing the checkpoint. **Replay duel** starts fresh. A draw cannot continue. No campaign changes or recovery from the losing carrier. [Windows checks](../Docs/Testing/native-next-duel.json) · [How to play](../native/Aquila/README.md#next-duel-on-windows).

Service restores returning fighters. Only a completed [machine shop order](architecture.md#shared-shop-parts) fills a vacancy. One set of parts per carrier lasts across the three-duel trial, even when the winner changes. The [six Windows comparisons](../Docs/Testing/native-shared-parts.json) began with one empty turret slot per carrier. Both lost a fighter during play. Compare choices from separate copies of the same win.

A fresh duel restores both rosters. Jake approved [a separate two-battle exercise](../reports/game-direction/DECISIONS.md#round-387-tests-the-surviving-fighter). For this exercise, the carrier and numbered berth identify each fighter. Keep both slots even after a loss. A vacant slot has no active craft or wreck. Record damage and both ammunition counts at docking, before service starts. Reopening that checkpoint starts automatic repair, then resupply. Check readiness before launch because ordinary launch also fills ammunition. Neither expedition journal participates. [Approved flight behavior](../Docs/Testing/native-carrier-fighter-swarm-feedback.json).

In the full-carrier simulator, a projectile sweeps between consecutive positions against the defender’s moving, fitted model. Charged conforming shields stop regular rounds at entry. Phase rounds continue to the first solid impact, including on the bow and stern. A disabled carrier remains solid through its six-second final transmission. Fire starts at the fatal hit and spreads before breakup. The two reserve plates per carrier each absorb up to 210 damage units to preserve the stock duel’s conversation time. [Windows checks and both final calls](../Docs/Testing/native-carrier-surface-breakup.json).

Jake approved the breakup and drifting wreckage for Delta Tree and Glacier Tongue. Each breaks into seven painted sections of its fitted hull. Scorched webs and ribs give the open seams depth. Each section inherits the carrier’s velocity and turn at breakup, plus its own separation and spin. Fire and sparks move with the torn edges. The last fire dies after 48 simulation seconds. Small scraps disperse sooner. The large pieces survive for the encounter and stay in place during pause. A new ordinary save can restore their age and motion. [Owner feedback](../Docs/Testing/native-carrier-wreckage-feedback.json) · [Both wrecks in Windows](../Docs/Testing/native-carrier-wreckage.json).

Jake accepted the cracked twin barrel and chipped sleeve. The damaged bore gives off a short flame and a gray wisp. Heat belongs to the exposed alloy and follows that barrel’s own break time. In the turret trial, a breach reaching the power unit gives off intermittent blue-white arcs at the exposed terminal. A breach through empty space leaves the wiring quiet. [Windows evidence on both ships](../Docs/Testing/native-carrier-damage-effects.json).

Jake approved automatic turret deployment and retraction on Delta Tree and Glacier Tongue. [Owner feedback](../Docs/Testing/native-carrier-stowing-turrets-feedback.json). Each ship opens the original deck panels, raises its 60 turrets, then aims. The first shot waits for full deployment. The guns stay up between volleys. Hold Fire, leaving engagement range, or the fight ending can stow them. An equipped interceptor can stay active through incoming rounds. Each full transition takes 1.5 simulation seconds. A reversal continues from the current position. The fitting screen shows installed guns for inspection. Empty mounts keep their painted hatches. A separate continuous hull carries the shield across the openings. [Automatic stowage and both free-flight comparisons](../Docs/Testing/native-carrier-stowing-turrets.json).

Jake wants 60 independently swappable guns on each battleship, flush with the local deck. Each swivels through 360 degrees and tips through 360 degrees on its own fixed center hinge. The four shared gun shapes retain Delta Tree's ivory and bronze finish and Glacier Tongue's silver and indigo finish. Mirrored mount positions follow the exterior plates. The covers retract below a dipping barrel. The comparison viewer and Windows game use the same fitted art. [Current mount layout](../Docs/Plans/ShipHulls/carrier-flush-mounts.json) · [Current visual and game checks](../Docs/Testing/native-carrier-flush-turrets.json).

Twin turrets and kinetic cannons record each shot at its physical mount and barrel. A twin burst alternates between two barrels. Each barrel now travels 16 mesh units and returns in 0.26 seconds. The kinetic barrel travels 27 units and returns in 0.52 seconds. The swivel and hinge remain fixed during recoil. Holding fire prevents new flashes. Refit and replay clear prior shot events. A narrow tracer leaves the bore and stays visible at range. [Original firing study](../Docs/Testing/native-carrier-firing.json) · [Current effects and Windows footage](../Docs/Testing/native-carrier-impact-effects.json).

Jake approved both energy weapons’ firing effects on Delta Tree and Glacier Tongue. [Owner feedback](../Docs/Testing/native-carrier-energy-firing-feedback.json). The plasma caster opens a violet ring between its forks for 0.32 seconds and sends a slow globe across the gap. Each pulse repeater shot lights all three forward emitter faces for 0.125 seconds and sends one narrow mint bolt. These colors come from the fitting range. Both ships retain their own gun finish. An interceptor carries its firing weapon’s identity in flight, including after refitting. Both families use the battle clock. Each ship’s opening shot reached the opposite shield in the isolated Windows exchange. [Close shots, duel and full batteries](../Docs/Testing/native-carrier-energy-firing.json).

Each ship starts with 20 burst turrets, 20 kinetic cannons, 10 plasma casters and 10 pulse repeaters. **Choose mount** selects any numbered gun in fitting. Delta's sculpted bow guns are gone from the combat hull. Bow replacements and every other turret use the normal inventory and firing systems. Existing expedition journals retain their saved combat state. [Battery and mount IDs](../Docs/Plans/ShipHulls/carrier-batteries.json).

Earlier studies used fixed columns, then paired telescoping columns. Round 315 supersedes their raised layout. [Round 313](../Docs/Testing/native-carrier-turret-columns.json) · [Round 314](../Docs/Testing/native-carrier-articulation.json).

## Confirmed direction

- A destroyed ship leaves visible debris after its explosion clears. Delta Tree and Glacier Tongue now leave recognizable torn sections of their own hull. Each future ship class needs debris matched to its shape. [Ship wreckage backlog](../Docs/BACKLOG.md).
- The [Combat Simulator](game-direction.md#combat-simulator) uses the same equipment and combat rules as a match. A repeatable arena lets players compare builds and lets developers check balance changes without starting a universe.
- Weapons acquire targets, aim and fire automatically. Players change operating modes at consoles, never aim or lock manually.
- The player commands the battleship through decisions; its helm steers and navigates automatically.
  Manual capital controls remain in source but are hidden and gated. This supersedes the earlier manual-override proposal.
- Deliberate battles leave time for tactics and strategy. Impacts should feel fast, explosive and visually satisfying.
- A powered shield stays faintly visible. Its rounded shell follows the ship’s proportions. A hit brightens the point of contact. Mark hull hits on the struck plate. A destroyed ship ends in a large explosion. The owner refined the shield direction during the Windows duel on November 22.
- The starting research battleship is capable, but begins at its lowest offensive and defensive level.
- Ordinary available weapons must be projectiles with meaningful travel time. Shots can miss or face suitable defenses.
- Remove hitscan and effectively instantaneous long-range attacks from the available combat design.
  The current pulse lance does not fit. Retain such weapons only as future, exceptionally rare equipment with major cooldowns.
- Capital ships should expect to take hits. The starter has one simple energy shield that absorbs a few hits before failing.
  Exact capacity, what constitutes a hit, recharge and hull durability remain untuned.
- Future defense progression includes capacity, sustain, shield types, multiple shields and special armor that can replace shields entirely.
  Reactive armor and shieldless builds are explicit future directions; their damage rules remain open.
- Guidance can be disrupted. A missile that loses lock should no longer perfectly follow the target.
  Owner examples: continue straight or travel toward the last known position; exact behavior remains undecided.
- Individual physical turret mounts have a finite maximum. Each turret can have its own levels and upgrades.
- The original November example used two starter turrets and roughly thirty mature mounts. The December carrier decision above supersedes those counts.
  The owner's year of play illustrates long-term growth. Weapon levels and unlock timing remain open.
- Existing full 3D movement, bridge/exterior command, home/research/carrier roles, visible shields and eventual crew sorties remain settled.
- Owner accepts the proposed weapon families as a design direction; exact roles, values and unlocks remain open.
- Every weapon must visibly fire and feel cinematic, including basic starter guns. Spectacle can grow with weapon level.
  Autocannons should show a recognizable stream of individual bullets/tracers toward the target.
  Showing a representative subset is acceptable if needed for performance; weapon use must remain visible.
- Weapon/defense compatibility must allow complete protection against unsuitable attacks, including genuinely zero damage.
  The owner's wood-versus-metal example describes a gameplay relationship, not a universal real-world material claim.
  Configuration and weapon choice must matter; some loadouts cannot damage particular defenses.

Earlier design confirmation: "Yes, I agree with that." The discussed visual and defense principles are accepted.
This includes cinematic launch/travel/contact, quality-independent outcomes, separate damage type/penetration/amount, layer-specific defenses,
no hidden chip damage through complete protection, readable blocked hits and automatic use of known effective equipment.
Specific formulas, thresholds, art, discovery rules and upgrade costs remain open; example matchups are not a final balance table.
This confirmation settles the design vision, not a new playtest or a request to implement every progression system now.
The earlier beam-family proposal and unanswered pace choice are superseded by this direction.

## Ammunition, targets and hit effects

Jake observed that carrier volleys look as though every gun hits one spot. Each offensive mount currently aims at the opposing ship’s center. The kinetic cannon adds a motion lead. Different muzzle positions, hull geometry and movement can shift the visible impacts. The game records the contact point for effects. It resolves shield, armor and hull damage for the ship as a whole. A gun bank has no separate damage state. [Source inspection, existing Windows footage and design sketch](../Docs/Testing/native-carrier-targeting-review.json).

Jake clarified in round 325 that ammunition should guide each gun’s automatic choice of target. Shield strength is shared across the ship. Guns whose rounds stop there can aim near the ship’s center. In the same volley, guns whose rounds bypass the shield could aim at a specific visible turret, then another. The shield can remain fully charged during those attacks. This supersedes the round 324 choice between general spread and damage to an exposed gun bank.

The observer should recognize the ammunition and its actual damage from the hit effect. A shield-stopped round flares on the shield. A phase round crossing a shield causes no shield hit. If it reaches plating, its impact should distinguish an armor deflection from damage to the part it struck. Missing the hull produces no damage burst. Phase rounds already bypass shields, and reinforced armor can stop them. Target selection by ammunition, individual turret damage and the exact look of each impact remain design work. [Owner direction](../reports/game-direction/DECISIONS.md#round-325-ties-aim-and-hit-effects-to-ammunition) · [Existing ammunition checks](../Docs/Testing/native-phase-rounds.json).

### How a turret takes damage

In round 326 Jake asked what each hit would look like, which parts would come off and when the gun would stop firing. An active enemy turret is a likely priority for a gun with compatible shield-bypassing ammunition. The observer should be able to follow the damage between hits. [Owner direction](../reports/game-direction/DECISIONS.md#round-326-defines-the-turret-damage-question).

Jake wants players to judge damage and approaching failure from the condition of the equipment. Any internal accounting stays hidden. A hole through the housing, torn barrel and exposed metal can show a gun is badly damaged. A surviving barrel can still return fire. The missing metal must remain visible after the brief impact effect clears. [Owner clarification](../reports/game-direction/DECISIONS.md#round-327-keeps-damage-tracking-hidden) · [Barrel fracture direction](../reports/game-direction/DECISIONS.md#round-339-breaks-the-barrel-at-the-hit).

Round 326’s 18-point example and three six-point hits were illustrative design arithmetic. Jake has not set turret durability or a fixed number of hits. The earlier gauges have been superseded as a player presentation. The round 326 build resolved damage against shipwide health. [Earlier design example](../Docs/Plans/ShipHulls/carrier-turret-damage-study.json).

### Which parts still work

For each ship’s twin turret, a barrel can fire when it still works, the turret has power and a round is loaded. Resolve a hit against the part it reaches. Losing one barrel leaves its twin available if those conditions hold. Losing shared power silences both, even with ammunition aboard. A turret-wide health total is unnecessary. This direction concerns turrets. The previously agreed shield and hull rules have their own scope. [Jake’s component damage direction](../reports/game-direction/DECISIONS.md#round-328-makes-turret-damage-depend-on-which-part-fails).

Show the effect that belongs to the failure. A power loss can spark before the gun falls silent. A broken barrel stays visibly broken while the surviving barrel recoils. If the ammunition supply spills, loose rounds and torn metal can drift through the breach. Losing that supply prevents reloading. If ammunition ignites, a larger secondary burst can break more parts. Spillage and ignition are distinct possible outcomes. Jake has not specified ignition conditions, odds or the fate of an already loaded round after a feed failure.

### What a breach exposes

Jake wants the power supply and the rounds present at the gun modeled inside the turret’s protective shell. Each visible part should occupy the space where a shot can hit it. A breach through empty space can expose intact equipment and leave the gun firing. When a shot tears through a part, the player should see its damaged or missing pieces through that opening. The same part’s condition governs what the turret can still do. [Owner direction](../reports/game-direction/DECISIONS.md#round-329-puts-hittable-parts-inside-the-shell).

Both carriers’ twin guns have a housing and two moving barrels. Ordinary battles resolve hits against shipwide defenses and hull. Each carrier’s isolated twin trial models the power unit, loader and local rounds. A practice shot that gets through the defenses can reach the parts in its path. The breach stays open after the flash. [Windows trial](../Docs/Testing/native-carrier-turret-trial.json) · [Earlier visual study](../Docs/Plans/ShipHulls/carrier-visible-damage-study.json).

### How the turret gets ammunition

Jake wants a room inside the ship to hold the reserve for guns that fire physical rounds. A modeled feed connects that magazine to the automated turret. In a cutaway, the observer should be able to follow the connection from the room to the gun. A local spill accounts for rounds actually present at the breach. Rounds still in storage remain there. The number of magazines, which guns share them and their capacities are open. [Owner direction](../reports/game-direction/DECISIONS.md#round-331-feeds-automated-turrets-from-a-shipboard-magazine).

The Delta exercise uses one magazine, one tube and one twin turret. Each supply round occupies one place at a time. Interrupting a delivery holds the round in the tube. The working gun can finish the rounds already loaded. Empty barrels wait for the next delivery. Restoring the feed resumes automatic reloads. A local spill or ignition affects the ammunition at the gun. The 12-round reserve and loaded-round behavior are prototype choices. [Windows checks and footage](../Docs/Testing/native-carrier-turret-trial.json).

### First playable turret test

Round 332 put one of Delta Tree’s fitted twin turrets into a separate Combat Simulator exercise. Eight repeatable cases cover supply, shields, armor, an empty breach, one surviving barrel, power loss, a spill and ignition. The gun uses the game’s firing and recoil events. An incoming practice shot resolves against the normal defenses before the trial checks the displayed parts. Spill and ignition are separate presets. The next check is a normal duel at the observer’s usual distance. Glacier and the other gun families follow. [Playable trial](../Docs/Testing/native-carrier-turret-trial.json).

### Ship-specific turret fittings

Jake accepted the appearance of all eight fittings in round 335. [Visual approval](../reports/game-direction/DECISIONS.md#round-335-accepts-the-turret-art-for-both-carriers).

Rounds 333–334 gave each carrier a different exterior for each of its four gun families. Delta carries ivory shells, bronze trim and graphite recesses. Glacier carries overlapping silver shells and indigo panels. The fitted collar meets the painted deck. Both covers stay closed under a level gun. When it tilts through the deck, the covers use its actual moving bounds. The twin barrels recoil independently. The caster and repeater use separate moving emitter assemblies. The three repeater flashes begin at their three visible ports. All 60 mounts still close under each carrier’s original hatches. [Art, Blender fits and private Studio originals](../Docs/Plans/ShipHulls/carrier-turret-art-sources.json).

Both simulator twins now run nine cases. In the exchange, two working guns fire at each other. The exercise maps two incoming hull hits to marked parts, giving the observer repeatable damage. After a hit on one barrel, its twin fires again. A later hit reaches ammunition at the gun. It can ignite, open the casing and stop both barrels. In round 334 all eight exteriors fired and recoiled in ordinary duels. That build still resolved ordinary damage against shipwide defenses and hull. [Windows firing and damage checks](../Docs/Testing/native-carrier-turret-art.json).

### Proposed combat helm movement

The regular Windows simulator flies both hulls under individual engine thrust. Delta uses six stern outlets and Glacier uses seven. Each hull also has two bow brakes and four side jets. The original helm followed course legs. A powerless ship continues its existing drift and spin. Stern cameras follow position and keep the player’s chosen angle. [Mounted engines and Windows cutoff](../Docs/Testing/native-carrier-propulsion.json).

Jake’s round 354 review calls for visible movement across an ordinary fight. Show the carriers coasting between burns. Side thrusters can turn a hull while its existing drift continues. Tie main-engine brightness to thrust and let opposing thrust slow a closing ship. From a wide observer camera, the changing bearing and spacing should show what each helm did. A camera following one ship keeps the player’s chosen viewing direction. Matching velocities can leave the ships at rest relative to each other. The round 353 turret comparison deliberately uses Hold. The round 354 browser sketch illustrates the proposed moving duel. [Jake’s review](../reports/game-direction/DECISIONS.md#round-354-calls-for-visible-carrier-movement) · [NASA on coasting between burns](https://science.nasa.gov/learn/basics-of-space-flight/chapter4-1/).

### Combat helm in the Windows simulator

Each fitted carrier has two spare armor plates and two echo decoys. Damage to a worn hull section can release a spare there. Its coverage wears away under later hits. An echo can lure a fighter’s guided round to a false target. Ordinary turret fire keeps its course. Removing equipment during a fight preserves its spent inventory. Replay begins a fresh encounter. [Matched duels and live fitting](../Docs/Testing/native-carrier-deployables.json).

Jake wants one or two starting fighters and room to grow toward ten per carrier. The simulator starts with two. Each design comes from its carrier’s painting and clean hull, followed by fighter drawings, one Studio model and an editable Blender fit. Each fighter has its own hull-shaped shield, persistent hull damage and berth. A phase round crosses a charged field and can hit the metal inside. Hull gaps stay open to incoming rounds. Each carrier sequences launch and recovery through its side gate. Survivors land and rearm. Lost fighters leave three drifting sections of their own painted hull. Campaign unlocks and replacements remain open. [Drawings, costs and meshes](../Docs/Plans/ShipHulls/carrier-fighter-art-sources.json) · [Windows checks](../Docs/Testing/native-carrier-fighter-models.json).

Jake approved both wings crossing the battle, swarming the opposing carrier and turning smoothly through their passes. Fighters circle on separate paths, bank into turns, fire cannon bursts and engage nearby hostile fighters. Each carries 120 cannon rounds in this build. Guided rounds remain separate and can trigger echo decoys. The observer shows the current order and cannon ammunition. An intact fighter can expend its magazine before returning. Recall, severe damage or a defeated opponent can also send it home. Returning craft circle a busy gate. Survivors of a disabled carrier regroup near their own drifting wreck. Recovering stranded fighters remains open. [Combat passes and flight checks](../Docs/Testing/native-carrier-fighter-swarm.json) · [Owner review](../Docs/Testing/native-carrier-fighter-swarm-feedback.json).

Lethal damage disables the ship. Its core makes one final call during the six simulation seconds before the hull breaks apart. Delta reaches for the captain. Glacier urges the captain to stay on the channel. Emergency traffic can interrupt either tuned channel and respects the voice mute. Both lines use excerpts from the approved cast recordings. [Windows intercom checks](../Docs/Testing/native-carrier-deployables.json).

The moving duel gives the captain time to talk while the ships trade fire. Bow, stern, port and starboard armor wear independently. Delta starts with an extra port belt and Glacier with a starboard belt. The helm can turn a stronger surviving section toward incoming fire after a hull contact. A turn uses the ship’s engines. Hits on exposed turret components still resolve on those parts. Refitting a belt carries its wear with it.

Either ship can fit a shield recharger alongside the existing single-use reserve. The generator banks a 20-point pulse in 16 seconds under sustained shield pressure. After four seconds without an ordinary hit, its charge rate rises from 1.25 to 3 points per second. Phase rounds can reach the armor without interrupting the generator. The shield draws from one pool everywhere. Fitting the emitter again restores the charge it had when removed. Replay resets the whole encounter. Progression and persistent damage between campaign encounters remain open. [Measured carrier duel](../Docs/Testing/native-carrier-endurance.json).

Each ship reviews actual shot clearances, recent damage and separation twice per simulation second. It turns to clear its working guns when most reporting mounts are covered. It keeps that order until two thirds report a view. With no more urgent reason, the helm circles at the existing 35 km duel distance. Hold and Withdraw override automatic choices on the player’s ship. Both ships use their normal engines and steer in the duel plane.

A damaged working twin or a recently hit hull sector can prompt the defender to turn that sector away. A fresh turret breach gives an opponent a reason to circle toward that sector with phase ammunition or after the shield falls. A hull-sector opening requires the shield to be down. Shield-only hits reveal no weakness. Dead turrets cease to be opportunities. Old sightings expire. Only the selected twin on each ship has individual component contacts. A hull mark identifies where damage landed and grants no extra damage. Neither helm changes the guns’ hit resolution.

The simulator HUD shows each helm’s current reason. In a fixed comparison, **Watch moving duel** releases the helms from rest with the same damage and rounds still in flight. The expedition keeps its existing navigation. Climbing, diving, damage to engine outlets and broader component modeling remain open. [Three tactical cases and Windows measurements](../Docs/Testing/native-carrier-combat-helm.json).

### Barrel contact in an ordinary duel

Each fitted barrel checks its path against its own carrier before it fires. Deck plating, closed hatches and neighboring fittings can cover the shot. A covered barrel keeps its round and burst position. A twin can use the other intact barrel if that outlet clears the deck. When the ship or target moves, the same fitting checks again. Regular shots and projectile interception use the same rule on both carriers. [Carrier sightline tests](../Docs/Testing/native-carrier-sightlines.json).

In round 336 the regular Windows simulator tracks one fitted twin per carrier. Phase ammunition can aim at its exposed barrels. After launch, each round follows its own course. The first intersected surface can be hull, hatch, another fitting or an individual barrel. A nearby pass can miss both barrels. Shield and armor rules still govern whether damage gets through. The flash uses the measured surface contact. The struck barrel stays bent and silent. Its sibling fired 9 more shots aboard Delta and 10 aboard Glacier before a different hit disabled it. Damage survives ammunition changes and clears when the gun is replaced or a fresh duel starts. Power and ammunition damage were still confined to the cutaway in that build. [Regular duel results](../Docs/Testing/native-carrier-spatial-duel.json).

Round 339 changes how that failure looks. Three curved sections of the original tube and two chips from the matching painted sleeve separate at the hit. The torn opening and chipped finish persist. The missing tip leaves open space for subsequent crossings. The stump still stops a crossing. The same fitting displays the result in the cutaway. [Windows replays and close views](../Docs/Testing/native-carrier-barrel-fracture.json).

### Power inside the fitted twin

In round 353 the same turret can stay in the fight with an open casing. A simulated round that reaches the shared power unit disables both barrels. The pale blue unit goes dark and tips inside the opening. Short electrical arcs and smoke come from the broken terminal. A nearby twin keeps firing in both cases. Each carrier has one watched twin. Magazine, feed and loader damage remain in the cutaway. [Playable comparison and firing times](../Docs/Testing/native-carrier-turret-power.json).

### Reading impact depth from the observer camera

The projectile flash expands out from the measured surface in the carrier’s frame. Sparks travel away from the contact. Light accumulates through a three-dimensional cloud and stops at opaque plating. A shell striking the deck beside a fitted twin keeps that gun’s visual scale. The flash grows to the distant combat scale farther across the deck. Whole-ship destruction uses its own effect.

Round 337 froze one actual hit per carrier at 0.0833 seconds. The side, quarter and high views each showed the plume. Looking up through the carrier hid it. Hiding the carrier in that same view exposed the flash again. [Packaged comparison and checks](../Docs/Testing/native-carrier-impact-depth.json).

The original build order follows.

1. Add a power unit and the rounds at the gun inside the shell. Connect that local supply to the ship’s magazine through a modeled feed. Give the turret parts damaged forms that remain visible through the breach. Keep their hit areas aligned as the turret turns and tilts.
2. Let the simulator’s normal rounds register the part they contact after the existing shield and armor checks. A round stopped outside leaves the interior intact. A breach through empty space can leave both barrels firing.
3. Let the damaged part govern actual firing, reloading, recoil and visible effects. A broken barrel goes quiet while its twin can still fire. Power loss silences both. Losing the ammunition supply prevents further reloads. Exercise ammunition spill and ignition as separate repeatable cases. Their eventual odds and the fate of a previously loaded round are still open.
4. Replay the same starting turret at normal battle speed. Compare a shell-only breach with one that also breaks a part. From the usual observer view, check which barrel fires after the flash clears. Inspect the opening up close to confirm that the visible damage agrees. Then fit the same working twin to Glacier Tongue with its own finish. Other gun families follow after that comparison. The resulting part state can later tell a phase gun whether its chosen turret can still return fire.

## Native combat feedback

Jake wants fire at the gun barrel and the point of impact, with a quieter shield ripple. Each shot drives an expanding muzzle blast. The original textured caster forks slide back 13 mesh units and return in 0.42 seconds. The repeater’s three emitters move together by 12 units and return in 0.24 seconds. In the round 323 comparison, a strike lit either surface and a dim blue ring faded around it. Nearby simultaneous hits share one fire effect. Armor throws gold sparks. A penetrating hit leaves an orange patch on the plate. [Owner direction](../reports/game-direction/inbox/20261209T034150Z.json) · [Current captures and checks](../Docs/Testing/native-carrier-impact-effects.json) · [Earlier wide flashes](../Docs/Testing/native-carrier-hit-readability-review.json).

**Ship fitting and projectile defense, round 131.** Both Windows arena ships have 30 selectable mounts. Turret ownership and mount capacity are independent. A turret item carries its weapon, kinetic ammunition selection and optional chip. Moving it between mounts preserves the whole item. Spare lab stock can bring either side to 30 guns. This loan applies to the duel. Acquisition, progression and chip scarcity remain open.

Round 133 changes how players place a weapon. Choose its rotating model in space, then click a port on the hull. The chosen model fits immediately and stays selected for further placements. Inventory rules still apply to every port. [Fitting view](interface-direction.md#windows-turret-fitting).

**Clearing one ship, rounds 137–138.** Clear immediately returns all turret bodies to that ship’s stock, including borrowed bodies. Their ammunition and chip settings reset. Armor, shield and reserve come off. Incoming rounds can damage the exposed hull. Cancel closes fitting at the same point in the fight. Existing damage, airborne rounds and spent reserve charges belong to that encounter. Both ships may start a fresh duel with empty mounts. [Live fitting checks](../Docs/Testing/native-live-fitting.json).

**Reserve Capacitor, round 134.** Either simulator ship can add this enhancement to its standard shield. The first hit that depletes a charged shield restores 100 shield points. Excess damage from that hit consumes the new charge before reaching armor. A second depletion leaves the shield empty. Phase rounds skip both banks. Removing the generator also removes the capacitor. Replaying a duel rearms each installed capacitor. Match acquisition and balance remain open. [Windows defense checks](../Docs/Testing/native-defense-fitting.json).

**Fitting range, round 135.** Each firing sample runs a disposable duel using the selected weapon, payload and chip. A short training shield makes the sequence readable. Standard fire exposes reinforced armor and bounces. Piercing fire exposes it and damages the hull. Phase rounds fly through the active shield before deflecting. Plasma damages reinforced armor. A chipped sample also intercepts an incoming practice shot. The original fight, inventories and journals have their own state. [Fitting controls](../native/Aquila/README.md#combat-simulator-on-windows).

A chipped turret prioritizes incoming kinetic or plasma projectiles before its regular ship attack. Two turrets cannot claim the same shot. The defensive shot travels, and only a completed interception removes its marked projectile. A projectile that reaches a ship first resolves its normal damage. Different weapons and armor stop rules are independent per turret. [Windows lab checks](../Docs/Testing/native-ship-fitting.json).

**Phase rounds and the final volley, round 132.** Either arena ship can fit phase rounds on a burst turret or kinetic cannon. They pass through a powered shield without draining it. A hit on light or prism plating damages the hull. Reinforced armor stops phase rounds in this trial. A round that crosses only the shield and misses the hull does no damage. A chip can intercept phase rounds in flight.

**Carrier shields, rounds 347–348.** Jake wants the field to follow each ship’s hull. An old turret-duel override still selected the comparison oval in round 347. Round 348 removes that choice. A phase round ripples the first surface it enters for 0.42 seconds and continues. A shot through open space leaves the field quiet. A standard shield hit lights the plating-shaped field. [Hull profiles and both replayed crossings](../Docs/Testing/native-carrier-conforming-shields.json) · [Earlier passage trial](../Docs/Testing/native-carrier-shield-passage.json).

**Impact colors, rounds 349–350.** Jake approved blue-white when a round stops against the shield. Keep the contact bright and the wave across the hull-shaped field dim. A damaging hit on metal throws hot orange sparks and fragments carrying the ship’s paint. A phase round opens a thin cyan ring and continues to the next physical surface. Compare shield stops and hull strikes at normal speed from one camera per ship and distance. [Windows evidence](../Docs/Testing/native-carrier-impact-colors.json) · [Earlier direction on shield brightness](../reports/game-direction/inbox/20261209T034150Z.json).

Jake accepted the finished effects on both carriers in round 351. Use the reviewed Windows duel as the visual reference. [Jake’s approval](../reports/game-direction/DECISIONS.md#round-351-accepts-the-finished-impact-effects).

Destroying a ship stops new attacks against it. Its incoming rounds remain live. Each surviving chipped turret keeps its own cooldown and can acquire those rounds after the explosion. A late round can still decide the duel. [Windows test results](../Docs/Testing/native-phase-rounds.json).

Light plating accepts every payload. Reinforced armor blocks standard kinetic rounds and takes 75% of piercing damage. Prism plating stops both plasma weapons and takes kinetic damage. Shields absorb every payload first. These values are provisional.

**Hull-shaped shield trial, round 126.** The owner asked to try a slightly enlarged copy of the ship as its shield. The Windows arena offers **Ship mesh** and **Oval** on the live duel panel. Ship mesh follows the actual plates, turrets and gaps between the side sections. The test uses one uniform scale of 1.08 about the ship’s pivot. Switching while paused shows exactly the same strike on either surface. Both keep faint idle light and brighten at contact. The expedition uses the fitted oval pending the owner’s comparison. [Windows trial](../Docs/Testing/native-mesh-shield-trial.json).

The oval fits around the hull and turrets. An elongated hull gets a long oval, a tall hull gets an upright oval, and equal dimensions give a sphere. Both shield styles send a ripple from the point of contact. Depletion lets the last ripple fade. A shieldless ship has a bare hull. Gold sparks mark an armor deflection. A penetrating round heats the struck plate and throws orange fragments. One shot can exhaust the shield and damage the hull.

At zero hull the ship disappears into an expanding fireball. Smaller blasts run along its length, followed by a shockwave and cooling fragments. Effects use real elapsed play time at both duel speeds. Pause holds them in place. Replay clears them. [Windows controls](../native/Aquila/README.md#combat-simulator-on-windows) and [packaged visual checks](../Docs/Testing/native-combat-feedback.json).

## First implemented projectile encounter

Owner's "Yes, that sounds good. Proceed" authorizes round 27's starter encounter. The local implementation replaces instantaneous hits on both sides.
Two automatic kinetic turrets visibly launch traveling rounds with muzzle flash/recoil. Contact resolves shield, armor and hull damage.
Standard rounds drain Sentinel's shield but fail against its reinforced armor. The ship stops new ineffective launches after a blocked hit.
Practice ammunition can switch to piercing rounds, which damage the armored hull. No manual target lock or trigger is required.
Already launched rounds keep their trajectory and ammunition; Hold fire blocks new launches only.
Both sides have one simple shield. Shields do not recharge; ammo is unlimited within this temporary practice exercise.
Prototype ammunition choices are test loadouts, not a progression system or approval of exact starter inventory.
Fixed steps, swept collision, bounded reusable projectile/effect pools and quality-independent combat support the first slice.
Specific values are implementation choices, not final balance. Missiles, counters and the upgrade tree remain future work.
See [architecture](architecture.md) and [verification](../Docs/Testing/projectile-combat-verification.json).

Round 29: owner reports that projectiles and the existing prototype work well. This is owner playtest acceptance of the preceding encounter.
Owner also requests automated battleship movement driven by decisions, retaining but hiding manual controls.
First helm orders cover destinations, holding position, maintaining 35 km combat distance and withdrawing to 85 km.
Those distances are provisional practice behavior. Broader enemy tactics remain open.
Weapons remain independently automatic; a navigation order does not change the firing mode.

## Recommended combat rules

These are proposals supporting the owner's direction, not additional approved mechanics.

1. **Damage follows arrival.** Launch creates a traveling munition; damage occurs only on contact or a valid detonation.
   Automatic aim predicts motion, but never guarantees a hit. A cosmetic tracer cannot hide instant damage.
   Balance travel time against combat distance and movement, rather than literal interstellar travel speeds.
2. **Guidance has limits.** Give missiles finite speed, turning ability, seeker range and lifetime.
   Proposed lost-lock baseline: keep the last flight direction without further target updates.
   Last-known-position flight and later reacquisition can be explicit seeker variants; never silently grant perfect tracking.
3. **Helm orders guide the ship.** Explicit hold, range and withdrawal orders govern movement.

4. **Weapons need roles, costs and counters.** Define suitable targets, travel behavior, mounting limits and a weakness for every family.
   Higher levels improve capability without removing every counter. Even fast kinetic weapons must preserve useful travel at engagement range.
5. **Turrets respect their mounts.** Tracking speed, firing arcs and hull obstruction shape positioning.
   Mixed loadouts should be useful. Heavy offensive mounts, small defensive guns and launchers need not share identical requirements.
6. **Automation distributes effort.** Defensive weapons choose incoming threats; offensive weapons choose appropriate hostile ships.
   Account for shots already in flight to limit waste. Hold fire stops new launches; existing projectiles continue.
7. **Defense offers different builds.** Keep the starter shield simple. Later shield sustain, armor and interception offer competing strengths.
   Shields-first damage is the prototype baseline; exact armor, bypass, splash and subsystem rules require discussion.
8. **Both sides share rules.** Enemies use the same physical and equipment limits.
   Bridge/exterior views and graphics quality must not alter simulation outcomes.

## Accepted weapon families

Owner accepts these families as a starting direction. Detailed fictional roles, counters, effects and numbers remain proposals.

| Family | Proposed role and visible behavior | Main weakness or counter |
| --- | --- | --- |
| Autocannons | Reliable streams or bursts of small kinetic rounds; starter general-purpose guns | Travel and limited heavy-armor pressure |
| Heavy kinetic cannons | Fewer, larger solid projectiles with forceful shield and armor impacts | Slow reload and tracking; maneuver between shots |
| Flak / point defense | Small rounds or timed bursts against incoming missiles and light craft | Short range, limited coverage and saturation |
| Unguided rockets | Explosive salvos aimed at predicted positions or an area | No course correction; escape the salvo's path |
| Guided missiles | Traveling threats that adjust course within seeker and turning limits | Decoys, jamming and interception |
| Heavy torpedoes | Large, readable capital-ship threats with powerful impacts | Slow approach, limited ammunition and interception |
| Disruption rounds | Delivered payload temporarily pressures shields, sensors or other systems | Specialized effect, limited hull damage and recovery time |
| Nuclear / siege warheads | Later large projectile payloads with major spectacle and a broad danger area | Scarcity, long reload, interception and unsafe blast proximity |

Point defense is a role fulfilled by projectile guns or interceptor missiles, never an exception permitting ordinary hitscan.
Actual flak bursts and explosion radii would participate in hit resolution; visual effects alone do not inflict damage.

## Cinematic weapon requirements and proposals

Confirmed: all weapon use must remain visually evident, including a basic autocannon's traveling bullet stream.
Starter weapons already need satisfying firing and impact feedback; higher levels increase spectacle without introducing the first visible effects.
Representative visible rounds are allowed when performance requires them. This is not permission to remove projectile travel or damage checks.

Recommended visual chain: mount motion/recoil and muzzle flash; traveling projectile or trail; a response at contact.
Autocannons use separated bright streaks that visibly progress along trajectories, rather than a continuous instant beam.
Heavy rounds emphasize recoil and chunky projectiles; rockets/missiles use distinct launch flashes and trails; torpedoes have readable heavy impacts.
Use visual size and brightness for readability at the ship's camera distances without inflating collision sizes or damage areas.
Effects should correspond to actual firing cadence and projectile progress; do not invent extra damaging shots to thicken a stream.

Prefer reducing secondary sparks, smoke and debris before losing the firing stream, incoming threats or impact verdict.
Where fewer rounds are drawn, preserve the combat simulation and show a coherent subset across the burst.
No quality setting may change damage, accuracy, interception or simulation outcomes. No performance budget has been verified for this design.
Higher-level effects can grow in rhythm, trail richness, recoil and impact detail without covering the battle in glare.
Sound can reinforce the identity, but cannot replace the required visible firing. Exact art and sound remain undecided.

## Defense compatibility and complete protection

Confirmed: some weapon/defense pairings should deal zero damage. This is stronger than a small resistance modifier.
The separation below is accepted as a design principle; exact arithmetic and matchup values are not finalized:

1. Give each attack a damage mechanism, penetration capability and damage amount. Keep these separate from cosmetic spectacle and weapon level.
2. Give each defense layer explicit compatibility, protection thresholds and any remaining resistance.
3. At impact, resolve the layer actually struck. An incompatible attack or failed penetration can deal exactly zero to that layer.
4. A compatible attack that penetrates applies the remaining reduction and damage rules. Exact arithmetic and overflow remain undecided.

Proposed examples, not physical claims or settled balance:

| Attack and defense | Proposed result | Tactical implication |
| --- | --- | --- |
| Light kinetic round against hardened armor above its penetration capability | Zero armor/hull damage | More identical shots do not accumulate hidden chip damage |
| Armor-piercing heavy round against armor within its penetration capability | Can damage the protected ship | Fit a suitable weapon or ammunition type |
| Disruption payload against electronics fully protected against that effect | No disruption effect | Another attack mechanism is needed |

Protection is scoped to the relevant layer/effect, not automatically the entire ship.
A round might damage an outer shield but fail against armor after the shield falls; resolve and display those results separately.
If complete protection applies, do not quietly add minimum damage, armor wear or saturation that bypasses it.
Any later erosion, bypass or disabling interaction must be explicit, with a suitable attack mechanism and clear player feedback.
Upgrading raw damage or firing rate does not automatically change compatibility or penetration; specific equipment upgrades can change those properties.
Avoid making every high-level ship immune to all lower-level gear purely through a global level comparison.

Recommend clear combat feedback: shield absorption, blocked/no penetration, resisted damage or penetration.
Blocked hits remain cinematic through sparks, deflection or shield ripples, without showing a damaging hull explosion or decreasing hull health.
Scanning or observed hits should reveal relevant protection; unknown defenses should stay visibly unknown rather than being silently classified.
Automatic weapons should use known effective equipment/targets and report when no fitted weapon can damage a target.
Player options then include another target, a compatible weapon, help from another craft, refitting or withdrawal.
Do not require manual aiming to exploit these matchups. Targeting policy, discovery and possible subsystem weaknesses remain proposals.

## Progression proposal

Jake proposed recoverable logic modules for the ship’s nearly conscious AI. A module can add a decision the helm knows how to make. Its installed set belongs to each ship. Both current test carriers keep all their abilities. The proposed AI core room puts its logic rack beside the existing weapon fitting controls. Core skills, turret upgrades and equipment have distinct owners. [Ship AI and fitting room](game-direction.md#the-ships-ai-core-room).

Separate three understandable upgrade tracks:

- **Ship capacity:** available mounts, reactor output, cooling, ammunition storage and defense support.
- **Turret development:** each mount's tracking, reliability, reload and handling of compatible weapon classes.
- **Installed equipment:** actual weapon, payload, shield, armor, and countermeasure choices.

Weapon upgrades can increase damage or cadence, but also open specialized roles. Turret levels and weapon selection remain distinct choices.
Capacity creates loadout tradeoffs: thirty mounts should not imply thirty strongest guns firing without limits.
Jake specified a shipboard magazine and a feed for automated guns that use rounds. Storage capacity, supply limits, power and heat tuning remain open.
An upgraded ship can have a durable shield build, armor-focused build or avoidance build without making each universally best.

Growth must preserve deliberate battles at both ends. More guns require corresponding defensive options and readable salvo pacing.
The starter's few shield hits cannot become one late-game frame containing dozens of unavoidable impacts.
No fixed damage, projectile speeds, shield counts, unlock levels, acquisition costs or playtime commitments are approved.

## Next discussion after the first slice

The approved two-turret practice encounter now demonstrates shield failure, blocked hits and piercing rounds.
A basic incoming missile could then prove guidance loss or interception in a separate small step.
That follow-on remains a proposal, not work performed or authorization to build the entire system.

Open choices: tuning the first defense matchup and feedback; starter shield recharge;
mount compatibility and ultimate cap; missile lost-lock/reacquisition behavior;
shield versus armor tradeoffs; ammunition and heat complexity; combat/cruise interaction; friendly fire and splash;
repair, persistent damage, defeat/ship loss, research and acquisition.
No publication, transfer, paid generation or research submission is authorized by this discussion.
