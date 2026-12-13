"""Aquila's local Unreal migration and Tripo Studio checks."""
import html
import importlib.util
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
KIT = Path((HERE.parent / "kit.path").read_text().strip())
spec = importlib.util.spec_from_file_location("page", KIT / "kit/page.py")
page = importlib.util.module_from_spec(spec)
spec.loader.exec_module(page)
decide = page.decide


def shared_parts(out):
    root = HERE.parents[1]
    checks = json.loads((root / "Docs/Testing/native-shared-parts.json").read_bytes())
    cases = checks["carriers"]

    def media(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def dispatch(ship, number, caption):
        take = checks["capture"][ship]
        clip = media(take["file"], f"r17-{ship}.mp4")
        if not clip:
            return f"<p>{html.escape(caption)} Local recording unavailable.</p>"
        poster = media(take["stills"]["cart"]["file"], f"r17-{ship}-poster.png")
        figure = page.figure(clip, f"17.{number}", caption)
        return figure.replace("<video ", f'<video poster="{poster}" ') if poster else figure

    def view(ship, action, stage, number, caption):
        row = next(r for r in cases[ship]["processes"] if r["action"] == action and stage + ".png" in r["images"])
        path = Path(row["directory"]) / "frames" / (stage + ".png")
        src = media(path, f"r17-{ship}-{action}-{stage}.png")
        if not src:
            return f"<p>{html.escape(caption)} Local picture unavailable.</p>"
        return page.figure(src, f"17.{number}", caption)

    result = decide.recap(
        "The shop can spend its last set of parts on a fighter or a turret. "
        "You can also keep the parts. Whichever gap you leave open stays open in the next duel.",
        [
            ("Choice", "Both ships offer the same three choices."),
            ("Fighter", "Two fighters launched. One turret slot stayed empty."),
            ("Turret", "The case reached deck dispatch. Only the surviving fighter launched."),
            ("Keep", "Both gaps remained and the carrier kept its parts."),
            ("Restart", "All four orders resumed two seconds in with no second charge."),
        ],
        dict(did="Added a second shop job on both Windows carriers.",
             why="The next duel shows what you gave up.",
             working="All six outcomes matched the orders, including saving the parts.",
             not_working="The case stops at deck dispatch. No freight lift yet.",
             next="Discuss the fighters and the rooms before an art pass."))
    body = dispatch("Delta", 1, "Delta Tree · Slot 59 fills at dispatch. Berth two stays empty.")
    body += dispatch("Glacier", 2, "Glacier Tongue · Slot 60 fills. Berth one stays empty.")
    body += """<p>Unreal 5.9 recorded these silent clips during editor play from copies of the saved Windows jobs.
    The red edge marks recording. Both clips start after the order.</p>
    <h3>One win, three choices</h3>
    <p>Neither first win left a turret slot empty. I started each comparison with one open slot.
    Each duel cost the winner one fighter. I compared three copies of each win.</p>"""
    body += page.grid(
        view("Delta", "Win", "choice", 3, "Delta Tree · One empty berth and one set of parts left."),
        view("Glacier", "Win", "choice", 4, "Glacier Tongue · Same choice, different vacancies."))
    body += """<table><thead><tr><th>Choice</th><th>Fighters launched</th><th>Turret slots filled</th><th>Sets left</th></tr></thead>
    <tbody><tr><td>Build fighter</td><td>2</td><td>59 of 60</td><td>0</td></tr>
    <tr><td>Build turret</td><td>1</td><td>60 of 60</td><td>0</td></tr>
    <tr><td>Save parts and fly</td><td>1</td><td>59 of 60</td><td>1</td></tr></tbody></table>
    <h3>Starting the next duel</h3>"""
    body += page.grid(
        view("Delta", "Fighter", "next", 5, "Delta Tree · Fighter order. Both berths full."),
        view("Glacier", "Fighter", "next", 6, "Glacier Tongue · The replacement takes the first berth."))
    body += page.grid(
        view("Delta", "Turret", "next", 7, "Delta Tree · Turret order. Only the first fighter remains."),
        view("Glacier", "Turret", "next", 8, "Glacier Tongue · The survivor keeps berth two."))
    body += page.grid(
        view("Delta", "Keep", "next", 9, "Delta Tree · Parts saved for another duel."),
        view("Glacier", "Keep", "next", 10, "Glacier Tongue · No free replacement on departure."))
    body += """<h3>Try the choice</h3>
    <p>Open either local shortcut. Each keeps its own progress. At the shop, press <kbd>B</kbd> for a fighter or <kbd>T</kbd> for a turret.
    Choose <b>Save parts and fly</b> to keep the set.</p>
    <table><thead><tr><th>Carrier</th><th>Shortcut from the project folder</th></tr></thead><tbody>
    <tr><td>Delta Tree</td><td><code>.runtime/parts17/Delta.cmd</code></td></tr>
    <tr><td>Glacier Tongue</td><td><code>.runtime/parts17/Glacier.cmd</code></td></tr></tbody></table>
    <p>The trial charges one set when you order. Delivery takes 26 seconds.
    The shop rejected duplicate orders and early departures.
    The other carrier kept its own parts. Both match journals stayed unchanged.</p>
    <p>Windows tests used automatic game actions. Manual controls and shortcut clicks remain untested. Review copies marked temporary.</p>
    <h3>Art discussion saved</h3>
    <p>Compare both fighters up close and in motion. Check how the visible fittings line up with the effects.
    Review hangars and machine shops together. Consider the AI core room too. No art pass started.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r17-result", "Both carriers kept the unfilled slots empty in the next duel.",
        body_html=body, short="Shared parts", follows="aquila-unreal-r16-parts")
    result += decide.whats_next(
        "aquila-unreal-r17-next", "No decision pending. I’d start the visual discussion with the fighters.",
        short="Art direction", follows="aquila-unreal-r16-next")
    return page.entry(17, "The last set of parts", result, when="2026-12-13 UTC")


def crew_route(out):
    root = HERE.parents[1]
    checks = json.loads((root / "Docs/Testing/native-shop-route.json").read_bytes())
    cases = {row["carrier"].split()[0]: row for row in checks["cases"]}

    def media(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def walk(ship, number):
        take = checks["capture"][ship]
        stills = take["stills"]

        def mark(tag):
            minutes, seconds = divmod(round(stills[tag]["elapsed"]), 60)
            return f"{minutes}:{seconds:02d}"

        caption = (f'{cases[ship]["carrier"]} · Counter {mark("counter")} · Delivery {mark("delivery")} '
                   f'· Back at {cases[ship]["station"]} {mark("home")}')
        clip = media(take["file"], f"r15-{ship}.mp4")
        if not clip:
            return f"<p>{html.escape(caption)} Local recording unavailable.</p>"
        poster = media(stills["ramp"]["file"], f"r15-{ship}-poster.png")
        figure = page.figure(clip, f"15.{number}", caption)
        return figure.replace("<video ", f'<video poster="{poster}" ') if poster else figure

    def view(ship, stage, number, caption):
        run = cases[ship]["attempts"][-1]
        path = Path(run["directory"]) / "frames" / (stage + ".png")
        src = media(path, f"r15-{ship}-{stage}.png")
        if not src:
            return f"<p>{html.escape(caption)} Local picture unavailable.</p>"
        return page.figure(src, f"15.{number}", caption)

    result = decide.recap(
        "You can walk from the crew corridor to either shop and back. "
        "Follow the cart all the way to the empty berth. The new fighter flies alongside the survivor.",
        [
            ("Start", "Leave Junction 01 on Delta Tree or the lift lobby on Glacier Tongue."),
            ("Route", "Pass through the airlock and follow the lights beside Peregrine."),
            ("Order", "One set of parts buys one replacement. Delivery takes 26 seconds."),
            ("Return", "Walk back through the same airlock without loading another room."),
            ("Shortcut", "You can still go straight to the gallery."),
        ],
        dict(did="Connected both simulator shops to the crew corridors.",
             why="You can see where the replacement comes from and how it reaches the hangar.",
             working="Both carriers passed three full walks on Windows.",
             not_working="Manual controls and shuttle flight remain untested.",
             next="Both walks are ready to play locally."))
    body = walk("Delta", 1) + walk("Glacier", 2)
    body += """<p>Unreal 5.9 recorded both guided walks in live editor play from private copies of the Windows saves.
    Silent, full speed. No dropped frames. The red edge marks recording. Times are approximate.</p>
    <h3>Try it on Windows</h3>
    <p>Each shortcut starts at a crew station. The first visit copies a win with one fighter left.
    Later visits keep progress separately for each ship.</p>
    <table><thead><tr><th>Carrier</th><th>Shortcut from the project folder</th></tr></thead><tbody>
    <tr><td>Delta Tree</td><td><code>.runtime/route15/Delta.cmd</code></td></tr>
    <tr><td>Glacier Tongue</td><td><code>.runtime/route15/Glacier.cmd</code></td></tr>
    </tbody></table>
    <p>At the empty cart, press <kbd>B</kbd> to build. You’ll follow the cart as it moves.
    Press <kbd>R</kbd> to walk back, even if you skip the order.
    <kbd>Tab</kbd> brings back shop controls.</p>
    <p>Move the mouse to look around. <kbd>WASD</kbd> takes over walking.
    <kbd>F</kbd> retraces your detour and rejoins the route.
    From shop controls, <kbd>J</kbd> starts the crew walk and <kbd>V</kbd> opens the gallery.</p>
    <h3>Inside the Windows build</h3>"""
    body += page.grid(
        view("Delta", "airlock", 3, "Delta Tree · The crew airlock opens onto the shuttle."),
        view("Glacier", "shuttle", 4, "Glacier Tongue · The marked aisle runs between the wings."))
    body += page.grid(
        view("Delta", "ramp", 5, "The ramp rises 8 m to the shop entrance."),
        view("Glacier", "counter", 6, "Berth one stands empty. The parts are still yours."))
    body += page.grid(
        view("Delta", "cart", 7, "Delta Tree · The cart carries the new fighter past the survivor."),
        view("Glacier", "berth", 8, "Glacier Tongue · Both fighters count as aboard once the cart arrives."))
    body += page.grid(
        view("Delta", "home", 9, "Back at the junction between Research and Command."),
        view("Glacier", "home", 10, "Back at the lift with both berths full."))
    body += """<h3>Round trips</h3>
    <p>One character walked the whole way. Each test crossed the airlock and shop door twice.</p>
    <table><thead><tr><th>Carrier</th><th>Distance walked</th><th>Distance from start on return</th><th>New fighter</th></tr></thead><tbody>"""
    for case in cases.values():
        run = case["attempts"][-1]
        body += (f'<tr><td>{case["carrier"]}</td><td>{run["metres"]:.2f} m</td>'
                 f'<td>{run["home"]:.3f} m</td><td>Berth {run["berth"]}</td></tr>')
    body += """</tbody></table>
    <p>I moved one parked craft in each simulator hangar to clear the aisle. All five remain.
    Both roofs fit. Allowing for hull ribs leaves 2.973 m above Delta Tree’s shop and 0.89 m above Glacier Tongue’s. The shuttle had room to rise and approach the closed gate.
    I checked clearance before and after delivery without flying it.</p>
    <p>In each next duel, the survivor and replacement launched once each.
    Separate checks resumed a saved job without a second charge.
    Both match journals stayed unchanged.</p>
    <p>All checks used automatic movement and game actions. Manual controls and shortcut clicks remain untested.
    Both recordings and all review copies are marked temporary.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r15-result", "Both crew routes now reach the machine shop, the fighter berths and home.",
        body_html=body, short="Crew routes", follows="aquila-unreal-r14-walk")
    result += decide.whats_next(
        "aquila-unreal-r15-next", "Both walks are ready locally. No choice pending. Other shop jobs and match changes await separate approval.",
        short="Ready on Windows", follows="aquila-unreal-r14-next")
    return page.entry(15, "From the crew corridor to the fighter berth and back", result, when="2026-12-13 UTC")


