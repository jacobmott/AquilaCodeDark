# Ship exterior review decisions

## Round 287 closed the carrier session

Jake requested this wrap, commit and push. The carrier source, art recipes and review history reached the main branch in `ad676b134b`. The next game launch awaits his direction. [Publication record](../../Docs/Testing/native-carrier-session-publication.json).

## Round 286 adds a detached spectator camera and 3 km orbits

Jake requested a 3 km zoom range and a spectator camera he could fly with WASD. He wants to reattach by clicking a ship or pressing a key. G detaches at the current eye, Home follows Peregrine and Tab follows the current carrier. A click selects the visible shuttle, carrier hull or parked craft. The rider's location and the survey schedule stay independent of those choices. [Packaged controls and measurements](../../Docs/Testing/native-carrier-spectator-camera.json).

## Round 285 extends the shuttle’s third-person zoom

Jake asked for five times the previous maximum distance when pressing V during a passenger flight. Peregrine’s exterior camera now reaches 1,200 m from the shuttle in open space. The previous limit was 240 m. [Packaged zoom checks](../../Docs/Testing/native-shuttle-camera-zoom.json).

## Round 284 keeps horizontal turns continuous and the horizon level

Jake clarified what he meant by full rotation. He wants to turn continuously around the ship while keeping his bearings. For both carriers, the observer camera uses an upright horizon and horizontal turning at every tilt. Vertical tilt stops short of the poles. In the Windows review, the limit is 85° up or down. [Windows camera checks](../../Docs/Testing/native-carrier-upright-camera.json).

## Round 283 requires full observer rotation

Jake said, “I'm an observer. The camera can do a full 360 rotation.” A passenger can turn through the view directly behind their seat. The same freedom applies on deck, at crew stations and while orbiting either ship. Automatic flight continues while the observer looks around. [Windows camera checks](../../Docs/Testing/native-carrier-full-rotation.json).

## Round 282 gave the observer control of the camera

Jake wants players to choose where they look while the ships handle flight. In the Windows carrier build, the window seat, hangar overlook and shuttle orbit now take look and zoom input. A player aboard either carrier can follow Peregrine outside and return to their original spot. The current view has a recenter control. [Windows camera checks](../../Docs/Testing/native-carrier-observer-cameras.json).

## Round 281 approved Peregrine’s first automatic survey

Jake said, “Yes, go ahead. Proceed.” This answered round 280 in chat. Peregrine leaves berth 01, measures the survey buoy, returns through the side doors and parks. The player can ride or stay on deck. The approved pass covers Delta Tree, Glacier Tongue and a separate check of hidden manual flight. The other five craft on each ship remain parked. [Windows flight evidence](../../Docs/Testing/native-passenger-survey.json).

## Round 279 accepted the carrier hangars

After Glacier Tongue opened for comparison, Jake said, “Okay, I think that looks good.” Keep Glacier’s current layout alongside the size he accepted on Delta Tree. The hangar layout review is complete. [Reviewed decks](../../Docs/Testing/native-carrier-hangars.json).

## Round 278 accepted Delta’s hangar size and set the passenger flight direction

Jake tested Delta Tree and considers the hangar big enough. Glacier Tongue is available for an optional comparison. Both ships already passed the packaged route checks.

For the initial game, players watch or ride aboard spacecraft. Craft depart on missions, return through the side entrance, land and park themselves. Keep manual controls hidden and tested. A later release may expose them as an option. The current carrier playtest still uses manual flight. [Glacier startup](../../Docs/Testing/native-glacier-hangar-playtest.json).

## Round 277 set a minimum internal hangar area

Jake wants each ship to devote at least about 20% of its lower hull to its hangar. Survey and combat spacecraft enter, land and park inside. The room must fit the outer hull in cross-section. The exterior can keep its existing shape. [Deck measurements and playable fit](../../Docs/Testing/native-carrier-hangars.json).

## Round 275 moved small-craft operations inside both ships

Jake rejected the outside boarding platform during the Windows playtest. Visiting ships enter through opening side doors, land inside, and stay on a wide lower hangar deck. The crew airlock connects the hangar to the rest of the ship. This direction applies to Delta Tree and Glacier Tongue.

## Round 273 tested boarding on both reviewed ships

