# Aquila native foundation

Single-player Unreal proof of the browser design. This is an early blockout, not final art or a commercial release.
Aquila targets **Unreal 5.9** from Epic Games Launcher. Install the release with Windows support and Android support for phone builds.
Do not change the engine association to DuskForge's source engine or reuse its project configuration.
Windows is the primary development and playtest target. Keep the Galaxy disconnected during routine development;
batch actual phone checks at playable milestones, after relevant mobile changes or for phone-specific bugs.
Android compilation and desktop touch-layout previews need no USB connection. They cannot establish phone performance or touch comfort.

## Build and run

From the Aquila Code Dark repository root, in PowerShell:

```powershell
pwsh -NoProfile -File scripts/native.ps1 -Action Check
pwsh -NoProfile -File scripts/native.ps1 -Action Build
pwsh -NoProfile -File scripts/native.ps1 -Action Prepare
pwsh -NoProfile -File scripts/native.ps1 -Action Test
pwsh -NoProfile -File scripts/native.ps1 -Action Run
```

`Prepare` builds the hulls and fitting sockets, four turret meshes, six defense models, three ammunition models and their materials. The wrapper uses Blender on the path or at the standard Blender 5.2 installation. With local proportion studies it exports those hulls. The original loft recipes can also rebuild their geometry.

Ship finishes come from the sibling Asset Pipeline checkout at `Assets/AssetPipelineLab/Aquila_Research_Battleships/R003`. To use another local copy, point `AQUILA_SHIP_FINISHES` at the directory containing `delta-tree/textures` and `glacier-tongue/textures`. Prepare reads 42 painted maps and builds eight Delta Tree surfaces and seven Glacier Tongue surfaces. It can reuse previously prepared textures when the library is offline. The packaged game carries its own textures. Repeat preparation after changing geometry, sockets or materials. [Playable surface checks](../../Docs/Testing/native-ship-finishes.json).
Generated content, build output, IDE files, logs and saves stay ignored. No downloaded art or third-party project code is included.
Basic geometry and fonts come from the installed engine; Epic's licence governs those runtime dependencies.
PowerShell and the standalone review scripts share a Python 3.14 check for Launcher 5.9, its installed marker, editor receipt and plugins.
The check reads the current user's Epic registration first, then the Launcher installation list and standard install directory.
This machine registers `%USERPROFILE%/Epic Games/UE_5.9`. No source or older engine fallback.
Build closes no windows. It refuses while an Aquila editor process is open; other projects are untouched.
Use the wrapper rather than choosing another Unreal version in an IDE or file-association dialog.

```powershell
pwsh -NoProfile -File scripts/native.ps1 -Action Package
pwsh -NoProfile -File scripts/native.ps1 -Action Check -Platform Android
```

New Windows Development packages default to `.runtime/native-package/Win64/` at the repository root.
The [5.9 verification build](../../Docs/Testing/unreal-59-tripo.json) used a fresh archive. Earlier desktop shortcuts still point to older builds.
Review scripts check the inner game binary's version before launch. Packaging rejects material substitution and failed FXC retries.
If upgrading local content from 5.8, rebuild the editor and refresh the burst material before packaging.
Use `-run=AquilaContent -BurstMaterialOnly` with the project's 5.9 commandlet for that material alone.
Android ASTC Development package: `.runtime/native-package/Android/Aquila-arm64.apk`.
The package action explicitly packages after cooking, then verifies embedded game content and the APK signature.
This installation of Launcher 5.9 lacks the Android target. Add Android under the engine's Launcher Options before phone builds.
The following Galaxy results are historical. The earlier foundation Galaxy installation, rendering and input checks passed.
The earlier first-expedition package has not been installed or played on the Galaxy.
The connected device reports model SM-S948U, Android 17/API 37 and arm64-v8a; no retail-model inference is required.
ADB-injected taps and gestures exercised navigation, bridge movement/look, ammunition changes, pause and saves on the physical phone.
Background/return and process-stop/relaunch retained the exact saved campaign, including live rounds and earlier revisions.
The owner accepted the earlier enlarged buttons and labels. New expedition controls, multitouch, prolonged performance, heat and battery remain unverified.
Aquila's SDK lives in ignored `.runtime/android-sdk/` at the repository root.
It contains SDK 36, build tools 36.0.0, NDK 27.2.12479018 (r27c), CMake 3.22.1 and platform tools.
Command-line tools build 15859902 reports version 22.0; its downloaded ZIP matched Google's published SHA-256.
The wrapper selects these paths and existing OpenJDK 21.0.8 only for its process and children.
Android user state and Gradle caches also stay under this repository's ignored `.runtime/`; no global SDK settings are changed.
The Android check compares the SDK platform, build tools and NDK with the installed 5.9 metadata.
Turnkey recognizes r27c but still marks host prerequisites invalid because Android Studio is absent.
The prior command-line build and cooked APK packaging passed with that SDK. Check the receipt for exact evidence.
The wrapper's `Check` action verifies required files, not installability, phone performance or store readiness.
For tool recovery, use Google's [command-line setup](https://developer.android.com/tools/sdkmanager) and the engine's installed version metadata.
Never repoint DuskForge or global toolchains. Android File Server is disabled; no generated authentication token belongs in source.
iOS requires future Mac/Xcode/signing access and an actual Apple test device. Neither is currently available.

## Unreal 5.9 editor automation

Start with the [local 5.9 inventory and safety checks](../../Docs/AI/Unreal/README.md).
In Python, use `unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.FAIL` on level loads.
The MCP level tool accepts `unsavedChangesPolicy` set to `Fail`. Python defaults to discarding unsaved level changes.
For unattended editor work, the wrapper runs in agent mode with time limits and a fresh result file.
Check the process exit, result, warnings, dialogs and expected output before accepting a run.

