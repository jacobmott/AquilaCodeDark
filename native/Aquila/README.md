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
pwsh -NoProfile -File scripts/native.ps1 -Action Run
```

**Optional broad editor suite** — `pwsh -NoProfile -File scripts/native.ps1 -Action Test`. Use [targeted checks](../../knowledge/development.md#choosing-checks-without-extra-launches) for routine changes. Compare shipyard framing in the required full playthrough. No separate preview launch needed.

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

In **Aquila – Extraction**, select the small deck robot at dispatch. The robot leaves Peregrine’s ramp and crosses the crew airlock automatically. Delta Tree’s assignment ends at the first branch junction. Glacier Tongue’s ends at the lift lobby. After leaving the ordinary passenger seat, the robot drives to that station from the marked boarding lane. **Mouse** or **arrow keys** orbit the robot. Mouse left, right, up and down turn the view in those directions. The wheel sets a distance between 1.5 and 10 metres. **P** switches first and third person. **C** brings the orbit behind you. **G** detaches the camera while the robot continues. **R** replays the visit. **N** switches carriers.

Press **M** on deck to take over. **WASD** moves relative to your camera. Press **M** again to resume the assignment. **Escape** returns to dispatch. The [older survey trial](../../Docs/Testing/native-automatic-crew-walk.json) used a temporary mannequin. The [AI core](#ai-core-on-windows) can also link directly to a scout.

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

### PvE Extraction on Windows

Start **Aquila – Extraction** from Windows Start. Click the central jump gate for **PvE Extraction**. Hover over the circled **i** for a name or instruction. This mode uses the same star charts as Star Atlas, with a separate fleet and real-time waves. **Star Atlas** still opens the original patrol sandbox. Use one game window at a time for the local profile.

#### Kestrel timber contracts

At a founded base press **K**, or choose the floating survey robot at the station. These short contracts come with the dropship Kestrel, one logger, one guard and one equipment mount. You can change your plan up to launch.

1. Choose **1** for Verim’s Kedom 4 or **2** for Iodoth’s Thalsir 3. The second bomber can destroy an unprotected dropship.
2. Drag the guard to the logger or Kestrel. You can also tap the drone, then tap a vehicle, or press **1** or **2**. It fires at a practice target beside its post. Tap the center dock to clear its order.
3. Choose **A** for armor or **C** for the cargo rack. Armor stops one hit and leaves room for three logs. The extended rack holds five. Watch the plates on the engines or the two extra bays on the roof.
4. After practice fire, look for the attacker your guard cannot stop. Follow its path to the exposed vehicle. An arc shows where armor absorbs the hit. A cross marks a loss. Check the warning at the lever. On Thalsir 3, **A** protects the hull or **2** moves the guard to the ramp. A lost logger leaves two logs aboard. A lost dropship returns nothing.
5. The globe or **Esc** returns to the chart and clears the draft. Tap or pull the separate left lever, or press **Enter**, to commit. The lever still works with a dangerous plan.
6. Drag empty space to orbit and press **Home** to center. During flight **Esc** leaves for the menu and saves the locked run. Return to PvE Extraction to resume. At the result, **Enter** starts planning again and **Esc** returns to base.
7. A safe load earns one sealed crate. Open the Timber Crate in the Treasure Room to learn the wood type. Use the current build for active contracts and new cargo saves. Older packages cannot read those records.

This contract has its own equipment. It does not consume a fleet hull or grant one on completion. Existing open expeditions, mining, crew recall and practice remain independent.

#### Game dials on Windows

Open **Aquila – Extraction** or **Aquila – Forest Practice** from Windows Start. Press **F10** or **Insert** to open or hide the game dials. Play continues, including enemy waves. You can set them in the menu first. Voiced orbital meetings close the panel automatically.

1. Choose a group or use **Page Up** and **Page Down**. Pick a row with **Up** or **Down**. Drag a bar, turn the wheel over a row, or press **Left** or **Right**. Hold **Shift** with **Left** or **Right** for five steps. Use the keyboard when a camera captures the mouse.
2. The amber tick marks the default. The handle stays on your trial value. Use **Q** or the row's button to switch that dial between trial and default. **End** or **Compare all** switches the entire panel to defaults. Use the same control to return. Editing resumes live settings.
3. **Backspace** or right-click resets a row. **Shift + Backspace** resets the group. **Shift + 1**, **2** or **3** stores the whole live setup in that slot. Press the number alone to load it. Shift-click also saves. An empty slot has no effect.
4. Hide the panel to give those keys back to the game. **Esc** closes the panel first. Your dials stay active. Personal setups and current values save locally. **Session only** means the existing settings file could not be safely updated.

For example, in **Extraction**, raise **Gate warning** to twelve seconds. Follow a crew and press **Q** before the next wave. The warning returns to three seconds. No enemy moves sooner. Forest Practice has its own ten dials for the landing, including its own warning, early orders and hit detail. Hide the game dials before using its number keys.

[All nine groups and when changes take effect](../../Docs/Plans/FEATURE_DIALS.md#game-dials-in-normal-play)

**Combat and delivery cues**

The [game-wide technique review](../../Docs/Plans/FEATURE_DIALS.md#game-wide-review) explains where these cues apply. Use the current **Aquila – Extraction** menu for this build. Earlier standalone shortcuts keep their original builds.

See the [guide by player action](../../Docs/Plans/HYPERCHO_COVERAGE.md) for the workshop, rescue, carrier and walking changes.

* Compare the next hull goal on the chart and at the station. Check a fitting before ordering to see its effect on the entire loadout. Freight shows stock at both ends of the trip.
* During a break, check whether repairs can finish before the next wave. On the ground, compare the predicted return with the next wave before calling a crew. A lead still leaves you exposed to enemies already on the field.
* In the workshop, check remaining parts or shortages before ordering a replacement. In the Treasure Room, only eligible supplies count toward the vacuum kit. Sealed timber still hides its species.

* During defended logging or mining, the gate signals three seconds before its next wave. A bearing points to the most urgent threatened ship outside your view. **AT RISK** means an enemy is close. **HIT** means damage landed. Watch the tool or switch back to the pads with **1**.
* **J** calls the main ship and **N** calls Kestrel in the fleet. A recall up to 0.2 seconds before a legal pickup waits for that pickup. Loss, departure or leaving the game cancels a pending order. Only issued orders enter the save. **N** at the mine still orders another load.
* In orbital combat a diamond closes beside the health gauge when a battery finishes reloading. It can be ready without a target. Amber marks on the overhead clock count down the final five seconds before the next wave.
* In the shipyard a build shows what will remain or how much more it needs. The workshop shows the time until handoff. The Treasure Room shuttle counts down each stage of a trip.

**Flying through the charts**. On arrival the camera glides past the instruments. Right drag to look around. Use **WASD** to fly, **Q / E** to descend or rise, **Left Shift** to boost. Scroll toward or away from the pointer. The instruments stay behind as you fly. **Home** or middle click returns you to them. Look behind you for more destinations.

**Scouting**. Click a glowing instrument to set a minimum. Its teeth show the current setting. Gold lights meet every selected limit. The count covers all 2,048 galaxies, then the current sector's 1,024 stars. Click a light to travel directly, even to a dim destination. **Prev** and **Next** or the left and right arrows move the sight through the results. Click the dish above the jump gate to face the current result. **Warp** or **Enter** travels to that marked result. **Clear filters** affects the current layer only.

Select a planet on the chart or on the curved sample rack. Compare ore per trip, crate capacity per delivery and both incoming waves before committing to a ship. Left and right arrows cycle planets. A preview assumes enough space in the hold. The first mining delivery needs 30 seconds of active mining. While scouting, the upper breadcrumbs return to earlier maps. [Chart checks](../../Docs/Testing/native-chart-polish.json).

1. Choose **Starter route** for a danger one destination or select a planet and **Plan expedition**. Click the cluster of towers over the vacant ring to found this galaxy’s base. It starts with 15 local supplies and one cutter.
2. Click the docked ship. Click a floating store to load it or the short bar below it to unload one. Each store uses one bay. Fighters cost two supplies. Ammunition, shields, repairs and cargo pods cost one each. Each pod adds four crate spaces. Hover over the glowing jump gate for cost, stock and danger.
3. Clicking the jump gate commits the ship and packed stores. The first group arrives immediately. Guns, fighters, mining and salvage start automatically. Use **Defend** or **Pursue**, click open space to navigate, or toggle the two recovery crews independently. Loaded salvage still in flight has not reached the hold. Use right drag, wheel, WASD and Q/E to inspect the scene. **Home** restores tracking.
4. Clearing a wave starts a two-minute break. Each repair, reinforcement, reload or recharge spends a matching pack and advances the crews and clock by 20 seconds. Service needs more than 20 seconds remaining. Empty turrets draw spare magazines automatically. **Next wave** ends the break early.
5. **Extract now** starts a four-second jump. Enemy fire continues in combat. A jump started in a break has a clear route. Only cargo already aboard travels. A successful return banks local supplies from ore and cargo, refunds unspent gear, and releases sealed boxes to the shared **Treasure Room**. A lost ship takes its hold and fitted gear with it.
6. **Save and exit** or Escape in orbit suspends the trip. Reopen **PvE Extraction** to resume. This never banks a haul. After losing the last ship, click the yard wrench to work shifts toward a replacement. The base, spare ships and secured stock survive.

| Hull class | Local supplies to build | Local crates secured to unlock | Starting bays | Hold without pods |
| --- | ---: | ---: | ---: | ---: |
| Cutter | 4 | 0 | 6 | 6 |
| Corvette | 8 | 8 | 7 | 11 |
| Frigate | 16 | 16 | 8 | 16 |
| Research battleship | 30 | 30 | 9 | 21 |

Build each class to unlock the following one. Opening a box does not erase the local record. **Expand** costs ten supplies per level. It adds a bay and grows the city. Level three equips the galaxy's weapon. With two bases, cycle the destination beside **Send 4**. Sending costs six supplies including fuel. The other base receives four after two expeditions or work shifts. A fitted freight relay cuts this to one for new departures. Freight never counts toward local ship unlocks.

#### Ordering ships on Windows

1. At a base press **6** or open **Shipyard**. Look for five models floating above the open floor. Choose a ship or tracked harvester. Hover a model for its price. Locked hulls still allow inspection.
2. Your model glides past the edge and grows to full size. The camera follows it into orbit. Reduced motion goes straight to a steady full-size view. Read the rail along the keel. Click the ship to go straight to Pax. Click the rail or use **F** or **Esc** to return to the shop. **Left / Right** changes subjects during the orbit or at the workshop. **F** at the workshop repeats the orbit.
3. Click Pax or press **H** to step closer. A clamped slip shows price, build time and remaining stock. **Back** or **Esc** cancels the quote. Click the raised handle or press **Enter** to pay. The handle drops while the crew works.
4. Watch construction or leave. Each galaxy can build one order at a time. The clock keeps running while the game is closed. Cutters take 6 seconds, corvettes 8, frigates 10 and research battleships 12.
5. If browsing, press **H** to view an existing order. At **Ready**, use the handle or **Enter** to collect. A new ship becomes active. **Browse** leaves a paid order running.

Click the floating station ring or press **1** to return. Use the work crate for supplies and the truss for expansion. The ship wheel selects a docked class or cycles ships of that class. The service wrench opens fitting if that class is absent or you picked the harvester.

The cutter spans 226 metres, corvette 322, frigate 552 and research battleship 1,280. The harvester measures 5.5 m. Two yellow 20 m service ships accompany each choice. They fly farther behind the harvester. The physical ruler turns in perspective with the ship.

Manual flight takes over the camera. **6** returns to the workshop. **F10**, **Travel**, **Ship flyby** sets the duration from 5 to 15 seconds. Reduced motion holds a still view and skips the step forward. [Open workshop, five orbits and both orders](../../Docs/Testing/native-pax-workshop.json).

An extra harvester costs four supplies and takes five seconds. Once collected, it stays with this galaxy’s base. **J** now sends two machines with a cutter or three with a corvette or frigate. The research battleship already sends three. **L** still orders one. **U** still sends two dropships with two machines each. Keep cargo space open for the return.

Earlier builds cannot read a save with a pending order or purchased harvester. **F10** or **Insert** opens **Stations** for welding sparks. Reduced motion turns the sparks off. [Local checks](../../Docs/Testing/native-shipbuilder.json).

#### Cutter trials on Windows

Found a base and select a cutter. Use **T** at the station or the wrench above the right side of the fitting ring. Practice is free. You can test both designs anywhere. Hover over the wrench’s circled **i** to check local availability.

1. **1** runs the stock cutter, **2** the silk drive and **3** the ice shield. Press again to restart. The shuttle goes for one wreck crate. The ship starts its four-second jump at nine seconds. Anything still outside stays behind.
2. **Space** switches between intercepting and holding position, then repeats the run. Compare each tactic separately. The trial keeps the latest results until you leave. No supplies, ships or real wrecks change hands.
3. A silk port such as Xanen sells the drive. An ice port sells the shield. Any port can learn [foreign designs](#trading-for-cutter-plans-on-windows). Finish a trial for a design the port knows. **Enter** shows the four-supply price. Press **Y** to pay, **Enter** again to cancel or **Esc** to return to the fitting ring. You can also click the corresponding controls.
4. The refit follows the selected cutter through launch, reload and safe return. It does not consume a fitting bay. Losing that cutter destroys its equipment. Earlier builds cannot read a yard containing refitted cutters.

Silk increases pursuit and waypoint speed by 85%. The ice shield recharges while holding position. A green link shows when the cutter shields a nearby shuttle. Pursuit, movement and jumping break the link. Both designs work independently of level-three regional weapons. [Windows checks](../../Docs/Testing/native-cutter-refits.json).

#### Recovering a lost ship’s cargo on Windows

Losing a ship in **PvE Extraction** leaves a signal at its planet. The highest-grade sealed crate aboard survives. An empty ship leaves a gray crate of scrap. You lose the hull, fitted gear, ore and robots. The loss itself pays nothing.

1. On the universe chart, press **R** or choose the tug in the gold rings. It leads to the oldest outstanding wreck. On a galaxy chart the search stays in that galaxy. Surveying a system also marks planets with wrecks. Following the signal takes you to the dock without launching.
2. Select a spare or build a replacement. Select **Work** in construction to add two supplies per shift when stock is below eight. Inspect the launch gate to check the lost ship’s class, number and crate grade.
3. In orbit, press **R** or choose the overhead tug. One free slot is required. A loaded shuttle finishes its current trip before heading to your wreck. Ordinary salvage operates separately on the same shuttle.
4. Wait for the light under the tug to turn green. Jump safely to bank the crate. Leaving before docking keeps the signal for a later trip. If the shuttle falls, its replacement retries.

One wreck per expedition, oldest first at that planet. After docking, the recovered crate faces the same risks as other cargo. Losing the replacement retires the old signal and leaves one new wreck with the best crate aboard.

Older completed losses have no saved location. Only new losses leave signals. Older builds cannot read saves containing wrecks. Patrol salvage and simulator claims keep their original rules.

#### First contact on Windows

In **PvE Extraction**, launch at an ocean world with a contested mine. Before deploying guards, press **H** or select the dish above the right side of the bridge. The local delegate can be biological or cybernetic. The call pauses ships, mining, salvage and the wave clock together.

The bridge drops away. Aquila speaks for your digital core. The Tide Choir or Mera answers above the planet. Neither hologram is a button. The conversation has no labels, subtitles, cursor or control panel. Listen for the pauses.

1. After the greeting, press **1** or left-click to ask about the split. Hearing the offer costs nothing.
2. After the delegate finishes, press **Enter** or left-click again to agree. Leave one slot free beyond any cargo on the returning shuttle. One sealed crate at the site's danger grade and the agreed ore enter your exposed hold.
3. Right-click, **H** or **Escape** ends the conversation at any time. After signing, **H** recalls the receipt. Jump home safely to keep your share.

Windows uses the installed English speech voices. The game sends no microphone input. Reduced motion holds a wide shot and keeps the speaking animation.

Walking away before signing leaves **G** available. Sending guards spends one fighter pack for a chance at two crates and ends negotiations. Signing rules out a landing for this trip and needs no fighter pack. Orbital enemies remain hostile.

#### Return visits on Windows

Each mine remembers its last encounter with you. Check the offer before launch or hail the delegate again.

| Last action here | Your next deal | What changes if you sign |
| --- | --- | --- |
| None | One crate and one ore | The settlement trusts you. |
| Signed a deal | One crate and two ore, with a possible offer of plans instead of ore | You keep their trust. |
| Sent guards | One crate and no ore | You regain their trust. |

An early jump or a lost ship still counts. Only safe extraction banks the shipment. If you neither sign nor send guards, the old terms stay. Other mines have their own terms, even in the same region.

Earlier saves start with no recorded visits. An unfinished landing or deal counts when the trip ends. Older builds cannot load a yard once it records a visit.

#### Trading for cutter plans on Windows

Return to the same ocean mine after a peaceful deal. The Tide Choir offers ice shield plans. Mera offers silk drive plans. They offer only designs your port still needs. Inspect the bridge dish for the offer and controls before opening the channel.

1. Press **H** before landing. After the greeting, **2** asks for plans. **1** or a left click asks for ore.
2. Listen to the terms. Press **Enter** or click to sign. **Escape** leaves an unsigned offer without spending anything. Both deals give you one crate. Choosing plans gives the settlement both units of ore.
3. Extract safely. The shipyard in that galaxy learns the design. If the ship falls, the plans are lost even if you salvage the crate. You can negotiate again.
4. With a cutter selected at that port, press **T** and try **2** for silk or **3** for ice. Each installation costs four supplies. One kit per cutter. Your port keeps the plans if you lose a fitted ship.

Earlier builds cannot read saves with plans aboard or learned. [Windows trade checks](../../Docs/Testing/native-design-trade.json).

#### Answering a distress call on Windows

Bring home a partner’s cutter plans. Return to a mine where your last deal with that partner was peaceful. Look for the gold lamps on the dish. The Tide Choir has two singers adrift. Mera has two relay engineers to save.

1. Press **H** before landing. After the greeting, **2** asks about the pod. **1** or a click still requests the ore deal.
2. After the reply, **Enter** or a click accepts. **Escape** ends the call. Leaving before acceptance costs nothing. The air clock pauses during calls. Accepting commits the trip to rescue and rules out troops and trade.
3. You have **18 seconds**. Press **B** or select the pod instrument to approach the gold ring. Hold still beside the pod for **three continuous seconds**. Moving resets that progress. Weapons keep firing. Green lights and a rising chime confirm both passengers boarded. **H** lets you tell their partner.
4. Extract safely to earn **four supplies** for this port. Passengers use no cargo slots. A timeout, early departure or ship loss pays nothing. Return to retry. Each partner rewards one rescue per regional port.

Saves with a rescue in progress or completed need this build or later. [Windows rescue checks](../../Docs/Testing/native-partner-rescue.json).

#### Escaping the ambush on Windows

After bringing the two survivors home, return to a friendly ocean mine belonging to that partner in the same region. On arrival Neri, a Tide Choir singer, or Kes, a relay engineer, calls automatically. The crew speaks first above the planet. Combat pauses. The channel closes after Aquila replies. **H** or **Escape** skips the call and starts the countdown.

1. **Eight seconds** from the end of the call. The red ring stays at the entry point. Press **B**, click the blue beacon or select the lit destination to follow the crew’s route. You can also choose your own course.
2. Keep the center of your ship **outside the ring** when the mines explode. The alarm drops in pitch when you cross to safety. Weapons stay active. A hit costs 45 points, shields first. An early jump works only if it finishes before the blast.
3. After the blast, press **H** to speak to the crew again. You can still trade or land as usual. A return, early jump or loss settles the warning once per partner at this regional port. No second rescue payment.

Active trips from older saves continue unchanged. Earlier builds cannot read saves with this warning. [Windows checks](../../Docs/Testing/native-crew-warning.json).

#### Tracking raiders on Windows

After surviving the mine blast, press **H** to call Neri or Kes. If you already left, return to a friendly ocean mine of that partner in the same region. You can pick up the trail there, including from a round 108 save.

1. Wait for both voices. **1** keeps the ore trade. **2** asks about the raiders. After the reply, **Enter** accepts. **H** or **Escape** closes the call. Accepting the trail rules out a landing or ore deal this trip.
2. Press **B** or click the violet signal. Stop beside it to scan. Repeat at the second signal. You can steer and stop manually. Rising notes confirm both scans. Combat continues.
3. Approach the revealed depot with **B** or steer to its bay. Stop to take the cache. The cargo disappears from the bay and the lights turn green.
4. Jump home for **five supplies** at this port. The cache uses no crate slot. Leaving early or losing the ship leaves the route open for another attempt. One delivery per partner at this regional port.

Keep older builds away from saves with an active trail or delivered cache. [Windows depot checks](../../Docs/Testing/native-raider-depot.json).

#### Rebuilding Salt Reach on Windows

1. With the cache aboard, **jump home** to keep all five supplies or press **H** to call the crew. In the call, **2** asks how the crew could use them.
2. Wait for the reply. **H** or **Escape** before confirmation leaves the cache aboard. **Enter** or a fresh click after the offer sends all five immediately. The settlement keeps them even if you lose the ship afterward.
3. Watch the paired gates close for Neri, or see Kes raise the island relay. **H** closes the call. Revisit this mine and hail the crew to see what changed. Regular trade reopens on the next trip.

If you already banked the cache, you can instead send **five supplies from port** on a later friendly visit to that partner in the same region. Keep five spare after fitting the ship. Press **H**, then **2** after the greeting. The crew confirms the cost before you agree. One repair per partner per regional port, only at the chosen mine. Keep earlier builds away from saves with a repair. [Windows checks](../../Docs/Testing/native-rebuilding.json).

#### A peaceful landing on Windows

1. Return on a later flight to the exact friendly mine you helped rebuild. Keep your guards aboard. Press **H** to hail Neri or Kes. After the greeting, **2** asks to visit. **1** still opens the ore deal if you have room.
2. Wait for both voices. **Enter** or a new click accepts the invitation. **Escape** or **H** declines. The raid pauses while you talk and while the shuttle is away. Reloading resumes in orbit.
3. Watch the approach and tour, or pick a view after touchdown. **1** shows the shuttle, **2** the repair, **3** the steps and **4** the harbour. **F** holds the current view. Fly with **WASD**, rise with **E** and descend with **Q**. Right drag turns. Scroll moves forward or back. Hold **Shift** to fly faster.
4. **G** or **Escape** returns to orbit. During approach either key cancels the landing. During ascent either skips the rest of the flight. You can trade after returning. The visit itself spends no supplies and grants no cargo.

[Windows landing checks](../../Docs/Testing/native-waterfront.json).

#### The first ferry home on Windows

1. Return to the friendly town whose sea wall or relay you repaired. Hail with **H**, ask to visit with **2** after the greeting and accept with **Enter** after the invitation.
2. After touchdown, press **B** to light the pier beacon. The route stays open even if you leave before the ferry docks. You can also leave the beacon dark and decide another day.
3. Follow the crossing automatically, choose any shore view or fly freely. **B** returns to the ferry camera. **G** or **Escape** takes you back to orbit. You can still call to trade.

On later visits, the families are home and the ferry runs regularly. Only that repaired town changes. No supplies spent or cargo awarded for signalling. Earlier saves load with the beacon off. Keep earlier builds away from saves with an open route. [Windows checks](../../Docs/Testing/native-ferry.json).

#### The outer islands on Windows

1. [Visit a repaired town](#the-first-ferry-home-on-windows). Once down, press **B** if the ferry route is closed.
2. **R** reserves the next crossing. Press it again while waiting to cancel. Boarding waits for the open ramp and for arriving families to step ashore.
3. At the islands, **1** or **B** shows the jetty. **2** rings the lighthouse bell. **3** shows the bridge. **4** plays the grove chimes. Try both bells in either order, then press **3** or **5** to see the water light up. **5** overlooks both islands.
4. Fly freely with **WASD**, **Q** and **E**. Hold the right mouse button to look around. The ferry waits for you.
5. Once the side gate opens, **R** sails back to town. **G** or **Escape** takes you back to orbit at any point.

The route survives a reload. Bell progress lasts for this visit. The ride spends no supplies and awards no cargo. [Windows checks](../../Docs/Testing/native-islands.json).

#### The submerged observatory on Windows

1. [Ride to the islands](#the-outer-islands-on-windows) and ring the two bells with **2** and **4**, in either order. The hatch rises beside the bridge. **3** shows it from above while you are on the surface.
2. Press **6** to dive. An early request waits for the hatch to open. **6** again cancels or takes you back to the surface.
3. Underwater, use **1** for the reef, **2** for the lens and **3** to light the chart. Six planets appear. Look for a pale ring around the one you are visiting. **4** shows the passing fish and **5** looks down on the chamber. Free camera controls work underwater.
4. **R** returns to town by ferry. **G** or **Escape** leaves for orbit, even from below. The hatch and chart reset on leaving the shore visit. The saved ferry route remains available.

[Windows checks](../../Docs/Testing/native-observatory.json).

#### Salt Reach on Windows

In **PvE Extraction**, select an ocean planet with a contested mine. Choose a danger-one system for a first visit. In the local yard, take at least one pack of fighter stores. Leave three cargo spaces for a full logging run or two for the mine.

**Before launch**, press **G** at the base or select the robot on the fitting deck. Choose a pad below each walker or use the left and right arrow keys to cycle the 8 m and 6.2 m frames respectively. Inspect a circled **i** to read the order without selecting it. The green mark shows the choice.

| Control from left to right | Opening order |
| --- | --- |
| Circular arrow | Auto. The taller walker starts in siege mode and later flies. The shorter walker closes for assault. |
| Cannon | Siege. Keep a cannon on the ground to shell the battery and enemy units. |
| Double chevron | Assault. Advance with the rotary gun and maul. |
| Wings | Air support. Walk clear of the ramp, then take off. |

Use **G**, **Escape** or the central return arrow to go back to fitting. Dismiss pinned information first. Review both orders at the launch gate. The preview is free. Leaving the site clears an unlaunched plan. Launch saves both roles for this trip, including after a restart. Both automatic choices keep the earlier deployment. Older builds cannot resume trips with custom roles.

**In orbit**, choose [first contact](#first-contact-on-windows) or send guards. To deploy, select the robot on the upper left of the bridge or press **G**. The first order spends one pack for two rifle robots, two heavy bipeds and two flying drones. Each rifle robot and heavy biped carries a small scout. The opposition has the same mix. Returning to the cameras is free. A suspended landing keeps its original squad until that trip ends.

| Control | View or order |
| --- | --- |
| **1** / **2** | Dropship and ramp / wide view of the road |
| **3** / **4** | Follow a robot / look through its optics |
| **Tab** | Cycle through surviving infantry, walkers and drones. A lost feed follows another survivor if available. |
| **5** / **6** | Mine / city approach |
| **7** / **8** | Follow the 8 m or 6.2 m walker after it exits the dropship. |
| **L** | Send the [forester](#forest-on-windows) in the first ten seconds. Switch between the chase and tool cameras. |
| **M** | Dispatch the [iron miner](#mountain-mine-on-windows) in the first ten seconds. Press again to switch cameras. |
| **N** | During the return countdown, send the miner back for a second load. Hold 24 seconds longer. |
| **Z** / **C** | Set the followed walker to siege artillery or close assault. Flying walkers land first. |
| **V** / **T** | Transform the followed walker for air support or restore automatic orders. |
| **R** / **B** | Launch its scout for reconnaissance and support fire or call it back to the dock. |
| **K** | Spend its scout on a one-way strike if a target remains. |
| **F** | Fly freely. Right drag to look. **WASD** moves, **Q / E** descends or climbs. Hold **Left Shift** to boost. |
| Right drag / wheel | Orbit and zoom in chase view. Elsewhere, take free control. |
| **G** / **Escape** | Return to the battle in orbit. Use **G** again to revisit the ground. |
| **X** | Leave the ground and start extraction immediately. Uncollected ground cargo stays behind. |

Use orders in follow or optics view. Either walker can take any of the three jobs. Switching leaves its damage intact. On automatic orders, the larger walker takes off after shelling the fort. The smaller walker closes with a rotary gun and strikes with a heavy maul at short range.

Scout controls also work while watching a rifle robot. The scouts launch on their own. The smaller walker’s scout dives at an enemy after scouting. Press **B** before impact to save it. Press **R** after docking to send a scout out again. A spent scout is gone for the trip.

Orbital combat continues. Hold the site through the dropship’s return. The guards alone need 40 seconds and can bring two crates. Logging and a second mining run take longer. Jump home alive to keep the cargo. One deployment per trip. Saving and exiting from orbit resumes on the bridge. Older builds cannot read a trip saved after a landing order.

#### Forest on Windows

Inspect an ocean planet for its forest area relative to Danger 1. Harder systems have larger forests and better chances of [rare wood](../../Docs/Plans/PVE_EXTRACTION.md#forest-size-and-wood-rarity). A familiar shoreline can yield different wood on your next visit. Even the starter forest can yield cedar. Only Danger 5 can yield starwood.

Above Danger 1, larger ships equip forest guards with extra armor. The corvette adds 5% health, the frigate 15% and the research battleship 20%. At Danger 5, try the battleship with **Assault** on the first walker and **Auto** on the second. You still need to defend the ship in orbit.

1. In PvE Extraction, visit a contested ocean mine at Salt Reach. Try danger one with siege and flight orders. Pack fighter stores and leave three cargo spaces for a full load.
2. Press **G** in orbit to send the guards. Within ten seconds on the surface, press **L** for one forester, **J** for a larger crew, **U** for [two dropships](#two-dropships-on-windows) or **M** for the [miner](#mountain-mine-on-windows). The first operation selected keeps the berth.
3. Press **L** again to switch between the tracking camera and the robot’s saw or rack. Follow a walker with **7** or **8**. **G** switches between the ground and orbit. On the surface, **L** returns to the forester.
4. Each harvester brings back two logs per trip. By default **J** sends two harvesters on a corvette or frigate and three on a research battleship. [Buying another machine](#ordering-ships-on-windows) gives smaller ships an extra harvester, up to three. Stronger waves arrive from a nearby stronghold. After unloading, press **J** during the four-second recall prompt to lift off. You can also recall from orbit. Otherwise the crew goes back for more. Pickup follows the last load automatically.
5. Defend the dropship until it clears the landing. Jump home after the timber reaches orbit. A lost dropship costs its entire load. The ship in orbit can keep fighting.
6. Enter the [Treasure Room](#treasure-room) from dispatch. Select **Open Timber Crate**. The name and quantity appear alongside the usual rewards. **Stock** now includes those logs. Existing stock and earlier pending deliveries keep their old values.

Single harvester timing with **L**

| Free spaces at dispatch | Trees | Time from guard order | Timber |
| --- | --- | --- | --- |
| 1 | 1 | 43 seconds | 2 |
| 2 | 2 | 73 seconds | 4 |
| 3 or more | 3 | 103 seconds | 6 |

The ship sets the target once. Incoming salvage and ordered wreck recovery already count against the available space. A full hold prevents dispatch. An early jump, a lost road or a destroyed ship costs the whole load. [Older forest saves](../../Docs/Testing/native-forest.json) finish their original single trip. Use the new build for [repeat logging saves](../../Docs/Testing/native-repeat-logging.json).

#### Forest practice on Windows

Open **Aquila – Forest Practice** from Windows Start. This separate development mode opens paused at Salt Reach, Danger 1. Two dropships, four foresters, six guards. No space fight, spending, cargo rewards or progress. Settings live outside the campaign. Normal play still starts with **Aquila – Extraction**.

1. Press **Space** to play or pause. Compare **1** (original) and **2** (earlier Kestrel). Press **R** after picking a setup to repeat the same landing. The previous result stays above the action during a new run.
2. Try **3** for a gate warning and impact marks, **4** for guard priority, **5** for faster crews or **6** for quicker waves. **7** gives manual recall with one second of early orders. **P** switches automatic recalls. **J** calls Blue and **N** calls Kestrel. In automatic mode Blue waits three seconds after one load. Kestrel waits the selected delay after two. A missed window sends the crew back out.
3. Drag a bar or choose with **Up/Down** and adjust with **Left/Right**. Hold **Shift** for larger steps. **Q** switches just the selected dial to its original value and back. **Backspace** restores the original setup. **Shift + 8, 9 or 0** stores a personal setup. Press its number to recall it.
4. **F1–F8** show the pads, gate, Blue, Kestrel, saw, guard, road and wall. **Y** places practice cover during the first ten seconds. **Z** slows to one quarter speed, **X** runs four times faster, **H** hides the dial panel and **Esc** exits.

The [technique notes](../../Docs/Plans/FEATURE_DIALS.md) explain when each change applies. The guarded launcher uses `--mode Menu --practice` without history. The isolated film uses `--mode Menu --test Aquila.Windows.ForestPractice` with its own settings.

#### Two dropships on Windows

1. Build the research battleship at the local home base. Pack fighter stores and keep at least four cargo spaces free. Six spaces let each ship make three trips.
2. At contested Salt Reach, press **G** in orbit and **U** within ten seconds on the surface. Give the order before touchdown to watch both ships land and three guards leave each ramp.
3. Blue has a single roof stripe and Kestrel has two. Each sends two harvesters. **U** follows the crews in turn. **L** switches between the crew and its cutting tools. **1** shows both pads. **7** and **8** follow the walkers. Use **Y** in the opening ten seconds for [timber cover](#timber-barricades-on-windows).
4. During the four-second pickup prompt, press **J** for Blue or **N** for Kestrel. You can call either or both from the surface or orbit. Recalling Blue leaves Kestrel’s camera alone. An early press can show **Recall queued**. Only **Recall accepted** means the ship is leaving on your order. Look for the deck robot raising its arms and backing into the bay. Without a recall, each crew keeps working until its last trip.
5. The ramp folds before **Airborne**. The dropship can still take hits. In orbit, follow the separate markers on the pilot’s armrests. Only **In orbit** counts as a recovered load. Losing the other ship cannot cost you those logs. Defend the flagship and jump home. **Open Timber Crate** in the Treasure Room reveals the recovered wood from both crews.

#### Timber barricades on Windows

1. Bring a forest haul home. In the Treasure Room, choose **Open Timber Crate** until you have four loose logs. Sealed logs cannot pay for cover.
2. At a contested landing, press **G** in orbit. Press **Y** on the surface during the first ten seconds. The first order spends four logs on a reusable kit, starting with pine and working up to starwood. Future landings need only the order.
3. Choose the worker within the same ten seconds. **M** sends the drill, **L** sends one forester and **J** sends a larger logging crew on a suitable hull. The cover order works before or after choosing a worker.
4. Press **Y** again to inspect the walls, alternating between flanks. **M** or **L** returns to the deployed worker. The two percentages show how much of each wall remains.

Each wall stops low shots aimed at the infantry behind it. Overhead fire, flanking drones and attacks on the dropship can get through. A broken wall stays down for that fight. The kit survives extraction or defeat. Use this build or later once you buy it.

#### Mountain mine on Windows

1. In PvE Extraction, choose an ocean world with a contested mine. Pack one set of fighter stores. Leave one or two cargo spaces for iron. Try Danger 1 with Siege and Flight.
2. In orbit, press **G** to send the guards. Press **M** during the first ten seconds of descent. The miner rides on the same dropship. It waits for the squad to clear the ramp.
3. Follow the miner into the mountain. Press **M** to alternate between the exterior camera and the cutter’s view. **7** or **8** follows a walker. **G** switches between orbit and the surface. On the surface, **M** returns to an active miner. Changing views leaves both fights running.
4. Watch the miner reverse into the bay. A magnetic hoist moves the ore into a lit bin. The same guards keep their damage and face stronger waves from the stronghold.
5. Press **N** on any surface camera as the tray fills or during unloading to order another trip. Each trip adds 28 seconds. Three trips maximum. During the four seconds after either of the first two unloads, press **J** from the ground or orbit to recall the dropship. This cancels any queued trip. With no pending order the dropship leaves automatically.
6. Cover the climb until the iron reaches orbit, then jump home. Each reserved space brings one iron per trip. Two spaces can bring back two, four or six iron. The crates stay sealed. Two iron pay for a [fighter magazine](#fighter-workshop-on-windows). An early jump or losing the dropship costs the whole mine haul. The flagship can still leave with its other cargo after a dropship loss.

Higher system danger brings reinforcements sooner. A corvette delays heavy reinforcements by eight seconds, a frigate by sixteen and a research battleship by twenty-four. Existing mine saves finish under their original rules.

Skipping **M** keeps the earlier guard trip. Keep older builds away from saves with a second order or extra iron awaiting delivery. [First load](../../Docs/Testing/native-mountain-mine.json) · [Second load](../../Docs/Testing/native-second-load.json).

#### Engraved controls

In the current Windows Extraction build, use the large central jump gate on the dispatch deck to enter PvE Extraction. The spiral opens the Star Atlas. The sealed chest opens the Treasure Room. A cyan **ⓘ** sits in each inspection socket. One sweep of light follows the rim when the pointer approaches. Hover to read. Click the mark to pin the reader in gold. Click another mark to switch. Click again, click away or press **Esc** to dismiss. A dismissal consumes the click. Click the machine itself to operate it.

Windows animation preferences are read once at startup. The guarded launcher also accepts <code>--reduced-motion</code> for a single session. This suppresses the rim sweep. It leaves the static icon, hover brightness, pin and other game motion intact.

The survey uses model planets and samples. The cockpit clock counts enemies, then time until the next wave or jump. Left gauges become repair controls during a break. Mining, cargo and salvage sit on the right beside the extraction gate. The idle port has no captions. Press 4, hover over the loose mill’s **ⓘ**, then move off it and click the mill to fit it. Inspect the tank for supplies. In the Treasure Room, aim at the mark on a machine, crate or prize. Right drag to look. Click the control or press F to use it. Esc closes an open reader first.

#### Station cameras

Click the large central ring to raise five models. Click a model to approach its district. From the arrival view, you can also click the actual ship, towers, mill or dish. Hover over its engraved **ⓘ** to see a name or cost. Move off the mark to close an unpinned reader. The controls stay at their machines.

| Key | Camera | What to click |
| --- | --- | --- |
| 1 | Arrival | The station itself |
| 2 | Central ring | One of the five floating models |
| 3 | Outfitting | Equipment, unload bars, jump gate |
| 4 | Recycler | Loose mill to fit, machine to remove, tank to collect |
| 5 | Freight | Dish to fit or store. Planet cycles destinations. Tug sends four supplies for six. |
| 6 | Shipyard | Hull to select or cycle, plus to build, towers to expand, wrench to work |
| 7 | Navigation | Galaxy for universe, orrery for systems, planet for survey, beacon for next base, chest for menu |
| 8 | Service pier | Select the balcony beside the cargo pallet or press 8 for the view beside the crew. Use middle click to return. |
| 9 | Inspection gantry | Approach the selected ship at hull height. The camera distance follows its class. |

The pier has slower foot-level flight. Hold **Left Shift** to travel across the port. Switching to or from the pier cuts between viewpoints to avoid flying through the deck. Other cameras glide. The selected hull and the two ships visible in reserve use the [same size per class](../../Docs/Plans/PVE_EXTRACTION.md#orbital-scale).

**Tab** cycles cameras. **Shift + Tab** goes back. Right drag, **WASD**, **Q / E** or the wheel take control immediately. Hold **Left Shift** for speed. **Home** resets the view. Middle click or the curved arrow returns to arrival. **Esc** backs out of a district and then returns to the planet chart. Only arrival and navigation are available before founding.

#### Base modules

The two forward platforms hold the recycler and freight relay. Cold blue clamps mark locked hardware. Gold lights mark a recovered module. Mint lights and motion show a working machine.

- **Industry**. Your first green or higher crate at this base also brings back a **Recycler**. Install it to make one local supply per minute, including while the game is closed. It stops at six. Each finished band glows green. Amber shows progress toward the next supply. Click the tank to move whole units into local stock.
- **Logistics**. A blue or higher crate also recovers the **Freight relay**. Install it at the sending port. Existing freight keeps its original arrival time.
- Click a running machine to store it locally and pause its effect. Progress and finished supplies stay safe.

The crates remain sealed for the Treasure Room. Each base earns its own equipment once. Use this build after saving a yard. Earlier builds cannot read upgraded yard saves.

[Design and limits](../../Docs/Plans/PVE_EXTRACTION.md) · [Windows evidence](../../Docs/Testing/native-extraction.json).

### Star Atlas on Windows

For the latest charts, open **Aquila – Extraction** from Windows Start and select **Star Atlas**. The earlier **Aquila – Star Atlas** shortcut keeps the original charts. Use this same build to open your Treasure Room. The earlier shortcuts still run earlier builds. Keep a single game window open when using the shared simulator history.

1. Fly close to a galaxy or hover over its light to inspect it. Its name, hull family, weapon, ore and scores appear beside it on hover. Active filters narrow the scores shown. Click a glowing tool to set a minimum of 50, 70 or 90 out of 100. One more click switches it off. Bright gold marks galaxies meeting every minimum. The same search controls work in [PvE Extraction](#pve-extraction-on-windows). **Clear filters** resets this layer.
2. Click a galaxy. Choose danger 1–5 and select a star. Each galaxy has 1,024 sectors of 1,024 stars. The sector controls step by one or 32 and wrap around. Choose a planet for its minerals, patrol and local weapon. **Explore orbit** sends the fleet.
3. **WASD** flies the camera. **Q / E** lowers or raises it. Hold **Shift** to move faster. Drag with the right mouse button to look around. Scroll toward or away from the pointer. **Home** or **Recenter** restores the overview and automatic battle framing.
4. Click open space in orbit to move your carrier across the patrol zone. **Mine planet** starts repeated trips for local ore and sealed crates. **Refit** spends three ore. Ore and equipment stay in their galaxy. **Hunt patrol** finds enemies or closes with the ships already present. **Defend** holds position and targets nearby thieves first.
5. **Salvage** orders repeated trips to the nearest wreck. Gold marks loot, green your shuttle, cyan your ships and red incoming fire from enemies. A shuttle carries four crates at most. Switching jobs lets a loaded shuttle finish. A destroyed shuttle drops its cargo. New wrecks draw more scavengers. Stop a thief before it escapes to get its haul back.
6. **Retreat** returns to dry dock. **Return** becomes available at 35 hull. Time still passes at the wreck. **Esc** or a breadcrumb backs out one or more layers. Leaving orbit recalls the fleet. **Last orbit** revisits the latest site. Filters survive travel.
7. An unclaimed simulator or Fighter Arena loss adds a wreck control in orbit. **Claim once** spends that battle's claim to place its wrecks here. A carrier already collected through Treasure Room dispatch cannot pay twice. Opening a replay gives no new claim.

Only delivered crates and spent historical claims persist after quitting. Reopen the Treasure Room to break the seals. Uncollected wrecks, local ore, refits and charts last for this play session. The fleet uses a separate tactical model. Orbital battles do not enter Ship History. [Windows checks and local film receipt](../../Docs/Testing/native-star-atlas.json).

### Treasure Room

For the current room, start **Aquila – Extraction** and select the chest. The older **Aquila – Treasure Room** shortcut opens the earlier design. This build shares the isolated personal history used by the Memory Room. Walk with **WASD**. Right drag to look around. Point at a control from its front and click or press **F**. Aim at **ⓘ** for details. **Esc** closes information first, then leaves the room.

1. Select **Send / Vale** on the left projection. Follow the moving mark through departure, loading and return. The first delivery takes nine seconds.
2. Look at the sealed crate and click it, or use **Open Crate** on the floating controls. Watch the latch turn and the stacks float out. Each model shows a material. Its glow and label identify the grade. The largest item rises last. Select another color or use **Next Crate** to bring up the best remaining one.
3. Select **Stock**. Each row is a resource. The columns follow the same order as the floating buttons, from gray on the left to yellow on the right. Select **Crates** to return to sealed counts.
4. **Vacuum kit** seals the mining robots for Rime, an airless world. It uses five material units, lowest grade first. Earlier suit purchases count as an installed kit.
5. To find a wreck, finish a moving carrier duel in **Combat Simulator**. Return to the room and choose **Salvage / Wreck**. Each eligible battle supplies one full load. Archived duels with one destroyed carrier also qualify once. Watching a replay cannot add a second claim.

| Shuttle job | Trial time | Sealed cargo |
| --- | ---: | --- |
| Vale, habitable | 9 seconds | One crate, 75% gray and 25% green |
| Rime, airless | 12 seconds | One crate, 60% blue, 30% purple and 10% orange |
| Carrier wreck | 15 seconds | Six crates, one of each color |

Only one trip runs at a time. You may leave while the shuttle works. Trips progress in the menu and during unpaused live play. Replays suspend the trip. After restarting the game, enter the room to load an unfinished trip. World visits are dispatch orders. Crew travel, planet surfaces, production and the exact inventory of destroyed ships remain future work. [Windows checks](../../Docs/Testing/native-treasure-room.json) · [Earlier walkthrough](../../Docs/Testing/native-treasure-film.json) · [Holograms and 3D rewards](../../Docs/Testing/native-treasure-reveal.json).

For another local capture, use a verified Windows development package containing the Treasure Room film test. Follow the journal and victory checks before launch. The guarded launcher accepts `--mode Menu --test Aquila.Windows.TreasureRoom --film` with that package. It records a fresh isolated visit as numbered frames at 30 fps. Use `--reel` instead of `--film` for a shorter cut showing the four openings. Both use independent test saves.

### Memory Room

Open **Aquila – Memory Room** in Windows Start and choose **Memory Room**. This is a separate visit to the ship. Walk through the doorway behind the desk to see the existing AI core. The active combat bridge stays separate.

Walk with **WASD** and turn with the mouse. Look at a raised key or a wall row and click or press **F**. On a first visit choose **Fighters** or **Carriers** to run a new fight on the screen. Let the fight finish to save it. Leaving early abandons that duel. Press **Esc** or use **Exit** to return to the menu. **N** switches between the Delta and Glacier rooms outside a live fight.

On the left, select a ship or cycle through all ships, carriers, fighters and destroyed hulls. On the right, select an encounter. The newest battle comes first. Use the wheel to move through ships, or aim at a battle row to scroll battles. Hold **Left Shift** while scrolling to jump 100 entries.

Click **Play** or the center screen to start or pause playback. Use **Restart** to return to the beginning. The speed key switches fighters to quarter speed or carriers to eight times speed.

Select a saved battle and press **E** or use **Enter Replay** on the right side of the desk. The wall view fills the game window. If paused, select **Resume** to play. Press **2** for Delta or **3** for Glacier. Choose **P** for pilot or bridge, **O** for orbit or **T** for a turret. In a carrier replay, press **1** for the overview and fly with **WASD**, **R** up and **F** down.

Press **E** again or select **Room** to return to the same spot at the desk. Movie Night takes over on the wall. The battle keeps its place, speed and pause state in both directions. Cameras have no effect on the recorded result or file size. **Ship History** still works from the menu.

The Memory Room shortcut shares the Movie Night shortcut's isolated personal history. It reads existing individual replays and stores new encounters in packs. Use the Memory Room shortcut to see both. Automated checks keep their own files. [Room and archive checks](../../Docs/Testing/native-memory-room.json) · [Entering and leaving replays](../../Docs/Testing/native-enter-replay.json).

### Movie Night and Ship History

Use the [guarded launcher](../../scripts/ship-art-review/fighter_arena.py) with a separate persistent profile. Previous shortcuts still open the earlier builds.

From the main menu choose **Combat Simulator** or **Fighter Arena**. Press **M** or select **Movie Night** for automatic camera changes. **H** hides the controls. Press **M** again or choose a camera to take over. Movie Night watches for active guns, close passes, incoming fire and breakups. It uses the same views in live and archived battles.

Finish an autonomous moving carrier duel or an arena duel. Return to the dispatch deck and choose the dish for **Ship History**. Select a hull on the curved rack. Select the opponent from a battle to start Movie Night. Five models fit on a shelf. The engraved i shows the ship ID, opponent, time and outcome. Use the lower return lever or Escape to go back one level. Destroyed hulls stay listed. The last fight of a destroyed ship is marked **Final battle**. **Next duel** keeps the winner's identity and gives the replacement opponent a new one. A fresh start creates new identities. Each standalone arena duel uses a new pair.

History opens in Movie Night. Pause, switch views or return to **History**. Watching cannot award a victory, send a wing to the shop or overwrite an original battle. The original live **Replay duel** button still starts a fresh fight.

History begins with this version. It covers the two main participants in supported duels. Campaign battles, individual carrier escorts, fixed tests and live changes to fittings or engine power are outside this first version. Replays require matching combat rules. An incompatible file stays on disk. All files stay local.

The [Windows results](../../Docs/Testing/native-movie-night.json) include file sizes and playback checks after a restart. To repeat the tests from the repository root, use a matching local package with the launcher. Each test checks both original victories and both campaign journals before and after launch.

```powershell
$game = ".runtime/arena60/buildE/Windows/Aquila.exe"
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Combat.Cargo
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Windows.TreasureRoom
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Windows.MemoryRoom
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Combat.ArchiveScale
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Combat.BattleRecord
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Windows.MovieNight
```

### Combat Simulator on Windows

Open **Aquila – Extraction** in Windows Start. Select the carrier to the lower left of the central gate. The older shortcuts still open earlier builds.

#### Simulator controls

The viewing stand surrounds the camera. Delta occupies the left rail and Glacier the right. The top models switch your view. Read health from the segmented lights beside each instrument. On each part, hover over the circled i to read its purpose, cost or live status. Click the i to pin the reader. Escape, clicking the same i or clicking away closes it. That first outside click does not operate the part. Click a part away from its i to use it. [Windows checks](../../Docs/Testing/native-simulator-instruments.json).

The lower rail holds the return lever, Movie Night, overview, pause, speed and replay controls. The wrench opens ship fitting from a live carrier overview. The dish near Glacier opens the intercom. Select the dish’s mark for its last message. The bridge and walking rooms keep their own controls. Historic battles have no refitting or progression commands.

**Watch a carrier.** Use the ship models or press **1** for both ships, **2** for Delta Tree or **3** for Glacier Tongue. With the intercom open, the number keys still ask questions. **H** hides the instruments and tracking sight. **H** or **Escape** restores them.

| View | Controls |
| --- | --- |
| Orbit | **O** returns to orbit. Scroll for distance. **L** tracks the other carrier. **Y** cycles that ship and its fighters in open space. Drag to release and orbit freely. |
| Turret | **T** visits a fitted turret, then advances through the mounts. **Shift + T** goes back. **L** follows the selected turret’s aim. A disabled turret loses tracking. |
| Bridge | **P** visits the selected carrier’s bridge. Look around with the mouse and walk with **WASD**. **N** changes bridges. **Tab** or **C** returns outside. |

The sight brackets the opponent. The lock’s reader names it. While following a carrier, the chip unfolds or folds the other controls. [Windows checks](../../Docs/Testing/native-carrier-cameras.json) · [Local recording](../../Docs/Testing/native-carrier-cameras-video.json).

**Engine-driven duel.** The Windows desktop shortcut **Aquila Combat Simulator** opens both ships under automatic thrust at 1×. **Watch Delta engines** follows Delta’s stern. The same button next selects Glacier and then frames both ships. **Cut Delta engines** removes all Delta thrust. Its current drift and spin continue until the helm regains power. **Restore Delta engines** reconnects the helm. **Replay duel** restarts both drives. The two dedicated turret comparisons include **Watch moving duel**. Each opens on its original fixed shot. [Packaged flight and measurements](../../Docs/Testing/native-carrier-propulsion.json).

Each carrier model’s reader explains its current maneuver. Guns can call for a clear view. A carrier can protect its damaged side or approach an observed enemy opening. For the same event from both sides, open **Aquila Turret Power Test** and choose **Watch casing hit**. After impact, choose **Watch moving duel**. Both ships start moving with that damage and the current rounds still in flight. The regular moving duel uses the same decisions throughout. [Combat helm tests](../../Docs/Testing/native-carrier-combat-helm.json).

**Talk to the ship.** In Aquila Combat Simulator, both carriers can call out during battle. Open the intercom with **I**. Press **1** to ask how the ship feels, **2** to ask why it turned, or **3** to reassure it. From outside, **J** tunes the other ship. **M** mutes speech while the panel is open. Captions stay available. The ordinary match also carries Delta’s intercom.

**Carrier defenses.** In the moving duel, choose **Configure ship** and select a carrier. Click **Armor**, then a side to fit its extra belt. Select that side again to remove the belt. Click **Shield** to fit or remove the recharger. Each plate takes wear where shots land. The helm can turn a stronger side toward incoming fire. Shield charge comes back in pulses, faster between hits. **Cancel** returns to the same fight with those fittings. **Start duel** starts fresh.

**Fighters and decoys.** Both carriers start with two fighters. **Watch Delta fighter** follows the first berth. **Fighter 1 · Next** follows its wingmate. **Watch Glacier fighter** switches carriers. **Leave fighter view** returns to the wider duel. Fighters launch and return through the side gate automatically. Survivors rearm. Each fighter has its own rechargeable shield and hull. A lost fighter leaves three drifting pieces.

**Wing size.** Choose **Configure ship**, select a carrier, then open **Armor** or **Shield**. Choose **Embark fighter** or **Remove fighter** to change the roster by one, up to ten. Lost fighters stay lost until **Replay duel** starts a fresh encounter. Each carrier also has two echo decoys and two spare armor plates. A violet echo can draw away an incoming seeker.

While following a fighter, read its order and remaining cannon rounds beside the camera buttons. Both fighters cross to the opposing carrier. They circle it on separate paths, fire bursts and engage nearby hostile fighters. Each launches with 120 cannon rounds. Survivors return to rearm when empty, when recalled, after severe hull damage or when the fight ends. Returning fighters circle a busy gate. Airborne survivors rejoin their own drifting wreck if their carrier loses power.

### Fighter Arena on Windows

Open **Aquila – Extraction** from Windows Start. Select the fighter on the left side of dispatch or select the fighter in Combat Simulator. Each side rail holds one fighter’s shield, armor, hull and weapon controls. Open the wrench to change a pair of loadouts. The turntables show the draft while the current duel waits. Return discards the draft. Play launches a fresh fight. Switching from the simulator ends its current unsaved duel.

Choose **Follow Delta** or **Follow Glacier**. In **Orbit**, click **Track target** or press **L** to keep the opponent and your fighter in view. Scroll to zoom. Drag to release and orbit freely. Press **L** again to unlock without dragging. The green sight brackets the target. Inspect the lock for its name. When several different opponents are being tracked, **Next target** or **Tab** cycles them once each. One opponent flies in this duel, so no extra choice appears.

On a turret, **Track aim** or **L** follows that specific mount. When it loses its target, the view follows its direction and the marker disappears. It picks up the next contact automatically. A disabled mount loses its lock. Pilot view keeps independent mouse look. The [Windows checks](../../Docs/Testing/native-fighter-tracking.json) include a separate two-contact selection test. The [local recording](../../Docs/Testing/native-fighter-tracking-video.json) follows one live duel with the HUD hidden.

In Spectator, choose **Follow Delta** or **Follow Glacier** to reveal the camera buttons. Switch fighters to keep the same perspective when available. Both pilots keep flying automatically. You can pause and change views at the same instant. Press **H** to hide or restore the score and controls. While hidden, camera shortcuts and dragging still work. Esc brings the controls back.

| Camera | Controls |
| --- | --- |
| Both, Delta, Glacier | Press **1**, **2** or **3** |
| Pilot | Press **P** to sit at eye level or face forward again. Drag to look around. |
| Orbit | Press **O** for a view from behind. Drag to circle the fighter. Scroll to zoom between 36 m and 3 km. |
| Turret | Click a fitted turret or press **T** to cycle. The camera turns with the mount. |

Delta has wing cameras and Glacier has front and rear cameras. Fit a belly turret to add its view. Empty slots have no camera. A disabled turret stops following its target. Its view stays available to inspect the damage. On breakup you move outside the fighter. Replay and swapping starts open the overview. The sample uses timed camera moves during one live duel.

One Delta Tree fighter and one Glacier Tongue fighter start in open space. Both fly automatically. The clock waits for the fighters before the opening pass. Short engine glows follow acceleration. Optional amber and blue dots mark recent positions. The score counts hits from all sources and shows remaining Echo missiles, shield, armor and hull.

Open **Equipment** to pause the duel. Click a choice to cycle. **Start duel** applies both sets and restarts from the same opening. **Cancel** or Esc keeps the current fight and its previous pause state. Replay and swapped starts preserve equipment. Returning to the main menu clears the choices.

**Standard pair** gives Delta Tree one Pulse turret per wing and Glacier Tongue one forward and one aft. Both have an optional belly slot. Every slot can hold a Pulse turret with 36 shots in Momentum, an Echo turret sharing the fighter's four missiles, or nothing. Both pilots keep their 120-round forward gun. **Original pair** removes all extra turrets and armor and restores the original shield and hull. Every preset in Momentum uses the new flight model.

The initial test values are 12 or 18 shield points, 0, 8 or 16 armor points, and 20 or 30 hull points. Excess shield damage carries into armor, then hull. Only the shield recovers. This arena has no prices, permanent upgrades or changes to the carrier shop.

Look under each hull bar for the fitted turrets. Each label flashes white when firing. An empty magazine shows **Empty**. A hull hit near a turret can knock it **OFFLINE** for the rest of the duel. Its light goes dark and the mount sparks. The other mounts and forward gun can still fire. Existing shots continue. Replay, swapping starts or starting a new duel restores damaged equipment.

In Momentum the fighters enter at 176 and 158 arena units per second. Watch them coast through the first pass, rotate independently of travel and thrust into a new approach. They trade heights on later passes. Sideways thrust is available. The arena omits gravity, fuel and pilot limits. Pulse turrets can fire within 670 arena units, with a minimum wait of 1.05 seconds. Each still needs a clear angle. Damage per hit is lower in this arena.

Shield waves spread for 1.35 seconds. Hull hits leave up to nine separate scorch marks per fighter. Their cracks cool over time. Marks stay attached through rolls until breakup or restart.

Delta's Pulse trails are gold and Glacier's are blue. Blue bursts spread from shield contacts. Armor throws sparks and hull hits burn orange. The final explosion spreads across the hull before the wreck drifts apart. Use **Follow Delta** and quarter speed to see both wing turrets in the opening pass.

| Control | Effect |
| --- | --- |
| Both | Keep both fighters in view |
| Show paths, Hide paths | Toggle both flight paths in the overview |
| Follow Delta, Follow Glacier | Follow one fighter and choose a view |
| Below, Above | Inspect the belly or upper turrets while following a fighter |
| Pause, Resume or Esc | Stop or resume the fight |
| Speed | Switch between normal and quarter speed |
| Replay | Repeat the current start at full speed |
| Swap starts | Restart with the pilots trading positions and flight patterns |
| Main menu | Leave the arena without saving |

The last shots can still change the result. Both fighters lost, both out of ammunition or 90 seconds without a winner count as a draw. The two starts check how each fighter handles the same pair of flight patterns. They do not measure overall balance or mixed target selection.

Use the [local runner](../../scripts/ship-art-review/fighter_arena.py) from the repository root. It checks both real journals and original victories. Every launch gets a new user folder and separate save paths. The fighter duel itself writes no saves.

```powershell
$game = '.runtime/arena52/buildB/Windows/Aquila.exe'
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Windows.FighterArena
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test Aquila.Combat.FighterArena
py -3.14 -B -X utf8 scripts/ship-art-review/fighter_arena.py --game $game --mode Menu --test escorts
```

[Camera checks](../../Docs/Testing/native-fighter-cameras.json) · [Camera sample](../../Docs/Testing/native-fighter-cameras-video.json) · [Momentum checks](../../Docs/Testing/native-fighter-momentum.json) · [Recorded fight](../../Docs/Testing/native-fighter-momentum-video.json) · [Effects checks](../../Docs/Testing/native-fighter-effects.json) · [Original arena](../../Docs/Testing/native-fighter-arena.json). The automated checks invoke game actions directly. No injected clicks or keys.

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

### AI core on Windows

You are the ship’s AI core. Open **Aquila – Extraction** from Windows Start. Select the glowing rings below the green expedition gate. Hover over a circled **i** for help. Select the press itself to give an order.

1. Select either press to start a five-second build. Each holds one starter kit. You can start both at once. Finished robots stay in your cargo save.
2. Select the amber robot to send it to Vale. After nine seconds, select the vault to open the sealed crate in the Treasure Room.
3. When the cargo robot is idle, select the cyan scout to see through its eye. **M** toggles control. Use **WASD** to drive and **P** to switch between eye and orbit views. **Escape** returns to dispatch.

The first finished robot upgrades that cargo save. Use this version or newer to reopen it. [Windows checks](../../Docs/Testing/native-ai-core.json) · [How the presses work](../../knowledge/architecture.md#building-and-directing-robots)

In the machine shop, reach the gallery beside an occupied fighter and hold **Z** to look at its pilot. Release to restore your view. Delta Tree’s robot has an amber eye. Glacier Tongue’s has a cyan eye. [Earlier pilot checks](../../Docs/Testing/native-command-chair.json) · [Model and camera](../../knowledge/architecture.md#robot-crews-and-fighter-seats)

### Fighter workshop on Windows

Open **Aquila – Extraction** and select the AI core below the expedition gate. Build both starter robots. Open crates in the Treasure Room for iron, copper and silica. The independent Vale shuttle remains available in the Treasure Room even if you lose both robots.

1. Select the mill between the return arrow and vault. Inspect the circled **i** on the three rounds for your iron count. Select the rounds to start. Watch two billets reach the mill and the cargo robot deliver one magazine. A paid job resumes after restart.
2. The fighter stays parked until you select its small model. Amber lamps mean loaded. Green means both robots will join your next **new** extraction. Select again before launch to stand down. Escape returns to the presses, then dispatch.
3. Use the expedition gate. Inspect the fighter gauge in orbit for remaining heavy rounds. The scout flies the lead fighter. The hauler rides the ship. After twelve heavy shots the fighter uses ordinary ammunition. Any unused heavy rounds expire at trip end.
4. Losing that fighter costs the scout, even if you refit the wing. Losing the ship costs both robots. Select a lost robot’s press to rebuild. Inspect its mark for required and held materials. Only one paid order can run at a time.

| Order | Cost from opened crates | Time |
| --- | --- | --- |
| Fighter magazine | 2 iron | 12 seconds |
| Scout | 2 iron and 1 silica | 5 seconds |
| Cargo robot | 4 iron and 2 copper | 5 seconds |

The first two kits stay free. The workshop uses available grades from lowest to highest. Paid orders consume materials immediately and cannot be canceled. Older builds cannot load saves with workshop orders, deployed crews or missing robots. [Windows checks](../../Docs/Testing/native-workshop.json)

### Robot crews on Windows

You operate the ship through robots. Choose **Aquila – Extraction** from Windows Start. Visit a galaxy home base and press **8** for the service pier. The robot by the rail holds a case while a recovered module awaits installation. Install the last loose module and revisit the pier to see empty clamps. Another unit patrols the lane.

The survey camera follows a wheeled inspection robot along the established route. You can take over and hand control back. Seated fighter pilots are robots. The pilot camera still uses the same cockpit. [Direction](../../knowledge/architecture.md#you-are-the-ships-ai-core) · [Checks](../../Docs/Testing/native-robot-crew.json)

### Carrier service and machine shop

In **Aquila – Extraction** on Windows, start a carrier duel. After recovery, use the mill on the right rail. The gate goes straight to automatic service. The mill opens a counter on the winning carrier. The fighter on the left and turret on the right spend the same parts set. The crate in the middle shows the remaining stock. An order requires both a set and a vacancy. A dim sample has no available order.

Hover over a circled i to inspect. Pin a reader to check the destination. Dismiss it with Escape, the same mark or a click elsewhere. That click cannot spend parts. Select the model to order. The job takes 26 seconds of simulator time. The parts are reserved immediately. Delivery fills the first matching vacancy. A turret case ends its trip at deck dispatch. The fighter cart goes to the hangar.

| Control | Effect |
| --- | --- |
| Far left return arrow | Save and return to dispatch. Use the carrier’s wrench to resume. |
| Tower or J | Walk from the crew deck. Use WASD to take over, F to rejoin, R to walk back at the counter. |
| Eye or V | Walk along the gallery. F follows the cart. Hold Z near a seated pilot. Tab returns from either walk. |
| Camera | Switch between the counter or delivery view and the destination hangar. |
| Play or pause, P | Pause or resume work. |
| Far right gate | Keep parts and fly, or depart after delivery. The gate locks during a job. |
| B or T | Order a fighter or turret at the counter. |

Service runs automatically after departure. The upper indicator shows progress from inspection to launch. The two arcs on each occupied berth track hull and shield. Twelve cells count ten rounds each. Four sockets track missiles. The arm checks which fighter needs work. A crossed berth stays empty. Inspect the hardware for exact counts. Escape dismisses the reader first, then pauses or resumes service. This simulator uses its own stock. Extraction repair supplies remain separate.

[Isolated fighter delivery and turret handoff checks](../../Docs/Testing/native-carrier-service.json)

The guarded Windows test starts a fresh duel with one deliberately empty mount. One fighter is lost in combat. Use a new isolated profile for each combination of Delta or Glacier and Fighter, Turret or Keep. Only deliveries support filming.

```powershell
py -3.14 -B scripts/ship-art-review/fighter_arena.py --game $verifiedGame --mode Menu --test Aquila.Windows.Service --service Delta Fighter --film
py -3.14 -B scripts/ship-art-review/service_film.py $captureStamp
```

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

**Final transmission.** A dying carrier can interrupt either intercom channel, including with the intercom collapsed. Delta thanks you for staying. Glacier asks you to stay on the channel. With voices muted, the caption still appears. The fatal impact stays alight as secondary breaches vent along the ship for six simulation seconds. Incoming rounds can still burst on its hull until the final explosion. **Replay duel** restores both ships.

In the whole-ship simulator, regular rounds burst on the first charged shield surface they cross. Phase rounds can pass the shield and burst on the first piece of metal they strike. Shots that miss the ship stay in flight.

**Carrier wrecks.** The explosion separates the painted bow, decks, bridge and drives into seven identifiable sections. Fire stays attached to the exposed breaks while the sections coast and tumble. Individual fires die down over 19 to 48 simulation seconds. The large pieces keep moving until the encounter changes. Pause freezes their motion. Replay starts both carriers intact. Reviewed carrier preparation rebuilds the sections from the same hull exports and binds their original finishes.

The Windows intercom uses the carrier recordings where the words still match. A caption shared by both ships selects the performance for the tuned carrier. The local Windows voice covers a line without a recording. The shuttle audition and first-contact acting study are separate from this dialogue. [Earlier voice checks](../../Docs/Testing/native-carrier-cast-intercom.json) predate the change to peer dialogue.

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

Choose **Configure ship** and select Delta Tree or Glacier Tongue. **Strip this ship**, on the lower rail, strips the selected ship immediately. All equipped ports empty. Turret bodies return to that ship’s stock with standard rounds and no chips. Armor, shield and Reserve Capacitor come off. You can clear either ship while the duel is running, paused or over. The return lever closes fitting. When you reopen it, the ship is still bare. [Windows fitting checks](../../Docs/Testing/native-live-fitting.json).

Four distinct turret models turn in place around the ship. Click a model, then a socket on the hull or a mount in the selector. The selected turret appears on that port immediately. Click more ports to place the same type. Choose **Done placing**, or click the selected model again, to inspect ports. Amber marks the selected socket.

Hover over a floating turret to see it fire at a miniature reinforced ship above the fitting hull. Click the turret to keep the example playing while you change ammunition. Hovering a different model temporarily shows that gun. Leaving it returns to the selected gun. **Done placing** releases the selection. The sample’s i opens its description. The top instruments show the test target’s shield and hull.

The training shield lasts two hits from the selected gun. Standard rounds knock it down and stop on reinforced armor. Piercing rounds knock it down, then damage the hull. Phase rounds cross a charged shield and stop on the armor. The two plasma guns show their own bolts. A fitted interception chip also demonstrates an incoming round. The example repeats independently of the duel and its save.

A selected port supplies its ammunition and chip. Preview ammunition chosen for a different kinetic model or an empty port follows the next successful placement. Choosing ammunition for a matching fitted turret changes the rounds it will fire next. [Windows firing previews](../../Docs/Testing/native-firing-preview.json).

Each reviewed hull starts with all 60 ports occupied. Select **Choose mount** to reach a numbered fitting, including overlapping ports in the current camera view. Refitting an occupied port keeps its ammunition and chip. Placing on an empty port uses a spare. With no spares, the port still opens. Choose **Move a turret here**, then click the source turret, or **Borrow full lab stock** to supply one body per port. **Return turret to stock** frees a port. Chip and stock controls sit on the right rail. The mount selector shows ten positions at a time, five per side. [Windows fitting checks and views](../../Docs/Testing/native-turret-gallery.json).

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
