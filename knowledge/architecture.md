# Application architecture

## Shared shop parts

The Windows simulator stores vacancies for the winning carrier only. The parts mask follows the duel series even if the winner changes. Each side owns its bit. The third simulator save format adds a sorted list of vacant turret slot numbers and a separate order target. Previous simulator wins contain only fighter data. Read those without inventing slot losses. Campaign journals use a separate format and directory.

Save slot numbers instead of transient inventory indices. Capturing the win includes empty slots and full game losses. Partial wear stays local to the encounter. A pending order has exactly one target. Spending happens with the order. The final save clears only its selected vacancy. A failed save cannot grant a replacement. Reopen and live delivery derive the next roster from the same carrier defaults and remaining vacancies. [Trial evidence](../Docs/Testing/native-shared-parts.json) · [Gameplay](../native/Aquila/README.md#one-set-of-parts-for-two-jobs).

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

On either survey carrier, the character follows an assigned route on foot. The normal deck exit and the ramp have separate approaches to the rear airlock. Advance steering and arrival detection before handling the selected camera. This lets the character walk behind a free camera or a fixed deck view. Movement uses the ordinary character capsule, floor and collisions at a 2.7 m/s pace. At the station the character stops. Manual walking is an explicit override. Save the walked turns during a detour so resuming cannot shortcut a bulkhead. [Two carrier assignments](../Docs/Testing/native-automatic-crew-walk.json).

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
