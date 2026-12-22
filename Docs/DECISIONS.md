# Decisions

- 2026-11-14 [J]: Adopt Production Tools' shared session knowledge, owned-work commit rules, three-account Claude memory,
  Codex setup, private asset storage and four shared applications. Owner approved the complete proposed setup and additions.
- 2026-11-14 [J]: Project records are the shared source of truth. Session wrap saves context;
  explicit newsession additionally commits and pushes only owned work. Installing the skill does not invoke it.
- 2026-11-14 [J]: Repair legacy backup privacy, exclude secrets, retain existing assets and separate private backups from website deployment.
- 2026-11-14 [M]: Source-native SVG templates require an Aquila-specific guard. Existing embedded-image and favicon exceptions
  are pinned to exact hashes; this setup does not rewrite game UI or published Git history.
- 2026-11-15 [J]: Owner explicitly requested session wrap, commit and push of this session's complete setup work.
  Site changes are the next discussion; no specific site edit or deployment was requested yet.
- 2026-11-15 [J]: Discuss remaking the website and game around endless exploration, with smaller craft for planet visits.
  Three.js is tentative; camera, flight model and website look remain open. No implementation or deployment decision yet.
- 2026-11-15 [J]: Ships move freely above and below other ships. This supersedes the proposed planar-flight default.
  Camera, roll controls, flight realism and implementation scope remain open; no deployment authority added.
- 2026-11-15 [J]: Default flight camera follows behind the ship. Real report submission:
  `reports/game-direction/inbox/20261115T015927Z.json`, question `aquila-direction-r2-camera`, value `chase`.
  Camera tuning and optional views remain open. This selection does not start implementation or authorize deployment.
  The 2026-11-22 native RTS decision below supersedes this default and retains chase as an optional view.