Jake approved the separate Windows build and both walks in chat. Delta’s port opening serves Arrivals 06. Glacier’s port opening serves Airlock 01. A six-metre shift cleared Delta’s junction without cutting the reviewed hull. Both return walks passed, and both journals matched. [Launcher](../../scripts/play-reviewed-boarding.cmd) · [Packaged verification](../../Docs/Testing/native-reviewed-boarding.json).

## Round 271 approved Delta’s clean textures

Jake approved the exterior textures on Delta 270 in chat. Its warm ivory plating, slate courtyards, bronze trim and satin engine collars are the working finish. [Reviewed Delta](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=clean-finish).

## Round 270 gave Delta a clean exterior

Jake liked the smooth Glacier deck and requested the same new, clean condition for Delta. Keep Delta’s ivory, bronze and slate palette. Its courtyard seams sit flush in the floor. All twelve station covers follow their own bearings. The amber windows and glowing outlets keep their original materials. The earlier courtyard repair remains the geometry reference. [Rotate Delta](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=clean-finish) · [Matched views and reopened parts](../../Docs/Testing/research-battleship-delta-clean-finish.json).

## Round 269 smoothed Glacier’s upper deck

Jake specified a smooth surface at three marks on Glacier. The working mast deck uses satin silver and blue enamel. Two pieces of exposed lining beside the survey domes now sit under the shoulder armor. The silver and blue shoulder bands follow the overhead drawing. Dark channels keep their lamps and panel seams. Glacier 266 remains the earlier comparison. Delta 267 keeps its accepted courtyard repair. [Rotate Glacier at the marked angle](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=smooth-deck&view=working) · [Measured checks](../../Docs/Testing/research-battleship-glacier-smooth-deck.json).

## Round 267 cleared Delta’s foredeck courtyards

Jake approved the repair in chat and requested another look at both whole ships. [Rotate Delta Tree](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=courtyard-floors) · [Rotate Glacier Tongue](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=surface-finish&pairRound=267).

Jake flagged blunt metal strips cutting through the frame. The working Delta removes nine strips per bank and the three feet under the seventh port strip. Its broad branches and round station spars match the earlier model. The slate floor already carries the fine bronze seams seen in the overhead drawing. Delta 266 remains available from the same camera. Glacier stays at study 266. [Rotate the repaired courtyard](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=courtyard-floors&view=working) · [Matched views and reopened files](../../Docs/Testing/research-battleship-delta-courtyard-cleanup.json).

## Round 266 retained the repaired exterior finishes

Jake asked for better textures and a search for stray geometry across rotations. Keep Delta’s 28 belly plates on the continuous underside, with separate supports for the passenger windows and the loose courtyard rib. Keep Glacier’s existing arch profile with a continuous inner frame. Use the closed starboard side of the drawing for Glacier’s silver and blue plating. The painted doorway, domes, bridge levels and engine fits still pass. Both exteriors remain local. [Rotating models, reference drawings and verification](../../Docs/Testing/research-battleship-hull-surface-review.json).

## Round 265 retained both instrument decks

Jake delegated local iteration until a satisfactory stopping point. Delta’s two occupied bridge levels now match the port drawing at all four check columns. Separate pedestals seat the existing dish yoke and both nearby instruments. The reflector keeps its earlier pose. Turning its face toward port worsened the painted rim in the best port-facing trial. Glacier keeps the plated survey gallery and three ceramic panel domes. The selected central cap improved the painting, plan and port outline against study 264. Its port position still differs from the drawing. Keep the earlier hull widths, outlet locations and doorway clearances. [Selected models, independent marks and alternatives](../../Docs/Testing/research-battleship-dorsal-instruments.json).

## Round 264 retained the stern outlet fit

Jake delegated further local iteration and asked whether new research would improve the match. The working pair uses the existing drawings. Delta’s two banks move outward at their ends. Glacier’s seven outlets keep their mounting joints and seat in a curved aft bulkhead. Centers set aside for inspection improved independently on both ships. The separate stern and overhead drawings still disagree on Delta’s width at matched vertical engine spacing. Keep the overhead width until a common-scale view resolves that difference. A general technique search can wait. This was a local art choice under Jake’s delegation. [Matched artwork, earlier models and checks](../../Docs/Testing/research-battleship-stern-outlets.json).

## Round 263 retained both local lower-hull studies

