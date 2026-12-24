# Lessons

## 2026-12-24 [J] Explain what a cargo sample orders

Jake asked what he was doing at the [mining bench](Docs/Plans/PVE_EXTRACTION.md#the-last-cut). Each stack sets the miner’s last trip. Seeing the right amount of iron in a prepared flight did not establish that a new player understood this choice. Check whether the player can identify who takes the order and when the crew will leave before pulling the lever.

## 2026-12-24 [J] Try unfamiliar interactions in a local browser demo

Jake likes playing with a small prototype while choices are easy to change. Carry the accepted interaction into Unreal. Check the real campaign outcome separately. See the [Kestrel deck](Docs/Plans/PVE_EXTRACTION.md#kestrel-in-unreal) and [prototype workflow](knowledge/game-direction.md).

## 2026-12-24 [J] Keep the launch control separate from assignments

Jake wanted to see what each order changed. Leave the [guard dock](Docs/Plans/PVE_EXTRACTION.md#choice-feedback) available for returning the drone. Give launch a distinct location. Show the chosen equipment on the recipient and let the guard demonstrate its job.

## 2026-12-24 [M] Check who benefits from a new target

In [two Salt Reach landings](Docs/Testing/native-guard-targeting.json), one redirected shot sequence spared Gold 33 hull points. The last guard fell 29 ticks earlier. Record each ship’s hull, guards left and cargo in orbit separately. Compare the last guard’s time too. Both final guard counts were zero.

## 2026-12-23 [M] Keep crew selection independent of the camera

The [old recall handler](native/Aquila/Source/Aquila/AquilaLandingViews.cpp) assigned the recalled ship to the tracking camera. Follow Gold while calling Blue to catch this. A correct cargo total alone cannot expose an unwanted camera cut.

## 2026-12-23 [M] Match the enemy rules when comparing crew sizes

At [Salt Reach](Docs/Plans/PVE_EXTRACTION.md#one-harvester-versus-two), one machine drew a patrol and two drew waves. The normal solo crew kept all six guards. Under the same waves as the pair it lost all six. Hold the cargo target and enemy schedule constant before attributing a survival difference to speed.

## 2026-12-23 [M] Watch the departure point during a change of scale

The camera backed away from a [growing battleship](Docs/Testing/native-floating-yard.json). A 20 m cutoff hid the nearby shop in one frame while it still filled a corner. Keeping the floor through the expansion let it shrink beside the ship. Check the largest and smallest subjects from the start of the move through the first turn.

## 2026-12-23 [J] Check depth from a second angle

Jake found the [first counter](Docs/Testing/native-pax-counter.json) flat even though every part used world geometry. Check the [actual placement](knowledge/interface-direction.md#diegetic-design-check) before adding detail. In a workshop, walk from the models to the person taking the order. Equipment should pass through the foreground and reveal what lies behind it.

## 2026-12-22 [M] Count separate launches as well as tests

[Round 144 engine logs](Docs/Testing/native-test-audit.md#where-the-time-went) spanned 30.442 seconds for one six-frame preview and 22.674 seconds for fifteen checks in a single launch. The preview spent 23.695 seconds between the result and the final log line. Reuse the full trip where views overlap and group related logic checks when safe.

## 2026-12-22 [M] Compare ship sizes from one mooring

The [first open shipyard](Docs/Testing/native-open-shipyard.json) kept the real hull lengths but moved the cutter much closer. Its 226 m keel at 297 m depth filled almost as much screen as 1,280 m at 1,275 m. Keep the viewing angle, lens and berth fixed when comparing ships. Use the moving camera for close inspection.

## 2026-12-22 [M] Compare a warning against the same live clock

At frame 644 of the [two-ship run](Docs/Testing/native-live-dials.json), the twelve-second gate setting showed 9.5 seconds until wave two. With all defaults active at frame 720 the warning disappeared. Returning to the trial at frame 787 showed 4.8 seconds. Keep the trial handle visible while comparing. A player can check which setting changed without losing sight of the approaching wave.

## 2026-12-22 [M] Show the time left after an order

At frame 1570, the [earlier trip](Docs/Testing/native-techniques.json) showed that a fighter repair needed a pack and 20 seconds. The [same trip with a preview](Docs/Testing/native-systems.json) showed 92.9 seconds left after spending both. A player considering another job needs that remaining time. At the last legal tick, avoid displaying zero when a small positive margin remains.

## 2026-12-22 [M] Keep warnings visible when the camera changes

At [Salt Reach](Docs/Testing/native-techniques.json), wave three showed 3.0 seconds over the road and 1.0 second over Gold’s loading ramp. The [earlier run](Docs/Testing/native-forest-fleet.json) showed the current wave only at the same frames, 1670 and 1729. A signal on the gate alone disappears when following the crew. Check both sides of a camera change against the same clock.

## 2026-12-22 [M] Measure damage beside the arrival clock

In [forest practice](Docs/Plans/FEATURE_DIALS.md#techniques-in-play), the one-second earlier recall preserved 11 hull on Gold. Both runs saved twelve logs and lost all six guards. A faster lift matters even when the cargo count stays the same. For the next guard comparison, hold the recall times and wave pace fixed.

## 2026-12-22 [M] A wave time and a ship loss measure different things

Gold reached orbit 15 ticks after wave four opened in the [Windows run](Docs/Testing/native-forest-fleet.json). Both dropships survived. In the [timing drill](Docs/Plans/FEATURE_DIALS.md#what-the-drill-measures), moving the order 30 ticks earlier put Gold 15 ticks ahead. Compare timing against the same gate. Measure casualties in the real encounter.

## 2026-12-22 [M] Save between dropship returns

In the [two-ship forest run](Docs/Testing/native-forest-fleet.json), one ship had delivered four logs while the other still had cargo at risk. Reload at that point and try each crew first. Jumping early and losing the second ship both kept four logs. Recalling the second ship after its next load brought the total to twelve. Checking only the final total would miss when the first load became safe.

## 2026-12-22 [M] Count the next wave before trusting the guard count

At the [second mine pickup](Docs/Testing/native-timber-barricades.json), the harder site still had five guards, the easier one four. Both ships had full hull strength. The same battleship orders saved six iron at Danger 1 and lost all six at Danger 3. Timber walls stopped 96 damage at both sites. Three guards survived at Danger 1. At Danger 3 the walls only bought another 1.6 seconds. Compare the next wave and time to clear the ground when judging whether to stay.

## 2026-12-22 [M] Compare a late pickup with staying at the same mine

At the [second mine decision](Docs/Testing/native-mine-defense.json) four guards remained and the dropship still had full health. The last guard fell during lift, but the ship escaped with four iron. Staying lost all four. Check the climb separately from the order. At Danger 1 the starter cutter lost all 13 third trips that could launch across 16 opening pairs. The research battleship delayed heavy reinforcements by 24 seconds and saved all 13. That comparison used the ground fight alone.

## 2026-12-22 [M] Follow both ends of the logging crew

The first [campaign harvest](Docs/Testing/native-timber-haul.json) cropped a machine as the crew turned off the ramp. The outer harvester travels farther around the bend. Centering the camera between the two moving end machines kept all three in view on the way out and back. Check both turns with the widest crew.

## 2026-12-22 [M] Compare pickup orders from the same fight

In the first [forest crew trial](Docs/Testing/native-crew-trial.json) every crew lost its dropship before escaping with a second load. After delaying reinforcements and weakening the first patrol, both crews could save a second load at Danger 1 and 2. Fork the same landing after unloading to compare a return order with staying. Keep the same guards and damage at that point. A win on one road does not establish balance across all guard orders.

## 2026-12-21 [M] Test whether the guards can hold a rare site

All 16 opening pairs lost the road during a [three-trip starwood harvest](Docs/Testing/native-forest-scale.json) with starter protection. Six held with 20% more health. Test a full load against the hardest patrol before choosing the guard bonus. Separate the road fight from orbit to see where losses happen, then check the trip home.

## 2026-12-21 [M] Keep the ship rack in view as the robot leaves

In the [three-trip recording](Docs/Testing/native-repeat-logging.json), the same view across the bay shows two, four and six log ends. Holding that view as the empty robot drives away shows which rack belongs to the ship. Check that moment on the first trip, before cutting back to the road.

## 2026-12-21 [M] Check both sides of thin leaves and the whole fall

In the first [forest run](Docs/Testing/native-forest.json), many small leaves rendered black. Giving each side its own normal and separating the two surfaces by three millimetres restored the colors. The first high camera also put the falling pine in front of the logging robot. Looking across the trunk kept the crane and the stump visible together. A framing check that only tests the tree’s endpoints misses that obstruction.

## 2026-12-21 [M] Compare one load and two with the same guards

The first follow-up patrol overwhelmed the danger-one siege and flight pair. The next balance pass left no winning pair at danger two without changing orders. In the [final comparison](Docs/Testing/native-second-load.json), two pairs held at danger two with their opening orders. At danger three, sending available scouts back out turned two losses into wins. Keep a copy of the squad at the decision tick. Compare the same damage, roles and spent scouts across both routes.

## 2026-12-21 [M] Inspect both directions through a new passage

The [mine run](Docs/Testing/native-mountain-mine.json) returned iron even when the mountain blocked the ramp camera. A second angle clipped rock when the miner backed away. Inspect the approach, the reversal and the exit separately. A successful delivery checks none of those views.

## 2026-12-21 [J] Give each resource a visible source

Jake wants to follow robots [doing the work](Docs/Plans/PVE_EXTRACTION.md#places-where-robots-work). A mountain mine needs an entrance and room inside for a robot to reach a deposit, extract material and carry it out.

## 2026-12-21 [J] Follow the units when defining a planet

Jake wants [detailed ground areas](Docs/Plans/PVE_EXTRACTION.md#planetary-areas-and-unit-cameras) wherever units can go. For each new surface view, identify which deployed unit supplies it and what the core can do there.

## 2026-12-21 [J] Prioritize combat and the main loop

Jake wants fighting and [repeat expeditions](Docs/Plans/PVE_EXTRACTION.md#combat-and-extraction-first) to guide the next passes. Keep side quests occasional.

## 2026-12-21 [M] Leave space for the full sweep of a moving ring

The [observatory](Docs/Testing/native-observatory.json) passed both routes while the outer ring crossed the corner of the fish view. Place the camera beyond the largest orbit plus its thickness. Check the turning and reduced motion views separately.

## 2026-12-21 [M] Check both ends of a fixed crossing view

The first reduced motion shot missed the ferry at departure even though the timed [island checks](Docs/Testing/native-islands.json) passed. A broadside view spanning both docks kept the boat visible at boarding, midchannel and arrival.

## 2026-12-21 [M] Check the reunion from both sides of the pier

The first ferry passed every crossing check while an adult obscured the child. The [ferry review](Docs/Testing/native-ferry.json) checks the approach, ramp, walk and reunion separately. Frame the arriving passengers from between the waiting relatives before cutting to their side.

## 2026-12-20 [M] Check the full approach with fixed cameras

The tracking camera kept the shuttle in view, but switching to a fixed viewpoint cropped it above the pier. Backing up both fixed cameras kept the shuttle in frame. The [landing checks](Docs/Testing/native-waterfront.json) also confirm that cancelling the descent leaves the invitation open.

## 2026-12-20 [M] Once a settlement receives supplies it keeps them

The prior depot rule still covers caches kept aboard. An orbital transfer ends that risk immediately. Persist the destination and which stores paid before playing the repair scene. [Rebuilding checks](Docs/Testing/native-rebuilding.json) reloaded a gift during the call and kept a funded repair through a later ship loss.

## 2026-12-20 [M] Check both sides of the ambush receipt

An ally can offer a trail before the ship jumps home. Check the current blast result on that sortie and the port’s warning record on later visits. Only a safe return consumes the depot. [Windows depot checks](Docs/Testing/native-raider-depot.json) covered both paths, including a loss and retry.

## 2026-12-20 [M] Keep an incoming call distinct from a departing ship

Both states block orders. The launch save must preserve the mining and salvage orders while an incoming warning freezes combat. A departure shuts them down. [Windows ambush checks](Docs/Testing/native-crew-warning.json) loaded the warning and resumed a moving ship with the same fuse and course.

## 2026-12-20 [M] Inspect the visible side of a rescue pod

The orbit camera’s right and up axes put positive local depth away from the viewer. Both cabin windows were on the far side despite a passing rescue. Turning the pod toward the bridge exposed them. [Windows checks](Docs/Testing/native-partner-rescue.json) also read the four-supply receipt at port.

## 2026-12-20 [M] Separate a plan aboard from the design a port knows

At Salt Reach, a trade and a reconciliation both give one crate and zero ore. A reload needs the signed plan and the prior visit to tell them apart. [Windows checks](Docs/Testing/native-design-trade.json) confirmed that a loss before return discards the plan. Losing a fitted ship later removes its hardware while the port keeps the design.

## 2026-12-20 [M] Compare refits in a fight that measures the difference

Every cutter sank in the first [rescue trial](Docs/Testing/native-cutter-refits.json). Comparing four sites and three jump timings found a wave where all six runs recovered the crate. Keep the orders fixed between runs. Time the first shot during pursuit and measure shuttle health while holding position. Counting rescued crates alone hides both effects.

## 2026-12-20 [M] Capture the conversation from Unreal’s mixer

The [orbital calls](Docs/Testing/native-orbital-dialogue.json) showed why the test needs both clocks. Let the recording follow the actual voice lengths. Give extraction its own time after the last line. Check the decoded stereo track against the game mix and inspect the first and last frames for cockpit controls.

## 2026-12-20 [M] Reserve the returning load and the next wreck separately

The [recovery test](Docs/Testing/native-wreck-recovery.json) had three crates on the shuttle when the core ordered a fourth from a lost ship. A ten-slot hold then had six spaces free. Keep both reservations through a reload. Once the shuttle picks up the wreck crate, count it only in the payload. If the shuttle falls before docking, leave the crate at the signal and drop only the shuttle’s own scrap.

## 2026-12-20 [M] Test settlement history separately from payout

The [four-trip check](Docs/Testing/native-settlement-memory.json) brought home nine crates at the Choir’s mine and eight at Mera’s on the guard trip. Only two came from either landing. Check the surface award separately from orbital salvage. Test an early jump too. The mine remembers the guards even when no ground cargo arrives.

## 2026-12-20 [M] Check moving signals against the view through the cockpit

The first [Salt Reach receiver](Docs/Testing/native-contact.json) passed interaction tests but a ship showed through the delegate's signal. A solid disc inside the rim separated both delegates from the mounting strut, ships and planet. Compare the reduced-motion view as well. There the fine branches stay still against the same patch of sky.

## 2026-12-20 [M] Keep the orbital horizon inside the sky walls

The [walker deck](Docs/Testing/native-landing-plans.json) passed all click and landing checks with a dark crescent cutting into the planet. At X 1,272 the camera’s 24,000-unit horizon crossed the sky wall at X 25,000. Moving the camera to X 752 cleared the limb. On the 1600 × 900 preview, all 770 pixels at x 765–834 and y 317–327 then exceeded 100 in blue. None did before. Check the whole silhouette at new outlying cameras.

## 2026-12-20 [M] Count shuttle deliveries during service

The [workshop check](Docs/Testing/native-workshop.json) lost the lead fighter and ran a 20-second service. Setting the test cargo total to one then risked overwriting salvage from the destroyed fighter. Keep the existing manifest and add the test crate to its grade and total. Verify the new fighter, receipt reload and paid replacement separately.

## 2026-12-19 [M] Test a robot’s survival separately from its orders

At Salt Reach the new squad won with all six guards. A camera test still required a casualty. Another test expected a destroyed walker to finish switching weapons after reload. Check camera fallback by losing one feed for one lens update outside the film. Prove an early switch finishes while the robot lives. Then compare damage, remaining ticks, poses and rewards on both sides of a late reload, including when the robot dies. [Walker checks](Docs/Testing/native-walkers.json).

## 2026-12-19 [M] Keep a saved squad on its original combat rules

The [mixed squad checks](Docs/Testing/native-mixed-squad.json) restored a tracked squad after infantry and drones joined new trips. Both saves used the same planet and clock. Their formations differed. Check the version before reconstructing the squad. Compare midstride poses, drone bank and fall height on reload as well as the final cargo.

## 2026-12-19 [M] Rebuild the squad without paying the player twice

In the [landing checks](Docs/Testing/native-salt-reach.json), a mid-battle save rebuilt each robot’s track position, aim, damage and shots. A restored victory issued no second crate. Keep reconstruction separate from the cargo handoff. The danger level and clock are enough only while the squad follows fixed orders. Save future orders with their times and keep the old simulator available for older trips.

## 2026-12-19 [J] The player is the ship’s AI core

Treat each robot as a machine the player can build, direct and see through. A view from a body does not make that body the player. Keep the [core’s identity](knowledge/architecture.md#you-are-the-ships-ai-core) consistent in dispatch, the intercom and camera changes. The human captain premise is retired.

## 2026-12-19 [M] Check material density on runtime meshes

The first [command chair and gallery runs](Docs/Testing/native-command-chair.json) completed with passing automation and exit code zero. Both process results still reported a material streaming error. The new rigid models skipped the editor’s UV density calculation. Set the slot density from the real UV scale and check every finish in the packaged game. Keep rejecting results with engine errors even when screenshots look right.

## 2026-12-19 [M] Check the robot before moving off the ramp

Both robots reached their posts, yet the first Glacier recording hid the robot on the ramp and in the aisle. A warm repeat concealed the problem. Hold automatic departure until the robot renders, with an escape for manual control and a bounded wait. Check recorded views as well as route completion. Keep the rejected run in the [Windows evidence](Docs/Testing/native-robot-crew.json).

## 2026-12-19 [M] Follow the returning fighter during service

The first Delta delivery filled berth two with a new fighter. Both fighters launched with full magazines, yet the arm moved to the already stocked berth. The animation alternated between occupied berths while the simulation reloaded the survivor. Select the fighter that needs the current work, then inspect the [service footage](Docs/Testing/native-carrier-service.json) as well as the next launch.

## 2026-12-19 [M] Check instrument clearance against a moving ship

The first simulator pass hit the intended control centers, yet the engine instrument covered part of Delta Tree. Changing the viewing distance and moving the drive controls onto the outer rail cleared the hull. Looking straight up left the fighter draft reader in silhouette. Use the same key light direction as the normal arena view. Test the projected command and the information socket separately, then check the actual [rendered views](Docs/Testing/native-simulator-instruments.json).

## 2026-12-19 [M] Test the next click after reading

The recycler and cargo tests now keep the reader pinned while the pointer leaves its mark. Verify the first outside click closes it without triggering an order. A second click on the mark should keep it closed until the pointer leaves or the mark is selected again. Gauge arrays rebuild as the wave changes, so identify a pinned control by its mount and action. [Windows checks](Docs/Testing/native-inspection-rings.json).

## 2026-12-19 [J] The T reads as a letter

After round 76 Jake could see the T but found no invitation to inspect it. Check recognition before teaching a control. [Help mark study](Docs/Plans/PVE_EXTRACTION.md#finding-object-information). No replacement approved yet.

## 2026-12-19 [J] Give the text its own small target

Jake, after Unreal round 75. Let the shape and movement explain the object. Inset a pulsing T into its surface. Hover on that mark for words. Never hang an instruction above a machine just because the whole part has focus. [Interaction rule](Docs/Plans/PVE_EXTRACTION.md#inspection-by-touch).

## 2026-12-19 [M] Check the controls independently of the background

One cold Windows capture showed the planet and a ship while the instanced menu hardware was still absent. An earlier camera check passed with a brace crossing a repair gauge. Wait for the actual instrument batches and inspect the rendered frame. Check the whole T in a close-up. A support can split the letter while its invisible hit area still works. Test the T, its outside edge and the body as separate targets. Recheck the fitted machine after its loose part disappears. [Windows evidence](Docs/Testing/native-engraved-controls.json).

## 2026-12-19 [M] Measure scale from a moving eye

The [old yard](Docs/Testing/native-orbital-city.json) drew a cutter at 918 units when selected and 187 when parked. Its opening sweep moved the planet's bearing by 11 degrees. The [new yard](Docs/Testing/native-orbital-scale.json) keeps one length per class. With the revised orbit, the direction to the planet changed by 0.00753 degrees between arrival and the pier. Compare world directions before applying camera rotation. Check an eye-level view as well as an overview so crew, hatches and rails have a visible scale.

## 2026-12-18 [M] Check fill lines from the moving camera

The [shipyard tests](Docs/Testing/native-orbital-city.json) could select the recycler tank while its shell hid the fill. Moving the lights outside helped from one side. Half a turn still hid the marks. Wrap each band around the tank, then check the empty, charging and ready states during the approach as well as from the parked camera. A hit test only proves the control can receive a click.

## 2026-12-18 [M] Check the saved socket before diagnosing an installation failure

The [first module test](Docs/Testing/native-base-modules.json) reported a failed install. The last two shipyard revisions showed the same recovered recycler, first stored and then fitted. The test had combined the installation and the exit into a single assertion. The exit needed **Back to yard** before **Menu**. Check the write and each navigation step separately, then reopen the port to verify the result.

## 2026-12-18 [M] Check the instruments from both sides

The first [deep space run](Docs/Testing/native-deep-space.json) could select the nearest danger control on arrival. Flying 59 metres past the starting view and looking back put that same control beyond its drawing limit. Check that the tool stays put during a sideways move, disappears when behind the camera and answers a selection ray on the return. Inspect a real frame with a selected off-centre galaxy too. A valid ray can still leave the description crossing a filter.

## 2026-12-18 [M] Match the route without fixing the rewards

All 17 event times matched in the [first extraction](Docs/Testing/native-extraction-film.json) and the [chart polish run](Docs/Testing/native-extraction-polish-film.json). Both brought eight crates home. The first green crate gave titanium and water on one trip, water and iron on the other. Compare actual event times before linking the players. Check each reward against that trip’s reloaded stock.

## 2026-12-18 [M] Use an empty chart search to catch missing stars

The [chart checks](Docs/Testing/native-chart-polish.json) passed the route with no background stars on one launch. In a search with zero matches, the same clear patch of sky had 105 bright blue pixels on the previous build and zero on the affected one. Wait for the chart meshes to render before allowing selection. Keep an independent image check on that patch at 1600 by 900. The final run measured 105 again.

## 2026-12-18 [M] A returning ship needs a durable delivery receipt

The [extraction checks](Docs/Testing/native-extraction.json) paused a jump under fire with eight crates at risk and reloaded the hold before landing. The yard first stores the outcome and a pending shipment. Commit the shipment ID and sealed boxes together in the Treasure Room before clearing that shipment. The cargo test retried the same ID after a reload. The sealed count stayed unchanged. The patrol sandbox still credits a shuttle at docking.

## 2026-12-18 [M] A salvage claim and a delivery are different events

The [orbit test](Docs/Testing/native-star-atlas.json) recovered five sealed crates. The next cargo revision spent the simulator battle ID without increasing any grade. Reserve a historical wreck once across both routes. Credit the load only after docking. Check both saved revisions so theft, retreat and replay cannot pay twice.

## 2026-12-18 [M] Verify a spatial control from a second position

A cursor hit at the opening viewpoint can also pass for a control that follows the camera. The [Star Atlas test](native/Aquila/Source/Aquila/AquilaAtlasTests.cpp) moved the eye, aimed at the previous world location and checked the same filter stayed there. Test parallax independently of the control action. In a walkable room, sweep the player capsule through the projection too. [Treasure Room checks](Docs/Testing/native-treasure-reveal.json).

## 2026-12-17 [M] Test the battle clock separately from spectator playback

Three [recorded fights](Docs/Testing/native-movie-night.json) replayed with different frame intervals and after restart. Compare simulation ticks, losses and outcome checksums. Keep cameras outside the battle data. Returning to the [Memory Room](Docs/Testing/native-enter-replay.json) must restore the viewer's position and playback controls without restarting the fight. These checks do not guarantee identical visual effects.

## 2026-12-14 [M] A target marker can survive an empty camera view

During the [carrier camera trials](Docs/Testing/native-carrier-cameras.json) a visible marker could cover a black frame. Exclude the interface when checking rendered ships. Inspect both ends of the hull and the firing line independently. Use the [fighter checks](Docs/Testing/native-fighter-tracking.json) to compare the selected mount's aim and its target after a camera change.

## 2026-12-12 [M] Read saved time before the scene settles

The [shared parts check](Docs/Testing/native-shared-parts.json) first compared a two-second save with a running job eleven frames later. At 24 frames per second that added 458 ms. Hold the review clock while waiting for the room, compare the initial value, then resume the normal work clock. Keep the opening win unchanged and compare a separate copy for every choice.

## 2026-12-12 [M] Check both roof facets over a new room

The lowest roof station on either carrier lies outside the shop. Check the footprint against the actual floor and ceiling facets. Include the diagonal between the two triangles at each span. The [connected shop](Docs/Testing/native-shop-route.json) fits by widening only at the second berth. Reserve space for ribs, lights and passage above the gallery. Verify the shuttle envelope separately.

## 2026-12-12 [M] Check both carrier saves after a restart

Delta Tree’s replacement launched in duel two. Glacier Tongue won that duel and wrote the next checkpoint under its own name. Keep a copy of each mid-job save before restarting. Check the second winner’s save for stock and the launch record for delivery. Checking only the first winner’s file misses a change of winner. [Shop verifier](scripts/ship-art-review/machine_shop.py).

## 2026-12-12 [M] Separate the viewport capture from the flight record

The Launcher 5.9 scene capture tools recorded the running play viewport with the HUD, including a red recording border. Select the capturable play world. Keep native timestamps when verifying the MP4. Use the simulator’s per-berth launch counts to identify the returning fighters. [Play and capture](Docs/AI/Unreal/README.md#play-and-capture).

## 2026-12-12 [M] Verify packaged automation without the editor HTML template

The packaged game completed a test successfully while logging a missing report template as an error. Leave HTML export to editor tests. In the Windows package, verify the exact test completion, clean agent result, gameplay events and captured files together. The longer fight also exposed missing material usage flags on both reserve armor panels. Prepare those finishes with the fragments. [Next duel verifier](scripts/ship-art-review/next_duel.py).

## 2026-12-12 [M] Check fragment materials in the packaged game

The first hangar cook passed, yet the game logged four material substitutions when drawing carrier fragments. Running <code>AquilaContent -ImpactMaterialOnly</code> in an isolated copy prepared all four finishes. A second editor load preserved them. Check both the cook log and the game log. All four rebuilt Windows runs finished without warnings. [Packaged checks](Docs/Testing/native-carrier-hangar-trial.json).

## 2026-12-12 [M] Let Unreal finish writing the automation result

On Launcher 5.9.0 CL 61469031, the queue exit trigger and the automation command <code>Quit</code> both ended a passing test with <code>exit_request_forced</code>. The normal process exit code was zero in both cases. Queue <code>SoftQuit</code> after the tests instead. The same test then returned <code>ok</code>. Check the agent result, exported test count, individual failures and warnings separately. [Test wrapper](scripts/native.ps1).

## 2026-12-12 [M] Specify the unsaved level policy in both Unreal interfaces

Launcher 5.9.0 CL 61469031 reports different defaults for the same operation. The MCP level tool defaults to Fail. Python defaults to Discard in the reflected signature and installed C++ declaration. Use the explicit fail setting in both. The Python bridge also lacks the stub search listed in the general guide. [Local audit and safe settings](Docs/AI/Unreal/README.md).

## 2026-12-12 [M] Verify the shader log even when Windows packaging succeeds

Two Launcher 5.9 cooks exited successfully. One retried a compiler crash. Another substituted the default material for the burst effect. Renaming the reserved variable throughout the shader and rebuilding the generated material cleared both diagnostics. The PowerShell and Python checks rejected both old logs and accepted both corrected logs. [Verification](Docs/Testing/unreal-59-tripo.json).

## 2026-12-12 [M] Check the editor receipt and build log before naming an Unreal installation

An empty Launcher list did not mean Aquila used source. The fighter package log names Epic’s installed engine. Both target receipts match changelist 58902052. DuskForge’s older folder name hides a 5.9.0 build. [Engine audit](Docs/Handoffs/HANDOFF_2026-12-12_unreal.md).

## 2026-12-12 [M] Check fighter counters against the same run’s contacts

An early editor test counted seven shots per side yet recorded 237 and 240 carrier hits. After rebuilding, each fighter recorded 120 shots. The contact totals stayed the same. Before tuning a flight test, compare the individual counts with the whole encounter. Rebuild with stable sources if the counts cannot agree. Check the packaged result separately. [Editor comparison and Windows run](Docs/Testing/native-carrier-fighter-swarm.json).

## 2026-12-11 [M] Measure both fighter heading and actual travel direction

Watching a turning fighter tests two motions. A smoothly turning model can still change its flight path sharply. In the stock duel, sample successive positions and orientations at the same frame rate. Count the opposing carrier quarters each fighter visits, gun contacts and hull crossings. [Packaged flight checks](Docs/Testing/native-carrier-fighter-swarm.json).

## 2026-12-11 [M] Measure fighter movement against its moving carrier

A fighter looked airborne while staying at one point relative to the hangar for 10.53 seconds. Track progress in gate coordinates during a delayed landing. After carrier loss, measure distance from the drifting wreck center. In separate 100-second tests, the former routes took Delta’s survivor 17.65 km away and Glacier’s 14.82 km away. [Flight comparisons](Docs/Testing/native-carrier-fighter-routes.json).

## 2026-12-11 [J] A carrier wing grows one fighter at a time

Jake wants one or two starting fighters, with room for about ten. Each fighter needs its own shield and damage. Carry its parent ship’s design through the drawings, Studio study and editable Blender model. The simulator starts with two. Campaign acquisition remains open. [Owner direction](reports/game-direction/DECISIONS.md#rounds-379380-give-each-carrier-its-own-fighter-design).

## 2026-12-11 [M] Inspect the wreck after the explosion clears

The former carrier flash ended after 2.45 seconds. The new Windows captures follow the same seven painted pieces through the flash and into the drift. Over the first thirteen seconds, the gap between the prow and one drive more than doubled on both ships. Check another view after the longest fire has died. At 65 seconds both carriers still had seven moving sections. [Wreckage checks and late views](Docs/Testing/native-carrier-wreckage.json).

## 2026-12-11 [M] Test carrier hits outside the old center sphere and during the last call

Twelve live bow and stern shots and four shots at a dying hull missed on the old build. All 16 stopped at the expected surface after the fix. Four parallel shots beside the hull still missed. Speed each shot across both hull faces within one tick, then check the near-face impact position. A centerline test near the selected turret had missed both regressions. [Test record](Docs/Testing/native-carrier-surface-breakup.json).

## 2026-12-10 [M] Test a dying core from the other ship’s channel

The two final transmissions last 2.26 and 1.70 seconds. Each completed before its carrier exploded, six simulation seconds after a lethal hit. The packaged test listened to the survivor’s channel and captured the dying carrier’s cast audio. That check catches misrouted calls that a subtitle or a tuned-channel test would miss. [Windows playtest](Docs/Testing/native-carrier-deployables.json).

## 2026-12-10 [M] Time a conversation inside the running carrier duel

The previous moving duel ended after 34.97 seconds even though a paused intercom check could play every line. Use the same stock fittings, normal simulation speed and time to first defeat for a pacing comparison. Check whether both ships finish their replies while impacts continue. [Carrier endurance checks](Docs/Testing/native-carrier-endurance.json).

## 2026-12-10 [M] Look up a ship’s recording by speaker and caption

Ten helm captions occur on both ships. During packaged play, both explained the same turn with identical words. Their audio differed, and each sample matched that speaker’s master. Compare the PCM handed to the playing component with the master for the tuned ship and exact caption. [Packaged comparison](Docs/Testing/native-carrier-cast-intercom.json) · [Checked recording library](Docs/Testing/carrier-voice-recordings.json).

## 2026-12-10 [M] Compare the same phrase at the same volume

Each revised ship voice has an untreated copy with the same two phrases, pause and loudness target. The four encoded short pairs differ by at most 0.07 LUFS. The full passage remains playable to check whether the voice also carries a longer exchange. [Audio comparisons and measurements](Docs/Testing/carrier-voice-ethereal-audition.json).

## 2026-12-10 [M] Count a voice design once for all three auditions

Each ElevenLabs design returned three distinct recordings. Neither response reported a debit. The runner counted the 139-character passage once per design. Keep that estimate against the casting cap until a provider charge is known. [Two design receipts and audio checks](Docs/Testing/carrier-voice-auditions.json).

## 2026-12-10 [M] Walk the core before judging it from the doorway

Delta’s lower bridge shell reached 16.35 metres below the command deck. Her first core room rendered correctly inside it, but its solid underside blocked a walking crew member. Lowering the core floor to 23 metres cleared the whole room. The same walking check passed on both ships. [Core room movement and views](Docs/Testing/native-carrier-intercom.json).

## 2026-12-10 [M] Keep the same hit when comparing helm reactions

A casing hit produced opposite orders in one live encounter. The defender turned its damaged bow away. The opponent circled toward the same fitting and could switch to clearing its gun. Releasing both helms after the hit preserved the breach and the rounds already in flight. The original fixed test can therefore show the cause and the moving duel can show the response. [Windows encounters on both carriers](Docs/Testing/native-carrier-combat-helm.json).

## 2026-12-10 [M] Test engine cutoff while the hull is turning

Delta coasted 3,162 metres in four seconds after losing thrust. Its speed and turn rate held while Glacier changed course. Every outlet’s visible plume matched its delivered thrust. Also project both hulls into the opening viewport. Centering the gap alone clipped both sterns in the first wide shot. [Windows measurements and three views](Docs/Testing/native-carrier-propulsion.json).

## 2026-12-10 [M] Check both barrels after a casing hit

Delta’s first casing test broke one barrel before a later shot opened the housing. Tracking the last shot from each barrel caught the extra hit. An empty part of the same housing gave a clean comparison while the nearby twin fired in both exchanges. [Paired firing records](Docs/Testing/native-carrier-turret-power.json).

## 2026-12-10 [J] Show what took the hit

Jake approved blue-white for a shield stop, hot orange for a hull strike and a thin cyan ring for phase passage. The shield wave follows its surface. Sparks and pieces of plating fly outward after metal takes damage. [Owner direction](reports/game-direction/DECISIONS.md#round-350-distinguishes-a-stopped-round-from-a-hull-strike).

## 2026-12-10 [J] Carrier shields follow the hull

Jake retired the oval shield on both carriers. Check the player’s desktop launch and Replay duel, including a whole-ship view. A separate mesh test missed the override in the real duel. [Owner direction](reports/game-direction/DECISIONS.md#round-348-restores-conforming-shields).

## 2026-12-10 [J] Show a shield reacting to a round that passes through

Jake wants the observer to see where a phase round crosses a live shield. Keep the round visible through that point. Reserve impact fire and damage for contact with the ship. [Owner direction](reports/game-direction/DECISIONS.md#round-347-makes-a-phase-rounds-shield-crossing-visible).

## 2026-12-10 [M] Check both ends of a shot against the ship models

The old turret duel could register a hit on the other carrier even when the first gun aimed through its own deck. The two outlets on one twin can also fall on opposite sides of a deck edge. Test each outlet on the firing carrier, then follow the released round to its first contact on the other ship. [Carrier sightlines](Docs/Testing/native-carrier-sightlines.json).

## 2026-12-10 [M] Separate the flame from the glow on torn metal

The hot rim and the flame share nearly the same color. Freeze one impact between shots. Hide the vent in one capture and the rim emission in another. On both carriers, the later view kept gray smoke and orange metal after the flame faded. The same comparison isolated blue-white arcs from the smoke around a breached power unit. [Matched Windows views](Docs/Testing/native-carrier-damage-effects.json).

## 2026-12-09 [M] Check the broken surface between volleys

A silent muzzle can still sit behind a fresh incoming flash. Capture the damage after nearby impact effects expire. A low view across the two barrel mouths then shows the intact ring beside the ragged opening. Test the empty tip position and the remaining stump separately. [Both carriers in the Windows duel](Docs/Testing/native-carrier-barrel-fracture.json).

## 2026-12-09 [M] Freeze the same impact when checking it from different angles

Orbiting one frozen hit on each carrier exposed the plume’s changing outline. Hiding only its volume kept the sparks and damaged gun as controls. The underside of an unlit hull can be black. Removing the hull from the same view revealed the hidden flash and confirmed which surface blocked it. The later shot on nearby plating also needs inspection. That was where the original square filled the view. [Windows replays and matched frames](Docs/Testing/native-carrier-impact-depth.json).

## 2026-12-09 [M] Test the gap between the firing barrels

Two close paths hit opposite barrels on each carrier. A path between them hit neither. Casting from beneath the ship hit the deck first. The duel uses the same turn, tilt and recoil transforms for contact and drawing. Its impact flash stays at the measured intersection. [Packaged tests and footage](Docs/Testing/native-carrier-spatial-duel.json).

## 2026-12-09 [M] Register an energy fitting at its visible lens

Tripo’s plasma studies faced a different direction from the turrets generated using three orthographic views. Measuring the shape of the opening and checking its colored lens put the emitter at the visible glass. The three pulse ports also need their own positions on a curved face. [Turret references](Docs/Plans/ShipHulls/carrier-turret-art-sources.json).

## 2026-12-09 [M] Count the rounds still aboard when a turret stops

Delta’s interrupted feed left both barrels empty after two shots. Restoring the feed let the gun reload and score hits again. In separate spill and ignition tests, two rounds left the gun and all 12 reserve rounds stayed in the magazine. [Packaged Windows trial](Docs/Testing/native-carrier-turret-trial.json).

## 2026-12-08 [J] Automated turrets draw rounds from the ship

Jake wants a shipboard ammunition room with a modeled feed to the gun. Keep track of where the rounds are so a spill at one turret reflects the ammunition present there. [Owner direction](reports/game-direction/DECISIONS.md#round-331-feeds-automated-turrets-from-a-shipboard-magazine).

## 2026-12-08 [J] A hole in the shell can expose a working part

Jake wants the visible turret interior to match what a shot can reach. A breach can reveal intact equipment. If the shot strikes a part, its physical damage and lost function should agree. [Owner direction](reports/game-direction/DECISIONS.md#round-329-puts-hittable-parts-inside-the-shell).

## 2026-12-08 [J] A turret can fail one part at a time

For a twin gun, track power, ammunition and each barrel. A lost barrel can leave its twin firing, and an intact gun can fall silent. Let the observer see the cause. [Owner direction](reports/game-direction/DECISIONS.md#round-328-makes-turret-damage-depend-on-which-part-fails).

## 2026-12-08 [J] Make damage readable on the weapon itself

Jake wants a player to see a gun deteriorate and recognize the wreck after the explosion clears. Keep any internal damage values hidden. Lasting holes, broken metal and barrels that visibly fail communicate condition from the observer’s seat. [Owner clarification](reports/game-direction/DECISIONS.md#round-327-keeps-damage-tracking-hidden).

## 2026-12-08 [J] Describe each hit on a turret

Jake wants to judge the number of shots a turret survives alongside the flash, visible wear, loose parts and final explosion. Show what a working gun looks like as it takes damage and when it stops returning fire. [Owner direction](reports/game-direction/DECISIONS.md#round-326-defines-the-turret-damage-question).

## 2026-12-08 [J] Let each gun aim for what its round can reach

One battery can keep firing at a uniform shield while another targets a particular turret through it. Jake wants the impact to show both the ammunition’s character and the damage it caused at the surface it reached. [Owner direction](reports/game-direction/DECISIONS.md#round-325-ties-aim-and-hit-effects-to-ammunition).

## 2026-12-08 [M] Concentrated fire comes from the aim point

Both carriers direct offensive rounds toward the opponent’s center. The kinetic cannon leads a moving target. The recorded local contact drives the impact effect, while armor and hull damage apply shipwide. Moving the effect alone would put the flash somewhere other than the strike. [Native targeting review](Docs/Testing/native-carrier-targeting-review.json).

## 2026-12-08 [J] Show the force at the barrel and the strike

Jake wants stronger recoil and muzzle blasts on both carriers. On a shield hit, keep the blue ripple dim and put the fire at the point of contact. [Owner’s report reply](reports/game-direction/inbox/20261209T034150Z.json).

## 2026-12-08 [J] Keep both energy weapon effects

Jake accepted the slow violet plasma globe and the fast mint pulse bolt on both carriers. The repeater’s three emitters light together for each bolt. [Chat approval](Docs/Testing/native-carrier-energy-firing-feedback.json).

## 2026-12-08 [M] Check the encoded flashes against a quiet deck

The stationary Windows close-ups captured two caster shots and four repeater shots per ship. The repeater lit three emitter faces per discharge. Each encoded close-up had more than 5,500 new pixels in the weapon’s color against the same quiet deck. A wide frame also retained both colors in the open gap. [Frames, crops and measurements](Docs/Testing/native-carrier-energy-firing.json).

## 2026-12-08 [M] Check firing effects at both observer distances

The first close capture showed a scaled projectile covering the muzzle. Shortening the tracer near the observer exposed the individual flashes. The tracer tip stays on its flight path, with the tail behind it. Both first shots in the fixed wide view reached the opposite shields. At 24 frames per second, the twin and heavy barrels reached strokes of 8.33 and 15.54 local mesh units. [Normal-speed firing captures](Docs/Testing/native-carrier-firing.json).

## 2026-12-08 [M] Restore the original plating across a moving hatch

Keep the painted triangles removed from the deck cut. Carry their texture coordinates and tangent frames into each fitted hatch, then bind the original hull materials in the game. Across the two close-ups, the average absolute change from the clean hull stayed below one RGB level on a 0–255 scale. [Surface and render comparisons](Docs/Testing/native-carrier-stowing-turrets.json).

## 2026-12-08 [M] Fit flush turret hinges to the deck beneath each pair

Taking off the moving column leaves collars built into the previous hull. Use the clean deck and sample the surface on both sides of each station. Proof the fixed hinge against hull triangles throughout its full turn. On these carriers, all four interchangeable heads clear the deck and neighboring guns. Flat covers take their color from the local plating. [Fit measurements and paired views](Docs/Testing/native-carrier-flush-turrets.json).

## 2026-12-08 [M] Check moving fittings between their starting poses

A rack that cleared with fixed guns developed head and axle overlaps once neighboring mounts could turn. Fit the rotating assembly inside its measured deck space while keeping the foot and lift stroke. Reopening both scenes and checking both clips found zero head overlaps across 8,200 neighboring-mesh comparisons. Then check the height of level barrels against the paired gun. Differing deck elevations needed extra lift on 30 mounts. [Articulation and sweep measurements](Docs/Testing/native-carrier-articulation.json).

## 2026-12-08 [M] Check the deck rim around a recessed turret

All 120 original turret feet touched their plates, yet the surrounding deck still hid some barrels. Compare the mounting height with the nearest rim and nearby exposed guns. The 76 round supports seat on their own pocket floors. Local rim checks at the lowest barrel height found 6,267 blocked directions before the lift and zero afterward. [Reopened models and local measurements](Docs/Testing/native-carrier-turret-columns.json).

## 2026-12-08 [M] Match the turret tops across an uneven deck

Mirroring a mount’s horizontal coordinates alone left paired turrets at different elevations. On both carriers, independently measuring each collar’s lower edge let all 30 pairs share matching upper faces and headings. Checking the full gun body caught constraints outside the circular foot. [Editable model and Windows measurements](Docs/Testing/native-carrier-batteries.json).

## 2026-12-08 [M] Check the gun body as well as the mounting ring

Six proposed seats supported the circular foot but let part of a gun touch nearby art. Check the actual meshes of all four fittings against the full hull. Check neighboring fitted guns too. On Delta, a correctly seated turret also disappeared behind a landing mast from the original review angle. The plated rim kept it visible. [Multi-angle and packaged checks](Docs/Testing/native-carrier-combat-mounts.json).

## 2026-12-08 [M] Advance crew movement before switching camera views

Camera modes can return early from a pawn tick. Update the crew route and physical airlock crossing first. In both packaged hangars, the character reached the same post while an attached camera held its heading or a free camera held its position. [Carrier route tests](Docs/Testing/native-automatic-crew-walk.json).

## 2026-12-08 [M] Check the direction of mouse turns

The first walking-camera test passed a reversed mouse because it only checked whether the view moved. Send equal left and right movements, then equal up and down movements. Check each signed change in heading or pitch. Each pair should restore the same view around the stationary character. [Windows walking test](Docs/Testing/native-walking-mouse-axes.json).

## 2026-12-07 [M] Trace the passenger camera against the whole carrier

The prior turn test passed against the main hull while a normal passenger orbit still crossed outer plating. Trace camera-manager positions during departure, sampling and return. Check every visible mesh, four near-plane corners and the paths between frames. Include level, vertical and diagonal turns and check that following a departing shuttle recovers its zoom. [Same-input comparison on both carriers](Docs/Testing/native-carrier-passenger-clearance.json).

## 2026-12-07 [M] Test the path of a turn beside a moving ship

Two clear camera positions can sit on opposite sides of the same hull. The previous camera changed radius during a turn to reach the second position. Exercise a real departure, hold the turn into contact, reverse, then widen the orbit with the wheel. Compare both the displayed eye and the path between frames with the original hull. Glacier exposed a wheel step that began and ended outside yet crossed the pressure shell twice. [Moving departure checks](Docs/Testing/native-carrier-orbit-stop.json).

## 2026-12-07 [M] Test orbit positions inside the carrier body

A camera sphere can fit entirely between the faces of a large triangle hull. A surface check alone then calls the position clear. Verify the rendered eye against the authored pressure hull and the flight-deck opening during rotation. Include a clear eye beyond the carrier to protect the player’s chosen zoom. [Packaged comparison](Docs/Testing/native-carrier-orbit-clearance.json).

## 2026-12-07 [J] Peregrine’s outside orbit can cross both poles

Jake chose continuous vertical rotation for the shuttle’s outside view. C gives the player a level stern view at the same distance. Verify the first V press after a fresh passenger launch on each carrier. [Default launch checks](Docs/Testing/native-default-shuttle-orbit.json).

## 2026-12-07 [J] Foreground objects can pass in front of the shuttle

Jake wants a clear camera position to hold its zoom while an object crosses the view. Test a moving foreground object, then put a second solid against the eye. Check the rendered position and the selected zoom independently. [Observer zoom checks](Docs/Testing/native-orbit-obstructions.json).

## 2026-12-07 [J] The focused ship owns the pivot

Jake wants the outside camera to orbit whichever ship the player selects. Check the rendered fuselage against screen center during a turn. A camera test that repeats the navigation offset can pass while the visible ship drifts. Inside the cabin, check the actual seat and glazing against the windows. Render-only furniture is invisible to a collision trace. [Windows playtest](Docs/Testing/native-shuttle-focus-cabin.json).

## 2026-12-07 [M] Measure an orbit through the roof and keel

Compare the full camera orientation at each step. Euler yaw and roll can each jump 180° at a pole while the rendered view stays smooth. Measure both rotation directions and a reversal. Hold the shuttle’s pose for matched views, then release the camera during a real buoy turnaround. In both carrier trials, 721.21° of mouse travel each way produced less than 0.00001° of orientation error. [Packaged vertical orbit evidence](Docs/Testing/native-shuttle-vertical-orbit.json).

## 2026-12-07 [J] Ship motion and camera aim

Jake wants a followed ship to carry the observer through space while the player owns the angle and zoom. Test rotation about the hull’s physical center. An offset model origin can move the apparent camera position during a turn even with a fixed look direction. [Follow camera checks](Docs/Testing/native-player-follow-camera.json).

## 2026-12-07 [R] Test the subject turning beneath an orbit camera

Release camera input before Peregrine turns at the buoy. Use a distant star to see whether the camera inherits the shuttle’s heading. A separate vertical drag over the roof tests the pitch limit. These checks answer different questions about the same orbit. [Camera research and proposed playtest](Docs/Research/carrier-third-person-camera.json).

## 2026-11-30 [M] Check the launcher and the carrier build separately

An empty Epic launcher list stopped the project preflight. The installed engine still compiled, imported both hulls, cooked and packaged them. A fresh package and its three passing suites established readiness for carrier work. [Machine checks](Docs/Testing/carrier-workstation-check.json).

## 2026-11-29 [M] Check a detached camera while its ship moves

Record the player camera’s world position, rotation and lens at release. Let the shuttle travel while the rider stays aboard. A stationary ship cannot expose a camera still following its old parent. To check reattachment, route an off-center click through the painted viewport onto a visible piece of hull. Glacier’s overall center can fall in the gap under its arch. [Packaged free flight and selection checks](Docs/Testing/native-carrier-spectator-camera.json).

## 2026-11-29 [M] Measure shuttle zoom from the point the camera follows

Peregrine’s collision sweep starts 9.5 m above its camera target. Use the distance from the rendered camera to that target when checking zoom. Test a moving flight in open space and a separate obstructed view. Keep clearance from a hit in world units so requesting a longer orbit does not increase the gap at a wall. [Measured fivefold change](Docs/Testing/native-shuttle-camera-zoom.json).

## 2026-11-29 [M] Test turning sideways while looking up

The same mouse tilt and right turn banked the old seat camera and kept the new one upright. For a level observer camera, measure heading, elevation and roll while turning at both vertical limits. Keep pressing into the stop, then reverse briefly to catch stored input that would delay recovery. Use a diagonal mouse drag as well as independent arrow keys. [Paired views and packaged checks](Docs/Testing/native-carrier-upright-camera.json).

## 2026-11-29 [M] Sample the view throughout a camera turn

A camera stopped at its starting angle and a camera that completed a full turn have the same final heading. Compare the player camera’s orientation at intermediate angles. Include its up vector when crossing vertical. On these carriers, 15° samples resolved two revolutions each way on all three axes. The shuttle orbit’s eye and point of aim have different heights, so its actual sightline varies slightly over a turn. Check that the shuttle stays framed as well. [Packaged rotation checks](Docs/Testing/native-carrier-full-rotation.json).

## 2026-11-29 [M] Check the camera path and the observer’s feet separately

Peregrine’s roof sits close to the carrier ceiling during takeoff. Check headroom above the shuttle before sweeping sideways toward the requested orbit. Test a steep indoor view and two distances outside. When a crew member follows the shuttle remotely, compare their final footing with their starting spot. For mouse sensitivity, compare the camera turn with the relative delta Unreal delivered after applying device sensitivity. [Windows camera checks](Docs/Testing/native-carrier-observer-cameras.json).

## 2026-11-29 [J] Test the passenger trip and manual controls separately

Jake wants the initial player to watch or ride along. Keep the manual flight checks for the hidden controls. To validate the passenger experience, let a craft depart, return, land and park while the rider gives no flight input. Check the rider and camera against the moving seat, then repeat from a fixed deck position through takeoff and landing. Both carrier runs now check those positions separately. [Passenger flight direction](reports/game-direction/DECISIONS.md#round-278-accepted-deltas-hangar-size-and-set-the-passenger-flight-direction) · [Packaged passenger checks](Docs/Testing/native-passenger-survey.json).

## 2026-11-29 [M] Check the whole room against recessed hull geometry

Glacier’s first carrier layout fit the lower outline in plan. Its upper wall still crossed an existing service bay. Moving that wall inboard cleared the original game mesh. For internal decks, check the full floor-to-roof envelope, then sweep the visiting spacecraft through the turns between parked berths. [Section and flight checks](Docs/Testing/native-carrier-hangars.json).

## 2026-11-29 [M] Separate stamped features from weathering before refinishing

Delta’s old color maps carried grime across the openings of its stamped vents. The two slope channels in the normal maps retained the access covers, vents and fasteners independently. Recovering this shallow relief preserved those features under a fresh coat. On the twelve antenna covers, replacing the whole overhead projection removed the original service rings too. Fitting a local circular texture to each physical station restored the rings without painting a second set on the branches below. [Delta’s matched views and embedded material checks](Docs/Testing/research-battleship-delta-clean-finish.json).

## 2026-11-29 [M] Trace a texture blemish to the first surface under it

Glacier’s mast-deck speckles came from a weathered finish. Two nearby blocky marks came from a folded deck lining breaking through the shoulder. At Jake’s angle, the old underside covered 11,185 pixels in the inspected strip. Seating the lining and straightening the shoulder removed those hits. A further 43 brushed-rim samples were visible from below the lip, at least 20.638 m beneath the upper skin. Check the height beneath the same position before treating a visible bevel as a protrusion. [Registered views, materials and reopened geometry](Docs/Testing/research-battleship-glacier-smooth-deck.json).

## 2026-11-29 [M] Inspect the spaces inside a branching hull

Delta’s previous 38-view silhouette and attachment checks missed cut ends inside recessed wells. Two station tips and four visible strip ends recovered Jake’s camera. A separate end landed 2.256 pixels from its marked position in the 636-pixel-wide screenshot. Removing the strips from a copy exposed the original plated deck at every pixel they occupied. Inspect the spaces between branches from above and from the opposite bank before adding supports. [Matched views and surface checks](Docs/Testing/research-battleship-delta-courtyard-cleanup.json).

## 2026-11-29 [M] Trace which surface an underside ray actually meets

On Delta, the outermost ray beneath the ship sometimes hit an overhanging side wall. Using that width lifted a belly plate by up to 115.907 m. Follow the continuous downward-facing skin out from the keel before fitting the plate. Check its outline in clay, then render with and without those plates to see which cabin panes and sills they cover. Recheck mounting contacts after export. One backing stud met its native plate but missed the triangulated exchange surface by 0.020 m. On Glacier, 20 arch sections shared a mesh name while lacking a physical path to either foot. Test connected pieces within named assemblies. [Models, orbit checks and measured contacts](Docs/Testing/research-battleship-hull-surface-review.json).

## 2026-11-29 [M] Count the visible decks before scoring their window heights

Two of Delta’s bridge bands landed near the drawn heights while additional illuminated levels remained visible. The first two-deck rebuild exposed part of the old internal wall at one unused port column. Recessing that wall and closing the underside left two visible levels at all four check columns. Their eight heights average 1.571 pixels from the drawing, previously 3.945. On a curved light-colored dome, compare the same fraction of the visible cap in each view. Fixed screen pixels can cover different parts of a shifted dome. [Reopened mesh checks, separate window columns and ceramic trials](Docs/Testing/research-battleship-dorsal-instruments.json).

## 2026-11-29 [M] Hold separate outlet centers back when fitting a stern

Anchor the camera at the middle of the outlet bank before fitting distal parts. Fifteen camera settings per ship left at least 13.323 pixels of average error on Delta’s four unused centers and 25.428 on Glacier’s three. Moving the outlet ends on their fixed joints reduced those misses to 1.335 and 2.010 pixels. For Glacier’s lamps, three port vanes set the material strength. Three separate starboard vanes confirmed the change under the same light. Their mean brightness error relative to the core fell from 6.56 to 0.62 percentage points. [Original marks, models, camera trials and light checks](Docs/Testing/research-battleship-stern-outlets.json).

## 2026-11-29 [M] Fit the stern depth from the second view

Three trial keels improved Glacier’s rear silhouette but left only 34, 38 or 41 of the original 58 painted doorway marks clear. Moving the new parts aft along the registered stern camera’s sightline protected the same 58 marks. Drawing-guided relief on the retracted assembly brought the mean error at three keel marks from 39.67 to 4.00 pixels. Check both the near face and the forward edge of a deep casing when measuring its silhouette. [Saved models, alternate shapes and sightlines](Docs/Testing/research-battleship-lower-hulls.json).

## 2026-11-29 [M] Count the visible disk around a blocked center

The far bow fitting hides the center of Delta’s first starboard roof. In the same bow view, 627 of the disk’s 1,955 projected pixels still show. Cast against the isolated roof to find its outline, then identify the frontmost part at each pixel in the complete ship. [Both reopened models and bow views](Docs/Testing/research-battleship-delta-port-roof.json).

## 2026-11-29 [M] Check the far end of a sightline before trimming a hull

From directly astern, 105 marked pixels of drawn sky met Glacier’s main shell 619 to 845 m forward of the stern. All 105 sightlines still crossed the shell ahead of the bow fitting. Holding the center outlet and scale fixed, a 3.5° elevation opened all 105 marks. Mean error at six independent lower-edge points fell from 134 to 15.17 pixels. Trace each sightline through the hull and check the view against separate drawing marks before reshaping it. [Matched renders and camera checks](Docs/Testing/research-battleship-glacier-stern-view.json).

## 2026-11-29 [M] Check the full socket when bending an attached span

Glacier’s raised crossing retained 28.668 m of straight span at the hull and 14.334 m at the blade. Several bends preserved both ends but cut into the doorway frame. Check nearby surfaces separately. When checking the wider outline, remove pixels shared with the fitting grid. Of 170 marks held back, the selected span opened 70 and covered 15 previously clear marks. [Socket clearances, sky counts and matching views](Docs/Testing/research-battleship-glacier-middle-crossing.json).

## 2026-11-28 [M] Identify what fills a drawn gap in each view

Glacier’s lit doorway kept its painted position while a crossing hid the sky below it. The port view put the outer blade over that drawn gap. Trace short spans wholly inside the artwork’s open space, identify the first mesh hit, then query the remaining meshes along the same rays. Clear sky behind 45 of the crossing’s 46 hits isolated a possible painting-angle fix. Check nearby columns and rendered transparency before choosing a part to move. [Marked views and both reopened models](Docs/Testing/research-battleship-glacier-whole-review.json).

## 2026-11-28 [M] Check the shoulder above a hanging fitting

Glacier’s first bow fitting exposed its foot from starboard while the hull hid the broad shoulder. Extending the collar to the opposite hull skin exposed that plate. The foot stayed at the same depth. Check the first visible surface on the shoulder as well as the lowest silhouette pixel. [Both starboard trials and the attachment checks](Docs/Testing/research-battleship-glacier-bow-fitting.json).

## 2026-11-28 [M] Measure visible rims and complete housings separately

Glacier’s 15% outlet trial put its circular guides 3.79 m apart. Its oval mesh rims left 6.87 m in the stern projection and 8.12 m in 3D. A different pair of housings came closest at 4.87 m farther inboard. Checking all 21 pairs caught that distinction. [Closest points on the four reopened model files](Docs/Testing/research-battleship-glacier-stern-size.json).

## 2026-11-28 [M] Check outlet depth and size separately from position

Glacier’s approved stern had seven housings in the drawn row order. The two inner rings of its center outlet had no rise above their neighboring grooves. In the collar study they rise 13.25 m and 11.25 m. All seven rim sizes follow the drawing after scaling. The fixed mounting positions still leave the middle row wider relative to its central diameter. Compare a plain gray close-up with a whole-stern view before accepting a local fit. [Reopened native and exchange measurements](Docs/Testing/research-battleship-glacier-stern-collars.json).

## 2026-11-28 [M] Keep the painting camera in a two-view arch fit

Glacier’s 37.4° turn opened a 52-pixel stern gap but closed the sampled painting row. The 27° trial left sky on all nine sampled rows across port, stern and painting. Applying the drawn blade length and crossing positions separately exposed a 260-pixel forward shift against the original painted tip. Keeping a copy with only the arch changed made both decisions visible. [Reopened models, fixed rays and rendered comparisons](Docs/Testing/research-battleship-glacier-diagonal-arch.json).

## 2026-11-28 [M] Check the survey arch from the stern

A side view alone hid Glacier’s arch orientation error. The drawings show sky under the arch from port and stern. Tripo preserved both openings. In both editable formats the arch alone had no horizontal opening from the stern. Check an opening end-on as well as broadside before choosing its orientation. [Two drawings, three height samples and mesh projections](Docs/Testing/research-battleship-manual-tripo-glacier.json).

## 2026-11-28 [M] Check the footing before widening a housing pair

Sliding Delta’s whole bow fittings outward 31.7 m matched the frontal span and lost all ten deck contacts. Keeping the feet fixed and shifting each top to its own overhead mark preserved both seats. Frontal spacing improved to 34.55%. The port fitting’s error relative to the nearby painted roof still grew. Keep absolute and neighboring-feature errors separate when judging the move. [Reopened native and exchange measurements](Docs/Testing/research-battleship-delta-tripo-foredeck.json).

## 2026-11-26 [M] Measure a curved armor edge in each source view

Glacier’s first fit brought the bay lip within half a pixel of the original painting but raised it above the side drawing. Folding the edge along the gallery sightline reduced the side discrepancy. The new face angle also darkened the finish under the same studio lights. Check the outline and color again after a depth correction. [Measured views and finishes](Docs/Testing/research-battleship-bay-armor-and-drives.json).

## 2026-11-26 [M] Grade doorway lights and their surround separately

Glacier’s first lit room nearly matched the painted interior brightness while the dark casing exaggerated its contrast. Sampling the collar separately brought its average to 74.8 against 76.1 in the painting. Rays through the opening and along the corridor independently confirmed the modeled depth. [Lighting, gallery marks and clearance probes](Docs/Testing/research-battleship-docking-and-windows.json).

## 2026-11-26 [M] Use the tread and back wall to check a ship landing

The painting gives the lip’s apparent position. The overhead sheet supplies its depth. A side ray checks the actual recess behind the deck. Sampling the entire model distinguishes a tread from its edge and supports. [Forward landing comparison](Docs/Testing/research-battleship-landings-and-cabin.json).

## 2026-11-26 [M] Check a glazed cabin against each reference view

All six overhead roof marks and four of five side roof marks hit Delta’s plated cabin. Only two of six roof marks in the original painting hit it. Retain the fixed gallery while fitting the footprint from the sheet, and record where glass marks encounter metal frames. [Observatory and armor evidence](Docs/Testing/research-battleship-forward-armor-and-observatory.json).

## 2026-11-26 [M] Check lit windows separately from reflective hull plating

With every studio light off, Glacier’s cabin panes remained visible and Delta’s metal seams went dark. Under fixed lighting the silver plates and slate floors moved closer to their reference colors. The glazing still averaged brighter than the painting. [Paired renders and measurements](Docs/Testing/research-battleship-feature-finishes.json).

## 2026-11-26 [M] Check camera tilt before fitting an exposed feature

The bow-only overlay put Glacier’s blade tip above its painted mark. Three fixed hull landmarks corrected the camera roll, scale and position. Four other landmarks moved from 80.75 to 23.92 pixels mean distance. Under the corrected camera the earlier tip sat below the mark. Compare two shapes in one checked camera before moving the mesh. [Frame and blade measurements](Docs/Testing/research-battleship-blade-and-courtyards.json).

## 2026-11-25 [M] Check a second landmark after matching the outline

Glacier’s overhead width reached 32.8% of its length against the sheet’s 33.3%. With the bows aligned in the 1,024 px painting, the model’s blade tip still sat about 46 px forward and 36 px high. Register a known point at fixed scale, then inspect another part before moving surface detail. [Measured landmarks and hulls](Docs/Testing/research-battleship-sheet-blockouts.json) · [Reusable comparison method](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#build-an-exterior-from-two-checked-views>).

## 2026-11-25 [M] Compare beam and handedness within a single generated sheet

The bow panels drew Delta Tree at twice its overhead beam and Glacier Tongue at about 1.5 times. Glacier’s underside kept the blade on the same page edge as its top with both noses pointing left. Calibrate from hull length, use the open bay to check handedness, and preserve original crops beside any corrected working view. [Measured sheets and marked outlines](Docs/Testing/research-battleship-turnarounds.json).

## 2026-11-25 [M] Check the reference pictures against each other

Every selected ship generation received its original. Twenty-one also received a picture later replaced in the pack. Glacier’s two selected stern views show different outlet counts, despite sharing the original and port drawing. Check part counts, spacing and handedness between the pictures before judging the mesh. Trace which earlier picture a later view used when a detail repeats. [Verified inputs and paired artwork](Docs/Testing/research-battleship-reference-consistency.json).

## 2026-11-25 [M] Check visible finishes from the side as well as the original camera

Glacier’s upper windows reached twelve marked spots in the main painting but only four in the port study. Moving their rim along the main camera’s sightline raised the port count to seven while preserving all twelve gallery hits. The overhead view still showed an oversized deck. Use named mesh and material hits to locate occlusion, then inspect the third view for changes in width. [Saved samples and drawings](Docs/Testing/research-battleship-upper-hulls.json).

## 2026-11-25 [M] Preserve the stern width when shortening a side fairing

Moving Delta’s full side fairing aft covered the arrival room. Shortening it from the front kept the doorway clear. Narrowing it also increased mean error against four marked stern widths from 1.97 to 29.42 metres. Restoring its original beam recovered those widths. Measure the profiles that a new change could affect even when they sit outside the main review angle. [Compared geometry and side studies](Docs/Testing/research-battleship-branch-deck-and-blade.json).

## 2026-11-25 [M] Use two views to place a ship entrance

Delta Tree’s first open hatch matched the oblique painting but sat too far forward in the port drawing. Using the bow, stern and doorway station placed it 71.3% aft. Sampling the interior and surrounding frame separately then exposed which hull faces blocked the room. Keep the straight elevation beside the gallery view when judging attached armor. [References, meshes and checked sightlines](Docs/Testing/research-battleship-arrival-portals.json).

## 2026-11-25 [M] Check the report named inside a Perplexity export

The loose camera conversation pointed to a separate full report inside a ZIP. Its three loose figures matched the ZIP members byte for byte. The full report identified its exact console request in the header. For a mixed download, follow the attachment list, preserve relative figure names and compare the console download with the original report bytes. [Verified imports and attachment inventory](Docs/Research/research-battleship-reference-matching-returns-v1.json).

## 2026-11-25 [M] Inspect the material assigned to the visible surface

Delta Tree’s export includes roughness and normal textures on several materials. Its painted upper deck uses one constant roughness and no normal texture. Inspecting textures across the whole asset would miss that distinction. On Glacier, fixed-crop brightness identified a darker dock. The crop includes geometry and reflected light, so its brightness alone cannot determine lamp power. [Material assignment and measured crop](Docs/Testing/research-battleship-material-review-baseline.json).

## 2026-11-25 [M] Check the full width of an opening and the supports beside it

The centers of Delta Tree’s twelve exhausts all looked open. A ring of samples around each center found a mounting rail across two lower rims. On Glacier Tongue, probing the complete model identified the blade as the first obstruction at five marked gaps. Checking intersections at each end also found a detached crossing that looked connected in the gallery view. [Model, artwork and physical checks](Docs/Testing/research-battleship-stern-shoulders-and-dock.json).

## 2026-11-25 [M] Inspect ship geometry from the stern as well as the gallery

Three drive outlets could meet their painted centers while their racks sloped across the stern. Setting lateral mounting planes let all three rows share one axis and stay level. A straight rear view also exposed the remaining offset between the stack and pressure hull. Keep secondary cameras with the original art and give the owner both angles. [Matched renders and reopened geometry](Docs/Testing/research-battleship-stern-and-armor-seams.json).

## 2026-11-25 [M] Check the far bank when aligning the near bank

Matching Delta Tree’s three near-side exhausts too closely from the gallery camera raised the far drives above the mast. The stern study constrained the bank spacing. That kept the skyline credible while bringing the visible outlets closer. [Model comparisons and measurements](Docs/Testing/research-battleship-registered-profiles.json).

## 2026-11-25 [M] Keep some painted features out of the hull fit

Thirteen painted corners guided Glacier Tongue’s bow. Five separate edge heights, checked in the same gallery camera, averaged 62.57 pixels from the painting before and 9.61 after. That check exposed a real change in the mesh while leaving taper, depth and finish to visual review. [Checks and original art](Docs/Testing/research-battleship-stern-and-prow.json).

## 2026-11-25 [M] Compare ship features at the same camera

Reframing each revision hid errors in the mast and port blade. Saving the earlier Blender camera made both errors measurable. A line through the rebuilt hangar also confirmed real depth behind its lights. [Aquila measurements](Docs/Testing/research-battleship-reference-refinement.json) · [Reusable Blender methods in Asset Pipeline](<D:/OtherProjects/asset-pipeline/knowledge/blender-reference-modeling.md>).

## 2026-11-18 [M] D&B chat could collect details without forwarding a request

D&B’s website agent acknowledged the contact details, then said it could not forward an email or trigger a reply.
The chat produced no case number or human answer. A live representative can join that text chat when available, according to the agent.
Use the [saved question and chat receipt](Docs/Research/dnb-google-play-address-chat-v1.json) when the owner reopens the topic.

## 2026-11-17 [R] Check whose contract covers a mailbox

Direct Regus terms offer another center after a permanent closure. Davinci advertises that center under its own agreement.
Tie price, notice, inspection rights and mail handling to the same seller and plan.
For ordinary USPS mail, check the mailbox agreement's post-termination instructions. Legal notices follow separate arrangements.
See the [review and primary sources](knowledge/publishing-business.md#reliability-review-round-88).

## 2026-11-17 [J]: Provider quality precedes price

Owner prefers robust, stable, proven service even at a higher cost. The earlier cost-led comparison did not establish a reliability leader.
In round 90 the owner confirmed the order for address plans. Protect home-address privacy first, then favor dependable handling of important letters over unlimited scans.
Keep observed public-address outcomes separate from mail/service reliability; retain both useful evidence and its limits.
Compare support and address continuity before price, without treating higher expense as proof of quality.
Evidence: [current publishing priorities](knowledge/publishing-business.md#quality-before-price-round-84).

## 2026-11-17 [J]: Use collegial wording for outside inquiries

Owner prefers friendly questions such as "Could you please..." over directives such as "Please provide..." in provider emails.
Keep the needed details, use plain language, and show appreciation without sounding demanding.
Scope: correspondence tone, not new authority to send messages or purchase services.

## 2026-11-16 [J]: Reuse the saved publishing discussion

Owner asks to save the business/privacy discussion so later sessions do not repeat it.
Start with [the publishing reference](knowledge/publishing-business.md), then follow only relevant evidence links.
Keep confirmed owner facts, tentative preferences, researched rules and unresolved checks distinct.
Refresh changing requirements before action; do not restart broad research or ask settled questions merely because the session changed.

## 2026-11-14 [M]: Check real storage permissions
The legacy shared-bucket policy allowed anonymous reads of the entire Aquila backup prefix, including its Secrets folder.
Folder naming and a private Git remote do not establish S3 privacy. Verify bucket policy, public-access blocks and anonymous access.
Evidence and remediation: `knowledge/storage.md` and the setup receipt.

## 2026-11-14 [M]: Preserve client-specific loading
Claude imports the shared core through `CLAUDE.md`; Codex discovers repo skills through `.agents/skills/`.
Three Claude accounts need links to the same project-memory folder. Configured files do not prove fresh model loading.

## 2026-11-14 [M]: A text extension can contain media
An existing SVG template and HTML snippet contain embedded raster images. Check content as well as extensions.
Keep grandfathered exceptions hash-pinned; do not ban authored SVG templates or silently expand exceptions.

## 2026-11-15 [M]: Verify an actual isolated restore
The first concurrent restore stopped during missing-parent path resolution on Windows; the upload had passed.
Preparing directories serially before parallel downloads passed the nested-directory regression and all 1,557 real asset hashes.
Evidence: `Docs/Setup/storage-receipt.json` and `scripts/tests/test_repo_safety.py`.
Treat upload receipts as upload proof; verify a separate restore before claiming recoverability.

## 2026-11-15 [M]: Separate index bytes from staged content
The Git index byte hash changed after checks while staged content still exactly matched the starting commit.
A byte-hash mismatch alone does not prove a peer staged changes. Inspect exact mode/blob/stage entries before any reconciliation.
Evidence: `Docs/Setup/verification.json`. Preserve unknown changes and use an index lock for authorized owned-entry reconciliation.

## 2026-11-15 [M]: Build success does not prove scene startup
The production build passed while the development browser caught an initial change-detection error after scene creation.
Explicitly finish initial view synchronization before Angular's verification pass. Test actual navigation and input around the shared renderer.
Evidence: `scripts/qa-universe.mjs` and `Docs/Testing/universe-verification.json`. Final checks show no page or console errors.

## 2026-11-15 [M]: Keep glass and pointer rules shared
Mobile navigation and pause/help overrides can silently restore opaque fills despite a transparent shared glass class.
Use one glass fill across those surfaces, with text shadows for changing scene brightness.
Cancel context menus on the flight canvas only, and verify both canvas cancellation and ordinary HTML menu behavior.
Wait for route content and entrance animations before assertions or visual captures; immediate counts can race Angular rendering.

## 2026-11-15 [M]: Exercise the control, not only its value
The original browser regression changed quality with direct select-value assignment; it never exercised opening the native popup.
Use actual pointer, keyboard and touch actions for interactive controls. Quality now uses direct radio choices.
Three.js `setPixelRatio()` already resizes; following it with `setSize()` repeated the buffer reset on every preference update.
One conditional drawing-buffer update avoids that work. Evidence: `Docs/Testing/quality-control-verification.json`.

## 2026-11-15 [M]: Validate depth modes against the pinned renderer
Three.js 0.186.0 can enable reversed and logarithmic depth together, despite newer documentation describing automatic precedence.
Select them exclusively. Custom shader materials need common and logarithmic-depth chunks for the fallback path.
Actual approach/descent checks cover both modes; compilation alone did not catch incorrect occlusion.
Evidence: `Docs/Testing/planet-scale-verification.json`.

## 2026-11-15 [M]: Profile first use as well as warmed travel
Adding scene fog on first descent compiled new ship shaders and produced a 637.4 ms desktop frame.
Terrain and sky already provide haze; removing redundant scene fog reduced the final descent maximum to 12.8 ms.
The constrained first approach still peaked at 158.5 ms, versus 20.9 ms when warmed. Keep both measurements and their hardware limits.
Bounded terrain buffers and short travel checks are not proof of total GPU memory use or long-session leak freedom.

## 2026-11-15 [M]: Apply capital scale to every clearance path
Enlarging only the visible hull leaves planet collision, assisted routes and descent eligibility using small-craft distances.
Use the same conservative whole-hull envelope for all three; rotation at the boundary must remain safe.
Check actual mesh bounds against declared dimensions and test both boosted impacts and departure paths.
Evidence: `Docs/Testing/battleship-verification.json` and the capital-envelope model tests.

## 2026-11-15 [M]: Test mouse-button chords and camera return paths
Chrome emitted a button-state pointer move, then dropped capture when one mouse button released while the other remained held.
Preserve the remaining drag only for that known chord transition; clear other capture losses and all input on pause/blur.
Recenter orbit angles at a fixed radius. Linear camera-position interpolation from the bow cuts through the ship.
Native input checks cover both button orders and return-radius bounds in `scripts/qa-orbit-camera.mjs`.

## 2026-11-15 [M]: Order pointer capture before mouse lock
Chrome granted a mouse-lock request during pointer-down and rejected the subsequent pointer-capture call with InvalidStateError.
Capture first, then request lock. Skip capture for clicks while already locked, and release late grants after mode or route changes.
Native click, mouse movement, repeated click and Escape checks pass in `scripts/qa-interior.mjs`.
Keep drag and keyboard alternatives; mouse-lock support and permission can differ across browser hosts.

## 2026-11-15 [M]: Reject mouse spikes before updating camera angles
One injected 700-pixel vertical movement drove the walking camera from level to its 1.3-radian pitch limit in a single event.
Discard excessive individual-axis samples instead of clamping them into a smaller visible snap; preserve valid movement on the other axis.
Reset absolute drag origins across capture transitions, and keep supported fallbacks when requesting unadjusted input.
Native input and injected-fault tests are distinct evidence. Neither proves the exact event that occurred on the owner's mouse.
Evidence: `Docs/Testing/walk-camera-verification.json`.

## 2026-11-15 [M]: Projectile hits need arrival-time defense checks

Resolve swept contact against current bodies and planets, then inspect the defense layer.
Shield overflow must check armor; failed penetration must not become minimum hull damage. Existing rounds retain their launch ammunition.
Keep simulation cadence independent of visual quality; graphics changes must not erase flying rounds or alter their damage.
Evidence: `scripts/tests/combat-model.test.mjs` and `Docs/Testing/projectile-combat-verification.json`.

## 2026-11-15 [M]: Separate helm orders from personal input and pause

Hiding buttons alone does not remove piloting: keyboard and canvas handlers must also respect the active craft and control context.
Walking or changing room views must not cancel the battleship's order. Freeze route progress on pause; cancel only for explicit order/lifecycle changes.
Before a hangar launch, stop capital navigation before transferring the player's position to the shuttle.
Native checks cover both continued navigation while walking and the moving-ship launch boundary.
Evidence: `scripts/qa-navigation.mjs`, `scripts/qa-interior.mjs` and `Docs/Testing/automatic-helm-verification.json`.

## 2026-11-15 [M]: Pin installed Unreal and regenerate authored content safely

Launcher 5.8.4 requires build settings V7 for its shared editor products. V6 fails compatibility checks; do not force overrides.
Check the launcher registration, installed-build marker and exact Build.version before building a separate native project.
An existing generated material package must be fully loaded before resaving. Prepare initially failed until the commandlet did that.
Instanced meshes require their material usage flag before cooking; a successful C++ compile alone did not catch missing visual materials.
Evidence: native build/content commands and `Docs/Testing/native-foundation-verification.json`.

## 2026-11-16 [M]: Native captures catch coordinate and startup-order errors

Unreal's entry map offset the pawn at spawn. A world-space camera viewed pawn-local bridge geometry from below the floor.
Keep the camera and scene in the same coordinate frame; inspect packaged interior output, not only editor compilation.
Pawn startup can precede the game mode's persistence setup. Refuse early saves until the intended save directory exists in memory.
The corrected packaged runs preserve the isolated directory, restore its revision and retain the earlier file.
Evidence: `Docs/Testing/native-foundation-verification.json`.

## 2026-11-16 [M]: SDK verification needs its report, not only its exit code

Unreal Turnkey returned exit code 0 while reporting Android SDK status Invalid and missing Android Studio.
After installing Aquila's separate command-line SDK, it recognized NDK r27c but retained its Studio-specific host prerequisite failure.
Read the detailed status and verify the actual command-line build separately. Do not treat Turnkey's overall exit code as readiness.
Android File Server's default editor module also writes an authentication token into project configuration; disable unused server support before publication.
Keep SDK tools, caches, signing material and generated configuration private and outside Git.

## 2026-11-16 [M]: Android archive success does not prove cooked content is inside the APK

BuildCookRun with build, cook, stage, pak and archive succeeded but copied the earlier uncooked APK when package was omitted.
Inspect the final APK for its embedded content and verify its signature; compilation, archive exit status and an APK filename are insufficient.
The wrapper now requests the package phase explicitly. Device installation and launch remain separate evidence.

## 2026-11-16 [M]: Earlier projectiles cannot invalidate newly selected ammunition

Physical Galaxy testing switched to piercing rounds while standard rounds remained in flight.
An old standard impact set a global armor-block flag, stopping the new loadout and showing the wrong refit instruction.
Keep the old projectile's blocked impact and zero armor damage, but base firing eligibility on the currently fitted ammunition.
Handle stale flags in prior saves without erasing progress. A new native regression covers late impacts and restored piercing loadouts.
Six automation groups pass; physical input injection remains separate from human touch usability and sustained performance.

## 2026-11-16 [J]: Successful touch injection does not establish handset readability

Owner's first phone playtest found menu text small and hard to see despite successful command injection.
Use a separate phone layout with larger type and touch areas, fewer simultaneous controls and clear text over glass.
Verify the rendered device output and ask the owner about reading comfort; desktop previews cannot settle handset readability.

## 2026-11-16 [M]: Camera exclusion checks need an active-camera control

Paused gameplay disables camera rotation, so a steady paused view cannot prove that UI bounds exclude camera input.
Resume gameplay, compare a swipe over the visible menu with the same area after hiding it, and inspect scene movement.
Small temporal pixel differences are not camera movement. Avoid simultaneous owner interaction during injected input checks.

## 2026-11-16 [J]: Publishing research must include practical developer experience

Owner asked for guides from solo developers after repeated policy summaries left address privacy unresolved.
Find first-hand accounts with concrete setup steps and reported outcomes, then check their dates, jurisdiction and current platform rules.
Separate personal accounts, sole proprietorships and incorporated organizations; do not turn one country's success into a universal guarantee.
Do not stop at generic uncertainty when documented working routes can guide a practical plan.
Sources and applicability limits: [publishing guides](knowledge/native-release-direction.md#practical-developer-publishing-guides-round-49).

## 2026-11-17 [J]: Windows is Aquila's daily development target

Owner explicitly confirmed this workflow in round 75 and asked to save it. Use Windows for coding, debugging and normal gameplay checks.
Batch phone checks at playable milestones, after relevant mobile changes or for phone-specific defects.
Android compilation and desktop touch previews need no phone; retain separate physical-device and sustained-performance evidence gaps.

## 2026-11-17 [M]: Persist projectile damage at launch and rewards with their claim state

The expedition upgrade changes one turret's impacts without changing rounds already flying.
Store each projectile's launch damage scale alongside its clocks and trajectory; old saves default to their original damage.
Save reward plus completion, and upgrade plus debit, in the same revision. Reload tests must check balances and repeated attempts.
The expedition tests cover all mission phases, 30/60 Hz parity, practice isolation and duplicate rewards/refits.
Evidence: [expedition verification](Docs/Testing/native-expedition-verification.json).

## 2026-11-18 [M]: Test desktop look with relative motion at a stationary cursor

A packaged Slate hit test found the camera under open space and command buttons above it.
In both camera views, one 240-count movement and eight opposing 30-count movements canceled at the same cursor position.
This catches dropped fast movements and window-edge dependence. Physical mouse comfort still needs the player.
The desktop command canvas also scaled twice. Fitting it once doubled the 960×540 expedition button's interior from 15 to 30 pixels.
[Windows playtest evidence](Docs/Testing/native-windows-camera-playtest.json).

## 2026-11-18 [J]: Size desktop commands separately from touch controls

The owner accepted larger controls on the Galaxy and later found the enlarged Windows controls too big.
At 1280×720, the revised Windows strip measured 854 pixels wide. The top touch buttons kept their bounds in Windows previews.
Test each layout at its own target size. The owner confirmed the exterior mouse orbit in a separate check.
[Control measurements](Docs/Testing/native-windows-desktop-controls.json) and [owner response](Docs/Testing/native-windows-orbit-acceptance.json).

## 2026-11-22 [J]: Keep the native flight view clear

The owner wants all current readouts and controls hidden at launch. Put them behind one reversible command.
Carry that choice across exterior and bridge views. [Interface direction](knowledge/interface-direction.md#native-playtest-decision-2026-11-22).

## 2026-11-22 [M]: Release injected playtest keys

The previous live launch forced E every frame. At combat range, the expedition order became available each time the helm reached Hold.
The game repeatedly saved the order and retried the first expedition after defeat. The journal closed normally at revision 151060.
Start owner sessions without persistent input. For an automated command, send a single press and release in the game’s input path.
The isolated panel capture paired `Input.+key H` with `DEFER Input.-key H`. The packaged keyboard test sent separate press and release events.

## 2026-11-22 [J]: Observe the expedition independently

The owner chose a free RTS camera for the main view. Selecting a ship opts into follow. Orders still operate Resolute and the first-person bridge remains aboard. [Interface direction](knowledge/interface-direction.md#native-observer-decision-2026-11-22).

## 2026-11-22 [M]: Frame the restored ship on the first ready-world tick

A pawn can begin play before its campaign is restored. A fresh campaign at the origin concealed an incorrect camera start. A save almost 492 km away exposed it. The packaged check now verifies the actual saved coordinates and heading before testing free movement. [Observer evidence](Docs/Testing/native-rts-observer.json).

## 2026-11-22 [J]: Ships and worlds keep working when the player looks elsewhere

The owner's example pairs a survey with building another ship at home. Returning to Resolute should show how far it traveled during that time. [Fleet direction](knowledge/game-direction.md#homeworld-and-fleet-exploration).

## 2026-11-22 [M]: Keep each run's save history separate

The native loader pauses writes when one journal contains multiple run identities or divergent revision tips. For the planned run picker, open the selected run's own history. Restoring a save point should recover its universe and both sides' progress. [Native save contract](native/Aquila/README.md#local-save-contract) and [run design](knowledge/game-direction.md#starting-and-resuming-a-run).

## 2026-11-22 [J]: Share combat rules and isolate practice state

The owner wants to test a loadout or a balance change without starting a universe. Use the match's combat code in a temporary arena with repeatable starting conditions. The current practice command shares the expedition's state and changes damage scaling. Check both match damage parity and journal isolation before using the arena to judge balance. [Simulator decision and source](knowledge/game-direction.md#combat-simulator).

## 2026-11-22 [M]: Select the play mode before the pawn starts

A packaged bridge regression caught the pointer inheriting menu visibility on a direct match launch. Select the session in game-mode initialization, before pawn startup, and refresh the pointer once its controller and world are ready. Check direct entry as well as menu entry. [Windows simulator verification](Docs/Testing/native-combat-simulator.json).

## 2026-11-22 [M]: Verify the shortcut on the Windows desktop

The duel link in chat failed for the owner. A shortcut on the Windows desktop opened the packaged game directly. The game log recorded a standard duel and Windows reported a responsive window. Use the desktop shortcut for this playtest. [Direct launch and controls](native/Aquila/README.md#combat-simulator-on-windows).

## 2026-11-22 [M]: Keep impact position and display time separate

The damage sphere sits inside the drawn hull. Carry the incoming line into the struck ship's frame and intersect the visible shell or plating. Age the effects in presentation seconds so an 8× duel still shows the blast. Packaged frames checked contact position, pause, replay and both defeats. [Windows combat feedback](Docs/Testing/native-combat-feedback.json).

## 2026-11-22 [J]: Show both sides of an arena matchup

The owner could see Resolute stop firing but could not see Sentinel’s rounds or explain the difference. Show each ship’s fitted gear beside its meters. State which battery stopped and which armor blocked it. Give each ship independent fitting controls so a player can repeat the duel after changing one item. [Simulator design](knowledge/game-direction.md#fitting-both-sides).

## 2026-11-22 [M]: Check a visual switch against the rendered frame

The oval button and component visibility both reported success while the rim disappeared on screen. Keeping the powered oval registered and switching its material opacity restored its rim. Check against the previous working view at the same camera and simulation time. [Windows shield comparison](Docs/Testing/native-mesh-shield-trial.json).

## 2026-11-22 [M]: Measure the camera eye in simulation space

A constant distance from an orbit center can pass a camera test while the camera travels around the scene. Reconstruct the eye from a ship’s known simulation position and the rendered camera-to-ship offset. Check both orientation and travel during a drag and when releasing follow. [Windows free-camera measurements](Docs/Testing/native-free-camera-pivot.json).

## 2026-11-23 [M] Compare resolved shots across different firing rates

The faster plasma weapon missed more often by raw count because it fired more shots. It also landed a larger share. Hold the target course, armor and trial duration fixed. Compare hits against all resolved shots and count armor blocks separately. Projectiles still in flight have no outcome yet. [Windows lab measurements](Docs/Testing/native-combat-lab.json).

## 2026-11-23 [J] Keep turret ownership separate from mount capacity

An empty mount remains inspectable after all owned turrets are fitted. Move the actual item with its chip and ammunition. Both opponents need independent inventories. [Ship fitting checks](Docs/Testing/native-ship-fitting.json).

## 2026-11-23 [M] Keep defenses active until the final volley resolves

An opposing ship can die before its last rounds enter interception range. Keep ticking each surviving turret’s cooldown and checking incoming rounds. Test a real kill with hostile shots still unclaimed and a control where the shot reaches the survivor. [Final volley checks](Docs/Testing/native-phase-rounds.json).

## 2026-11-23 [M] Test the floating model itself

Click the projected center of each model and the physical port in a packaged game. A caption click alone cannot prove either target lines up with the 3D view. Centering rotation on the mesh bounds keeps asymmetric turrets over their hit areas. [Windows placement checks](Docs/Testing/native-turret-gallery.json).

### 2026-11-23 [M] Test shield depletion with the live damage scale

The standard cannon’s base damage is 10. The current duel applies the expedition scale of 0.035, so one live hit removes 0.35 shield. Starting the packaged trial at one scaled hit produced an exact refill to 100 at both speeds. A separate simulation check drives larger hits through both banks and into the hull. [Reserve Capacitor checks](Docs/Testing/native-defense-fitting.json).

### 2026-11-23 [M] Verify both contact surfaces in a miniature firing range

Map the projectile’s shield entry and hull entry to their respective visible surfaces. A phase round can then be seen inside the charged shell before it deflects. In the Windows fitting preview, a short hold on depletion also makes the later armor impact readable. The independent combat world supplies the hits, shield charge and hull health. [Packaged firing examples](Docs/Testing/native-firing-preview.json).

### 2026-11-23 [M] Measure the gap under a rotating fitting model

Check the visible silhouette against its caption at the smallest window size. A rotated mesh can have empty bounding-box corners below its last visible pixel. The three ammunition models had 9 to 34 pixels of clear space above their names across four packaged Windows views. [Ammunition fitting checks](Docs/Testing/native-round-models.json).

### 2026-11-23 [M] Keep the inventory when clearing a fitting

A ship without an initialized turret rack receives starter guns when a duel starts. Keep its rack and reset each body to an unassigned spare. Resolute returned all 30 bodies to stock, and replay left both cleared ships unarmed. [Windows reset checks](Docs/Testing/native-clear-fitting.json).

### 2026-11-23 [M] Apply fitting changes inside the current duel

Clear must update the ship’s equipment and live shield charge together. A turret held by the previous armor needs to try the new defenses. The simulation checks cover both ships, including a wounded hull, a spent reserve and a round fired before clearing. [Live fitting checks](Docs/Testing/native-live-fitting.json).

### 2026-11-23 [M] Fixed mount positions shaped both first hulls

Both first briefs prescribed the same three straight rows of turret sockets. Both exterior studies came back with broad, stepped decks dominated by those rows. The owner wanted to discuss the outlines and walkable spaces first. Preserve the fitting capacity while developing each ship’s silhouette and deck plan. [Ship design discussion](Docs/Plans/ShipHulls/README.md).

### 2026-11-24 [M] Keep the concept seed and the image job ID

The design seed records how the ship prompt was assembled. Sunburst exposes no image seed in its current model settings. The exact prompt, provider job ID and original file hash identify the image a player picked from the numbered gallery. [Ship collection](Docs/Plans/ShipHulls/README.md#the-60-ship-collection).

### 2026-11-24 [M] — Verify a textured exterior from the standalone export

Fresh Blender scenes loaded both portable models with their maps embedded. The unpacked map files matched the embedded bytes. Rendering with the same lights and camera checked the exported finish against the editable scene. [Ship material checks](Docs/Testing/research-battleship-materials.json).

### 2026-11-24 [M] Check the height of the docking bay itself

Glacier Tongue’s arch gives the model height while the dock beneath the plates reads as a slot. Rendered angles all inherit that geometry. Compare the bay opening and hull thickness with design references before detailing a revised model. [Hull profile comparison](Docs/Plans/ShipHulls/README.md#hull-proportions-and-reference-views).

### 2026-11-24 [M] Give overhead art a registered camera and floor plan

Glacier Tongue’s first overhead study still showed the side of its docking bay. A true overhead Blender guide corrected the camera. The three first deck studies also inherited exterior details. A flat routing diagram for each deck fixed the orientation and preserved shared access points in the reference set. Use the registered diagrams when placing the lift and stair. [Reference packs and earlier studies](Docs/Plans/ShipHulls/README.md#completed-reference-packs).

### 2026-11-24 [M] Verify the boarding world in the rendered frame

The first packaged walk passed through both doorways while its hull and deck rendered black. Movable runtime mesh components and lights restored the scene. The Windows boarding check now inspects the middle of each saved frame, away from the HUD, alongside its collision and input checks. [Boarding evidence](Docs/Testing/native-glacier-boarding.json).

### 2026-11-24 [M] Compare ship size from a fixed berth

The whole-ship orbit fits either silhouette in the frame. At the fixed shuttle sill, the deck-to-roof height measured 58.72 m and 116.11 m. At corresponding hull positions, the roof height doubled exactly within measurement precision. Keep the player, doorway, shuttle and camera fixed for an on-foot size comparison. [Windows size trial](Docs/Testing/native-glacier-scale.json).

The roof passed that check even when the landing pad still left 3.5 m beside each wing on both hulls. Measuring the slab’s four collision edges caught the missing scale change. The corrected larger pad leaves 39 m beside each wing. [Windows pad comparison](Docs/Testing/native-glacier-pad.json).

### 2026-11-24 [M] Check the entire shuttle approach

On Delta Tree, a box containing Peregrine’s wings, hull and tail cleared the approach to its parked position. Lowering that box onto the apron registered contact. Keeping the dock, nearby hull and fittings in both checks tests clearance against the same world the player sees. [Packaged boarding checks](Docs/Testing/native-delta-boarding.json).

### 2026-11-24 [M] Check a shield hit from the player's eye

A shield impact projected inside Delta Tree’s window while the roof still hid part of the flash. Moving the bridge to the tower’s forward edge exposed the bow. A light on the sill now follows damage to the visitor’s ship. Compare the quiet window and the hit from the same standing position. [Windows bridge duel](Docs/Testing/native-bridge-duel.json).

### 2026-11-25 [M] Check the gun base with the shield on

Trace the center and rim of each gun base against the rendered hull. Check the same mount up close with a powered shield. Scaling a gun with the entire shield drew a second barrel above a seated cannon. Using only the hull for the shield removed that copy. [Packaged checks and views](Docs/Testing/native-duel-hulls.json).

### 2026-11-25 [M] Check bridge transfers with rounds in flight

Pause during a volley and switch bridges. Compare round IDs, positions and velocities before advancing the clock. Then walk several steps, turn, and make the round trip. This checked the same fight from both sides and exposed each bridge’s saved footing and view to a separate test. [Packaged two-bridge checks](Docs/Testing/native-two-bridges.json).

### 2026-11-25 [M] Check texture coverage on the playable mesh

The early exterior models had packed textures while the playable hulls assigned one texture coordinate to every corner. Checking texture area per face now covers all 10,364 Delta Tree triangles and all 5,596 Glacier Tongue triangles. Compare fitted armor to the sample for that ship. Each hull uses its own painted panels under the armor tint. [Surface checks](Docs/Testing/native-ship-finishes.json).

### 2026-11-25 [M] Compare the mesh the game actually loads with the selected artwork

Both Windows hull exports matched the boarding proportion studies byte for byte against the finish receipt. Rendering that geometry in gray beside each gallery original exposed straight spokes in place of Delta Tree’s curved branch walls and a thin rail in place of Glacier Tongue’s deep blade. The prior texture and boarding checks did not measure those features. [Compared sources and views](Docs/Testing/native-hull-likeness.json).

### 2026-11-25 [M] Check the review geometry after removing the paint

Each revised ship reopened from its self-contained 3D export at 1,280 m. Rays through Delta Tree’s modeled deck found eleven recessed courtyards. Separate rays through Glacier Tongue found all three crossing roofs and floors. A painted view, gray view and free orbit let the owner judge likeness separately. [Geometry and interchange checks](Docs/Testing/research-battleship-hull-review.json).

### 2026-11-25 [M] A matching highlight can hide a flat wall

Glacier’s uniform dock finish came closest to the painting’s whole-opening highlight. Zooming into the rear wall showed bright, blank panels. Two patterned surfaces improved the interior color and brought back service details. Sampling nearby armor isolated the change to the dock. [Lighting comparisons and measured regions](Docs/Research/research-battleship-reference-matching-review-v1.md#materials).