def machine_shop(out):
    root = HERE.parents[1]
    checks = json.loads((root / "Docs/Testing/native-machine-shop.json").read_bytes())
    cases = {row["carrier"].split()[0]: row["processes"] for row in checks["cases"]}

    def media(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def delivery(ship, number, caption):
        take = checks["capture"][ship]
        clip = media(take["file"], f"r13-{ship}.mp4")
        if not clip:
            return f"<p>{html.escape(caption)} Local recording unavailable.</p>"
        poster = media(take["stills"]["moving"]["file"], f"r13-{ship}-poster.png")
        figure = page.figure(clip, f"13.{number}", caption)
        return figure.replace("<video ", f'<video poster="{poster}" ') if poster else figure

    def view(ship, stage, number, caption):
        run = cases[ship][0 if stage in ("winner", "empty") else 1]
        path = Path(run["directory"]) / "frames" / (stage + ".png")
        src = media(path, f"r13-{ship}-{stage}.png")
        if not src:
            return f"<p>{html.escape(caption)} Local picture unavailable.</p>"
        return page.figure(src, f"13.{number}", caption)

    result = decide.recap(
        "Both ships can build a replacement fighter. Spend the parts or keep them. "
        "You can walk beside the cart as it rolls into the hangar. The new fighter flies in the next duel.",
        [
            ("Order", "Each ship starts with enough parts for one fighter."),
            ("Walk", "Follow the cart from the shop to the hangar, or watch from either room."),
            ("Restart", "Each job resumed two seconds in, with no second charge."),
            ("Launch", "The survivor and its replacement both flew in the second duel."),
            ("Stock", "Spent parts stayed spent into the third duel."),
        ],
        dict(did="Built a walkable machine shop for both carriers in the Windows simulator.",
             why="Losing a fighter now gives you a choice about spending parts.",
             working="Both crews delivered one fighter to the right berth after a restart.",
             not_working="The rooms are separate from the full ship interiors. Only fighter orders work.",
             next="Try a delivery locally. Other jobs and campaign changes remain open."))
    body = delivery("Delta", 1, "Delta Tree · The survivor keeps berth one. A new fighter takes berth two.")
    body += delivery("Glacier", 2, "Glacier Tongue · The replacement reaches berth one. The survivor stays in berth two.")
    body += """<p>Unreal 5.9 recorded live editor play from copies of both Windows saves.
    Each silent clip lasts about 26 seconds. The red edge marks recording. No dropped frames.</p>
    <h3>Try a delivery</h3>
    <p>Open either local shortcut. Each starts from a separate copy of a win and keeps your progress.</p>
    <table><thead><tr><th>Carrier</th><th>Shortcut from the project folder</th></tr></thead><tbody>
    <tr><td>Delta Tree</td><td><code>.runtime/shop13/Delta.cmd</code></td></tr>
    <tr><td>Glacier Tongue</td><td><code>.runtime/shop13/Glacier.cmd</code></td></tr></tbody></table>"""
    body += page.grid(
        view("Glacier", "winner", 3, "After the last fighter lands, choose Machine shop."),
        view("Delta", "empty", 4, "Build fighter spends the parts. Save parts and fly keeps them."))
    body += """<h3>Walk beside the cart</h3>
    <p>Press <kbd>B</kbd> to build, then <kbd>V</kbd> to walk. Move the mouse to look around.
    Use <kbd>WASD</kbd> to take over, <kbd>F</kbd> to follow again and <kbd>Tab</kbd> to leave the gallery.
    Work continues while you watch from the hangar. <b>Save and exit</b> stops work until you return.</p>"""
    body += page.grid(
        view("Delta", "gallery", 5, "The overhead gantry passes over the wings."),
        view("Glacier", "transfer", 6, "The door opens onto the surviving fighter."))
    body += page.grid(
        view("Delta", "crossed", 7, "From the hangar gallery, the cart still has a few metres to go."),
        view("Glacier", "delivered", 8, "Only at delivery does the count reach two. Next duel starts automatic service."))
    body += """<h3>Three duels per carrier</h3>
    <p>Combat decided the losses. Each Windows run closed during assembly.
    Reopening restored the same job and rejected a duplicate order. Each walk covered 59.94 m.
    The cart travelled 64 m. Each replacement launched once.</p>"""
    body += page.grid(
        view("Delta", "delivered", 9, "The cart stops beside Delta Tree’s survivor. The count now reads two."),
        view("Glacier", "second", 10, "The next duel. Both sides have two fighters out."))
    body += """<p>Both second fights looked identical at this point. The flight log identifies each replacement.</p>
    <table><thead><tr><th>First winner</th><th>Returned</th><th>Replaced</th><th>Launches in duel two</th></tr></thead><tbody>
    <tr><td>Delta Tree</td><td>Fighter one</td><td>Fighter two</td><td>One each</td></tr>
    <tr><td>Glacier Tongue</td><td>Fighter two</td><td>Fighter one</td><td>One each</td></tr>
    </tbody></table>"""
    body += """<p>Glacier Tongue won both second duels. The third duel kept each carrier’s remaining parts. Replay reset the trial.
    Both match journals stayed unchanged.</p>
    <p>Windows checks used game actions and automatic walking. Manual controls remain untested.
    The full-size shop and two berths form a separate simulator area. Parts and timing are trial settings.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r13-result", "Both carriers delivered and launched a replacement after a mid-build restart.",
        body_html=body, short="Fighter delivery", follows="aquila-unreal-r12-shop")
    result += decide.whats_next(
        "aquila-unreal-r13-next", "Ready to play locally. Connecting these rooms to the rest of each ship needs a separate decision.",
        short="Windows prototype", follows="aquila-unreal-r12-next")
    return page.entry(13, "From the machine shop to the flight deck", result, when="2026-12-13 UTC")


def next_duel(out):
    root = HERE.parents[1]
    checks = json.loads((root / "Docs/Testing/native-next-duel.json").read_bytes())
    capture = checks["editorCapture"]
    cases = {(row["carrier"].split()[0], row["survivors"]): row["processes"] for row in checks["cases"]}

    def media(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        if (out / "media" / name).is_file():
            return "media/" + name
        return None

    def view(ship, count, stage, number, caption):
        run = cases[ship, count][0 if stage == "winner" else 1]
        path = Path(run["directory"]) / "frames" / (stage + ".png")
        src = media(path, f"r9-{ship}{count}-{stage}.png")
        if not src:
            return f"<p>{html.escape(caption)} Local picture unavailable.</p>"
        return page.figure(src, f"9.{number}", caption)

    result = decide.recap(
        "The winner keeps the fighters that came home. The hangar repairs and reloads them. "
        "If both were lost, the carrier goes into the next fight alone.",
        [
            ("Next duel", "Wait for the winner’s fighters to land, then choose Next duel."),
            ("Hangar", "Only occupied berths get service."),
            ("Resume", "Each carrier has a separate save in the simulator."),
            ("Replay duel", "Both sides start fresh with the selected fittings."),
            ("Windows", "Six fights and six restarts passed. Both campaign journals stayed unchanged."),
        ],
        dict(did="Added Next duel for Delta Tree and Glacier Tongue.",
             why="Losing a fighter now matters in the next fight.",
             working="Both carriers launched exactly the fighters they recovered, even after closing and reopening the game.",
             not_working="No manual mouse or keyboard test yet.",
             next="No decision pending. Replacement fighters and campaign progress remain separate."))
    clip = media(capture["file"], "r9-next-duel.mp4")
    if clip:
        poster = media(capture["stills"]["repair"]["file"], "r9-poster.png")
        body = page.figure(clip, "9.1", "Glacier Tongue repairs and rearms fighter two. Berth one stays empty.")
        if poster:
            body = body.replace("<video ", f'<video poster="{poster}" ')
        body += """<p>Unreal 5.9 recorded 29 seconds of live editor play from the saved Windows battle.
        The red edge marks recording. Sound off. No dropped frames.</p>"""
    else:
        body = "<p>Local recording unavailable here.</p>"
    body += """<h3>Continue now or later</h3>
    <p><b>Next duel</b> saves the winner’s wing before service. Each carrier keeps its latest save.
    Both ships get standard fittings for the next fight. The opponent brings two fresh fighters.</p>"""
    body += page.grid(
        view("Glacier", 1, "winner", 2, "After victory, choose Next duel beside Replay duel."),
        view("Glacier", 1, "menu", 3, "After reopening the game, choose Resume Glacier Tongue."))
    body += """<h3>Who came back?</h3>
    <p>I varied starting equipment and wing sizes. Combat decided the losses without scripted hits.
    These hangars show the six Windows saves after a restart.</p>"""
    for i, (n, delta, glacier) in enumerate([
        (1, "Only fighter one returned.", "Only fighter two returned."),
        (2, "Both returned damaged.", "Both returned damaged."),
        (0, "Fights alone.", "Fights alone."),
    ]):
        body += page.grid(
            view("Delta", n, "ready", 4 + 2*i, "Delta Tree. " + delta),
            view("Glacier", n, "ready", 5 + 2*i, "Glacier Tongue. " + glacier))
    body += """<h3>Second fight</h3>
    <p>All twelve runs checked the launches through the first 36 seconds of battle two.
    Three engine warnings per run concerned test names. No game errors.
    All 30 editor combat checks and 34 Python tests passed.</p>"""
    body += page.grid(
        view("Glacier", 1, "second", 10, "Glacier Tongue launches the survivor against two fresh fighters."),
        view("Delta", 0, "second", 11, "Delta Tree fights without a wing."))
    result += decide.info_thread(
        "aquila-unreal-r9-result", "Both carriers can take their surviving fighters into the next duel.",
        body_html=body, short="Next duel", follows="aquila-unreal-r8-next-duel")
    result += decide.whats_next(
        "aquila-unreal-r9-next", "Ready to play locally on Windows. Campaign changes and replacement fighters need separate approval.",
        short="Simulator ready", follows="aquila-unreal-r8-next")
    return page.entry(9, "Next duel keeps the fighters that came home", result, when="2026-12-13 UTC")


def main(out):
    out.mkdir(parents=True, exist_ok=True)
    content = decide.recap(
        "Aquila used Epic’s prebuilt Launcher 5.8.4 only. DuskForge’s separate source upgrade left Aquila unchanged. "
        "The 5.9 draft stays separate until Launcher 5.9 is available.",
        [
            ("First build", "Epic’s Launcher supplied Aquila’s original 5.8.4 engine."),
            ("Latest build", "The fighter package used the same engine."),
            ("DuskForge", "Its source editor reports 5.9.0 despite the older folder name."),
            ("Local check", "No installed Launcher 5.9 found."),
            ("Draft", "Nine checks passed without opening Unreal."),
        ],
        dict(did="Checked which engine made Aquila’s first and latest builds.",
             why="A separate game switched engines on this computer.",
             working="Both Aquila builds used Epic’s prebuilt 5.8.4.",
             not_working="The new Launcher version still needs installation.",
             next="Keep the current project intact until the new version can be tested."))
    body = """<table><thead><tr><th>Evidence</th><th>Finding</th></tr></thead><tbody>
    <tr><td>First native build</td><td>Launcher registration and installed build marker verified. Changelist <code>58902052</code>.</td></tr>
    <tr><td>Game and editor</td><td>Both build receipts show <code>5.8.4</code> and the same changelist.</td></tr>
    <tr><td>Fighter build</td><td>Packaging ran directly from <code>C:/Program Files/Epic Games/UE_5.8</code>. The game log confirms <code>5.8.4-58902052</code>.</td></tr>
    <tr><td>DuskForge</td><td>Separate source build at <code>C:/UE_5.8.2</code>. Its project receipt and editor both report <code>5.9.0</code>.</td></tr>
    <tr><td>Upgrade draft</td><td>Both build targets, ten Python importers and project MCP settings prepared separately. No change to active builds.</td></tr>
    <tr><td>Still open</td><td>No 5.9 compile, package, editor import or live MCP connection tested for Aquila.</td></tr>
    </tbody></table>
    <p><a href="https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor">Epic’s editor tools</a>
    · <a href="https://dev.epicgames.com/documentation/en-us/unreal-engine/using-python-with-ai-agents-in-unreal-engine">Python tools</a></p>"""
    content += decide.info_thread("aquila-unreal-r1-proof", "Aquila used Launcher 5.8.4 only.", body_html=body, short="Build evidence")
    content += decide.whats_next("aquila-unreal-r1-next", "Keeping Aquila on Epic’s prebuilt engine requires Launcher 5.9 before testing the upgrade.", short="Launcher 5.9")
    entry = page.entry(1, "Which engine built Aquila?", content, when="2026-12-12 UTC")
    tripo = decide.recap(
        "Yes. We generated eight turrets and two fighters on the Tripo Studio website. "
        "We adapted them in Blender and tested them in Aquila. All ten original models still match their saved records.",
        [
            ("Tripo Studio", "Ten completed jobs used H3.1 on the website."),
            ("Turrets", "Four designs per carrier cost 440 Studio credits total."),
            ("Fighters", "One design per carrier cost 110 Studio credits total."),
            ("Earlier trial", "A separate Delta Tree model through Tripo cost 12 Higgsfield credits."),
            ("Your work", "Your two manual carrier exports helped guide hull details."),
        ],
        dict(did="Checked Tripo receipts and the original 3D models.",
             why="You asked whether we used Tripo to generate game assets.",
             working="The Windows simulator tested all ten adapted designs.",
             not_working="The earlier Delta trial missed the ship’s shape.",
             next="No new generation requested."))
    tripo += decide.info_thread(
        "aquila-unreal-r2-tripo", "All ten downloaded originals match their recorded file hashes and job IDs.",
        "<p>The Studio jobs used 55 credits each. The earlier Higgsfield trial stayed a reference.</p>",
        short="Tripo receipts")
    tripo += decide.whats_next("aquila-unreal-r2-next", "Jake will install Launcher 5.9 before Aquila’s upgrade checks.", short="Engine installation")
    entry = page.entry(2, "Tripo models in Aquila", tripo, when="2026-12-12 UTC") + entry
    upgrade = decide.recap(
        "Aquila now builds with Launcher 5.9.0. Codex connected to Tripo Studio and found H3.5 on all three model tools. "
        "No generation or spending. Both saves unchanged.",
        [
            ("Windows", "Editor and game built. Windows package passed its checks."),
            ("Unreal tools", "Codex found 120 editor toolsets and connected to Insights."),
            ("Python", "Updated ten import scripts and imported both existing fighters in an isolated copy."),
            ("Tripo", "All 32 local requests passed checks against the live tool definitions."),
            ("Android", "This Launcher installation lacks the phone build component."),
        ],
        dict(did="Updated Aquila to your new Unreal install and connected Tripo Studio.",
             why="Aquila used a separate engine from DuskForge.",
             working="Windows builds work. Tripo lists the new model for text, single views and multiple views.",
             not_working="Phone builds still need Android support. No new Tripo model tested.",
             next="Keep existing models and saves intact. New jobs need your approval."))
    body = """<table><thead><tr><th>Check</th><th>Result</th></tr></thead><tbody>
    <tr><td>Launcher</td><td>Editor and game receipts match <code>5.9.0</code>, changelist <code>61469031</code>. No older engine fallback.</td></tr>
    <tr><td>Windows</td><td>Fixed a shader error. Final cook had zero errors or warnings.
    Epic’s Fab plugin still logs a build warning.</td></tr>
    <tr><td>Local package</td><td><code>.runtime/ue59-check/package/Windows/Aquila.exe</code>. Game stayed closed. Desktop shortcuts still open earlier builds.</td></tr>
    <tr><td>Editor tests</td><td>All 28 combat checks passed. Two logged connection timeouts. No input sent.</td></tr>
    <tr><td>Python</td><td>Embedded Python <code>3.13.17</code> read back eight fighter parts. All 21 repository Python tests passed.</td></tr>
    <tr><td>Studio</td><td>Codex signed in and found 39 tools. Project skill <code>0.1.15</code>. Claude Code and Cursor settings saved. Sign-ins untested there.</td></tr>
    <tr><td>Local defaults</td><td>H3.5 Preview <code>v3.5-20261108</code>. Up to five million triangles, 4K textures and PBR maps. No native quads.</td></tr>
    <tr><td>Limits</td><td>No uploads, generated models, charges or changes to the ten Studio originals. No Android build.</td></tr>
    </tbody></table>
    <p><a href="https://developers.tripo3d.ai/en/docs/h35-model">Tripo H3.5 Preview</a>
    · <a href="https://studio.tripo3d.ai/mcp">Studio connection</a>
    · <a href="https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor">Unreal editor tools</a></p>"""
    upgrade += decide.info_thread("aquila-unreal-r3-proof", "Launcher 5.9 builds Aquila. Tripo Studio offers H3.5.", body_html=body, short="Upgrade checks")
    upgrade += decide.whats_next("aquila-unreal-r3-next", "Windows needs nothing else. For phone builds, add Android in Launcher 5.9 Options. New Tripo jobs await approval.", short="Remaining steps")
    entry = page.entry(3, "Launcher 5.9 and Tripo H3.5", upgrade, when="2026-12-12 UTC") + entry
    audit = decide.recap(
        "Aquila’s shared rule, current guides and scripts now use Launcher 5.9. "
        "I checked the installed tools against your reference. Python can discard unsaved level edits by default. "
        "Both workflows now require an explicit stop on unsaved changes.",
        [
            ("Live inventory", "Aquila registered 2,357 editor tools, 120 toolsets and 85 skills."),
            ("Comparison", "Of 287 shared tool names, 27 changed which arguments are required."),
            ("Python", "All direct Unreal names in the ten importers resolved in the editor."),
            ("Tests", "All 26 repository Python tests passed. Both fighter meshes loaded without edits."),
            ("Connections", "Codex discovery worked. Claude Code and Cursor each reported pending approval."),
        ],
        dict(did="Updated the shared rule, scripts and guides after checking the installed editor.",
             why="Some published defaults differ from what this build does.",
             working="The editor and its internal registry agree on every tool group and count.",
             not_working="The installed Python bridge lacks the stub search in your reference.",
             next="Use live lookup before calling tools. Keep unsaved changes protected."))
    checks = """<table><thead><tr><th>Area</th><th>Finding</th></tr></thead><tbody>
    <tr><td>Level changes</td><td>The MCP tool defaults to stopping. Python defaults to discarding unsaved changes.
    The shared instructions require stopping in both. No level change tested.</td></tr>
    <tr><td>Editor</td><td>Launcher <code>5.9.0</code>, changelist <code>61469031</code>.
    Access includes 970 read, 1,297 write and 90 execute operations. No mass execution.</td></tr>
    <tr><td>Python</td><td>Embedded <code>3.13.17</code>. Indexed 902 installed scripts and 65,956 public Python entries.
    Use live symbol search. No <code>grep_stubs</code> here.</td></tr>
    <tr><td>Insights</td><td>Separate server exposed 47 operations in 11 groups. No trace opened or recorded.</td></tr>
    <tr><td>Earlier release</td><td>Matched 5.8.4 host returned 836 tools. It logged a missing Game Features rule.
    No older build added to Aquila.</td></tr>
    <tr><td>Unattended checks</td><td>Runner now checks the exit code, result file, logged errors and suppressed dialogs.
    Read-only run passed. No new asset writes or game launch.</td></tr>
    <tr><td>Saved work</td><td>Shared instructions updated once. Claude imports them. Existing tests and historical receipts retained.
    Both journals unchanged.</td></tr>
    <tr><td>Local guide</td><td><code>Docs/AI/Unreal/README.md</code>. Includes the comparison, skills, signatures, schemas and verification limits.</td></tr>
    <tr><td>Unrelated check</td><td>The ship guide still links to a missing earlier download.</td></tr>
    </tbody></table>
    <p><a href="https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor">Epic’s MCP guide</a>
    · <a href="https://dev.epicgames.com/documentation/en-us/unreal-engine/using-python-with-ai-agents-in-unreal-engine">Python tools</a></p>"""
    audit += decide.info_thread("aquila-unreal-r4-proof", "The installed editor confirmed two differences from your reference.", body_html=checks, short="Live audit")
    audit += decide.whats_next("aquila-unreal-r4-next", "Codex needs no approval. Approve the project servers separately if using Claude Code or Cursor.", short="Other clients")
    entry = page.entry(4, "Unreal 5.9 tool and script audit", audit, when="2026-12-12 UTC") + entry
    wrap = decide.recap(
        "The Unreal 5.9 and Tripo changes reached the main branch. "
        "All 159 earlier changes stayed local. The restart prompt keeps carrier work paused.",
        [
            ("Source", "Git verified all 73 paths against the reviewed changes."),
            ("Windows", "Packaging succeeded. All 28 editor combat checks passed."),
            ("Python", "All 27 tests passed, including the inventory checksum check."),
            ("Tripo", "All 32 offline examples passed. No paid request ran."),
            ("Saves", "Both journals matched their earlier checksums. No game launch."),
        ],
        dict(did="Saved Aquila’s setup, test results and restart instructions.",
             why="The next session needs the verified engine choice and the limits on further work.",
             working="The remote branch matched the source commit.",
             not_working="The ship guide still points to a missing download.",
             next="Read the saved handoff and wait for Jake."))
    prompt = (HERE.parents[1] / "Docs/Handoffs/PROMPT_2026-12-12_unreal.txt").read_text(encoding="utf-8")
    record = """<table><thead><tr><th>Record</th><th>Result</th></tr></thead><tbody>
    <tr><td>Push</td><td><code>b9bc0e63ef</code> verified on <code>origin/main</code>.
    The Git guard checked 1,655 files without failures.</td></tr>
    <tr><td>Shared notes</td><td>A separate Git index kept earlier edits out of both shared notes.</td></tr>
    <tr><td>Local files</td><td>Builds, assets, full engine reference text and four installed Tripo files stayed local.
    Git includes the Tripo version, checksums and restore steps.</td></tr>
    <tr><td>Limits</td><td>Two network probes timed out. Fab logged a dependency warning.
    No packaged playthrough or Android build.</td></tr>
    <tr><td>Handoff</td><td>Saved the prior checkpoint with its checksum.
    Current checkpoint in <code>Docs/Handoffs/HANDOFF_2026-12-12_unreal.md</code>.</td></tr>
    </tbody></table><h3>Restart prompt</h3>"""
    record += "<pre>" + html.escape(prompt) + "</pre>"
    wrap += decide.info_thread("aquila-unreal-r5-info", "The remote branch matched the reviewed source.", body_html=record, short="Push verified")
    wrap += decide.whats_next("aquila-unreal-r5-next", "Session closed. Carrier work stays paused until Jake decides on the two-battle test.", short="Paused")
    entry = page.entry(5, "Unreal and Tripo session wrap", wrap, when="2026-12-12 UTC") + entry
    resume = decide.recap(
        "We left off with carrier fighters. A fresh duel brings both fighters back, even after a loss. "
        "The proposed test would keep one berth empty and send only the repaired survivor into battle two.",
        [
            ("Tools", "The Unreal 5.9 and Tripo upgrade is complete."),
            ("Carriers", "Delta Tree and Glacier Tongue each start with two fighters and have room for ten."),
            ("Flight", "You approved both swarms and the smoother turns."),
            ("Open choice", "The two-battle hangar test still needs your approval."),
            ("Saves", "Each carrier would use a separate test save. Both real journals stay untouched."),
        ],
        dict(did="Checked where we stopped before the engine upgrade.",
             why="The next step depends on what happens after a fighter comes home damaged.",
             working="Both carriers can launch fighters and recover survivors.",
             not_working="A new duel replaces lost fighters.",
             next="Decide whether to test fighter losses and repairs across two battles."))
    resume += decide.question(
        "aquila-unreal-r6-hangar",
        "Should I build the two-battle hangar test for both carriers?",
        [("build", "Build the hangar test (my recommendation)"), ("wait", "Leave it for later")],
        short="Carrier hangars", follows="aquila-unreal-r5-next",
        why="I recommend testing because reloading before repairs would show whether the game remembers both loss and damage.",
        excerpt_html=("Proposed test", """<table><thead><tr><th>Step</th><th>Expected result for each carrier</th></tr></thead><tbody>
        <tr><td>First battle</td><td>Two fighters launch. One is lost. The damaged survivor returns to its own berth.</td></tr>
        <tr><td>Reload before repairs</td><td>One berth stays empty. The survivor still has damage.</td></tr>
        <tr><td>Hangar service</td><td>The carrier automatically repairs and rearms the survivor.</td></tr>
        <tr><td>Second battle</td><td>Only that fighter launches.</td></tr>
        </tbody></table>"""),
        refs=[("http://127.0.0.1:8953/?agentreport=1&paseoAgent=75d49b37-c2d3-46e0-a76a-6cbe856b06fc",
               "Carrier report, round 386")])
    resume += decide.whats_next(
        "aquila-unreal-r6-next", "No test started. If approved, check both real journals before launching with isolated saves.",
        short="Awaiting approval")
    entry = page.entry(6, "Where we left off with carrier fighters", resume, when="2026-12-13 UTC") + entry
    result = decide.recap(
        "Both carriers passed the two-battle test on Unreal 5.9. Each kept its empty berth after a restart. "
        "Only the survivor launched again.",
        [
            ("Approval", "You chose to build the test in carrier round 386."),
            ("Delta Tree", "Fighter two came home."),
            ("Glacier Tongue", "Fighter one came home."),
            ("Service", "Both survivors returned at 25% hull and launched fully repaired and rearmed."),
            ("Saves", "Each carrier used a separate test save. Both real journals stayed unchanged."),
        ],
        dict(did="Ran the packaged Windows game four times, including a fresh restart for each carrier.",
             why="A restart shows whether the save remembers both damage and loss.",
             working="All four final runs finished without warnings or errors.",
             not_working="The first hit was scripted. This exercise does not test battle balance.",
             next="Review both launches in the carrier report. No choice pending."))
    result += decide.info_thread(
        "aquila-unreal-r7-carriers", "Your answer in the carrier report covered both ships.",
        body_html="""<p><a href="http://127.0.0.1:8953/?agentreport=1&amp;paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4">Compare both carriers in round 387</a></p>
        <p>All 29 editor combat checks and 31 Python tests passed.
        The first package showed four material warnings during play.
        I fixed those materials in a separate build copy and repeated the runs.
        The main project retained all 1,453 content files unchanged.</p>""",
        short="Carrier results", follows="aquila-unreal-r6-hangar")
    result += decide.whats_next(
        "aquila-unreal-r7-next", "Exercise complete. Ordinary duels and campaigns still use their existing rules.",
        short="Local test complete", follows="aquila-unreal-r6-next")
    entry = page.entry(7, "Both carriers passed the hangar test", result, when="2026-12-13 UTC") + entry
    proposal = decide.recap(
        "I’d add Next duel beside Replay duel. Let the first fight decide which fighters come home. "
        "The winning carrier would face a fresh opponent with only the fighters it recovered.",
        [
            ("First duel", "Let both wings fly without scripting a loss."),
            ("Recovery", "Save the winner’s returning fighters in their own berths before repairs."),
            ("Hangar", "Repair and rearm survivors automatically. Leave lost fighters’ berths empty."),
            ("Next duel", "If every fighter was lost, the winning carrier fights alone."),
            ("Replay duel", "Keep the existing fresh start for both sides."),
        ],
        dict(did="Checked how the simulator starts another fight.",
             why="The hangar test always arranged one loss and one damaged survivor.",
             working="Both carriers kept the correct fighter after restarting.",
             not_working="An ordinary replay still restores the full starting wing.",
             next="Decide whether to try a second duel with the fighters that came home."))
    proposal += decide.question(
        "aquila-unreal-r8-next-duel",
        "Should I add Next duel for both carriers in the Windows simulator?",
        [("build", "Add Next duel (my recommendation)"), ("defer", "Leave it for later")],
        short="Next duel", follows="aquila-unreal-r7-carriers",
        why="I recommend it because we can see what losing a fighter costs in the very next battle.",
        excerpt_html=("Proposed checks", """<table><thead><tr><th>Starting pair after combat</th><th>After reopening the save</th></tr></thead><tbody>
        <tr><td>Both return</td><td>Both launch after service.</td></tr>
        <tr><td>One returns</td><td>Only that fighter launches, from its original berth.</td></tr>
        <tr><td>Neither returns</td><td>No fighters launch. No free replacements.</td></tr>
        </tbody></table><p>Only the winner’s fighter roster would carry over. Separate simulator saves would keep both campaign journals untouched.</p>"""),
        refs=[("http://127.0.0.1:8953/?agentreport=1&paseoAgent=6571a342-7d2d-4f6d-b0f6-863bd65f08f4",
               "Previous hangar test, round 387")])
    proposal += decide.whats_next(
        "aquila-unreal-r8-next", "Awaiting your choice. Campaign progression and replacement costs stay open.",
        short="Simulator only", follows="aquila-unreal-r7-next")
    entry = page.entry(8, "What if no fighters come home?", proposal, when="2026-12-13 UTC") + entry
    entry = next_duel(out) + entry
    tracking = decide.recap(
        "Recordings made for you to judge are temporary. I tracked earlier takes and report copies too. "
        "Nothing was deleted.",
        [
            ("Earlier work", "Test records identified individual clips. I found no shared cleanup list."),
            ("Inventory", "The first scan found 103 distinct videos across 335 paths."),
            ("Temporary", "300 paths contain review footage, including copies."),
            ("Keep", "I protected 35 paths in asset storage."),
            ("Later cleanup", "Check which reports, tests and original assets still need each file."),
        ],
        dict(did="Created a local inventory with locations, dates, file sizes and purpose.",
             why="Several names can point to one file. Deleting one name may save no space.",
             working="Three review scripts register new video exports automatically.",
             not_working="Editor recordings and report copies still need an explicit label.",
             next="Refresh the inventory after each recording session. Cleanup waits for approval."))
    tracking += decide.info_thread(
        "aquila-unreal-r10-recordings", "Review footage stays local until cleanup.",
        body_html="""<p>I recorded both takes and the playback copy from <a href="#h9">the Next duel review</a>.
        The inventory flags matching report media and test records.</p>
        <table><thead><tr><th>First scan</th><th>Count</th></tr></thead><tbody>
        <tr><td>Files after counting shared names once</td><td>225</td></tr>
        <tr><td>Bytes across those files</td><td>246,559,586</td></tr>
        <tr><td>Paths awaiting classification</td><td>0</td></tr>
        </tbody></table><p>Actual space recoverable remains unknown.
        Replacing a file at the same path leaves the new content unclassified.
        All 39 Python tests passed.</p>""",
        short="Recording inventory", follows="aquila-unreal-r9-result")
    tracking += decide.whats_next(
        "aquila-unreal-r10-next", "Update the inventory after each review. No cleanup scheduled.",
        short="Future reviews", follows="aquila-unreal-r9-next")
    entry = page.entry(10, "Review recordings are temporary", tracking, when="2026-12-13 UTC") + entry
    replacements = decide.recap(
        "I’d test one replacement fighter per carrier across three duels. "
        "After a loss, use the spare parts now or save them for later. "
        "If both fighters were lost, only one could come back.",
        [
            ("Today", "Next duel carries empty berths forward."),
            ("Proposed limit", "Give each carrier enough spare parts to build one fighter for the whole trial."),
            ("Choice", "Fill an empty berth after victory or keep the parts."),
            ("Restart", "Check that reopening the save preserves the new fighter and the remaining parts."),
            ("Scope", "Windows simulator only, with separate saves for Delta Tree and Glacier Tongue."),
        ],
        dict(did="Checked the open work after Next duel.",
             why="A carrier can win a battle and have no fighters left.",
             working="Survivors already return to their original berths for automatic repairs and rearming.",
             not_working="There’s no way to replace a lost fighter while continuing the same series.",
             next="Decide whether to try one replacement per carrier across three duels."))
    replacements += decide.question(
        "aquila-unreal-r11-replacement",
        "Should I test one replacement fighter per carrier across three duels in the Windows simulator?",
        [("build", "Test both carriers (my recommendation)"), ("defer", "Leave replacements for later")],
        short="Fighter replacements", follows="aquila-unreal-r9-result",
        why="I recommend this trial because we can test how much a loss matters before setting replacement costs.",
        excerpt_html=("Proposed checks", """<table><thead><tr><th>After a win</th><th>Next duel</th></tr></thead><tbody>
        <tr><td>Both return</td><td>Keep the parts. Both survivors launch.</td></tr>
        <tr><td>One returns</td><td>Replace the loss or fly with one.</td></tr>
        <tr><td>Neither returns</td><td>Build one fighter or send the carrier alone.</td></tr>
        <tr><td>Parts already spent</td><td>Reloading cannot grant another replacement.</td></tr>
        </tbody></table><p>Replay duel keeps its fresh start. The trial would leave match saves untouched.</p>"""))
    replacements += decide.whats_next(
        "aquila-unreal-r11-next", "Awaiting your choice. No game changes started.",
        short="Simulator proposal", follows="aquila-unreal-r10-next")
    entry = page.entry(11, "One replacement across three duels", replacements, when="2026-12-13 UTC") + entry
    shop = decide.recap(
        "The hangar takes care of fighters that come home. The machine shop builds replacements for those that don’t. "
        "You could walk in, watch a fighter take shape and follow it to its empty berth.",
        [
            ("Parts", "Each carrier would draw from its own supply."),
            ("Priority", "You could choose what gets built first or leave the parts in storage."),
            ("Machine shop", "The crew would handle the work automatically, even while you’re on the bridge."),
            ("Delivery", "A cart would take the finished fighter through a wide door into the hangar."),
            ("Later", "A freight lift could carry other replacements, including turrets, to the upper decks."),
        ],
        dict(did="Checked both hangar layouts against your machine shop idea.",
             why="Sharing parts and shop time would give you a reason to choose what gets built first.",
             working="Both carriers already have interior hangars. The simulator remembers which fighter berths are empty.",
             not_working="Neither ship has a machine shop yet. Room fit and delivery routes still need testing.",
             next="Start with one complete job, from spending parts to a new fighter launching."))
    shop += decide.question(
        "aquila-unreal-r12-shop",
        "Should I prototype a walkable machine shop that delivers replacement fighters on both carriers in the Windows simulator?",
        [("prototype", "Build the fighter prototype (my recommendation)"), ("discuss", "Keep designing it first")],
        short="Machine shop", follows="aquila-unreal-r11-replacement",
        why="I’d start with fighters because we can follow one job all the way to the next launch.",
        excerpt_html=("Proposed first test", """<table><thead><tr><th>Moment</th><th>What you’d see</th></tr></thead><tbody>
        <tr><td>After a win</td><td>One fighter returns. Its original berth stays occupied while the other stands empty.</td></tr>
        <tr><td>Order a replacement</td><td>The shop takes the parts once. You can watch from inside or leave.</td></tr>
        <tr><td>Reopen mid-job</td><td>Work resumes where it stopped. No second charge or extra fighter.</td></tr>
        <tr><td>Delivery</td><td>The new fighter counts as ready only once it reaches the empty berth.</td></tr>
        </tbody></table><p>For the three-duel test, each carrier would start with enough parts for one fighter.
        That supply would be a test setting. Other jobs and match saves stay separate.</p>"""))
    shop += decide.whats_next(
        "aquila-unreal-r12-next", "The room and delivery route await your choice. No game changes started.",
        short="First prototype", follows="aquila-unreal-r11-next")
    entry = page.entry(12, "A machine shop beside the hangar", shop, when="2026-12-13 UTC") + entry
    entry = machine_shop(out) + entry
    route = decide.recap(
        "I’d connect both shops to the ships. Walk in from the crew corridor, order a fighter and follow it to its berth.",
        [
            ("Delta Tree", "Start at the first branch junction."),
            ("Glacier Tongue", "Start at the lift lobby."),
            ("Shop", "Reach the gallery on foot and order a replacement."),
            ("Hangar", "Walk beside the cart and see the fighter arrive in its berth."),
            ("Return", "Walk back without changing scenes or blocking the shuttle."),
        ],
        dict(did="Checked where the existing crew walks end on both ships.",
             why="One continuous walk would show how the shop fits into each ship.",
             working="Both ships already have a crew route from the shuttle through the airlock.",
             not_working="The working shop still sits outside those routes.",
             next="Check clearance first, then try both walks in the Windows simulator."))
    route += decide.question(
        "aquila-unreal-r14-walk",
        "Should I connect both machine shops to the crew corridors and test the full walk on Windows?",
        [("connect", "Connect both shops (my recommendation)"), ("defer", "Keep the shops separate for now")],
        short="Walk to the shop", follows="aquila-unreal-r13-result",
        why="I’d check the route before adding more jobs. The cart and shuttle need room to pass.",
        excerpt_html=("First check", """<p>The shop roof stands about 26 metres high.
        Earlier hangar measurements show only 23 metres in parts of Delta Tree and 22 in Glacier Tongue.
        I’d check the fit inside each hull before choosing a doorway.</p>
        <p>Use separate simulator saves. Keep the existing parts cost, delivery time and quick shop access.</p>"""))
    route += decide.whats_next(
        "aquila-unreal-r14-next", "Waiting for your choice. No game changes or launches this round.",
        short="Proposed walk", follows="aquila-unreal-r13-next")
    entry = page.entry(14, "Walk from the crew corridor to the machine shop", route, when="2026-12-13 UTC") + entry
    entry = crew_route(out) + entry
    choice = decide.recap(
        "I’d give the machine shop a second job. You win a duel but lose a fighter and a turret. "
        "You have parts for one replacement. Whatever you leave empty stays empty next duel.",
        [
            ("Starting point", "Both crews can already walk to the shop and follow a delivery."),
            ("Supply", "Keep one set of parts per carrier for the trial."),
            ("Choice", "Replace the fighter, fill the empty turret slot or keep the parts."),
            ("Consequence", "The slot you leave empty stays empty in the next duel."),
            ("Check", "Reload during the order and make sure the shop charges once."),
        ],
        dict(did="Checked what the shop remembers between duels.",
             why="The next duel would show what you gave up.",
             working="The simulator saves fighter losses and unfinished orders.",
             not_working="The shop save has no record of empty turret slots yet.",
             next="Try all three choices from copies of the same win on each carrier."))
    choice += decide.question(
        "aquila-unreal-r16-parts",
        "Should I test a shared supply of parts for fighter and turret replacements on both Windows simulator carriers?",
        [("test", "Test both jobs (my recommendation)"), ("wait", "Keep the shop as it is")],
        short="Shop priorities", follows="aquila-unreal-r15-result",
        why="I’d test the choice before building a freight lift. One saved win lets us compare what each choice costs.",
        excerpt_html=("Proposed test", """<p>First, save both losses together. Reopen three separate copies for each ship.</p>
        <table><thead><tr><th>Shop order</th><th>Fighter berth next duel</th><th>Turret slot next duel</th><th>Parts left</th></tr></thead>
        <tbody><tr><td>Fighter</td><td>Full</td><td>Empty</td><td>None</td></tr>
        <tr><td>Turret</td><td>Empty</td><td>Full</td><td>None</td></tr>
        <tr><td>Save parts</td><td>Empty</td><td>Empty</td><td>One set</td></tr></tbody></table>
        <p>The shop would charge once on order. Only delivery would fill the slot. Both jobs would cost the same for this test.
        The other carrier keeps its own supply. Match saves stay separate.</p>"""))
    choice += decide.whats_next(
        "aquila-unreal-r16-next", "Waiting for your choice. No game changes or launches this round.",
        short="Proposed trial", follows="aquila-unreal-r15-next")
    entry = page.entry(16, "One set of parts, two losses", choice, when="2026-12-13 UTC") + entry
    entry = shared_parts(out) + entry
    saved = decide.recap(
        "The carrier changes reached the main branch. The handoff keeps the visual review paused.",
        [
            ("Shop", "Both carriers passed all three choices using separate copies of each win."),
            ("Checks", "All 32 editor checks passed. All 44 Python tests passed again."),
            ("Progress", "Both real journals still match. No game launch during the wrap."),
            ("Local work", "All 159 earlier changes stayed local."),
            ("Art", "Saved your notes on both fighters, hangars, shops and the possible AI core room review."),
        ],
        dict(did="Saved the working simulator, test results and restart instructions.",
             why="A fresh session can pick up here without repeating the trials.",
             working="The remote branch matched the reviewed source.",
             not_working="The ship guide still points to a missing download.",
             next="Wait for Jake before starting the visual discussion."))
    restart = (HERE.parents[1] / "Docs/Handoffs/PROMPT_2026-12-12_shared-parts.txt").read_text(encoding="utf-8")
    proof = """<table><thead><tr><th>Check</th><th>Result</th></tr></thead><tbody>
    <tr><td>Source</td><td><code>fee77f65e0</code> verified on <code>origin/main</code>.
    Git checked 1,719 files. Only our changes from six shared files went into the commit.</td></tr>
    <tr><td>Shop trials</td><td>Each ship started with one empty turret slot and lost a fighter during play.
    Orders resumed after a restart and charged once.</td></tr>
    <tr><td>Limits</td><td>Two passing editor checks logged warnings about a network timeout and rejected saves.
    Manual input and Android remain untested.</td></tr>
    <tr><td>Storage</td><td>Builds, assets and recordings stayed local. Nothing deleted.</td></tr>
    </tbody></table><h3>Restart prompt</h3>"""
    saved += decide.info_thread(
        "aquila-unreal-r18-result", "The source commit covers 102 files.",
        body_html=proof + "<pre>" + html.escape(restart) + "</pre>",
        short="Session wrap", follows="aquila-unreal-r17-result")
    saved += decide.whats_next(
        "aquila-unreal-r18-next", "Paused. The visual discussion can start with the fighters when you choose.",
        short="Visual review", follows="aquila-unreal-r17-next")
    entry = page.entry(18, "Carrier shops saved", saved, when="2026-12-13 UTC") + entry
    doc = page.document("Aquila Unreal version", "<main>" + entry + "</main>", "aquila-unreal", folder=HERE)
    decide.require_ok(doc, root=out)
    decide.save_questions(doc, folder=HERE)
    questions = HERE / "questions.json"
    if sys.platform == "win32":
        questions.write_bytes(questions.read_bytes().replace(b"\r\n", b"\n"))
    (out / "index.html").write_text(doc, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
