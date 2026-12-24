# Aquila test audit · December 22, 2026

## Decision for this pass

Stop extra test runs. The preview crossed [Jake’s 5% limit](../../knowledge/development.md#test-script-time). No preview retry or extra test scripts. The required fresh playthrough, launch safeguards, encoding and recording inventory remain separate. This audit reads source and existing logs only.

**First cut for visual shipyard changes** — use the six views from the full trip. Skip the separate preview launch and the broad gameplay suite. No change to source tests, engine settings, saved progress, or the shared Git index. No new test runner.

## Where the time went

One isolated run of the extraction test selected the preview branch. Unreal reported 2,014 available tests including engine tests, found one match and started one. It spent 33.687 seconds inside that test. The 700-frame guard expired while waiting for the map. There were no yard images. The log stopped during graphics pipeline shutdown. I closed only that isolated process after engine exit began. No successful preview result. The before and after records matched. The stall does not establish a shipyard defect.

The first alert went out at **48.832 seconds of 887.511 seconds, 5.50%**. Allowing for shutdown and collecting the process result gives a conservative **179.0 seconds of 1,017.7 seconds, 17.59%** through that point. The full trip started separately. Keep the crossing on record even as the percentage falls.

Values below are seconds between timestamps in existing engine logs. The last column covers all measured scripts for that change at the time recorded. It includes work outside these log windows. Only round 146 shows the share at the alert. No estimates of future savings.

| Round | Run | Tests started | Engine log span | First start to last result | Before first start | After last result | Change share |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [136](native-forest-fleet.json) | automation | 4 | 26.505 | 7.940 | 5.401 | 13.164 | 2.63% |
| [138](native-forest-practice.json) | automation | 4 | 13.160 | 7.853 | 4.412 | 0.895 | 1.81% |
| [139](native-techniques.json) | campaign and escorts | 8 | 29.236 | 24.229 | 4.478 | 0.529 | 3.19% |
| [140](native-systems.json) | combat and economy | 14 | 19.491 | 16.164 | 2.873 | 0.454 | 1.57% |
| [141](native-live-dials.json) | combat, economy and game dials | 15 | 29.507 | 22.668 | 5.507 | 1.332 | 1.73% |
| [144](native-shipbuilder.json) | first preview | 1 | 30.442 | 2.070 | 4.677 | 23.695 | 3.50% |
| [144](native-shipbuilder.json) | combat, economy and dials | 15 | 22.674 | 18.159 | 3.608 | 0.907 | 3.50% |
| [145](native-open-shipyard.json) | first preview | 1 | 24.431 | 3.382 | 4.469 | 16.580 | 3.38% |
| [145](native-open-shipyard.json) | Game dials and setup migration | 1 | 9.164 | 0.067 | 7.911 | 1.186 | 3.38% |
| 146 | preview timeout | 1 | 41.895 | 33.687 | 5.747 | 2.461 | 5.50% |

In round 144 a preview alone occupied 30.442 seconds of log time. Fifteen checks shared 22.674 seconds. In round 145 the dial test ran for 0.067 seconds inside a 9.164-second window. The number of cases alone predicts little. Startup, rendering and shutdown can dominate. The failed preview log ends before process cleanup.

## What to keep, combine and skip

| Trigger | Smallest useful coverage | Drop from routine work |
| --- | --- | --- |
| Every game launch | Verify Launcher 5.9, project, binary, both journals and both original wins. Use isolated saves and no injected input. | No cuts to these protections. |
| Shipyard appearance | Review cutter, corvette, frigate, battleship, flyby and harvester in the requested [full trip](../../native/Aquila/Source/Aquila/AquilaExtractionTour.inl). | [Six-image preview](../../native/Aquila/Source/Aquila/AquilaExtractionTests.cpp) starts the game twice for overlapping views. Reserve it for isolating a specific fault. |
| Pricing, crew, unlocks or orders | [Shipyard](../../native/Aquila/Source/Aquila/AquilaShipyardTests.cpp) checks rejection, payment, reloads and collection exactly once. | A successful filmed purchase cannot prove the failure cases. Skip economy tests for camera edits. |
| A save format or persistence change | Target migration, bad data, interruptions or duplicate rewards for the store that changed. | Other stores and unrelated scene checks. |
| Combat, delivery or balance | Select only the relevant logic. Group compatible checks in a single isolated launch. | Repeating an individual test already selected in a group. No full suite per edit. |
| Dial format, limits or defaults | Use GameDials. Add visual review only for changed behavior. | Dial migration on an unrelated visual pass. |
| Input, rendering, hardware or audio | Choose the affected scene. Keep human handling, comfort, device and speaker observations distinct. | A camera run cannot establish those results. Skip legacy input-driving scripts. |
| Test tooling, backup, recording or import changes | Use the matching file in [script tests](../../scripts/tests). | Unrelated Python tests and duplicate revalidation of the same unchanged capture. |
| Website, old browser game or report prototype | Check only that implementation when touched. | All of these during native shipyard work. |
| Broad integration or engine upgrade | Plan broader coverage separately. Keep timing and scope explicit. | Treating a broad command as a required build step. |

The preview starts at a newly founded port. The full trip arrives with resources and also checks both handovers. Those states differ. Retain the preview for a new-port-only defect. The normal review needs no extra launch. If the trip stops short, diagnose that failure before deciding what to rerun.

[Launch selection](../../scripts/ship-art-review/fighter_arena.py) already groups four escort tests and four harvest tests. The latter includes Cargo, Fabrication, Shipyard and OrbitWaves. Select Shipyard alone for a purchase change. A launch should have a distinct question. Keep isolated profiles separate when tests need different starting states.

## Inventory and boundaries

Counted registrations and files separately. A parameterized registration may expand into multiple cases. An included source fragment is not another launch. Multiple flags can select different paths in one registration. No tests ran to produce the inventory.

| Scope | Count | Treatment |
| --- | ---: | --- |
| Native Unreal | 96 registrations in 62 files | 74 simple, 22 parameterized. Select by feature. |
| Python | 16 files, 88 test methods | Tool and data checks. No blanket runs. |
| Browser models | 4 files, 35 declarations | Older simulation and geometry. |
| Angular | 19 files, 20 declarations | Includes three exact copies in templates. |
| Report prototypes | 4 files | Independent JavaScript simulations. |
| Browser QA | 9 scripts | Separate web work. Keep input automation off. |
| Unreal automation commands | 9 entry points | One PowerShell command and eight Python launchers. They dispatch tests already counted. |
| Asset and review checks | 22 explicitly named Python utilities | Inspect a matching model, camera or delivery only. Includes one gallery caller. |
| Repository checks | 2 scripts | Text safety on commit and startup checks on changed handoffs. |

The 52 test and QA files outside Unreal are the Python, browser model, Angular, prototype and browser QA rows. The nine entry points and 22 review utilities have a different purpose. A tool can launch several checks or support manual review. The remaining ship-art tools include builders, mesh importers, film encoders and helpers. Do not treat all 189 Python modules as separate test suites.

Native flags split into 45 client registrations requiring rendering, one other client registration, 25 editor-only and 25 shared. [The broad command](../../scripts/native.ps1) selects the Aquila prefix in the headless editor. It runs separately from packaging. [The web build](../../package.json) has no test step. The Git hook checks text. None of these imply that every available Unreal test ran.

### Duplicate candidates

[Angular test discovery](../../tsconfig.spec.json) includes both app and template specs. Three pairs match exactly after normalizing line endings. All three exercise construction of a component, with different import locations. Limit future web test discovery to app specs if templates are out of scope. Leave templates and their tests intact pending web work.

The two duel bridge groups cover different scenarios. One checks direct and window views. The other checks switching ships. Combat and input versions of helm and propulsion also target different layers. Keep both. The older launcher helpers under the local arena workspace include 122 top-level Python files. 48 contain a launch, test call or Unreal run command. They include historical wrappers and helpers. They neither form a default suite nor justify deleting old work. No scan of dependency code, generated packages, private assets or unrelated project work.

### Unreal registrations by group

#### Art · 1

[PlayableShip](../../native/Aquila/Source/AquilaTools/AquilaShipMaterialTests.cpp#L9)

#### Boarding · 6

[CrewWalk](../../native/Aquila/Source/Aquila/AquilaCrewWalkTests.cpp#L144) · [LowerHangar](../../native/Aquila/Source/Aquila/AquilaHangarTests.cpp#L274) · [PassengerSurvey](../../native/Aquila/Source/Aquila/AquilaSurveyFlightTests.cpp#L197) · [ReviewedFit](../../native/Aquila/Source/Aquila/AquilaReviewedBoardingTests.cpp#L193) · [SurveyCameras](../../native/Aquila/Source/Aquila/AquilaSurveyCameraTests.cpp#L1418) · [WalkingOrbit](../../native/Aquila/Source/Aquila/AquilaWalkingOrbitTests.cpp#L261)

#### Combat · 41

[ArchiveScale](../../native/Aquila/Source/Aquila/AquilaArchiveScaleTests.cpp#L11) · [BattleRecord](../../native/Aquila/Source/Aquila/AquilaBattleRecordTests.cpp#L8) · [BothShipLoadouts](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L135) · [Cargo](../../native/Aquila/Source/Aquila/AquilaCargoTests.cpp#L9) · [CarrierBarrelShots](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L53) · [CarrierEndurance](../../native/Aquila/Source/Aquila/AquilaCarrierEnduranceTests.cpp#L5) · [CarrierEnergyShots](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L15) · [CarrierHatchCycle](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L91) · [CarrierHelm](../../native/Aquila/Source/Aquila/AquilaCombatHelmTests.cpp#L5) · [CarrierPropulsion](../../native/Aquila/Source/Aquila/AquilaPropulsionTests.cpp#L5) · [CarrierSightlines](../../native/Aquila/Source/Aquila/AquilaFireClearanceTests.cpp#L6) · [CarrierStores](../../native/Aquila/Source/Aquila/AquilaCarrierStoresTests.cpp#L8) · [CarrierSurfaceStops](../../native/Aquila/Source/Aquila/AquilaCarrierContactTests.cpp#L6) · [CarrierWreckContinuity](../../native/Aquila/Source/Aquila/AquilaCarrierContactTests.cpp#L79) · [Fabrication](../../native/Aquila/Source/Aquila/AquilaFabricationTests.cpp#L7) · [FighterArena](../../native/Aquila/Source/Aquila/AquilaFighterArenaTests.cpp#L5) · [FighterRoutes](../../native/Aquila/Source/Aquila/AquilaCarrierStoresTests.cpp#L173) · [FighterSwarm](../../native/Aquila/Source/Aquila/AquilaCarrierStoresTests.cpp#L252) · [FighterWings](../../native/Aquila/Source/Aquila/AquilaCarrierStoresTests.cpp#L88) · [FittedShieldGeometry](../../native/Aquila/Source/Aquila/AquilaCombatVisualTests.cpp#L17) · [FittingPreview](../../native/Aquila/Source/Aquila/AquilaRoundTests.cpp#L7) · [FrameRateAndHold](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L519) · [GameDials](../../native/Aquila/Source/Aquila/AquilaTuneTests.cpp#L9) · [ImpactSurfacesAndDestruction](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L395) · [InterceptionAfterDestruction](../../native/Aquila/Source/Aquila/AquilaRoundTests.cpp#L218) · [LiveFitting](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L194) · [MachineShop](../../native/Aquila/Source/Aquila/AquilaShopTests.cpp#L8) · [MountInventoryAndInterception](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L253) · [NextDuel](../../native/Aquila/Source/Aquila/AquilaDuelWingTests.cpp#L8) · [OrbitBattle](../../native/Aquila/Source/Aquila/AquilaOrbitBattleTests.cpp#L5) · [OrbitWaves](../../native/Aquila/Source/Aquila/AquilaOrbitWaveTests.cpp#L8) · [PhaseRounds](../../native/Aquila/Source/Aquila/AquilaRoundTests.cpp#L121) · [ReserveCapacitor](../../native/Aquila/Source/Aquila/AquilaRoundTests.cpp#L52) · [SectionDefenses](../../native/Aquila/Source/Aquila/AquilaCarrierEnduranceTests.cpp#L66) · [SharedParts](../../native/Aquila/Source/Aquila/AquilaPartsTests.cpp#L8) · [ShipMind](../../native/Aquila/Source/Aquila/AquilaShipMindTests.cpp#L6) · [Shipyard](../../native/Aquila/Source/Aquila/AquilaShipyardTests.cpp#L12) · [SwitchWithRoundsInFlight](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L492) · [TravelAndArmor](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L461) · [TurretFeedContinuity](../../native/Aquila/Source/Aquila/AquilaTurretTrialTests.cpp#L5) · [TwoBattleHangar](../../native/Aquila/Source/Aquila/AquilaHangarTrialTests.cpp#L7)

#### Expedition · 5

[CommandsFailureAndPracticeIsolation](../../native/Aquila/Source/Aquila/AquilaExpeditionTests.cpp#L68) · [CompleteLoopAndUpgrade](../../native/Aquila/Source/Aquila/AquilaExpeditionTests.cpp#L44) · [LegacyMigrationAndValidation](../../native/Aquila/Source/Aquila/AquilaExpeditionTests.cpp#L172) · [ResumeAndRewardTransactions](../../native/Aquila/Source/Aquila/AquilaExpeditionTests.cpp#L115) · [UpgradeImpactAndFrameParity](../../native/Aquila/Source/Aquila/AquilaExpeditionTests.cpp#L153)

#### Input · 21

[Boarding](../../native/Aquila/Source/Aquila/AquilaBoardingTests.cpp#L931) · [CarrierBreakup](../../native/Aquila/Source/Aquila/AquilaBreakupFrames.cpp#L224) · [CarrierConversation](../../native/Aquila/Source/Aquila/AquilaCarrierConversationTests.cpp#L111) · [CarrierDefenseFitting](../../native/Aquila/Source/Aquila/AquilaCarrierConversationTests.cpp#L132) · [CarrierDeployables](../../native/Aquila/Source/Aquila/AquilaDeployablesPlaytest.cpp#L273) · [CarrierHelm](../../native/Aquila/Source/Aquila/AquilaCombatHelmTests.cpp#L246) · [CarrierPropulsion](../../native/Aquila/Source/Aquila/AquilaPropulsionTests.cpp#L213) · [CarrierShieldViews](../../native/Aquila/Source/Aquila/AquilaCombatVisualTests.cpp#L34) · [CarrierVolley](../../native/Aquila/Source/Aquila/AquilaCarrierVolleyTests.cpp#L432) · [CombatFeedback](../../native/Aquila/Source/Aquila/AquilaCombatVisualTests.cpp#L286) · [DesktopCamera](../../native/Aquila/Source/Aquila/AquilaDesktopCameraTests.cpp#L76) · [DuelBridge](../../native/Aquila/Source/Aquila/AquilaDuelBridgeTests.cpp#L495) · [DuelBridges](../../native/Aquila/Source/Aquila/AquilaDuelShipJumpTests.cpp#L219) · [Observer](../../native/Aquila/Source/Aquila/AquilaObserverCameraTests.cpp#L21) · [PhaseShieldPassage](../../native/Aquila/Source/Aquila/AquilaPhasePassageTests.cpp#L204) · [ReceiverDuel](../../native/Aquila/Source/Aquila/AquilaReceiverDuelTests.cpp#L191) · [ShipIntercom](../../native/Aquila/Source/Aquila/AquilaShipMindTests.cpp#L312) · [Simulator](../../native/Aquila/Source/Aquila/AquilaDesktopCameraTests.cpp#L262) · [SpatialTurretDuel](../../native/Aquila/Source/Aquila/AquilaSpatialDuelTests.cpp#L442) · [TouchMenu](../../native/Aquila/Source/Aquila/AquilaDesktopCameraTests.cpp#L208) · [TurretDamageTrial](../../native/Aquila/Source/Aquila/AquilaTurretTrialTests.cpp#L250)

#### Navigation · 1

[ClearanceAndArrival](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L539)

#### Save · 3

[CarrierBatteries](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L586) · [InterruptionAndConflict](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L635) · [RoundTripMigrationAndRejection](../../native/Aquila/Source/Aquila/AquilaTests.cpp#L559)

#### Windows · 18

[CarrierCameras](../../native/Aquila/Source/Aquila/AquilaCarrierSpectatorTests.cpp#L253) · [Console](../../native/Aquila/Source/Aquila/AquilaConsoleTests.cpp#L321) · [Core](../../native/Aquila/Source/Aquila/AquilaCaptainTests.cpp#L225) · [CrewRoute](../../native/Aquila/Source/Aquila/AquilaRoutePlaytest.cpp#L235) · [Extraction](../../native/Aquila/Source/Aquila/AquilaExtractionTests.cpp#L661) · [FighterArena](../../native/Aquila/Source/Aquila/AquilaFighterArenaPlaytest.cpp#L562) · [ForestPractice](../../native/Aquila/Source/Aquila/AquilaPracticeWalk.inl#L118) · [Gallery](../../native/Aquila/Source/Aquila/AquilaGalleryPlaytest.cpp#L126) · [MachineShop](../../native/Aquila/Source/Aquila/AquilaShopPlaytest.cpp#L216) · [MemoryRoom](../../native/Aquila/Source/Aquila/AquilaMemoryTests.cpp#L307) · [MovieNight](../../native/Aquila/Source/Aquila/AquilaMovieNightTests.cpp#L172) · [NextDuel](../../native/Aquila/Source/Aquila/AquilaDuelWingPlaytest.cpp#L159) · [RobotSurvey](../../native/Aquila/Source/Aquila/AquilaRobotSurveyTests.cpp#L157) · [Service](../../native/Aquila/Source/Aquila/AquilaServiceTests.cpp#L282) · [SharedParts](../../native/Aquila/Source/Aquila/AquilaPartsPlaytest.cpp#L169) · [StarAtlas](../../native/Aquila/Source/Aquila/AquilaAtlasTests.cpp#L236) · [TreasureRoom](../../native/Aquila/Source/Aquila/AquilaTreasureTests.cpp#L397) · [Workshop](../../native/Aquila/Source/Aquila/AquilaWorkshopTests.cpp#L189)

### Dedicated script files

#### Python · 16

- [test_aquila_engine.py](../../scripts/tests/test_aquila_engine.py)
- [test_captain_film.py](../../scripts/tests/test_captain_film.py)
- [test_core_film.py](../../scripts/tests/test_core_film.py)
- [test_extraction_film.py](../../scripts/tests/test_extraction_film.py)
- [test_gallery_check.py](../../scripts/tests/test_gallery_check.py)
- [test_hangar_trial.py](../../scripts/tests/test_hangar_trial.py)
- [test_landing_film.py](../../scripts/tests/test_landing_film.py)
- [test_machine_shop.py](../../scripts/tests/test_machine_shop.py)
- [test_next_duel.py](../../scripts/tests/test_next_duel.py)
- [test_recordings.py](../../scripts/tests/test_recordings.py)
- [test_repo_safety.py](../../scripts/tests/test_repo_safety.py)
- [test_robot_film.py](../../scripts/tests/test_robot_film.py)
- [test_service_film.py](../../scripts/tests/test_service_film.py)
- [test_shared_parts.py](../../scripts/tests/test_shared_parts.py)
- [test_tripo_studio.py](../../scripts/tests/test_tripo_studio.py)
- [test_unreal_catalog.py](../../scripts/tests/test_unreal_catalog.py)

#### Web model · 4

- [combat-model.test.mjs](../../scripts/tests/combat-model.test.mjs)
- [interior-model.test.mjs](../../scripts/tests/interior-model.test.mjs)
- [navigation-model.test.mjs](../../scripts/tests/navigation-model.test.mjs)
- [universe-model.test.mjs](../../scripts/tests/universe-model.test.mjs)

#### Angular · 19

- [app.component.spec.ts](../../src/app/app.component.spec.ts)
- [home-top.component.spec.ts](../../src/app/home/feature/home-top/home-top.component.spec.ts)
- [home.component.spec.ts](../../src/app/home/feature/home.component.spec.ts)
- [play.component.spec.ts](../../src/app/play/feature/play.component.spec.ts)
- [top-nav-light-slider.service.spec.ts](../../src/app/shared/data-access/top-nav-light-slider.service.spec.ts)
- [phaser-debugger.component.spec.ts](../../src/app/shared/feature/phaser-debugger/phaser-debugger.component.spec.ts)
- [sidebar-aquila-code.component.spec.ts](../../src/app/shared/feature/sidebar/sidebar-aquila-code.component.spec.ts)
- [sidebar-button-home.component.spec.ts](../../src/app/shared/feature/sidebar/sidebar-button-home.component.spec.ts)
- [sidebar-button-play.component.spec.ts](../../src/app/shared/feature/sidebar/sidebar-button-play.component.spec.ts)
- [sidebar-button-ships.component.spec.ts](../../src/app/shared/feature/sidebar/sidebar-button-ships.component.spec.ts)
- [sidebar.component.spec.ts](../../src/app/shared/feature/sidebar/sidebar.component.spec.ts)
- [top-nav-light-slider.component.spec.ts](../../src/app/shared/feature/top-nav-light-slider/top-nav-light-slider.component.spec.ts)
- [ship-list.component.spec.ts](../../src/app/ships/feature/ship-list/ship-list.component.spec.ts)
- [ship-top.component.spec.ts](../../src/app/ships/feature/ship-top/ship-top.component.spec.ts)
- [ship-card.component.spec.ts](../../src/app/ships/ui/ship-card/ship-card.component.spec.ts)
- [ship-types.component.spec.ts](../../src/app/ships/ui/ship-types/ship-types.component.spec.ts)
- [Template · ship-list.component.spec.ts](../../src/templates/ships/feature/ship-list/ship-list.component.spec.ts) (same text as app spec)
- [Template · ship-top.component.spec.ts](../../src/templates/ships/feature/ship-top/ship-top.component.spec.ts) (same text as app spec)
- [Template · ship-types.component.spec.ts](../../src/templates/ships/ui/ship-types/ship-types.component.spec.ts) (same text as app spec)

#### Prototype · 4

- [extraction.test.cjs](../../reports/aquila-unreal/extraction.test.cjs)
- [shore.test.cjs](../../reports/aquila-unreal/shore.test.cjs)
- [clock.test.cjs](../../reports/aquila-unreal/timing/clock.test.cjs)
- [waves.test.cjs](../../reports/aquila-unreal/waves.test.cjs)

#### Browser QA · 9

- [qa-battleship.mjs](../../scripts/qa-battleship.mjs)
- [qa-combat.mjs](../../scripts/qa-combat.mjs)
- [qa-interior.mjs](../../scripts/qa-interior.mjs)
- [qa-navigation.mjs](../../scripts/qa-navigation.mjs)
- [qa-orbit-camera.mjs](../../scripts/qa-orbit-camera.mjs)
- [qa-planet-scale.mjs](../../scripts/qa-planet-scale.mjs)
- [qa-quality.mjs](../../scripts/qa-quality.mjs)
- [qa-universe.mjs](../../scripts/qa-universe.mjs)
- [qa-walk-camera.mjs](../../scripts/qa-walk-camera.mjs)

#### Unreal automation commands · 9

[native.ps1](../../scripts/native.ps1) · [boarding_review_run.py](../../scripts/ship-art-review/boarding_review_run.py) · [carrier_propulsion.py](../../scripts/ship-art-review/carrier_propulsion.py) · [fighter_arena.py](../../scripts/ship-art-review/fighter_arena.py) · [hangar_run.py](../../scripts/ship-art-review/hangar_run.py) · [next_duel.py](../../scripts/ship-art-review/next_duel.py) · [receiver_duel.py](../../scripts/ship-art-review/receiver_duel.py) · [spatial_duel.py](../../scripts/ship-art-review/spatial_duel.py) · [turret_trial.py](../../scripts/ship-art-review/turret_trial.py)

#### Callers of the duel launcher · 3

[gallery_check.py](../../scripts/ship-art-review/gallery_check.py) · [machine_shop.py](../../scripts/ship-art-review/machine_shop.py) · [shared_parts.py](../../scripts/ship-art-review/shared_parts.py)

#### Asset and review checks · 22

[carrier_flush_check.py](../../scripts/ship-art-review/carrier_flush_check.py) · [carrier_rig_check.py](../../scripts/ship-art-review/carrier_rig_check.py) · [check.py](../../scripts/ship-art-review/check.py) · [check_carrier_orbit.py](../../scripts/ship-art-review/check_carrier_orbit.py) · [check_fighter_cockpits.py](../../scripts/ship-art-review/check_fighter_cockpits.py) · [check_passenger_orbit.py](../../scripts/ship-art-review/check_passenger_orbit.py) · [dorsal_dish_check.py](../../scripts/ship-art-review/dorsal_dish_check.py) · [gallery_check.py](../../scripts/ship-art-review/gallery_check.py) · [glacier_bow_verify.py](../../scripts/ship-art-review/glacier_bow_verify.py) · [glacier_crossing_verify.py](../../scripts/ship-art-review/glacier_crossing_verify.py) · [glacier_stern_view_check.py](../../scripts/ship-art-review/glacier_stern_view_check.py) · [stern_camera_test.py](../../scripts/ship-art-review/stern_camera_test.py) · [turret_study_check.py](../../scripts/ship-art-review/turret_study_check.py) · [verify_bridge_and_stations.py](../../scripts/ship-art-review/verify_bridge_and_stations.py) · [verify_delta_clean_finish.py](../../scripts/ship-art-review/verify_delta_clean_finish.py) · [verify_delta_courtyard.py](../../scripts/ship-art-review/verify_delta_courtyard.py) · [verify_dorsal_instruments.py](../../scripts/ship-art-review/verify_dorsal_instruments.py) · [verify_glacier_smooth_deck.py](../../scripts/ship-art-review/verify_glacier_smooth_deck.py) · [verify_hull_surface.py](../../scripts/ship-art-review/verify_hull_surface.py) · [verify_lower_hulls.py](../../scripts/ship-art-review/verify_lower_hulls.py) · [verify_paired_hulls.py](../../scripts/ship-art-review/verify_paired_hulls.py) · [verify_stern_outlets.py](../../scripts/ship-art-review/verify_stern_outlets.py)

#### Repository safety · 2

[check_git_text.py](../../scripts/check_git_text.py) · [check-startup-context.py](../../scripts/check-startup-context.py)

Source inventory covers project-owned native registrations and dedicated scripts present in this working tree on December 22. It excludes bundled engine and plug-in tests. The first column of the timing table links to the run records. The failed preview log is local to the round 146 run.