After a successful editor build, start the interactive editor with `pwsh -NoProfile -File scripts/native.ps1 -Action Editor`.
This explicitly starts [Unreal MCP](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor) on Aquila's local port 18953.
The editor toolsets and Python plugin are scoped to the editor. The project disables automatic server startup for unattended runs.
Before connecting, confirm the listener belongs to the Aquila editor process for this checkout. Never use another project's endpoint.
Reconnect the project client after startup and discover the live tools. Follow [Epic's Python workflow](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-python-with-ai-agents-in-unreal-engine).
Call the Python toolset's `read_me` once per conversation. Look up symbols before use. Verify the engine version and project file before writes.
Use this read-only probe through `execute_python` and check both returned values.

```python
import unreal
(unreal.SystemLibrary.get_engine_version(), unreal.Paths.convert_relative_path_to_full(unreal.Paths.get_project_file_path()))
```

Use the editor's Python commandlet for batch imports. Read back the imported assets and inspect warnings before packaging.
For performance work, use the project's separate `aquila-insights` stdio server. It resolves the same 5.9 installation.
Codex discovered the editor toolsets and four Insights entry points. Claude Code and Cursor have project settings only.
Check both real journals before any authorized launch. Use isolated output and save directories. Never inject input.

## Play

On Windows, choose **Play Match**, **Combat Simulator** or **Boarding Test**. Play Match opens the existing expedition and restores its local journal. The Windows command panel has a **Main menu** button that saves the match before returning. Touch devices still open the expedition directly.

### Glacier Tongue boarding test

Open **Aquila Boarding Test** on the Windows desktop, or choose **Boarding Test** in this build’s main menu. The shortcut uses `-AquilaMode=Boarding`. In the editor, use `scripts/native.ps1 -Action Run -Mode Boarding`.

On either test ship, **WASD** moves at up to **13.5 m/s**, five times the original walking speed. Mouse look turns three times as far horizontally and vertically, both on foot and in the exterior orbit. [Windows input measurements](../../Docs/Testing/native-boarding-controls.json).

Start at Peregrine’s open hatch with the **1,280 m** Glacier Tongue. Look past the crew doorway toward the bay roof and press **B** to compare the **640 m** hull. Your feet, aim and field of view stay fixed on the ramp. The current length appears beside the ship’s name.

The landing pad is **142 × 180 m** on the larger hull and **71 × 90 m** on the smaller hull. Peregrine spans 64 m in both. Press **Tab**, then **V** for the view beside the shuttle. Press **B** there to see the room beside each wing change from 39 m to 3.5 m.

Walk down the ramp, follow the deck arrows and pass through **Airlock 01**. The two lift doors mark the end of this route. Both airlock frames are open for the trial.

| Control | Action |
| --- | --- |
| W, A, S, D and mouse | Walk and look |
| N | Board the other ship, or compare ships in the current exterior view |
| B on Glacier Tongue | Switch hull size on foot or in either exterior view |
| Tab | Switch between the exterior orbit and the same spot aboard |
| Mouse and wheel outside | Orbit and zoom |
| V outside | Frame the shuttle berth or the whole hull |
| R | Return to the shuttle ramp |
| Esc | Return to the main menu |

The whole-ship camera adjusts its distance to frame either hull. The berth camera holds its position beside the 68 m shuttle. R restarts the walk at the selected size. A fresh boarding session opens at 1,280 m. This trial has its own player and collision surfaces. [Windows size comparison](../../Docs/Testing/native-glacier-scale.json) and [first boarding walk](../../Docs/Testing/native-glacier-boarding.json).

### Delta Tree boarding test

Open **Aquila Boarding Test** and press **N** for Delta Tree. **Tab** frames the whole hull at combat distance. **V** outside frames the round terminal and Peregrine. **Tab** returns to the ramp. Walk straight down the ramp, cross **Arrivals 06**, pass through the two **Branch Airlock** frames and reach **Junction 01**. Its arms lead to the research and command doors. **R** replays the walk. Press **N** to compare Glacier Tongue from either orbit.

Delta Tree’s approved length is **1,280 m**. Peregrine measures 68 × 64 × 16 m aboard either ship. The desktop shortcut normally opens Glacier Tongue. A direct Delta Tree launch uses `-AquilaMode=Boarding -AquilaBoardingShip=DeltaTree`. [Submitted choice](../../reports/game-direction/inbox/20261125T012507Z.json) and [Windows playtest](../../Docs/Testing/native-delta-boarding.json).

### Reviewed exteriors in a separate Windows build

[Play the local boarding test](../../scripts/play-reviewed-boarding.cmd). Delta 270 opens first. Press **N** for Glacier 269, **WASD** to walk and **Tab** for the exterior. The launcher selects its own package and campaign directory. Both round trips used the normal boarding character. The dock clears each wing by 13.17 m on Delta and 39.00 m on Glacier. [Packaged measurements and frames](../../Docs/Testing/native-reviewed-boarding.json).

To reproduce the package from the prepared foundation assets and reviewed local exports, run `py -B scripts/ship-art-review/boarding_review_run.py build` from the repository root. Run the same command with `verify` for both walks. The verifier uses Unreal path following, captures the game viewport and compares both real journals.

### Peregrine’s automatic carrier survey

For the carrier walk, run `py -B scripts/ship-art-review/hangar_run.py play --walk`. Your character starts on Peregrine’s ramp and walks through the crew airlock automatically. Delta Tree’s assignment ends at the first branch junction. Glacier Tongue’s ends at the lift lobby. After stepping out of the ordinary passenger seat, the character also walks to that station from the marked boarding lane. **Mouse** or **arrow keys** orbit the character. Mouse left, right, up and down turn the view in those directions. The wheel sets a distance between 1.5 and 10 metres. **P** switches first and third person. **C** brings the orbit behind you. **G** detaches the camera while the character continues. **R** replays the visit. **N** switches carriers.

For manual walking, press **M** on foot. **WASD** moves relative to your camera. Press **M** again to let the character retrace the detour and resume duty. The yellow mannequin marks the player in this trial. Run `py -B scripts/ship-art-review/hangar_run.py verify --test crew` for the automatic visits, normal deck exits and manual handback. Use `verify --test walking` for the camera and manual walking route. [Packaged crew visits](../../Docs/Testing/native-automatic-crew-walk.json).

The isolated Windows carrier build starts at berth 01 on Delta Tree. Stay in the window seat to ride. Peregrine leaves after 12 seconds, samples a buoy and returns through the side gate. While parked, **F** switches between the seat and the marked deck spot. You can also board at the ramp. Use the **mouse** to look around, **V** for another view, **R** to restart boarding or **N** to try the other carrier. The five stored craft on each ship stay in their berths.

Move the **mouse** or hold the **arrow keys** to look around. Left and right turn continuously through the view directly behind your seat. In the seat, the horizon stays level. Tilt reaches 85° up or down, and you can keep turning sideways at either limit. A horizontal arrow completes one revolution in three seconds at normal speed. **C** recenters the angle and keeps your chosen zoom. In the window seat it faces forward. On the hangar deck it faces the berth. At other crew stations it levels the view at your current heading. Scroll the **wheel** to zoom.

**V** switches between the passenger seat and an orbit around Peregrine. The orbit follows the shuttle’s position. Your angle stays fixed in space through turns and banks. From the seat, your eye travels with the window while you keep looking in the direction you chose. The shuttle orbit starts at 100 m. Scroll down to reach 3 km or up to come within 48 m. A ship or wall can cross the view while your camera keeps its distance. When Peregrine is outside, turning into the carrier stops the camera at the hull. Reverse the turn to back away immediately. Scroll down for a wider orbit to get around the ship. The exterior camera keeps a five-metre margin around the whole carrier, including gaps between its outer plates. Once in space, it stays outside through departure and return. Selecting a parked shuttle afresh allows views inside the hangar. [Passenger orbit comparison](../../Docs/Testing/native-carrier-passenger-clearance.json). [Departure orbit checks](../../Docs/Testing/native-carrier-orbit-stop.json). The top-right readout shows the actual distance. The carrier orbit also reaches 3 km. [Packaged zoom checks](../../Docs/Testing/native-orbit-obstructions.json).

The outside camera aims through the middle of the selected shuttle’s fuselage. Inside Peregrine, the seat sits beneath the passenger. All four windows have a clear horizon past the shuttle’s own fittings. [Shuttle focus and window checks](../../Docs/Testing/native-shuttle-focus-cabin.json).

Peregrine’s outside view has **full vertical orbit** on both carriers. Press **V** from the seat. Hold **↑** or **↓**, or move the mouse vertically, to cross the roof and keel. Release to hold that angle as the shuttle turns. The ship can appear upside down after a crossing. **C** returns to an upright view behind Peregrine and keeps the selected distance. **G** detaches from the precise view you chose. [Default passenger launch checks](../../Docs/Testing/native-default-shuttle-orbit.json).

**G** detaches the spectator camera from any survey view. **W/S** fly forward and backward along your line of sight. **A/D** strafe. **R/F** rise and descend. Hold the right mouse button and drag to look, or use the arrow keys. The wheel sets cruising speed, starting at 60 m/s. Hold **Shift** for four times that speed. Releasing the movement keys parks the camera in space while the shuttle keeps flying.

Click a visible ship to orbit it, including a craft parked inside the hangar. **Home** follows Peregrine from any distance. While detached, **Tab** follows the current carrier and **G** restores the previous view. Your passenger stays in the shuttle or at their original station.

From the hangar floor, **V** cycles through the overlook, shuttle orbit and your own eyes. From a crew station, **V** follows Peregrine and returns you to your spot. **Tab** shows the full carrier. While outside, **V** switches between the carrier and its doors. **Tab** restores your previous onboard view. Both orbits reach above and beneath the ship.

From the repository root, `py -B scripts/ship-art-review/hangar_run.py play` opens the packaged game with an isolated save directory. Add `--ship GlacierTongue` to start on Glacier. Use `verify --test camera` for the default orbit. Add `--ship GlacierTongue` to check a Glacier cold start. The older `--full-orbit` switch also runs the upright comparison during camera verification. Use `verify` for the camera, four passive trips and the separate manual flight regression. The latter uses the hidden `-AquilaManualHangar` switch. [Upright camera checks](../../Docs/Testing/native-carrier-upright-camera.json) · [Passenger flight](../../Docs/Testing/native-passenger-survey.json).

### Delta Tree command bridge

Turn right at Junction 01 and follow the blue line into the Command lift. Press **F** inside the car. At the upper landing, walk into the circular bridge. The forward windows overlook the ship’s cannon and a shielded training drone.

Delta Tree opens fire on its own, even while you are still downstairs. Watch rounds cross the bow and flash against the shield. You can walk around and look freely. The shield recharges after ten hits, and the exercise repeats. Both views show the same rounds and target. [Packaged Windows checks](../../Docs/Testing/native-bridge-observer.json).

### Combat Simulator on Windows

**Engine-driven duel.** The Windows desktop shortcut **Aquila Combat Simulator** opens both ships under automatic thrust at 1×. **Watch Delta engines** follows Delta’s stern. The same button next selects Glacier and then frames both ships. **Cut Delta engines** removes all Delta thrust. Its current drift and spin continue until the helm regains power. **Restore Delta engines** reconnects the helm. **Replay duel** restarts both drives. The two dedicated turret comparisons include **Watch moving duel**. Each opens on its original fixed shot. [Packaged flight and measurements](../../Docs/Testing/native-carrier-propulsion.json).

Each carrier’s **Helm** line explains its current maneuver. Guns can call for a clear view. A carrier can protect its damaged side or approach an observed enemy opening. For the same event from both sides, open **Aquila Turret Power Test** and choose **Watch casing hit**. After impact, choose **Watch moving duel**. Both ships start moving with that damage and the current rounds still in flight. The regular moving duel uses the same decisions throughout. [Combat helm tests](../../Docs/Testing/native-carrier-combat-helm.json).

**Talk to the ship.** In Aquila Combat Simulator, both carriers can call out during battle. Open the intercom with **I**. Press **1** to ask how the ship feels, **2** to ask why it turned, or **3** to reassure it. From outside, **J** tunes the other ship. **M** mutes speech while the panel is open. Captions stay available. The ordinary match also carries Delta’s intercom.

**Carrier defenses.** In the moving duel, choose **Configure ship** and select a carrier. Click **Armor**, then a side to fit its extra belt. Select that side again to remove the belt. Click **Shield** to fit or remove the recharger. Each plate takes wear where shots land. The helm can turn a stronger side toward incoming fire. Shield charge comes back in pulses, faster between hits. **Cancel** returns to the same fight with those fittings. **Start duel** starts fresh.

**Fighters and decoys.** Both carriers start with two fighters. **Watch Delta fighter** follows the first berth. **Fighter 1 · Next** follows its wingmate. **Watch Glacier fighter** switches carriers. **Leave fighter view** returns to the wider duel. Fighters launch and return through the side gate automatically. Survivors rearm. Each fighter has its own rechargeable shield and hull. A lost fighter leaves three drifting pieces.

**Wing size.** Choose **Configure ship**, select a carrier, then open **Armor** or **Shield**. Choose **Embark fighter** or **Remove fighter** to change the roster by one, up to ten. Lost fighters stay lost until **Replay duel** starts a fresh encounter. Each carrier also has two echo decoys and two spare armor plates. A violet echo can draw away an incoming seeker.

While following a fighter, read its order and remaining cannon rounds beside the camera buttons. Both fighters cross to the opposing carrier. They circle it on separate paths, fire bursts and engage nearby hostile fighters. Each launches with 120 cannon rounds. Survivors return to rearm when empty, when recalled, after severe hull damage or when the fight ends. Returning fighters circle a busy gate. Airborne survivors rejoin their own drifting wreck if their carrier loses power.

### Next duel on Windows

After a moving simulator duel, wait for a single winner, the last incoming shots and all returning fighters. **Next duel** then appears beside **Replay duel**. Next duel saves the winner’s numbered berths, hulls, shields and remaining ammunition before service. Fighters in empty berths stay lost. The hangar automatically repairs and rearms survivors. **Esc** pauses service. The battle clock starts after the flight check. A carrier with no surviving fighters fights alone.

Both ships get standard fittings for the new fight. Only the winning wing carries over. The opposing carrier starts with two fighters. **Replay duel** still starts fresh from the selected fittings. A draw has no Next duel. The fixed comparison and campaign retain their own rules.

Each carrier keeps its latest simulator checkpoint. **Resume Delta Tree** and **Resume Glacier Tongue** appear in the main menu when that carrier has a valid save. Choosing Next duel again with the same winner replaces that carrier’s checkpoint. A failed save leaves the finished duel open. Neither campaign journal participates.

The local launcher uses a separate player folder under `.runtime/next-duel/player/NextDuel`. Automated cases each have their own isolated folder. From the repository root, use one of these commands with the [verified local build](../../Docs/Testing/native-next-duel.json).

```powershell
py -3.14 -B -X utf8 scripts/ship-art-review/next_duel.py --game .runtime/duel8/final/Windows/Aquila.exe --watch
py -3.14 -B -X utf8 scripts/ship-art-review/next_duel.py --game .runtime/duel8/final/Windows/Aquila.exe --menu
py -3.14 -B -X utf8 scripts/ship-art-review/next_duel.py --game .runtime/duel8/final/Windows/Aquila.exe --verify both
```

The last command uses six different starting configurations. Combat determines all damage and losses. Each case checks the second launch, fresh Replay behavior and an independent restart. See [Unreal play and capture](../../Docs/AI/Unreal/README.md#play-and-capture) for editor review.

### Open hangars and occupied cockpits

The [separate Windows build](../../Docs/Testing/native-fighter-player.json) includes the [refined fighters](../../Docs/Testing/native-fighter-finish.json), [approved Delta Tree and Glacier Tongue layouts](../../Docs/Testing/native-crew-runtime.json) and [delivery camera](../../Docs/Testing/native-gallery-follow.json). From the project folder, open one of these local launchers.

```text
.runtime\fighters40\Delta.cmd
.runtime\fighters40\Glacier.cmd
```

Each starts on foot with its own copy of the corresponding shared parts victory. Progress stays under `.runtime/fighters40/player/<ship>/NextDuel/`. Returning keeps that progress. Launch through the carrier shortcuts so the game uses these simulator saves. The [earlier build](../../Docs/Testing/native-shop-startup.json) still uses `.runtime/visual36/Delta.cmd` and `.runtime/visual36/Glacier.cmd` with progress under `.runtime/shared-parts/crew-player/<ship>/`. Both original victories remain separate.

Follow the lit floor through the hangar. Shop lettering sits on the wall beside the ramp. At the counter press **B** for a fighter. The camera rises and widens as the cart passes the freight doors. On the full walk, it settles back at eye level before delivery. The pilot boards after delivery. Follow the cart until the prompt appears. Hold **Z** for a closer look through the canopy and release to restore the gallery view. Press **R** to walk back. The pilot view requires an occupied fighter at the delivery berth. The quick gallery also offers this view. Manual controls and Android remain untested.

You can also join from the gallery as the cart passes the doors. The camera stays beside the fighter until you clear the doorway. It eases back to eye level as you catch up, even if delivery has finished.

In the [Windows checks](../../Docs/Testing/native-gallery-follow.json), Delta's hull was missing on the first late gallery visit and full walk. [Separate tests](../../Docs/Testing/native-delta-hull-visibility.json) reproduced both views when Unreal was still preparing the ship's graphics. At normal speed under the same four-worker limit, the complete fighter appeared on time, but the assembly sections were late. These tests left the player build unchanged.

The new build prepares the shop before the rest of the crew route. The shop gives its graphics priority, including the hidden assembly pieces. The pilot waits for the delivered hull to be ready to draw. Neither ordering nor delivery waits. In [two-worker Windows trials](../../Docs/Testing/native-shop-startup.json) with an order on the first shop frame, both carriers showed all three sections within one game second. Results can vary by machine and cache state.

The following checks use the Windows Development build. Check both live journals before authorized launches. Never simulate input. The runners use private saves and the game's own actions.

```powershell
$game = '.runtime/fighters40/build/Windows/Aquila.exe'
py -3.14 -B -X utf8 scripts/ship-art-review/gallery_check.py --game $game
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game $game --check-route both
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game $game --verify both
py -3.14 -B -X utf8 scripts/ship-art-review/shared_parts.py --game $game --verify both
```

The gallery runner starts with a real-time order when Unreal automation begins, then runs early and late entries at a fixed step. The first run measures how soon all three assembly pieces draw. The separate first-frame measurements used isolated copies with temporary instrumentation. The fixed-step checks wait up to 60 real seconds for shop graphics. The game still takes 26 seconds to deliver a fighter. Use `--carrier Delta --timing Late` to select a single visit. For the gallery or the full walk, `--graphics-workers 2` or `--graphics-workers 4` limits preparation in that test process only.

Check the gallery frames under `.runtime/gallery-check/` and walk frames under `.runtime/crew-route/`. Read the graphics section in each `verified.json` alongside the images. A recent draw alone cannot prove an unobstructed view.

The crew meshes are local. For a separately authorized rebuild, start from the verified Blender scenes and an empty output folder. Use Blender 5.3 in background mode with auto-execution disabled and [the kit exporter](../../scripts/ship-art-review/crew_kit_export.py). Pass the fresh output directory after `--`. Build the target editor with Epic Launcher 5.9. With the editor closed, run [the kit loader](../../scripts/ship-art-review/crew_kit.py) with that folder and `--project` pointing to the intended Aquila project file. Verification is the default. Use `--install` only for a first import into a project without either crew kit. The loader verifies the saved meshes in a second process. Keep the seven prepared materials in the separate packaging project.

### One set of parts for two jobs

The [shared parts build](../../Docs/Testing/native-shared-parts.json) adds turret orders to the Windows simulator. Both jobs use the same shop. The player shortcuts in <code>.runtime/parts17/</code> are <code>Delta.cmd</code> and <code>Glacier.cmd</code>. Each first visit copies a verified victory. Returning preserves that carrier’s private progress. The earlier builds below still show their own milestones.

Each ship has one set of parts for this trial. In the shop or at the counter, choose **Build fighter** (**B**) or **Build turret** (**T**). Each targets the lowest numbered vacancy of that kind. Choose **Save parts and fly** to keep the set. A shop order reserves it immediately. The 26-second job continues while you watch from either room. **Save and exit** pauses the job until the next visit.

Follow the fighter cart to the hangar or watch a numbered case reach deck dispatch. The second job ends at dispatch. The freight lift remains a proposal. Only the delivered order changes the next duel’s roster. Existing fighter service stays automatic. A new service header shows both counts and parts remaining.

Run the comparison from the project folder. Each carrier starts with one turret slot open. The duel determines the fighter loss. The check requires one returning fighter, then compares both jobs and saving the parts in three separate copies of that win.

```powershell
py -3.14 -B -X utf8 scripts/ship-art-review/shared_parts.py --game .runtime/parts17/ready/Windows/Aquila.exe --verify both
py -3.14 -B -X utf8 scripts/ship-art-review/shared_parts.py --game .runtime/parts17/ready/Windows/Aquila.exe --play Delta
py -3.14 -B -X utf8 scripts/ship-art-review/shared_parts.py --game .runtime/parts17/ready/Windows/Aquila.exe --play Glacier
```

### Machine shop on Windows

Use the [shop build](../../Docs/Testing/native-machine-shop.json) for this prototype. In a moving duel choose **Machine shop** after recovery. Each carrier starts with parts for one replacement. **Build fighter** spends those parts once on the first empty berth. **Save parts and fly** keeps them for later. Ordinary **Next duel** still skips the shop. Replay resets the trial.

Work takes 26 seconds of simulator time. **Hangar view** watches the destination. **Walk gallery** follows the delivery if a job is running. Use the mouse to look, WASD to take over, **F** to follow and **Tab** to return to the shop controls. **B** orders, **V** enters the gallery and **P** pauses. The job continues away from the cart. **Save and exit** stops work until you resume. The game saves progress each second and at departure. The replacement only joins the wing at delivery. **Next duel** then starts automatic service.

The local shortcuts use a copy of each ship’s earlier one-survivor victory. Each keeps progress under its own `.runtime/machine-shop/player/<ship>/NextDuel` folder. Original simulator saves and both match journals stay separate. Run from the repository root.

```powershell
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game .runtime/shop13/final/Windows/Aquila.exe --visit Delta
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game .runtime/shop13/final/Windows/Aquila.exe --visit Glacier
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game .runtime/shop13/final/Windows/Aquila.exe --verify both
```

The last command starts separate games, earns each victory and closes mid-job. A fresh Windows process resumes each job and checks launches in duel two, parts in duel three and the Replay reset. The round 13 build has a standalone gallery. Use the newer build below for the connected deck.

### Crew route to the machine shop

The [connected Windows simulator](../../Docs/Testing/native-shop-route.json) loads the reviewed carrier interior and the workshop together. The original gallery and shop buttons remain available. **Crew route** or **J** starts a continuous walk from Delta Tree’s Junction 01 or Glacier Tongue’s lift lobby. The amber or blue line leads from the airlock past Peregrine and up the ramp. The distance counts down to the shop.

Wait at the empty cart until **B** appears. Press **B** to order one replacement and follow the cart. Press **R** at the shop or delivery gallery to walk back. You can also return without ordering. Use the mouse to look around. **WASD** takes over walking. **F** retraces a detour and rejoins the route. **Tab** exits the walk to shop controls. Choose **Next duel** when ready.

The shortcuts under `.runtime/route15/` use one private player save per carrier under `.runtime/crew-route/player/`. The first visit copies the corresponding verified round 9 win. Later visits keep progress. The check uses fresh copies, one character per round trip, the ordinary shop actions and an automatic return.

```powershell
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game .runtime/route15/ready/Windows/Aquila.exe --walk Delta
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game .runtime/route15/ready/Windows/Aquila.exe --walk Glacier
py -3.14 -B -X utf8 scripts/ship-art-review/machine_shop.py --game .runtime/route15/ready/Windows/Aquila.exe --check-route both
```

**Two-battle hangar exercise.** This separate Windows simulator mode leaves normal duels and both campaign journals alone. Two fighters fly, then a scripted hit destroys one and damages its wingmate. The carrier saves the surviving fighter in its original berth before repairs. After loading the save, watch the carrier repair and rearm it automatically. Only the survivor launches. The exercise stops at its first burst in battle two.

From the repository root, choose one carrier. These commands use the verified local 5.9 package.

```powershell
py -3.14 -B -X utf8 scripts/ship-art-review/hangar_trial.py Delta --game .runtime/hangar386/package-clean/Windows/Aquila.exe --watch
py -3.14 -B -X utf8 scripts/ship-art-review/hangar_trial.py Glacier --game .runtime/hangar386/package-clean/Windows/Aquila.exe --watch
```

Press **Esc** to pause or resume. Once complete, press **R** to replay from the pre-repair save. To start there directly, add `--reopen` followed by that carrier’s `HangarTrial` directory. The [Windows test record](../../Docs/Testing/native-carrier-hangar-trial.json) lists both checkpoint paths. Without `--watch`, a fresh run also reopens the save in a separate process and checks both runs. Each new run gets a separate folder under `.runtime/hangar-trials`.

For a new package from the same content, run the following in an isolated build copy after compiling the editor. It prepares the imported fragment materials and rebuilds the impact material. Package that copy and pass its executable to `--game`. Check the runtime log for material substitutions as well as the cook log.

```powershell
py -3.14 -B -X utf8 scripts/ship-art-review/aquila_engine.py --headless -run=AquilaContent -ImpactMaterialOnly -NullRHI -nosound -stdout -FullStdOutLogOutput
```

**Final transmission.** A dying carrier can interrupt either intercom channel, including with the intercom collapsed. Delta asks if the captain can hear her. Glacier asks the captain to stay. With voices muted, the caption still appears. The fatal impact stays alight as secondary breaches vent along the ship for six simulation seconds. Incoming rounds can still burst on its hull until the final explosion. **Replay duel** restores both ships.

In the whole-ship simulator, regular rounds burst on the first charged shield surface they cross. Phase rounds can pass the shield and burst on the first piece of metal they strike. Shots that miss the ship stay in flight.

**Carrier wrecks.** The explosion separates the painted bow, decks, bridge and drives into seven identifiable sections. Fire stays attached to the exposed breaks while the sections coast and tumble. Individual fires die down over 19 to 48 simulation seconds. The large pieces keep moving until the encounter changes. Pause freezes their motion. Replay starts both carriers intact. Reviewed carrier preparation rebuilds the sections from the same hull exports and binds their original finishes.

The Windows intercom plays 19 local recordings per ship. A caption shared by both ships selects the performance for the tuned carrier. The local Windows voice covers a line without a recording. The shuttle audition and first-contact acting study are separate from this dialogue. [Packaged voice checks](../../Docs/Testing/native-carrier-cast-intercom.json).

Windows content preparation reads the approved stereo masters. To restore only the voices, run `py -3.14 -B scripts/ship-art-review/cast_intercom.py prepare` before packaging. Add `--archive "path/to/Aquila-Ship-Dialogue.zip"` to restore from the downloaded recording bundle. Preparation checks each source against its casting receipt.

**Visit the hologram.** In the simulator, **K** takes you to the tuned ship’s AI core. Walk with **WASD** and look with the mouse. **F** opens its weapons table. Close fittings to return to your spot, or press **K** from the core to return to the bridge. **Tab** returns outside. Both logic racks show the current helm skills. Each ship remembers the conversation until the next encounter. [Windows voice and room checks](../../Docs/Testing/native-carrier-intercom.json).

**Turret power test.** The **Aquila Turret Power Test** desktop shortcut opens Glacier Tongue at 1×. The camera frames two guns on the same deck. Both fire automatically. **Replay duel** restarts the current shot. **Watch casing hit** or **Watch power hit** changes the shot. The ship button switches between Glacier Tongue and Delta Tree, keeping the selected case. From the regular simulator, choose **Configure ship**, select the carrier and choose **Watch power test**. Direct entry uses `-AquilaMode=Simulator -AquilaWatchTurretDuel=GlacierTongue -AquilaReceiverTest=Power`. The other accepted values are `DeltaTree` and `Casing`. [Paired Windows exchanges](../../Docs/Testing/native-carrier-turret-power.json).

**Delta Tree turret damage trial.** In the round 332 Windows build, choose **Turret damage trial** from fitting. Direct entry uses `-AquilaMode=Simulator -AquilaDuelSetup -AquilaTurretTrial`. The tour plays eight cases at normal speed. Choose **Stay on this case** and **Replay** to repeat one. **Inspect turret** centers the gun. Right-drag or use the arrow keys to orbit and scroll to zoom. **Show carrier deck** places the same gun back on the ship. **Back to fitting** returns to the original duel. The trial owns its magazine, damage and clock. [Windows checks](../../Docs/Testing/native-carrier-turret-trial.json).

On the playtest PC, double-click **Aquila Combat Simulator** on the Windows desktop.

The reviewed guns have independent yaw, a center hinge and paired telescoping lifts. Each fitted head uses its carrier's plating. The local review uses the same parts as Windows. Click a ship's right pane to fly, or choose Full joint travel to inspect both axes. [Animated carriers and checks](../../Docs/Testing/native-carrier-articulation.json).

Fitting, boarding and new matches load the reviewed carrier hulls with 60 installed turrets per ship. Each deck has 30 mirrored pairs. Delta’s replacement burst turrets flank the bow observatory. Glacier’s forward pair uses kinetic cannons. Open the isolated fitting room with `py -3.14 -B scripts/ship-art-review/hangar_run.py duel`. Choose **Start duel** to watch automatic combat. To start at the bridge windows at normal speed, launch with `-AquilaMode=Simulator -AquilaDuelAboard`. [Mounts and Windows checks](../../Docs/Testing/native-carrier-batteries.json). The fitting screen exposes the guns. During cruise, painted hatches conceal them. Each ship deploys its turrets before firing and stows them when the engagement ends. Full travel takes 1.5 seconds in either direction. [Retracting turrets and Windows checks](../../Docs/Testing/native-carrier-stowing-turrets.json).

During combat, each twin barrel flashes and slides back on its own shot. The heavy kinetic cannon returns more slowly. To capture both gun types at normal speed, run `py -3.14 -B scripts/ship-art-review/hangar_run.py verify --test volley`. This launches the isolated simulator with a fixed exterior camera. [Windows firing review](../../Docs/Testing/native-carrier-firing.json).

Choose **Configure ship**, fit either ship, then click **Start duel aboard**. The fresh duel starts at 1× on Delta Tree’s bridge. Press **N** to walk on Glacier Tongue’s command deck. Press **N** again to return to your last position and heading on Delta Tree. **Tab** takes you outside and back to the last surviving bridge you visited. **Watch from bridge** also rejoins a running or paused fight. Both crews keep firing. Each window sill flashes cyan for its own shield and amber for armor or hull hits. Losing the ship you are aboard returns you to the exterior. **Replay aboard** starts a fresh fight with both fittings. For direct fitting entry, use `-AquilaMode=Simulator -AquilaDuelSetup`. [Two-bridge playtest](../../Docs/Testing/native-two-bridges.json) and [original bridge duel](../../Docs/Testing/native-bridge-duel.json).

The panel shows the fitted gear under each ship’s name. By default, Delta Tree fires standard rounds from twin burst turrets and has light plating. Glacier Tongue fires standard rounds from one kinetic cannon and has reinforced armor. Both start with an energy shield.

Choose **Configure ship** and select Delta Tree or Glacier Tongue. **Clear fitting**, beside their names, strips the selected ship immediately. All equipped ports empty. Turret bodies return to that ship’s stock with standard rounds and no chips. Armor, shield and Reserve Capacitor come off. You can clear either ship while the duel is running, paused or over. **Cancel** closes fitting. When you reopen it, the ship is still bare. [Windows fitting checks](../../Docs/Testing/native-live-fitting.json).

Four distinct turret models turn in place around the ship. Click a model, then click a numbered port on the hull. The selected turret appears on that port immediately. Click more ports to place the same type. Choose **Done placing**, or click the selected model again, to inspect ports. Cyan marks fitted ports. Amber marks the selected part.

Hover over a floating turret to see it fire at a miniature reinforced ship above the fitting hull. Click the turret to keep the example playing while you change ammunition. Hovering a different model temporarily shows that gun. Leaving it returns to the selected gun. **Done placing** releases the selection. The description scrolls toward the nearest screen edge, holds its final phrase for one second, then repeats.

The training shield lasts two hits from the selected gun. Standard rounds knock it down and stop on reinforced armor. Piercing rounds knock it down, then damage the hull. Phase rounds cross a charged shield and stop on the armor. The two plasma guns show their own bolts. A fitted interception chip also demonstrates an incoming round. The example repeats independently of the duel and its save.

A selected port supplies its ammunition and chip. Preview ammunition chosen for a different kinetic model or an empty port follows the next successful placement. Choosing ammunition for a matching fitted turret changes the rounds it will fire next. [Windows firing previews](../../Docs/Testing/native-firing-preview.json).

Each reviewed hull starts with all 60 ports occupied. Select **Choose mount** to reach a numbered fitting, including overlapping ports in the current camera view. Refitting an occupied port keeps its ammunition and chip. Placing on an empty port uses a spare. With no spares, the port still opens. Choose **Move a turret here**, then click the source turret, or **Borrow full lab stock** to supply one body per port. **Return turret to stock** frees a port. Chip and inventory actions sit below the ship while a numbered port is selected. [Windows fitting checks and views](../../Docs/Testing/native-turret-gallery.json).

For a burst turret or kinetic cannon, click a floating round or its name below the hull. **Standard** is a brass capsule, **Piercing** is a long silver dart, and **Phase** has violet shards inside two open rings. The selected round gets a marker, and the live turret example uses it. [Windows ammunition model checks](../../Docs/Testing/native-round-models.json).

Phase rounds open a small cyan ripple as they cross a charged shield. The tracer continues through the ring and shield charge stays steady. Light and prism plating take the hit. Reinforced armor stops phase and standard rounds. Piercing rounds drain shields first and can damage reinforced armor. Plasma weapons carry their own bolts.

Click **Armor** on either hull, then click a rotating sample. Light plating has slim silver plates, reinforced armor has copper-edged ribs, and prism plating has violet facets. The hull immediately takes the selected finish. Prism plating stops plasma.

Click **Shield** to see the active shell. Fit the blue **Standard shield**, then optionally click the amber **Reserve Capacitor**. Click the capacitor again to remove it. **No shield** removes both pieces. On the first depletion each duel, the capacitor restores 100 shield points. Excess damage uses that charge first. The amber cells go dark when spent. Phase rounds bypass the shield and leave the reserve alone.

**Replay duel** rearms installed capacitors. [Windows defense checks](../../Docs/Testing/native-defense-fitting.json).

An **interception chip** lets a turret shoot incoming kinetic rounds, phase rounds and plasma bolts. A cyan shot and flash mark a successful interception. After the opposing ship explodes, the survivor’s chipped turrets keep engaging incoming rounds as their guns become ready. Rounds that arrive first can still damage or destroy the survivor. The **Intercepted** count records each successful defense. [Phase rounds and final-volley checks](../../Docs/Testing/native-phase-rounds.json).

Fitting holds the duel clock. Closing it preserves hull damage, rounds in flight and the previous pause state. **Start duel** and **Replay duel** begin a fresh fight using both ships’ current equipment, including empty mounts. [Windows fitting and interception checks](../../Docs/Testing/native-ship-fitting.json).

The duel starts at **8×** speed. Click the speed button for **1×** or use **Pause** to inspect a hit. A powered shield has a faint blue rim fitted to the hull. It flares where a shot lands. The last ripple fades when the shield fails. Gold sparks mark a deflection. A penetrating hit flashes orange against the plate. Either ship explodes when its hull reaches zero.

Delta Tree and Glacier Tongue each project their own continuous hull surface at 108% scale. The shield follows the deck, bow and stern in the duel, expedition and fitting range. The small cyan phase ripple marks the crossed face. Use **Replay duel** to see it again. [Windows profiles and replay checks](../../Docs/Testing/native-carrier-conforming-shields.json).

A stopped round flashes blue-white at the contact point. A dim wave travels along the shield. A damaging hit on exposed hull throws orange sparks and painted metal fragments off the plate. A phase round can show both its cyan crossing and a later orange strike. [Normal-speed comparisons on both ships](../../Docs/Testing/native-carrier-impact-colors.json).

Both speeds use the expedition's projectile and damage rules. **Main menu** discards the fight. Choosing Play Match afterward opens the saved expedition. The arena never loads or writes its journal.

The [two-ship fitting checks](../../Docs/Testing/native-arena-loadouts.json) record the earlier equipment and shield comparison on both ships. The [original simulator verification](../../Docs/Testing/native-combat-simulator.json) records the initial ammunition outcomes.

For direct development launches, use `pwsh -NoProfile -File scripts/native.ps1 -Action Run -Mode Simulator`. The packaged executable accepts `-AquilaMode=Simulator` too. An explicit `-AquilaSaveDir` by itself retains the existing direct match launch. Add `-AquilaMode=Menu` or `-AquilaMode=Simulator` to enter that mode with a specific match directory.

Add `-AquilaPreviewShield` to a direct simulator launch to pause once at the first shield strike. **Resume** plays the rest of the duel normally.

### Match controls

Match flight and bridge views open with the entire interface hidden. Press **H** to show the command panel and **H** again to dismiss it.
The panel groups ship status, expedition, navigation, tactical, view and save controls. Opening or closing it preserves the simulation clock.
On touchscreens, touch the view with two fingers to reveal the controls. **Hide menu** clears the whole display.
Navigation, Weapons and Expedition use large touch tabs. Bridge, Pause/Resume and Hide menu sit above them when open.
Phone text uses a bold, bright face with a dark shadow; buttons have larger touch areas and device safe-zone margins.
The phone uses a 960×480 reference canvas for finger-sized controls. Windows centers its panel inside a 1600×900 reference canvas.
For an offscreen desktop layout preview, add `-AquilaTouchUI`; a preview is not physical-phone input evidence.
The main exterior view is a free RTS observer. It opens near Delta Tree, facing the surrounding space. The ship keeps flying under its own helm while the camera stays wherever you leave it.

| Windows control | Action |
| --- | --- |
| W / S | Fly forward or backward along your line of sight. Aim up to climb or down to dive. |
| A / D | Strafe left or right. Hold Shift with any movement key for faster flight. |
| Middle-drag | Pan across the horizontal plane. Panning or using a movement key releases a followed ship. |
| R / F | Raise or lower the observer. |
| Left- or right-drag | In free view, turn in place. While following, orbit the selected ship. |
| Mouse wheel | In free view, move along your line of sight. While following, move closer to or farther from the ship. |
| Click a ship | Follow that ship. Delta Tree and the active Glacier Tongue can both be selected. The exterior follows its position. Releasing a drag holds your chosen world angle and zoom through turns and retargeting. |
| Click empty space | Release follow at the current viewpoint. Home or **Find Delta Tree** follows the flagship again. |
| C | Enter Delta Tree’s first-person bridge. WASD walks and dragging looks around. Press C again to return to the exterior view you left. |

The arena opens facing the midpoint between the two ships. It starts in free view. The exterior pointer allows selection while the command panel is hidden. Camera movement and orders are independent. Open **H** to give Delta Tree an order in a match, including while observing Glacier Tongue.
On touch, drag to pan and tap a ship to follow it. Dragging then orbits that ship. Tap empty space to release.
The touch menu’s **Camera** tab offers zoom, free-view rotation and a shortcut back to Delta Tree. On the bridge, the movement buttons walk.
Exterior observation and mouse look also work while paused. Resume the expedition clock with Escape or the Pause / resume button.
Escape or Pause stops simulation. Losing focus/suspending saves locally and pauses; explicitly resume on return.
Weapons acquire and shoot automatically. Standard rounds drain shields but bounce off Glacier Tongue's armor.
Select piercing ammunition to penetrate. Hold fire stops new launches while flying rounds remain live.
Practice can be reset outside an active expedition. It has unlimited ammunition and grants no salvage.

### First expedition: Vesper Echo

1. Choose **Investigate signal**, or press E. Delta Tree travels automatically to a seeded signal 500 km away.
2. Within 8 km, a 90-second survey reveals an armed contact. Moving away pauses the survey; the expedition button resumes the route.
3. Weapons acquire and fire automatically. Choose positioning orders, hold fire or ammunition; standard rounds cannot penetrate armor.
   Expedition damage is paced for a deliberate engagement. Shot travel, contact tests and defense compatibility remain unchanged.
4. After the target is disabled, choose **Recover salvage**. Within 6 km, drones recover the wreck over 45 seconds.
5. Completion grants 120 salvage once. **Refit port turret / 100**, or U, purchases Mk II: +50% impact damage on that turret.
   Starboard stays Mk I, 20 salvage remains, and the refit cannot charge twice. The port mount gains a visible cyan panel.
6. Save or close, then reopen to retain the mission, rewards and refit. **Next signal** retains gains; failed missions can be retried.

Hold and withdrawal remain player decisions. Practice cannot interrupt an active expedition or erase its progress.
The automated baseline completes in 547.35 simulated seconds (9.12 minutes), without menu decisions or pauses.
The design target remains roughly 10–15 minutes of player time; human pacing needs a playtest.
The prototype offers one repeatable encounter and one upgrade. The planned [standalone match](../../knowledge/game-direction.md#standalone-matches) pits the player against an expanding computer rival.

## Design boundaries

- Gameplay positions use meters. Exterior rendering uses 0.1 cm per meter and the observer’s focus as its origin.
  The separate bridge uses ordinary centimeter dimensions; its interior need not fit the exterior exactly.
  This backdrop and bounded navigation do not yet port the browser's infinite sectors, shuttles or planet descent.
- Combat uses a 120 Hz fixed step, bounded catch-up, swept contacts, at most 160 rounds and 64 recent cosmetic contacts.
  Visual quality does not change damage. Two burst turrets, ballistic enemy fire and shield/armor compatibility are present.
  Shield, plating and destruction effects follow presentation time at either duel speed. Each of the four guns has its own fitted mesh. Recoil remains open.
- Desktop and touch command widgets are authored in Slate. The Windows camera uses relative mouse motion beneath the command buttons.
  The earlier Galaxy input checks cover the foundation. Physical touch on the new expedition remains open.
- Owner's first phone playtest found menu text too small. The larger layout is installed; owner confirms reading and tapping comfort.
  Actual phone checks caught clipped labels: movement buttons now fit Forward, and the hidden-menu button reads Menu.
- Shared rendering baseline disables Nanite, Lumen, virtual shadow maps and ray tracing.
  Desktop captures do not prove mobile frame rate, heat, battery use, memory stability or store readiness.

## Local save contract

New matches with the armed carriers save both turret racks, firing clocks and in-flight weapon identities in version 4. Earlier journals keep their recorded starter loadouts. The fitting-room duel runs separately from both expedition journals.

Campaign revisions are UTF-8 JSON under Unreal's project `Saved/Campaign/` location.
Each commit writes a unique pending file, then renames it to an immutable revision. Earlier revisions are retained.
Version 3 stores world seed/generator version, ship/enemy state, navigation, ammo/modes, victory count and flying rounds/clocks.
It also records expedition identity/phase, signal, survey/recovery timers, claimed completion, salvage, port upgrade and each shot's launch damage.
Reward/completion and upgrade/debit each share one revision. Phase changes and commands save immediately; ordinary autosave remains every 30 seconds.
Profile/campaign and revision identifiers are UUIDs; parent links establish ancestry independently of device timestamps.
No credentials, graphics preferences or device controls are stored in campaign data.
Version 1 migration supplies safe defaults for missing projectile clocks. Versions 1/2 retain combat and start with no expedition rewards or upgrades.
Newer, malformed or unsupported saves never mutate live state.
Loading a corrupt revision or divergent tips pauses automatic writes and retains all files for review.
Conflict-selection UI, journal retention/compaction, account linking and cloud transport are not implemented.
No upload, cross-device sync or store ownership is implied by a local save. The UI says cloud is not connected.
Pending-file recovery tests do not establish survival under physical power loss or damaged storage.

## Evidence and repeatable captures

See [native verification](../../Docs/Testing/native-foundation-verification.json) for the exact checks and remaining gaps.
The [mobile UI receipt](../../Docs/Testing/native-mobile-ui-verification.json) records the installed layout, input checks and owner feedback.
The native automation groups cover combat travel and defenses, ammunition switching, timing, navigation, migration and save conflicts.
Expedition groups cover completion, commands, failure, rewards and upgrade damage. A separate contact test checks shield overflow, near-side contact and one destruction event per ship.
See the [expedition receipt](../../Docs/Testing/native-expedition-verification.json) for current builds, isolated captures and evidence limits.
Phone testing caught older standard rounds setting the armor block after piercing ammunition was fitted.
Blocked impacts still do no hull damage, but cannot stop the current piercing loadout or show an incorrect refit instruction.
Earlier saves with the stale flag also continue firing correctly; the save format is unchanged.
Tests use unique directories under `Saved/Automation/`, preserving player saves.
Render captures use Unreal's screenshot request with `-AquilaCapture=<absolute PNG path>` and `-AquilaExitAfterCapture`.
Offscreen captures need `-ForceRes` alongside `-ResX`/`-ResY`; verify actual PNG dimensions before judging UI scale.
Use `-AquilaSaveDir=<isolated directory>` to separate evidence runs from player saves.
The packaged Windows test `Aquila.Input.CombatFeedback` runs with `-AquilaDuelTest -AquilaMode=Simulator` and an isolated save directory. Add `-AquilaFeedbackFrames=<output directory>` to capture the duel viewport at 24 frames per second around shield contact, plating hits and both defeats. [Combat feedback evidence](../../Docs/Testing/native-combat-feedback.json).
Optional `-AquilaDemo=bridge` or `-AquilaDemo=combat` selects a capture scene through code, not actual mouse/touch input.
Those switches are development conveniences, not proof of input-device operation.
The entry map can offset the pawn at spawn: cameras and scene geometry must share pawn-local coordinates.
Early scene commands cannot save until the game mode has selected its save directory.
