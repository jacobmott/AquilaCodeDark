# Application architecture

## PvE extraction on Windows

December 18, 2026 · [Controls](../native/Aquila/README.md#pve-extraction-on-windows) · [Rules and prototype differences](../Docs/Plans/PVE_EXTRACTION.md) · [Windows checks](../Docs/Testing/native-extraction.json) · [One-wave playthrough](../Docs/Testing/native-extraction-film.json).

After each polish pass, [record a full extraction](../Docs/Plans/PVE_EXTRACTION.md#repeat-the-playthrough). The Windows automation film path pins the original addresses while using actual chart hits, shipyard orders, battle results, cargo and crate rolls. Ordinary extraction tests still exercise loss, transfer and resuming a jump. Match event times before comparing two runs at the same timestamp.

The first filmed trip used the full chart and a fresh profile. The local shipyard unlocked the corvette after eight secured crates. Building it spent eight supplies and left all eight sealed crates available. Opening a green crate saved both resource stacks and seven remaining crates. The in-game cargo reload confirmed both totals.

[Campaign navigation](../native/Aquila/Source/Aquila/AquilaAtlasCampaign.cpp) reuses generated star addresses. The [home port](../native/Aquila/Source/Aquila/AquilaAtlasModules.cpp) and [orbital city](../native/Aquila/Source/Aquila/AquilaOrbitStageYard.cpp) render the selected ship and up to two actual reserves. Galaxy numbers identify local bases. The starter route finds an existing danger one planet. Scouting is free. Each departure reserves one serial and its loadout in the [shipyard](../native/Aquila/Source/Aquila/AquilaShipyard.cpp) before combat begins. The regional stock account earns one supply per crate plus ore. Unspent stores return. The Treasure Room contains the sealed boxes and their reveals. Freight ships supplies only.

[Wave logic](../native/Aquila/Source/Aquila/AquilaOrbitWaves.cpp) runs on the existing 30 Hz combat clock. System danger and wave number set group composition. Leftover wrecks can turn forecast scouts into thieves. Mining and salvage share the hold and reserve returning shuttle cargo. Jumping closes both collection routes. Death takes priority over a simultaneous jump completion. A successful jump releases only the manifest already aboard. Suspended trips resume in place. Abandoned wrecks do not persist after a trip ends.

[Storage](../native/Aquila/Source/Aquila/AquilaShipyardStorage.cpp) uses two checksummed revisions under <code>Shipyards</code> beside the isolated profile's <code>Cargo</code> directory. One stream holds all local bases, freight, last receipt, one active orbit or a pending delivery. Saves cover launch, key orders, phase changes, incoming crates, five-second intervals and menu suspension. Malformed slots and stale writers block changes. The yard records a successful return and its outgoing delivery ID together. [Cargo](../native/Aquila/Source/Aquila/AquilaCargo.cpp) commits that ID and the sealed grade counts together. The yard then acknowledges receipt. Reopening after an interruption retries the same ID without paying twice. Reopen the campaign after cargo or yard conflicts. Separate training, simulator history and patrol rules continue below.

### Engraved controls

The [round 77 comparison](../reports/aquila-unreal/inspect-mark.js) adds interactive elements over the existing station still in the report only. [Findings and proposed input rules](../Docs/Plans/PVE_EXTRACTION.md#finding-object-information). Round 78 implements the [circled i](../native/Aquila/Source/Aquila/AquilaAtlasMark.cpp) in game. Its glyph stays fixed on a dark socket. A single rim sweep on approach leaves the hit area unchanged. [Motion preference](../native/Aquila/Source/Aquila/AquilaInspection.cpp) is cached per process.

The Windows [dispatch deck](../native/Aquila/Source/Aquila/AquilaAtlasDispatch.cpp), [navigation instruments](../native/Aquila/Source/Aquila/AquilaAtlasInstruments.cpp), [survey](../native/Aquila/Source/Aquila/AquilaAtlasSearch.cpp), [yard](../native/Aquila/Source/Aquila/AquilaAtlasModules.cpp) and [combat seat](../native/Aquila/Source/Aquila/AquilaAtlasDocks.cpp) share the [inlay renderer](../native/Aquila/Source/Aquila/AquilaAtlasInlays.cpp). Clear this instance pool on every draw, including a redraw without a simulation tick. Each mounting transform defines a circled i and the four edges of its socket. Project the pointer ray onto that same local plane. Reject back faces and pick the closest matching socket. Moving away retracts the reader unless pinned. Resolve pins by key and mount position in the appropriate frame, including the moving cockpit. Never trust a previous frame’s index alone. The first click outside a pinned reader dismisses it. Suppress the dismissed mark until exit or another click. Reset pins on camera and layer changes. The operation and the information use separate hit regions. Passive instruments also intercept navigation clicks.

The [Treasure Room](../native/Aquila/Source/Aquila/AquilaTreasurePanels.cpp) uses the same interaction rule with its own room coordinates. The walking camera supplies the mouse ray. Information is attached to a control, seal or prize. Keep the chest reachable using its latch. No changes to loot, balance or save format. Occlusion checks use control volumes. They do not model every bolt or truss. Touch has a separate layout.

### Simulator instruments

[Carrier](../native/Aquila/Source/Aquila/AquilaSimulatorUI.cpp), [fighter](../native/Aquila/Source/Aquila/AquilaWingConsole.cpp) and [bench](../native/Aquila/Source/Aquila/AquilaBench.cpp) orders share a [3D instrument stand](../native/Aquila/Source/Aquila/AquilaConsole.cpp). The stand attaches to the spectator camera. Local depth scales with the near plane in miniature cockpits. A common projection places each physical part and its help socket. A pointer release routes through the [same pick path](../native/Aquila/Source/Aquila/AquilaConsolePilot.cpp) tested by the Windows walk. Inlay picks precede controls and world navigation. A press pass evaluates a visible command against current state. Changing modes hides both the mesh pool and the separate lettering actor.

[Ship History](../native/Aquila/Source/Aquila/AquilaArchiveDeck.cpp) reuses the dispatch scene and equipment. Group newest records by persistent hull ID on entry. Selecting a model limits the shelf to its battles. Selecting an opposing model opens the stored encounter. Leaving the replay restores the selected hull and shelf. The Memory Room remains a separate route back to the walking camera. [Rendered checks](../Docs/Testing/native-simulator-instruments.json).

### You are the ship’s AI core

[Civilizations](../Docs/Plans/PVE_EXTRACTION.md#civilizations-across-galaxies), round 92. Keep the player’s AI identity separate from the inhabitants at a destination. Digital, biological and cybernetic describe where intelligence resides. Hull material, armor and weapons alone cannot identify a civilization. The [atlas](../native/Aquila/Source/Aquila/AquilaAtlasData.cpp) currently derives a technology specialty from the galaxy and danger from the system. Neither identifies who lives there. Robot crews and mirrored forces at Salt Reach describe the current build. Other civilizations remain design work.

December 19, 2026. Jake’s round 84 [player direction](../Docs/Plans/PVE_EXTRACTION.md#robot-crews) supersedes the human captain and [earlier staffing](game-direction.md). You are the mind of a living ship. Its hull, sensors, workshops and robots are ways you act and perceive. You decide where to go, what to construct and when to extract. Keep the choice to observe, delegate or take direct control. Other ships address you as a peer. Each has its own voice and experiences damage to its own hull.

The [ground strategy proposal](../Docs/Plans/PVE_EXTRACTION.md#inhabited-worlds-and-robot-armies) extends core orders to robot squads. The round 85 report uses its own temporary state. It cannot write to the game. In Windows, [Salt Reach](../native/Aquila/README.md#salt-reach-on-windows) keeps its own deterministic ground fight inside each eligible extraction raid. Both layers share the orbital clock. Only the raid debits stores, counts cargo and resolves extraction. Surface cameras draw the same units in local metres without advancing them. New deployments use WVE4. Save a bounded log of accepted walker orders alongside the clock and awarded crate count. Reapply same-tick commands in insertion order. The 128-command limit bounds replay work for one 40-second sortie. WVE3 preserves the older mixed squad with tanks. WVE2 reconstructs the earlier tracked squad with its original movement and damage rules. Never change the lineup or outcome of an existing sortie when adding a class. Rebuild the unit poses, scout states, fort damage and shells from the danger band, orders and tick without replaying economy side effects. Preserve that simulator version when changing combat rules. Old WVE1 trips load without a squad. Keep the pilot archive and cargo receipts separate.

#### Building and directing robots

The [core at dispatch](../native/Aquila/Source/Aquila/AquilaCoreView.cpp) leads to two physical presses. Each comes with one kit. The first order builds a robot in five seconds. Both presses can work together. Return to dispatch and work continues. An intervening level change can interrupt the build without consuming the kit. Reduced motion keeps the assembly stages visible.

A second order [links the scout or dispatches freight](../native/Aquila/Source/Aquila/AquilaAtlasDispatch.cpp). The scout opens the regular survey in its eye view. The independent survey stand still starts in orbit view. The cargo robot uses the existing Vale shipment, one sealed crate in nine seconds. Wait for the shipment and the other press before linking the scout. The same hold supplies the Treasure Room. The machine at the press represents the order. The trip to Vale runs on a timer.

[Cargo persistence](../native/Aquila/Source/Aquila/AquilaCargo.cpp) records the finished robots per profile. A kit counts as used only after a successful write. Legacy holds keep their format until the first completed robot. The new format uses two bits beside the existing equipment flag and a distinct version. Mixed versions load together in this build. Older builds refuse an upgraded hold. Duplicate completions and stale writes fail. [Windows checks](../Docs/Testing/native-ai-core.json).

#### Robot crews and fighter seats

Delta Tree and Glacier Tongue keep their seated fighter pilots. Each is a robot at the controls. A future drone can integrate flight control directly into the hull and dispense with the seat. No decision yet on how independent either kind becomes when cut off from its ship.

[One model](../native/Aquila/Source/Aquila/AquilaDeckRobot.h) serves three scales. The dispatch stand has a small selectable unit. The pier instantiates a stationary handler and a moving inspector. A handler displays one case when this galaxy has any recovered module outside a socket. Installation clears that display when the last module goes in. No cargo changes hands through this animation.

The survey operator uses the [same shape](../native/Aquila/Source/Aquila/AquilaWalkingCamera.cpp) in centimetres on the existing movement capsule. Drive rotation follows signed forward travel. Visibility changes with the survey lens. The stand opens a dedicated boarding session with no flat HUD. Keep controls on the model’s inspection mark. Escape leaves the session. [Packaged checks](../Docs/Testing/native-robot-crew.json).

The older suit flag buys a vacuum kit for mining robots. Its stored value, five-unit price and access to Rime are unchanged. Food and water carry no staff survival requirements. Keep the wall signs and combat saves. The older pilot assets remain on disk.

[Both pilots](../native/Aquila/Source/Aquila/AquilaCrewArt.cpp) share a rigid mechanical frame, with a camera eye, open pivots and grippers. Delta has amber optics, Glacier has cyan. Each fighter uses its old seat coordinates in centimetres. Its camera uses the same anchor in metres. The gallery lens looks directly at that anchor at 3.5°. The occupied hull, glass, landing gear, flight physics and shields remain separate. The orbit models, workshop, archive and fighter views use the same pilot meshes.

Build each mesh once while referenced. The weak cache releases unused variants. Set the material density to match the planar mapping of one metre per UV unit. Packaged builds skip the editor density pass. [Earlier checks](../Docs/Testing/native-command-chair.json) cover the original pilots and galleries. The command chair was retired in round 84.

### Carrier service

The [shop counter](../native/Aquila/Source/Aquila/AquilaShopFixtures.cpp) places the two samples, open kit and their engraved plates on the existing gallery rail. [Orders](../native/Aquila/Source/Aquila/AquilaShopInstruments.cpp) project the actual sample and plate locations separately through the active lens. The sample cannot consume a click that opens or dismisses its reader. The keyboard shortcuts and the controls share the existing order path. A paused job still owns its materials. The [wing save](../native/Aquila/Source/Aquila/AquilaDuelWing.cpp) commits an order once and applies the replacement only at delivery.

The [service bay](../native/Aquila/Source/Aquila/AquilaServiceBay.cpp) transforms the live deck into camera coordinates to share the inspection tools. Instrument values come from the fighter being serviced. The carriage checks inventory or damage on each active berth before choosing its destination. Switching between control sets retires pointers and lettering. Walking hands the camera back to the existing crew route. [Both carriers and all choices](../Docs/Testing/native-carrier-service.json). Dedicated hangar trials and extraction stores remain separate.

### Orbital horizon

The [home port](../native/Aquila/Source/Aquila/AquilaOrbitStageYard.cpp) uses one drawing unit per metre for local proportions. Both the active cradle and reserve arms use the [same class lengths](../native/Aquila/Source/Aquila/AquilaOrbitStage.h). Berth rails extend to suit the assigned hull length. Two reserve hulls can be visible at once. Two research battleships side by side remain visually untested. The selection models remain miniature. Neither the save format nor the shipyard economy changes.

The [horizon](../native/Aquila/Source/Aquila/AquilaOrbitStageHorizon.cpp) uses the direction from the eye to a fixed planetary centre. The angular radius equals the arcsine of radius over distance. An inward-facing cap follows eye translation at a depth of 24,000 local units, independent of camera rotation. Its tangent angle follows that ratio. A procedural map uses ray intersections at the reference altitude for coastline, storm and cloud foreshortening. The surface pattern is shared, rotated and tinted per destination. This is an orbit view only, with no ground collision or descent. Extraction combat shares this view but keeps tactical ship spacing and hull sizes. The legacy patrol uses its earlier globe.

[Service pier](../native/Aquila/Source/Aquila/AquilaOrbitStagePier.cpp) · [Trains and inhabited decks](../native/Aquila/Source/Aquila/AquilaOrbitStageCity.cpp) · [Camera travel](../native/Aquila/Source/Aquila/AquilaAtlasDockFlight.cpp) · [Scale and tests](../Docs/Testing/native-orbital-scale.json). The observatory remains available at an empty berth. Keys 8 and 9 select the pier and gantry after founding. Middle click leaves either. The walk-height pier uses a cut to clear its walls, a shorter near clip and much slower movement. The gantry adjusts for hull class.

### Physical home port

Round 74 scale check, December 19. In the [recorded build](../Docs/Testing/native-orbital-city.json) the [planet](../native/Aquila/Source/Aquila/AquilaOrbitStage.cpp) has radius 3,890. The [yard](../native/Aquila/Source/Aquila/AquilaOrbitStageYard.cpp) uses 576 for the main ring radius and 918 or 187 for the same cutter depending on selection. These are local drawing dimensions. The planet spans 8.47 selected cutter lengths. Do not infer physical metres or use a reserve hull as a ruler. Over the first 96 intervals of the [station tour](../native/Aquila/Source/Aquila/AquilaExtractionTour.inl), the camera moves 1,431 units end to end. The bearing to the globe changes by 11.1 degrees in fixed axes. No new scale chosen.

The [camera mounts](../native/Aquila/Source/Aquila/AquilaAtlasDockFlight.cpp) are fixed in the station's coordinate system. A moving viewpoint changes neither the berth address nor the simulation. Camera travel raises the eye over the cranes. Pointer look, translation or wheel movement cancels it. The mouse ray tests the nearest intersected control sphere. A machine may use more than one sphere. These volumes approximate the parts and cannot guarantee pixel-perfect occlusion from every free camera position.

The [3D tools](../native/Aquila/Source/Aquila/AquilaOrbitStageProps.cpp) reuse the orbital renderer and pooled meshes. The [berths](../native/Aquila/Source/Aquila/AquilaAtlasBerths.cpp) keep fitting, founding, freight and navigation orders in the same transaction paths. The selected district shows only its own tools. The nearest focused machine carries a short inscription. The camera does not place the controls. No panel or text needs to render in a settled, idle port.

The return pallet previews up to ten cases from the latest landing. Hover for the exact shipment. The machine tank reads elapsed production. Its outside collars show completed units and partial work. Neither display writes rewards. [Windows route](../Docs/Testing/native-orbital-city.json) and [controller checks](../native/Aquila/Source/Aquila/AquilaExtractionTests.cpp).

### Base modules

The [module sockets](../native/Aquila/Source/Aquila/AquilaAtlasModules.cpp) belong to one local yard. The [return transaction](../native/Aquila/Source/Aquila/AquilaShipyard.cpp) credits hardware from the grades actually aboard when extraction succeeds. Delivery retries send the same sealed boxes and never roll for hardware. The yard validates that installed bits are a subset of recovered bits. Removing a module retains it. Freight reads the sending port's relay at dispatch.

The recycler stores seconds of work and the last accounted UTC second. The display derives production without saving each frame. Collection and removal settle elapsed time, cap it at 360 seconds and advance the timestamp. Restarting a stopped recycler resumes from stored progress. Negative elapsed time gives no credit. Local clock changes can still fill the six-unit buffer early. No trusted server clock is implied.

The new yard format adds 20 bytes per base. The previous reader layout remains available on load. Original yards start with empty sockets. Each subsequent save replaces one revision in the new format, preserving the checksum link across versions. Older executables cannot read the new format. [Regression checks](../native/Aquila/Source/Aquila/AquilaShipyardTests.cpp) cover old saves, multiple bases, offline limits, clock rollback, concurrent collection and invalid equipment.

### Chart search and survey

The [deep field](../native/Aquila/Source/Aquila/AquilaAtlasDeepField.inl) gives each destination a fixed three-dimensional position at a compressed scale. Filters affect brightness and ranking without moving the bodies. Nearby spiral disks have tilted dust lanes, a central bulge and a halo. Farther marks use simpler light shapes. The system view places most addresses within a much larger disk. Both views include destinations behind the starting camera. The [instruments](../native/Aquila/Source/Aquila/AquilaAtlasInstruments.cpp) stay in place when the camera leaves. Their names face the viewer. Check both the forward view and a [return from behind](../Docs/Testing/native-deep-space.json) after changing depth, text or hit testing.

[The two map layers](../native/Aquila/Source/Aquila/AquilaAtlasSearch.cpp) store selected mark keys separately. Rebuilding ranks only the current layer. A score of 75 or above means every active minimum passed. Sorting breaks ties by the initial camera direction and then stable key. Direct clicks can still visit dim lights. Left and right keys step through matches and turn the camera. Dragging, flying or scrolling cancels that turn. The result name recenters it. The chart never spends supplies.

[Planet surfaces](../native/Aquila/Source/Aquila/AquilaAtlasWorlds.inl) sample terrain on spherical normals. Star, planet, orbit and belt meshes stay pooled. Both map modes use the survey list. Extraction reads both incoming formations and mining crate limits from the wave simulation. Patrols retain their original opponents and single mining crate. The chart waits for its mesh renderers before taking terrain or star selections. [Automated route and render checks](../Docs/Testing/native-chart-polish.json).

## Star Atlas and contested orbits

[Charts](../native/Aquila/Source/Aquila/AquilaAtlas.cpp) run in the Windows menu. The free camera shares the world with the navigation objects. Each zoom layer uses its own positions near a fixed local origin. [Addresses](../native/Aquila/Source/Aquila/AquilaAtlasData.cpp) index 2,048 galaxies, 1,024 sectors per galaxy, 1,024 stars per sector and six planets per star. Only the current layer gets chart geometry. Names, six specialization scores, local ore and patrol risk derive from the address. Filters rank the weakest trait alongside the average match. The camera can leave the floating lenses behind. Home restores the initial framing.

[Orbital encounters](../native/Aquila/Source/Aquila/AquilaOrbitBattle.cpp) advance at 30 steps per second. The [stage](../native/Aquila/Source/Aquila/AquilaOrbitStage.cpp) reads positions, firing events, wrecks and shuttle state. Clicks in space project onto the patrol plane. One simulation owns every wreck in that orbit. Larger loot fields shorten the time until the next raid. A raider must escape with the crates. Intercepted cargo falls back into the field. The shuttle commits sealed cargo to the Treasure Room only at docking. A failed deposit preserves the batch and pauses site orders.

Visited planets keep separate site battles during this play session. The fleet withdraws when the player leaves orbit. The next visit advances up to three minutes of dry dock and scavenging for that site. Each galaxy keeps its own ore and refit across its planets. Closing the game ends these sites. Cargo and spent claims use the existing two-slot store. Both the original dispatch and the new contested claim check the same battle ID. The atlas can use either or both primary losses, including Fighter Arena losses. Past records cannot identify individual escorts. Orbital events do not write replay records, campaign saves or simulator victories.

## Treasure Room and shuttle deliveries

The [Treasure Room](../native/Aquila/Source/Aquila/AquilaTreasureRoom.cpp) attaches to the existing menu visitor and boarding geometry. Dispatch and opening use the same visible surfaces as the physical controls. The hold lives in the game mode so the shuttle clock survives leaving the room. A live carrier battle with one lost hull makes one recoverable wreck, keyed by its saved battle ID. Both ships share that record. The history reader supplies the newest unclaimed one. The replay format, match journal and simulator wing saves do not store cargo.

The [cargo store](../native/Aquila/Source/Aquila/AquilaCargo.cpp) occupies a separate folder beside personal Ship History. Dispatch reserves the battle and saves the trip with its delivery grade. Arrival exchanges the trip for sealed crates. Opening consumes one seal and credits a stack at every grade through the chosen one. The resource and quantity rolls, last receipt, stock and advanced random seed commit together before the lid lifts. The only trade in this trial buys a vacuum kit. The shared hold has no campaign effects.

Two alternating files store revisions and checksums. The Windows writer checks the current revision and checksum under an exclusive handle and verifies pending bytes before replacing the inactive slot. If a present slot is damaged or revisions conflict, the game refuses to write. Back up both copies before investigating damage. A stale view cannot grant the same delivery twice. Time spent away from the game gives no offline progress.

The [projections](../native/Aquila/Source/Aquila/AquilaTreasureLight.cpp) use unlit translucent meshes without collision. Pointer tests use the visible switch planes. The [reward models](../native/Aquila/Source/Aquila/AquilaTreasureRelics.cpp) use the committed type and grade for each stack. The room keeps six display positions. It replaces a model only when its material changes. Prize motion uses local time and leaves the cargo seed untouched. Changing the selected crate clears the display. Only stock and the receipt persist.

The Windows [walkthrough](../native/Aquila/Source/Aquila/AquilaTreasureFilm.inl) uses a separate camera in the room test. It selects controls through the visitor’s hit test and samples frames less often during shuttle trips. Cargo time and opening animations follow the normal game clock. The [guarded launcher](../scripts/ship-art-review/fighter_arena.py) allows 720 seconds for this capture. The first take hit the 240-second process limit while frames were still arriving. Increasing only the stalled-process limit would leave the shorter overall deadline in effect.

## Memory Room and replay storage

**Enter Replay** transfers the player's view between the deck walker and the existing spectator. The room stays loaded and hidden while the spectator is active. The projector stops updating until the player returns. Both transitions preserve the same simulation, clock, speed, pause state and archive selection. Returning restores the walker's view and resumes Movie Night on the wall. Entry requires a matching saved encounter. The ordinary Ship History viewer still returns to its list. No camera data enters the replay format. [Playing alternate outcomes](../Docs/BACKLOG.md) remains a separate, deferred feature.

The [Memory Room](../native/Aquila/Source/Aquila/AquilaMemoryRoom.cpp) is a visit from the main menu. A boarding walker owns the player's view on a separate deck adjoining the same core geometry. The exterior observer supplies Movie Night to a 1280 × 720 render target on the wall. Both views share the same simulation. A world-space ray selects the [switches and wall rows](../native/Aquila/Source/Aquila/AquilaMemoryPanels.cpp) by their actual face transforms. Starting a first duel is an explicit action. Replaying an existing record leaves it unchanged. The combat deck and its core remain independent.

The [archive](../native/Aquila/Source/Aquila/AquilaBattleRecord.cpp) reads earlier individual records. It appends new records to one of 256 files chosen by the low byte of the first battle ID field. Each record has an eight-byte prefix with a signature, length and inverted length. A checksum protects the payload. A bounded scanner skips malformed spans, rejects duplicate IDs and finds later intact records. The reader still loads the whole list into memory. Test the cost of that step before targeting lower-memory devices.

## Ship History and Movie Night

Jake approved opening Aquila for necessary local tests on December 17, 2026. This is standing approval. Do not ask again for routine isolated Windows runs. Preserve both real journals and both protected simulator victories. Recheck them before each launch. Use Epic Launcher 5.9 and separate save and user folders. No input injection. This changes no external permissions.

[Battle records](../native/Aquila/Source/Aquila/AquilaBattleRecord.cpp) store a starting configuration once per autonomous encounter. Both hulls reference the same record. A persistent hull ID travels with the winner through the next simulator checkpoint. A fresh hull or arena start gets a new identity. Older wing files have no known lineage. Campaign saves do not enter the archive.

[Playback](../native/Aquila/Source/Aquila/AquilaBattleHistory.cpp) uses the original 120 Hz simulation clock. It checks the end tick, losses and a checksum of selected combat fields. This checks the outcome, without proving that every frame or transient effect matches. A live refit or engine override invalidates the recipe. Supporting orders would require a timed action log. Change the replay rules version when combat or collision changes. Incompatible records stay on disk. Long-term preservation across rules changes would require keeping compatible simulation readers or recording more battle state.

[Movie Night](../native/Aquila/Source/Aquila/AquilaMovieNight.cpp) reads the current fight from the spectator pawn. Shot selection uses exposure, weapon activity, relative motion, hits and destruction. The camera cannot issue combat orders. The same director works on a replay. Paths and selected cuts stay outside the file.

## Carrier spectator cameras

The simulator mounts camera controls on the spectator stand. The followed carrier stays the origin. Its orbit can frame the opposing carrier or an airborne fighter using the fighter’s berth number. Turret cameras use the fitted socket and animated head pose. They read the current equipment and damage on each update. The existing bridge visitor keeps its own heading, footing and mouse look. All spectator state stays outside the campaign journals and simulator wins. [Controls](../native/Aquila/README.md#combat-simulator-on-windows) · [Windows checks](../Docs/Testing/native-carrier-cameras.json).

During the camera trials a green marker still projected onto a black frame. Check the selected head against the player view and check the rendered pixels separately. A marker alone cannot prove a clear view. The camera uses a local near plane behind the selected head to exclude foreground deck geometry.

## Shared shop parts

The Windows simulator stores vacancies for the winning carrier only. The parts mask follows the duel series even if the winner changes. Each side owns its bit. The third simulator save format adds a sorted list of vacant turret slot numbers and a separate order target. Previous simulator wins contain only fighter data. Read those without inventing slot losses. Campaign journals use a separate format and directory.

Save slot numbers instead of transient inventory indices. Capturing the win includes empty slots and full game losses. Partial wear stays local to the encounter. A pending order has exactly one target. Spending happens with the order. The final save clears only its selected vacancy. A failed save cannot grant a replacement. Reopen and live delivery derive the next roster from the same carrier defaults and remaining vacancies. [Trial evidence](../Docs/Testing/native-shared-parts.json) · [Gameplay](../native/Aquila/README.md#one-set-of-parts-for-two-jobs).

## Fighter arena

The [Windows arena](../native/Aquila/README.md#fighter-arena-on-windows) has its own session and clock. Each wing uses one occupied fighter slot. All action stays in memory. No carrier movement, return orders, service, decoys, checkpoints or campaign saves. Switching from a carrier duel ends the current unsaved fight. Main menu and replay clear the arena.

[Arena flight](../native/Aquila/Source/Aquila/AquilaFighterArena.cpp) uses a fixed 120 Hz step. Both pilots read the previous positions and velocities before movement. Each coasts through a crossing. Steering applies a limited velocity change per step during the return. Thrust can act sideways. The nose can rotate while the fighter still moves away. The next approach changes plane with each pass. Swapping trades initial positions, acceleration limits and pursuit styles. No orbital gravity, propellant use or pilot acceleration limits are modeled. These are game units.

The [shared fighter rules](../native/Aquila/Source/Aquila/AquilaCarrierStores.cpp) supply ammunition, burst timing, guidance, contact with the moving mesh and shield recovery. The arena scales damage separately for Pulse, nose and Echo hits so the wider firing windows can sustain a duel. Layer totals count damage separately. A shot that exhausts the shield and reaches armor adds one to both counts. A loss stops new shots. Shots in flight can still produce a draw.

The overview fits both craft and marks their recent paths in team colors. Flight time starts after both intact fighters have drawn. Following one fighter changes only the view. The isolated simulation can test exchanges between fighters. It cannot establish target priority in a mixed fight. The carrier duel retains its existing orders.

The [spectator camera](../native/Aquila/Source/Aquila/AquilaArenaCamera.cpp) uses the selected fighter's own scale, position and attitude. The pawn owns camera state separately from the simulation. Local helmet coordinates supply the pivot for a seated look. A per-view near plane clears the inside of the helmet while retaining the seated model. Orbit rotation and distance stay relative to the moving hull. Each turret view reads the same local mount and aim as the rendered equipment. A disabled fitting stays visible. Breakup returns onboard viewers to an exterior view. The overview uses the larger fighter's scale and restores the default clipping plane.

The optional orbit lock follows one opposing wing slot. The pilot's current contact comes first, followed by distinct live contacts from the fitted turrets. The camera carries its previous horizon through each change of direction, independent of the fighter's bank. The turret option reads only the selected fitting's current contact. Between contacts it looks along the turret's direction and hides the marker. The cockpit never acquires a target. The camera cannot change the pilots' decisions. Multiple contacts are a selection test only. The live arena still launches one fighter per side.

The [overview dots](../native/Aquila/Source/Aquila/AquilaCarrierStoresVisuals.cpp) mark prior positions every nine steps. The upgraded arena hides them by default. Follow views hide both paths and allow an underside view. Short engine plumes follow acceleration. The [original fighters](../native/Aquila/Source/Aquila/AquilaCarrierStores.h) carry one 120-round magazine, four guided Echo seekers, 12 rechargeable shield points and 20 hull points. Both alternating nose flashes share the same magazine.

The [equipment](../native/Aquila/Source/Aquila/AquilaFighterArena.h) belongs to an arena encounter. Only the arena supplies upgraded shield capacity or an armor pool to the shared fighter rules. Shield damage in excess of the remaining charge carries into armor and then hull. Turrets turn independently of pilot aim. Each Pulse turret counts its own shots. An Echo turret uses the same four missiles and recovery time as its pilot. Count each missile once even when a turret launches it. Fighters do not spend carrier inventory.

Opening [Equipment](../native/Aquila/Source/Aquila/AquilaSimulatorUI.cpp) freezes the arena clock while a draft exists. A draft copies the settings of the current pair, never their depleted resources. Cancel discards it. Start duel copies the draft before resetting the arena. Replay and swapped starts retain each fighter’s equipment. Leaving the arena clears settings. No upgrade data reaches the simulator saves or campaign journals.

In the [arena](../native/Aquila/Source/Aquila/AquilaFighterArena.cpp), a hit must reduce hull before it can disable a turret. Collision uses the moving fighter mesh. The nearest fitted base within 7.5 local meters takes the loss. Repeated hits on a broken mount cannot jump to a neighbor. The turret stops tracking and firing until restart. Its remaining Pulse supply no longer keeps a duel alive. Shots already launched finish normally. The nose retains access to remaining Echo missiles.

Both modes use the [same fighter effects](../native/Aquila/Source/Aquila/AquilaCarrierStoresVisuals.cpp). Each fighter remembers up to nine recent shield, armor or hull contacts in its moving frame. Three shield waves can overlap. The carrier materials provide the impact clouds, shock front and secondary explosions. The arena retains 0.14 seconds of Pulse travel, clipped at contact, so shots between display frames remain visible. The 0.32 second turret flash, streaks and sparks all follow simulation time.

In Momentum, the arena gives the shield ripple 1.35 seconds and the blue contact cloud 0.78 seconds. These clocks are distinct. The fighter keeps a second list of up to nine spaced hull breaches until restart. The renderer projects each breach onto the visible skin when that surface is available and caches the local pose. Broken edges and glowing seams follow the fighter through turns. Breakup hides the marks. The carrier mode keeps its previous timing.

## Fighter visuals

The shop and flight views use the same intact fighter mesh. The flight view places each flash at a fixed point in fighter coordinates. On the December 12 models, both centers miss Delta Tree’s nearest surface by about 5.1 m and Glacier Tongue’s by about 4.5 m. The [editable models and exports](../Docs/Testing/native-fighter-visual-review.json) agree. These distances measure the center in 3D. The apparent gap varies with angle and glow. Preserve the [accepted flight behavior](../Docs/Testing/native-carrier-fighter-swarm-feedback.json).

December 13, 2026. Jake [chose recessed fittings for both fighters](../reports/aquila-unreal/inbox/20261213T072549Z.json) and added visible pilots in chat. Each [fitted and runtime export](../Docs/Plans/ShipHulls/carrier-fighter-art-sources.json) has one opaque material on the intact hull, with no separate pilot or canopy node. A seated figure behind that surface would be hidden. Proposed check for both craft during a future art pass: distinguish the pilot’s helmet and shoulders from the seat through front and side glass, from the gallery before launch and in a close turn. An empty seat alone fails. Occupancy during assembly remains a proposal. This first review covered the original art.

The [gallery sight lines](../Docs/Testing/native-fighter-pilot-study.json) cross both sides of Delta’s near cockpit wall and the outer surface of Glacier’s closed shell. At the proposed seats, clear roof panels alone would leave the pilot hidden from the gallery. With clear side glass, a 30 cm helmet would span about 9 pixels at the normal 82° field of view on a 1,600-pixel display. A 20° detail view would give about 44 pixels from the same position. These are projections. The helmet dimensions, seat positions and narrower angle are design assumptions. Keep the crew at human scale.

[Local Blender cockpit tests](../Docs/Testing/native-fighter-cockpit-prototypes.json) used a new opening and a separate thin, reflective canopy on each copy. Toggle the pilot collection separately from the seat, controls and glass. The hidden original remains available for matched comparisons. Jake [kept both pilot designs](../reports/aquila-unreal/inbox/20261213T082002Z.json). Delta uses an orange suit, amber visor and fork badge. Glacier uses a blue suit, white helmet and blade badge. At crew scale, both pilots are visible in close views. The normal gallery view makes them hard to pick out. The paint at the lower rim remains uneven, especially on Delta. These are static Blender tests under studio lights. The game still used its original opaque meshes during that study.

### Crew meshes in Unreal

The [round 28 Windows pass](../Docs/Testing/native-crew-runtime.json) added a local crew kit for each carrier. The [exporter](../scripts/ship-art-review/crew_kit_export.py) combines the approved shell opening, glass, station, smooth trim and two recessed fittings into the intact visual hull. The pilot is a separate child. The three shop sections show an empty station during assembly. The occupied model appears after delivery and flies in the simulator. Original meshes still supply collision, shields and breakup pieces. Missing kits fall back to the earlier art.

The engine's reduced fallback mesh lost canopy detail on the first import. The [loader](../scripts/ship-art-review/crew_kit.py) saves conventional meshes and checks their bounds, materials and triangle counts in a fresh process. The importing process can retain stale buffers. The normal game and isolated build share the same crew source and saved mesh measurements.

The flight renderer places each flash from a fighter-local center. The recording check reads the rendered instance back through the intact hull transform and compares both sides with the exported centers. Simulation, steering, damage and save rules keep their original coordinates. The camera for the two flight recordings runs only in an offscreen development review. It follows a live sortie after departure.

## Carrier crew walking

### Fighter surface studies

The original player still uses the [occupied shop kits](../Docs/Testing/native-crew-runtime.json). The [round 37 studies](../Docs/Testing/native-fighter-surfaces.json) keep all cabin, pilot and lighting insert positions from those kits. Preserve the carrier origins and the unmodified shop kits for comparisons.

Use the [Blender driver](../scripts/ship-art-review/fighter_surface_study.py) and [curved sections](../scripts/ship-art-review/fighter_surface_forms.py) for local geometry work. [Normal controls](../scripts/ship-art-review/fighter_surface_normals.py) isolate the lighting artifacts in the old shells. [Measurements](../scripts/ship-art-review/fighter_surface_metrics.py) compare both sides against the independent overhead drawing at the fixed fighter length. Sample openings separately. A correct outer contour can hide a filled window. Inspect the painting angle, side and pilot after each shape change. Reopen the saved scene and exchange model before judging export quality.

The [trial exporter](../scripts/ship-art-review/fighter_surface_kit.py) uses the reviewed hull intact for delivery. It cuts separate copies for assembly, maps normals from the intact shell and closes the cuts. Each wing carries its own inset light. Glass stays on the center section. The pilot remains separate until the ship reaches its berth. Five room meshes and the pilot retain their original triangle positions.

In the [round 38 Windows trial](../Docs/Testing/native-fighter-deliveries.json), the saved meshes reopened with 192 fewer triangles per hull than the source export. That matches the count of zero-area triangles with repeated corners across the glass and inserts. Compare LOD 0 after restarting the editor. The initial import returned much smaller counts. At nine seconds compare adjacent frames across the switch from three sections to the intact fighter. At 14 and 23 seconds inspect the seams. At 44 seconds inspect pilot visibility and glass. Fine seams still broke into dots at 1600 by 900. Changing anti-aliasing for one run per carrier softened some lines and left speckles. The player settings stayed unchanged.

For the [refined fighters](../scripts/ship-art-review/fighter_surface_finish.py), the trial exporter accepts <code>-- TAG --finish</code> in a fresh Blender background process. The switch selects a separate output folder. Original studies remain inputs. The exporter removes stand-alone joint strokes and uses the hull’s longitudinal and cross-section coordinates for filtered markings. Both sides deliberately share a layout. Unmarked parts sharing a material sample blank space. Delta’s honeycomb projects onto the existing inset surface. The nose and engine cover keep their narrow faces with a softened line extending onto adjacent panels. The canopy keeps its geometry and draws the outer face with a warm tint for Delta and a cool tint for Glacier.

Check texture references as well as image counts on export. The first Blender file stored one panel image per ship but exported a texture reference per finish. Unreal created eleven copies across both fighters. The background exporter now shares the references before serialization. A clean import and restart produced one panel texture per fighter and one extra honeycomb texture on Delta. Inspect the mounted lights, crew, cut edges and glass separately. The panel layout is specific to the station counts in the reviewed models.

The [separate playable copy](../Docs/Testing/native-fighter-player.json) combines the regular round 36 gameplay sources with the final round 39 assets. The game and recording copy have matching cooked data containers and indexes. Use [the new launchers](../native/Aquila/README.md#open-hangars-and-occupied-cockpits) to start on foot with independent progress for each carrier. Regular launches have no review camera or scripted orders. The check branch uses a fresh copy of the same win for the automated round trip.

In flight, [the intact fighter and pilot](../native/Aquila/Source/Aquila/AquilaCarrierStoresVisuals.cpp) come from the crew kit. The shield and breakup pieces still use the earlier fighter meshes. The [shield scale](../native/Aquila/Source/Aquila/Public/AquilaHullLayout.h) is 1.08. The [collision surface](../native/Aquila/Source/Aquila/AquilaFighterHull.cpp) also uses the earlier hull. Glacier shows a faint blue outline near the engines and wings. A still cannot establish whether its shape comes entirely from the shield. The flight tests kept the existing effects and simulation intact.

The machine shop replay can leave one checkpoint per carrier when the winner changes. Use the [shop verifier](../scripts/ship-art-review/machine_shop.py) to identify the winning save, then compare both files by carrier. In round 40, Delta’s delivery stayed in its checkpoint while Glacier held the next win. Both files matched the prior build.

The [flight recordings](../Docs/Testing/native-fighter-movie.json) show a separate model change on the repair deck. [The service view](../native/Aquila/Source/Aquila/AquilaHangarView.cpp) displays the older split pieces while any hull damage remains. When the repair completes, the intact crew mesh replaces them in one frame. At 30 steps per second the switch appeared on source frame 1,071 for Delta Tree and 1,034 for Glacier Tongue. The short cut keeps both transitions. The full runs also show a brief loss of camera tracking during each return.

For this exercise the packaged player can record directly with <code>-DumpMovie</code>, a separate <code>-UserDir</code>, <code>-UseFixedTimeStep -FPS=30</code> and a bounded duration. Unreal writes numbered PNGs without the interface. Keep the ordinary hangar screenshot option off for this method. It requests its own names without unique suffixes. Verify the final exercise stage, consecutive frames and process result. The game speeds up open space travel internally. The recording does not measure real-time performance.

### Open hangars and shops

Jake [kept both open hangar and shop layouts](../reports/aquila-unreal/inbox/20261213T092231Z.json). Keep the aisle, ramp and shop opening free of sign frames, posts and suspended lettering. Any text belongs directly on a solid wall beside the route. The earlier game build still has signs. The [local Blender studies](../Docs/Testing/native-crew-room-study.json) pair Delta’s amber floor lights with forked ribs and paired supports. Glacier uses blue seams, swept silver panels and curved supports. Glacier’s nearer shuttle hid low letters during the first turn. Higher, smaller paint on the wall beside the rib reads from the turn and ramp.

Jake [chose a held control](../reports/aquila-unreal/inbox/20261213T084603Z.json) for a closer look at a parked, occupied fighter after the visitor reaches the berth. Release restores the previous view. The report previews two stills from one standing eye. The crew stays tiny at 82°. A 20° view aimed at either helmet shows the pilot through the canopy above the rail in Blender. That report tested the design in Blender.

The [round 24 framing check](../Docs/Testing/native-gallery-framing.json) projects the proposed pilot positions from the guided gallery stop. At rest the camera follows the cart center. Narrowing the horizontal angle to 20° without changing that aim puts both helmets above the frame. The earlier Blender cameras aimed directly at each helmet from farther along the gallery. A closer view would need to aim at the occupied cockpit. Preserve the player's previous look on return. The walkthrough estimate places the crew about 12 m behind at delivery. Use actual arrival for any future close view. The later Windows check below measures actual arrival.

Round 28 brings the approved ribs, lit guides, landing, shop lining and supports into both crew routes. New box collision follows the ramp and guards. The shop entrance stays clear. At an occupied delivery berth, the prompt appears within two metres along the gallery. Holding **Z** keeps the visitor's eye in place and aims a 12° view at the helmet. The automatic camera absorbs the final cart movement while looking. Both packaged walks restored 82° and the previous heading within 0.05°. The check calls camera logic directly. Manual input remains untested.

The [round 29 recordings](../Docs/Testing/native-crew-playback.json) showed the freight door frame hiding the cockpit about 20 seconds into each 26-second job. The cart and crew both cleared the doorway physically.

The [round 30 delivery camera](../Docs/Testing/native-delivery-camera.json) follows the fighter on the open side of the stacked doors. During guided transfer it rises below the beam and widens from 82° to 101° to fit Delta's wider wing. It eases back to the visitor's eye by 25 seconds. The crew stays on the walkway. The adjustment is relative to the automatic heading to preserve free look. Manual walking, the parked pilot view and dispatch bypass it.

Both packaged walks check the camera line to the pilot seat against the door stack, the opening clearance and the return to standing. Compare the two moving views at 76% on the order counter. A parked view alone misses this obstruction. The quick gallery uses the same framing when following a fighter. Only the guided crew routes were recorded and checked in this pass.

The [round 32 gallery tests](../Docs/Testing/native-gallery-shortcut.json) showed why the visitor’s position matters. A first direct gallery visit starts at the counter, 17 m behind the assembly point. Joining four seconds after ordering gives the visitor time to catch up. Joining at 19 seconds puts the cart 49 m ahead of the visitor. The camera follows the cart through the opening, then returns to eye level by the same deadline as the full walk. That takes it back about 38 m. The frame hides the cockpit during the pullback and again as the visitor walks past after delivery.

The [round 33 gallery change](../Docs/Testing/native-gallery-follow.json) uses the distance along the walkway from the visitor to the cart. While following from the gallery, a gap of 30 m or more keeps the camera with the fighter, even after delivery. As the gap closes to 19 m, the camera eases back to the usual view. With the cart at 64 m, the visitor passes the end of the door frame at 33.55 m before the camera starts back. At 45 m the visitor sees the normal 82° view again. The guided walk retains its original timing.

Check from entry until the visitor reaches the berth, including the time after delivery. Checking only at 76% misses both obstructions. During both late Windows trials the maximum retreat fell from 38.3 m to 1.3 m. Every fixed-step walking and cart sample matched the earlier run. Both early views also matched. Confirm the pilot aim with vectors in world coordinates and verify the heading again on release.

Check the rendered frames alongside the sightline to the pilot seat. The line stayed clear even when the hull was missing in the first Delta Windows shortcut and full walk. Fresh runs with the same binaries showed the ship. The original runs lacked component state logging.

The [round 34 Delta investigation](../Docs/Testing/native-delta-hull-visibility.json) reproduced the missing hull on both routes in a separate Windows package. The shop swaps the three sections for the complete hull at nine game seconds. With graphics preparation limited to two or four workers for the test process, the hull was loaded, registered and visible to gameplay while its pipeline states were still compiling. Unreal 5.9's default strategy deferred its scene proxy. The pilot has its own component and can appear first. The hull drew within 11 ms of recorded preparation completion in the delayed shortcut runs. This explains the reproduction. The exact reason for delays in the earlier runs remains unknown.

At four workers the automated delivery ran in 3.675 real seconds. Starting the order after fighter graphics preparation kept all 875 camera and movement samples identical and showed the ship at delivery. A separate 26.002-second real-time run with the same worker limit drew the complete hull on schedule. The first assembly sections registered draws at 3.39 to 3.67 game seconds. A final frame cannot validate early assembly.

The [round 35 Windows tests](../Docs/Testing/native-shop-graphics.json) poll the shop before an accelerated order or walk. A restored job holds its test clock at the saved time while graphics prepare. The 60-second deadline uses wall time. Hidden assembly sections, the complete hull and the pilot can finish preparing without a scene proxy. Checking for every proxy before showing those parts would block forever. At each delivery checkpoint, require the expected parts to be visible with a scene proxy and an on-screen draw in the last quarter of a game second. Inspect the rendered frames for framing and occlusion too.

The separate [gallery runner](../scripts/ship-art-review/gallery_check.py) tests entry before the cart moves and at the doors. The immediate control skips the wait, uses elapsed time and records when all three assembly sections have drawn. In all three cases, let the automatic heading settle after the walker stops. Sample the wide view immediately before pilot inspection, then require the original heading within 0.05° on release. The test code adds no wait to player sessions.

The [round 36 startup comparison](../Docs/Testing/native-shop-startup.json) places a real-time order when the shop first checks controls. This happens several seconds before Unreal normally starts automation. With preparation capped at two workers, the original Delta run missed the entire nine-second assembly. The same build after the revised runs showed the sections together at 8.21 seconds. Glacier took 8.58. Both two-second views lacked the room as well as the fighter.

Build the shop at the planned deck transform before spawning the adjoining crew route. During that single build, raise pending static mesh pipeline requests to `EPSOPrecachePriority::Highest` with `CheckPSOPrecachingAndBoostPriority`. Include the initially hidden fighter pieces. The scene proxy for the delivered hull must exist before its pilot can appear. Keep the simulation clock and order path independent. No per-frame mesh enumeration or global renderer setting needed.

In separate two-worker runs the first observed draws of all three sections came at 0.63 game seconds on Delta and 0.57 on Glacier. These timings describe this PC with separate launch directories and intact driver caches. The first-frame order and diagnostic logging existed only in isolated builds. Keep both the immediate gallery control and the bounded waits on accelerated checks.

The conservative shop fit check takes the lowest roof corner across each full span. After allowances it leaves 1.10 m on Delta and 0.10 m on Glacier. The [footprint check](../Docs/Testing/native-shop-route.json) measures the sloping liner over just the occupied area. It leaves 2.973 m and 0.89 m respectively. Proposed room details stay inside the existing shop envelope.

In the [Windows shop walk](../native/Aquila/README.md#crew-route-to-the-machine-shop), the simulator loads a boarding bay with the ship’s existing hull, deck liner, airlock and station. Shop coordinates turn 180 degrees relative to the flight deck. Keep the metre-to-centimetre conversion at the actor transforms. The main shop has a narrower footprint than the two-berth end. Test both against the actual station profile including ribs. Only the shop layout shifts one stored craft. The separate shuttle survey keeps its original stands.

The possessed character walks up an 8 m rise, through the gallery entrance and beside the cart. Its capsule stays on the floor through the return. Progress stays in the winning wing save. The walker’s position is temporary. Quick gallery access and crew route entry are separate choices. [Route checks](../Docs/Testing/native-shop-route.json).

On either survey carrier, a deck robot follows an assigned route. The normal deck exit and the ramp have separate approaches to the rear airlock. Advance steering and arrival detection before handling the selected camera. The robot can drive behind a free camera or a fixed deck view. Movement uses the ordinary character capsule, floor and collisions at a 2.7 m/s pace. At the station the robot stops. Manual control is an explicit override. Save the turns during a detour so resuming cannot shortcut a bulkhead. [Two carrier assignments](../Docs/Testing/native-automatic-crew-walk.json).

## Carrier passenger cameras

On foot, the camera follows the boarding character’s upper body. Keep its world heading independent of the character’s facing. In walking orbit, the view turns in the mouse’s horizontal and vertical directions. Keep mouse yaw and pitch separate from keyboard orbit input. [Four signed mouse checks](../Docs/Testing/native-walking-mouse-axes.json). Resolve movement against the camera’s horizontal axes. Sweep a 22 cm sphere from the focus to the requested eye, leaving 2 cm at contact. Preserve the requested distance so it returns on the open deck. The walking trial uses the same physical ramp, doorway and character controls as ordinary boarding. [Both walking routes](../Docs/Testing/native-walking-orbit.json).

Peregrine and the parked shuttles share an authored fuselage center. The outside camera transforms that point with the selected craft. Peregrine’s default outside view can orbit over both poles. The player owns its world angle and distance. C restores an upright stern view at the chosen zoom. [Default launch checks](../Docs/Testing/native-default-shuttle-orbit.json). The flying shuttle also turns about that center. Its collision box and boarding ramp retain their own offsets. Inside, the eye travels with the window seat. Keep the seat, fittings and opaque glazing clear of the windows. [Camera and cabin checks](../Docs/Testing/native-shuttle-focus-cabin.json).

While Peregrine is outside, sweep the camera from its previous eye along the requested arc. The moving shuttle supplies the pivot, and the turn keeps the current radius. The first carrier contact ends the turn. Reverse input takes effect immediately. Wheel-out can travel along a glancing face until a wider orbit clears the carrier. A foreground obstruction can still hide Peregrine at any clear distance. The exterior camera uses closed 64 m sections of the full approved ship, including outer plates, appendages and native hangar fittings. Each section has sixteen crosswise support planes and a five-metre camera margin. Sweep the actual eye during turns, zoom and pivot movement. A passing obstacle cannot send recovery across the ship. An exterior eye stays outside through landing. A fresh view of a parked craft can use flight-deck air. Jake reported that this version felt better in play. [Full passenger comparison](../Docs/Testing/native-carrier-passenger-clearance.json) · [Jake’s feedback](../Docs/Testing/native-carrier-passenger-clearance-feedback.json). [Moving departure tests](../Docs/Testing/native-carrier-orbit-stop.json) · [Carrier volume checks](../Docs/Testing/native-carrier-orbit-clearance.json) · [Foreground obstruction feedback](../Docs/Testing/native-orbit-obstructions-feedback.json).

## Native foundation, 2026-11-15 local

Separate C++ project under `native/Aquila/`, targeting Launcher Unreal 5.9. The browser prototype below remains the design reference.
The native model uses fixed-step navigation and traveling-projectile combat, with a separate Slate interface and source-authored blockout scene.
Portable JSON revisions preserve campaign identity, world seed, navigation, combat state and flying rounds; device controls remain separate.
This first scene has one planet backdrop and one bridge. It does not yet port full exploration, shuttles or surface travel.
Native files, save contract, build commands and current limits: [native guide](../native/Aquila/README.md).
The native exterior observer stores its origin in simulation meters. In free view the origin is the camera’s eye. A drag changes its orientation. Forward and backward flight and wheel travel follow its line of sight. Strafing uses camera right, rise and lower use world vertical, and drag panning uses heading alone. In follow view the selected ship supplies the moving origin. The camera keeps the player’s world-space angle and orbit distance through turns, mouse release and retargeting. Ships, rounds, impacts, the signal and planet render relative to the active origin. The bridge retains its ship-relative frame. Distant stars follow camera translation.
On Windows, the Slate surface distinguishes clicks from drags. A visibility ray picks ship meshes in front of the planet. A selected ship supplies the moving focus. Free movement, empty-space clicks and losing the selected contact release follow without moving the camera. Viewing a ship leaves command ownership with Resolute.
The earlier [owner-confirmed exterior orbit](../Docs/Testing/native-windows-orbit-acceptance.json) remains available when following a ship. The free observer and bridge retain the chosen heading.
Match controls start hidden on both layouts. Desktop uses a centered command panel toggled with H. Touch uses two fingers to reveal large tabbed commands.

Normal Windows startup presents a mode menu before opening a journal. Play Match restores the expedition. Combat Simulator builds a fresh in-memory duel and calls the same battle entry as the survey encounter. Only Match can read or commit journal revisions. Restarting a duel replaces its entire state, including ship positions and shots in flight. The bridge, planet and expedition marker are built on first entry into a match. [Simulator controls](../native/Aquila/README.md#combat-simulator-on-windows).

Boarding Test opens a separate Windows world with a walking character. One exterior component group carries the hull’s 17-part Blender mesh, triangle collision and navigation lights. A size switch selects 6.4 or 12.8 metres per study unit. The pier braces and lift trunk refit to the spine. The pad grows from 71 by 90 m to 142 by 180 m about its inner edge at the crew walkway. Its slab, underframe and edge fittings rebuild together. The ramp and crew route stay fixed. When the larger outer deck disappears during a switch, a walker standing there moves inside the smaller perimeter. The close camera stays at shuttle scale and the whole-ship orbit fits the active hull. Entry from the main menu and direct launch select boarding before opening any match journal. [Boarding controls](../native/Aquila/README.md#glacier-tongue-boarding-test) and [scale trial](../Docs/Plans/ShipHulls/README.md#glacier-tongue-boarding-scale).

Delta Tree’s boarding hull carries a socket at the outermost round island, aligned with its connecting branch. The runtime fits that socket to the terminal floor and builds the rotunda, airlock and junction in the same frame. The Blender export opens those spaces in the hull’s collision mesh. Peregrine has its own component group, so a clearance test can sweep its entire envelope against the rest of the scene. Both ships share the shuttle, walking character and exterior camera controls. [Delta Tree measurements](../Docs/Testing/native-delta-boarding.json).

Delta Tree’s lift, command deck, cannon and drone share the boarding coordinate frame. The bay advances its own fixed-step combat while the visitor walks, rides or looks outside. Both cameras show the same projectile and shield contact. The training drone recharges in place after two seconds empty. A separate launch option retains the manual exercise for special scenarios. Standard boarding binds no target or trigger controls. Boarding never opens a campaign journal. [Bridge visit](../native/Aquila/README.md#delta-tree-command-bridge) and [Windows firing checks](../Docs/Testing/native-bridge-observer.json).

During a simulator duel, one visitor walks on either command deck while both ships advance. The renderer uses the occupied ship’s position and inverse heading to place hulls, projectiles and impacts in a human-scale frame. Delta Tree uses its boarding island and Glacier Tongue its forward observation crown. Each room keeps its own last footing and heading. Only the occupied deck has collision and its sill reflects impacts against that ship. Leaving restores the exterior observer. [Two-bridge checks](../Docs/Testing/native-two-bridges.json).

Both ships use the same battery firing and armor rules. The duel holds edits separately until launch. The expedition retains its standard weapons and existing journal fields. Each projectile contact records its incoming line and affected layers in the target ship’s frame. The renderer maps the line to that ship’s fitted ellipsoid or hull plating. Charge drives the quiet shield rim. A local surface direction drives each strike ripple. A lethal contact starts one destruction effect. Visual fitting leaves the simulation’s swept damage spheres intact. [Native combat feedback](combat-design.md#native-combat-feedback).

The arena uses the boarding meshes for Delta Tree and Glacier Tongue. The exporter places 30 gun sockets per hull on triangle surfaces and checks the footprint around each one. Saved port numbers resolve to those sockets in fitting, combat and muzzle placement. Delta Tree’s docking island locates the walkable bridge. The armor finish uses the hull’s armor material slot.

Both carriers use their continuous hull mesh at 108% about the ship pivot. Current combat, replay and fitting show this surface. Phase passage uses the original triangle winding to distinguish entry from exit. Contact waves and the observer’s starting view use ship-local positions. The older oval comparison survives in the historical capture. [Carrier shield proof](../Docs/Testing/native-carrier-conforming-shields.json) · [Earlier hull checks](../Docs/Testing/native-duel-hulls.json).

## Active universe, 2026-11-15

The owner approved building the shared 3D world with glass overlays after the Robinhood reference discussion.
Angular 18 remains the application shell. Three.js and its types are pinned to 0.186.0; no existing package was upgraded.
The active routes no longer import Phaser. Legacy game and ship templates remain available as source history.

- `src/app/app.component.ts`: one router outlet. The former global sidebar and Phaser event listener are no longer mounted.
- `src/app/app.routes.ts`: a persistent universe parent with Home, Ships, Atlas, Play and Settings children.
  Angular's default route reuse keeps the parent alive. The old detach-every-route strategy is no longer registered.
- `src/app/universe/universe.component.*`: accessible HTML controls, glass panels, responsive layouts, route state and preferences.
- `universe-scene.ts`: one WebGL renderer, camera, animation loop, flight input, bounded streaming, local saves and cleanup.
  Rendering runs outside Angular; instrument updates enter Angular about six times per second.
- `universe-model.ts`: deterministic sector/world identity, fleet data, coordinate helpers and validated versioned saves.
- `universe-art.ts`: original sky shaders, stars and source-authored ship meshes. No generated raster assets.
- `battleship-art.ts`: original Resolute exterior, instanced hull details, open hangar galleries and named future window/launch anchors.
- `ship-interior.ts`: a cached human-scale bridge, passage and hangar scene, using the same renderer as space.
- `interior-model.ts`: connected deck bounds, furniture clearance, substepped walking and nearby interaction zones.
- `combat-model.ts`: fixed-step projectile practice, automatic bursts, swept contacts, ammunition, shield/armor resolution and bounded pools.
- `combat-art.ts`: two aiming kinetic turrets, one drone, shield shells and instanced rounds, flashes, impact rings and sparks.
- `navigation-model.ts`: combat standoff/withdrawal destinations and bounded shortest-angle helm turns.
- `planet-fields.ts`: shared CPU and shader geography and height equations.
- `planet-visuals.ts`: distant globes, clouds, rings and custom-material depth configuration.
- `planet-tiles.ts` and `planet-terrain.ts`: bounded cube-sphere terrain planning, gradual construction and disposal.

Flight uses a perspective camera behind and above the ship, with full three-dimensional translation and yaw/pitch steering.
Shuttles retain keyboard thrust, strafe, height, boost, brake, left-drag steering and phone-sized pointer controls.
Capital flight uses navigation orders. Manual controls remain in source but are hidden and input-gated for the battleship.
Either drag orbits the exterior battleship camera without moving the ship. Walking controls remain independent.
Right-drag orbits around the controlled ship without changing steering, surface altitude or arrival assist.
Release eases back behind the ship along a spherical arc; reduced motion returns immediately. Camera offsets are transient.
Surface camera positions stay above sampled terrain. Pause, route changes and lost input clear camera control.
Only the flight canvas cancels context menus; HTML controls retain browser behavior.
Hull materials use object-space procedural surface detail with PBR lighting and an original runtime reflection texture.
Each distant planet uses a modest globe and separate cloud shell. Reflection textures are disposed with the renderer.
Panels, route changes, blur and visibility changes prevent held input from leaking into flight. Escape pauses.
Two nearby shuttle models give depth references during small-craft flight; they have no AI, damage or collision simulation.
The three earlier craft are shuttle classes. Resolute is the default capital ship for new voyages; old valid craft selections persist.
Its current dimensions are 13,600 × 4,800 × 1,280 m: 200×/75×/80× the Peregrine reference shuttle.
The owner requested twice the initial height, keeping length and width. Hangar anchors and openings follow the vertical scale.
Ship meshes match declared solid dimensions; exhaust is visual only. Fleet framing and flight handling follow vessel size.
Home's battleship action opens its fleet entry; the fleet view labels a reference shuttle at the same physical scale.
The exterior inspection mode parks Resolute and flies Peregrine from a lateral hangar approach.
Seven swept sample rays provide coarse hull collision. Open galleries remain traversable; this is not rigid-body docking or damage simulation.
Inspection saves retain parked capital position/orientation, and command return restores them. Route changes clear held input without losing the excursion.

Space loads a 3×3×3 neighborhood of 800,000-unit sectors, creating one world per frame.
Seeds recreate each world's identity when revisited. World radii range from 30,000 to 70,000 units;
Vesper has radius 60,000. Its diameter spans 2,000 starting-ship central hull lengths, excluding engines and bevels.
These are compressed game proportions, not real astronomical dimensions.
World positions stay in JavaScript numbers; visible objects subtract the current ship position before GPU transforms.
Evicted sectors dispose their geometry and materials. This supports continuing travel, not a claim of mathematical infinity.
The atlas supplies a six-second arrival assist. Shuttle manual input cancels it; battleship input cannot override an order.
Exterior arc waypoints avoid planets blocking the route.
The same swept collision check remains a final safety boundary if an unresolved obstruction remains.
Boost reaches 450 times maneuvering speed in deep space, slowing near worlds. Swept collision prevents tunneling through planet limits.
Ships stop at the greater of 3,500 units or 6.5% of planet radius, plus a conservative hull envelope.
Collision and arrival arcs use the same envelope, independent of rotation; arrival stops another 1,300 units out.
Descent eligibility includes that hull margin. Chase-camera rays shorten their reach if the planet would obstruct them.

Near a world, a shuttle descends over four seconds to 350 units above terrain; reduced motion skips the animation.
Capital trips use Peregrine; standalone shuttle trips retain the selected craft.
The carrier's orbital position stays saved. Orbit and surface use the same radius, direction, continent field and terrain heights.
The camera switches to the shuttle; this is still a controlled transition rather than unrestricted seamless atmospheric flight.
Tangent movement curves around the actual globe. Shuttle clearance ranges from 80 to 6,000 units above sampled terrain.
Surface walking, ground landings, economy, missions and multiplayer are not implemented. Orbital practice combat is described below.

Only one nearby planet gets detailed terrain. Six coarse face roots remain as coverage while a bounded quadtree refines nearby patches.
Each frame builds at most one 12×12 patch; obsolete patches dispose geometry. Shared field normals and inward skirts cover LOD borders.
Quality leaf budgets are 54/90/138, with ancestors included in resident caps of 70/118/182.
Low-detail horizons remain visible; this is procedural prototype terrain, not finished geological art.
Quality also caps drawing pixels at 1.2/2.2/4.2 million, star counts and shader detail. Light disables cloud shells.
Shaders warm asynchronously where the driver supports it. First-use compilation can still cause a brief frame spike.
Use reversed depth when the context exposes `EXT_clip_control`; otherwise use logarithmic depth with matching custom shader chunks.
Select these modes exclusively: this pinned engine version does not disable one automatically when both flags are true.

Local storage keys: `aquila.voyage.v1` and `aquila.preferences.v1`. Voyage payload version 2 contains ship, orbital position and yaw/pitch.
Version 1 positions migrate by the sector-size ratio, retaining sector identity; startup enforces the new orbital limit.
Surface excursions resume at the carrier after reload. Corrupt or extreme saves fall back to a new starting voyage.
No cloud save or account services are called. Browser storage restrictions are handled without stopping flight.
WebGL context loss pauses with a recovery notice; restoration stays paused. Missing WebGL 2 shows a readable fallback.
Development builds expose read-only `window.aquilaDiagnostics()` for the browser regression script; production builds do not.
Quality uses three native radio choices instead of a popup. Viewport dimensions and effective pixel ratio are cached;
the renderer receives one drawing-buffer resize only on actual size changes. Other preferences do not resize it.

## Life aboard Resolute

The approved first interior loop adds first-person walking, a usable helm, connected passage, parked Peregrine and launch/return.
Rooms are authored separately from the hull, as the owner requested. Eye height is 1.75 m; walking/running speeds are 5/10 m/s.
Substepped X/Z movement slides along walls and blocks consoles, the parked shuttle and the hangar's open-space boundary.
Approaching the helm or boarding station enables an F-key action and equivalent HTML button.
WASD walks, Shift runs, arrow keys look, and dragging also looks. A left click requests mouse lock; Escape releases and pauses.
Pointer capture must precede the lock request because Chrome can grant it immediately. Further clicks while locked skip capture.
Late lock grants are released after leaving walk mode, pausing or changing route. Drag and arrow controls remain available without lock.
Walking mouse input rejects individual axis samples exceeding 0.35 radians after sensitivity, and rejects non-finite values.
Only the suspect axis is discarded; continuous normal turns keep their full range. Rejected samples are never queued for later motion.
This guards both captured mouse input and absolute-position dragging; drag positions rebase even when their angular sample is rejected.
Capture requests unadjusted mouse input, retries ordinary lock only for NotSupportedError, and retains drag controls when lock is denied.
Lock transitions clear the drag origin. This is a mitigation for the reported intermittent vertical snaps, not a captured hardware diagnosis.
At the command console, navigation orders replace manual capital flight. Dragging looks, then returns forward.
Leaving the console preserves automatic movement. C switches outside; Return aboard restores the previous room or station during this visit.
The initial exterior action is Enter bridge. Selecting another craft or resetting the voyage resets the cached personal position.

Space renders first. The room scene renders after clearing depth, using matching camera field of view and aspect ratio.
The world camera follows named exterior bridge/hangar anchors and the same vessel orientation; open windows reveal real surrounding space.
Own hull geometry is hidden inside. The passage blends the virtual room origin between those anchors; rooms need not physically fit.
One renderer/canvas remains throughout. Room geometry is created once on first entry, retained for reuse, and disposed on scene teardown.
Distant rooms are hidden behind the passage. Rendering counters accumulate both passes; authored sign textures are explicitly disposed.
This is a bounded three-room layout, not a general deck-streaming system or total-GPU-memory measurement.

Boarding first stops any capital navigation order, then launches Peregrine outside the starboard aperture, facing outward.
The existing inspection simulation keeps Resolute parked.
Return to hangar is an immediate guided return and disembark action, not a manual approach, landing animation or docking latch.
The original capital position/orientation are restored; the player stands at the boarding station and can walk back to command.
Room state survives route changes and quality selection during the current visit. Voyage saves still store the capital's orbital state.
Reload resumes external capital flight, not personal deck position or a separate persistent shuttle excursion.
Planet visits still use the existing orbital descent action; the new hangar sortie does not add atmospheric entry.
Crew, engineering and private quarters remain unbuilt. Rooms and instruments are prototype art.
Evidence and limitations: [interior verification](../Docs/Testing/interior-verification.json).
Camera follow-up: [walking camera verification](../Docs/Testing/walk-camera-verification.json).

## Automatic battleship helm

Owner's round 29 direction replaces piloting with decisions and orders. Projectiles and the prior prototype received owner playtest acceptance.
Approach orbit/Atlas choose a destination. The helm plots the existing planet-clearance path and arrives at station keeping.
Hold position cancels movement. Keep combat range moves toward or away from Sentinel to a provisional 35 km standoff.
Withdraw moves out to 85 km, beyond the 60 km practice firing range; a ship already farther away stays there.
The 1 km range tolerance avoids repeated tiny routes. These numbers are local practice choices, not settled combat balance.
Navigation and weapons are separate: moving or withdrawing never silently changes Automatic/Hold fire or fitted ammunition.
Any rounds already in flight retain the combat rules.

Courses use the existing six-second eased route, swept planetary clearance and conservative hull envelope.
Heading changes are limited to 0.45 radians/second, with bounded frame input and shortest-angle wrap.
This is kinematic prototype navigation, not an acceleration-limited physical helm or a general tactical planner.
If a route encounters unresolved obstruction, the ship stops and reports it instead of repeatedly pushing through.
The helm runs while walking or using consoles; room/exterior changes preserve the order.
Pause, focus/visibility loss, settings/routes and graphics recovery freeze course progress. Recovery stays paused.
Returning to Play resumes retained orders. Hold position, ship changes, launch, voyage reset and terminal battle outcomes cancel them.
Practice reset holds position; ending practice clears range/withdrawal orders. Starting a new destination ends temporary combat.
Reload restores saved position/orientation with Hold position; orders are not persisted in the voyage payload.

Orders appear in the existing glass action panels, without another opaque control panel.
Manual capital hints, flight reticle, touch thrust and helm piloting controls are hidden.
Keyboard/mouse flight input cannot steer the battleship; WASD still walks aboard and shuttles retain manual flight.
Combat maneuvers use station/exterior controls; global Atlas destinations remain accessible aboard.
Evidence and limits: [automatic helm verification](../Docs/Testing/automatic-helm-verification.json).

## First practice battle

The owner approved report round 20's complete practice encounter. Resolute's starboard tactical console is reachable from the helm.
F enters/leaves the station; dragging or arrows look without steering. The station releases mouse capture and preserves active navigation orders.
Start practice is available there, at the helm once an encounter exists, and from the exterior action panel.
One Sentinel drone deploys ahead where the segment clears nearby planets. Alternate offsets handle a blocked forward spawn.
The owner clarified that weapons acquire, aim and fire themselves; consoles select operating modes rather than individual targets or shots.
Start practice defaults to Automatic. The ship acquires the valid target and fires on cooldown without keyboard or mouse combat input.
Automatic and Hold fire are available at tactical, the helm and in the exterior view. Hold fire keeps sensors active but suppresses shots.
Walking away from a station does not stop automatic weapons. Mode changes require a station or exterior control.
Changing views preserves mode, target coordinates, health, tracking, cooldown and outcome. Incoming fire continues after selecting Hold fire.

Report round 28 replaces both sides' instantaneous pulse hits with real traveling kinetic rounds.
Two foredeck mounts sit left/right at local X ±1350, Y 940, Z -4400. They track automatically and fire staggered four-round bursts.
First rounds launch after 0.6/0.76 seconds; burst spacing is 0.14 seconds, followed by a 1.65-second gap.
Outgoing speed is 8500 m/s; enemy speed is 7000 m/s. These are provisional game values, not final balance or realistic physics.
Sentinel starts after 2.8 seconds of engagement, firing two rounds 0.3 seconds apart followed by a 2.8-second gap.
Hold fire before engagement leaves practice in standby. Once launched, rounds keep traveling through hold, lost tracking or ammunition changes.

Each side has one 100-point shield and 100 hull. Standard ammunition has damage 6 / penetration 12; piercing has 8 / 60.
Sentinel armor threshold 40 blocks standard hull damage completely; compatible hits receive 25% hull reduction.
Resolute armor threshold 8 admits enemy kinetics, which deal 10 damage with penetration 25.
Shield overflow checks armor separately. Incompatible mechanisms or failed penetration never leak minimum hull damage.
Standard rounds initially drain shields. The first blocked hit identifies armor; new ineffective launches stop with a clear message.
Fit Piercing rounds at a station or exterior controls to resume. Already flying rounds retain their original ammunition.
These unlimited practice loadouts demonstrate compatibility; they do not implement inventory, upgrade ownership or ammunition logistics.
Outcome feedback distinguishes shield impacts/breaks, no penetration and confirmed hull damage.

Simulation uses 120 Hz steps, bounded incoming frame time and independent presentation. Contacts are swept, including relative ship movement.
Player shield/hull use rotated ellipsoids; the stationary target uses a sphere. These are coarse envelopes, not triangle-level collision.
Enemy fire predicts current velocity at launch but cannot steer afterward; later movement can make it miss.
Every flying round checks intervening planets and expires after 12 seconds if it misses. Launch acquisition remains limited to 60 km and clear sight.
Terminal outcomes stop both weapons and clear remaining practice rounds; defeat disables capital flight until reset/end.
Per-mount own-hull occlusion, constrained arcs, tracking-rate limits, pursuit and tactical enemy AI remain future work.

The model holds 160 reusable projectile slots and 32 impact slots. No pool saturation occurred in checked encounters.
One cached visual group reuses instanced tracer cores/halos, impact cores/rings and sparks. Muzzle flashes and recoil accompany both turrets.
Every live round is drawn on all quality levels. Quality changes secondary spark count only; collision and damage remain unchanged.
The existing renderer handles combat and interior passes. World positions subtract the ship origin before GPU transforms.
Pause, hidden tabs, focus loss, settings and other routes freeze encounter time. Context recovery remains paused.
Reset restores both sides, selects Automatic/Standard rounds and redeploys ahead without moving the ship or changing the deck station.
End practice removes the encounter. Travel, shuttle launch, craft changes and voyage reset also end it.
Reload restores the voyage without an encounter. Practice damage is visit-local and never written into the orbital save.
This is one bounded training fight, not persistent ship damage, general enemy combat or physical destruction.
Evidence: [combat verification](../Docs/Testing/combat-verification.json).
Earlier automatic-weapons proof: [automation verification](../Docs/Testing/automatic-weapons-verification.json).
Projectile milestone proof: [projectile combat verification](../Docs/Testing/projectile-combat-verification.json).
Later combined navigation/combat proof: [automatic helm verification](../Docs/Testing/automatic-helm-verification.json).

## Retained application

Source inspection, 2026-11-14. This is an existing game/app, not a new product scaffold.
The original package declares Angular 18, Phaser 3, Rapier 2D, Spine/Phaser and Electron 32.
Exact resolved dependencies belong to `package-lock.json`; do not upgrade as an incidental setup action.

- `src/app/`: Angular UI, routes and ship views. SVG files can be Angular source templates.
- `src/game/`: Phaser scenes and gameplay. Asset preload uses `src/assets/` through the Angular build.
- `electron/`: desktop entry point, compiled after the Angular build by the npm build commands.
- `src/assets/`, `AllAssets/`, `Tiled/`: ignored runtime media, source art and map-authoring data.
- `public/`: static build inputs. The pre-existing favicon is a narrow hash-pinned Git exception.
- `configs/`: legacy configuration helpers; its older README references a separate AquilaCode application.
  Do not run those helpers until their actual target paths and inputs are reviewed for this repo.

Deployment uses the separate website bucket and CloudFront distribution for `aquilacode.io`.
Private backup setup does not deploy or alter game behavior.
