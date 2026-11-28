# Aquila ship art and the Windows Combat Simulator

November 28, 2026. Round 241 closes the Delta foredeck review. After rotating study 240, Jake said it was “looking good” and requested a session wrap, commit and push. The separate Blender study is based on 235. Delta 223 and Glacier 216 remain the editable review baselines. Windows still uses 172. [Rotate study 240](http://127.0.0.1:8953/hull-review.html?ship=delta-tree&round=223&reference=tripo-foredeck) · [Round 241 report](http://127.0.0.1:8953/?agentreport=1&paseoAgent=5a4d11a1-2193-4304-acee-023f81a47600).

## Foredeck

Moving the port housing outward 5.14 m and the starboard housing outward 2.86 m kept all ten foot samples on deck. All six reserved overhead marks still hit. Fitting spacing rose from 32.96% to 34.55% of bow width, against 45.56% drawn and 44.79% on Jake’s manual Tripo export. Sliding the entire mounts outward 31.7 m matched the drawing and lost all ten contacts. The first port roof center now shows head-on. The opposite roof center stays hidden.

The first port platform’s lower skirt widened 8%. Eighteen amber insets follow the rim. Spacing around the hidden arc is inferred. Two reserved rim measurements improved from 1.35 to 0.53 pixels mean error. The walkway lip moved outward up to 3 m and down 0.5 m. Five painting columns show 43 of 218 tile pixels, previously 38. The last column shows none. Keep painted disks unnumbered. [Rim marks](../Plans/ShipHulls/delta-first-platform-edge.json) · [Measurements, source hashes and replay paths](../Testing/research-battleship-delta-tripo-foredeck.json).

The port fitting’s absolute painting error fell from 138.0 to 135.5 pixels. Its error relative to the nearby roof grew from 15.4 to 19.0 pixels. Next possible study compares the fitting’s fore-aft position with the cabin and nearest visible roof. Recheck the opposite roof and last hidden tile column in the original cameras.

Cabin ribs and glazing were checked from bow and port. Eight doorway rays reached the recessed room. Both rings survived on each of six outer engine collars. Tripo and the stern drawing show six outlets. Editable Delta has twelve. Their correspondence stays open. Revisit an older feature in more than one view on later passes.

## Verification and publication

The saved Blender scene and a fresh import of its glTF export agreed. Ten of 141 existing meshes changed. One mesh adds the platform lights. The published viewer source loaded study 240 in Chrome, responded to a drag and opened parent 235. The wrap rechecked 37 recorded file hashes. The report and Research Console answered on ports 8953 and 8776. The Aquila game was closed.

Aquila’s study commit `dc6a17e0c7` reached `origin/main`. Its eleven paths include the source marks, findings, report, viewer and session history. A separate wrap commit holds [the verified study push](../Testing/research-battleship-delta-foredeck-publication.json), this checkpoint and the restart prompt. Earlier local rounds 203–238 predate this session. Their working files and shared-file edits stay local. The Blender and glTF models, renders, journals and builds also stay local. The Windows copy received no art update or new game test. [Exact prior checkpoint](../History/game-direction/20261128T213348Z.md) · [Archive hash](../History/game-direction/20261128T213348Z.json).

Knowledge harvest for November 28 covers fixed mounting feet, separate overhead marks and error against neighboring roofs. [Modeling lesson](../../LESSONS.md#2026-11-28-m-check-the-footing-before-widening-a-housing-pair) · [Project knowledge](../../knowledge/game-direction.md#ship-art-from-concept-paintings) · [Owner feedback](../../reports/game-direction/DECISIONS.md).

## Windows and other work

Windows 172 awaits owner review before any replacement. Earlier checks passed in eight packaged checks and 22 editor groups. Last verified expedition ended in defeat, state **Failed**, helm **Hold**, revision 151681, parent 151680. Recheck the actual save before launch. Preserve both journals and launch without injected input. [Earlier Windows checks](../Testing/native-ship-finishes.json) · [Controls](../../native/Aquila/README.md#combat-simulator-on-windows).

Both 1,280 m review hulls and Delta studies 232, 234, 235 and 240 stay local. Glacier’s lower bow gear, passage lip, door offset, two bay crossings and oversized dish remain open. Delta’s older dish mount remains open. All 60 ships keep their gallery names. Starter and individual unlocks remain undecided. [Roster](../Plans/ShipHulls/README.md#rebuilt-exteriors-for-review).

D&B stays paused. Protect the private address. No provider, package or filing date was selected. [Publishing record](../../knowledge/publishing-business.md).

The last actual inbox submission was `reports/game-direction/inbox/20261126T015539Z.json`. Later direction came through chat. Sheet and Tripo budgets are spent. Git permission covered this session’s two commits and pushes. New modeling, spend, transfer, deployment and publication need fresh direction. Preserve peers and the shared index.

## Restart

[Copy the round 241 restart prompt](PROMPT_2026-11-28_delta-foredeck-wrap.txt).

Do not start any of this. Read, say where things stand, then wait.