Jake delegated further local art decisions until both ships matched their drawings well enough to stop. Delta keeps the broad overhead station layout. Its bearings and three inhabited side decks account for more of the port and lower stern drawings. The overall stern beam remains 61.6% of the separate rear drawing. Glacier keeps its shorter blade, bridge sockets and painted doorway. The selected stern assembly shortens the horizontal reach of the keel. Sixteen cassettes form the steps beneath the outlets, and solid armor courses follow the belly. Earlier long keel shapes closed parts of the doorway. Both earlier editable models remain available. [Working models, comparisons and checks](../../Docs/Testing/research-battleship-lower-hulls.json).

## Round 262 continued both local studies

Jake liked the round 261 pair and asked how much further it could improve. Delta now has 44 seated spars across twelve station rims, traced relative to their roofs in the overhead drawing. All ten bow contacts survive. At matched outlet spacing, the stern spans 61.6% of its drawing, up from 59.7%. Keep the overhead roof layout. Glacier’s narrower middle bridge doubles clear stern samples from 20 to 40 of 84, with 58 of 59 painted doorway samples intact. Three overhead crossing checks move at most 0.36 pixels. Both bridges carry framed glazing taken from the stern drawing. Keep 261 available from each viewer. Remaining exterior priorities are Delta’s support structure beneath the station rims and Glacier’s lower stern plating. [Local models and reopened checks](../../Docs/Testing/research-battleship-stern-detail.json).

## Round 261 paired exterior studies

Jake delegated routine local art choices for both ships until they matched their paintings at ship scale. Round 261 is the local exterior art reference for both ships. Delta’s four long casings now converge into six round outlets. Its overhead roof layout takes precedence where the painted row or the stern beam differs. Glacier gained low observation galleries and layered port armor. Its 27° arch, original blade, raised crossing and hanging bow fitting retain their reviewed positions. The earlier editable studies and provider exports remain available. [Rotatable models, comparisons and measurements](../../Docs/Testing/research-battleship-paired-hulls.json).

## Round 260 continued Delta’s local foredeck study

Jake answered the round 259 ship question in chat, “Okay, keep going. Do do whatever you recommend.” Delta 260 keeps the port fitting in place and adds twelve framed brass inserts to the first port roof. The overhead drawing supplied their positions. Brass is an art interpretation of the gold marks. Eleven fitting positions were tested with all ten original deck contacts. Moving the housing 12 m forward improved its spacing to the painted roof and worsened its spacing in the side drawing. Delta 260 is the local starting point for subsequent foredeck art. Delta 240 remains available for comparison and Delta 223 remains the separate editable review model. [Local study, source artwork and checks](../../Docs/Testing/research-battleship-delta-port-roof.json) · [Rotate Delta 260](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=port-roof).

## Round 259 resolved the lower stern view

The proposed midship trim would still leave hull across all 105 marked sightlines farther forward. At 3.5° above level, all 105 show sky with the selected ship. The six independent outline checks favor this raised viewpoint. Glacier 256 keeps its original blade and approved crossing. The crossing preserves more sky beneath the painted doorway and leaves a narrower gap between the stern bridges. Round 259 recommends moving to Delta 240’s port fitting and nearby roof with all ten mounting contacts. The next ship awaits Jake’s choice. [Camera comparison, render checks and both crossings](../../Docs/Testing/research-battleship-glacier-stern-view.json).

## Round 258 compared two port blade profiles

Jake asked to keep going after selecting Glacier 256. The local lowering test opens the port gap but gives the blade a hooked outline in the painting. The inward test preserves that outline and introduces a deep notch in plan. Both remain local comparisons. The working ship keeps the selected raised crossing and original blade. [Review and measured results](../../Docs/Testing/research-battleship-glacier-port-blade.json).

## Round 257 adopted Glacier’s raised middle crossing

Jake answered the round 256 adoption question in chat with “Sounds good. Proceed.” Use the reviewed Glacier 256 scene and export for future ship art. Both files matched their review hashes. Glacier 252 preserves the earlier straight span for comparison. [Working Blender scene](../../Assets/ShipConcepts/glacier-middle-crossing-r256/glacier-tongue/glacier-middle-crossing.blend) · [Working exchange model](../../Assets/ShipConcepts/glacier-middle-crossing-r256/glacier-tongue/glacier-middle-crossing.glb) · [Round 256 measurements](../../Docs/Testing/research-battleship-glacier-middle-crossing.json) · [Rotate the working Glacier](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=middle-crossing).