- 2026-11-22 [J]: The native game's main camera observes space independently of the automated flagship. Clicking a ship follows it. Resolute's first-person bridge and menu orders remain available. [Observer decision](../knowledge/interface-direction.md#native-observer-decision-2026-11-22).
- 2026-11-22 [J]: Relaxed exploration is the purpose of the voyage. The player chooses routes, provisions and improvements aboard Resolute. Ship capabilities open new regions and leave time to observe them. The owner proposed self-developing human settlements as a further reason to explore and revisit worlds. [Exploration direction and proposal](../knowledge/game-direction.md#quiet-exploration-aboard-resolute).
- 2026-11-22 [J]: The owner revised the player's role to managing a growing fleet and multiple civilizations. The inhabited homeworld built Resolute and can build more ships while it explores. Switching focus lets the player see a ship's progress or use a planet's capabilities. Discovery, resources and terraforming support further expansion. [Homeworld and fleet exploration](../knowledge/game-direction.md#homeworld-and-fleet-exploration).
- 2026-11-22 [J]: Civilization building spans star systems in real time. In the owner's comparison, settled worlds play the role of cities and individual ships are RTS units. Travel and construction continue while the player visits either. [Game direction](../knowledge/game-direction.md#homeworld-and-fleet-exploration).
- 2026-11-22 [J]: The player faces one computer opponent. Each side explores to find and eliminate the other. Both can settle more worlds over time, making either side harder to eliminate. The exact defeat rule remains open. [Rival civilization](../knowledge/game-direction.md#one-computer-rival).
- 2026-11-22 [J]: A destroyed ship is lost from the fleet. Resolute can be lost too. The player builds more ships to replace losses and keep expeditions going. [Ship loss and replacement](../knowledge/game-direction.md#ship-loss-and-replacement).
- 2026-11-22 [J]: A new game starts a standalone, real-time match. Both sides choose how to expand and fight until one wins. The owner ruled out a story campaign. [Match format](../knowledge/game-direction.md#standalone-matches).
- 2026-11-22 [J]: At startup, start a fresh run or resume from a save point within a run. Starting over is available after a loss or by choice. The owner suggested a different generated universe each time. [New runs and save points](../knowledge/game-direction.md#starting-and-resuming-a-run).
- 2026-11-22 [J]: Add Combat Simulator alongside Play Match. Open a small arena directly to try every ship and compatible loadout, practice combat, and see how to acquire gear. Players and developers use the same combat rules as matches. Trials leave match saves untouched. Confirmed in chat. [Mode design and proposed first duel](../knowledge/game-direction.md#combat-simulator).
- 2026-11-22 [J]: Proceed with the first Windows simulator duel. Use Resolute and Sentinel, compare standard and piercing rounds, and reset both ships between attempts. [Windows controls](../native/Aquila/README.md#combat-simulator-on-windows).
- 2026-11-22 [J]: A round shield appears when struck and fades between hits. Show the impact where it lands on the shield or hull. A defeated ship ends in a large explosion. [Combat feedback](../knowledge/combat-design.md#native-combat-feedback).
- 2026-11-22 [J]: Show each arena ship’s equipment and let the player fit both sides. A charged shield stays faint between hits and brightens at contact. Fit a smooth oval to the hull’s three dimensions. Equal dimensions give a sphere. This refines the earlier shield visibility decision. [Arena fitting](../knowledge/game-direction.md#fitting-both-sides) and [shield display](../knowledge/combat-design.md#native-combat-feedback).
- 2026-11-22 [J]: Try a shield made from the ship’s own mesh, scaled uniformly a little larger. The arena comparison uses 108% as a trial value. The final shield style is open. [Shield trial](../knowledge/combat-design.md#native-combat-feedback).
- 2026-11-22 [J]: Use the observer’s own position as the pivot for free look. Selecting a ship keeps the ship-centered orbit. [Observer controls](../knowledge/interface-direction.md#native-observer-decision-2026-11-22).
- 2026-11-23 [J]: Fly the free camera in the direction it faces, including its upward or downward pitch. [Windows controls](../native/Aquila/README.md#play).
- 2026-11-23 [J]: Fit ships by clicking their physical mounting points. Up to 30 positions remain selectable regardless of owned turret count. An optional chip lets an ordinary gun target incoming projectiles. [Fitting and defense](../knowledge/combat-design.md#native-combat-feedback).
- 2026-11-23 [J] Add a shield-bypassing bullet to the Combat Simulator. After either ship explodes, the survivor’s interceptors must still engage incoming rounds. The lab calls the ammunition **Phase**. [Combat rules](../knowledge/combat-design.md#native-combat-feedback).
- 2026-11-23 [J] Choose turrets from distinct models hovering in space. Each turns in place. Clicking a model and then a hull port installs it immediately. [Windows turret fitting](../knowledge/interface-direction.md#windows-turret-fitting).
- 2026-11-15 [J]: Inspect Robinhood's 3D application with transparent glass-like UI as the reference for Aquila's interface discussion.
  Source review confirms the existing scene/overlay pattern; the complete reference website is still proposed.
  Aquila layout and styling remain discussion scope, with no implementation or deployment authority added.
- 2026-11-15 [J]: "Yep, let's do that" accepts the shared universe with glass overlays, fleet view and chase-camera flight.
  Proceed with the local website/game remake. This does not authorize deployment, commit, push, asset transfer or paid generation.
- 2026-11-15 [M]: First playable slice retains Angular and adds pinned Three.js 0.186.0 with matching types.
  Procedural art, bounded sector streaming, local saves and a separate shuttle surface view are implemented for review.
  Details and limitations: `knowledge/architecture.md`; proof: `Docs/Testing/universe-verification.json`.

- 2026-11-15 [J]: Push all box-like UI toward almost invisible glass; strengthen text, improve ship/planet surfaces,
  and make right mouse input a game control on the canvas. Right-drag steering is the local implementation choice.
  No publication, paid generation or transfer authority added.
- 2026-11-15 [J]: "Yeah, let's go ahead and do that. Do do all your recommendations."
  Approves local scale and browser-performance implementation following report rounds 8–9: larger proportions, nearby terrain,
  practical cruise, bounded resources, quality budgets and approach/descent measurements. Publication and spend remain separate.
  Physical target-device benchmarking remains outstanding because only this desktop is available.
- 2026-11-15 [J]: Existing small space ships become shuttles in the design. Main vessel should be a giant research battleship:
  home, research platform, carrier and armed combat ship. Owner wants walkable interiors and working bridge consoles,
  with first-person bridge combat and external third-person control of the same ship.
  This turn asks feasibility; a compact bridge/hangar prototype is proposed, not implemented. No publication or spend authority added.
- 2026-11-15 [J]: Interior rooms may be separate spaces without exact hull fit. Battleship should evoke Battlestar-scale carrier mass,
  with an original design and approximate relative dimensions of 200× length, 75× width and 30–50× height versus current craft.
  Plan bridge, engineering, hangars, personal quarters with live space views, crew sorties, ship guns and visible shield impacts.
  These are future design requirements; crew and the full feature set are explicitly deferred. No game changes requested this turn.
- 2026-11-15 [J]: "Okay, yeah, that sounds like a good plan." Accepts the staged battleship plan from report round 13.
  Proceed locally with its first milestone: rough exterior, shuttle comparison, handling, hangar approaches and planetary clearance.
  Walkable interiors, crew and combat remain later stages. No commit, push, deployment, transfer or paid generation authority added.
- 2026-11-15 [M]: First exterior uses the working name Resolute and Peregrine as its reference shuttle.
  Provisional dimensions: 13,600 × 4,800 × 640 metres, or 200× length, 75× width and 40× height.
  These implementation choices remain reviewable; they are not owner approval of a final name or physical size.
- 2026-11-15 [J]: Hold right mouse to orbit around the ship; release to return behind it. Left mouse remains steering.
  Double Resolute's height while keeping width and length. Current dimensions become 13,600 × 4,800 × 1,280 metres.
  This supersedes the initial 640 m height and 40× reference ratio. No publication or paid generation authority added.
- 2026-11-15 [J]: Owner confirms the current camera controls and taller hull work and likes the result.
  Asks what to work on next. Recommend the planned bridge, helm, passage and hangar launch/return loop.
  This turn records acceptance and the recommendation; no interior implementation, publication or spend occurred.
- 2026-11-15 [J]: "Yes, let's do that. Proceed." Authorizes the proposed local bridge, helm, passage and hangar loop.
  Walk aboard, command the same battleship, launch Peregrine, return and resume command. Separate room geometry and guided return are accepted scope.
  Crew, combat, engineering and quarters remain later work. No publication, transfer or paid generation authority added.
- 2026-11-15 [J]: "Yep, that all sounds great. Let's do it." Authorizes round 20's local practice battle:
  tactical console, target lock, one gun, return fire with visible shield/hull hits, shared bridge/exterior state and reset.
  Crew, research, engineering, quarters and richer art remain later work. No publication, transfer or paid generation authority added.
- 2026-11-15 [J]: Owner clarifies that all weapons acquire, aim and fire automatically. Players may change operating modes at consoles.
  This supersedes manual target-lock and trigger controls from the first practice implementation. Local modes are Automatic and Hold fire.
  Weapon simulation continues while walking aboard; no aiming or individual-shot input is required. Publication and spend remain unauthorized.
- 2026-11-15 [J]: "Yeah, that's that's how we want it." Confirms automated weapons and console modes as the intended design.
  Owner requests discussion of weapon behavior and combat rules for a combat-heavy game. This authorizes design discussion, not new gameplay implementation.
  Weapon families, costs, counters, shield rules and battle pace remain draft proposals in knowledge/combat-design.md.
- 2026-11-15 [J]: Owner chooses deliberate battles with readable projectile travel and fast, explosive impact feedback.
  All ordinary available weapons should be projectiles. Remove hitscan/effectively instantaneous long-range attacks from the current design.
  Keep those weapons only as future exceptionally rare equipment with large cooldowns; this supersedes the proposed ordinary beam family.
  The starter battleship is capable but begins at its lowest combat level, with one simple shield and basic kinetic weapons.
  Progression can add shield capacity/sustain/types/layers or replace shields with special armor, including reactive armor.
  Guided weapons can lose tracking through countermeasures.
  Turrets occupy finite physical mounts and have individual upgrades. Examples: two starter turrets and around thirty mature-ship turrets.
  Neither the final cap nor a year-long unlock schedule is fixed. Exact guidance, defense, balance and acquisition rules remain open.
  This turn records discussion; the running prototype's instant pulse remains pending replacement. No new runtime or publication work performed.
- 2026-11-15 [J]: Owner accepts the proposed weapon families as direction. Every weapon, including starter guns, must visibly fire cinematically.
  Autocannons should show a traveling stream of bullets/tracers; representative visible rounds are acceptable when performance requires them.
  Weapon level can increase spectacle, but starter weapons must already be satisfying and visibly active.
  Weapon/defense compatibility must support complete protection and genuinely zero damage from unsuitable weapons.
  Exact damage mechanisms, penetration thresholds, material matchups and feedback remain design proposals. No gameplay changed this discussion.
- 2026-11-15 [J]: Owner agrees with the discussed combat vision, including cinematic visible firing and meaningful weapon/defense compatibility.
  Accepted principles: separate damage type, penetration and amount; resolve defense layers; no hidden chip damage through complete protection;
  clear blocked-hit feedback, effective automatic weapon choices when defenses are known, and unchanged combat outcomes across visual quality.
  Exact balance, effects and implementation details remain open. This is design confirmation, not a new playtest or implementation request.
- 2026-11-15 [J]: "Yes, that sounds good. Proceed" authorizes round 27's first projectile encounter: two automatic kinetic turrets,
  visible traveling rounds, one shield and clear blocked versus penetrating hits. No publication, transfer or paid generation authority added.
- 2026-11-15 [M]: Local practice now replaces both sides' instant pulses with projectile contact damage.
  Standard/piercing practice ammunition demonstrates shield depletion and armor immunity; values and unlimited practice inventory remain provisional.
  Production build, 30 model tests, six safety tests and nine focused browser groups pass; details in the projectile combat receipt.
- 2026-11-15 [J]: Owner reports "projectiles work well" and that everything in the current prototype works well.
  This confirms the preceding projectile encounter through owner playtest, without extending that acceptance to subsequent changes.
- 2026-11-15 [J]: Keep battleship controls underneath but hide them. The player specifies decisions; the battleship adjusts and navigates automatically.
  This supersedes manual capital piloting. Shuttle piloting and walking remain available.
  No publication, transfer, paid generation or research submission authority added.
- 2026-11-15 [M]: Local automatic helm supports destination approach, Hold position, Keep combat range and Withdraw.
  Practice standoff 35 km and withdrawal 85 km are provisional implementation choices, not final balance.
  Orders continue while walking and survive paused views. Launching a shuttle parks the capital; reload clears orders.
  Manual capital input is gated, with original flight controls retained for shuttles. Verification is recorded in the automatic helm receipt.
- 2026-11-15 [J]: Owner pauses gameplay work and requests session wrap, commit and push before a new discussion.
  Publish only this continuing remake session's source, tests, records and report; preserve peer work and the shared index.
  The next topic will come from the owner. No further gameplay implementation, deployment, transfer or spend is authorized by this wrap.
- 2026-11-15 [J]: Owner requests discussion of an Unreal game for Steam, Apple and Android, with a conventional game website.
  Browser prototype is the concept reference. Engine migration, release order, commercial scope and branding are not yet settled.
  Read the supplied AI-disclosure conversation and pasted studio-branding advice; recommendations and official sources are in knowledge/native-release-direction.md.
  This resumes discussion only. Gameplay implementation, deployment, spending and further publication remain unauthorized.
- 2026-11-15 [J]: Owner favors Steam and mobile launching together, with one linked account and shared saved progress.
  This is the working launch target, not a fixed date. Single-player is explicit; multiplayer is excluded from scope.
  Website direction is confirmed: no playable game; retain Three.js and the existing visual style for information, news, development logs and store links.
  Background gameplay videos are proposed. This clarifies direction without authorizing migration, backend setup, website implementation or publication.
  Cloud sync requires online account/storage access even though gameplay needs no multiplayer networking; implementation choices remain open.
- 2026-11-15 [J]: "Yes, that all sounds great. I agree with all that." Confirms the native single-player direction,
  coordinated launch target, shared profile/progress, offline local saves with later sync and preservation of conflicting save versions.
  Confirms the separate website's existing style, Three.js presentation, background gameplay videos, information, news, logs and store links.
  Owner asks to save discussion and decisions and asks for the next step. Durable records and the native foundation brief are updated.
  Provider, precise login flow, target devices, purchase rules and commercial scope remain open. No migration start or publication is authorized.
- 2026-11-15 [J]: "Let's do that" authorizes starting the native foundation. Use launcher Unreal 5.8.4, separate from DuskForge.
  Owner has Samsung Galaxy S26 Plus; no Mac or iPhone. Windows/Android feasibility proceeds; Apple build/device proof remains pending access.
  No new publication, website deployment, paid services, asset generation or transfers are authorized.
- 2026-11-15 [M]: Launcher engine verified at `C:/Program Files/Epic Games/UE_5.8`, version 5.8.4, changelist 58902052.
  Native project placed at `native/Aquila/`; build wrapper pins and verifies that installed engine. DuskForge remains unchanged.
- 2026-11-15 [J]: Owner asks to open Epic Launcher for Android target support and confirms Galaxy USB connection is available.
  Launcher was opened. Physical-device installation and testing await the connected and authorized phone.
- 2026-11-16 [M]: Windows native package, five automation groups and packaged save restoration pass.
  Android native compilation and cooked ASTC APK pass; embedded game content, signature and ZIP integrity were checked.
  Device gameplay, sustained performance, hosted saves and Apple builds remain unverified or unbuilt. Evidence: native foundation receipt.
- 2026-11-16 [J]: Owner rejects public personal-address disclosure on the game's store listing.
  Keep the home address off public store listings. Google Play publishing depends on a verified route satisfying that requirement.
  Android development and the platform target are not canceled; no account, paid address service or business structure selected.
  An LLC alone does not solve address disclosure. Alternatives and official evidence: knowledge/native-release-direction.md.
- 2026-11-16 [J]: Owner tentatively prefers a Texas LLC through Northwest and asks to retain the complete business discussion.
  [Consolidated reference](../knowledge/publishing-business.md) separates choices, evidence and unresolved checks for future sessions.
  United States-only planning and home-address privacy remain fixed. No formation, purchase or account creation authorized.
- 2026-11-16 [J], round 63: Owner checked employment and confirms no LLC conflict or employer ownership issue for outside-work creations.
  Mark both questions resolved by owner confirmation; no independent contract review claimed or repeated clearance requested.
  Owner chooses to pursue a Texas LLC plus business address. Compare Northwest, Texan Registered Agent and iPostal1 before provider/package selection.
  [Focused research request](Research/texas-llc-address-provider-selection-receipt-v1.json) targets company-address proof, Google organization enrollment and costs.
  No specific purchase, filing, account creation or outside contact executed. Game implementation remains paused.
- 2026-11-17 [J], rounds 74–75: Owner resumed the first native expedition, then explicitly accepted Windows-first development.
  Windows is the daily coding, debugging and playtest environment. Install/test on Galaxy occasionally, at milestones or for mobile-specific changes.
  No continuous phone connection or phone check after every change. Save and follow this workflow; continue accepted expedition validation.
  Phone installation means a development build, not Git publication or a store release. Existing publication/spend boundaries remain unchanged.
- 2026-11-17 [J], round 84: Provider selection prioritizes robust, stable, proven service and a stronger track record over price.
  Owner will pay more for demonstrably better service. No numeric budget, selected provider/package or purchase authority inferred.
  [Current comparison](../knowledge/publishing-business.md#quality-before-price-round-84) supersedes the earlier cost-led ranking.
- 2026-11-17 [J], round 90. Keep the home address off public store listings first. Among eligible plans, dependable handling of important letters outranks unlimited scans. [Owner-confirmed priorities](../knowledge/publishing-business.md#owner-facts-and-current-choices).
- 2026-11-17 [J], rounds 86–87: Explicit newsession authorizes this continuing session’s wrap, commit and push.
  Native work, research records and knowledge published in `64a1b619989a0d7c8674fa5014972b9b0abd23f0`; final receipt records the remote check.
  Publication authority is consumed. Returned quality research remains unread; the next session reads, reports status and waits.
- 2026-11-18 [J], round 100. Owner deferred the D&B representative conversation to work on other things. No retry date.
  Resume only when the owner asks about D&B again. The exact question and transcript location are in the [chat receipt](Research/dnb-google-play-address-chat-v1.json).
- 2026-11-18 [J], round 102: Owner found the enlarged controls too big on desktop. Size the Windows HUD for mouse use.
  Keep the larger Galaxy menus the owner accepted for touch.

- 2026-11-23 [J], round 134. Choose armor and shield equipment from models floating around the ship. Each armor finish appears on the hull. A shield enhancement restores full charge once after depletion.
- 2026-11-23 [M], round 134. The Windows simulator calls the enhancement **Reserve Capacitor**. The hit that breaks the first bank can use part of the second. Phase damage bypasses both. [Combat rules](../knowledge/combat-design.md#native-combat-feedback).

- 2026-11-23 [J], round 135. Owner accepted defense fitting. Hovering or selecting a turret should repeatedly demonstrate its current rounds against a shielded, reinforced target. A short description emerges toward the screen edge and pauses one second before repeating.
- 2026-11-23 [J], round 136. Choose Standard, Piercing and Phase by their 3D models where ammunition is selected below the fitting hull. [Windows fitting controls](../native/Aquila/README.md#combat-simulator-on-windows).
- 2026-11-23 [J], round 137. Give either simulator ship a way to clear its entire configuration and rebuild from scratch. [Fitting controls](../native/Aquila/README.md#combat-simulator-on-windows).
- 2026-11-23 [J], round 138. Clear all equipment immediately when pressed in Configure ship, regardless of the duel’s state. Cancel exits fitting and keeps the change. Starting a duel is a separate action. [Windows fitting checks](Testing/native-live-fitting.json).
- 2026-11-23 [J], round 140. Discuss replacement designs for both ships with the owner first. Include walkable interiors from the outset. The owner wants new silhouettes and dislikes the square first studies. [Ship design discussion](Plans/ShipHulls/README.md).
- 2026-11-23 [J], round 141. Most large ships, explicitly Resolute and Sentinel, are built in space and stay there. They never enter an atmosphere. Their silhouettes are free of aerodynamic requirements. [Space-built ships](Plans/ShipHulls/README.md#ships-built-in-space).
- 2026-11-23 [J], round 143. Use GPT Image 2.6 Sunburst at 1K low quality for the current ship concept trial. The larger collection’s count and budget remain open. [Three Sunburst concepts](Plans/ShipHulls/README.md#three-sunburst-concepts).
- 2026-11-23 [J], round 144. The owner selected 60 concepts total, including the three completed Sunburst trials. The report submission authorized 57 more at 1K low quality, capped at 42.75 additional credits. [Collection and approval](Plans/ShipHulls/README.md#the-60-ship-collection).
- 2026-11-24 [J], round 145. The owner kept all 60 ship concepts. Many can serve as research battleships, including hulls with city-like inhabited decks. Individual ship assignments remain open. [Research battleships](Plans/ShipHulls/README.md#research-battleships).
- 2026-11-24 [J], round 146. All 60 are obtainable research battleships and keep their generated names. Start with one. Discovery while exploring and research are two unlock routes. Other routes and the starter remain open. Delta Tree (58) and Glacier Tongue (41) are the first Asset Pipeline pair. Retire the two prototype names. [Roster and model studies](Plans/ShipHulls/README.md#the-first-two-model-studies).
- 2026-11-24 [J], round 147. Asset Pipeline textures Delta Tree and Glacier Tongue and assigns materials to the exterior models. [Verified models and maps](Testing/research-battleship-materials.json).
- 2026-11-24 [J], round 149. Prepare as many useful modeling references as each selected ship needs, starting with Delta Tree and Glacier Tongue. The proposed views and prompts are in the [modeling brief](Plans/ShipHulls/ModelingReferences.md).
- 2026-11-24 [J], round 157. The owner selected **1,280 m** as Glacier Tongue’s design length and approved the **142 × 180 m** landing pad. The 640 m hull is available for comparison in the boarding test. [Submitted size choice](../reports/game-direction/inbox/20261124T235647Z.json) and [playable dimensions](Testing/native-glacier-pad.json).
- 2026-11-24 [J], round 160. The owner selected **1,280 m** bow to stern as Delta Tree’s design length after the boarding test. [Submitted size choice](../reports/game-direction/inbox/20261125T012507Z.json) and [ship plan](Plans/ShipHulls/README.md#delta-tree-boarding-scale).
- 2026-11-24 [J], round 162. Build Delta Tree’s command lift and walkable bridge for the Windows boarding test. One station fires a fitted cannon at a shielded drone. The exterior view shows the same hit. [Submitted bridge choice](../reports/game-direction/inbox/20261125T023749Z.json).
- 2026-11-24 [J], round 164. A visitor watches combat through the command center windows. The ship handles targeting and firing. Reserve direct weapon controls for explicitly selected special scenarios. This supersedes the ordinary station interaction from round 162. [Boarding design](../native/Aquila/README.md#delta-tree-command-bridge).
- 2026-11-25 [J], round 168. Use the approved Delta Tree and Glacier Tongue hulls throughout the duel. Place fitted guns against the decks of those ships. [Playtest](Testing/native-duel-hulls.json).
- 2026-11-25 [J], round 169. During a simulator duel, the visitor can jump between Delta Tree’s bridge and Glacier Tongue’s bridge to watch the same fight. [Two-bridge playtest](Testing/native-two-bridges.json).
- 2026-11-25 [J], round 170. Keep the bridge switch as played. The owner confirmed it works well in the Windows duel. [Playtest feedback](Testing/native-two-bridges.json).
- 2026-11-25 [J], round 172. Keep the seated gun mounts. Texture the playable Delta Tree and Glacier Tongue and apply their materials throughout the existing ships. [Owner’s mount feedback](../reports/game-direction/inbox/20261125T071845Z.json) and [playable finishes](Testing/native-ship-finishes.json).
- 2026-11-25 [J], round 173. The owner rejected the textured exterior models’ resemblance to the selected ships. Delta Tree and Glacier Tongue should match their original designs beyond outline. [Current models beside original artwork](Plans/ShipHulls/README.md#likeness-to-the-chosen-ships).
- 2026-11-25 [J], round 174. Compare separate revised exteriors with the two original paintings before changing the game. The owner made this choice in chat. Each ship awaits its own likeness review. [Models and artwork](Plans/ShipHulls/README.md#rebuilt-exteriors-for-review).
- 2026-11-25 [J], round 175. Continue refining each ship against its original. Save successful Blender scripts and techniques in Asset Pipeline so future sessions can reuse them. [Reusable workflow](<D:/OtherProjects/asset-pipeline/knowledge/blender-reference-modeling.md>).
- 2026-11-25 [J], round 176. Continue refining against the available specs and images, including Delta Tree’s stern housings and Glacier Tongue’s forward armor. The owner mentioned the character project’s Shape Match tools as an optional resource. [Exterior comparisons](Plans/ShipHulls/README.md#rebuilt-exteriors-for-review).

- 2026-11-25 [J], round 177. Both round 176 exteriors are closer. Continue iterating while specific features improve. Keep successful scripts, methods and usable examples in Asset Pipeline for future Blender work. Review against the paintings before changing the playable hulls. [Submitted ratings](../reports/game-direction/inbox/20261125T193707Z.json) · [Workflow and examples](<D:/OtherProjects/asset-pipeline/Tools/asset-pipeline/experimental/blender_reference_modeling/README.md>).

- 2026-12-12 [J], chat. Jake installed Epic Launcher 5.9 and wants Aquila on 5.9 only, including MCP and Python. Keep DuskForge's source build separate. He also requested the Tripo update from his H3.5 notes. No generation or spending approval. [Migration and checks](Handoffs/HANDOFF_2026-12-12_unreal.md).
- 2026-12-12 [J], chat. Jake approved one shared Unreal 5.9 rule. Use the existing shared instructions and Claude import. Keep the [detailed registry and editor workflow](AI/Unreal/README.md) outside startup context.
- 2026-12-12 [J], carrier round 386. Jake approved the [two-battle hangar exercise](../reports/game-direction/DECISIONS.md#round-387-tests-the-surviving-fighter) for both carriers with separate saves. Preserve the loss and damage before automatic service. Only the surviving fighter may return to battle.
- 2026-12-12 [J], Unreal round 8 and chat. Jake approved [Next duel](../reports/aquila-unreal/inbox/20261213T013026Z.json) for both Windows simulator carriers. Combat decides the losses. Save the winning wing before automatic service. Face a fresh opponent with only those fighters. Replay keeps its reset. Campaign changes and replacements remain separate.
- 2026-12-12 [J], chat after Unreal round 9. Jake liked Next duel. [Track recordings](../knowledge/storage.md#recordings) throughout Aquila. Mark videos made for his review as temporary so they can be considered for later cleanup. No deletion requested.
- 2026-12-12 [J], chat after Unreal round 11. Jake likes replacing lost fighters with parts. He proposed a [shared machine shop aboard each carrier](../knowledge/game-direction.md#onboard-machine-shop) that sends fighters to the hangar and could supply other replacements. Prototype scope still open.
- 2026-12-12 [J], [Unreal round 12](../reports/aquila-unreal/inbox/20261213T023326Z.json). Jake approved a walkable fighter shop prototype for both Windows simulator carriers. One set of parts per carrier across three duels tests the tradeoff. Other jobs, campaign stock and final costs remain open.
- 2026-12-12 [J], chat after Unreal round 14. Jake approved connecting the machine shop to both carriers’ crew corridors and testing the round trip on Windows. Keep quick shop access and current costs. Other jobs and match changes remain separate.
- 2026-12-12 [J], chat after Unreal round 16. Jake approved the two-job shop trial on both Windows simulator carriers. Compare one fighter, one turret or neither from the same win. One set of parts per carrier. He wants a later [fighter and interior art discussion](../knowledge/game-direction.md#fighter-and-interior-art-review). The AI core room is optional.
- 2026-12-13 [J], [Unreal round 19 answers](../reports/aquila-unreal/inbox/20261213T072549Z.json). Recess the fittings on both fighter designs. Give each carrier’s hangar and machine shop priority over its AI core room. Jake added in chat, “We also need to make sure there's like a pilot in the ships that you can see.” Both fighters need a pilot visible from outside the cockpit. Design direction only. No art pass, generation or game launch approved.
- 2026-12-13 [J], [Unreal round 21 reply](../reports/aquila-unreal/inbox/20261213T075512Z.json). Jake approved testing seated pilots and clear canopies on separate local Blender copies of both fighters. [Round 22 tested both](Testing/native-fighter-cockpit-prototypes.json).
- 2026-12-13 [J], [Unreal round 22 reply](../reports/aquila-unreal/inbox/20261213T082002Z.json). Jake chose “Keep both designs”. Delta Tree keeps its orange suit, amber visor and fork badge. Glacier Tongue keeps its blue suit, white helmet and blade badge. The closer gallery view and game integration remain proposals.
- 2026-12-13 [J], [Unreal round 24 reply](../reports/aquila-unreal/inbox/20261213T084603Z.json) and chat. Jake chose local Blender mockups of both routes. Keep the hangar open. No doorway workshop signs, freestanding signs or hanging lettering. Put any text directly on a solid wall away from doorways. At the berth, hold a control to look at the occupied cockpit and release to restore the previous view. [Round 25](Testing/native-crew-room-study.json) used the local mockup approval. The camera choice covers design only.
- 2026-12-13 [J], [Unreal round 25 reply](../reports/aquila-unreal/inbox/20261213T092231Z.json). Jake kept both [open hangar and shop layouts](Testing/native-crew-room-study.json). Delta Tree keeps amber strips, forked ribs and paired wing supports. Glacier Tongue keeps blue seams, swept silver panels and curved wing supports. Layout choice only. No game integration approved.
- 2026-12-13 [J], [Unreal round 27 reply](../reports/aquila-unreal/inbox/20261213T093246Z.json). Jake chose both carriers with fighter details. Bring both open hangars, wall lettering, shop supports, occupied cockpits, held gallery view, canopy trim and four recessed flash locations into the local project. Keep flight paths and shop rules. Build separately with Launcher 5.9 on Windows, check both walks and all six shop choices, and record both close passes. Check both real journals before each launch. Use private copies of victories. No input injection, paid work, uploads or publication. AI core rooms remain deferred.
- 2026-12-13 [J], chat after the [round 29 tours](Testing/native-crew-playback.json). Jake said “Yeah, keep the designs and improve the camera during delivery.” Keep both carriers, hangars and pilots. The [round 30 camera change](Testing/native-delivery-camera.json) covers the automatic crossing on both carriers. The review and local checks are complete.
- 2026-12-13 [J], [Unreal round 32 reply](../reports/aquila-unreal/inbox/20261213T193128Z.json). Jake chose “Fix and retest both (my recommendation)”. Keep the gallery camera with the fighter until the visitor clears the doors. Preserve walking speed, delivery timing and designs. [Round 33](Testing/native-gallery-follow.json) completed both entry times, both crew walks and local recordings. No further launches authorized.
- 2026-12-13 [J], chat after the [Delta investigation](Testing/native-delta-hull-visibility.json). Jake accepted the recommendation to [wait for graphics in automated Windows checks](Testing/native-shop-graphics.json) while preserving normal gameplay timing. Retain an immediate real-time control. No player delay or design change.
- 2026-12-13 [J], chat and [round 37 reply](../reports/aquila-unreal/inbox/20261213T230300Z.json). Compare each fighter with its own original artwork, using the carrier review method. Check the [surfaces and silhouettes](Testing/native-fighter-surfaces.json) and [both deliveries](Testing/native-fighter-deliveries.json). Jake then approved a [second pass](../reports/aquila-unreal/inbox/20261213T233040Z.json) on [panels and glass](Testing/native-fighter-finish.json).
- 2026-12-13 [J], [round 39 reply](../reports/aquila-unreal/inbox/20261213T235857Z.json) and chat. Keep the earlier game intact. Build and test a [separate Windows copy](Testing/native-fighter-player.json). Jake then asked to see it in motion. Both [recorded flights](Testing/native-fighter-movie.json) used normal effects. Comparing the fighters with shields hidden remains open. No further work approved.
- 2026-12-14 [J], chat after Unreal round 42. Jake requested a [fighter arena](../native/Aquila/README.md#fighter-arena-on-windows) with its own start button. Isolate fighter combat first. Fighters should generally prioritize enemy fighters. A larger opponent and mixed battles are later possibilities. One against one and the two starting patterns are test choices.
- 2026-12-14 [J], chat after Unreal round 44. Jake accepted small automatic turrets alongside the forward gun, different turret types including missiles, optional belly turrets, hull armor and upgrades. Delta Tree gets wing mounts and Glacier Tongue gets front and rear mounts. He approved isolated Windows checks with both journals and both original wins protected. Arena values, shared missile supply and equipment controls are test choices.
- 2026-12-14 [J], chat after Unreal round 47. Make fighter turrets easy to see firing and let damage disable them individually. Bring the larger ships’ shield explosions and other combat feedback to fighters. Jake approved isolated Windows tests and local recording. The hull damage rule, affected area and effect timing are test choices.
- 2026-12-14 [J], chat after Unreal round 49. Jake accepted faster and wider passes, momentum through turns, rotation independent of travel, vertical crossings, sustained exchanges with longer shield ripples and lasting hull damage. He authorized isolated Windows checks and a local duel recording. The exact acceleration, timing, ranges, damage values and camera framing are arena test choices.
- 2026-12-14 [J], chat after Unreal round 50. Spectators should be able to look around from the pilot's seat, orbit either fighter with a wide zoom range and ride the firing turrets. The pilots fly automatically. Jake approved isolated Windows checks and local camera samples. Camera limits, shortcuts and behavior after damage are trial choices.
- 2026-12-14 [J], chat after Unreal round 51. Offer optional third person tracking with selection among current targets. A turret camera should follow its own aim and show the fighter it tracks. Keep cockpit look independent. Jake approved isolated Windows checks and a local sample. The arena remains one against one.
- 2026-12-14 [J], chat after Unreal round 52. Bring the fighter spectator views and tracking to the large ships. Jake approved isolated Windows checks and a local sample for both carriers. The existing walkable bridges serve as first person. Camera shortcuts, framing and which contacts appear are trial choices.
- 2026-12-17 [J], chat after Unreal round 54. Jake approved opening Aquila as needed for local tests without repeated permission requests. Continue checking both journals and the two original victories before every launch. A read-and-wait instruction still stops work. This does not authorize spending, transfers or future publication.
- 2026-12-17 [J], chat on Ship History. Keep compact battles available through a ship's history after destruction. Offer automatic cinematic camera choices and let the player enter a replay from the [Memory Room](../native/Aquila/README.md#memory-room) as a spectator. Changing the outcome belongs to a separate, deferred feature.
- 2026-12-17 [J], chat on the [Treasure Room](Plans/TREASURE_ROOM.md). Add rooms when a job needs one. Return sealed cargo to the ship. Each color guarantees its own grade and one smaller stack per lower grade. Show distinct glowing items and let the player walk through the projected controls.
- 2026-12-18 [J], chat after Unreal round 62. Favor breadth across the [Star Atlas](../native/Aquila/README.md#star-atlas-on-windows), travel, mining and contested wrecks. Galaxies specialize in materials and ship or weapon traits. Systems vary in danger. Every destroyed craft should leave salvage. More loot attracts raiders, making retreat and return meaningful. Population counts, patrols, exact yields and session limits are trial choices.
- 2026-12-18 [J], chat after Unreal round 64. [PvE extraction](Plans/PVE_EXTRACTION.md) is the direction for the main game. Each galaxy needs its own home base. Plan trips from local stock and risk one large ship with limited fighter and turret supplies, shield cells, hull repairs and cargo space. Only successful extraction secures loot. Destruction costs the ship and everything aboard. Use a spare or build another. Transfers between bases take effort. The report trial's values, dock work and extraction method remain proposals.
- 2026-12-18 [J], chat after Unreal round 65. [Waves over a planet](Plans/PVE_EXTRACTION.md#waves-over-a-planet) start on arrival and grow with system difficulty and time on site. Mine while fighting and collect wrecks. A short break permits ship and fighter repairs. Attempt extraction at any point. Earn the large research battleship through smaller ships. Starter hull, exact counts and break length remain open. The report's cutter and two-minute break are examples.
- 2026-12-18 [J], chat after Unreal round 66. Build the galaxy home bases, risky ship loadouts, planetary waves and progression from the previous two discussions in the game. [Playable Windows rules](../native/Aquila/README.md#pve-extraction-on-windows). The cutter, four classes, three city levels, supply prices, four-second escape and twenty-second service cost are implementation choices awaiting playtesting.
- 2026-12-18 [J], chat after Unreal round 68. Start [polishing each part of the game](Plans/PVE_EXTRACTION.md#polish-passes), improving appearance and functionality together. The pass order is a working suggestion.
- 2026-12-18 [J], chat after Unreal round 69. Record a fresh [full extraction playthrough](Plans/PVE_EXTRACTION.md#repeat-the-playthrough) after each polish pass so Jake can see the difference. Reusing the same route is welcome. Keep the footage local.
- 2026-12-18 [J], chat after Unreal round 70. Choose galaxies and star systems from inside a three-dimensional scene. Nearby instruments float in space, with stars far beyond them. [Chart architecture](../knowledge/architecture.md#chart-search-and-survey). Distances and camera motion are working choices.
- 2026-12-18 [J], chat after Unreal round 71. Some extraction loot upgrades a galaxy's base. Fit it into local slots to generate resources over time or activate services. [Base modules](Plans/PVE_EXTRACTION.md#base-modules). Module names, sources, rates, caps and offline rules are prototype choices.
- 2026-12-18 [J], chat after Unreal round 72. [The station is the interface](Plans/PVE_EXTRACTION.md#the-station-is-the-interface). Screen-like panels fail even as world geometry. Select districts and physical objects, move freely between cameras, show quantities with fill marks and use as little text as possible. Apply this to future interface work.
- 2026-12-19 [J], chat after Unreal round 74. [Make the space base feel large](Plans/PVE_EXTRACTION.md#orbital-scale). Keep parked and selected ships to one scale. Use a vast planetary horizon, slower cameras and familiar human details. The approved research hull stays 1,280 metres long. New ship dimensions and the example orbit are tuning choices.
- 2026-12-19 [J], chat after Unreal round 75. [Engrave the T on the object](Plans/PVE_EXTRACTION.md#inspection-by-touch). Information belongs to the machine. Use an inset, gently pulsing T as the temporary mark for text. Only hovering on the mark reveals the words. Keep click actions on the part. Apply across the game, including later work on older screens.
- 2026-12-19 [J], chat after Unreal round 77. [Use a circled i](Plans/PVE_EXTRACTION.md#finding-object-information) in place of the T. Keep the mark on the hardware. Allow one light sweep, steady hover and pinning. Inspection never issues a machine command.
- 2026-12-19 [J], chat after Unreal round 78. Keep the circled i as the inspection mark. Extend physical controls to the [simulator, fittings and battle archive](Plans/PVE_EXTRACTION.md#simulator-and-archive).
- 2026-12-19 [J], chat after Unreal round 81. [Living ships](../knowledge/architecture.md#you-are-the-ships-ai-core). Each ship’s AI core operates it and builds its robot workforce. Keep robot pilots in existing cockpits. Pilotless drones remain an option. The human captain’s physical or digital form stays open. Retire human crew needs.
- 2026-12-19 [J], chat after Unreal round 80. Extend physical controls and inspection marks to the [carrier service bay and machine shop](Plans/PVE_EXTRACTION.md#carrier-turnaround). Keep automatic service and the choice between a fighter, a turret and saving the parts.
- 2026-12-19 [J], chat after Unreal round 82. [Human captain, robotic body](../knowledge/architecture.md#robot-crews-and-fighter-seats). Show the captain as a machine. Remove human survival gear and needs. The human identity remains. How the human connects to this body stays open. Superseded in round 84.

- 2026-12-19 [J], chat after Unreal round 83. [You are the ship’s AI core](../knowledge/architecture.md#you-are-the-ships-ai-core). This replaces both earlier human captain proposals. You build and control robots. Cameras and robots extend your senses. The ship has no human operator. Keep seated robot pilots and other ships’ individual voices.

- 2026-12-19 [J], chat after Unreal round 84. [Ground strategy](Plans/PVE_EXTRACTION.md#inhabited-worlds-and-robot-armies). Jake proposed building robot armies to defend resources on inhabited planets or defeat local civilizations for access. The example settlement, treaties, kit costs and campaign consequences remain proposals.
- 2026-12-19 [J], chat after Unreal round 85. Jake likes the inhabited world options. Start with deploying robots to the surface, multiple ground cameras and a free camera to follow the action. The first force size, pack cost, site type and odds are tuning choices.
- 2026-12-19 [J], chat after Unreal round 86. Jake wants humanoid infantry fighting alongside tracked robots and suggested flying drones. The two of each split in the first mixed squad is provisional.
- 2026-12-19 [J], chat after round 87. Jake retired tanks from new landings. Large bipedal robots can mount siege cannons, anti-robot guns and blunt melee weapons. Give them scouts for reconnaissance, assistance, return docking and one-way strikes. Let the core shift a general-purpose robot between roles, including flight. Preserve old raid outcomes.
- 2026-12-19 [J], chat after Unreal round 88. [Civilizations across galaxies](Plans/PVE_EXTRACTION.md#civilizations-across-galaxies). The AI core and robot fleet belong to our predominantly AI home civilization. Local resources should lead to different ships, weapons and ways of fighting. Milky Way is a working name. Humans in exoskeletons and living ships are possibilities.
- 2026-12-19 [J], chat after Unreal round 91. [Three civilizations](Plans/PVE_EXTRACTION.md#civilizations-across-galaxies). The Milky Way is largely digital, including humans who digitized themselves. Another galaxy relies on living brains with little or no digital computing. Specialized human minds, wired links, telepathy and mind control are possibilities. A third galaxy merges biology and digital intelligence. The player remains an AI core.
- 2026-12-20 [J], chat after Unreal round 93. Jake selected ammunition delivery followed by paid replacement robots. [Workshop](Plans/PVE_EXTRACTION.md#robot-crews). The prices, sortie roles and casualty rules are initial tuning choices.
- 2026-12-20 [J], chat after Unreal round 98. [Civilization meetings](Plans/PVE_EXTRACTION.md#speaking-above-the-planet) take place in space above the other civilization’s planet. The player’s AI and their delegate speak aloud as animated holograms. No visible interface during the conversation.
- 2026-12-20 [J], chat after Unreal round 101. Jake chose [regional cutter refits](Plans/PVE_EXTRACTION.md#regional-cutter-refits). Try a silk drive and an ice-cooled shield in the same practice rescue before spending supplies. Prices, performance and availability are initial tuning choices.
- 2026-12-20 [J], chat after Unreal round 103. Walkthroughs made solely for Jake’s review are disposable after he watches them. He confirmed “All of them” for existing Aquila walkthroughs through round 102. Apply the [recording rule](../knowledge/storage.md#recordings) to each future review once watched. Continue recording fresh playthroughs after polish passes. Preserve the results and any requested keeps.
- 2026-12-20 [J], chat after Unreal round 104. Make [temporary file cleanup](../knowledge/storage.md#temporary-files) standard across Aquila. Remove disposable work as tasks finish and check again before ending the session. Keep the viewing rule for review footage.
- 2026-12-20 [J], chat after Unreal round 106. Jake accepted the recommended [distress call from a trading partner](Plans/PVE_EXTRACTION.md#a-trading-partner-calls-for-help). The unlock, 18 seconds of air, three-second hold and four-supply reward are initial design choices.
- 2026-12-20 [J], chat after Unreal round 107. Jake accepted an [ambush warning from a rescued crew](Plans/PVE_EXTRACTION.md#the-crew-calls-back). The names, orbital mines, marked escape path, damage, timing and one warning per partner at a regional port are provisional.
- 2026-12-20 [J], chat after Unreal round 108. Jake accepted [following the raiders to a hidden depot](Plans/PVE_EXTRACTION.md#tracking-the-raiders). Two signals, the trade choice and a single five-supply reward per partner at each regional port are provisional.
- 2026-12-20 [J], chat after Unreal round 109. Jake accepted the choice to [return recovered supplies to rebuild the settlement](Plans/PVE_EXTRACTION.md#rebuilding-salt-reach). The sea wall, relay and option to send five previously banked supplies are provisional.
- 2026-12-20 [J], chat after Unreal round 110. Jake accepted [a peaceful landing at the restored waterfront](Plans/PVE_EXTRACTION.md#a-peaceful-landing). The shuttle, viewpoints and local figures are provisional.
- 2026-12-20 [J], chat after Unreal round 111. Jake accepted [reopening the ferry route and bringing families home](Plans/PVE_EXTRACTION.md#the-first-ferry-home). Lighting the beacon, the number of passengers and the timetable are provisional.
- 2026-12-21 [J], chat after Unreal round 112. Jake accepted [riding the ferry to explore the outer islands](Plans/PVE_EXTRACTION.md#the-outer-islands). The lighthouse, chimes, bridge and controls are provisional.
- 2026-12-21 [J], chat after Unreal round 113. Jake accepted [a submerged observatory that opens when both bells ring](Plans/PVE_EXTRACTION.md#the-submerged-observatory). The hatch, projection, reef and dive controls remain provisional.
- 2026-12-21 [J], chat after Unreal round 114. Prioritize [combat and the main extraction loop](Plans/PVE_EXTRACTION.md#combat-and-extraction-first). Quests can appear occasionally. Defer the proposed navigator story.
- 2026-12-21 [J], chat after Unreal round 116. [Planetary areas and unit cameras](Plans/PVE_EXTRACTION.md#planetary-areas-and-unit-cameras). Build detailed areas where the core sends its units. Their cameras determine where the player can look on the surface. Include resource areas and reachable city districts or military bases when attacking a civilization. No whole planet required. The layout and camera controls remain open.
- 2026-12-21 [J], chat after Unreal round 117. Keep [planetary locations](Plans/PVE_EXTRACTION.md#places-where-robots-work) few and usable. Robots cut trees in forests, enter mountain caves to mine different minerals and collect lake water. Ocean fishing for food is a possibility. Include an ordinary city. A separate military base is optional.
- 2026-12-21 [J], chat after Unreal round 118. Jake accepted [building the mountain mine first](Plans/PVE_EXTRACTION.md#iron-from-the-mountain). Salt Reach, iron, the dispatch window, camera controls and initial yield are implementation choices.
- 2026-12-21 [J], chat after Unreal round 119. Jake accepted [risking a second load while the guards hold the entrance](Plans/PVE_EXTRACTION.md#iron-from-the-mountain). The key, extra 24 seconds, four attackers and double yield are implementation choices.
- 2026-12-21 [J], chat after Unreal round 120. Jake accepted [following a logging robot into a forest and back to the ship](Plans/PVE_EXTRACTION.md#timber-from-the-forest). The shared dropship berth, controls, yield and storage are provisional.
