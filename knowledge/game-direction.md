# Game and website direction

## Standing orders

**Jake’s direction, December 24, 2026.** You play the AI core. A central part of growing an empire is deciding how your forces act when you are somewhere else. Give the player places in the world to inspect, change and understand the behavior of armies, individual units, ships and weapons. A decision worth making repeatedly should be a candidate for a standing order. Units handle movement, aim and execution themselves. Keep sensible defaults so a larger fleet does not demand more micromanagement.

### Extraction commitments

**Dropship names, round 163.** Reserve gold for the resource. Call the two-stripe dropship **Kestrel**. Introduce it as “the dropship Kestrel” before using the name alone. Blue is unchanged. The [local exercises](../Docs/Plans/PVE_EXTRACTION.md#before-launch) and new Windows controls use Kestrel. Earlier recordings call it Gold.

**Prototype workflow, round 166.** Jake likes trying an interaction in a quick local playable browser demo, iterating together and then building the accepted version in Unreal. Use this for uncertain interactions when useful. The [Kestrel contract](../Docs/Plans/PVE_EXTRACTION.md#kestrel-in-unreal) carries the deck decisions into a real campaign delivery. Keep trial tuning and save behavior explicit. Browser approval proves the concept only.

**Jake’s rule, December 24, after round 161.** The skill is preparing an army for a specific mission. Choose the star system and planet. Equip the expedition using only what it can take along. Set behavior and departure conditions before giving the launch order. Allow free changes until that deliberate action. Show the effective plan and the stakes first.

At launch, freeze the destination, equipment and orders for that expedition. Units can adapt under those orders. The AI core can observe from other views. No mid-mission retasking, resupply from home, manual recall, extra-trip commands or changes through live dials. Changing a fleet default later cannot affect a deployed unit. Keep committed orders through save and resume. Open planning again after recovery or loss.

Apply this to extraction across space and ground, including logging, mining and both crews. Keep rehearsal and developer tuning separate. [Local example and Windows differences](../Docs/Plans/PVE_EXTRACTION.md#before-launch). This rule supersedes earlier proposals for live intervention during extraction.

**Return orders, round 168.** In [the mining exercise](../Docs/Plans/PVE_EXTRACTION.md#the-last-cut), the core sets a last load before launch. Compare when the ship clears danger with when the attack reaches it. A full hold and a closed ramp still leave cargo exposed. Both mines use a shortened browser clock. Windows mining keeps its existing pickup orders pending review.

**First visit, round 169.** Jake asked what the prototype expected him to do. The short and tall stacks stand for orders to leave after two or three trips. Whether the bench explains that on its own remains open. No approval yet to move this interaction into Unreal.

### Giving orders through play

Jake’s clarification after round 159. Aim for the strategic depth of managing an empire in a Civilization or real-time strategy game. Make the act of configuring behavior part of play. A player should be able to enter a place, do something there, see what changed and later recognize that decision in the field. Avoid long menus, walls of checkboxes and chores repeated for every launch. Jake’s box dropping into a hole illustrates a physical choice. The box, hole and any dexterity challenge are optional examples.

**Example to try.** Move two floating guard models alongside a harvester. Move the harvester and both follow. Leave one at the ramp and move the harvester again. One guard holds the ramp while the other follows. The placement tells the squad what to protect. The player can see the cost of splitting the escort. On the real landing, let them sit back and recognize the same behavior without repeating the order at each tree.

At design and review, check the whole interaction. What does the player do in the room? How does the world confirm the choice? What will the player see later if the order works? Make choices easy to inspect, undo and reuse before launch. Offer an accessible alternative to dragging or chasing objects. Keep clear warnings and exact values available while watching.

**First playable experiment, round 161.** [One guard and two jobs](../Docs/Plans/FEATURE_DIALS.md#one-guard-and-two-jobs) uses one drone. Place it with the logger or Gold. It acknowledges the order and acts on its own during the same attack. Try both placements before deciding whether this interaction belongs elsewhere. Local report only. No campaign order or save change.

### Proposed first visit

Start with the [existing walker orders on the fitting deck](../native/Aquila/README.md#salt-reach-on-windows). Before launch, choose the walker itself. Put a miniature dropship under its protection. Let the walker turn its gun and play out a short attack in open space above the deck. Switch the order and repeat the same attack. Show what gets through when the gun turns away from the road. Keep the player free to inspect the formation from another angle.

At [Salt Reach](../Docs/Plans/FEATURE_DIALS.md#guard-targeting-at-salt-reach), favoring drones saved Gold three hits. All six guards still fell. **Protect the dropship** and **preserve the squad** are different intentions. A second order could tell surviving guards to fall back toward Gold in pairs when Blue lifts. Rehearse what happens if Gold has already left. Guard retreat and this rehearsal are proposals.

### Apply across the game

| Place to try | Player decision | What to watch |
| --- | --- | --- |
| Landing deck | Which threats should the squad engage first? When should it fall back? | The walker tracks the flanker. Guards move in pairs while their partners cover them. |
| Hangar | Should fighters escort returning transports or pursue attackers? | Fighters take positions beside a returning ship or break formation in pursuit. |
| Fleet anchorage | How far may escorts stray from the flagship? | The formation spreads, then turns back at the chosen distance. |
| Weapons bay | Which targets justify spending scarce rounds? | A fitted turret tracks a light contact, holds fire, then fires on armor. |

**Proposed controls.** Start with one order for the group. Allow exceptions for a squad, ship or weapon. Show the effective order, who inherits it, when it starts and how to restore the group default. Distinguish a standing order from an override for one expedition. Pair clear intent with exact thresholds where they matter. A player can set an engagement range. Practice-only changes to enemy waves or gun strength stay separate. The current [four-second pickup prompt and independent crew recalls](interface-direction.md#blue-and-gold-pickup) describe the existing Windows build. For committed missions, choose each crew’s return rule at the fitting deck.

**Design and review.** [Can the game world itself communicate what the player needs to know?](interface-direction.md#diegetic-design-check) Use the equipment, crew and rehearsal to show cause and effect. Keep readable names, values and timely warnings when the view falls short. Can the player predict the next action before launch and recognize it later while muted or watching another ship? No flat menu on a wall. Preserve the clear bridge and on-demand command panel.

**Status.** The direction is agreed. Locations, inheritance, triggers and controls above are design proposals. Existing walker roles apply to one expedition. Guard priority remains in Forest Practice. No new room or campaign rule shipped in round 159. The physical AI core room remains deferred.

References for this pass include [PlayCraft’s physical controls](https://playcraft.space/gallery/patterns/diegetic-controls/), [Hypercho’s diegetic UI](https://hypercho.com/dictionary/games/diegetic-ui) and [Utility AI](https://hypercho.com/dictionary/games/utility-ai). Use target weighting for preferences. A firm restriction such as holding fire needs an explicit check.

## Campaign direction

**Empire growth, December 22, 2026.** Jake’s main goal is [growing an empire](../Docs/Plans/PVE_EXTRACTION.md#growing-an-empire). Expand into more star systems and galaxies. Build stations and a separate armada in each galaxy. Faster fleet growth and upgrades open harder operations. Leave the endgame undecided. The first [two-ship operation](../Docs/Plans/PVE_EXTRACTION.md#two-dropships-at-one-forest) uses one forest, a shared defense and independent pickup orders.

**Guard cover, December 22, 2026.** Compare the same walker orders and pickup choice at different mines. The first use for opened wood is [timber barricades](../Docs/Plans/PVE_EXTRACTION.md#timber-barricades). The guards can shoot over them. Keep the dropship vulnerable while the drill works and during the climb.

**Mine defense, December 22, 2026.** Jake approved extending the logging defense and extraction choices to [mountain mining](../Docs/Plans/PVE_EXTRACTION.md#iron-from-the-mountain). Keep the guard fight visible while the miner works. Allow an early pickup or the risk of another trip. A lost dropship costs the iron aboard. The flagship can still escape with cargo already in orbit.

**Campaign logging, December 22, 2026.** Jake approved the Treasure Room reveal and bringing larger forestry crews and waves into the campaign. The chart shows forest size. Roll one species for the recovered haul and preserve it through reload until opening. The first version uses the current hull to set crew size. Mining still uses a single worker. Fleet purchases remain future work.

**Timber reveal, December 22, 2026.** The player sees the logs accumulate during a harvest. Keep the kind of wood hidden until the player opens the recovered cargo aboard the main ship in the [Treasure Room](../Docs/Plans/TREASURE_ROOM.md#opening-a-timber-haul). This replaces the advance identification in the forest survey.

**Defense during extraction, December 22, 2026.** Jake likes seeing the army fight behind the harvesters. [Larger dropships](../Docs/Plans/PVE_EXTRACTION.md#defending-a-larger-harvest) should launch workers in parallel. Make the local enemy stronghold scale with system danger. Escalating waves threaten forest and mine operations. Staying for more can cost the dropship and everything aboard.

**Forest progression, December 21, 2026.** The [smallest forest](../Docs/Plans/PVE_EXTRACTION.md#forest-size-and-wood-rarity) belongs to a Danger 1 system. Raise forest area and wood rarity with system danger.

**Visible cargo and work sites, December 21, 2026.** Let the player see what the ship carries. A few stored items can represent a larger quantity. [Logging at Salt Reach](../Docs/Plans/PVE_EXTRACTION.md#loading-timber-at-a-forest-landing) shows the smallest operation, one dropship and one forester making repeat trips. Larger operations will add robots and ships. Keep the shoreline visible and the settlement in the distance on the logging approach.

The player primarily observes and rides along. Crew members go to their destinations automatically. Keep manual character controls available as an optional override. On the two carriers, the first on-foot assignment runs through the crew airlock to the branch junction or lift lobby. The player controls the camera throughout. Jake accepted this behavior in play. [Playable assignment](../Docs/Testing/native-automatic-crew-walk.json) · [Playtest feedback](../Docs/Testing/native-automatic-crew-walk-feedback.json).

Discussion began 2026-11-15 UTC (2026-11-14 local). The owner subsequently approved the shared world and glass interface build.

The carrier review can rebuild its closed Glacier choices from the decision log. The bow trial records the earlier edge positions. The whole-ship review records the doorway offset. Together they preserve the comparison when the private submission files are absent. [Stern choice](../reports/game-direction/DECISIONS.md#round-250-adopted-glaciers-larger-outlet-faces) · [Bow measurements](../Docs/Testing/research-battleship-glacier-bow-fitting.json) · [Doorway measurement](../Docs/Testing/research-battleship-glacier-whole-review.json).

In the initial game, players watch or ride along. Spacecraft depart, return through the side doors, land and park automatically. Keep manual controls hidden and testable. Exposing them later remains optional. Jake accepted Delta’s hangar size and Glacier’s layout. [Flight direction](../reports/game-direction/DECISIONS.md#round-278-accepted-deltas-hangar-size-and-set-the-passenger-flight-direction) · [Hangar approval](../reports/game-direction/DECISIONS.md#round-279-accepted-the-carrier-hangars).

Jake set a minimum of about 20% for each internal carrier hangar. Use gross floor area at hangar height. Also report the share of the whole underside so the denominator stays clear. Delta’s longer forward bay clears its stern engines. Glacier’s set-back wall follows the recessed port service bay. [Carrier direction](../reports/game-direction/DECISIONS.md#round-277-set-a-minimum-internal-hangar-area) · [Current plans and measurements](../Docs/Testing/native-carrier-hangars.json).

Peregrine now flies the first automatic mission in the isolated Windows carrier build. The player starts at a window seat. At berth 01, a marked spot offers a safe view from the hangar deck. The shuttle measures a buoy, turns home and parks, including when the player stays behind. The crew has 12 seconds to board between trips. Only Peregrine flies this route. [Packaged passenger and observer checks](../Docs/Testing/native-passenger-survey.json).

Jake wants observers to keep turning left or right without losing their bearings. All seven views on both ships use a level horizon, continuous horizontal turning and bounded vertical tilt. This includes the starting seat, walking the decks and orbiting the shuttle or carrier. C restores familiar framing. Camera movement leaves the flight schedule and boarding state independent. [Owner’s clarification](../reports/game-direction/DECISIONS.md#round-284-keeps-horizontal-turns-continuous-and-the-horizon-level) · [Packaged checks](../Docs/Testing/native-carrier-upright-camera.json).

Jake wants two ways to watch a flight. The attached camera orbits Peregrine or the carrier out to 3 km. The passenger's V view starts 100 m from Peregrine. G releases the camera at its current world position. WASD flies the eye independently while the passenger and automatic sortie continue. Click a visible ship to follow it, use Home for Peregrine, Tab for the carrier, or G to restore the previous view. The earlier 1.2 km limit remains in the comparison record. [Spectator camera controls and checks](../Docs/Testing/native-carrier-spectator-camera.json) · [Earlier zoom comparison](../Docs/Testing/native-shuttle-camera-zoom.json).

### Onboard machine shop

December 12, 2026. Jake likes the idea that carriers expend fighters and use parts to build replacements. He proposed a room aboard each ship that could deliver new fighters to the hangar and serve other needs. Turrets were his example of another job for the same shop. A survivor would still return for normal service. A lost fighter would leave an empty berth until a new craft arrives.

[Jake approved the fighter prototype](../reports/aquila-unreal/inbox/20261213T023326Z.json). In the Windows simulator, Delta Tree and Glacier Tongue each start with one set of parts across three duels. After recovery, keep those parts or spend them once to fill the first vacancy. The surviving fighter keeps its berth. The order persists through a restart. Assembly and transfer run automatically while you watch from the shop, crew gallery or hangar. The new fighter joins the wing only at delivery, before ordinary service.

The [first shop test](../Docs/Testing/native-machine-shop.json) used a full-size section with two berths, a 44 m door and a cart that travels 64 m. The 26 seconds and one set of parts are trial settings. Pricing, priorities, other jobs and match stock remain open.

Jake approved the [connected crew route](../Docs/Testing/native-shop-route.json) in chat after round 14. From Delta Tree’s first junction or Glacier Tongue’s lift lobby, pass through the existing airlock, walk past Peregrine and climb to the gallery. Order a fighter, accompany the delivery and walk back in the same scene. The direct gallery view stays available. One stored craft moved in each simulator layout to leave the shuttle lane clear. The separate survey still uses its original parking layout. [Player controls](../native/Aquila/README.md#crew-route-to-the-machine-shop).

Jake approved [testing both shop jobs](../Docs/Testing/native-shared-parts.json) in chat after round 16. One parts set buys either the first missing fighter or the first empty turret slot. Keep the set and accept both losses, or choose which vacancy to fill. The numbered case travels to deck dispatch. One set and 26 seconds per job are trial values. Freight lift, campaign inventory and final prices remain open.

### Fighter and interior art review

December 12, 2026. Jake liked the completed walks but finds the fighters, hangars and machine shops too plain. Schedule a design discussion before another art pass. Iterate on both fighter designs. Compare silhouettes, surface detail and scale up close and in motion. Check whether each fighter’s visible fittings and on-screen firing effects line up. Review the hangar and shop together from the crew route. The AI core room is a possible fourth area. Keep the two carriers visually distinct. No design, new assets or generation budget approved.

### Ship art from concept paintings

Jake’s playtest established how both research battleships receive small craft. Peregrine flies through the side doors into a wide lower hangar. Landing, storage and disembarkation happen inside the hull. The rear crew airlock connects to Delta’s branch junction or Glacier’s lift lobby. [Hangar direction](../reports/game-direction/DECISIONS.md#round-275-moved-small-craft-operations-inside-both-ships).

The Windows hangar test flew the 64 m shuttle through an 84 m opening, landed it 137 m inside each hull, and flew it back out. The gates blocked a closed-door crossing and held open while the shuttle occupied the threshold. A separate check of the rendered approach and deck caught lighting and visibility problems that the flight test missed. [Packaged flights and game views](../Docs/Testing/native-lower-hangar.json).

Including the entrance lane, each ship has 33,456 m² of hangar floor. In the earlier three-berth layout, the hangar occupied about 10% of Delta Tree and 13% of Glacier Tongue. Its share of the entire projected underside was 7.4% on Delta and 9.1% on Glacier. [Same-scale comparison and measurements](../Docs/Testing/native-lower-hangar-area.json).

The chat launcher link displayed its script when Jake clicked it. For this hands-on walk he requested a direct Windows launch. The separate interactive build opened on Delta with both real saves intact. [Startup verification](../Docs/Testing/native-reviewed-boarding-playtest.json).

Each original Windows boarding hull carries one ship-specific anchor, thirty numbered mount points and three fitting points. Delta 270 and Glacier 269 omit those names. Their separate boarding package binds a docking socket to each reviewed port opening and uses the original crew routes. The normal walker reached Delta’s first junction and Glacier’s lift lobby, then returned to Peregrine. The shuttle envelope cleared both docks. Full combat attachment placement remains open. [Point inventory](../Docs/Testing/research-battleship-playable-fit-review.json) · [Windows boarding proof](../Docs/Testing/native-reviewed-boarding.json).

The working pair is Delta 270 and Glacier 269. Jake approved Delta’s clean exterior textures in chat after reviewing the new finish. He wants both ships to look newer and cleaner. Delta keeps warm ivory branches, bronze trim, slate wells and amber passenger glazing. Its twelve antenna covers have fitted service rings. The new drive collars keep their machined hatches. Delta 267 supplies the comparison at the same angle. [Delta finish and checks](../Docs/Testing/research-battleship-delta-clean-finish.json).

Jake liked Glacier’s smooth upper plating. The command deck has a satin finish. The projection on its upper shoulders follows the blue and silver boundaries of the overhead drawing. A folded lining and its window lights sit beneath the port armor. The three domes, both arch sockets, seven outlet contacts and doorway sightlines passed their earlier checks. [Glacier’s upper deck and verification](../Docs/Testing/research-battleship-glacier-smooth-deck.json).

Delta’s nine bronze strips on each side came from an early interpretation of thin overhead lines. They crossed the silver frame and ended above the floor. The revision exposes the original slate deck and bronze seams underneath. Both formats retained all 213 other meshes, including twelve silver branches. Jake approved this courtyard repair. [Delta courtyard views, files and checks](../Docs/Testing/research-battleship-delta-courtyard-cleanup.json).

Round 266 established the lower hull and armor finishes. Delta’s 28 belly plates clear the lower passenger windows. Separate seats support the aerials and cabin assemblies. Glacier’s closed starboard armor follows its own drawing. Its roughness and shallow relief separate the curved silver and blue plates. A continuous frame supports all 23 arch sections. Both models passed 38 sampled exterior directions. Four apparent breaks in Delta’s mast vanished at higher resolution. Small internal or recessed layers elsewhere remain separate. [Earlier Delta, current Glacier and exterior checks](../Docs/Testing/research-battleship-hull-surface-review.json).

Round 265 restored the instrument decks. Delta’s bridge has two occupied levels with divided glazing, radial roof plates and cast instrument seats. The two main bands show at all four independent port columns, with a mean positional error of 1.571 native pixels. The central drum meets the dish yoke and both adjacent survey pedestals. Testing 1,512 poses around the original axle and base found no port-facing choice within 0.3 pixels of the retained errors in all three views. Glacier’s three forward survey domes carry triangular ceramic panels and lit bases above the existing mounting joints. The main cap’s mean overhead radius error falls from 8.844 to 2.156 pixels. Its port outline improves from 19.000 to 14.333 pixels including one missed column. The painted outline measures 2.000 pixels, previously 2.111. Seventeen service bays per side and 140 framed window faces follow the gallery. Both stern banks retain their earlier fit. [Models, comparisons and saved checks](../Docs/Testing/research-battleship-dorsal-instruments.json).

Round 264 established the two stern outlet banks. On Delta, the original middle outlets set the spacing of the two banks. The four other outlet centers miss their drawn positions by 1.335 pixels on average, previously 13.327. Jackets and recessed slotted lights now match the six castings. The complete stern is still 61.6% of its drawn width at matched vertical spacing, while the overhead view reaches 96.0%. Glacier’s six outer outlets fan around the fixed center and seat in a curved bulkhead. The three starboard lamps, held out of fitting, miss by 2.010 pixels on average, previously 25.494. All seven original face shapes and mounting joints survive. The same three lights confirmed the new vane brightness. Parts of the older forward belly remain visible beside the rear steps. Fifteen camera settings per ship barely changed the outlet-center errors. [Working models, original drawings and independent checks](../Docs/Testing/research-battleship-stern-outlets.json).

Round 263 established the lower hulls. All twelve Delta bearings intersect their station roofs and the deck. Three occupied levels step down the flanks. Material color and window light come from an interior strip of Delta’s own port drawing. Five measured lower stern rows widen without moving the ten bow contacts, 44 spar tips or four dorsal casings. At matched outlet spacing the maximum beam still reaches 61.6% of the drawn stern, against 96.0% overhead. A separate 8.8° port close-up shows both rows of roofs. Glacier’s sixteen rear cassettes and stepped keel preserve all seven outlets. Compressing the new assembly toward the stern protects 58 of 59 painted doorway sightlines. The three center marks average 4.0 pixels of error, down from 39.7. The forward belly still sets several outer edges. On the underside, new physical plates occupy 65 of 72 sampled sightlines. [Lower hulls, matched drawings and measurements](../Docs/Testing/research-battleship-lower-hulls.json).

Round 262 established the preceding rotating pair. Each viewer opens the revised part against its drawing and links to the earlier ship at the same angle. Delta’s twelve circular roofs carry twin outward spars, with bow-facing pairs on ten stations. The complete set adds 44 visible tips, all seated in existing rims. Delta keeps 96.0% of its plan width under the four-pixel silhouette check. Its stern spans 61.6% of the drawing at matched engine spacing. Glacier’s middle crossing tapers and shifts locally by the blade. Both sockets and all seven outlet mounts survive. Rear clearance doubles from 20 to 40 of 84 sightlines, with 58 of 59 painted doorway marks clear. The independent rear field improves from 24 to 55 of 198. The longer overhead blade remains an alternate. [Measured fit, files and viewer checks](../Docs/Testing/research-battleship-stern-detail.json).

Round 261 established the earlier paired exterior reference. Delta’s six rear outlets follow the stern drawing while four independent casings remain on top. The casting at each outlet intersects both incoming housings and its own circular barrel. Its fore fittings retain all ten deck contacts. Glacier’s two observation galleries meet the existing hull and plates. All three survey collars meet their domes. Both formats preserve 58 of 59 painted sky marks beneath the door and all 105 stern marks below the outlets. Eight of ten independent painting marks fall on the revised shoulder or galleries. The other two miss by 6.08 and 4.12 pixels at 700 pixels wide. Delta spans 96.0% of its overhead width and 59.7% of the stern width at matched tier height. Raising the six terminals cut the port edge error from 26.21 to 1.40 pixels across eight columns. Glacier’s selected crossing still opens 20 of 84 marks between the rear bridges. [Paired studies, original artwork and checked views](../Docs/Testing/research-battleship-paired-hulls.json).

Delta 260 keeps the port fitting centered within 0.05 pixels of its overhead mark. Moving its upper housing 12 m forward reduced its painted roof-spacing error from 18.99 to 14.01 pixels. The side-view error grew from 1.32 to 14.18 pixels. The error relative to the painted cabin hatch also grew. The first port roof now carries twelve framed, non-emissive brass inserts at individually traced overhead marks. Both model formats preserve all ten deck contacts, all 49 lower vertices on each foot and all 142 original meshes. The far roof’s center is hidden head-on, but 627 of its 1,955 projected disk pixels remain visible. At the last marked walkway column, the near roof and its post hide 41 of 51 positions. Looking past those parts reveals 15 floor pixels. The physical identity of painted disk A stays open. [Comparisons, both models and verified measurements](../Docs/Testing/research-battleship-delta-port-roof.json).

Glacier’s stern drawing fits a viewpoint roughly 3.5° above level. The model’s width and center outlet stayed fixed across 29 angles. All seven hubs remain visible. The mean lower-edge error at six independent columns falls from 134 to 15.17 pixels. All 105 drawn sky marks below the outlets clear the hull. The center keel tip still sits 59 pixels high. At this angle the selected raised crossing shows sky at 20 of 84 marks between the stern bridges. The straight crossing shows 57. In the original painting, the same spans show sky at 58 and 13 of 59 marks beneath the doorway, respectively. Of 570 previously valid crossing shapes, none preserved 58 painted marks and opened more of the rear gap. Keep Glacier 256 as selected. [Matched stern and painting views, both saved formats and angle checks](../Docs/Testing/research-battleship-glacier-stern-view.json).

Glacier’s port blade blocks 69 marked sky pixels in the side drawing. Aligning the doorway by shifting the model 45 pixels left and 45 down still leaves all 69 covered. Lowering only the blade ahead of its first mount opens all 69, but the new hook covers 60 of 75 clear marks beneath the painted blade. Moving the same section inward along the painting sightline opens 62 port marks and preserves all 75 painting marks. At the last overhead check, the inset edge sits 89 pixels inside the drawing. The working edge sits 15 pixels inside. Both tests preserved the blade tip, both crossing mounts and the raised middle crossing. Glacier 256 remains the selected ship. [Matched views, saved alternatives and measurements](../Docs/Testing/research-battleship-glacier-port-blade.json).

Jake approved Glacier 256’s raised middle crossing in chat for round 257. Start future Glacier art from the reviewed scene and exchange model. Both files matched their recorded hashes at adoption. [Working Blender scene](../Assets/ShipConcepts/glacier-middle-crossing-r256/glacier-tongue/glacier-middle-crossing.blend) · [Working exchange model](../Assets/ShipConcepts/glacier-middle-crossing-r256/glacier-tongue/glacier-middle-crossing.glb) · [Rotate the working Glacier](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=middle-crossing) · [Adoption decision](../reports/game-direction/DECISIONS.md#round-257-adopted-glaciers-raised-middle-crossing).

The raised crossing shows sky at 58 of 59 marked spots beneath the painted doorway, up from 13. On 170 marks held back around the doorway, clear sky increased from 81 to 136. The port blade still covers all 69 gap marks. From stern, more sky shows below the lower bridge, and the crossing drops 50.13° near the blade. Both saved formats preserve the straight sections inside the original hull and blade mounts. The span clears the doorway frame by 0.608 m. [Three-view comparison](../Assets/ShipConcepts/glacier-middle-crossing-r256/glacier-tongue/crossing-three-views.webp) · [Models and measurements](../Docs/Testing/research-battleship-glacier-middle-crossing.json).

Glacier’s doorway center matches the painting in both rounds 216 and 252. The middle crossing below it hides 46 of 59 marked sky pixels. Clear sky lies behind 45 of those 46. From port, the outer blade covers all 69 marks in the drawn gap. From the stern, the blade and aft crossing cover 30 marks each out of 84. Both model formats agree. This discrepancy predates the arch, stern and bow changes. [Matched whole ships](../Assets/ShipConcepts/glacier-whole-review-r255/glacier-tongue/three-whole-ship-views.webp) · [Marked gap and doorway](../Assets/ShipConcepts/glacier-whole-review-r255/glacier-tongue/doorway-and-crossings.webp) · [Measurements and scope](../Docs/Testing/research-battleship-glacier-whole-review.json).

Jake chose the hanging bow fitting in round 253. Glacier 252 supplied the hull for the raised crossing. It carries the collar across the bow, 15% larger stern outlets, the 27° survey arch and Glacier 216’s original port blade. [Jake’s bow reply](../reports/game-direction/inbox/20261129T041449Z.json) · [Earlier Blender scene](../Assets/ShipConcepts/glacier-bow-fitting-r252/glacier-tongue/glacier-bow-saddle.blend) · [Earlier exchange model](../Assets/ShipConcepts/glacier-bow-fitting-r252/glacier-tongue/glacier-bow-saddle.glb) · [Rotate Glacier with the straight crossing](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=bow-fitting).

Round 252 tested the fitting on a copy of Glacier 249. Its foot moved from 38 pixels high to 8 high in the painting. From port, it moved from 14 high to 7 low. From starboard, it moved from 15 high to 6 low. The first shoulder was hidden from starboard. The selected collar spans the hull at its measured width and uses the port drawing on both plates. Its transverse shape is an interpretation. Both saved formats show hull contact at four stations and preserve all seven stern mounts and hubs. [Matched views and measurements](../Docs/Testing/research-battleship-glacier-bow-fitting.json).

Jake chose the 15% larger stern outlet faces in round 250. The round 249 Blender scene supplied the baseline for the bow fitting. Its seven mounts, 27° arch and original port blade carry forward from Glacier 246. [Earlier report reply](../reports/game-direction/inbox/20261129T032708Z.json) · [Round 249 Blender scene](../Assets/ShipConcepts/glacier-stern-size-r249/glacier-tongue/glacier-stern-115.blend) · [Round 249 exchange model](../Assets/ShipConcepts/glacier-stern-size-r249/glacier-tongue/glacier-stern-115.glb) · [Rotate the earlier stern](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=stern-115&view=stern).

Round 249 tested the larger faces on a copy of Glacier 246. The closest visible rim gap fell from 14.64 m to 6.87 m between the center and lower-left outlets. The same pair clears by 8.12 m in 3D. The tightest full-housing gap stayed at 4.87 m farther inboard on the upper and middle right housings. All seven mounts retain their 168 original vertices and intersect the hull. Both saved model pairs agreed on all 21 pair clearances to the recorded millimetre. The actual center face grew from 17.1% to 19.7% of the ship’s width against about 24% drawn. [Reopened triangle measurements and paired views](../Docs/Testing/research-battleship-glacier-stern-size.json).

Round 248’s circular guides predicted 3.79 m between the nearest faces. The middle row’s outer centers span 43.4% of the model’s 420.268 m beam against 45.5% of the 808-pixel stern drawing. That comparison motivated testing larger faces on the approved mounts. [Outlet guides](../Docs/Testing/research-battleship-glacier-stern-collars.json) · [Stern drawing bounds](../Assets/ShipConcepts/turnaround-sheets-r190/glacier-tongue/panels.json).

Jake selected Glacier 246 in round 247. Its seven stern collars supplied the baseline for the size trial. The rear drawing set the collar sizes. The artist scaled the central Tripo depth profile to the six flanking outlets. Each mount retains its 168 inboard vertices. The middle row spans 2.55 center diameters between its outer centers, against 1.90 drawn. The Blender scene and exchange model returned the same measurements. [Round 246 Blender scene](../Assets/ShipConcepts/glacier-stern-r246/glacier-tongue/glacier-stern.blend) · [Round 247 decision](../reports/game-direction/DECISIONS.md#round-247-approved-glaciers-stern-collars) · [Drawing and measurements](../Docs/Testing/research-battleship-glacier-stern-collars.json) · [Rotate the earlier stern](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=stern-collars&view=stern).

Glacier 244 supplied the arch and blade for the stern pass. The middle sample measured 73 clear pixels from port, 31 from the stern and 19 from the painting angle. Turning 37.4° in the Tripo direction closed the sampled painting row. The separate longer blade meets the plan’s 63.8% length and 29.3% crossing spacing. Its tip lands 260 pixels forward and 71 lower in the original painting. [Arch-only Blender scene](../Assets/ShipConcepts/glacier-arch-r244/glacier-tongue/glacier-arch-only.blend) · [Round 245 decision](../reports/game-direction/DECISIONS.md#round-245-selected-glaciers-working-model) · [Two reopened study pairs and drawings](../Docs/Testing/research-battleship-glacier-diagonal-arch.json).

Glacier’s manual Tripo export is a reference for the diagonal survey arch, seven nested stern collars, stepped port doorway and lower bow fittings. Its arch stays open in the port and rear views. Editable Glacier 216 already has seven drive housings. Preserve its overall beam. The drawing sets the blade length and crossing positions. The Tripo blade covers 45.0% of length against 63.8% drawn, and its crossings are 7.1% apart against 29.3% drawn. [Round 242 scan](../Docs/Testing/research-battleship-manual-tripo-glacier.json).

Delta study 240 refits the two upper bow housings on study 235. The port top moves 5.14 m outward and the starboard top moves 2.86 m. Their feet stay on deck, and each center falls within 0.06 pixels of its traced plan mark. Bow spacing rises from 32.96% to 34.55% against 45.56% drawn. Port fitting error relative to the nearby painted roof grows from 15.4 to 19.0 pixels. The first port rim has a wider lower ring and 18 amber insets. The outer walkway exposes 43 of 218 painted tile pixels, previously 38. The saved native and exchange models agree on these measurements. Keep the drawn disk identities open. The cabin ribs, port doorway and six outer outlet rims were checked. The editable stern has twelve outlets against six in Tripo and the stern drawing. [Study and measurements](../Docs/Testing/research-battleship-delta-tripo-foredeck.json) · [Rotate the local study](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=tripo-foredeck).

Round 201 saved the method for future assets. The reference image supplies the feature inventory, including gaps and uncertain areas. The complete model reveals what occupies each marked point. A separate equipment case exercises the method. [Reusable Asset Pipeline guide](<D:/OtherProjects/asset-pipeline/knowledge/reference-shape-review.md>) · [Local checks](../Docs/Testing/research-battleship-reference-workflow.json).

Round 200. The earlier width and height checks missed covered upper fittings. Glacier’s main dome now clears the roof in the painting and the side drawing. Delta’s gallery uses a perspective lens fitted to six hull landmarks. The dish stays over the command deck in the overhead drawing. Both revisions use the same camera for each comparison. Smaller fittings remain open. Both rotating exteriors are local studies. [Models, checks and remaining errors](../Docs/Testing/research-battleship-upper-works.json) · [Reusable process](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#occluded-parts-and-camera-perspective>).

Round 199 checked the existing round 198 exteriors. At equal length, Glacier’s width is 32.8% against 33.3% in the top drawing. Delta’s is 39.3% against 40.5%. The main forms and selected openings have been checked. Smaller fittings and surfaces hidden in the paintings remain approximate. [Gray comparisons and measured shapes](../Docs/Testing/research-battleship-shape-coverage.json).

Round 198. Glacier’s lower port armor curves over the docking hall. Eight silver plates and a row of approach lights follow the overhang. Folding the free edge inward improves its side profile and preserves its outline in the original painting. Delta has twelve detailed drive housings in three rows of four. The overhead sheet supports four columns and its stern drawing supports two. The selected studies prioritize the paintings where the views disagree. Windows uses round 172. [Models, appearance and cross-view measurements](../Docs/Testing/research-battleship-bay-armor-and-drives.json) · [Repeatable Blender steps](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#armor-overhangs-and-repeated-outlets>).

Round 197. Glacier’s lit port docking hall has 99–100 m of clear depth along nine probes, measured inward from its lip. The glazed passage meets the collar and aft crossing. Delta’s three midship window rows averaged 0.85 pixels from the painting across 21 samples. The two 1,280 m exteriors are available in the local viewer. The Windows build uses round 172. [Models, comparisons and side-view discrepancies](../Docs/Testing/research-battleship-docking-and-windows.json) · [Reusable asset workflow](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#recessed-entrances-and-rows-of-windows>).

Round 196. Glacier’s lower and upper port landings share a recessed service wall. The two decks reach the ship at different heights. Delta’s bow observatory has a longer cabin, a fitted sill and three aerials. Its rear sill extends about 21 m past the overhead reference to better match the original painting. The comparison uses the same gallery angle for both revisions. [Model evidence](../Docs/Testing/research-battleship-landings-and-cabin.json) · [Repeatable Blender example](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#fit-a-landing-and-cabin-across-conflicting-views>).

Round 195. Glacier’s forward shell now has staggered silver armor, dark window bands and indigo plating below. Both crossings still reach the blade. Delta’s observatory has a transparent ribbed front, lit consoles and a plated rear cabin with an oval hatch. Its roof looks short in the original painting despite landing on all six overhead roof marks. Both comparison models span 1,280 m. The next exterior studies cover that footprint and Glacier’s forward bay landing. [Bow studies and checks](../Docs/Testing/research-battleship-forward-armor-and-observatory.json) · [Reusable Blender method](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#fit-overlapping-plates-and-seat-a-glazed-cabin>).

Round 194. Glacier’s separate blade has silver armor, indigo panels and dark glazing with amber cabin lights. Delta’s curved rims and raised branches carry warm alloy over slate floors with bronze seams. The native models retained round 193 geometry. The comparison samples favor the fitted finishes on both ships. Glacier’s lit glazing still averages brighter than the painting. Next compare the layered forward armor and Delta’s bow observatory. [Surface studies and checks](../Docs/Testing/research-battleship-feature-finishes.json) · [Repeat the material pass](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#fit-surface-materials-after-the-shape-matches>).

Round 193. Glacier’s blade follows the original painting while its lateral spacing follows the plan. Both gangways still meet the hull and blade, and the port doorway clears the middle gangway. Delta’s twelve branches meet their stations and reveal the courtyard floors. The original sheets disagree about Glacier’s blade length and Delta’s rear engine count. The gray studies are ready for a first finish comparison. [Geometry and sources](../Docs/Testing/research-battleship-blade-and-courtyards.json) · [Repeat the Blender pass](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#fit-an-individual-part-against-the-painting>).

Round 192. The owner wants proven, reusable sheet-to-Blender techniques saved in Asset Pipeline while models evolve. Both fresh exteriors now fit the sheet widths more closely at 1,280 m. The painting still places Glacier’s blade tip farther aft, and Delta’s branch roots need reshaping. These are external shape studies. Windows uses round 172. [Model comparisons](../Docs/Testing/research-battleship-sheet-blockouts.json) · [Reusable process and scripts](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#build-an-exterior-from-two-checked-views>).

Round 191. The owner liked both six-view sheets and requested a reusable Asset Pipeline workflow for any selected asset. The preset keeps one original, six views, GPT Image 2.6 Sunburst, 4K Max and one PNG. For these ships, the recommended first build is a separate plain Glacier Tongue exterior to check its width and port blade. Delta’s branching deck follows. Compare against each original before reusing detailed parts. [Reusable recipe](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md>) · [Modeling advice and local checks](../Docs/Testing/research-battleship-turnaround-workflow.json).

Round 190. Both six-view sheets came from one Max generation per original, for 24 credits total. Each 4K-tier PNG is 3504 × 2336. Use the packed Blender references for dock placement and width checks. Delta’s top and stern disagree on drive columns. Glacier’s underside needs a vertical flip to put the blade on port. At equal length both existing models appear wider than their new overhead drawings. Recheck the gallery paintings before changing either hull. [Reviewed sheets and models](../Docs/Testing/research-battleship-turnarounds.json) · [Open the Blender guides](../Docs/Plans/ShipHulls/ModelingReferences.md#using-the-two-completed-sheets).

Round 189. The owner proposed one large six-view sheet per selected ship. Delta Tree and Glacier Tongue would each use their own original painting as the sole reference. Use a common scale for both sides, top, underside, bow and stern. Check major features between panels before using the sheet in Blender. The signed-in quotes for two 4K sheets totaled 3.5 credits at Low, 6.5 at High and 24 at Max. The earlier generation approval was spent. [Turnaround workflow](../Docs/Plans/ShipHulls/ModelingReferences.md#first-sheet-for-a-selected-ship) · [Exact prompts and quotes](../Docs/Plans/ShipHulls/turnaround-sheets.json).

Round 188 verified that all 48 selected reference jobs received their own ship’s original painting. The images preserve recognizable shapes and materials but disagree on some geometry. Glacier’s two stern drawings show three and five outlets. Delta’s two views keep twelve but change the number of tiers. Use repeated features to refine the models. Record conflicting details separately when the original cannot resolve them. [Per-image source records and comparisons](../Docs/Testing/research-battleship-reference-consistency.json).

Round 187. The owner wants each pass to find its own discrepancies and improve the modeling method. Each ship has its original painting and 24 selected references, including top, underside, opposite side, cutaways and material studies. Delta’s curved front glass and rear cabin now read separately. Glacier’s upper windows reach twelve of twelve marked locations in the painting and seven of twelve in the straight side drawing. Its terraces remain too wide from above. Local Blender and exported model checks agree at all 82 marked material positions. [Reference packs and models](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Evidence](../Docs/Testing/research-battleship-upper-hulls.json).

Round 186. The owner welcomes substantial local geometry changes when they bring the ships closer to their artwork. Delta Tree now has thirteen supported stations, slate beds and ceramic walkways. On Glacier Tongue, mean blade-edge error fell from 26.31 to 10.28 pixels across eight shared side positions. Both tips moved farther from their gallery marks. Match the designs across views, check structural contacts and keep each comparison available before replacing either playable hull. [Current exteriors](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Measurements and reference files](../Docs/Testing/research-battleship-branch-deck-and-blade.json).

Round 185. The owner rated both round 184 ships closer in the report and asked in chat to keep improving them. The side drawings and fixed gallery cameras now constrain each entrance. Delta’s fitted bronze room clears all sixteen marked interior positions. Glacier’s rounded dock clears thirteen, up from nine. All sixteen surround marks across both ships now hit the frames. The Windows duel still uses the reviewed playable hulls from round 172. [Latest comparisons](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Measured residuals and surface checks](../Docs/Testing/research-battleship-arrival-portals.json).

Round 184. All three modeling returns were reviewed against the local ship exteriors. Delta Tree’s fuller lower stern meets four newly marked rear-study rows within 1.97 m on average. Glacier Tongue’s warm rear panels and floor keep their light with the studio lamps off. Its two new emission textures are embedded in the GLB. Review the side door on Delta and the squared entrance on Glacier before integrating either exterior. [Comparisons and models](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Research decisions and limits](../Docs/Research/research-battleship-reference-matching-review-v1.md).

Round 181. The owner welcomes additional Perplexity requests about matching Blender assets to pictures and can run them independently. Two new requests cover matching the camera before reshaping a mesh and reconstructing editable hull depth, recesses and support contacts. Both distinguish consistent screenshots from independently drawn views. The existing materials prompt was already copied. All three awaited saved results at inspection. [Prompts, direct links and verified receipts](../Docs/Research/research-battleship-reference-matching-requests-v1.json).

Round 180. The owner said the ships look closer, asked how to improve geometry and material comparisons, and offered Perplexity research. The round 179 upper deck uses constant roughness for its painted finish. A fixed crop of Glacier’s dock shows lower display brightness than the original. The proposed first test compares actual finishes under controlled light and isolates dock emission. Both ships already have separate lit and unlit material studies. The focused Perplexity prompt is stored in Aquila’s Research Console. Its result is pending. [Examples and exact inputs](../Docs/Testing/research-battleship-material-review-baseline.json) · [Research prompt and receipt](../Docs/Research/research-battleship-material-matching-receipt-v1.json).

Round 179. The owner approved the stern shoulder and dock corrections in chat. Two inhabited shoulders now flank Delta Tree’s exhausts. Average centering error at nine rear-view heights is 0.59 m, previously 96.48 m. The curve underneath remains narrower than the study. Glacier Tongue’s opened berth has three supported crossings. Nine of fourteen marked gaps show straight through the whole ship. The outer blade, positioned from the gallery painting, obscures five aft samples. Its dock light remains flatter than the side study. Both 1,280 m models are local exterior reviews. Windows uses round 172. [Models and comparisons](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Measurements and provenance](../Docs/Testing/research-battleship-stern-shoulders-and-dock.json) · [Reusable Asset Pipeline methods](<D:/OtherProjects/asset-pipeline/knowledge/blender-reference-modeling.md#replay-the-stern-shoulders-and-suspended-dock>).

Round 178. All three drive tiers and the mast share a physical centerline. Delta Tree measures 1,280 × 595 × 467 m in the exterior study. Its stern shoulders are visibly offset in the straight rear view. Glacier Tongue measures 1,280 × 583 × 398 m. Its port windows taper into solid, overlapping silver and blue plating. The area below the dock remains too heavy. The current Windows builds retain their tested hulls. [Originals, earlier models and revised scenes](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Builds, independent marks, camera and material checks](../Docs/Testing/research-battleship-stern-and-armor-seams.json).

The owner wants successive Blender passes against the selected paintings and wants successful scripts and techniques saved in Asset Pipeline for future models. Aquila keeps its concepts, output scenes and owner feedback. Review an exterior against its original before changing the Windows game. Compare successive models at a fixed gallery camera, then rotate both to check depth. [Asset Pipeline guide and replay commands](<D:/OtherProjects/asset-pipeline/knowledge/blender-reference-modeling.md>) · [Current comparisons](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review).

Round 177. The owner marked both round 176 exteriors closer. Continue local refinement while the paintings and checks support a specific improvement. Record successful tools with replay instructions and a worked example in Asset Pipeline. Delta Tree’s courtyards, observatory and engine spacing changed. Glacier Tongue gained a tapered bow, curved window lights and a deeper modeled dock. [Owner’s ratings](../reports/game-direction/inbox/20261125T193707Z.json) · [Reopened models and comparisons](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Portable workflow](<D:/OtherProjects/asset-pipeline/Tools/asset-pipeline/experimental/blender_reference_modeling/README.md>).

Round 176. The owner approved refining Delta Tree’s stern and Glacier Tongue’s forward armor, and mentioned Shape Match as an optional tool. Delta Tree keeps twelve drives in three banks. Glacier’s two lit galleries wrap under its forward plates. The character project’s shared fitting math worked on Glacier’s marked bow in Blender. Both ships still measure 1,280 m. Local feature checks and matched-camera views support continued art review. [Models and original art](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review) · [Measurements](../Docs/Testing/research-battleship-stern-and-prow.json).

## Standalone matches

Current round 146 direction gives each fresh match one homeworld and one research battleship from the 60-hull roster. Exploration and research can unlock more. The earlier prototype names below are historical. The specific starting hull remains open. [Current research battleship roster](../Docs/Plans/ShipHulls/README.md).

2026-11-22, round 115. The player starts a standalone, real-time match against one computer rival. The owner ruled out a story campaign. Beginning with the homeworld and Resolute, the player chooses where to explore, settle and fight. Both sides expand and seek each other across star systems. Their decisions shape the match until one eliminates the other.

### Starting and resuming a run

2026-11-22, round 116. At startup the player can start a new run or resume a saved one. Each run is one match. A new run starts from scratch with a homeworld, Resolute and one computer rival. The player can start again after a loss or whenever they want a different game.

The owner suggested generating a different universe for each run. A fresh map seed per run would vary what lies beyond the homeworld. Save points belong to their run. Loading one restores its map, discoveries, fleets, settlements and rival at that point. Keeping earlier runs available lets the player try a fresh start and return later.

The Windows prototype already saves and restores the active expedition, including its world seed. It uses a fixed default seed. Choosing among saved runs and generating a new universe for each are design work. [Existing local saves](../native/Aquila/README.md#local-save-contract).

## Combat Simulator

2026-11-22, round 118. The owner wants **Combat Simulator** beside **Play Match**. Enter a small arena directly, with every ship and all its compatible weapons, ammunition and armor available to try. Players can repeat a fight, change one part of a loadout and decide what they want to earn. Equipment descriptions should say where to find or earn the item during a match. A player can also stay in the arena for combat practice or a quick fight.

The same arena serves development. Start it without generating a universe or loading a run. Both modes use the same combat code and equipment rules, so a balance change can be tested against the same opponent under the same starting conditions. Simulator trials have their own temporary state. Damage, equipment, rewards and time spent there stay out of match saves. The owner mentioned aim practice. Capital ship turrets currently aim and fire automatically. The simulator's exact practice controls remain open. [Combat direction](combat-design.md#confirmed-direction).

**Recommended first Windows duel.** Use Resolute and the armored Sentinel already in the game. Select standard or piercing rounds, see the effect on shields and hull, then reset either loadout to the same starting positions and defenses. Compare both outcomes against the match’s damage settings. Check that entering, resetting and leaving the arena preserves a disposable match journal byte for byte, and that the match resumes at the same point. Expand ship and equipment choices after this comparison works.

The older **Practice** command fights inside the expedition, shares its save path and uses a different damage multiplier. It remains available inside a match. [Encounter code](../native/Aquila/Source/Aquila/AquilaSimulation.cpp) and [game startup and saves](../native/Aquila/Source/Aquila/AquilaGameMode.cpp).

### Ship art briefs for Asset Pipeline

Round 139 supplied the first exterior briefs to the owner. Asset Pipeline built both studies in Blender. The briefs specified the prototype’s three rows of ten mounts and left out walkable rooms. Resolute has visible hangar recesses and an offset bridge. Sentinel has a hammerhead bow and a notched stern. The original brief text records those requests. [Resolute brief](../Docs/Plans/ShipHulls/Resolute.txt) and [Sentinel brief](../Docs/Plans/ShipHulls/Sentinel.txt).

2026-11-23, round 140. The owner rejected the boxy direction and wants to discuss each silhouette and walkable interior together before another brief. Preserve the fitting goal of up to 30 guns. Mount positions can follow the eventual design. Resolute’s bridge, hangar, engineering, research and living areas can use separate human-scale rooms. Connect the player’s route and views to recognizable exterior features. Sentinel’s interior layout is open. Both first studies await review outside the game. [Ship design discussion](../Docs/Plans/ShipHulls/README.md).

Round 141. Resolute, Sentinel and most other large ships are built in space and stay there permanently. Atmospheric flight places no constraint on their silhouettes. Planetary shuttles handle surface visits. An open harbor for Resolute and a spiral tower for Sentinel are two possible designs, each with a corresponding route aboard. The owner has selected neither. [Space-built ships](../Docs/Plans/ShipHulls/README.md#ships-built-in-space).

Round 142. The owner wants 50–60 varied ship concepts and a model and resolution discussion before generation. A distinct structure per prompt and consistent framing will help compare silhouettes. The plan records signed-in quotes for two resolutions, a local GPU option and a proposed six-image comparison capped at 2.70 credits. No image jobs or spending were authorized this round. [Concept exploration and image budget](../Docs/Plans/ShipHulls/README.md#concept-exploration-and-image-budget).

Round 143. The owner chose GPT Image 2.6 Sunburst at 1K low quality. The three trial designs each produced a 1024 × 1024 PNG. Three matching account charges total 2.25 credits. Bridge Geode, Hanging City and Habitat Knot are in the local gallery. Either proposed collection size includes these three. The larger batch and hull assignments remain open. [Three Sunburst concepts](../Docs/Plans/ShipHulls/README.md#three-sunburst-concepts).

Round 144. The submitted choice was 60 total. All 57 additional Sunburst concepts finished at the selected settings for 42.75 credits. The 60 originals cost 45 credits combined. The gallery keeps their numbers stable and supports a multi-ship shortlist. Each original is linked to its actual prompt, settings and provider record, with all 60 visible in Asset Ledger. The shortlist and walkable layouts are open. [The 60-ship collection](../Docs/Plans/ShipHulls/README.md#the-60-ship-collection).

Round 145. The owner kept all 60 hulls. Many fit the research battleship role, which brings research, a home for the crew, shuttle operations and combat together. A city-like silhouette fits that role. The guide called for heavy combat, while the 57 expansion prompts described research, exploration and self-defense. Individual roles and fittings are still open. [Research battleships](../Docs/Plans/ShipHulls/README.md#research-battleships).

Round 146. All 60 hulls are obtainable research battleships. They keep their generated names. A fresh match gives the player one. Additional hulls can be discovered while exploring or unlocked through research. Other routes, individual unlock conditions and the starting hull remain open. Delta Tree (58) and Glacier Tongue (41) are the first two selected for 3D work. Their temporary prototype sides follow the owner's listed order. [Roster and selected models](../Docs/Plans/ShipHulls/README.md#the-first-two-model-studies).

Round 172. The owner confirmed the mounted guns look attached. The Windows ships use the earlier Asset Pipeline textures on their approved 1,280 m hulls. Delta Tree keeps ivory ceramic and bronze. Glacier Tongue keeps silver strakes and blue enamel. Armor choices tint each hull’s own panel work. Both bridges and existing dock interiors share the ship finishes. Crew quarters, labs and engineering rooms remain planned. [Playable ships](../Docs/Plans/ShipHulls/README.md#textured-exteriors) and [Windows checks](../Docs/Testing/native-ship-finishes.json).

Round 173. The owner said both playable exteriors resemble the original images only in their broad outlines. The Windows build sources both boarding proportion studies. Delta Tree’s branch walls, recessed decks and shrouded drives need modeling. Glacier Tongue’s overlapping waves, recessed hangar walls and outboard blade need modeling. Refer to the selected gallery designs and their supporting views for the rebuild. [Art comparison](../Docs/Plans/ShipHulls/README.md#likeness-to-the-chosen-ships).

Round 174. The owner chose to review both revised models beside the original artwork before changing the game. The separate editable exteriors and 3D exports measure 1,280 m. Review each ship independently in color or gray. The original gallery controls disagreements between the independently generated views, including Glacier Tongue’s blade length. The Windows game still uses its tested boarding geometry. [Rebuilt exteriors and review](../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review).

Round 148. The owner questioned the ships’ height. Each study used one angled concept. Glacier Tongue’s modeled dock loses much of the opening shown in its original. Side and bow references followed by a matched six-view sheet are proposed. Exact dimensions remain open. [Hull proportions and reference views](../Docs/Plans/ShipHulls/README.md#hull-proportions-and-reference-views).

Round 149. Each hull selected for modeling gets whatever references help establish its shape and playable spaces. The proposed twelve shape views include six straight exteriors, two angled views and four sections. Add detail around each ship’s distinctive structures, deck routes and surface finishes. The first briefs address Glacier Tongue’s open docking bay and Delta Tree’s branching decks and tall drives. [Modeling references and prompts](../Docs/Plans/ShipHulls/ModelingReferences.md).

Round 150. Delta Tree and Glacier Tongue each have 24 selected reference images, original art and registered Blender guides. Each has three proposed playable decks. The front and side art sets proportions. Eight gray projections per ship show the same rough model. Asset Ledger contains all 54 successful provider images, including six earlier studies. Net spend was 40.5 credits after one refund. Hull scale and walkable clearance remain open. [Reference packs](../Docs/Plans/ShipHulls/README.md#completed-reference-packs) and [verification](../Docs/Testing/research-battleship-reference-images.json).

Round 151. The owner liked both reference sets. A player-scale test of Glacier Tongue’s bay and boarding route is the recommended next step. The shuttle should clear the crossings and its ramp should meet a walkable deck. The proposed milestone awaits direction. [First boarding test](../Docs/Plans/ShipHulls/README.md#proposed-first-boarding-test).

Round 157. Glacier Tongue’s approved hull is **1,280 m** long. Its landing pad is **142 m wide and 180 m long**. Peregrine spans 64 m, leaving 39 m from either wingtip to the pad edge. The 640 m hull remains a boarding-test comparison. [Owner’s selection](../reports/game-direction/inbox/20261124T235647Z.json) and [boarding scale](../Docs/Plans/ShipHulls/README.md#glacier-tongue-boarding-scale).

Round 160. Delta Tree’s approved hull length is also **1,280 m**. Future hull and deck work uses the scale the owner walked from Peregrine to Junction 01. [Owner’s selection](../reports/game-direction/inbox/20261125T012507Z.json) and [Delta Tree’s boarding scale](../Docs/Plans/ShipHulls/README.md#delta-tree-boarding-scale).

Round 164. The owner wants to watch combat from inside the command center. The ship handles targeting and firing while the player walks and looks around. In Delta Tree’s boarding test, the forward windows overlook a cannon firing at a rechargeable practice drone. Direct weapon controls belong in hidden special scenarios. [Bridge visit](../native/Aquila/README.md#delta-tree-command-bridge).

Round 165. The owner accepted Delta Tree’s Windows bridge as played. Keep automatic cannon fire visible from inside the ship while the visitor walks and looks freely. [Playtest feedback](../Docs/Testing/native-bridge-observer.json).

Round 167. The owner chose a two-sided simulator duel watched from aboard Delta Tree. The visitor can fit either ship, watch both crews fight and step outside during a shot. The arena and bridge share one fight. [Owner’s choice](../reports/game-direction/inbox/20261125T052555Z.json) and [playtest controls](../native/Aquila/README.md#combat-simulator-on-windows).

Round 168. The owner wants the new ships throughout the duel. Use the same Delta Tree and Glacier Tongue hulls they boarded. Seat the fitted guns across their bases. Keep the floating equipment choices in the fitter. [Windows hull and mount checks](../Docs/Testing/native-duel-hulls.json).

Rounds 169–170. The owner playtested switching between Delta Tree and Glacier Tongue and accepted watching the same duel from either bridge. Ship changes preserve time, rounds in flight, loadouts and each bridge’s last viewpoint. Both crews stay autonomous. [Windows checks and owner feedback](../Docs/Testing/native-two-bridges.json).

### First playable Windows duel

Round 119. Opening Combat Simulator starts Resolute against Sentinel without loading a match. A player can switch ammunition or replay the same loadout. Each attempt begins with the same ships, range, shield and hull values, turret clocks and empty projectile list. Both ammunition types are available in the match's Tactical panel. The duel uses the expedition battle entry and the same fixed-step combat. The 8× option runs those steps faster. Standard rounds exhaust Sentinel's shield and stop at its armor. Piercing rounds reach its hull. [Windows controls and direct launch](../native/Aquila/README.md#combat-simulator-on-windows).

This first build has one ship pairing and two ammunition choices. Swappable armor, further ships and weapons, and a catalog explaining their acquisition remain open.

### Fitting both sides

Round 131. The Windows combat lab fits each ship directly on its hull. Thirty selectable mounts share that ship’s finite inventory. The starter Resolute owns two burst turrets and Sentinel owns one cannon. A turret can move with its ammunition and enhancement intact. The interception chip gives any of the four guns an additional defensive target. Both opponents are independently editable. [Ship fitting](../native/Aquila/README.md#combat-simulator-on-windows).

Round 125. The owner wants to see what Sentinel fires and equip both ships before comparing outcomes. The arena displays each current weapon, ammunition, armor and shield. Either side can use twin burst turrets or a kinetic cannon, standard or piercing rounds, light or reinforced armor, and an energy shield or an empty slot. Editing holds the fight. Starting resets both sides. Replay keeps their fittings. More ships, equipment and acquisition information remain open. [Windows controls](../native/Aquila/README.md#combat-simulator-on-windows).

## One computer rival

2026-11-22, round 113. Each side aims to find and eliminate the other. Both expand across star systems during the same game time. Settling more worlds gives either side somewhere to carry on after losing a world. The time spent strengthening the player's civilization also gives the rival time to settle places the player has yet to discover.

Scouting has a strategic purpose alongside finding resources, ship upgrades and places to settle. A survey can reveal the first sign of the rival or show that it has spread farther than expected. The precise loss condition, including whether a surviving ship can rebuild after the last settled world falls, remains open.

Resolute's current Windows expedition reveals an armed contact after a survey. A computer civilization that explores, settles worlds and plays to win the match remains to build. [Playable expedition](../native/Aquila/README.md#first-expedition-vesper-echo).

## Homeworld and fleet exploration

2026-11-22, round 112. The owner compared the game to building a civilization across star systems in real time. In that comparison, inhabited worlds fill the role of cities. Each is a place to return to, see what has developed and choose what to build. Ships are individual RTS units. The player can check where any ship has reached, then jump to another world. Voyages, construction and settlement growth share the same elapsed game time during play.

2026-11-22, round 111. The player manages a growing fleet and multiple inhabited worlds. The opening starts in one system with little discovered beyond it. An existing civilization on the home planet built Resolute, the first ship. The owner left the choice of Sol or another starting system open.

Send Resolute to survey another system. While it travels, return to the homeworld, use its resources and start building a second ship. Jump the view back to Resolute to see where it has reached, watch from outside or walk its bridge. The voyage and construction each keep progressing while the player looks elsewhere during play. Each planet offers the actions its capabilities support.

New discoveries provide resources for further ships and expeditions. Terraforming worlds and founding more civilizations are part of that expansion. Over time, settled worlds could supply a route, develop local technology or build their own ships. How a new civilization starts and how fast it grows remain open. The relaxed pace and automated travel and fighting carry forward from the first voyage.

The Windows prototype demonstrates one automated expedition and a free observer camera. Homeworld construction, simultaneous fleet missions and terraforming remain design work. [Playable expedition](../native/Aquila/README.md#first-expedition-vesper-echo).

### Ship loss and replacement

2026-11-22, round 114. Destruction costs the player that individual ship, including Resolute. Another ship can carry on exploring while a world with shipbuilding capability builds a replacement. Building extra ships ahead of a loss also lets the player keep more expeditions underway.

The current Windows expedition lets the player retry a failed mission. Fleet losses and replacements belong to the planned match. [Playable expedition](../native/Aquila/README.md#first-expedition-vesper-echo).

## Quiet exploration aboard Resolute

2026-11-22, round 110. The owner initially described Resolute as the player's home and presence in the universe. Round 111 broadened that role to the [homeworld and fleet](#homeworld-and-fleet-exploration). From aboard a ship, the player can walk around. From the free RTS camera, they can watch the same ship carry out its orders. Both perspectives belong to one voyage. The intended pace leaves room to stop and watch something happen.

The player chooses a destination, stocks the ship and decides which capability to improve. A faster or farther-reaching drive could open a distant route. Armor and weapons could let Resolute pass a defended region. Those upgrades expand where the player can go, what they can witness and which capabilities they can discover. The helm and weapons handle routine execution.

In round 110 the owner proposed terraforming planets and using fictional, renewable human incubation technology to establish a first generation. A settlement could develop independently while Resolute travels. On returning, the player could take a shuttle down to see what people built, collect supplies, or encounter locally developed technology and ships. A port on a previously empty stretch would change the range of the next voyage.

Imagine leaving a nursery beside an empty bay. On a later visit, a locally built tender meets Resolute in orbit. From the surface the player can recognize the bay beneath the new harbor. Refueling there enables a longer crossing. The harbor itself gives the player a reason to come back. The bay and tender are design examples. Travel time, settlement growth, and other reasons to explore remain open.

The existing native expedition demonstrates automatic travel, an encounter, salvage and a turret refit. The drive, stocking and settlement ideas above are design discussion. [Playable expedition](../native/Aquila/README.md#first-expedition-vesper-echo) and [native observer decision](interface-direction.md#native-observer-decision-2026-11-22).

## Owner intent

- Remake the existing website and game around the landing page's promise of cosmic exploration.
- Travel through a practically endless browser universe; find planets and explore their surfaces.
- Large battleships stay in orbit. Launch or use a smaller craft for planetary visits.
- Reconsider the original isometric perspective. Three.js is the owner's tentative rendering choice.
- Redesign landing page and left navigation. Preserve the appealing ship catalog concept.
- Discuss appearance and gameplay direction before implementing the remake.
- 2026-11-15 [J]: Free movement above and below other ships. The flight model is not confined to a plane.
  Exact chat answer: "Yeah, freely above and below other ships." This does not decide roll controls or flight realism.
- 2026-11-15 [J]: Default camera follows behind the ship. Exact submitted choice: "Follow behind the ship".
  Evidence: `reports/game-direction/inbox/20261115T015927Z.json`, question `aquila-direction-r2-camera`, value `chase`.
  Read in full after the owner said "I replied." No additional note accompanied the choice.
- 2026-11-15 [J]: Inspect the Robinhood reference: the full-screen 3D application is the website, with glass-like UI over it.
  Reference source and Aquila adaptation are recorded in [interface direction](interface-direction.md).
- 2026-11-15 [J]: "Yep, let's do that." This follows the shared universe, glass navigation, fleet, flight and settings proposal.
  Local implementation is authorized. Deployment, paid generation, publication and transfers remain separate.

- 2026-11-15 [J]: Make all box-like UI almost invisible glass, strengthen text as needed, improve textured ships and planets,
  and use the right mouse button as a game control on the canvas. Local changes proceed; deployment remains separate.

## First playable slice

Home, Fleet, Atlas, Play and Settings now share one persistent Three.js scene with glass HTML overlays.
Three original modeled ships, free 3D flight, chase camera, deterministic sector travel, local saving and shuttle surface visits work locally.
The atlas supplies arrival assist. Separate sphere-based surface exploration returns to the carrier's saved orbital position.
The current visual direction uses a dark sky, warm ivory type, restrained translucent panels and procedural worlds.
These are implementation choices for review, not a claim that the owner individually approved each art or control detail.
Architecture and limits: [application structure](architecture.md). Validation: [verification receipt](../Docs/Testing/universe-verification.json).

## Remaining design choices

Follow-behind camera is selected, not pending. Its exact height, distance and smoothing remain to be designed and tested.
An angled overview could remain an optional view; no optional camera was selected through this submission.
The old default-camera question is retired in round 3. Round 4 discusses the user's Robinhood glass-overlay reference.
Round 5 presents the first local implementation. Round 6 refines glass, procedural materials and canvas right-drag input. The website keeps the universe visible beneath ordinary HTML/CSS panels.
The initial planar-flight recommendation is superseded by the owner's explicit choice; report round 1 retains the historical discussion.
Stable seeded sectors, disposal and orbital saves are implemented. Persistent world modifications are not.
Finite spherical surface travel is implemented; seamless descent, detailed geography and surface activities remain future design work.
Distinct discoveries and meaningful activity matter more than the raw number of generated locations.

## Planet scale discussion, 2026-11-15 UTC

The owner notices ships look comparable to planets when approaching them and asks about real scale, shrinking ships and perceptual tricks.
This request is discussion only. No scale change is approved or implemented by it.

Measured source values: the home planet has radius 285 world units, so diameter 570. The starting ship's central hull spans
60 units before bevels and engines: 9.5 central hull lengths across the globe. Generated planet radii range from 180 to below 390.
Fleet length labels are 68, 46 and 112 metres; labels are not exact mesh bounds. Shuttle geometry uses scale 0.22.
Orbital collision currently keeps the ship center at least planet radius plus 90 units away; arrival assist ends at radius plus 180.
The surface view uses a separate radius-6000 sphere. These mismatched scales are prototype choices, not physical planetary proportions.
Sources: `src/app/universe/universe-model.ts`, `universe-art.ts` and `universe-scene.ts` in that folder.

Proposed direction, not an owner decision: much larger planet-to-ship ratios with compressed travel time; simple distant globes,
an orbital approach where the horizon fills the frame, and local terrain detail revealed through shuttle descent.
Retain consistent geography and curvature across representations. Keep the main ship outside the atmosphere and the chase camera close
enough for readability. A ship can occupy substantial screen space because the camera is nearby while remaining tiny beside a planet.
At a distant planet-wide view the ship should become a dot. Camera tricks alone cannot make tiny collision geometry convincing up close.

Shrinking only ships and enlarging only planets are equivalent ways to change their relative ratio; uniform scene scaling preserves it.
Smaller numbers do not inherently reduce rendering cost. Sphere radius and geometry subdivisions are independent; detailed visible terrain,
screen coverage, resource use and numerical precision need separate budgets. Real dimensions are possible in principle, but are not required
for this proposed experience. Current ship-relative rendering is a useful foundation, not proof of astronomical-scale precision.

Official references inspected: [sphere geometry](https://threejs.org/docs/pages/SphereGeometry.html),
[distance-based detail](https://threejs.org/docs/pages/LOD.html), and [camera precision](https://threejs.org/manual/pages/cameras.html).
These support engine mechanics, not a tested Aquila performance or perceptual result. No scale prototype or new runtime test ran.
Knowledge Hub searches used Aquila's OpenAI profile: `"floating origin"` was empty in the selected catalog;
`"planet scale"` returned three passage hits from two Duskforge source records, with complete selected coverage and no next page.
Those source cards concern terrain seams and Unreal water studies; they were not used as Aquila runtime evidence or copied into source.

## Browser performance constraint, 2026-11-15 UTC

The owner explicitly raises browser performance as a concern for massive planets. This continues the discussion; it does not request implementation.
Recommended design: bounded nearby terrain patches with distance-based detail, controlled texture/resource memory, capped pixel count and effects,
and gradual terrain preparation or background workers to avoid input-thread stalls. Large screen coverage can increase shading cost even with
unchanged geometry. Hidden objects can still occupy memory. Numerical diameter alone is not a useful performance estimate.

Existing code bounds the space-sector neighborhood and disposes evicted geometry/materials. Quality controls cap render pixel ratio.
Detailed planetary patch streaming, adaptive effects and worker-based terrain generation are proposals, not present capabilities.
Current surface terrain is one separate fixed-detail sphere. Earlier checks used hardware rendering on an RTX 5090;
responsive phone layouts do not prove physical-phone frame rate, heat, power or memory behavior.

Proposed next implementation slice, only after owner direction: one convincing planet approach/descent, measuring frame-time distribution,
loading spikes and memory over sustained travel on representative target devices. No universal frame-rate promise or device target selected.
No new application benchmark ran during this discussion. Engine guidance does not establish Aquila performance:
[browser graphics acceleration](https://developer.mozilla.org/en-US/docs/Web/API/WebGL_API),
[levels of detail](https://threejs.org/docs/pages/LOD.html),
[render-resolution cost](https://threejs.org/manual/pages/responsive.html),
[resource cleanup](https://threejs.org/manual/pages/cleanup.html).

## Approved scale implementation, 2026-11-15 UTC

Owner: "Yeah, let's go ahead and do that. Do do all your recommendations."
This authorizes local implementation of the scale and browser-performance proposals above, superseding their discussion-only status.
It does not authorize publication, spend or transfers. No new packages, downloaded art or provider generations were needed.

Vesper now spans 120,000 world units, compared with a 60-unit starting central hull: 2,000 hull lengths across.
The chase camera remains near the ship. Generated worlds have radii 30,000–70,000; sectors span 800,000 units.
Deep-space boost and arrival assist compress travel. Main ships stop outside terrain; the shuttle descends over four seconds.
Shared geography, height and radius connect orbital globes with nearby cube-sphere patches, replacing the separate miniature surface globe.
One patch builds per frame. Ancestor coverage, inward skirts and disposal keep terrain bounded while moving or changing quality.
Quality also limits pixel count, clouds, stars and shader detail. No background worker was necessary for these small patch jobs.
Reversed depth and a separately tested logarithmic fallback protect close ships against the wider view range.
Version 1 voyage saves migrate into the new sector scale. The save key remains unchanged; payload version is 2.

Implementation evidence and measured limits: [planet scale verification](../Docs/Testing/planet-scale-verification.json).
Hardware here is an RTX 5090 desktop. CPU throttling and phone layouts are proxies, not physical target-device results.
Real laptops and phones remain a required performance-validation gap. Low-detail distant hills remain a visible art limitation.
Descent is still a controlled camera/craft transition, not unrestricted seamless atmosphere flight or a ground landing.

Knowledge Hub follow-up used Aquila's OpenAI identity and read the permitted terrain source excerpt.
It informed separate checks for topology and normals; no external course text or implementation was copied.
Evidence stays local in the Hub receipt; independently authored game source and actual browser tests establish this implementation.

## The ship’s AI core room

Jake cast Delta 5 for Delta Tree and Glacier 6 for Glacier Tongue after hearing both as adults in their twenties. Their voices should be sexy, smooth and inviting, with a hint of another world. Delta draws the captain closer through curiosity. Glacier has quiet confidence and warmth in private conversation. Keep each speaker’s natural pitch, pace and faint ship-specific harmony. The Windows intercom plays 19 local recordings per carrier. Ten captions occur on both ships, each with its own performance. Both voices are saved in ElevenLabs. The two shuttle auditions remain in the listening library. [Packaged voices](../Docs/Testing/native-carrier-cast-intercom.json) · [Cast recordings](../Docs/Testing/carrier-voice-recordings.json) · [Jake’s age picks](../Docs/Testing/carrier-voice-age-picks.json) · [Audition mixes](../Docs/Testing/carrier-voice-younger-auditions.json).

Jake wanted about 20 distinct voices per ship before choosing its speaker. All 42 numbered voices read one passage, including each ship’s three originals and its alternate. The 4,014-credit pass is spent. Earlier auditions account for 1,946 booked credits. All 40 speech requests reported their own charges, totaling 2,068. Connecting the recordings to the intercom used zero credits. [Playable casting roster](../Docs/Testing/carrier-voice-expanded-auditions.json) · [Final recording receipts](../Docs/Testing/carrier-voice-recordings.json) · [Account and runner route](integrations.md#generated-assets).

Jake wants each ship to sound human and remain recognizable on any new sentence. Audition original speakers with one shared line read calmly, under threat and in relief. Then give each an unseen sentence containing a ship name and a number. Listen without speaker labels. Qwen documents building a reusable speaker from an original voice design. ElevenLabs saves the selected ship voices and supports directed delivery. The intercom uses local Windows speech for a new line without a cast recording. [Qwen’s reusable voice guide](https://github.com/QwenLM/Qwen3-TTS#voice-design-then-clone) · [ElevenLabs Voice Design](https://elevenlabs.io/docs/eleven-creative/voices/voice-design) · [ElevenLabs delivery controls](https://elevenlabs.io/docs/help-center/product/core-capabilities/text-to-speech/how-do-audio-tags-work-with-eleven-v3-and-v4).

Jake wants a ship with a living, almost conscious intelligence. You should be able to visit it, see what it knows and bring it new abilities. Delta Tree and Glacier Tongue keep all existing helm behaviors during testing. Finding abilities and plugging them into the ship is proposed progression. The starter loadout and unlock rules remain open.

Jake wants to hear the ship as a character anywhere in a fight. Ships can feel fear or excitement, and their temperaments can differ under identical conditions. The Windows simulator gives each carrier one encounter memory shared by its intercom, bridge and core hologram. Incoming fire, hull condition, relative advantage and the end of danger prompt their lines. Delta admits fear and celebrates; Glacier remains composed and thinks about its crew. The observer can stay silent throughout.

- **Talk to the ship.** The intercom takes three replies in the Windows game. Ask how the ship feels, ask why it turned, or reassure it. Each ship can recall reassurance until the next encounter. Its explanation comes from its last meaningful helm decision. The bridge and the exterior keep the same conversation. Each Windows voice runs offline and carries captions.
- **Install a skill.** A recovered module names a situation the ship can recognize and a response it can make. Inspect it, choose an empty socket, install it and hear the AI explain what changed. Removing it returns the item and leaves the ship’s identity intact. Navigation, collision safety and obeying the captain belong to the core. Clearing blocked guns, sheltering damage and approaching a known opening are the initial installed examples. Later survey modules could add behaviors outside combat.
- **Configure equipment.** At the weapons table, select a physical mount, choose a compatible turret and ammunition, or fit a turret upgrade. The in-game room should open the selected ship’s existing fitting inventory. Interception chips belong to individual guns. Future upgrades should show what changes before the player confirms. Magazines and feed lines stay at their physical locations below deck.

The Windows duel has two walkable core rooms. K takes the observer between the selected hologram and command bridge. F at the weapons table opens that carrier’s real fitting inventory and returns to the same spot. Both racks show the three current helm abilities and one spare socket. The earlier browser study lets one recovered survey module move between ships. Campaign discovery, final capacity, upgrade costs, automatic walking to the room and final interior art are open. [Windows intercom proof](../Docs/Testing/native-carrier-intercom.json) · [Interactive skill study](http://127.0.0.1:8953/ai-core-room.html) · [Observed helm decisions](../Docs/Testing/native-carrier-combat-helm.json).

### How the ships sound in battle

Jake wants the approach to a fight to bring out each ship’s temperament. A ship can sound happy, speak faster and raise its voice. Another can hesitate or turn to the captain for reassurance. The performance changes again as the fight goes its way or its hull takes damage.

Jake accepted three starting personalities. Eager Delta Tree sounds delighted at first contact and can still admit fear after a bad hit. Protective Glacier Tongue projects a short, clear call, then softens when addressing the captain. A wary future ship pauses on sighting an enemy, then rushes its words when firing starts. That ship and its voice are uncast.

Jake wants a dying ship to sense impending breakup and speak according to its personality. During the moving duel, Delta reaches for the captain and Glacier offers company. A fear response can include a scream in a future performance. The first playable calls use the existing cast. [Final transmissions](../Docs/Testing/native-carrier-deployables.json).

The listening study uses one temporary voice saying “There they are, Captain” three ways. The reel and individual readings are playable at matched volume. The cast speakers already have recorded reactions for gaining ground and hull failure. Their first-contact recordings and the encounter cue remain open. [First-contact acting study](../Docs/Testing/carrier-first-contact-readings.json) · [Cast recordings](../Docs/Testing/carrier-voice-recordings.json) · [Current feeling triggers](../native/Aquila/Source/Aquila/AquilaShipMind.cpp).

## Research battleship and walkable bridge, 2026-11-15 UTC

- [J] Positive feedback on the larger-world implementation: "That actually works really well."
- [J] Existing small aircraft-like space ships should become the shuttle class. A new much larger battleship becomes the main vessel.
  The battleship is also home, research vessel and shuttle carrier. Enterprise and Battlestar are role/scale references.
  Combat capability and military appearance are central; "Return to carrier" should mean returning to this actual vessel.
- [J] Desired interior: walk around in first person, approach working panels, configure ship systems and weapons,
  select/lock targets, and fight from either the bridge or an external third-person view.
  This turn asks whether the concept is feasible. Direction is recorded; the full interior/combat system has not been built.

Recommended first playable scope: one battleship exterior, bridge, short passage and shuttle hangar.
Walk to a working helm/tactical console, select a training target, fire one weapon and observe hull/shield damage.
Switch between bridge and external cameras without changing the ship's position, target, damage or settings.
Launch an existing small craft from the hangar and return to the same battleship. Research and living areas can expand later.
This scope is an agent proposal, not a claim that each feature or room is individually approved or present.

Proposed architecture: one persistent ship simulation with two camera/control modes. Bridge panels send commands to that same simulation.
Keep character motion in ship-local coordinates; synchronize the outside view with the vessel's actual location and orientation.
Render the active interior section and visible exterior; load adjacent sections as needed and release unused detail.
Browser feasibility depends on detail, lights, effects, screen resolution and simulation budgets, not only the ship's dimensions.
Art, movement/collision, docking, targeting, damage, weapons and saving make this a substantial development phase.
No whole-ship physical destruction, complete crew simulation or finished combat loop is implied by first-person camera support.

Primary references inspected: [first-person controls](https://threejs.org/docs/pages/PointerLockControls.html),
[object picking](https://threejs.org/docs/pages/Raycaster.html), and [transforms and visibility](https://threejs.org/docs/pages/Object3D.html).
These establish engine building blocks, not a tested Aquila interior, combat system or target-device performance result.
Knowledge Hub OpenAI search `spaceship interior` was empty with complete selected coverage.
Shortened `spaceship` returned ten first-page passages across five source identities, mostly media/course and plugin discovery.
Remaining pages were not inspected; no Hub source was adopted as implementation evidence or copied into project content.

## Battleship design requirements, 2026-11-15 UTC

Owner clarification, recorded for early design; do not build all these systems now:

- [J] Interior rooms may be separate spaces and need not fit precisely inside the exterior hull. Believable experience takes priority over exact architectural packing.
- [J] Battlestar Galactica is a scale and carrier-design influence, not a request for an exact replica. Give Aquila its own exterior design.
- [J] Approximate dimensions relative to the craft currently flown: 200 times the length, 75 times the width, and 30–50 times the height.
  Preserve these as relative targets. Reference craft, final metre dimensions and any shuttle resizing remain unsettled.
- [J] Plan for a crewed vessel. Crew is future work, explicitly not required now.
- [J] Interior destinations include bridge, engineering/engine room, hangar decks and personal quarters; the previously requested research/home role remains.
- [J] Hangars launch the player's planetary shuttle and crew-piloted combat craft. Crew should eventually sortie and fight alongside the battleship.
- [J] The battleship has its own guns and a visible shield response: enemy shots strike, deflect or explode against it.
  Exact projectile response, shield appearance and rules are still design choices.
- [J] Personal quarters have a window showing planets and the surrounding space, with room for future personal features not yet specified.

Design implications proposed by the agent, not existing implementation:

- Keep one persistent battleship identity and shared position, orientation, damage, power, weapons, hangar and crew state.
  Detached interior rooms address that same ship; switching views or rooms must not reset it.
- Give each window a logical position and facing on the vessel. Show the actual surrounding world from that viewpoint,
  even if the room dimensions differ from the exterior. Preserve outside direction and changes as the ship moves.
- Reserve exterior hangar openings, docking points and clear launch routes early. Interior/exterior alignment matters most where craft cross the boundary.
  Doors, passages or lifts can connect separately built rooms without requiring a complete physically packed deck plan.
- Reserve future crew stations, assignments and launch commands in the design without creating crew or autonomous combat now.
- Treat shield impact visuals and damage accounting as parts of the same system; camera changes should not change combat outcomes.
- Validate the proposed huge vessel alongside a shuttle and a planet before freezing dimensions. Camera offsets, turn rates,
  docking space and collision/orbital clearance must use the battleship's actual hull bounds, not the former small craft's center-only clearance.
- Load nearby rooms and budget visible exterior/effects. Separate interiors are an authoring strategy, not automatic proof of low memory use.

This turn updates requirements and report only. No exterior, interior, crew, guns or shields were implemented; application source remains unchanged.

## Proposed next milestone, 2026-11-15 UTC

Owner asks where to go next. Recommended sequence, not new implementation authority:

1. Rough battleship exterior in the existing universe. Establish an original armored silhouette, engine banks and hangar openings.
   Compare it with the selected reference shuttle and existing planet before fixing final metre dimensions.
   Pass criteria: shuttle visibly tiny, hull readable, controllable flight, usable hangar approaches and hull-aware planetary clearance.
   Reserve weapon positions and window viewpoints; detailed art and interior rooms remain later work.
2. Small aboard/launch/return loop: bridge, short passage and hangar. Walk aboard, launch the shuttle, return and resume command.
   Both views use the same persistent battleship identity and state.
3. One combat encounter: training target, target lock, one weapon, hull/shield damage and visible shield impacts.
   Verify that bridge and external control share targets and outcomes.
4. Expand into crew sorties, engineering, research and personal quarters after the core loop works.

Report round 13 records this proposal. Application code remains unchanged; no new gameplay or battleship performance was tested.

## First battleship exterior, 2026-11-15 UTC

Owner accepts the preceding sequence: "Okay, yeah, that sounds like a good plan."
This turn implements its first local exterior milestone. The later walkable, combat and crew stages remain unbuilt.
Publication, paid generation and transfers remain unauthorized.

- Working name Resolute; original angular armored prow, central spine, asymmetric command island, twin open lateral hangar galleries and six drives.
  Repeated armor, ribs, floor plates and running lights use shared instanced geometry. No model downloads or generated media.
- Peregrine is the implementation reference: solid hull 68 m long, 64 m wide and 16 m high.
  The three earlier craft are now shuttle classes; their displayed dimensions describe their solid meshes, excluding exhaust light.
- Provisional battleship dimensions: 13,600 m long, 4,800 m wide and 640 m high.
  Ratios are 200×, 75× and 40×. Name, reference, final dimensions and art remain reviewable; these are agent implementation choices.
  Planet dimensions remain compressed game proportions, not real astronomical scale.
- Fresh voyages select Resolute. Existing valid saves keep the selected craft and position; Home's "Meet Resolute" opens its fleet view.
  The fleet carries a true-scale reference shuttle and label. Camera framing, acceleration and steering vary with vessel size/role.
- "Inspect with shuttle" leaves the battleship stationary and places Peregrine outside its starboard gallery.
  Free flight and boosted inspection work around the hull; sampled swept rays stop the shuttle at solid walls while leaving bay mouths open.
  This is an exterior inspection tool, not a docking or walkable boarding system. "Resume command" restores the parked battleship's position and orientation.
  Saves during inspection record the battleship, so reload resumes command rather than abandoning it.
- Orbital collision, arrival routing and descent eligibility include a conservative hull radius, independent of orientation.
  Turning at the boundary therefore keeps the entire capital hull outside terrain. Chase-camera obstruction checks also avoid planets.
- Existing surface survey remains available; capital excursions use Peregrine, while standalone shuttle trips use their selected craft.
  Logical bridge, quarters and hangar anchors reserve later window/launch connections. Hardpoints are inert; no weapons or shields are simulated.

Local verification and limits: [battleship verification](../Docs/Testing/battleship-verification.json).
Report round 14 contains the rendered exterior, hangar approach, planetary comparison and narrow layout.
Inspection hull collision is a coarse sampled sweep, not a complete rigid-body physics system; no ship damage or docking latch exists.

## Camera orbit and taller hull, 2026-11-15 UTC

Owner requested right-button camera orbit with release returning behind the ship, and twice the battleship's current height.
Left-drag remains steering; right-drag turns only the view around the controlled battleship or shuttle.
The camera returns along an arc at its follow distance, avoiding a straight path through the hull. Reduced motion skips the return animation.
Orbit does not cancel arrival assist or change surface heading/altitude. Pause, route changes and capture loss clear held camera input.
Camera offsets are temporary and never enter voyage saves. Existing touch steering and canvas-only browser-menu suppression remain.

Resolute now measures 13,600 × 4,800 × 1,280 m; only height changed. Peregrine ratios become 200×/75×/80×.
The hull's existing vertical transform scales all exterior parts and future anchors; hangar approaches and opening height follow it.
Whole-hull planet clearance derives from the revised dimensions. No additional geometry or textures were added for this enlargement.
Evidence: [camera and height verification](../Docs/Testing/orbit-camera-verification.json); report round 15.
Knowledge Hub's first page for `orbit camera` contained cinematic/course references, not directly useful browser-control implementation guidance.
Remaining pages were not inspected. No course content was copied and no new research was submitted.

## Accepted exterior and next interior loop, 2026-11-15 UTC

Owner confirms: "Yep, that's perfect. That all works. I like it." Current camera controls and taller proportions are accepted.
Asked what to work on next. Recommend the second milestone from the staged plan:

1. Enter a small bridge in first person, with windows showing the battleship's actual surrounding space.
2. Use the helm to command the same vessel; switch between bridge and external flight views, then leave the controls.
3. Walk through a short passage to one hangar, board Peregrine and launch.
4. Return through a simple guided interaction, disembark and resume command aboard the same battleship.

Keep one persistent ship position/orientation and control state across those views. Interior rooms need not match the exterior exactly.
Load and budget active areas; check transitions, input capture, return position and resource use during implementation.
Crew, combat, engineering and private quarters remain later work. The immediate goal is one complete aboard/launch/return loop.
Report round 16 records this recommendation. No application source changed or interior runtime behavior was tested this turn.

## Approved interior loop, 2026-11-15 UTC

Owner: "Yes, let's do that. Proceed." This accepts the bridge, helm, passage and hangar loop proposed in report round 16.
The local implementation is complete: walk aboard, view nearby space through the bridge windows, command the capital from its helm,
switch outside, walk to Peregrine, launch, fly and return to the same parked battleship.
WASD walking, mouse lock with drag/arrow alternatives, wall/furniture bounds, contextual F actions and narrow touch controls are included.
The bridge and hangar use separate human-scale room geometry with exterior window anchors, rather than a physical fit within the hull.
Return is an immediate guided interaction; it does not simulate approach or docking. Reload resumes external capital flight.
The cached interior has three rooms, source-authored signs and a full-scale Peregrine, with one renderer and bounded repeated visits.
Crew, combat, engineering, personal quarters and more detailed interior art remain later work.
Evidence: [interior verification](../Docs/Testing/interior-verification.json). Report round 17 shows the local result.
The Knowledge Hub query for `first person` used Aquila's OpenAI identity. Its first page held mostly Unreal/course references.
No directly useful browser-interior implementation was reused; further pages were not inspected and no new research was submitted.

## Walking camera follow-up, 2026-11-15 UTC

Owner reports that the interior works fairly well, but the walking view occasionally snaps up or down.
Injected oversized mouse input reproduced a 74.48-degree vertical jump in the previous implementation.
Walking input now discards excessive individual-axis samples, requests raw mouse capture with a supported fallback, and clears old drag origins.
Normal sensitivity, full continuous turns, walking and the interior loop pass local checks.
Owner's subsequent chat retry: "Yeah, it seems like it's fixed now." Retry request closed in report round 19.
The exact original hardware event was not captured. Confirmation changes the reported outcome, not the earlier test evidence.
Proof and external reference limits: [walking camera verification](../Docs/Testing/walk-camera-verification.json).

## Next proposed milestone: first practice battle, 2026-11-15 UTC

Owner asks for current state and what comes next after confirming the camera fix. This is discussion, not implementation authority.
Recommend the next stage of the existing plan: a repeatable practice encounter aboard Resolute.
A bridge tactical console selects and locks one training drone. One battleship weapon produces visible shots and hits.
The drone returns fire; shield impacts are visible, and depleted shields expose hull damage.
Bridge and exterior controls share the same target, weapon, shield and hull state. A reset allows repeated practice.
Crew sorties, research, engineering, quarters and richer art remain later work. No combat code or new game testing this turn.
Report round 20 records the proposal. Existing flight, planet visits, interior loop and camera verification remain the current evidence.

## First practice battle built, 2026-11-15 UTC

Owner accepts the complete preceding proposal: "Yep, that all sounds great. Let's do it."
Local implementation adds a starboard tactical station and a Sentinel drone encounter, also reachable from the exterior controls.
Lock with T and fire with X or HTML buttons. One pulse lance and returning drone fire share shield-first damage and terminal outcomes.
Bridge, helm and exterior controls use one battle state. Reset restores both sides without moving the ship.
Enemy fire starts only after engagement. Pause/routes freeze it; reload, travel, shuttle launch and craft changes end the exercise.
Training damage is temporary. Sentinel is stationary; pulse hits are instantaneous with beam/impact effects, not projectile ballistics.
The cached visual group and six-effect pool remain bounded. Crew, research, engineering, quarters and finished art stay deferred.
Validation and precise limits: [combat verification](../Docs/Testing/combat-verification.json). Report round 21 presents the result.
Knowledge Hub searches used the configured OpenAI identity. The first projectile page contained ten passages from four Unreal-oriented sources.
No implementation was reused; further pages were not read. The exact Three.js/combat query was empty in the selected catalog.
No paid research or generation occurred. Source-authored geometry and existing installed dependencies supplied this milestone.

## Automatic weapons correction, 2026-11-15 UTC

Owner clarifies that all weapons lock on and fire themselves. Console interaction changes operating modes, not aim or individual shots.
This supersedes the manual T/X controls recorded in round 21. The local practice battle now starts in Automatic mode.
Weapons acquire valid targets and fire on cooldown. Hold fire retains sensors and stops outgoing shots without stopping incoming damage.
Automatic weapons continue while the player walks aboard. Mode changes use tactical/helm consoles or the equivalent exterior controls.
Range and planetary obstruction still limit fire; reacquisition is automatic. The prototype turret has unrestricted aiming rather than manual bow alignment.
This remains one stationary training target, temporary damage and original prototype art. General enemy tactics and mount-specific occlusion remain future work.
Proof: [automatic weapons verification](../Docs/Testing/automatic-weapons-verification.json). Report round 22 records the correction.
Configured OpenAI Knowledge Hub query for target acquisition returned no permitted selected-catalog results; no external implementation was reused.

## Combat design discussion, 2026-11-15 UTC

Owner confirms automatic weapons are the intended design and asks to discuss broader weapon and combat rules.
Confirmation concerns design; it does not establish a new owner playtest. No game code or game tests changed this turn.
Draft foundation and weapon families: [combat design](combat-design.md). Only the automation and earlier vessel requirements are confirmed.
Proposed rules tie player decisions to positioning, power, equipment and broad orders; weapons execute those orders automatically.
First open choice is battle pace. Recommendation: deliberate battleship combat with fast fighters and missiles.
All further weapon, damage, cost and counterplay details remain proposals. Report round 23 carries the discussion.
Owner asks what deliberate battles means. Round 24 clarifies time for several ship decisions while weapons remain automatic and craft move quickly.
No pace selected, gameplay changed or new systems approved. The clarified question follows the earlier pace question.

## Projectile combat and progression direction, 2026-11-15 UTC

Owner selects deliberate battles and describes a capable starter battleship that grows through offensive and defensive upgrades.
Available weapons must use meaningful projectile travel. Instant or effectively instant long-range attacks leave the available design.
Such weapons remain future notes only: exceptionally rare, with long cooldowns. This supersedes the earlier beam-family proposal.
One simple starter shield can grow into stronger or multiple shields, sustain systems, or a shieldless special-armor build.
Guided projectiles can lose lock to countermeasures.
Starting examples: two basic kinetic turrets, left and right. Long-term example: around thirty independently upgraded mounts.
The count, mount map and year-long progression example are not fixed balance commitments.
Updated [combat design](combat-design.md) separates owner requirements from proposed weapon families, guidance rules and capacity tradeoffs.
The prototype still uses instant pulse hits; replacement is the first required gameplay correction under this direction.
No game source changed during this discussion. Report round 25 closes the pace question using the owner's direct chat reply.

## Cinematic weapons and defense compatibility, 2026-11-15 UTC

Owner accepts the proposed weapon families and adds two requirements: visible cinematic fire at every level, and true zero-damage matchups.
Autocannons need readable traveling streams; representative visible rounds are allowed when performance requires them.
Higher levels can increase spectacle; starter weapons must already be visually satisfying.
Unsuitable weapons may be completely ineffective against particular defenses. Ship configuration and equipment choice must affect this outcome.
The updated [combat design](combat-design.md) proposes separate attack mechanisms, penetration and defense compatibility.
Readable blocked-hit effects, per-layer resolution, useful automatic targeting and quality-independent simulation remain recommendations.
Report round 26 records the direct chat direction. No projectile visuals, protection model or other game code changed this turn.

## Combat vision accepted, 2026-11-15 UTC

Owner agrees with the discussed vision. Cinematic firing, defense compatibility, penetration, per-layer outcomes and clear blocked-hit feedback are accepted principles.
Automatic equipment choices use known effectiveness; graphics detail must not alter combat outcomes.
Exact balance, discovery, effects and progression details remain open. Report round 27 records confirmation; gameplay is unchanged.

## First projectile encounter built, 2026-11-15 UTC

Owner authorizes round 27's milestone. Two automatic kinetic turrets replace the instant pulse; enemy shots also travel before dealing damage.
Standard practice rounds drain shields but cause zero hull damage against reinforced armor. Confirmed blockage stops ineffective new launches.
Piercing practice rounds demonstrate compatible damage. Station/exterior ammunition modes require no manual aim or target lock.
Both sides have one simple shield; regeneration, upgrade ownership and the ammunition economy remain open.
Muzzle flashes/recoil, separated tracer streams, shield ripples, sparks and hull impacts show firing and outcomes across camera views.
Fixed simulation steps, swept planet/body contacts and bounded pools preserve delayed damage and support misses when the ship moves.
Build, 30 model tests, six safety tests and nine focused browser groups pass. Source hashes and limits: [projectile verification](../Docs/Testing/projectile-combat-verification.json).
Report round 28 presents the local result. No new paid assets, research submission, commit, push, deployment or backup occurred.

## Battleship command instead of piloting, 2026-11-15 UTC

Owner says the projectiles work well and the current prototype works well. This confirms their preceding combat playtest.
Owner changes battleship control: keep the underlying controls, hide them from the player, and let decisions drive automatic navigation.
The player commands destinations and movement intent. Direct capital keyboard/mouse flight is gated; shuttle and walking controls remain.
The first local helm supports Approach orbit/Atlas, Hold position, Keep combat range and Withdraw.
The 35 km standoff and 85 km withdrawal are provisional practice distances. Weapon modes remain independent.
Orders continue while walking aboard. Pause/settings suspend them; launching a shuttle stops the capital first.
General tactical planning remains open.
Details: [architecture](architecture.md). Evidence: [automatic helm](../Docs/Testing/automatic-helm-verification.json).
Report round 29 records the change. No commit, push, deployment, transfer, paid generation or research submission is authorized.

## Native release proposal, 2026-11-15 UTC

Owner requests discussion of rebuilding the proven browser concept in Unreal for Steam, Apple and Android.
The proposed website becomes an information and store-link destination. No migration or website changes are approved yet.
[Native release direction](native-release-direction.md) records the recommendation, official sources and supplied AI-disclosure conversation.
Recommended release order: Steam first, with physical phone testing from the first native slice. The owner's preference remains open.
Accepted gameplay principles remain intact; platform choice, first release scope and minimum devices remain proposals.
Implementation stays paused. Report round 31 records this discussion; previous wrap publication authority is consumed.

## Shared progress and website direction, 2026-11-15 UTC

Owner favors releasing Steam and mobile together, with the same account and save available through linking or login.
Single-player is explicit: no multiplayer or networked gameplay. Online identity and save synchronization are a separate service concern.
This removes multiplayer from the planned game scope; older references remain historical, not future commitments.
The website will contain no playable game. Keep Three.js, space/glass styling, news, development logs and real store links.
Background gameplay videos are a proposed website feature. Existing browser gameplay remains a development reference.
[Native release direction](native-release-direction.md) separates these choices from proposed offline saves, conflict handling and account architecture.
Report round 32 answers the previous release-order question from direct chat. No migration, backend or website implementation started.

## Native direction agreed and saved, 2026-11-15 UTC

Owner agrees with the preceding proposal, including shared progress, offline local saving, later synchronization and preserved conflict versions.
The coordinated native release target and separate marketing website are accepted direction; service provider and commercial scope remain open.
The owner asks to preserve discussion and decisions and asks what comes next. This does not resume implementation or grant new publication authority.
The [native foundation brief](../Docs/Plans/NATIVE_FOUNDATION.md) proposes a small Unreal battle/interior and desktop/phone save round trip.
Report round 33 records agreement and the proposed sequence. The current browser prototype remains unchanged.

## Native foundation started: 2026-11-15

The original milestone used Launcher Unreal 5.8.4. The [December 12 update](../Docs/AI/Unreal/README.md) supersedes that pin. Use Launcher 5.9 only, separate from DuskForge's source engine.
Windows desktop and Galaxy S26 Plus lead feasibility; Mac/iPhone access is unavailable.
Native project and workflow: [project guide](../native/Aquila/README.md). Native evidence stays separate from browser receipts.
Local foundation includes flagship/planet/bridge, automatic command navigation and projectile combat, plus versioned local save revisions.
Cloud accounts, hosted synchronization, Android execution and Apple proof remain unfinished. Existing playable website remains unchanged.
No new commit, push, asset transfer, paid generation or website deployment is authorized.

## Evidence and limits

Local source contains the quoted landing introduction, ship catalog markup and isometric Phaser code.
Current application architecture remains in [architecture](architecture.md). The subsequent implementation received browser runtime checks.
Official Three.js documentation confirms orthographic and perspective cameras, rendering-library scope, and explicit resource cleanup:

- [Orthographic camera](https://threejs.org/docs/pages/OrthographicCamera.html)
- [Perspective camera](https://threejs.org/docs/pages/PerspectiveCamera.html)
- [Game guide](https://threejs.org/manual/pages/game.html)
- [Resource cleanup](https://threejs.org/manual/pages/cleanup.html)

Those sources support library behavior, not scale or performance claims. The local prototype checks are recorded separately.
Knowledge Hub searched using Aquila's OpenAI identity: `isometric` returned unavailable (`budget_exhausted`);
the inspected first page for `three.js` returned source references but no directly useful architecture guidance.
Further results were not inspected; no corpus-wide absence claim. No course text copied into project records.

Current task: [implementation checkpoint](../Docs/Handoffs/HANDOFF_2026-11-15_game-direction.md).