## Round 256 tested Glacier’s middle crossing

Jake approved the local trial in chat with “Yes, proceed.” Raising the middle span opened 45 of the 46 blocked sky marks beneath the painted doorway. Both ends still meet their original mounts. The outer blade still covers the marked gap from port. From stern, the span bends down about 50° near the blade. Glacier 252 keeps its straight crossing pending Jake’s choice. [Matched views and measurements](../../Docs/Testing/research-battleship-glacier-middle-crossing.json) · [Rotate the trial](http://127.0.0.1:8953/hull-review.html?ship=glacier-tongue&round=216&reference=middle-crossing).

## Round 255 compared the whole Glacier

Jake answered the whole-ship comparison question in chat, “Okay, proceed.” The review used Glacier 216 and the selected round 252 model. Both show the same obstruction beneath the lit passage. The middle crossing covers 46 of 59 marked sky pixels in the painting. The outer blade covers all 69 marked pixels from port. A local trial of the middle crossing awaits Jake’s choice. Glacier 252 remains the working ship. [Matched views and readings](../../Docs/Testing/research-battleship-glacier-whole-review.json).

## Round 253 adopted Glacier’s hanging bow fitting

Jake chose “Use the bow fitting” in the round 252 report. The reviewed version with the collar across the hull is now the working Glacier. It includes the seven larger stern outlets, the 27° arch and Glacier 216’s original port blade. [Jake’s report reply](inbox/20261129T041449Z.json) · [Working Blender scene](../../Assets/ShipConcepts/glacier-bow-fitting-r252/glacier-tongue/glacier-bow-saddle.blend) · [Working exchange model](../../Assets/ShipConcepts/glacier-bow-fitting-r252/glacier-tongue/glacier-bow-saddle.glb) · [Bow measurements](../../Docs/Testing/research-battleship-glacier-bow-fitting.json).

## Round 252 tested Glacier’s hanging bow fitting

Jake answered the round 251 trial question in chat, “Sounds good. Proceed.” The local trial adds a stepped housing beneath the bow. Its collar reaches both hull sides so the shoulder shows from starboard. Round 252 asks whether to adopt the fitting. Glacier 249 with the larger stern faces remains the working model pending that choice. [Trial Blender scene](../../Assets/ShipConcepts/glacier-bow-fitting-r252/glacier-tongue/glacier-bow-saddle.blend) · [Three-view measurements](../../Docs/Testing/research-battleship-glacier-bow-fitting.json).

## Round 250 adopted Glacier’s larger outlet faces

Jake chose “Use the larger faces” in the round 249 report. The working Glacier now uses the reviewed 15% larger faces on all seven original mounts. It carries the 27° survey arch and Glacier 216’s original port blade. [Jake’s report reply](inbox/20261129T032708Z.json) · [Working Blender scene](../../Assets/ShipConcepts/glacier-stern-size-r249/glacier-tongue/glacier-stern-115.blend) · [Working exchange model](../../Assets/ShipConcepts/glacier-stern-size-r249/glacier-tongue/glacier-stern-115.glb) · [Measured clearances](../../Docs/Testing/research-battleship-glacier-stern-size.json).

## Round 249 tested larger Glacier outlet faces

Jake answered the round 248 size-test question in chat, “Okay, proceed. Sounds good. Go ahead.” The local trial widened the seven faces by 15% on their existing mounts. Glacier 246 remains the working model pending Jake’s choice on adopting the trial. [Actual rim and housing clearances](../../Docs/Testing/research-battleship-glacier-stern-size.json).

## Round 247 approved Glacier’s stern collars

Jake answered the round 246 collar question in chat, “go with your recommendation.” The version with seven stern collars is the working Glacier for future art passes. It includes the 27° survey arch and Glacier 216’s port blade. [Working Blender scene](../../Assets/ShipConcepts/glacier-stern-r246/glacier-tongue/glacier-stern.blend) · [Working exchange model](../../Assets/ShipConcepts/glacier-stern-r246/glacier-tongue/glacier-stern.glb) · [Round 246 measurements](../../Docs/Testing/research-battleship-glacier-stern-collars.json).

## Round 246 continued Glacier

Jake said “Proceed.” after selecting the 27° arch and original blade. The artist chose the seven stern outlets for this local pass. The new collars await Jake’s visual choice. [Study and comparison](../../Docs/Testing/research-battleship-glacier-stern-collars.json).

## Round 245 selected Glacier’s working model

Jake answered in chat, “Go with your recommendation.” The round 244 question asked whether to keep the 27° arch with Glacier 216’s blade as the working study. Use that saved scene for the next Glacier art pass. The longer blade remains a comparison. [Selected Blender scene](../../Assets/ShipConcepts/glacier-arch-r244/glacier-tongue/glacier-arch-only.blend) · [Selected exchange model](../../Assets/ShipConcepts/glacier-arch-r244/glacier-tongue/glacier-arch-only.glb) · [Round 244 measurements](../../Docs/Testing/research-battleship-glacier-diagonal-arch.json).

## Round 244 tested Glacier locally

Jake chose the local Glacier review in chat. The 27° arch and longer blade are study options. Jake has not selected a replacement for editable Glacier 216. The earlier sheet, Tripo and Git approvals are spent. [Measured comparison](../../Docs/Testing/research-battleship-glacier-diagonal-arch.json).

## Round 243 saved the Glacier study

Jake requested the new-session wrap after the scan. The study and viewer source reached the main branch. A local Blender trial of the diagonal arch awaits his choice. The supplied model and editable hull stay on the workstation. [Verified study push](../../Docs/Testing/research-battleship-glacier-review-publication.json).

## Round 242 studied the supplied Glacier Tongue export

Jake requested inspection only. The survey arch and seven stern collars are the strongest candidates for a later detail pass. Port, stern and overhead views distinguish useful shapes from conflicting placement. The two editable models and playable hulls keep their existing status. [Source, comparisons and limits](../../Docs/Testing/research-battleship-manual-tripo-glacier.json).

## Round 241 closed the foredeck session

After rotating study 240, Jake said it was “looking good” and requested the session wrap, commit and push. The study remains separate from editable Delta 223 and playable Windows 172. The next art comparison concerns the port fitting, cabin and nearby painted roof. [Verified study push](../../Docs/Testing/research-battleship-delta-foredeck-publication.json).

## Round 240 carried out the Blender pass

Jake approved proceeding with the comparison in chat. The new local Delta study builds on 235. It adjusts the upper bow housings, the lower ring of the first port platform and its adjacent walkway. The cabin ribs, doorway and six outer collars were checked individually. The port fitting’s fore-aft placement remains open. [Measurements](../../Docs/Testing/research-battleship-delta-tripo-foredeck.json) · [Rotate study 240](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=tripo-foredeck).

## Round 202 wrap request from chat

Jake requested a session wrap, commit and push before compaction. It covered the Aquila ship-art work and its reusable Asset Pipeline tools through round 201. Art files and saves stay in their project folders. Further ship changes await direction. [Verified pushes and saved checks](../../Docs/Testing/research-battleship-reference-publication.json).

## Round 201 direction from chat

Jake asked to save “techniques that catch things and that fix things” in Asset Pipeline before continuing the ships. The pipeline now has a general reference-image workflow, a reusable Blender checker and a separate equipment-case example. [Pipeline guide](<D:/OtherProjects/asset-pipeline/knowledge/reference-shape-review.md>) · [Verification](../../Docs/Testing/research-battleship-reference-workflow.json).

## Round 200 direction from chat

Jake identified missing shapes on top of the ships. The aim includes developing a reproducible process for matching reference art. Continue comparing individual parts, the gaps around them, overhead placement and side profiles. Further technique research is welcome when a comparison exposes a gap. The local review tests a calibrated lens and physical geometry. Both models still await review before gameplay integration. [Roof comparisons and trials](../../Docs/Testing/research-battleship-upper-works.json).

## Round 198 direction from chat

The owner liked the round 197 work and asked to continue. The local Blender review covers Glacier’s lower armor above the docking hall and Delta’s stern drive housings. The modeling choice retains twelve drives across three rows. The plan supports four columns and the stern supports two. The owner’s reference review still precedes any playable replacement. [Models and comparisons](../../Docs/Testing/research-battleship-bay-armor-and-drives.json).

## Round 197 direction from chat

The owner said round 196 was “looking good” and asked to continue. The new local studies cover Glacier’s illuminated port entrance and Delta’s exterior window belts. The original gallery controls their placement where the side sheets disagree. [Models, tests and limits](../../Docs/Testing/research-battleship-docking-and-windows.json).

## Round 196 direction from chat

The owner said the round 195 studies were “looking good” and asked to keep going. This pass covers Glacier’s forward landings and Delta’s observatory footprint in the local ship review. [Selected exteriors and limits](../../Docs/Testing/research-battleship-landings-and-cabin.json).

## Round 195 direction from chat

The owner said round 194 was “looking good” and asked to keep going. The local review covers Glacier’s forward armor and Delta’s bow observatory. The sheets and original paintings remain the comparison references. [Selected studies and measurements](../../Docs/Testing/research-battleship-forward-armor-and-observatory.json).

## Round 194 direction from chat

The owner said the round 193 studies were “looking pretty good” and asked to proceed. This pass tested Glacier’s blade materials and Delta’s courtyard finishes on those meshes. The review compares both ships with their reference art before any playable replacement. [Surface studies and checks](../../Docs/Testing/research-battleship-feature-finishes.json).

## Round 193 direction from chat

The owner said the round 192 exteriors were “looking good” and asked to keep going. This pass refines Glacier’s blade and Delta’s deck branches for another local comparison. [Selected models and checks](../../Docs/Testing/research-battleship-blade-and-courtyards.json).

## Round 192 direction from chat

The owner approved building fresh exterior studies. Save the successful steps and scripts needed for another session to repeat the character-sheet-to-Blender flow on another asset. Asset Pipeline owns the reusable method. [Pipeline guide and replay](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md#build-an-exterior-from-two-checked-views>) · [Completed Blender studies](../../Docs/Testing/research-battleship-sheet-blockouts.json).

## Round 191 feedback from chat

The owner said the character sheets “look really good” and asked to save the process in Asset Pipeline for other assets, including the 4K Max setting. The owner asked whether starting over in Blender would be smarter. A fresh exterior study for Glacier Tongue first is the modeling recommendation. [Reusable workflow](<D:/OtherProjects/asset-pipeline/knowledge/asset-turnaround-sheets.md>) · [Evidence and recommendation](../../Docs/Testing/research-battleship-turnaround-workflow.json).

## Round 190 approval from chat

The owner chose “Max quality · 24 credits total” for two 4K GPT Image 2.6 Sunburst sheets. One generation per ship, using its original painting. [Two-sheet production and review](../../Docs/Testing/research-battleship-turnarounds.json).

## Round 189 direction from chat

The owner wants all six straight exterior views of a selected ship on one large sheet, generated together from its original painting. The first two candidates are Delta Tree and Glacier Tongue. The previous pack remains available for interior and detail work. The report requests a new two-sheet budget. [Turnaround briefs and account quotes](../../Docs/Plans/ShipHulls/turnaround-sheets.json).

## Round 187 direction from chat

The owner sees improvement with each iteration and wants the work to continue without having to list every discrepancy. Improve the local ship geometry and the reusable process for matching pictures in Blender. Use the full set of reference images and identify remaining differences independently. The original concepts and separate views inform the same design. The owner still reviews replacements before the Windows game uses them. [Reference galleries and current exteriors](../../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review).

## Round 186 direction from chat

> Okay, keep going. I will say don't don't feel like you can't change something if you need to make a big change to get it to match. Like, you know, the point here is to keep iterating and keep getting closer, keep trying to match, you know.

Larger changes to the local ship studies are within scope. The owner will compare the revised exteriors with the original designs before choosing an in-game replacement. [Round 186 studies](../../Docs/Plans/ShipHulls/README.md#rebuilt-exteriors-for-review).

## Round 184 response and round 185 direction

Delta Tree’s stern and Glacier Tongue’s dock each received the answer “Yes, closer”. The two Delta attachments match the stern and whole-ship comparisons from that round. [Submitted answers](inbox/20261126T015539Z.json).

The owner added in chat:

> It's closer and it's improvements, but as long as we can keep going and as long as you can keep finding better ways to match up and make sure things are matching and make improvements and iterate, right? Let's just keep going.

Continue local Blender comparisons and keep successful scripts in Asset Pipeline. The owner reviews revised exteriors against their artwork before replacement in the game. [Current checkpoint](../../Docs/Handoffs/HANDOFF_2026-11-15_game-direction.md).
