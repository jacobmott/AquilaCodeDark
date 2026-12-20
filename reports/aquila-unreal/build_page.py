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


def visual_review(out):
    root = HERE.parents[1]
    load = lambda path: json.loads((root / path).read_bytes())
    review = load("Docs/Testing/native-fighter-visual-review.json")
    records = review["evidence"]
    art = load(review["artManifest"])["ships"]
    trial = {c["side"]: c for c in load(records["pairedBursts"])["carriers"]}
    walk = load(records["crewWalk"])["capture"]
    core = load(records["coreRooms"])["takes"]
    sides = ("Delta", "Glacier")

    def local(name, source=None):
        # Older rounds already copied the berth, delivery and walk media.
        if source and (root / source).is_file():
            return page.copy_media(root / source, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def show(src, number, caption, poster=None):
        if not src:
            return f"<p>{html.escape(caption)} Local view unavailable.</p>"
        figure = page.figure(src, f"19.{number}", caption)
        return figure.replace("<video ", f'<video poster="{poster}" ') if poster else figure

    def pair(number, source, delta, glacier):
        return page.grid(*(show(source(ship), number+i, caption)
                           for i, (ship, caption) in enumerate(zip(sides, (delta, glacier)))))

    def reference(ship, key):
        spec = art[review["craft"][ship]["key"]]
        return local(f"r19-{ship}-{key}.png", spec[key]["path"])

    def flight(ship, key):
        return local(f"r19-{ship}-{key}.png", Path(trial[ship]["reopen"]) / "frames" / (key + ".png"))

    def route(ship, key):
        return local(f"r19-{ship}-{key}.png", walk[ship]["stills"][key]["file"])

    def plot():
        # The browser compares the two existing hulls without textures at the same scale.
        js = local("r19-plans.js", HERE / "fighter-plans.js")
        charts = []
        for ship, spec in review["craft"].items():
            entry = art[spec["key"]]
            model = local(f"r19-{ship}.glb", entry["studio"]["fitted"]["path"])
            if not model or not js:
                return "<p>Local plans unavailable. Measurements below.</p>"
            charts.append(f'''<div><strong>{entry["name"]}</strong>
                <canvas width="960" height="880" data-model="{model}" data-flash="{json.dumps(spec["centers"])}"
                aria-label="{entry["name"]} outline, nose right" style="width:100%;display:block;border-radius:9px;margin:.5em 0"></canvas>
                {spec["length"]} m long · {spec["span"]:.1f} m wide</div>''')
        return f'''<div id="r19-plans" style="display:grid;gap:.65rem">
          <div style="display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:.8rem">{"".join(charts)}</div>
          <div style="display:flex;align-items:center;flex-wrap:wrap;gap:.6rem">
          <label style="display:flex;align-items:center;gap:.6rem;flex:1">Top
          <input type="range" min="0" max="90" value="0" step="1" disabled aria-label="Tilt both fighters"
          style="flex:1;min-width:80px;accent-color:#58a8d9"> Side</label>
          <span role="status">Loading</span>
          <label><input type="checkbox" checked disabled style="accent-color:#ffad49"> Show flash centers</label></div>
          <small>Same scale. Each square spans 5 m. Orange dots show both alternating positions together, regardless of viewing angle.</small>
          </div><script src="{js}" defer></script>'''

    result = decide.recap(
        "I’d keep both outlines. Delta spreads wide and Glacier comes to a point. "
        "Both flash in empty space. Give each flash a visible home on the hull. "
        "Carry the same shapes into the rooms so you know which ship you’re on before reading a sign.",
        [
            ("Delta Tree", "Keep the broad wings and bring back the amber edges around the dark panels."),
            ("Glacier Tongue", "Keep the long nose and open gaps beside the cockpit."),
            ("Flashes", "All four flash centers sit outside the models."),
            ("Hangars", "Give the empty stretches between the shuttle and ramp a purpose."),
            ("Shops", "Show what holds each wing while the crew watches it join the body."),
        ],
        dict(did="Compared the existing drawings, fitted models, flight views and crew walks.",
             why="You wanted the fighters and rooms to feel less plain.",
             working="The fighter outlines already tell the ships apart.",
             not_working="The flashes float away from both fighters. The rooms rely on signs and colored lights.",
             next="Choose the look first. These choices cover design discussion only."))

    plans = plot()
    fighters = plans
    fighters += """<p>Nearest surface to each flash center, measured in 3D on the fitted models.
    Delta averages about <strong>5.1 m</strong> away. Glacier averages about <strong>4.5 m</strong>.</p>"""
    fighters += pair(2, lambda s: flight(s, "complete"),
                     "Delta · The orange oval floats above the near wing’s edge, to the right of the cockpit.",
                     "Glacier · Look between the nose and the curved side blade. The orange oval hangs in the gap.")
    fighters += """<p>Windows, Unreal 5.9. First burst after each survivor launches again.
    I’d line each flash up with a visible recess and leave the accepted flight paths alone.</p>
    <h3>What the crew sees</h3>"""
    fighters += pair(4, lambda s: local(f"r13-{s}-delivered.png"),
                     "Delta · The gold curve survives inside the wing. Bright reflections break up the dark inset.",
                     "Glacier · From here the side blade blends into the body. The long nose still stands out.")
    fighters += """<p>The drawings show a seat. In the shop, both canopies read as dark glass.
    A visible seat, access steps and a hatch seam would give these large craft a human scale.</p>
    <details><summary style="cursor:pointer">Compare the original designs, berths and departures</summary>"""
    fighters += pair(6, lambda s: reference(s, "parent_painting"),
                     "Delta Tree · Branches spread from a central spine.", "Glacier Tongue · Pale overlapping waves above blue recesses.")
    fighters += pair(8, lambda s: reference(s, "concept"),
                     "Delta concept · Keep the fork around the cockpit. Recess the fittings along its inner borders.",
                     "Glacier concept · Keep the openings clear. Set the fittings into the inner edges of the blades.")
    fighters += pair(10, lambda s: reference(s, "sheet"),
                     "Delta drawings · Amber bars mark the paired engines.", "Glacier drawings · Narrow blue strips separate the twin engines.")
    fighters += pair(12, lambda s: local(f"r17-{s}-Fighter-next.png"),
                     "Delta in the berth · The broad fork holds. The warm accents fade.",
                     "Glacier in the berth · The openings and blue engine strips remain visible.")
    fighters += pair(14, lambda s: flight(s, "launch"),
                     "Delta departing · Both outer corners stand clear of the gate.",
                     "Glacier departing · Seen low, the openings narrow to slits.")
    fighters += """</details>"""
    result += decide.question(
        "aquila-unreal-r19-fighters", "How much of the fighters’ hardware do you want to see?",
        [("inset", "Recess the fittings on both (my recommendation)"),
         ("exposed", "Show more exposed hardware on both"),
         ("split", "Choose a different finish for each"),
         ("shape", "Revisit the silhouettes first")],
        short="Fighter design", anchors_html=fighters,
        why="I’d keep the shapes. Recessed fittings would give the flashes a clear source without changing either outline.")

    rooms = pair(16, lambda s: route(s, "shuttle"),
                  "Delta · The lit aisle points the way. Long bare walls and smooth parked craft give few clues to size.",
                  "Glacier · Same workshop sign and lamps. Only the cool trim gives this aisle away.")
    rooms += pair(18, lambda s: local(f"r15-{s}-poster.png"),
                  "Delta ramp · Branch the ceiling supports out from the doorway. Repeat the fork above each berth.",
                  "Glacier ramp · Layer curved panels along the wall. Continue their blue recesses through the shop door.")
    rooms += pair(20, lambda s: route(s, "work"),
                  "Delta · 24% complete. The wing already looks attached. Show the clamps opening as the cart leaves.",
                  "Glacier · 24% complete. Let the blade slide out of a clearly visible cradle.")
    rooms += """<p>I’d keep the lit aisle, ramp and cart route clear.
    Add tool cabinets beside the stands and put a crew door inside each tall wall bay.
    Keep the supports tight to Glacier’s walls. Its shop has only 0.89 m of roof clearance after allowances.</p>
    <details><summary style="cursor:pointer">Watch the two walks and compare the AI core rooms</summary>"""
    rooms += page.grid(*(show(local(f"r15-{s}.mp4"), number, caption, local(f"r15-{s}-poster.png"))
                         for number, s, caption in (
                             (22, "Delta", "Delta walk · Ramp 0:48 · Assembly 1:14 · Delivery 1:34"),
                             (23, "Glacier", "Glacier walk · Ramp 0:37 · Assembly 1:03 · Delivery 1:23"))))
    rooms += pair(24, lambda s: local(f"r19-{s}-core.jpg", core[s.lower()+"-core"]["poster"]),
                  "Delta · Branch the warm floor strips out from the central figure toward the two stations.",
                  "Glacier · Nest the blue figure inside overlapping arcs. Leave the path to both stations open.")
    rooms += """<p>Earlier Windows core rooms. Both use the same central figure and two side tables.
    I’d settle the crew route’s look before changing these quieter rooms.</p></details>"""
    result += decide.question(
        "aquila-unreal-r19-rooms", "Which rooms should share each carrier’s design?",
        [("route", "Hangar and shop first (my recommendation)"),
         ("core", "Include the AI core room too"),
         ("later", "Stay with the fighters for now")],
        short="Crew route", anchors_html=rooms,
        why="The crew sees both rooms on one walk. A repeated shape could lead you from the shuttle to the cart.")

    evidence = show(local("r19-flight.mp4", load(records["flight"])["clip"]), 1,
                    "Earlier Windows flight · Delta comes close at 6 seconds. Watch the orange flash at 8.44 seconds.",
                    local("r19-flash.png", records["flightPoster"]))
    evidence += """<p>Both editable hulls and their game exports agree within 0.0001 m.
    The distances measure the center of the light. Camera angle and glow size change the visible gap.</p>
    <table><thead><tr><th>Fighter</th><th>Left center to hull</th><th>Right center to hull</th></tr></thead><tbody>"""
    for ship, spec in review["craft"].items():
        left, right = spec["nearestSurface"]
        evidence += f"<tr><td>{ship}</td><td>{left:.2f} m</td><td>{right:.2f} m</td></tr>"
    evidence += """</tbody></table><p>The close flight follows Delta only.
    Glacier has departure and burst views plus a moving shop delivery. No matching close flight sequence found.</p>"""
    evidence += page.grid(*(show(local(f"r13-{s}.mp4"), number, caption, local(f"r13-{s}-poster.png"))
                            for number, s, caption in (
                                (26, "Delta", "Delta delivery · The curved wing inset catches the light."),
                                (27, "Glacier", "Glacier delivery · Watch the gap beside the canopy as the cart moves."))))
    evidence += """<p>The shop deliveries and walks come from earlier Unreal 5.9 editor play.
    No new game run, art changes or generation.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r19-result", "Both fighters flash in empty space. Their outlines already tell them apart.",
        body_html=evidence, short="What the models show")
    result += decide.whats_next(
        "aquila-unreal-r19-next", "Your choices guide the design notes only. Art changes and new game runs need separate approval.",
        short="Design direction", follows="aquila-unreal-r18-next")
    return page.entry(19, "Two fighters, two flight decks", result, when="2026-12-13 UTC"), plans


def pilot_direction(out, plans):
    def existing(name, number, caption):
        # Use the same local copies as the preceding rounds.
        if not (out / "media" / name).is_file():
            return f"<p>{html.escape(caption)} Earlier view unavailable.</p>"
        return page.figure("media/" + name, f"20.{number}", caption)

    result = decide.recap(
        "You should see a person flying each fighter. I’d make the helmet and shoulders visible through the glass, "
        "even as the fighter turns. Both designs keep recessed fittings. Hangars and shops come first.",
        [
            ("Pilot", "Both fighters need a visible pilot."),
            ("Canopy", "The current models use an opaque surface over the cockpit."),
            ("Fittings", "Recess the fittings on both fighters and line up the flashes."),
            ("Rooms", "Design each hangar and machine shop together. Leave the AI core for later."),
            ("Check", "Look from the gallery before launch and beside each fighter during a turn."),
        ],
        dict(did="Saved your two choices and added the visible pilot requirement.",
             why="A person in the cockpit shows how large the fighter is.",
             working="Both ships already have distinct fighter outlines.",
             not_working="Neither current cockpit shows a pilot.",
             next="Check pilot visibility on both ships when the art pass starts."))

    body = """<p>You chose recessed fittings on both fighters and the hangar and shop first on each carrier.
    You added visible pilots in chat.</p>
    <h3>What needs to change</h3>
    <p>Both exported hulls use one opaque material. A pilot placed behind that surface would be hidden.
    I’d give the cockpit its own glass and light the pilot separately from the seat.</p>
    <h3>Current Windows views</h3>"""
    body += page.grid(
        existing("r13-Delta-delivered.png", 1, "Delta Tree · The canopy reflects the shop lights."),
        existing("r13-Glacier-delivered.png", 2, "Glacier Tongue · The cockpit looks dark against the pale hull."))
    body += page.grid(
        existing("r19-Delta-launch.png", 3, "Delta departing · Check the view through the front glass."),
        existing("r19-Glacier-launch.png", 4, "Glacier departing · Check the pilot’s profile from the side."))
    body += """<h3>Proposed visibility check</h3>
    <p>Leave the cockpit empty during assembly. Show a seated pilot once the fighter is crewed.
    From the gallery, the helmet and shoulders should stand out against the seat.
    During a close turn, reflections should leave the pilot visible through the front and side glass.</p>
    <details><summary style="cursor:pointer">Compare the existing outlines and flash centers from round 19</summary>"""
    body += plans + "</details>"
    result += decide.info_thread(
        "aquila-unreal-r20-result", "Both fighter designs now call for a visible pilot. The game models haven’t changed.",
        short="Cockpits and crew visibility", body_html=body, follows="aquila-unreal-r19-result")
    result += decide.whats_next(
        "aquila-unreal-r20-next", "Design choices recorded. The art pass and a fresh game run await separate approval.",
        short="Pilot visibility", follows="aquila-unreal-r19-next")
    return page.entry(20, "A visible pilot in each fighter", result, when="2026-12-13 UTC")


def pilot_study(out):
    root = HERE.parents[1]
    study = json.loads((root / "Docs/Testing/native-fighter-pilot-study.json").read_bytes())
    sizes, gallery = study["designAssumptions"], study["gallery"]
    data = lambda spec: html.escape(json.dumps(spec, separators=(",", ":")), quote=True)
    result = decide.recap(
        "From the gallery, a pilot’s helmet would be about 9 pixels wide. "
        "I’d keep the pilot at crew scale and give both cockpits clear side glass. "
        "A closer look would help you see who’s flying.",
        [
            ("Scale", "A 30 cm helmet would span about 9 pixels across a 1,600-pixel view."),
            ("Delta Tree", "The proposed seat sits between two high sides."),
            ("Glacier Tongue", "The proposed seat sits inside a closed shell."),
            ("Glass", "Both hulls block the view from the gallery to the helmet and shoulders."),
            ("Test", "Try both seats on separate local copies before changing the game."),
        ],
        dict(did="Checked the view from the gallery to a proposed seat in each fighter.",
             why="You want to see the pilot through the canopy.",
             working="The models show where the side glass needs to reach.",
             not_working="Both hulls hide the pilot from the side.",
             next="Choose whether to test clear glass and seated pilots in Blender."))

    script = page.copy_media(HERE / "pilot-sections.js", out, name="r21-sections.js")
    cards = []
    for spec in study["stations"].values():
        label = spec["label"]
        side = label.split()[0]
        model = f"media/r19-{side}.glb"
        if not (out / model).is_file():
            cards.append(f"<p>{label} · Local model unavailable.</p>")
            continue
        note = ("Fit glass between the raised sides and down both flanks." if side == "Delta"
                else "Open the solid shell around the seat and fit curved glass.")
        cards.append(f'''<div data-station="{data(spec)}" style="min-width:0">
          <strong>{label}</strong>
          <canvas width="960" height="544" data-model="{model}" role="img"
          aria-label="{label} cockpit section. The hull blocks both sight lines."
          style="width:100%;display:block;border-radius:10px 10px 0 0;margin-top:.35rem"></canvas>
          <div style="display:flex;align-items:center;justify-content:space-between;gap:.5rem;background:#13283a;
          color:#e1eef6;padding:0 .9rem;min-height:62px;border-radius:0 0 10px 10px;margin-bottom:.45rem">
          <span>Helmet width<br><b data-width>{spec["helmetPixels"][0]:.1f} px</b></span>
          <span data-disk aria-hidden="true" style="background:#ffc565;border-radius:50%;flex:none"></span></div>
          {note}</div>''')
    chart = f'''<div id="r21-pilots" data-sizes="{data(sizes)}" data-gallery="{data(gallery)}">
        <p>Looking across each cockpit. Gold marks the proposed helmet and shoulders.
        Blue lines run from the gallery. Red dots mark where the hull blocks them.</p>
        <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(min(235px,100%),1fr));gap:1rem">
        {"".join(cards)}</div>
        <div style="display:flex;align-items:center;gap:.7rem;flex-wrap:wrap;margin:.9rem 0 .4rem">
        <label style="display:flex;align-items:center;gap:.6rem;flex:1">Close
        <input type="range" aria-label="Horizontal field of view in degrees" min="{sizes["detailDegrees"]}"
        max="{gallery["horizontalDegrees"]}" value="{gallery["horizontalDegrees"]}" step="1" disabled
        style="flex:1;min-width:80px;accent-color:#3495bf"> Gallery</label>
        <strong role="status">{gallery["horizontalDegrees"]}°</strong></div>
        <small>Move the slider to compare helmet widths at 1,600 pixels across.
        The sections stay fixed. Each square spans 50 cm.</small>
        </div><script src="{script}" defer></script>'''
    result += decide.question(
        "aquila-unreal-r21-cockpits",
        "Should I test seated pilots and clear canopies on separate local Blender copies of both fighters?",
        [("both", "Test both cockpits locally (my recommendation)"),
         ("design", "Keep discussing the design"),
         ("pause", "Pause the review")],
        short="Pilot test", anchors_html=chart,
        why="I’d test both. Their different shapes could hide the pilot in different ways.")
    evidence = """<p>I used the gallery centerline, standing beside each proposed seat with eyes 1.64 m above the floor.
    The walker stands 1.80 m tall. I assumed a 30 cm helmet and 54 cm across the shoulders.</p>
    <p>Each fighter blocked all 82 points sampled across the helmet and shoulders.
    The closer 20° view would show about 44 pixels across the helmet through clear glass.
    That angle is a proposal. The gallery uses 82°.</p>
    <h3>Earlier gallery views</h3>"""
    views = []
    for i, (name, caption) in enumerate((
            ("r15-Delta-cart.png", "Delta Tree · Moving cart. The viewer stands below the canopy."),
            ("r15-Glacier-berth.png", "Glacier Tongue · Parked. The side catches the overhead light.")), 1):
        if (out / "media" / name).is_file():
            views.append(page.figure("media/" + name, f"21.{i}", caption))
        else:
            views.append(f"<p>{caption} Earlier view unavailable.</p>")
    evidence += page.grid(*views)
    evidence += """<p>These earlier views show the current fighters from different positions.
    The measurements estimate size. Seat fit, reflections and visibility in motion remain untested.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r21-result", "Both fighters block the gallery’s view of the proposed pilot.",
        body_html=evidence, short="Gallery measurements", follows="aquila-unreal-r20-result")
    result += decide.whats_next(
        "aquila-unreal-r21-next",
        "With approval, check front, side and gallery views in Blender. No game launch, game edits or outside services.",
        short="Local cockpit test", follows="aquila-unreal-r20-next")
    return page.entry(21, "Can the crew see the pilot?", result, when="2026-12-13 UTC")


def pilot_results(out):
    root = HERE.parents[1]
    study = json.loads((root / "Docs/Testing/native-fighter-cockpit-prototypes.json").read_bytes())
    ships = {"delta-tree": "Delta Tree", "glacier-tongue": "Glacier Tongue"}
    result = decide.recap(
        "Both fighters have seated pilots in the Blender copies. "
        "You can see their helmets, shoulders and hands through the glass. "
        "From the gallery, a closer look helps. The game hasn’t changed.",
        [
            ("Delta Tree", "Orange suit and amber visor against a dark seat."),
            ("Glacier Tongue", "Blue suit and white helmet under cool glass."),
            ("Gallery", "A helmet spans about 9 pixels in the wide view and 44 in the closer view."),
            ("Shape", "Both wing outlines held through the cockpit changes."),
            ("Scope", "Two local Blender copies only. No game changes."),
        ],
        dict(did="Fitted pilots, seats, controls and clear canopies to both local copies.",
             why="You wanted to see a person flying each fighter.",
             working="The helmet and shoulders show from the front and side.",
             not_working="At normal gallery width, it’s hard to make out the pilot.",
             next="Review the look before any game work."))

    def render(record, view, number, caption, look=False):
        key = record["key"]
        filename = f"r22-{key}-{view}.png"
        source = root / record["folder"] / (view + ".png")
        if source.is_file():
            path = page.copy_media(source, out, name=filename)
        elif (out / "media" / filename).is_file():
            path = "media/" + filename
        else:
            return f"<p>{html.escape(caption)} Local view unavailable.</p>"
        return page.figure(path, f"22.{number}", caption, look=look)

    copies = study["copies"]
    portraits = page.grid(
        render(copies[0], "portrait", 1, "Delta Tree · Amber visor and fork badge.", True),
        render(copies[1], "portrait", 2, "Glacier Tongue · Blue visor and blade badge.", True))
    views = [
        ("detail", "Closer gallery view", "20° · Same spot on the gallery. Look at the helmet against the seat."),
        ("gallery", "Normal gallery view", "82° · The helmet sits at the center of the frame."),
        ("window", "Cockpit", "The pilot’s hands rest on the controls."),
        ("front", "Front", "The visor and both shoulders show through the front glass."),
        ("side", "Side", "The near shoulder clears the console."),
        ("whole", "Whole fighter", "New canopy · Check the wing edges and the seam below the glass."),
        ("plan", "Overhead", "New canopy · Check the openings and the outline from above."),
        ("empty-detail", "", "20° · Empty seat. Same lights and camera."),
        ("empty-gallery", "", "82° · Empty seat. Same lights and camera."),
        ("prior-whole", "", "Original hull · Same angle and scale."),
        ("prior-plan", "", "Original hull · Same overhead view."),
    ]
    frames = []
    for record in copies:
        key = record["key"]
        for view, _, note in views:
            caption = ships[key] + " · " + note
            shot = render(record, view, 3 + len(frames), caption)
            frames.append(f'<div data-shot="{key}-{view}" data-description="{html.escape(caption)}">{shot}</div>')
    ship_options = "\n".join(f'<option value="{k}">{v}</option>' for k, v in ships.items())
    angles = "\n".join(f'<option value="{v}">{label}</option>' for v, label, _ in views if label)
    js = page.copy_media(HERE / "pilot-views.js", out, name="r22-views.js")
    viewer = f'''<div id="r22-views">
        <div data-controls hidden>
        <div style="display:flex;gap:.5rem;align-items:center;flex-wrap:wrap;margin:.7rem 0">
        <select aria-label="Fighter" style="padding:.48rem;border-radius:.5rem;font:inherit">{ship_options}</select>
        <select aria-label="Camera" style="padding:.48rem;border-radius:.5rem;font:inherit">{angles}</select>
        <button type="button" style="font:inherit;cursor:pointer;background:#165e85;color:white;
        padding:.54rem .78rem;border-radius:.5rem;border:none">Show empty seat</button>
        </div></div>
        <span role="status" style="position:absolute;clip-path:inset(50%);width:1px;height:1px;overflow:hidden"></span>
        {"".join(frames)}</div><script src="{js}" defer></script>'''
    result += decide.question(
        "aquila-unreal-r22-pilots", "Do you want to keep this look for both pilots?",
        [("keep", "Keep both designs (my recommendation)"),
         ("delta", "Revisit Delta Tree"),
         ("glacier", "Revisit Glacier Tongue"),
         ("both", "Revisit both designs")],
        short="Pilot designs", anchors_html=portraits + viewer,
        why="I’d keep both. The white helmets stand out, and each suit matches its ship.")

    evidence = """<p>I reopened both Blender copies. Six angles per fighter showed glass first, then helmet and near shoulder.
    The front also showed the other shoulder. Both empty seats used the same gallery cameras as the occupied seats.</p>
    <p>The gallery test uses the crew’s standing eye height and studio lighting.
    At 1,600 pixels wide, the 30 cm helmet spans about 9 pixels at 82° and 44 at 20°.
    The closer angle is a proposal. Flight, movement and game lighting remain untested.</p>
    <details><summary style="cursor:pointer">Compare the fighter concepts and drawings</summary>
    <p>Delta’s fork and inset panels held. Glacier kept its open gaps beside the cockpit.
    The raised rim meets uneven paint on the old hull, most visibly on Delta.</p>"""
    for i, kind in enumerate(("concept", "sheet")):
        figures = []
        for j, ship in enumerate(("Delta", "Glacier")):
            path = f"media/r19-{ship}-{kind}.png"
            caption = ship + (" · Original concept" if not i else " · Earlier drawings")
            figures.append(page.figure(path, f"22.{25+i*2+j}", caption) if (out / path).is_file()
                           else f"<p>{caption} Local view unavailable.</p>")
        evidence += page.grid(*figures)
    result += decide.info_thread(
        "aquila-unreal-r22-result", "Both pilots show through the glass in the local Blender tests.",
        short="Pilot visibility", body_html=evidence + "</details>", follows="aquila-unreal-r21-result")
    result += decide.whats_next(
        "aquila-unreal-r22-next", "Your choice sets the design direction. Game changes and a launch still need separate approval.",
        short="Design review", follows="aquila-unreal-r21-next")
    return page.entry(22, "Pilots aboard both fighters", result, when="2026-12-13 UTC"), viewer


def pilot_choice(out, viewer):
    result = decide.recap(
        "You chose to keep both pilot designs. Delta keeps the orange suit and amber visor. "
        "Glacier keeps the blue suit and white helmet. Both remain local Blender studies.",
        [
            ("Decision", "Keep both pilots as shown in round 22."),
            ("Delta Tree", "Orange suit, amber visor and fork badge."),
            ("Glacier Tongue", "Blue suit, white helmet and blade badge."),
            ("Gallery", "The closer view remains a proposal."),
            ("Game", "Both fighters still use their original models."),
        ],
        dict(did="Saved your choice for both pilots.",
             why="These are the designs you want to keep.",
             working="The helmets and shoulders show through the glass in the Blender tests.",
             not_working="Pilots remain small at gallery distance. Paint below Delta’s canopy rim looks uneven.",
             next="The design review is paused. No decision due now."))
    approved = []
    for i, (key, label) in enumerate((("delta-tree", "Delta Tree"), ("glacier-tongue", "Glacier Tongue")), 1):
        src = f"media/r22-{key}-portrait.png"
        approved.append(page.figure(src, f"23.{i}", label) if (out / src).is_file()
                        else f"<p>{label} · Local portrait unavailable.</p>")
    body = page.grid(*approved)
    body += "<details><summary>Compare the earlier Blender views</summary>" + viewer + "</details>"
    result += decide.info_thread(
        "aquila-unreal-r23-result", "You chose to keep both pilot designs.",
        short="Approved pilot designs", body_html=body, follows="aquila-unreal-r22-result")
    result += decide.whats_next(
        "aquila-unreal-r23-next", "Paused here. The closer gallery view and any game work still need your go-ahead.",
        short="Review complete", follows="aquila-unreal-r22-next")
    return page.entry(23, "Both pilot designs approved", result, when="2026-12-13 UTC")


def gallery_players(out, turn):
    root = HERE.parents[1]

    def media(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def player(key, data, number, caption, marks, *, label_turn=turn):
        clip = media(data["file"], f"r{turn}-{key}.mp4")
        if not clip:
            return f"<p>{caption} · Local video unavailable.</p>"
        poster = media(data["poster"]["file"], f"r{turn}-{key}.png")
        view = page.figure(clip, f"{label_turn}.{number}", caption).replace(" muted loop playsinline", " muted playsinline")
        if poster:
            view = view.replace("<video ", f'<video poster="{poster}" ')
        # The crew tour in round 29 loads the shared player once for the entire report.
        buttons = "".join(f'<button type="button" data-tour-mark="{at}">{int(at)//60}:{int(at)%60:02d} · {title}</button>' for at, title in marks)
        return view.replace("</figure>", f'<div class="play29">{buttons}</div></figure>')

    return media, player


def trip_player(out, trip, turn, earlier):
    root = HERE.parents[1]
    comparison = trip["comparison"]
    prior = json.loads((root / comparison["original"]["file"]).read_bytes())
    media, player = gallery_players(out, turn)
    clip = trip["clip"]
    stops = clip["stream"]["stops"]
    if stops != prior["clip"]["stream"]["stops"]:
        raise ValueError("Match the chapter times before offering a comparison")
    chapters = [
        ("menu", "Start", "Open PvE Extraction with a fresh crew."),
        ("filters", "Galaxy filters", "Watch the chart narrow to Xanen and the other matches."),
        ("galaxy", "Danger", "Choose danger one and visit Alneth."),
        ("planet", "Planets", "Select Iovos 2. The new survey shows five scouts first, then six scouts and a gunship."),
        ("base", "Home base", "Found a local yard and claim the first cutter."),
        ("loadout", "Loadout", "Seven supplies fill the six bays. The hold fits ten crates."),
        ("combat", "Wave one", "The fighter engages the scouts while the crew mines and gathers wrecks."),
        ("salvage", "Salvage", "The shuttle brings back crates during the break."),
        ("fast", None, "Brief salvage wait at 5× speed."),
        ("repairs", "Repairs", "Replace the fighter, recharge shields and reload. Each action uses 20 seconds."),
        ("haul", None, "Final mining wait at 10× speed."),
        ("extract", "Extract", "Watch the four-second jump. Only the cargo aboard comes home."),
        ("return", "Unload", "Eight crates and six units of Xanen silk reach port."),
        ("corvette", "Corvette", "Spend eight supplies on a corvette. Keep the original cutter."),
        ("treasure", "Treasure Room", "The same cargo arrives in the Treasure Room."),
        ("reveal", "Open crate", "One green crate opens. Seven stay sealed."),
    ]
    if turn == 71:
        chapters[1:3] = [
            ("filters", "Galaxy filters", "The camera passes the floating tools. Watch for Xanen near the center."),
            ("galaxy", "Danger", "Narrow the field to danger one. Follow Alneth into the planetary survey."),
        ]
    marks = [(round(stops[key] / 30, 3), name) for key, name, _ in chapters if name]
    seconds = float(clip["stream"]["duration"])
    body = player("extraction", clip, 1, f"Iovos 2 · {seconds:.1f} seconds · Windows · Silent", marks)
    previous = media(prior["clip"]["file"], f"r{earlier}-extraction.mp4")
    poster = media(comparison["earlierSurvey"]["file"], "r69-earlier.png" if turn == 70 else f"r{earlier}-extraction.png")
    if "<video " in body and previous and poster:
        # One script attaches to both figures, even after the report moves the lead player.
        script = page.copy_media(HERE / "compare-extraction.js", out, name="r70-compare.js") if turn == 70 else None
        install = f'<script src="{script}" defer></script>' if script else ""
        names = ("Filters", "Danger", "Planets", "Loot") if turn == 70 else ("Approach", "Galaxies", "Stars", "Loot")
        stops_html = "".join(f'<button type="button" data-pause-at="{frame/30:.5f}">{title}</button>'
                             for frame, title in zip(comparison["compareFrames"], names))
        controls = f"""<div data-trip-compare hidden>
        <div class="switch70" role="group" aria-label="Choose a playthrough">
          <button type="button" data-cut="media/r{turn}-extraction.mp4" data-poster="media/r{turn}-extraction.png" aria-pressed="true">{"Polished" if turn == 70 else "Deep space"}</button>
          <button type="button" data-cut="{previous}" data-poster="{poster}" aria-pressed="false">{"Original" if turn == 70 else "Previous"}</button>
        </div>
        <div class="switch70" role="group" aria-label="Pause for comparison"><span>Pause at</span>{stops_html}</div>
        </div>"""
        guide = " ".join(f'<span data-trip-at="{stops[key]/30:.3f}"{"" if key=="menu" else " hidden"}>{html.escape(line)}</span>'
                        for key, _, line in chapters)
        body = body.replace("<figure>", '<figure class="trip70">' + controls, 1)
        body = body.replace("</figcaption>", f'</figcaption><div class="guide70">{guide}</div>', 1)
        body += f"""<style>
        .trip70 [data-trip-compare]:not([hidden]),.trip70 .switch70{{display:flex;align-items:center;flex-wrap:wrap;gap:.4rem}}
        .trip70 [data-trip-compare]{{justify-content:space-between;margin:.2rem 0 .65rem;line-height:1.5}}
        .trip70 .switch70 span{{font-size:.85rem;margin-right:.25rem}}
        .trip70 .switch70 button{{color:inherit;background:transparent;border:1px solid #8492a894;border-radius:.5rem;
            font:inherit;font-size:.9rem;padding:.38rem .72rem;cursor:pointer}}
        .trip70 button[aria-pressed=true],.trip70 button[aria-current=time]{{color:white;background:#0b5559;border-color:#32bcb8}}
        .trip70 button:focus-visible{{outline:2px solid #13b6ad;outline-offset:2px}}
        .trip70 .guide70{{padding:.55rem .8rem;background:#14b8a610;border-left:3px solid #14b8a6;margin:.4rem 0}}
        .trip70 .guide70 [hidden]{{display:none}}
        </style>{install}
        <p><a href="media/r{turn}-extraction.mp4" download="Aquila-Iovos-{turn}.mp4">Save {"polished" if turn == 70 else "deep space"} trip</a>
        · <a href="{previous}" download="Aquila-Iovos-{earlier}.mp4">Save {"original" if turn == 70 else "previous"} trip</a></p>"""
    elif not previous or not poster:
        body += "<p>Original trip unavailable locally.</p>"
    return body


def compare_extraction(out):
    root = HERE.parents[1]
    trip = json.loads((root / "Docs/Testing/native-extraction-polish-film.json").read_bytes())
    intro = decide.recap(
        "Watch the full trip to Iovos 2 again. Pause on the planets and switch between Original and Polished. "
        "Both runs stay at the same point in the trip.",
        [("Filters", "Speed 70 and blast radius 50 found 495 galaxies. The crew chose Xanen."),
         ("Danger", "219 stars in this sector match danger one."),
         ("Survey", "Compare six worlds, ore yields and both waves before launch."),
         ("Battle", "The cutter and its fighter faced five scouts. The ship left before the second wave."),
         ("Home", "Eight crates reached port. The crew built a corvette and opened one green crate.")],
        dict(did="Recorded a fresh trip with the same route, cutter and camera moves.",
             why="Compare each change without hunting for the same scene twice.",
             working="All 17 timing marks line up across both trips.",
             not_working="Silent Windows capture. Scripted choices leave manual controls untested.",
             next="Repeat the full trip after each polish pass."))
    body = trip_player(out, trip, 70, 68)
    body += ("<p>New crate roll gave nine water and eleven iron. The original gave ten titanium and twelve water. "
             "The game ran combat and rolled both rewards. "
             "Brief salvage and mining waits play at 5× and 10×.</p>")
    intro += decide.info_thread("aquila-unreal-r70-compare", "Watch the whole trip or pause at Planets and switch versions.",
                                body_html=body, short="Compare both trips")
    intro += decide.whats_next("aquila-unreal-r70-next", "Home base and fitting are next on the polish list.",
                               short="Next pass")
    return page.entry(70, "Iovos 2 · Before and after chart polish", intro, when="2026-12-18 UTC")


def civilization_checkpoint():
    intro = decide.recap(
        "Saved the three civilization ideas and where we left off. You still play the ship’s AI core.",
        [("Digital", "The Milky Way has AI and people who digitized their minds."),
         ("Biological", "Living brains do the work of computers."),
         ("Cybernetic", "Nerves and processors share the work of thinking."),
         ("Open ideas", "Psychic abilities and rescuing a navigator remain proposals."),
         ("Game", "The latest playable version still includes the flying walkers and scouts.")],
        dict(did="Updated the design notes and restart instructions.",
             why="The next session can distinguish your decisions from possible encounters.",
             working="The previous Windows build passed eight automated runs.",
             not_working="The game has no new playable civilization yet.",
             next="Wait for your next direction."))
    intro += decide.info_thread(
        "aquila-unreal-r93-wrap", "Saved the civilization notes with the previous three checkpoints.",
        body_html=("<p>The report keeps earlier rounds in its history. No new game run.</p>"
                   "<p>The ship guide still links to a missing local download.</p>"), short="Session wrap")
    intro += decide.whats_next("aquila-unreal-r93-next",
                               "First contact remains open until you choose the next task.", short="Next session")
    return page.entry(93, "Civilization checkpoint", intro, when="2026-12-20 UTC")


def three_civilizations():
    intro = decide.recap(
        "A biological civilization could build a steel ship. Its navigator might calculate every jump in her head. "
        "In a cybernetic civilization, part of her mind could live in the ship itself.",
        [("Home", "In the Milky Way, digitized humans live alongside AI. Little biological life remains."),
         ("Biology", "People with specialized brains could take on the work of computers."),
         ("Links", "Cables could join people to the ship. Telepathy could let them share what they see."),
         ("Influence", "Some minds might even take control of others."),
         ("Cybernetics", "Nerves and processors could share a single memory.")],
        dict(did="Saved three paths for intelligence in different galaxies.",
             why="Who thinks aboard the ship changes what the crew needs to survive.",
             working="You still play the AI core and control your robots.",
             not_working="The other civilizations are design ideas. The game has no new faction yet.",
             next="Explore what each fleet would save from a wreck."))
    body = (
        "<p>Imagine a scout finds the only safe passage home. Its ship is breaking apart.</p>"
        "<table><thead><tr><th>Civilization</th><th>How the route could survive</th></tr></thead><tbody>"
        "<tr><td>Digital</td><td>The core sends its map to another ship before power fails.</td></tr>"
        "<tr><td>Biological</td><td>The navigator shares the memory of the passage with another mind.</td></tr>"
        "<tr><td>Cybernetic</td><td>The pilot remembers the stars. An implant remembers the turns. Rescue both.</td></tr>"
        "</tbody></table><p>These are possible rescue stories. The current game still uses the same extraction rules.</p>")
    intro += decide.info_thread("aquila-unreal-r92-minds",
                                "Where the memory lives could decide what you risk going back for.",
                                body_html=body, short="The way home")
    intro += decide.whats_next("aquila-unreal-r92-next",
                               "The first encounter with another civilization remains open.", short="First contact")
    return page.entry(92, "Three paths for intelligence", intro, when="2026-12-20 UTC")


def resume_extraction():
    intro = decide.recap(
        "I’d compare two ships after the same hit. Robots could bolt on spare armor. "
        "A living ship could regrow its hull by spending part of the harvest.",
        [("Home", "You play the AI core of a ship run by robots."),
         ("Travel", "Galaxies already offer different resources, weapons and hulls."),
         ("Ground", "The walkers can switch jobs during a fight."),
         ("Supply", "The shipyard can turn recovered equipment into supplies over time."),
         ("Risk", "Cargo aboard your ship stays at risk until you get home.")],
        dict(did="Checked the saved game work and the last design notes.",
             why="The next choice is which part of the game to build out.",
             working="The last Windows build passed eight automated runs.",
             not_working="Living ships are still a proposal.",
             next="Pick a direction below or describe another idea in chat."))
    intro += decide.question(
        "aquila-unreal-r91-direction", "Which part of Aquila should we work on next?",
        [("civilizations", "Compare AI and living ships (my recommendation)"),
         ("roles", "Assign walker roles before landing"),
         ("wrecks", "Keep wrecks between visits"),
         ("delivery", "Deliver ammunition to a fighter"),
         ("robots", "Build replacement robots from recovered materials")],
        short="Next task",
        why="I’d try the same wave with both ships. Repair costs could change when you choose to leave.")
    intro += decide.info_thread(
        "aquila-unreal-r91-state", "The checkpoint is intact. No new gameplay changes.",
        body_html="<p>Both commits are on the main branch. The game is closed.</p>", short="Saved work")
    intro += decide.whats_next("aquila-unreal-r91-next",
                               "Waiting for your choice before starting a new feature.", short="Next build")
    return page.entry(91, "Back to Aquila", intro, when="2026-12-20 UTC")


def extraction_checkpoint():
    intro = decide.recap(
        "Saved the game through the walker battles and the plan for other civilizations. "
        "Only source, test records and documentation went to Git.",
        [("Play", "Start Aquila – Extraction to use the latest Windows build."),
         ("Source", "The remote branch has the game changes from rounds 65 through 89."),
         ("Notes", "Saved 19 lessons, design decisions, open ideas and test results."),
         ("Protection", "Left 159 earlier changes untouched. Both journals and original wins remain intact."),
         ("Next", "No new work started.")],
        dict(did="Saved a checkpoint for extraction, home bases, the AI core and ground combat.",
             why="You can return to this point before the next changes.",
             working="The latest build passed eight automated Windows runs.",
             not_working="Manual controls, long sessions and Android remain untested.",
             next="Wait for your next direction."))
    intro += decide.info_thread(
        "aquila-unreal-r90-save", "Verified the game source on the remote branch.",
        body_html=("<p>Source revision <code>852e939716</code> on <code>origin/main</code>.</p>"
                   "<p>All 73 Python tests and three report test suites passed.</p>"
                   "<p>Milky Way remains a working name. No second civilization chosen.</p>"
                   "<p>The ship guide still links to a missing local download.</p>"),
        short="Checkpoint")
    intro += decide.whats_next("aquila-unreal-r90-next",
                               "Paused until you choose the next task.", short="Ready to resume")
    return page.entry(90, "Extraction checkpoint", intro, when="2026-12-20 UTC")


def civilization_direction():
    intro = decide.recap(
        "You’re the AI core. The machines we’ve built belong to your home civilization. "
        "In another galaxy, an armored figure might have a human inside. A ship might be alive.",
        [("Home", "Milky Way is the working name for your galaxy, where AI dominates."),
         ("Our fleet", "The shipyard builds robots that can change jobs in battle."),
         ("Other crews", "Humans could fight in powered suits."),
         ("Other fleets", "Some civilizations might grow their ships and weapons."),
         ("Variety", "Local materials shape which technologies work. Different settlements can use them differently.")],
        dict(did="Saved the AI fleet as one civilization in a larger universe.",
             why="Travel can change how you fight, repair and decide when to leave.",
             working="The atlas already pairs local resources with ships and weapons.",
             not_working="It doesn’t yet assign civilizations to galaxies.",
             next="Compare how two civilizations handle the same damage before another wave."))
    intro += decide.info_thread(
        "aquila-unreal-r89-home", "The same hole in a hull could lead to two different decisions.",
        body_html=("<p>Imagine the next wave is coming. Your robots can fit a spare plate.</p>"
                   "<p>A living ship might regrow armor by consuming the harvest you came to collect.</p>"
                   "<p>With a full hold, jumping home early might be worth more than winning the fight.</p>"
                   "<p>This example is open. The game still uses the previous build.</p>"),
        short="A repair example")
    intro += decide.whats_next("aquila-unreal-r89-next",
                               "The first civilization beyond home remains open. No new build planned yet.", short="Other civilizations")
    return page.entry(89, "The AI core’s home galaxy", intro, when="2026-12-20 UTC")


def walker_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-walkers.json").read_bytes())
    intro = decide.recap(
        "Two big robots replace the tanks. Either can break a fort, fight up close or unfold wings and fly. "
        "Each carries a scout. Even the rifle robots have one.",
        [("Deploy", "Press G above an ocean world. One fighter pack sends six robots."),
         ("Size", "The 8 m gunner and 6.2 m brawler step past the infantry at the ramp."),
         ("Siege", "A scout marks the gun position. Three shells break through its armor."),
         ("Assault", "The rotary gun fires on approach. A hammer blow lands only within reach."),
         ("Flight", "Wings open, legs fold and jets lift the same robot above the fight.")],
        dict(did="Gave each heavy robot three jobs. Both sides also launch scouts.",
             why="A survivor can cover a missing role without waiting for another drop.",
             working="All six guards survived. Two mine crates came home among nine delivered.",
             not_working="Only the gun positions can fall. You still deploy a fixed squad.",
             next="Give the core a way to assign roles before the ramp opens."))
    _, player = gallery_players(out, 88)
    take = run["landing"]
    stream = take["stream"]
    body = player("walkers", take, 1, f'Salt Reach · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in
                   [("orbital", "Deploy"), ("drop", "Descent"), ("ramp", "Ramp"), ("chase", "Infantry"),
                    ("field", "Walkers"), ("sensor", "Siege cannon"), ("mine", "Close combat"), ("city", "Transform"),
                    ("flight", "Air support"), ("lift", "Cargo pickup"), ("return", "Orbit"),
                    ("jump", "Jump"), ("home", "Home port")]])
    body += ("<p>Watch for the green scout on the gunner’s back at 19 seconds, between the folded wings.</p>"
             "<p>Start a fresh trip for walkers. Older saves keep their original squads.</p>"
             "<p>Press 7 or 8 to follow a heavy robot. Use Tab to switch between survivors.</p>"
             "<p>Z selects siege, C assault, V flight and T automatic orders. Damage carries across every change.</p>"
             "<p>Use R to scout and fire, B to recall and dock, or K for a one-way strike.</p>"
             "<p>The smaller walker automatically sends its scout on a one-way strike. Recall it before impact to keep it.</p>"
             "<p>Two early tests assumed a casualty and an uninterrupted switch. Both assumptions failed.</p>"
             "<p>Eight final Windows runs passed. Reload preserved a successful switch and one interrupted by destruction.</p>"
             "<p>Both real journals and both original wins stayed intact.</p>"
             "<p>Below, the shipyard and full extraction repeat the previous route without a landing.</p>")
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r88-walkers", "Watch the gunner leave the ramp, shell the fort and take flight.",
                                body_html=body, short="Walkers and scouts")
    intro += decide.whats_next("aquila-unreal-r88-next",
                               "My pick is assigning jobs aboard the dropship. Waiting for your direction.", short="Plan the drop")
    return page.entry(88, "Walkers take flight", intro, when="2026-12-20 UTC")


def squad_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-mixed-squad.json").read_bytes())
    intro = decide.recap(
        "Two rifle robots run off the ramp. Two tanks roll after them. Two drones rise above the road. "
        "Ride with any survivor while both squads fight for the mine.",
        [("Deploy", "On an ocean world, press G in orbit. The whole squad costs one fighter pack."),
         ("Infantry", "Humanoid robots take the flanks and fire their rifles on the move."),
         ("Tanks", "Thick armor and heavy guns hold the road."),
         ("Drones", "Twin rotors lift them above the tanks. Their guns can reach farther."),
         ("Watch", "Press Tab to change robots, 3 to follow, 4 for optics or F to fly freely.")],
        dict(did="Added walking infantry and flying drones to both squads at Salt Reach.",
             why="The fight now reaches above the road and out to both flanks.",
             working="Five robots survived. Nine crates reached home, including two from the mine.",
             not_working="Both sides use a fixed mix. You cannot choose the lineup yet.",
             next="Choose which machines board the dropship before launch."))
    _, player = gallery_players(out, 87)
    take = run["landing"]
    stream = take["stream"]
    body = player("squad", take, 1, f'Salt Reach · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in
                   [("orbital", "Deploy"), ("drop", "Descent"), ("ramp", "Open the ramp"), ("chase", "Infantry"),
                    ("field", "Drone chase"), ("sensor", "Rifle optics"), ("mine", "Crossfire"), ("city", "Drone down"),
                    ("flight", "Free flight"), ("lift", "Cargo pickup"), ("return", "Orbit"),
                    ("jump", "Jump"), ("home", "Home port")]])
    body += ("<p>Blue lights mark your machines. Orange fire comes from the raiders.</p>"
             "<p>All three types fired on both sides. Windows tests checked saves midstride, during banking and during a drone crash.</p>"
             "<p>Resuming a previous landing keeps its original tanks. Start a new trip for the mixed squad.</p>"
             "<p>Manual controls, sustained performance and Android remain untested. Both original victories and both real journals stayed intact.</p>"
             "<p>Below, the shipyard tour and full extraction repeat the previous route without a landing. Some waits shortened.</p>")
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r87-squad", "Follow the infantry down the ramp, then fly above them with a drone.",
                                body_html=body, short="Mixed squad")
    intro += decide.whats_next("aquila-unreal-r87-next",
                               "My pick is squad selection at the dropship. Waiting for your direction.", short="Choose your squad")
    return page.entry(87, "Infantry and drones at Salt Reach", intro, when="2026-12-20 UTC")


def landing_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-salt-reach.json").read_bytes())
    intro = decide.recap(
        "Six guards land outside Salt Reach. Ride with one, watch from the mine or fly around the fight. "
        "Your ship keeps fighting overhead. Get home alive to keep the cargo.",
        [("Find the mine", "Open PvE Extraction and choose an ocean world. Start at danger one."),
         ("Deploy", "Select the upper left bridge robot or press G. One fighter pack buys one squad."),
         ("Watch", "Six camera views plus free flight. Tab follows the next surviving guard."),
         ("Defend", "Beat the raiders and hold the road until the dropship returns."),
         ("Extract", "Jump early and the unfinished shipment stays behind.")],
        dict(did="Built the first ground battle on an inhabited planet.",
             why="You can watch your machines defend the mine while the orbital battle continues.",
             working="Five guards survived. Two crates from the mine brought the total home to nine.",
             not_working="All ocean worlds share one site. You cannot build the army or give individual orders yet.",
             next="Decide whether to divert fighters from orbit to cover the guards."))
    _, player = gallery_players(out, 86)
    take = run["landing"]
    stream = take["stream"]
    body = player("guards", take, 1, f'Salt Reach · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in
                   [("orbital", "Deploy"), ("drop", "Descent"), ("ramp", "Ramp down"), ("chase", "Chase"),
                    ("field", "Wide"), ("sensor", "Guard optics"), ("mine", "Mine"), ("city", "City"),
                    ("flight", "Free flight"), ("lift", "Cargo pickup"), ("return", "Orbit"),
                    ("jump", "Jump"), ("home", "Home port")]])
    body += ("<h3>Ground cameras</h3>"
             "<p>1 dropship · 2 battlefield · 3 follow · 4 guard optics · 5 mine · 6 city</p>"
             "<p>In follow view, right drag orbits the guard. Scroll to zoom.</p>"
             "<p>F frees the camera. Right drag to look. WASD to fly. Q and E change height. Shift boosts.</p>"
             "<p>G switches between the surface and orbit. X starts extraction from the ground.</p>"
             "<p>One landing per trip. Allow 40 seconds and leave two spaces in the hold.</p>"
             "<p>After deploying, finish the trip with this build. Older builds cannot read that saved battle.</p>"
             "<p>Automated Windows runs checked all five danger levels, reloads, full holds and early departure. "
             "Manual controls, sustained performance and Android remain untested.</p>"
             "<p>Both original victories and both real journals stayed intact.</p>"
             "<p>Below, a separate run repeats the earlier route without sending guards. Recovery and production waits shortened.</p>")
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r86-landing", "Follow the dropship down to Salt Reach.",
                                body_html=body, short="First landing")
    intro += decide.whats_next("aquila-unreal-r86-next",
                               "Next pick. Send fighters down and risk leaving your ship exposed. Waiting for your direction.", short="Cover the guards")
    return page.entry(86, "Guard the mine at Salt Reach", intro, when="2026-12-20 UTC")


def shore_trial(out):
    script = page.copy_media(HERE / "shore.js", out, name="r85-shore.js")
    intro = decide.recap(
        "Your ship fights above the planet while your robot army protects miners below. "
        "Both need the same fighters. Try moving them when the third wave arrives.",
        [("Survey", "The island city needs the same minerals to repair its sea walls."),
         ("Build", "Spend four kits on guards, assault squads or shields."),
         ("Choose", "Share the mine, defend your claim or seize the city’s foundry."),
         ("Command", "Your squads fight automatically. Send fighters down and your hull takes more hits."),
         ("Extract", "Only crates aboard the returning ship reach your base.")],
        dict(did="Built a strategy trial in this report. The Windows game stays unchanged.",
             why="Every squad you build costs some of your ship’s protection.",
             working="Try all three approaches and see the next wave’s cost before you commit.",
             not_working="The trial covers one landing. Civilizations have no lasting history here.",
             next="A first game version could follow the same order from orbit down to a robot’s eye."))
    body = f"""<p>Salt Reach · You arrive with two crates. The city holds the foundry beside your landing site.</p>
        <div id="shore85">Enable scripts to try this landing.</div><script src="{script}" defer></script>
        <p>Try the starting guards. Fight twice. Send fighters down for waves three and four, then extract.</p>
        <p>You'll bring back ten crates with one hull point left. Staying another wave loses everything.</p>
        <p>For a different landing, reset and build assault squads. Taking the foundry draws extra fire from orbit.</p>
        <p>Winning one mine leaves the civilization alive. Conquest could span several visits, with each world remembering your actions.</p>
        <p>Checked extraction from all 405 reachable decisions. Costs and timing are examples. This trial never touches your saves.</p>"""
    intro += decide.info_thread("aquila-unreal-r85-shore", "Try commanding the mine and the ship at the same time.",
                                body_html=body, short="Play Salt Reach")
    intro += decide.whats_next("aquila-unreal-r85-next",
                               "Proposed first landing. One settlement, one mine and a shuttle you can follow from orbit. Awaiting your direction.",
                               short="First landing")
    return page.entry(85, "Robot armies on inhabited worlds", intro, when="2026-12-20 UTC")


def core_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-ai-core.json").read_bytes())
    intro = decide.recap(
        "You’re the ship’s AI core. Build two robots. Send one for cargo and see the hangar through the other’s eye.",
        [("Find yourself", "Open the glowing rings below the green gate at dispatch."),
         ("Build", "Select each press once. Both starter kits can assemble at the same time."),
         ("Freight", "Select the amber robot. Nine seconds later, the vault holds one sealed crate from Vale."),
         ("Scout", "When freight is idle, select the cyan robot. M takes control, WASD drives and P changes cameras."),
         ("Other ships", "Delta Tree and Glacier Tongue speak to you as a fellow AI.")],
        dict(did="Replaced the captain’s chair with a working core and two robot presses.",
             why="Your ship and its robots are how you see and act.",
             working="Both robots and the sealed crate stayed in the save after the scout returned.",
             not_working="The first two kits come loaded. Replacement parts and manufacturing costs remain open.",
             next="Watch the machines assemble, then switch from the scout’s eye to a view behind it."))
    _, player = gallery_players(out, 84)
    take = run["core"]
    stream = take["stream"]
    body = player("core", take, 1, f'Your core and its robots · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in
                   [("dispatch", "Your core"), ("presses", "Loaded kits"), ("assembly", "Assembly"),
                    ("ready", "Robots ready"), ("vale", "Send for cargo"), ("hold", "Treasure Room"),
                    ("delivery", "Crate stored"), ("scout", "Scout camera"), ("orbit", "Follow the robot")]])
    body += ("<p>Each build takes five seconds. Green lights mean ready. Hover over a circled i for details.</p>"
             "<p>The miniature tug shows the timed Vale shipment. The vault lights up when the crate arrives.</p>"
             "<p>Finishing your first robot upgrades the cargo save. Older builds cannot open it.</p>"
             "<p>Both saved victories and both real journals stayed intact. New intercom lines use Windows speech. Audio remains untested.</p>")
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r84-core", "You’re the ship’s AI core. Here’s your first pair of robots at work.",
                                body_html=body, short="Build and command")
    intro += decide.whats_next("aquila-unreal-r84-next",
                               "Proposed next job. Follow one robot carrying ammunition from the mill to a fighter. Waiting for your direction.",
                               short="Ammunition delivery")
    return page.entry(84, "You are the ship’s AI core", intro, when="2026-12-20 UTC")


def captain_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-command-chair.json").read_bytes())
    intro = decide.recap(
        "You’re still human. Your captain has a mechanical body. The fighter pilots have matching joints and camera eyes.",
        [("Find the chair", "Select the little chair below the green gate at dispatch."),
         ("Captain", "Look for twin antennae, gold trim and a blue camera eye."),
         ("Fighters", "Delta Tree uses amber. Glacier Tongue uses cyan. Both robots grip the original controls."),
         ("Life support", "No pressure suits, breathing hoses or oxygen supply. Water remains cargo."),
         ("Return", "Select the arrow or press Escape. The wheeled robot to the right still opens the deck survey.")],
        dict(did="Built the command chair and replaced both suited figures in their cockpits.",
             why="Exposed drives and grippers show how the ship operates in a vacuum.",
             working="Checked both galleries, both cockpit views and the chair with motion on and off.",
             not_working="The chair turns. The seated bodies hold fixed poses. How the human connects to the body remains open.",
             next="Watch the chair, compare both pilots and follow the latest trip to Iovos 2."))
    media, player = gallery_players(out, 83)
    take = run["captain"]
    body = player("captain", take, 1, "Command chair · 7.8 seconds · Silent",
                  [(round(take["stream"]["stops"][key]/30, 3), title) for key, title in
                   [("dispatch", "Dispatch"), ("chair", "Chair"), ("optic", "Camera eye"), ("side", "Side view")]])
    body += ("<p>Reduced motion holds one angle. In the machine shop, hold Z beside an occupied fighter to inspect the pilot.</p>"
             "<p>Release Z to restore the gallery view. The closer lens keeps the camera at the rail.</p>")
    for number, side, title in [(2, "Delta", "Delta Tree"), (3, "Glacier", "Glacier Tongue")]:
        picture = media(run["pilots"][side]["file"], f"r83-{side.lower()}.png")
        if picture:
            body += page.figure(picture, f"83.{number}", title + " · Seated pilot through the canopy")
        else:
            body += f"<p>{title} · Local picture unavailable.</p>"
    body += ("<p>The first two checks exposed a surface error. I fixed it and checked all seven finishes on each body.</p>"
             "<p>The ship still uses the original seats, glass and shields. Both saved victories stayed intact.</p>")
    body += inspection_tours(player, run, start=4)
    intro += decide.info_thread("aquila-unreal-r83-captain", "See the captain from three angles and both fighter pilots at their controls.",
                                body_html=body, short="Command chair and pilots")
    intro += decide.whats_next("aquila-unreal-r83-next",
                               "Proposed next pass. Let the captain’s eye follow nearby activity. Waiting for your direction.",
                               short="Eye movement")
    return page.entry(83, "The captain’s robotic body", intro, when="2026-12-19 UTC")


def robot_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-robot-crew.json").read_bytes())
    intro = decide.recap(
        "You’re human. Each ship’s AI core runs its machines. Whether you have a body remains open.",
        [("Dispatch", "Open Aquila – Extraction from Windows Start. Select the small robot on the right."),
         ("Ride along", "Press P to see through its lens. Press N to visit the other carrier."),
         ("Take over", "Press M on deck. Drive with WASD. Press M again to hand control back. Escape returns to dispatch."),
         ("Fighters", "Robots fill the existing pilot seats. The sealed pilot models stay."),
         ("Mining", "Rime needs a vacuum kit for mining robots. Earlier suit purchases still count.")],
        dict(did="Replaced the survey mannequin and both pier workers with wheeled robots.",
             why="The ship can show you what it’s doing through its own machines.",
             working="Both robots reached their posts. Both carriers still service fighters and deliver replacements.",
             not_working="The first recording lost two Glacier views. The robot now waits on the ramp until visible, up to eight seconds.",
             next="Watch both routes, the pier and the full trip below. Robot production and pilotless fighters remain future work."))
    _, player = gallery_players(out, 82)
    survey = run["survey"]
    body = player("survey", survey, 1, "Glacier Tongue and Delta Tree · 21 seconds · Silent",
                  [(round(f/30, 3), key.replace("-", " · ").title()) for key, f in survey["stream"]["stops"].items()])
    body += ("<p>The camera follows the robot through each airlock. The recording speeds up both drives and keeps every other frame.</p>"
             "<h3>Service pier</h3>")
    body += player("robots", run["robots"], 2, "Recovered hardware · 5 seconds · Silent",
                   [(0, "Patrol"), (round(run["robots"]["stream"]["stops"]["case"]/30, 3), "Module case")])
    body += ("<p>One unit patrols. The other holds a case while a module awaits installation. The case shows stock. It moves no cargo.</p>"
             "<p>Press 8 at your base to visit the pier.</p>")
    body += inspection_tours(player, run, start=3)
    intro += decide.info_thread("aquila-unreal-r82-robots", "Ride with the inspection robot, then visit the service pier.",
                                body_html=body, short="Robot routes and full trip")
    intro += decide.whats_next("aquila-unreal-r82-next",
                               "Proposed next pass. Follow one magazine from the mill into a fighter. Waiting for your direction.",
                               short="Robot resupply")
    return page.entry(82, "The ship is alive", intro, when="2026-12-19 UTC")


def service_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-carrier-service.json").read_bytes())
    intro = decide.recap(
        "One set of parts. Delta replaces a fighter. Glacier sends a turret to dispatch and flies with one fighter.",
        [("Find the shop", "Open Aquila – Extraction from Windows Start. Win a carrier duel. After recovery, pick the mill on the right rail."),
         ("Inspect", "The crate between the models shows your stock. Pin its circled i to check both vacancies."),
         ("Spend", "Close the reader first. Select the fighter or turret itself to spend the set."),
         ("Save", "The far right gate keeps unused parts for later. The far left arrow saves and exits."),
         ("Watch", "A cross marks an empty berth. The arcs show hull and shields. The bars count ammunition.")],
        dict(did="Moved orders onto the counter and service gauges onto the hangar deck.",
             why="You can see what you lost and what the last set of parts will replace.",
             working="Both carriers passed all three choices. The next duel used only delivered equipment.",
             not_working="Manual controls, first use, sustained performance and Android remain untested.",
             next="Watch both deliveries. The station and full extraction trip follow."))
    media, player = gallery_players(out, 81)

    def delivery(key, number, title, steps):
        take = run[key]
        stops = take["stream"]["stops"]
        labels = ["Counter", "Stock", "Inspect", "Order", *steps, "Service bay", "Survivor",
                  "Rearm" if key == "fighter" else "Repair", "Ready", "Next duel"]
        if len(stops) != len(labels):
            raise ValueError("Check service chapters")
        caption = f'{title} · {float(take["stream"]["duration"]):.1f} seconds · Silent'
        return player(key, take, number, caption, [(round(f/30, 3), label) for f, label in zip(stops.values(), labels)])

    body = delivery("fighter", 1, "Delta Tree · Fighter for berth 2", ["Assemble", "Follow cart", "Berth 2"])
    body += "<p>Watch the ammunition bars fill on the returning fighter. The new fighter already has a full magazine.</p>"
    body += delivery("turret", 2, "Glacier Tongue · Turret for mount 60", ["Pack", "Transfer", "Dispatch"])
    body += ("<p>Glacier hands the case to dispatch. The freight lift is still a proposal.</p>"
             "<p>The survivor enters with 36% hull. The arm repairs it while the other berth stays empty.</p>")
    body += "<h3>What launched next</h3><table><thead><tr><th>Choice</th><th>Fighters</th><th>Turrets</th><th>Parts left</th></tr></thead><tbody>"
    for action, name in [("Fighter", "Fighter"), ("Turret", "Turret"), ("Keep", "Keep parts")]:
        data = run["choices"][action]
        body += f'<tr><td>{name}</td><td>{data["sorties"]}</td><td>{data["mounts"]}</td><td>{data["sets"]}</td></tr>'
    body += "</tbody></table>"
    photo = media(run["keep"]["file"], "r81-keep.png")
    if photo:
        body += page.figure(photo, "81.3", "Delta keeps the parts. The second berth stays empty.")
    body += ("<p>Each test started with a vacant turret mount. Each carrier then lost a fighter in combat.</p>"
             "<p>Automated Windows footage. No cursor or injected input. Both delivery clips speed up the 26-second job and skip waits.</p>"
             "<p>Both carriers resumed a saved fighter order without spending twice.</p>"
             "<p>The shop belongs to the carrier simulator. The extraction trip below still uses its own repair supplies.</p>")
    body += inspection_tours(player, run, start=4)
    intro += decide.info_thread("aquila-unreal-r81-delivery",
                                "Watch one set of parts change the next fight.", body_html=body, short="Both deliveries")
    intro += decide.whats_next("aquila-unreal-r81-next",
                               "Next proposal. Let crew members carry ammunition and run the repair arm.",
                               short="Crew at work")
    return page.entry(81, "A fighter or a turret", intro, when="2026-12-19 UTC")


def service_proposal():
    intro = decide.recap(
        "One fighter lost. One turret down. One set of parts left. Make that choice right on the carrier.",
        [("See the loss", "Light the empty berth and the vacant turret mount."),
         ("Check survivors", "Put hull and ammunition gauges on each occupied berth. Keep repairs automatic."),
         ("Inspect", "Hover over the circled i for the cost and destination. Pinning spends nothing."),
         ("Choose", "Select the fighter cradle or the turret case to place the order. Keep the parts by leaving both untouched."),
         ("Follow", "Watch the cart reach the hangar or the case reach dispatch. Check the next duel for the delivered replacement.")],
        dict(did="Checked the carrier service bay and machine shop after the simulator pass.",
             why="The rooms already show the work. Flat panels still carry the orders and progress.",
             working="A shared parts supply, a 26-second delivery and the next duel already exist.",
             not_working="The proposed controls are still a plan. Extraction uses a separate repair system.",
             next="Start with one victory. Compare replacing the fighter, replacing the turret and keeping the parts."))
    intro += decide.whats_next("aquila-unreal-r80-service",
                               "Check both carriers for free inspection and correct deliveries. Repeat the full extraction trip.",
                               short="Service bay and machine shop")
    return page.entry(80, "One set of parts left", intro, when="2026-12-19 UTC")


def simulator_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-simulator-instruments.json").read_bytes())
    intro = decide.recap(
        "Fit a gun on the hull. Pick a ship from the archive shelf to revisit its battles.",
        [("Enter", "Open Aquila – Extraction from Windows Start. Pick the carrier on the lower left of the dispatch deck."),
         ("Inspect", "Hover over the circled i for details. Click to pin them. Gold means pinned."),
         ("Fit", "Select the wrench. Pick a rotating gun, then a mount on the carrier."),
         ("Fighters", "Turntables show both fighters. Test equipment choices before starting another fight."),
         ("Revisit", "Select the dish at dispatch. Pick a ship, then an opponent to start Movie Night.")],
        dict(did="Moved the simulator, equipment and Ship History controls onto physical parts.",
             why="The old panels covered the ships. Each control now carries its own explanation.",
             working="Mounted a Pulse repeater on Delta. Replaying the fighter duel gave the same result.",
             not_working="Manual input, first use, sustained performance and Android remain untested.",
             next="Watch the new controls in the first clip. The station and full extraction trip follow."))
    _, player = gallery_players(out, 79)
    take = run["console"]
    shots = take["stream"]["stops"]
    names = ["Both carriers", "Delta", "Glacier", "Movie Night", "Inspect", "Fitting", "Switch ship",
             "Armor", "Shield", "Pulse repeater", "Mounts", "Installed", "Fighter Arena", "Equipment",
             "Ship History", "Inspect ship", "Opponents", "Final battle", "Replay"]
    if len(shots) != len(names):
        raise ValueError("Check the simulator chapters")
    body = player("archive", take, 1, f'Simulator · {float(take["stream"]["duration"]):.1f} seconds · Silent',
                  [(round(frame/30, 3), title) for frame, title in zip(shots.values(), names)])
    body += ("<p>Automated Windows footage without a cursor. The clip skips most of the fighter battle and replay.</p>"
             "<p>The first click outside a pinned reader closes it. Press the part again to operate it.</p>"
             "<p>Upper ship models change cameras. Lights show shield and hull strength. H hides the stand. The archive covers supported simulator duels. Extraction battles stay out of Ship History.</p>")
    body += "<p>The full trip predates two fixes. The shelf reader now clears its brace. Returning to dispatch clears the fighters. The revised build passed the extraction test.</p>"
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r79-instruments",
                                "Watch the gun fit, then follow a fighter from equipment to its battle record.",
                                body_html=body, short="Simulator and archive")
    intro += decide.whats_next("aquila-unreal-r79-next", "Ready for review. A first-time player still needs to try the instruments without guidance.",
                               short="First use")
    return page.entry(79, "Choose the ship, then its opponent", intro, when="2026-12-19 UTC")


def inspection_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-inspection-rings.json").read_bytes())
    intro = decide.recap(
        "Hover over the circled i to read. Click to keep the details open. Gold means pinned.",
        [("Approach", "A light travels once around the nearest rim. The letter stays still."),
         ("Read", "The reader opens on the machine. Move away to close it."),
         ("Pin", "A pinned reader stays open when you move away. Click another mark to switch."),
         ("Close", "Click the same mark, click away or press Escape. Closing never spends supplies."),
         ("Operate", "Click the machine itself to give an order.")],
        dict(did="Replaced the T on the dispatch deck, charts, combat gauges, station and treasure controls.",
             why="The old mark looked like branding. The new one signals where to find details.",
             working="Windows checks covered inspection, pinning, dismissal and reduced motion. The full trip reached the Treasure Room.",
             not_working="Small marks remain harder to read from far away. No first-time player test yet.",
             next="Start with the slow close-up. The station tour and full trip follow."))
    _, player = gallery_players(out, 78)
    cues = run["inspection"]["seconds"]
    body = player("seal", run["seal"], 1, "Recycler · 10 seconds · One third speed · Silent",
                  [(cues[key], title) for key, title in [
                      ("approach", "Approach"), ("hover", "Read"), ("pin", "Pin"),
                      ("dismissed", "Close"), ("installed", "Install")]])
    body += ("<p>Watch the rim change from cyan to white to gold. The machine stays loose until the last step.</p>"
             "<p>Reduced motion skips the sweep. The steady light and gold pin still work.</p>")
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r78-mark", "Watch the reader stay open when the pointer leaves.",
                                body_html=body, short="Inspect the recycler")
    intro += decide.whats_next("aquila-unreal-r78-next", "No decision needed. The remaining question is whether new players find the mark unaided.",
                               short="First use")
    return page.entry(78, "The circled i is on the hardware", intro, when="2026-12-19 UTC")


def inspection_tours(player, run, start=2):
    def movie(key, film, number, title, names):
        stream = film["stream"]
        caption = f'{title} · {float(stream["duration"]):.1f} seconds · Silent'
        return player(key, film, number, caption,
                      [(round(stream["stops"][cue]/30, 3), name) for cue, name in names])

    marks = [("flyport", "Arrival"), ("pier", "Service pier"), ("relay", "Freight"),
             ("modules", "Loose mill"), ("recycler", "Installed"), ("ready", "Full collar"),
             ("collect", "Collect"), ("corvette", "Build corvette"), ("gantry", "Inspect hull")]
    body = "<h3>Station tour</h3>"
    body += movie("station", run["demo"], start, "Shipyard", marks)
    body += "<h3>Full trip to Iovos 2</h3>"
    body += movie("extraction", run["clip"], start+1, "Dispatch deck to the Treasure Room", [
        ("filters", "Galaxy filters"), ("galaxy", "Danger"), ("planet", "Survey"), ("base", "Found base"),
        ("loadout", "Central ring"), ("fitting", "Fit cutter"), ("combat", "Wave one"),
        ("salvage", "Recover"), ("repairs", "Repair"), ("extract", "Jump home"),
        *marks, ("treasure", "Treasure Room"), ("reveal", "Open cargo")])
    body += ("<p>Automated Windows footage. The test aims at the same surfaces as a mouse. The recording has no cursor.</p>"
             "<p>Recovery and mining waits run at 5× and 10×. The tour and full trip skip most of the production minute.</p>"
             "<p>Manual controls, sustained performance and Android remain untested.</p>")
    return body


def information_mark(out):
    intro = decide.recap(
        "Engrave a circled i. Give its rim one soft pulse when the machine comes into focus.",
        [("Meaning", "The T looks like a brand. The i invites inspection."),
         ("At rest", "Keep the symbol upright in a dark socket."),
         ("Approach", "Light only the nearest machine’s rim. Leave the others quiet."),
         ("Hover", "Extend the reader from its hinge. Hold the light steady while reading."),
         ("Click", "Pin the detail. Click again or press Escape to close. Only the machine body performs the action.")],
        dict(did="Built an interactive comparison using the previous shipyard view.",
             why="More glow might draw attention without explaining what the letter means.",
             working="Try the recycler, supply tank and return arrow.",
             not_working="The game still has the T. No first-time player has tested this proposal.",
             next="Check whether a new player finds the production rate without a hint."))
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-engraved-controls.json").read_bytes())
    media, _ = gallery_players(out, 76)
    # Reuse the existing capture. The report adds controls without changing the image or the game.
    poster = media(run["seal"]["poster"]["file"], "r76-seal.png")
    script = page.copy_media(HERE / "inspect-mark.js", out, name="r77-inspect.js")
    if poster:
        body = f'''<div id="inspect77">
          <div class="modes" role="group" aria-label="Compare inspection marks">
            <button type="button" data-mode="old" aria-pressed="false">Original T</button>
            <button type="button" data-mode="new" aria-pressed="true">Circled i</button>
            <button type="button" data-again>Replay light</button>
          </div>
          <div class="scene" role="group" aria-label="Station inspection preview">
            <img src="{poster}" width="1600" height="900" alt="Green recycler on the left, supply tank on the right and return arrow below." draggable="false">
          </div>
          <p class="note">Browser mockup over a still. Hover for details. Click to keep them open. No game actions.</p>
        </div><script src="{script}" defer></script>'''
    else:
        body = "<p>Local station view unavailable.</p>"
    body += (
        '<p>The current marks already pulse together. Spinning them would make the letters harder to read.</p>'
        '<p><a href="https://www.nngroup.com/articles/info-tips-bad/">Nielsen Norman Group</a> found people associate a circled i with details and a question mark with support.</p>'
        '<p><a href="https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/113">Xbox recommends clear focus</a> and '
        '<a href="https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/117">limiting distracting motion</a>. '
        '<a href="https://fluent2.microsoft.design/components/web/react/core/infolabel/usage">Microsoft Fluent</a> keeps selected details open until dismissal.</p>'
        '<p>The single pulse is a design suggestion. Reduced motion keeps the steady outline.</p>')
    intro += decide.info_thread("aquila-unreal-r77-mark", "Compare the two marks on the same machines.",
                                body_html=body, short="Try the marks")
    intro += decide.whats_next("aquila-unreal-r77-next", "The next check would be a first-time player finding help unaided. Game unchanged.",
                               short="First use")
    return page.entry(77, "Make the help mark recognizable at rest", intro, when="2026-12-19 UTC")


def engraved_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-engraved-controls.json").read_bytes())
    intro = decide.recap(
        "Hover over the pulsing T to read. Click the machine itself to use it.",
        [("Dispatch", "The central jump gate opens PvE Extraction."),
         ("Survey", "Check a planet’s T for terrain and yield."),
         ("Dock", "The loose mill explains installation. The fitted machine explains removal."),
         ("Combat", "Lamps around each gauge show stock or damage. The gauges become service controls between waves."),
         ("Treasure", "Inspect the seal before opening a crate. Each prize carries its own mark.")],
        dict(did="Replaced floating instructions with physical controls along the extraction route.",
             why="An object should show what it does before you need to read.",
             working="The Windows run followed the same route and returned with eight sealed crates.",
             not_working="Older screens outside this route still use panels. Small marks can be hard to see at a distance.",
             next="Start with the slow replay. The station tour and full trip follow."))
    _, player = gallery_players(out, 76)
    body = player("seal", run["seal"], 1, "Recycler · 9 seconds · One third speed · Silent", [])
    body += ("<p>The T stays on the mill. A reader extends from its edge, then closes when the pointer leaves.</p>"
             "<p>Hovering never spends supplies. The control beside the T still works.</p>")

    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r76-mark", "Watch the T on the recycler before the crew fits it.",
                                body_html=body, short="Inspect the mill")
    intro += decide.whats_next("aquila-unreal-r76-next", "No decision needed. The older simulator and history screens still need their own pass.",
                               short="Other rooms")
    return page.entry(76, "The pulsing T belongs to the machine", intro, when="2026-12-19 UTC")


def orbital_scale_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-orbital-scale.json").read_bytes())
    intro = decide.recap(
        "The ring now spans five cutter lengths. Stand beside two crew members, then look up at the ship.",
        [("Arrival", "The planet fills the distance behind the docks."),
         ("Pier", "Press 8 for the view beside the airlock and rover."),
         ("Hull", "Press 9 to inspect the ship from the gantry."),
         ("Berths", "A cutter stays 226 metres long when parked."),
         ("Movement", "Camera travel between districts takes nearly twice as long.")],
        dict(did="Added inhabited decks, train lines, maintenance crews and two cameras.",
             why="The old planet and shrinking ships made the port look like a toy.",
             working="The same extraction route brought back eight crates and enough supplies for a corvette.",
             not_working="Combat still uses separate ship sizes. The planet has no playable surface.",
             next="Judge the sense of size from both the pier and the approach."))
    _, player = gallery_players(out, 75)

    def movie(key, film, number, title, names):
        stream = film["stream"]
        caption = f'{title} · {float(stream["duration"]):.1f} seconds · Silent'
        return player(key, film, number, caption,
                      [(round(stream["stops"][cue]/30, 3), name) for cue, name in names])

    marks = [("flyport", "Arrival"), ("pier", "Beside the crew"), ("relay", "Freight"),
             ("modules", "Approach recycler"), ("recycler", "Install"), ("ready", "Tank ready"),
             ("collect", "Collect"), ("corvette", "Build corvette"), ("gantry", "Inspect hull")]
    body = movie("station", run["demo"], 1, "Orbital shipyard", marks)
    body += "<h3>Same trip home</h3>"
    if all((out / "media" / f"r{turn}-station.png").is_file() for turn in (73, 75)):
        body += page.grid(page.figure("media/r73-station.png", "75.2", "Before · Cutter almost spans the ring"),
                          page.figure("media/r75-station.png", "75.3", "Now · Same ring, smaller cutter, distant horizon"))
    else:
        body += "<p>Local comparison unavailable.</p>"
    body += ("<p>The ring measures 1,152 metres across. The outer docks extend farther.</p>"
             "<p>The horizon follows a planet 12,400 kilometres wide from 430 kilometres up. "
             "The game draws the distant surface closer to keep the scene compact.</p>"
             "<p>The three smaller hull lengths and orbit are provisional. The research battleship keeps its 1,280 metres.</p>"
             "<h3>Full trip to Iovos 2</h3>")
    body += movie("extraction", run["clip"], 4, "Galaxy search to the Treasure Room", [
        ("filters", "Galaxy filters"), ("galaxy", "Danger"), ("planet", "Planet"), ("base", "Found base"),
        ("loadout", "Central ring"), ("fitting", "Fit cutter"), ("combat", "Wave one"),
        ("salvage", "Recover"), ("repairs", "Repair"), ("extract", "Jump home"),
        *marks, ("treasure", "Treasure Room"), ("reveal", "Open cargo")])
    body += ("<p>Automated Windows run. Both cuts skip most of the real minute before collection. "
             "Short recovery and mining waits run at 5× and 10×.</p>"
             "<p>All nine camera views passed. Manual controls, long sessions and Android remain untested.</p>")
    intro += decide.info_thread("aquila-unreal-r75-yard", "Watch the crew signal from the service pier.",
                                body_html=body, short="Shipyard and full trip")
    intro += decide.whats_next("aquila-unreal-r75-next", "No decision needed. Smaller ship sizes can change after review.",
                               short="Scale review")
    return page.entry(75, "On the deck of the orbital shipyard", intro, when="2026-12-19 UTC")


def orbital_scale():
    intro = decide.recap(
        "No. The planet spans only about eight and a half cutter lengths. "
        "Even the cutter changes size when it moves to a spare berth.",
        [("Planet", "At this ratio, a 100-metre cutter would put us beside a world only 847 metres across."),
         ("Ring", "The selected cutter stretches almost four fifths of the way across the main ring."),
         ("Berth", "The parked cutter keeps about one fifth of its selected length."),
         ("Camera", "The opening sweep looks down from above and crosses more than a ring width in 3.2 seconds."),
         ("Reference", "A person beside a hatch would give the eye a familiar measure.")],
        dict(did="Checked the dimensions and camera path used for the recorded trip.",
             why="The yard and ship look like miniatures.",
             working="The camera moves around real geometry.",
             not_working="Two ships side by side use different scales depending on which one you select.",
             next="Keep ship sizes consistent and compare the view from a docking arm."))
    rows = []
    for label, span in (("Planet diameter", 7780), ("Main ring across its centre line", 1152),
                        ("Selected cutter", 918), ("Same cutter in reserve", 187)):
        rows.append(f'<tr><td>{label}</td><td>{span:,}</td>'
                    f'<td style="width:42%"><div style="width:{100*span/7780:.3f}%;height:0.65em;'
                    'border-radius:2px;background:currentColor"></div></td></tr>')
    body = ('<table><thead><tr><th>Part</th><th>Scene units</th><th>Same scale</th></tr></thead>'
            '<tbody>' + "".join(rows) + '</tbody></table>'
            '<p>These are model settings. The ring excludes the outer docks. Hull fittings can extend past the stated length.</p>'
            '<p>The planet also sits close. Its direction changes by 11 degrees during the opening camera move, even before camera rotation.</p>'
            '<p><a href="media/r73-station.mp4">Watch the original approach</a>. '
            'At 23 seconds the corvette takes the main berth. Look for the cutter at the side.</p>')
    intro += decide.info_thread("aquila-unreal-r74-scale", "The scale changes within the same yard.",
                                body_html=body, short="Compare sizes")
    intro += decide.whats_next("aquila-unreal-r74-next", "Scale review only. No game changes.",
                                short="Current build unchanged")
    return page.entry(74, "Why the shipyard feels small", intro, when="2026-12-19 UTC")


def orbital_city(out):
    game = json.loads((HERE.parents[1] / "Docs/Testing/native-orbital-city.json").read_bytes())
    intro = decide.recap(
        "Click the station itself. The ship takes you to fitting. The spinning mill leads to the supply tank. "
        "The two towers lead to shipbuilding and star charts.",
        [("Explore", "Click the central ring to raise five moving models, then pick a destination."),
         ("Look around", "Tab cycles seven views. Right drag to look. Fly with WASD and change height with Q and E."),
         ("Fit", "Load a model by clicking it. Pull the small bar below to unload one."),
         ("Collect", "Amber shows progress. Each green band holds one supply. Click the tank to collect."),
         ("Return", "Middle click returns to the station. Home resets the view.")],
        dict(did="Replaced the home port panels with machinery, ships, cargo and working lights.",
             why="The old screens followed the camera and hid the station.",
             working="The crew fitted the cutter, brought cargo home, installed the recycler and built a corvette.",
             not_working="Other screens still have panels. Manual controls, long sessions and Android remain untested.",
             next="Check which parts players recognise before hovering."))
    _, player = gallery_players(out, 73)

    def movie(key, data, number, title, names):
        stops = data["stream"]["stops"]
        caption = f'{title} · {float(data["stream"]["duration"]):.1f} seconds · Silent'
        return player(key, data, number, caption, [(round(stops[cue]/30, 3), text) for cue, text in names])

    marks = [("flyport", "Fly around the base"), ("relay", "Freight dock"), ("modules", "Approach recycler"),
             ("recycler", "Install"), ("ready", "Tank ready"), ("collect", "Unload"), ("corvette", "Shipyard")]
    body = movie("station", game["demo"], 1, "Station tour", marks)
    body += ("<p>Hover for a short name or cost. The models stay behind when you move away.</p>"
             "<p>The relay needs a blue crate. This trip brought green and gray crates.</p>"
             "<h3>Full trip to Iovos 2</h3>")
    body += movie("extraction", game["clip"], 2, "From galaxy search to the Treasure Room", [
        ("filters", "Galaxy filters"), ("galaxy", "Danger"), ("planet", "Planet"), ("base", "Found base"),
        ("loadout", "Central ring"), ("fitting", "Change loadout"), ("combat", "Wave one"),
        ("salvage", "Recover"), ("repairs", "Repair"), ("extract", "Jump home"),
        *marks, ("treasure", "Treasure Room"), ("reveal", "Open cargo")])
    result = game["modules"]
    body += (f"<p>Local stock rose from {result['before']} to {result['after']} and held after reload. "
             f"All {result['unopened']} crates were still sealed at collection.</p>"
             "<p>Automated Windows trip. Both films skip most of the real minute before collection. "
             "Short recovery and mining waits run at 5× and 10×.</p>"
             "<p>Separate checks covered camera changes, all five stores, loss, rebuilding and freight. "
             "Click areas approximate the shapes. A free camera angle can hide part of a control.</p>")
    intro += decide.info_thread("aquila-unreal-r73-station", "Watch the cargo land, then follow the camera to the two forward docks.",
                                body_html=body, short="Station and full trip")
    intro += decide.whats_next("aquila-unreal-r73-next", "The survey and battle controls still need the same treatment. Work paused here.",
                               short="Other screens")
    return page.entry(73, "Inside the orbital shipyard", intro, when="2026-12-19 UTC")


def base_modules(out):
    game = json.loads((HERE.parents[1] / "Docs/Testing/native-base-modules.json").read_bytes())
    supply = game["modules"]
    intro = decide.recap(
        "Two pieces of loot can upgrade each base. Fit a recycler to make supplies or a relay to send freight faster. "
        "Remove either and it stays in local storage.",
        [("Recover", "Bring back a green or better crate for a recycler. Blue or better also earns a relay."),
         ("Install", "Open Modules at home and fit each device in its own socket."),
         ("Produce", "The recycler makes one supply per minute, even offline. It stops at six."),
         ("Collect", "Move whole supplies to local stock. Removing the recycler saves partial work."),
         ("Ship", "New outgoing freight takes one shift instead of two. The price stays the same.")],
        dict(did="Added two working devices to the front of the orbital yard.",
             why="Bring home loot that keeps helping the crew between trips.",
             working="The cutter earned a recycler, installed it and collected a supply. All eight crates stayed sealed.",
             not_working="Rates and rewards are provisional. Manual controls, long sessions and Android remain untested.",
             next="Try the starting rates before adding more types of equipment."))
    _, player = gallery_players(out, 72)
    def movie(key, data, number, title, names):
        stops = data["stream"]["stops"]
        return player(key, data, number, title, [(round(stops[cue]/30, 3), text) for cue, text in names])
    body = movie("modules", game["demo"], 1, "First supply · 10 seconds · Silent", [
        ("dock", "Home"), ("modules", "Sockets"), ("recycler", "Install"),
        ("ready", "Ready"), ("collect", "Collect")])
    body += (f"<p>Stock rose from {supply['before']} to {supply['after']} and held after reloading. "
             "The clip skips most of the real minute before collection.</p>"
             "<h3>Full trip to Iovos 2</h3>")
    body += movie("extraction", game["clip"], 2, "Xanen · Windows · 80.6 seconds · Silent", [
        ("menu", "Start"), ("filters", "Galaxies"), ("galaxy", "Stars"), ("planet", "Planets"),
        ("base", "Home base"), ("loadout", "Fitting"), ("combat", "Wave one"), ("salvage", "Salvage"),
        ("repairs", "Repairs"), ("extract", "Extract"), ("return", "Return"), ("modules", "Modules"),
        ("collect", "Collect"), ("corvette", "Corvette"), ("treasure", "Treasure Room"), ("reveal", "Open crate")])
    body += ("<p>Automated camera and orders. Brief salvage and mining waits play at 5× and 10×. "
             "Separate tests used controlled cargo and times for freight, offline production and double collection.</p>"
             "<p>Older yard saves open with empty sockets. After saving, use the new build to reopen that yard.</p>")
    intro += decide.info_thread("aquila-unreal-r72-demo", "Watch the first supply reach the base.",
                                body_html=body, short="Recycler and full trip")
    intro += decide.whats_next("aquila-unreal-r72-next", "Saved water condensers, parts fabricators, salvage scanners and repair gantries for later review.",
                               short="Future loot")
    return page.entry(72, "Loot that powers your base", intro, when="2026-12-18 UTC")


def flight_review(out):
    record = json.loads((HERE.parents[1] / "Docs/Testing/native-deep-space.json").read_bytes())
    intro = decide.recap(
        "Fly past the controls and around a spiral galaxy. The second flight crosses a star field. "
        "The full trip follows the same cutter through extraction and the Treasure Room.",
        [("Depth", "The closest tools sweep past you while distant lights barely shift."),
         ("Flight", "Use WASD to move, right drag to look and the wheel to travel toward the pointer."),
         ("Search", "The tools stay where you found them. Click a light to travel there."),
         ("Return", "Press Home or click the middle mouse button to return to the controls."),
         ("Trip", "The cutter visits Iovos 2 again, fights five scouts and brings eight crates home.")],
        dict(did="Rebuilt both destination views in three dimensions. Removed the fixed header, side columns and bottom bar.",
             why="Choose a destination while flying among the stars.",
             working="Both charts passed the flight test, including turning back to select a tool from behind.",
             not_working="Compressed distances. Bright stars can obscure small labels. Manual controls, sustained performance and Android untested.",
             next="Compare the galaxy and star views at the same moment in both trips."))
    _, player = gallery_players(out, 71)
    body = player("flight", record["flight"], 2, "Free flight · 12 seconds · Silent",
                  [(0, "Galaxies"), (6, "Star systems")])
    if "<video " in body:
        body += '<p><a href="media/r71-flight.mp4" download="Aquila-Star-Flight.mp4">Save the flythrough</a></p>'
    body += ("<h3>Full trip · From Xanen to the Treasure Room</h3>"
             "<p>Pause at Galaxies or Stars, then switch between Deep space and Previous.</p>")
    body += trip_player(out, record, 71, 70)
    body += ("<p>Both clips use the game camera on Windows. Automated orders guide the cutter. "
             "Short salvage and mining waits play at 5× and 10×. The green crate gave fourteen green copper and six gray copper.</p>")
    intro += decide.info_thread("aquila-unreal-r71-flight", "Watch the flight, then compare the two trips.",
                                body_html=body, short="Full trip and comparison")
    intro += decide.whats_next("aquila-unreal-r71-next", "Next planned pass covers the home base and ship fitting.",
                               short="Next pass")
    return page.entry(71, "Flying through galaxies and star systems", intro, when="2026-12-18 UTC")


def chart_polish(out):
    root = HERE.parents[1]
    report = json.loads((root / "Docs/Testing/native-chart-polish.json").read_bytes())
    recap = decide.recap(
        "The chart now shows which galaxies meet every limit. Step through the matches, then compare six planets and both waves. "
        "Open Aquila – Extraction in Windows Start. Choose PvE Extraction to try it.",
        [("Search", "Speed 70 and blast radius 50 found 495 galaxies. Raising every filter to 90 found none."),
         ("Travel", "Use the arrow keys to browse. Click the result name to center it. Enter starts the jump."),
         ("Survey", "Compare ore on the left. Pick a planet there or click the planet itself."),
         ("Danger", "Check the scouts, gunships, corvettes and frigates in each wave before risking a ship."),
         ("Return", "The upper links take you back to the same sector with your filters intact.")],
        dict(did="Improved galaxy search, sector navigation, planet surfaces and trip forecasts.",
             why="A bright star should tell you where to look. The survey should tell you what you risk.",
             working="Windows checks covered every galaxy, one full sector and all six planets in the selected system.",
             not_working="Manual controls, sustained performance and Android remain untested.",
             next="Home base and fitting are next in the playthrough."))
    views = [
        ("destination", "Planet forecast", "Aelen 4 yields three ore. A full mining delivery here can also bring three crates."),
        ("earlier", "Earlier view", "The previous playthrough at Iovos 2 showed one planet’s yield and the first wave."),
        ("finder", "Galaxies", "The gold marker tracks the selected result. Green bars show the traits you filtered."),
        ("systems", "Danger", "204 systems match danger five in this sector. The first two waves bring 13 and 14 ships."),
        ("survey", "Ore comparison", "Compare the six planets before picking one. Each texture wraps around a sphere."),
        ("empty", "No matches", "With no matches, the warp control disappears. Lower a minimum or clear the filters."),
    ]
    buttons, frames = [], []
    for i, (key, title, caption) in enumerate(views, 1):
        source = root / report["captures"][key]["file"]
        media = page.copy_media(source, out, name=f"r69-{key}.png") if source.is_file() else None
        buttons.append(f'<button type="button" data-chart-view="{i}" aria-pressed="{str(i == 1).lower()}">{title}</button>')
        view = page.figure(media, f"69.{i}", caption) if media else "<p>Local view missing.</p>"
        frames.append(f'<div data-chart-frame="{i}">{view}</div>')
    script = page.copy_media(HERE / "chart-views.js", out, name="r69-views.js")
    gallery = f"""<div id="charts69"><style>
        #charts69 .nav69{{display:flex;gap:.45rem;flex-wrap:wrap;margin:.5rem 0 .8rem}}
        #charts69 button{{border:1px solid #8c9bac91;background:transparent;color:inherit;font:inherit;font-size:.9rem;
            padding:.45rem .75rem;border-radius:.5rem;cursor:pointer}}
        #charts69 button[aria-pressed=true]{{background:#094c56;color:white;border-color:#31cdb9}}
        #charts69 button:focus-visible{{outline:2px solid #109784;outline-offset:2px}}
        #charts69 [hidden]{{display:none}}
        #charts69 figure{{margin:0}}
        #charts69 img{{width:100%;max-height:none}}
        </style><div class="nav69" role="group" aria-label="Chart views">{"".join(buttons)}</div>
        {"".join(frames)}</div><script src="{script}" defer></script>"""
    gallery += ("<p>The separate Star Atlas mode still shows patrols. Both modes use the new map in the latest Windows build.</p>"
                "<p>Packaged game views from isolated test profiles. Automated choices checked the controls at their positions in space.</p>")
    recap += decide.info_thread("aquila-unreal-r69-chart", "Compare the planet survey with the earlier view, then check the search and wave counts.",
                                body_html=gallery, short="See the new charts")
    recap += decide.whats_next("aquila-unreal-r69-next", "Next pass could show what each loadout change does to the docked ship.",
                               short="Shipyard and fitting")
    return page.entry(69, "Star charts · Choosing an extraction site", recap, when="2026-12-18 UTC")


def extraction_film(out):
    record = json.loads((HERE.parents[1] / "Docs/Testing/native-extraction-film.json").read_bytes())
    _, player = gallery_players(out, 68)
    clip = record["clip"]
    stops = dict(clip["stream"]["stops"])
    seconds = float(clip["stream"]["duration"])
    content = decide.recap(
        "Watch the cutter clear five scouts over Iovos 2. The crew salvages wrecks and jumps home before wave two. "
        "Follow the cargo into the Treasure Room.",
        [("Route", "Speed 70+ and blast radius 50+ lead to Xanen. Danger one narrows the star search."),
         ("Launch", "Seven supplies fit a cutter with room for ten crates."),
         ("Fight", "One fighter helps the cutter while miners and a salvage shuttle work."),
         ("Extraction", "The jump takes four seconds. Only cargo aboard gets home."),
         ("Reward", "Eight crates unlocked the corvette. One green crate opened in the Treasure Room.")],
        dict(did="Filmed one Windows trip from the galaxy map to the first open crate.",
             why="See the whole loop with the same ship and cargo.",
             working="The game saved the haul. Reopening cargo confirmed both the rewards and the remaining crates.",
             not_working="Silent recording. The route uses automated orders, so manual controls remain untested.",
             next="Use the chapter buttons to jump to any part of the run."))
    stops["hit"] = stops["combat"] + 210
    stops["awards"] = stops["reveal"] + 75
    chapters = [
        ("menu", "Start", "Open PvE Extraction with an empty hold."),
        ("filters", "Galaxy filters", "Raise speed to 70 and blast radius to 50. The closest matches glow gold."),
        ("galaxy", "Danger", "Choose danger one in Xanen. Look for a bright star."),
        ("planet", "Planet", "Iovos 2 has Xanen silk. Five scouts patrol the planet."),
        ("base", "Base", "Found a shipyard in this galaxy to get a cutter."),
        ("loadout", "Loadout", "All six bays filled. The cargo pod adds space for four crates."),
        ("combat", "Wave one", "The cutter holds position. Its fighter meets the scouts while the mining crew heads out."),
        ("hit", None, "The shuttle collects crates under fire. Watch the cargo count on the right."),
        ("salvage", "Salvage", "Two minutes before wave two. The shuttle brings back crates from the wrecks."),
        ("fast", None, "Salvage at 5× speed."),
        ("repairs", "Repairs", "Replace the fighter, recharge shields and reload. Each action costs 20 seconds."),
        ("extract", "Extract", "Leave before the gunship arrives. Collection stops when the four-second jump starts."),
        ("return", "Home", "Eight crates and six units of Xanen silk secured. The corvette is now available."),
        ("corvette", "Corvette", "Spend eight local supplies to build a corvette. The cutter stays docked."),
        ("treasure", "Treasure Room", "Five green crates and three gray crates arrived. Open a green one."),
        ("reveal", "Open crate", "One green crate reveals two resource stacks."),
        ("awards", None, "10 titanium and 12 water saved. Seven crates stay sealed."),
    ]
    marks = [(round(stops[key] / 30, 3), name) for key, name, _ in chapters if name]
    body = player("extraction", clip, 1, f"Iovos 2 · Windows · {seconds:.1f} seconds · Silent", marks)
    if "r68-extraction.mp4" in body:
        script = page.copy_media(HERE / "extraction-playback.js", out, name="r68-guide.js")
        lines = "".join(f'<span data-at="{stops[key] / 30:.3f}"{"" if key == "menu" else " hidden"}>{html.escape(text)}</span>'
                        for key, _, text in chapters)
        guide = f'<div data-extraction-guide>{lines}</div>'
        body = body.replace("</figcaption>", "</figcaption>" + guide)
        body += f"""<style>
            [data-extraction-guide]{{margin:.2rem 0;padding:.5rem .8rem;border-left:3px solid #14b8a6;background:#14b8a610}}
            .play29 button[aria-current=time]{{border-color:#14b8a6;background:#14b8a62b;font-weight:600}}
        </style><script src="{script}" defer></script>
        <p><a href="media/r68-extraction.mp4" download="Aquila-Extraction.mp4">Save the chaptered video</a></p>"""
    body += ("<p>Separate Windows profile. Scripted choices and camera moves. The game resolved the battle and rolled the loot. "
             "Short waits run at 5× for salvage and 10× for the final mining trip.</p>")
    content += decide.info_thread("aquila-unreal-r68-loop", "Watch one extraction from galaxy search to loot reveal.",
                                  body_html=body, short="Watch the run")
    content += decide.whats_next("aquila-unreal-r68-next", "Recording complete. No further run planned.", short="Playback ready")
    return page.entry(68, "PvE Extraction · One trip to Iovos 2", content, when="2026-12-18 UTC")


def native_extraction(out):
    root = HERE.parents[1]
    record = json.loads((root / "Docs/Testing/native-extraction.json").read_bytes())
    content = decide.recap(
        "Open Aquila – Extraction from Windows Start. Select PvE Extraction, then Starter route and Found base. "
        "Fit the cutter and launch. The first test crew escaped wave two with eight crates and five ore. "
        "That unlocked the corvette.",
        [("Bases", "Each galaxy has its own shipyard. Freight costs six supplies to move four over two trips or shifts."),
         ("Progress", "Build a cutter, corvette, frigate and research battleship. Each class needs more local recoveries."),
         ("Waves", "The system sets the danger. Miners work while the salvage shuttle races for wrecks."),
         ("Repairs", "Each break lasts two minutes. A repair spends one pack and advances the clock by 20 seconds."),
         ("Extraction", "Jump anytime. Survive four seconds to secure your cargo. A destroyed ship takes everything aboard with it.")],
        dict(did="Built a persistent Windows campaign with three shipyard levels and four ship classes.",
             why="Give every expedition a cost and every safe return a purpose.",
             working="Seven automated Windows checks passed, including ship loss, rebuilding, cargo, freight and the original patrols.",
             not_working="Manual controls, long sessions and Android remain untested. These trips have no battle replay yet.",
             next="Choose Starter route for an easy first planet. Or use the chart to choose your own."))
    stops = [
        ("port", "The cutter uses six bays. Its cargo pod raises capacity from six crates to ten."),
        ("combat", "Five scouts engage. Both recovery crews are already working."),
        ("service", "The fighter is down. Seven crates remain outside. Two minutes until the gunship arrives."),
        ("jump", "Eight crates aboard. Enemy ships can still hit the cutter until the jump finishes."),
        ("return", "The same cutter returns with five ore. Its eight crates unlock corvette construction."),
        ("loss", "A danger five system destroys the second base’s cutter. Dock work funds its replacement."),
    ]
    screens = []
    for i, (key, caption) in enumerate(stops, 1):
        source = root / record["captures"][key]["file"]
        if source.is_file():
            path = page.copy_media(source, out, name="r67-" + key + ".png")
            screens.append(page.figure(path, f"67.{i}", caption))
        else:
            screens.append("<p>This view is missing from this PC.</p>")
    body = ("<p>Save and exit suspends the trip. Only Extract now takes the cargo home.</p>"
            "<p>Reopening from the menu during a jump delivered the haul once. The Treasure Room received eight sealed crates.</p>"
            + "".join(screens) +
            "<p>These views come from a separate Windows test profile. The starter ship, prices and timing are first-pass choices.</p>")
    content += decide.info_thread("aquila-unreal-r67-flight", "See the cutter survive one trip and a second base lose its ship.",
                                  body_html=body, short="See the expedition")
    content += decide.whats_next("aquila-unreal-r67-next",
                                "The first playtest can judge whether another wave feels worth risking the ship.",
                                short="First playtest")
    return page.entry(67, "PvE Extraction · From home port to wave two", content, when="2026-12-18 UTC")


def wave_trial(out):
    script = page.copy_media(HERE / "waves.js", out, name="r66-waves.js")
    content = decide.recap(
        "System danger sets the first wave. Your ship stays as strong as you built it. "
        "Miners keep working while you fight. Wrecks add a second haul. "
        "Spend the break fixing damage, grabbing cargo or getting out.",
        [("First contact", "Five scouts guard the easiest planet. Six scouts and a gunship follow."),
         ("Warning", "The dock previews two waves. In orbit, you can see who comes next."),
         ("Break", "Two minutes buy four orders. Each repair leaves less time to gather wreckage."),
         ("Escape", "You can leave during combat. Survive the last hit to keep your cargo."),
         ("Shipyard", "Start small. Bring enough home to build a corvette, then a frigate, then a research battleship.")],
        dict(did="Added a playable wave trial with five danger levels.",
             why="You should know what you risk by staying another minute.",
             working="Fight, mine, salvage, repair fighters and hulls, leave early or build a larger ship.",
             not_working="This runs in the report. Windows still uses the earlier patrols.",
             next="Try leaving with 30 seconds left. Then stay and see what the gunship changes."))
    body = f"""<div id="waves66">This planning trial is archived. The current game has real-time waves.</div><script src="{script}" defer></script>
        <p>Use the starting cutter. Fight twice, then salvage three times. You have eight crates and 30 seconds left.</p>
        <p>Extract and you can build a corvette. Wait and fight once without repairs, and the ninth crate costs your ship.</p>
        <p>Spend those last 30 seconds on shields instead. Fight once, then fight and salvage. Extract with ten crates.</p>
        <p>Five thousand simulated trips checked escape forecasts during combat and repairs.</p>
        <p>Ship classes, timings, costs and damage are trial values. Each fight takes two orders here.</p>"""
    content += decide.info_thread("aquila-unreal-r66-waves", "See who arrives next and decide what to leave behind.",
                                  body_html=body, short="Play the waves")
    content += decide.whats_next("aquila-unreal-r66-next",
                                  "A first game test would pit one small ship against two waves above one planet.",
                                  short="First flight")
    return page.entry(66, "Planetary raids · One more wave", content, when="2026-12-18 UTC")


def extraction_trial(out):
    script = page.copy_media(HERE / "extraction.js", out, name="r65-extraction.js")
    recap = decide.recap(
        "Your ship is your loadout. Each galaxy needs its own home base. "
        "You choose one ship, pack supplies and decide when to leave. "
        "The shuttle gets loot aboard. Only getting the ship home secures it.",
        [("Home", "Your city, other ships and supplies left in port survive a failed trip."),
         ("Fit", "A cargo pod takes a bay that could carry repairs, ammunition or another fighter sortie."),
         ("Stay", "A second wreck can fill your hold and leave you without enough protection to get out."),
         ("Loss", "A destroyed ship takes everything aboard with it. Use a spare or build another ship."),
         ("Freight", "In this trial, shipping four supplies costs two extra and takes two days.")],
        dict(did="Built a playable planning trial here in the report.",
             why="Test whether one more haul feels worth risking a ship.",
             working="Try two galaxies, separate shipyards, supply runs, extraction, ship loss and rebuilding.",
             not_working="The Windows game still banks crates at shuttle docking. The trial leaves your saves untouched.",
             next="Launch with the starting loadout. Loot one wreck and check the escape forecast."))
    body = f"""<div id="excursion65">Archived planning trial. The current round has the playable version.</div><script src="{script}" defer></script>
        <p>Try the same trip twice. First, leave after one wreck. Next, take the second haul and check your escape.</p>
        <p>All numbers are proposals. Each turn represents an automatic encounter. The trial uses supplies to stand in for sealed cargo.</p>"""
    recap += decide.info_thread("aquila-unreal-r65-extraction", "Fit one research ship and try to bring it home.",
                                body_html=body, short="Play the trial")
    recap += decide.whats_next("aquila-unreal-r65-next",
                               "The first game change would keep the haul aboard until the carrier gets home.",
                               short="Extraction in Star Atlas")
    return page.entry(65, "PvE extraction · One ship out, one ship home", recap, when="2026-12-18 UTC")


def saved_session(out):
    recap = decide.recap(
        "The game code through Star Atlas reached the shared branch. "
        "Saved the design choices, test results and lessons. Game builds, artwork and recordings stayed on this PC.",
        [("Combat", "Included the fighter arena, weapons, flight changes and spectator cameras for fighters and carriers."),
         ("History", "Included compact battle records, Movie Night and the walkable Memory Room."),
         ("Loot", "Included the Treasure Room, world filters, mining, patrols and contested wrecks."),
         ("Checks", "All 12 Star Atlas round runs on Windows and 47 script tests passed."),
         ("Preserved", "Both journals, both simulator wins and the 159 earlier changes stayed intact.")],
        dict(did="Pushed the game work and saved the decisions behind it.",
             why="A fresh session can pick up from the tested build without repeating the investigation.",
             working="The remote branch matched the game commit.",
             not_working="One older ship guide still points to a missing download. Manual play, performance and Android remain untested.",
             next="Paused until Jake chooses the next task."))
    body = ("<p>Verified game commit <code>70e88250ea</code> on <code>origin/main</code>. "
            "Kept earlier edits separate, including the shared lessons file.</p>"
            "<p>New lessons cover camera framing, replay timing, floating controls and when salvage becomes cargo.</p>")
    recap += decide.info_thread("aquila-unreal-r64-save", "Saved the game work from rounds 43 through 63.",
                                body_html=body, short="Saved work")
    recap += decide.whats_next("aquila-unreal-r64-next", "Game closed. No new task started.", short="Paused")
    return page.entry(64, "Unreal session saved", recap, when="2026-12-18 UTC")


def star_atlas(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-star-atlas.json").read_bytes())
    _, player = gallery_players(out, 63)
    clip = data["clip"]
    stops = clip["stream"]["stops"]
    marks = [(0, "Universe")] + [
        (int(stops[key] / 30), title) for key, title in (
            ("galaxy", "Danger"), ("planet", "Choose a planet"), ("mine", "Mining"), ("fight", "Patrol"),
            ("salvage", "Defend the shuttle"), ("repair", "Theft"), ("clear", "Clear filters"))]
    seconds = float(clip["stream"]["duration"])
    recap = decide.recap(
        "Pick a galaxy for its weapons. Find a planet, mine ore and refit your carrier. "
        "Destroy a ship and its cargo stays in space. Send the shuttle and protect it. "
        "You can pull back for repairs, but rivals keep hauling crates away.",
        [("Map", "Explore 2,048 galaxies with 1,048,576 systems each. The game builds one sector at a time."),
         ("Filters", "Click a floating model to raise the minimum score. The closest matches shine gold."),
         ("Risk", "Danger runs from one scout to three allied carriers and an escort."),
         ("Salvage", "A fighter leaves one or two crates. A carrier leaves 28 to 44. Each trip carries up to four."),
         ("Save", "Delivered crates and used battle claims survive quitting. Open the crates in the Treasure Room.")],
        dict(did="Connected the map to planet travel, refits, combat and salvage.",
             why="A rich wreck gives you a reason to stay while more ships close in.",
             working="Windows tests confirmed mining, combat, deliveries, theft, retreat, return and saved crates.",
             not_working="Active wrecks, local ore and refits last one session. Manual play and Android remain untested.",
             next="Open Aquila – Star Atlas from Windows Start. Choose Star Atlas and try danger two."))
    body = player("atlas", clip, 1, f"Star Atlas · Windows · {seconds:.1f} seconds", marks)
    if "r63-atlas.mp4" in body:
        body += '<p><a href="media/r63-atlas.mp4" download="Aquila-Star-Atlas.mp4">Save a local copy</a></p>'
    body += """<p>Automated route with a live patrol fight. The test claims a second carrier wreck from a simulator duel before retreating.
        Five crates made it home. Rivals escaped with nine during repairs. Silent footage at game speed.</p>
        <table><thead><tr><th>Choice</th><th>What changes</th></tr></thead><tbody>
        <tr><td>Galaxy</td><td>Speed, blast radius, damage concentration, kinetic fire, explosive damage and shield strength.
        Click again for 50, 70, 90 or off.</td></tr>
        <tr><td>Planet</td><td>Mine three to five ore per trip. Richer worlds slow the shuttle.
        Three ore buys the local refit.</td></tr>
        <tr><td>Fight</td><td>Click space to move. Hunt closes on enemies. Defend holds position and targets nearby thieves first.</td></tr>
        <tr><td>Salvage</td><td>Gold marks wrecks. Green marks your shuttle. Destroy a fleeing thief to recover its haul.</td></tr>
        <tr><td>Retreat</td><td>Return once hull reaches 35. An empty wreck stays empty.</td></tr>
        <tr><td>Past battles</td><td>Claim a fighter or carrier loss once. Quitting costs you any crates still outside.</td></tr>
        </tbody></table>
        <p>Six local specialties share existing ship models. Orbit fights use separate combat rules and do not enter Ship History.
        Windows checks sampled the map. No long performance test.</p>"""
    recap += decide.info_thread("aquila-unreal-r63-tour", "Watch the first mining trip turn into a fight over wrecks.",
                                body_html=body, short="Star Atlas tour")
    recap += decide.whats_next("aquila-unreal-r63-next",
                               "Try the same route. Right drag looks around. Scroll to zoom. Home restores the view. Esc goes back.",
                               short="Fly the route")
    return page.entry(63, "Star Atlas · Defend the wrecks", recap, when="2026-12-18 UTC")


def treasure_reveal(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-treasure-reveal.json").read_bytes())
    _, player = gallery_players(out, 62)
    recap = decide.recap(
        "Walk through the controls. Open a chest and the panels slide apart. "
        "The latch turns, light spills out and each reward rises into view. The rarest floats above the others.",
        [("Controls", "The deck and shelves show through the blue projections."),
         ("Chest", "The lid snaps up and settles as sparks fly."),
         ("Shape", "Silica grows in crystal clusters. Copper forms a double helix. Water floats in a drop."),
         ("Color", "Each glow shows a grade. The label gives the material and exact amount."),
         ("Legendary", "This yellow chest gave 34 legendary copper and five lower grades.")],
        dict(did="Built six rotating reward models and recorded four openings.",
             why="Give the best find its own moment above the chest.",
             working="Windows checks crossed each control and matched the displayed rewards to inventory.",
             not_working="Manual controls and phone performance remain untested.",
             next="Jump to 16 seconds for the yellow chest."))
    body = player("reveal", data["clip"], 1, "Treasure Room · Four openings · 30.6 seconds", [
        (0, "Holograms"), (4, "Vale"), (10, "Rime"), (16, "Yellow chest"), (18, "Light burst"),
        (23, "Legendary"), (26, "Orange chest")
    ])
    if "r62-reveal.mp4" in body:
        body += '<p><a href="media/r62-reveal.mp4" download="Aquila-Treasure-Reveal.mp4">Save a local copy</a></p>'
    body += ("<p>Silent Windows footage from one automated visit. The camera follows the lid and rewards at game speed. "
             "The cut skips the shuttle trips and carrier battle.</p>")
    recap += decide.info_thread("aquila-unreal-r62-reveal", "Watch the new chest openings.",
                                body_html=body, short="Holograms and loot")
    recap += decide.whats_next("aquila-unreal-r62-next",
                               "Open Aquila – Treasure Room from Windows Start. Select a color and click the glowing chest.",
                               short="Try the room")
    return page.entry(62, "Treasure Room · Holograms and loot", recap, when="2026-12-18 UTC")


def treasure_film(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-treasure-film.json").read_bytes())
    _, player = gallery_players(out, 61)
    recap = decide.recap(
        "Watch four crates open in the Treasure Room. The wall reveals each stack as the lid lifts. "
        "Jump to 47 seconds for the yellow crate and all six rewards.",
        [("Vale", "The gray crate gives ten silica. Five buy the pressure suit."),
         ("Rime", "The blue crate holds nine nutrients, 11 water and 20 silica."),
         ("Salvage", "A carrier wreck brings in one crate of every color."),
         ("Open", "Yellow gives 125 units, including 34 legendary silica. Orange gives 91 units."),
         ("Stock", "The hold ends with 261 units and four sealed crates.")],
        dict(did="Recorded a silent, captioned walkthrough in the Windows game.",
             why="Show how the room works from the first shuttle trip through the final stock count.",
             working="The room kept the suit, supplies and unopened crates after leaving and returning.",
             not_working="This automated run leaves manual controls untested.",
             next="Use the chapter buttons to watch any part again."))
    body = player("treasure", data["clip"], 1, "Treasure Room · 70.5 seconds · Windows", [
        (0, "Enter"), (10, "Gray"), (15, "Suit"), (25, "Blue"), (31, "Carrier duel"),
        (37, "Salvage"), (43, "Six crates"), (47, "Legendary"), (56, "Orange"), (62, "Stock")
    ])
    if "r61-treasure.mp4" in body:
        body += '<p><a href="media/r61-treasure.mp4" download="Aquila-Treasure-Room.mp4">Save a local copy</a></p>'
    body += ("<p>Shuttle waits run at 3× for Vale, 4× for Rime and 5× for salvage. "
             "The video shows six seconds of combat. Crates open at normal speed.</p>")
    recap += decide.info_thread("aquila-unreal-r61-film", "Watch the Treasure Room walkthrough.",
                                body_html=body, short="Treasure Room video")
    recap += decide.whats_next("aquila-unreal-r61-next",
                               "Start at 43 seconds to see the full delivery before opening the two richest crates.",
                               short="Watch the haul")
    return page.entry(61, "Treasure Room walkthrough", recap, when="2026-12-18 UTC")


def treasure_room(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-treasure-room.json").read_bytes())
    media, _ = gallery_players(out, 60)
    recap = decide.recap(
        "Color guarantees one stack at that grade and one at every lower grade. "
        "You find out what each stack holds when the lid opens. A yellow crate reveals six stacks, ending with legendary.",
        [("Start", "Open Aquila – Treasure Room in Windows Start. Choose Treasure Room and send the shuttle to Vale."),
         ("Unseal", "Look at a switch and click or press F. Select a color and click the crate."),
         ("Explore", "Trade five units for a pressure suit. Rime has no air and yields richer crates."),
         ("Recover", "Finish a carrier duel in Combat Simulator. Send the shuttle to the wreck for all six colors."),
         ("Store", "Check Stock to see your resources. Esc leaves the room. Your cargo stays saved.")],
        dict(did="Built a walkable hold with two planet routes, timed salvage, sealed crates and saved supplies.",
             why="Give exploration and battle rewards a place on the ship.",
             working="Windows tests opened every color and checked that a wreck pays once.",
             not_working="Trips run on the dispatch panel. Surface visits, crew jobs and full ship inventories remain future work.",
             next="Suggested next job for the crew is taking iron from the hold to repair a damaged fighter."))

    def photo(key, index, caption):
        src = media(data["media"][key]["file"], f"r60-{key}.png")
        return page.figure(src, f"60.{index}", caption) if src else f"<p>{caption} unavailable on this PC.</p>"

    body = page.grid(photo("arrival", 1, "First visit · Pick a route on the left"),
                     photo("inbound", 2, "The shuttle returns from Vale"))
    body += page.grid(photo("sealed", 3, "A battleship wreck delivered one crate of every color"),
                      photo("opening", 4, "The lid lifts and the first grades appear"))
    body += page.grid(photo("jackpot", 5, "Yellow crate · Six separate rewards"),
                      photo("stock", 6, "Stored resources by grade"))
    body += """<p>Trial amounts for one stack at each grade. The same material can appear at different grades.</p>
        <table><thead><tr><th>Crate</th><th>Units at its own grade</th><th>Extra grades</th></tr></thead>
        <tbody><tr><td>Gray</td><td>10</td><td>None</td></tr>
        <tr><td>Green</td><td>11 to 15</td><td>Gray</td></tr>
        <tr><td>Blue</td><td>16 to 20</td><td>Gray through green</td></tr>
        <tr><td>Purple</td><td>21 to 25</td><td>Gray through blue</td></tr>
        <tr><td>Orange</td><td>26 to 30</td><td>Gray through purple</td></tr>
        <tr><td>Yellow</td><td>31 to 35 legendary</td><td>Gray through orange</td></tr></tbody></table>
        <p>Bonus gray stacks contain 6 to 10 units. Other bonus grades use the ranges above.</p>
        <p>Vale takes 9 seconds. Rime takes 12. Wreck recovery takes 15. Testing skipped part of each trip.</p>
        <p>One shared hold for this trial. Manual input, performance and Android remain untested.</p>"""
    recap += decide.info_thread("aquila-unreal-r60-cargo", "The Treasure Room is playable on Windows.",
                                body_html=body, short="First shipment")
    recap += decide.whats_next("aquila-unreal-r60-next",
                               "The wider plan covers star systems, food, water, ammunition and repairs. Add rooms when the crew needs them.",
                               short="Crew and exploration")
    return page.entry(60, "Treasure Room", recap, when="2026-12-17 UTC")


def enter_replay(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-enter-replay.json").read_bytes())
    media, _ = gallery_players(out, 59)
    recap = decide.recap(
        "Pick a saved battle in the Memory Room. Press E to step into it and E again to return. "
        "The battle keeps its place. Moving the camera adds no replay data.",
        [("Start", "Open Aquila – Memory Room from Windows Start and choose Memory Room."),
         ("Enter", "Select a saved fight. Press E or click Enter Replay on the right side of the desk."),
         ("Watch", "If paused, click Resume. Press 2 for Delta or 3 for Glacier."),
         ("Cameras", "Press P for cockpit or bridge, O for orbit or T for turret. M restores Movie Night."),
         ("Return", "Press E again or click Room. The wall picks up at the same moment.")],
        dict(did="Connected the wall to the full-screen replay cameras.",
             why="Look around without restarting the battle or saving extra data.",
             working="Windows tests kept the battle, pause state and speed in both directions. Both results matched.",
             not_working="Manual input, performance and Android remain untested.",
             next="Changing the outcome stays in the backlog."))

    def photo(key, index, caption):
        src = media(data["media"][key]["file"], f"r59-{key}.png")
        return page.figure(src, f"59.{index}", caption) if src else f"<p>{caption} unavailable on this PC.</p>"

    body = page.grid(photo("desk", 1, "Enter Replay on the right side of the desk"),
                     photo("inside-carrier", 2, "Glacier tracking Delta · Still paused"))
    body += page.grid(photo("returned", 3, "Back at the same desk with the same fight selected"),
                      photo("inside-fighter", 4, "Delta pilot view · Playing at quarter speed"))
    body += """<p>Automated checks switched views without skipping a tick. Both fights finished with their original results.</p>
        <p>On a first visit, let a new duel finish. Enter Replay becomes available when the battle saves.</p>"""
    recap += decide.info_thread("aquila-unreal-r59-enter", "A paused carrier fight and a moving fighter duel both passed.",
                                body_html=body, short="Windows checks")
    recap += decide.whats_next("aquila-unreal-r59-next",
                               "Spectator controls are ready. Alternate outcomes stay separate until requested.", short="Ready locally")
    return page.entry(59, "Enter Replay", recap, when="2026-12-17 UTC")


def replay_views():
    recap = decide.recap(
        "Aquila runs the battle again in 3D. You can move the camera and switch views for zero extra replay bytes. "
        "The Memory Room wall shows Movie Night. Ship History puts you inside the battle as a spectator.",
        [("Start", "From the main menu, open Ship History, select a ship and click Watch beside a battle."),
         ("Follow", "Press 2 for Delta or 3 for Glacier. Selecting a camera takes over from Movie Night."),
         ("Views", "Press P for cockpit or bridge, O for orbit, or T for a turret."),
         ("Move", "Carrier replays allow free camera movement. Fighter replays let you orbit and zoom around either fighter."),
         ("History", "Changing your view leaves the pilots, weapons and original result alone.")],
        dict(did="Checked how the wall and full-screen viewer run the same battle.",
             why="The game recreates the action from the saved starting setup.",
             working="Windows tests switched cameras during replays and verified the final results.",
             not_working="The wall has no direct switch to full-screen spectator control. You cannot change the historical fight.",
             next="Use Ship History for camera control. Press M to resume Movie Night."))
    body = """<p>During a carrier replay, press 1 for the exterior overview.
        Move with WASD. Rise with R and descend with F. Hold Shift for faster movement.</p>
        <p>During a fighter replay, follow either fighter before choosing a pilot, orbit or turret view.
        Drag to orbit and scroll to zoom.</p>
        <p>The game calculates each view as you watch. The archive stores no camera path or video frames.</p>"""
    recap += decide.info_thread("aquila-unreal-r58-cameras", "How to look around a saved battle.",
                                body_html=body, short="Spectator controls")
    recap += decide.whats_next("aquila-unreal-r58-next",
                               "Switching directly from the wall would need a new button. The replay already contains enough information.", short="From the wall")
    return page.entry(58, "Inside a replay", recap, when="2026-12-17 UTC")


def memory_room(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-memory-room.json").read_bytes())
    media, player = gallery_players(out, 57)
    recap = decide.recap(
        "The Memory Room sits next to the AI core. Pick a ship on the left and a battle on the right. "
        "Movie Night plays it on the center wall. You can walk around while it runs.",
        [("Start", "Open Aquila – Memory Room from Windows Start and choose Memory Room."),
         ("First visit", "Select Fighters or Carriers on the desk. Finish the duel to save your first battle."),
         ("Walk", "Use WASD. Look at a button or wall row and click or press F."),
         ("Watch", "Click Play or the center wall to start or pause. The desk also controls speed and restart."),
         ("Explore", "The doorway behind you leads to the AI core. N switches ships outside live fights. Esc exits.")],
        dict(did="Built a walkable archive on both ships. The walls and desk are the interface.",
             why="Revisit a favorite ship or watch its last fight from inside the ship.",
             working="Fighter and carrier replays matched their original outcomes. A player fits through the doorway.",
             not_working="Enter from the menu. No passage from an active duel. Manual input and Android remain untested.",
             next="Use the new shortcut for both old and new battles."))
    body = player("room", data["clip"], 1, "Memory Room · Two Windows test excerpts · 17 seconds · Silent",
                  [(0, "First fighter duel"), (5, "Saved carrier duel"), (9, "Turret"), (11, "Deck impact")])
    body += '<p><a href="media/r57-room.mp4" download="Aquila-Memory-Room.mp4">Save this preview for offline playback</a></p>'

    def photo(key, index, caption):
        src = media(data["media"][key]["file"], f"r57-{key}.png")
        return page.figure(src, f"57.{index}", caption) if src else f"<p>{caption} unavailable on this PC.</p>"

    body += page.grid(photo("arrival", 2, "First visit · Start a duel at the desk"),
                      photo("passage", 3, "Through the doorway · Existing AI core"))
    body += page.grid(photo("desk", 4, "Raised controls · Playback paused"),
                      photo("angle", 5, "Same battle from beside the desk"))
    body += page.grid(photo("final", 6, "Destroyed ships · Select a final battle"),
                      photo("log", 7, "Battle log · Opponent and result"))
    body += """<p>The ship filter cycles through all ships, carriers, fighters and destroyed hulls.
        Scroll with the wheel. Hold left Shift to jump 100 entries.</p>
        <p>The archive now groups new battles together. Existing individual replays stay in place.</p>
        <p>100,000 synthetic records used 35.2 MB across 256 files, split evenly between fighter and carrier duels.
        Windows allocated about 35.7 MB before file records and directory space.</p>
        <p>The scale test checked sizes, identity and order. Separate runs verified playback after restarting the game.</p>"""
    recap += decide.info_thread("aquila-unreal-r57-memory", "Watch a battle from the Memory Room.",
                                body_html=body, short="Inside the room")
    recap += decide.whats_next("aquila-unreal-r57-next",
                               "Available locally. Leave a first duel running until it finishes to keep its record.", short="Ready to visit")
    return page.entry(57, "Memory Room", recap, when="2026-12-17 UTC")


def replay_space():
    recap = decide.recap(
        "At ten battles per hour, 10,000 hours gives 100,000 replays. "
        "All carriers would take 59.3 MB of replay data. "
        "With separate files, allow 409.6 MB on this drive plus space for file names and records.",
        [("Fighters", "100,000 fighter duels hold 9.5 MB of replay data."),
         ("Even split", "50,000 fighter duels and 50,000 carrier duels hold 34.4 MB."),
         ("Carriers", "Both ships share one 593-byte replay for the tested carrier setup."),
         ("Full combat time", "At the tested pace, 10,000 hours of nonstop carrier battles would mean about 223,060 duels."),
         ("Duration", "Longer battles use the same space when their starting equipment stays the same.")],
        dict(did="Checked the sizes of three saved duels and the space Windows assigned to each.",
             why="Ten battles an hour includes time between fights at the tested pace.",
             working="Windows reported 96 bytes for the fighter file and 4,096 bytes for each carrier file.",
             not_working="The estimates exclude file records and directory space. No full archive was created.",
             next="Packing several replays together could bring disk use closer to the replay data size."))
    details = """<table><thead><tr><th>Battle mix</th><th>Battles</th><th>Replay data</th><th>File space before bookkeeping</th></tr></thead>
        <tbody><tr><td>All fighters</td><td>100,000</td><td>9.5 MB</td><td>9.6 MB</td></tr>
        <tr><td>Half of each</td><td>100,000</td><td>34.4 MB</td><td>209.6 MB</td></tr>
        <tr><td>All carriers</td><td>100,000</td><td>59.3 MB</td><td>409.6 MB</td></tr>
        <tr><td>10,000 hours of nonstop fighter duels</td><td>≈799,408</td><td>75.9 MB</td><td>76.7 MB</td></tr>
        <tr><td>10,000 hours of nonstop carrier duels</td><td>≈223,060</td><td>132.3 MB</td><td>913.7 MB</td></tr></tbody></table>
        <p>First three rows assume ten battles per hour. Last two use measured combat time with no breaks.</p>
        <p>The fighter duel lasted 45.03 seconds. The two carrier duels averaged 161.39 seconds.</p>
        <p>Multiply battles by 95 bytes for fighters or 593 bytes for carriers. One MB equals one million bytes.</p>
        <p>Actual disk use depends on the drive. File records can outweigh the smallest replays.</p>"""
    recap += decide.info_thread("aquila-unreal-r56-space", "Replay storage for 10,000 hours.",
                                body_html=details, short="Storage estimates")
    recap += decide.whats_next("aquila-unreal-r56-next",
                               "Estimate only. The game still saves one replay per battle.", short="Current format")
    return page.entry(56, "Disk space for 10,000 hours", recap, when="2026-12-17 UTC")


def movie_night(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-movie-night.json").read_bytes())
    media, player = gallery_players(out, 55)
    recap = decide.recap(
        "Yes. Pick a ship in Ship History and watch any saved battle, including its last. "
        "Movie Night follows the action live or during a replay. Press M to take over.",
        [("Start", "Open Aquila – Movie Night from Windows Start."),
         ("Live", "Choose Combat Simulator or Fighter Arena. Press M for Movie Night and H to hide controls."),
         ("History", "Finish a battle, return to the menu and choose Ship History."),
         ("Survivors", "Next duel carries the winning ship forward. Its replacement opponent gets a separate history."),
         ("Final battle", "Select a destroyed ship and choose Watch beside its last fight.")],
        dict(did="Added automatic cameras and tiny battle replays.",
             why="Revisit a favorite ship and watch the fight from a different angle.",
             working="Three battles matched their original results again after restarting Aquila.",
             not_working="Earlier fights, campaign battles and midfight changes to equipment or engine power are outside this version.",
             next="Switch cameras anytime or let Movie Night follow the action."))
    marks = []
    seen = set()
    for line in data["take"]["cuts"]:
        at, _, reason, *_ = line.split(" | ")
        if float(at) < 29 and reason not in seen:
            marks.append((float(at), reason.removeprefix("reason ")))
            seen.add(reason)
    body = player("movie", data["clip"], 1, "Movie Night · Live carrier duel · 30 seconds · Silent · Normal speed", marks)
    body += """<p>The camera watches for firing turrets, close passes, incoming rounds and breakups. No preset shot times.</p>
        <p><a href="media/r55-movie.mp4" download="MovieNight.mp4">Save this preview for offline playback</a></p>"""
    def still(key, number, caption):
        src = media(data["media"][key]["file"], f"r55-{key}.png")
        return page.figure(src, f"55.{number}", caption) if src else f"<p>{caption} unavailable on this PC.</p>"
    body += page.grid(still("ships", 2, "Ship History · Five ships in three battles"),
                      still("survivor", 3, "Glacier Tongue · Both victories"))
    body += page.grid(still("battles", 4, "Delta Tree · Final battle"),
                      still("replay", 5, "Read-only replay · Return to History anytime"))
    body += page.grid(still("arena", 6, "Fighter Arena · Automatic view"),
                      still("carriers", 7, "Combat Simulator · View from a firing turret"))
    body += """<p>One fighter battle took 95 bytes. Each carrier battle took 593 bytes. Both ships share one file.</p>
        <p>Aquila saves the starting setup and runs combat again. It checks the result when playback ends.</p>
        <p>Duration takes four bytes. A separate file test stored one hour. The longest fight tested lasted about 161 seconds.</p>
        <p>Playback needs compatible combat rules. Manual controls, performance and Android remain untested.</p>"""
    recap += decide.info_thread("aquila-unreal-r55-history", "Watch Movie Night choose the shots during a live battle.",
                                body_html=body, short="Ship History")
    recap += decide.whats_next("aquila-unreal-r55-next",
                               "Local Aquila tests have standing approval. No repeat permission needed.", short="Testing approved")
    return page.entry(55, "Ship History and Movie Night", recap, when="2026-12-17 UTC")


def carrier_movie(out, turn):
    movie = json.loads((HERE.parents[1] / "Docs/Testing/native-carrier-cameras-video.json").read_bytes())
    _, player = gallery_players(out, 53)
    return player("carriers", movie["clip"], 1, "One live duel · 32 seconds · 1080p · Silent · Timed views",
                  [(0, "Delta orbit"), (5, "Delta turret"), (10, "Delta bridge"), (14, "Glacier orbit"),
                   (19, "Glacier turret"), (24, "Glacier bridge"), (28, "Follow fighter")], label_turn=turn)


def carrier_replay(out):
    recap = decide.recap(
        "The original carrier battle is back. The local server had stopped. The recording stayed intact.",
        [("Start", "Follow Delta from outside."),
         ("5 seconds", "Watch Delta aim, then move to the bridge at 10 seconds."),
         ("14 seconds", "Switch to Glacier."),
         ("19 seconds", "Ride Glacier’s turret, then visit its bridge at 24 seconds."),
         ("28 seconds", "Track a fighter from Glacier.")],
        dict(did="Restarted the local report server.",
             why="The video link had stopped working.",
             working="The file matches the original recording. All 960 frames decoded through the link.",
             not_working="The link needs the local server running.",
             next="Use the saved file for offline playback."))
    body = carrier_movie(out, 54)
    if (out / "media/r53-carriers.mp4").is_file():
        body += '<p><a href="media/r53-carriers.mp4" download="CarrierCameras.mp4">Save video for offline playback</a></p>'
    recap += decide.info_thread("aquila-unreal-r54-replay", "Play the original carrier battle here.",
                                body_html=body, short="Carrier replay")
    recap += decide.whats_next("aquila-unreal-r54-next", "Game tests stay paused until you request another run.",
                               short="Paused")
    return page.entry(54, "Carrier battle replay", recap, when="2026-12-17 UTC")


def carrier_cameras(out):
    root = HERE.parents[1]
    data = json.loads((root / "Docs/Testing/native-carrier-cameras.json").read_bytes())
    media, _ = gallery_players(out, 53)

    def still(key, number, caption):
        src = media(data["media"][key]["file"], f"r53-{key}.png")
        if not src:
            return f"<p>{html.escape(caption)} unavailable on this PC.</p>"
        return page.figure(src, f"53.{number}", caption)

    recap = decide.recap(
        "Follow either carrier, visit its bridge or ride a turret. Press L to track the action. "
        "Orbit can follow the enemy carrier or one of its fighters.",
        [
            ("Follow", "Press 2 for Delta, 3 for Glacier or 1 for both. Close the intercom first."),
            ("Bridge", "Press P to board. Look around with the mouse. N switches ships. Tab returns outside."),
            ("Orbit", "Press O, then L to track. Scroll to zoom or drag to release."),
            ("Turrets", "T moves to the next turret. Shift and T goes back. L follows its aim."),
            ("Targets", "Press Y while tracking in orbit to switch between the carrier and its fighters in open space."),
        ],
        dict(did="Added camera controls for both large ships in Combat Simulator.",
             why="Watch a single exchange from the deck, a turret or outside the ship.",
             working="Both carriers tracked live fighters. Tests cycled all 60 fitted positions on each ship.",
             not_working="Shield edges look angular up close. Manual input, performance and Android remain untested.",
             next="Open Aquila Combat Simulator – Cameras from Windows Start."))
    body = carrier_movie(out, 53)
    body += """<p>The video hides the controls. The green corners in the stills identify the selected opponent.</p>
        <p>Press H to hide or restore the panels and marker.</p>
        <p>Open Duel panel for the full controls. Pause and speed stay available in the smaller panel.</p>"""
    body += page.grid(still("deltaOrbit", 2, "Delta Tree · Tracking Glacier"), still("glacierOrbit", 3, "Glacier Tongue · Tracking Delta"))
    body += page.grid(still("deltaTurret", 4, "Delta · Turret view"), still("glacierTurret", 5, "Glacier · Turret view"))
    body += page.grid(still("deltaBridge", 6, "Delta · Command deck"), still("glacierBridge", 7, "Glacier · Command deck"))
    body += page.grid(still("deltaFighter", 8, "Delta · Watching a Glacier fighter"), still("glacierFighter", 9, "Glacier · Watching a Delta fighter"))
    body += """<p>Four final Windows runs passed. The tests checked bridge returns, camera alignment, the fighter arena and escort flights.</p>
        <p>Separate checks simulated losing a fighter and disabling or removing a turret after the live views.</p>"""
    recap += decide.info_thread("aquila-unreal-r53-cameras", "Watch both carriers trade fire from seven views.",
                                body_html=body, short="Carrier cameras")
    recap += decide.whats_next("aquila-unreal-r53-next", "Aquila is closed. Further tests wait for your direction.",
                               short="Paused")
    return page.entry(53, "Watch the battle from either carrier", recap, when="2026-12-14 UTC")


def fighter_tracking(out):
    root = HERE.parents[1]
    data = json.loads((root / "Docs/Testing/native-fighter-tracking.json").read_bytes())
    movie = json.loads((root / "Docs/Testing/native-fighter-tracking-video.json").read_bytes())
    media, player = gallery_players(out, 52)

    def still(key, number, caption):
        src = media(data["media"][key]["file"], f"r52-{key}.png")
        if not src:
            return f"<p>{html.escape(caption)} unavailable on this PC.</p>"
        return page.figure(src, f"52.{number}", caption)

    recap = decide.recap(
        "Press L in third person or on a turret to follow its target. "
        "Press L again to release. The pilot seat keeps mouse look.",
        [
            ("Orbit", "Both fighters stay in view through a close pass."),
            ("Zoom", "Scroll while locked. Drag to take back the camera."),
            ("Turret", "The camera follows the selected turret and marks its current target."),
            ("Contact lost", "The marker clears when the turret turns away. A disabled turret drops the lock."),
            ("Next target", "Tab cycles distinct targets when more than one is available."),
        ],
        dict(did="Added optional tracking to both fighters and their fitted turrets.",
             why="Spectators can follow an opponent while their own fighter turns or drifts past it.",
             working="Five Windows runs passed. The recorded combat events matched the previous build.",
             not_working="Only one opponent flies in the arena. The multiple target check used test data.",
             next="Open Aquila Fighter Arena – Tracking in Windows Start."))
    body = player("track", movie["clip"], 1, "One live duel · 25 seconds · 1080p · Silent · Controls hidden",
                  [(0, "Follow Delta"), (6, "Left turret"), (9, "Follow Glacier"),
                   (16, "Front turret"), (21, "Right turret")])
    body += """<p>Choose Follow Delta or Follow Glacier. Click Track target in Orbit or Track aim on a turret.</p>
        <p>The green corners show the selected opponent. Hide the controls with H to watch without the marker.</p>"""
    body += page.grid(still("trackOrbit", 2, "Following Delta · Glacier marked"), still("trackPass", 3, "Delta · Close pass"))
    body += page.grid(still("trackTurret", 4, "Delta · Left wing camera"), still("trackGlacier", 5, "Following Glacier · Delta marked"))
    body += """<p>When several turrets watch the same opponent, it appears once.</p>
        <p>Manual controls, performance and Android remain untested.</p>"""
    recap += decide.info_thread("aquila-unreal-r52-track", "Watch tracking from each fighter and three turrets.",
                                body_html=body, short="Target tracking")
    recap += decide.whats_next("aquila-unreal-r52-next", "Aquila is closed. Further tests wait for your direction.",
                               short="Paused")
    return page.entry(52, "Keep the opponent in view", recap, when="2026-12-14 UTC")


def fighter_cameras(out):
    root = HERE.parents[1]
    data = json.loads((root / "Docs/Testing/native-fighter-cameras.json").read_bytes())
    movie = json.loads((root / "Docs/Testing/native-fighter-cameras-video.json").read_bytes())
    media, player = gallery_players(out, 51)

    def still(key, number, caption):
        src = media(data["media"][key]["file"], f"r51-{key}.png")
        if not src:
            return f"<p>{html.escape(caption)} unavailable on this PC.</p>"
        return page.figure(src, f"51.{number}", caption)

    recap = decide.recap(
        "Follow Delta or Glacier. Look around from the seat, circle the fighter or watch a turret fire. "
        "The pilots keep flying. You can pause the duel and move the camera.",
        [
            ("Pilot", "Drag to look around. Press P to face forward."),
            ("Orbit", "Drag to rotate. Scroll from 36 metres to 3 kilometres."),
            ("Delta", "Watch from the left or right wing."),
            ("Glacier", "Watch from the front or rear turret."),
            ("Belly", "Fit a belly turret in Equipment to add its camera."),
        ],
        dict(did="Added three camera modes to both fighters.",
             why="The old follow buttons offered two fixed angles.",
             working="Five Windows runs passed. The same duel ended at 58.942 seconds.",
             not_working="Manual input, performance and Android remain untested.",
             next="Open Aquila Fighter Arena – Spectator in Windows Start."))
    body = player("views", movie["clip"], 1, "One live duel · Timed camera changes · 29 seconds · Silent · 1080p",
                  [(0, "Delta pilot"), (3, "Orbit"), (8, "Left wing"), (12, "Glacier pilot"),
                   (17, "Front turret"), (21, "Right wing"), (25, "Pull in")])
    body += """<h3>Choose your seat</h3>
        <table><thead><tr><th>Control</th><th>View</th></tr></thead>
        <tbody><tr><td>1 · 2 · 3</td><td>Both · Delta · Glacier</td></tr>
        <tr><td>P</td><td>Pilot seat or face forward again</td></tr>
        <tr><td>O</td><td>Orbit or reset behind the fighter</td></tr>
        <tr><td>H</td><td>Hide or restore the score and controls</td></tr>
        <tr><td>T</td><td>Cycle fitted turrets, including disabled ones</td></tr>
        <tr><td>Above · Below</td><td>Return to the original angles</td></tr></tbody></table>"""
    body += page.grid(still("deltaPilot", 2, "Delta · Pilot seat"), still("glacierPilot", 3, "Glacier · Pilot seat"))
    body += page.grid(still("glance", 4, "Glacier · Looking right"), still("orbit", 5, "Glacier · Orbit"))
    body += page.grid(still("wingView", 6, "Delta · Left turret firing"), still("rearView", 7, "Glacier · Rear turret"))
    body += page.grid(still("bellyView", 8, "Delta · Optional belly turret"), still("disabledView", 9, "Delta · Right turret offline"))
    body += """<p>A disabled turret stops tracking. Its camera stays with the damaged mount until breakup.</p>
        <p>Replay resets the view. Both original wins, both campaign journals and earlier arena builds remain intact.</p>"""
    recap += decide.info_thread("aquila-unreal-r51-views", "Watch the cameras switch during the same fight.",
                                body_html=body, short="Spectator cameras")
    recap += decide.whats_next("aquila-unreal-r51-next", "Aquila is closed. Further tests wait for your direction.",
                               short="Paused")
    return page.entry(51, "Watch from either fighter", recap, when="2026-12-14 UTC")


def fighter_momentum(out):
    root = HERE.parents[1]
    data = json.loads((root / "Docs/Testing/native-fighter-momentum.json").read_bytes())
    movie = json.loads((root / "Docs/Testing/native-fighter-momentum-video.json").read_bytes())
    media, player = gallery_players(out, 50)

    def still(key, number, caption):
        src = media(data["media"][key]["file"], f"r50-{key}.png")
        if not src:
            return f"<p>{html.escape(caption)} unavailable on this PC.</p>"
        return page.figure(src, f"50.{number}", caption)

    recap = decide.recap(
        "The fighters coast past each other, turn while drifting, then thrust back from different heights. "
        "The turrets fired 70 shots in 58.942 seconds. The earlier duel had 26 in 68.225 seconds.",
        [
            ("Speed", "Both fighters enter the first pass at roughly twice their earlier speed."),
            ("Momentum", "Watch their noses turn while the ships still drift apart."),
            ("Height", "Delta and Glacier trade the high side during the fight."),
            ("Shields", "Ripples spread farther and last 1.35 seconds."),
            ("Hull", "Glowing cracks cool into dark marks that stay until the fighter breaks up or the duel restarts."),
        ],
        dict(did="Added all six changes in a separate Windows arena.",
             why="The old steering forced tight loops and slowed each fighter through turns.",
             working="Both starts passed. Replay clears the damage and restores the fitted turrets.",
             not_working="The arena assumes sideways thrust. Fuel, gravity and pilot limits remain outside this test.",
             next="Open Aquila Fighter Arena – Momentum in Windows Start. The previous builds remain available."))
    body = player("fight", movie["clip"], 1, "Full duel · 61 seconds · Normal speed · 1080p · Silent",
                  [(0, "Opening"), (2, "Coast"), (10, "Vertical pass"), (23, "First turret loss"), (56, "Finish")])
    body += """<h3>Same standard equipment, new flight and damage rules</h3>
        <table><thead><tr><th>Both fighters</th><th>Earlier duel</th><th>New duel</th></tr></thead>
        <tbody><tr><td>Time to finish</td><td>68.225 seconds</td><td>58.942 seconds</td></tr>
        <tr><td>Turret hits / shots</td><td>20 / 26</td><td>65 / 70</td></tr>
        <tr><td>All hits / shots</td><td>52 / 72</td><td>167 / 192</td></tr></tbody></table>
        <p>I gave Pulse turrets more range, shorter waits and twice the ammunition.
        I reduced damage per hit so each exchange could last longer.</p>
        <p>85 hits touched shields, 39 reached armor and 53 reached hull. One hit can damage more than one layer.</p>"""
    body += page.grid(still("pass", 2, "First pass · Both ships coasting"),
                      still("vertical", 3, "Glacier climbs above Delta during the next exchange"))
    body += page.grid(still("contact", 4, "Shield contact · Glacier"),
                      still("scar", 5, "Delta · Glowing crack left of the cockpit · Five seconds after the first breach"))
    body += """<p>The standard start went to Glacier. Swapping starts gave Delta the win.
        Maximum defenses with belly missiles ran out the clock both ways. Balance remains open.</p>
        <p>Automated Windows checks only. No manual controls, performance measurements or Android test.</p>"""
    recap += decide.info_thread("aquila-unreal-r50-duel", "Watch the new passes and sustained fire.",
                                body_html=body, short="Flight and damage")
    recap += decide.whats_next("aquila-unreal-r50-next", "Aquila is closed. Further tests wait for your direction.",
                               short="Paused")
    return page.entry(50, "Momentum in the fighter arena", recap, when="2026-12-14 UTC")


def fighter_flight_review(out):
    root = HERE.parents[1]
    estimate = json.loads((root / "Docs/Testing/native-fighter-flight-review.json").read_bytes())
    recap = decide.recap(
        "Yes, the turrets fired. The tight loops come from how the game steers. "
        "A spacecraft can turn its nose while coasting along its old path. "
        "Here both pilots slow down in turns and keep coming back toward the middle.",
        [
            ("Speed", "Two ships moving fast together can look almost still to each other."),
            ("Camera", "The view follows their midpoint and zooms out when they separate. That hides speed."),
            ("Turrets", "The four turrets fired 26 shots and scored 20 hits in 68.225 seconds."),
            ("Damage", "Glacier lost its front turret at 13.4 seconds. Delta lost its right turret at 15.4 seconds."),
            ("Bursts", "Nine hits landed by 1.8 seconds. Several flashes overlap in the same spot."),
        ],
        dict(did="Checked the recording, the matching Windows scores and the steering rules.",
             why="The ships keep circling, and long stretches look quiet.",
             working="The remaining turret on each fighter kept shooting.",
             not_working="The game sets their speed and direction directly. It skips the thrust needed to make those turns.",
             next="I’d try coasting through wider passes and letting the pilots turn independently of their travel direction."))
    body = """<h3>Why the turns look so tight</h3>
        <p>The game steers both pilots back toward center. One stays above the middle plane and one below.
        Each slows down as it turns harder. Both spend over half the fight at their turn limits by my estimate.</p>
        <p>In space, turning the nose alone leaves a ship coasting. Bending its path takes a force.
        A tighter curve at the same speed takes more sideways acceleration.
        <a href="https://science.nasa.gov/learn/basics-of-space-flight/chapter11-2/">NASA on pointing a spacecraft</a>
        · <a href="https://www.grc.nasa.gov/www/k-12/rocket/TRCRocket/rocket_principles.html">NASA on changing course</a></p>"""
    tracks = []
    for side, color, name in [(0, "#ffcd71", "Delta"), (1, "#7de6ff", "Glacier")]:
        points = [(316 + pair[side][0], 278 - pair[side][1]) for pair in estimate["positions"]]
        line = " ".join(f"{x},{y}" for x, y in points)
        tracks.append(f'<g stroke="{color}" fill="{color}"><polyline points="{line}" stroke-width="3.5" '
                      'stroke-linejoin="round" fill="none"/>')
        for second, label, dx, dy in [(0, name, -12 if side == 0 else -55, 33 if side == 0 else -20),
                                       (6, "6 s", 14 if side == 0 else -47, 5),
                                       (12, "12 s", 14, -8 if side == 0 else 6)]:
            x, y = points[second * 4]
            tracks.append(f'<circle cx="{x}" cy="{y}" r="6" stroke-width="3" fill="#101e2a"/>'
                          f'<text x="{x+dx}" y="{y+dy}" stroke="none">{label}</text>')
        tracks.append('</g>')
    body += """<figure><svg viewBox="0 0 632 375" style="width:100%;max-height:420px;font:600 18px system-ui"
        role="img" aria-label="First twelve seconds from above. The fighters pass twice at different heights.">
        <rect width="632" height="375" rx="12" fill="#101e2a"/>
        <path d="M316 265v26M303 278h26" stroke="#a0b7c8" stroke-width="2"/>""" + "".join(tracks) + """
        </svg><figcaption>First 12 seconds from above · Estimated paths from the flight rules.
        The cross marks arena center. The paths cross at different heights.</figcaption></figure>
        <h3>Why the shooting comes in bursts</h3>
        <p>Estimated time within turret range was about 57 of 68 seconds.
        Each turret still needs a clear angle and waits at least 2.4 seconds between shots.
        The forward guns also stop firing through close passes.</p>
        <table><thead><tr><th>Source</th><th>Delta hits / shots</th><th>Glacier hits / shots</th><th>Combined</th></tr></thead>
        <tbody><tr><td>Turrets</td><td>7 / 13</td><td>13 / 13</td><td>20 / 26</td></tr>
        <tr><td>Forward guns</td><td>18 / 30</td><td>8 / 10</td><td>26 / 40</td></tr>
        <tr><td>Missiles</td><td>4 / 4</td><td>2 / 2</td><td>6 / 6</td></tr>
        <tr><td>All</td><td>29 / 47</td><td>23 / 25</td><td>52 / 72</td></tr></tbody></table>
        <p>The matching Windows test counts contacts. It gives no separate total for shield, armor or hull hits.
        The blue burst lasts 0.56 seconds. The orange hull burst lasts 0.84 seconds.</p>"""
    media, _ = gallery_players(out, 48)
    tests = json.loads((root / "Docs/Testing/native-fighter-effects.json").read_bytes())
    scores = []
    for key, number, caption in [("contact", 1, "At 1.8 seconds · Five hits by Delta and four by Glacier"),
                                  ("breakup", 2, "Finish · 29 hits by Delta and 23 by Glacier")]:
        src = media(tests["media"][key]["file"], f"r48-{key}.png")
        scores.append(page.figure(src, f"49.{number}", caption) if src else "<p>Score unavailable on this PC.</p>")
    body += page.grid(*scores)
    recap += decide.info_thread("aquila-unreal-r49-motion", "The pilots turn like aircraft. All four turrets fired.",
                                body_html=body, short="Flight paths and hit counts")
    recap += decide.whats_next("aquila-unreal-r49-next", "Review only. No changes to the game. Aquila stays closed.",
                               short="Paused")
    return page.entry(49, "Why the fighters circle and the shots look sparse", recap, when="2026-12-14 UTC")


def fighter_effects(out):
    root = HERE.parents[1]
    tests = json.loads((root / "Docs/Testing/native-fighter-effects.json").read_bytes())
    movie = json.loads((root / "Docs/Testing/native-fighter-effects-video.json").read_bytes())
    media, player = gallery_players(out, 48)

    def still(key, number, caption):
        src = media(tests["media"][key]["file"], f"r48-{key}.png")
        if not src:
            return f"<p>{html.escape(caption)} unavailable on this PC.</p>"
        return page.figure(src, f"48.{number}", caption)

    recap = decide.recap(
        "Watch two gold shots leave Delta’s wings. Glacier answers in blue. "
        "Both shields flare on contact. Later hits knock out one turret on each fighter.",
        [
            ("Opening", "Longer flashes and trails make each turret shot easier to follow."),
            ("Protection", "A hit must get through shields and armor to knock out a nearby turret."),
            ("Glacier", "Front turret offline at 13.4 seconds. Rear turret keeps firing."),
            ("Delta", "Right turret offline at 15.4 seconds. Left turret keeps firing."),
            ("Restart", "Replay restores both fighters and all their turrets."),
        ],
        dict(did="Brought the big ships’ shield bursts, sparks and breakup explosions to the fighters.",
             why="The old flashes lasted only a few frames.",
             working="Windows checks covered both wings, front, rear and both belly mounts.",
             not_working="Manual controls, performance and Android remain untested.",
             next="Use the slow replays below to see the opening and both turret losses."))
    body = player("fight", movie["clip"], 1, "Delta Tree vs. Glacier Tongue · Continuous Windows capture · 1080p · Silent", [])
    if "<video " in body:
        script = page.copy_media(HERE / "effects.js", out, name="r48-effects.js")
        body = body.replace('<div class="play29"></div>', """<div data-effects>
            <strong data-cue>Watch both gold wing flashes on the left.</strong>
            <div class="play29">
            <button type="button" data-at="0">Full fight</button>
            <button type="button" data-at="1.2" data-until="2.3">First shots · ¼ speed</button>
            <button type="button" data-at="12.9" data-until="14.2">Glacier · ¼ speed</button>
            <button type="button" data-at="14.9" data-until="16.2">Delta · ¼ speed</button>
            <button type="button" data-at="66">Finish</button></div></div>""")
        body += f'<script src="{script}" defer></script>'
    body += page.grid(still("wings", 2, "Delta · Two wing turrets firing together"),
                      still("contact", 3, "Glacier · Blue shield burst"))
    body += page.grid(still("offline", 4, "Glacier · Front turret offline after a hull hit"),
                      still("breakup", 5, "Final exchange · Both fighters lost a turret before the finish"))
    body += "<p>Open <strong>Aquila Fighter Arena – Effects</strong> in Windows Start. The two earlier copies remain available.</p>"
    recap += decide.info_thread("aquila-unreal-r48-fight", "Watch the new fighter effects in a full duel.",
                                body_html=body, short="Watch the fight")
    recap += decide.whats_next("aquila-unreal-r48-next", "Testing complete. Aquila stays closed until you choose another check.",
                               short="Paused")
    return page.entry(48, "Fighter turrets and shield impacts", recap, when="2026-12-14 UTC")


def fighter_volley(out):
    recap = decide.recap(
        "Yes. The turrets wait until the other fighter comes within 310 meters. "
        "Each flash lasts only 0.12 seconds. The wide view makes the short shots easy to miss.",
        [
            ("Range", "The forward gun can start firing earlier, at 362 meters."),
            ("Turns", "Each turret also needs a clear angle and time to face the other fighter."),
            ("Timing", "Each Pulse turret waits at least 2.4 seconds between shots."),
            ("Visibility", "Turret streaks are half as long as forward gun streaks and use the same team color."),
            ("Replay", "At 1.47 seconds, two amber streaks leave Delta’s wings. Glacier answers in blue."),
        ],
        dict(did="Checked the existing footage against the arena rules and the matching Windows test.",
             why="The shots blend together at normal speed.",
             working="All four turrets fired. Delta’s pair fired 17 times and Glacier’s pair fired 16 times.",
             not_working="The flash fades in three or four video frames.",
             next="Replay the opening at quarter speed. It stops on the marked frame."))
    clip = "media/r46-duel.mp4"
    body = ""
    if (out / clip).is_file():
        script = page.copy_media(HERE / "volley.js", out, name="r47-volley.js")
        body = """<style>
        #volley47 .view47 {position:relative;aspect-ratio:16/9;background:#000;overflow:hidden}
        #volley47 video {display:block;width:100%;height:100%;max-height:none;margin:0;object-fit:contain}
        #volley47 .marks47 {position:absolute;inset:0;pointer-events:none;container-type:inline-size}
        #volley47 .marks47 span {position:absolute;transform:translate(-50%,-50%);color:#ffca69}
        #volley47 .marks47 .ice47 {color:#80e8ff}
        #volley47 .ring47 {width:3.8%;height:4.6%;border:1.5px solid currentColor;border-radius:50%}
        #volley47 .tag47 {font:600 clamp(10px,2.3cqw,18px)/1.15 system-ui;white-space:nowrap}
        #volley47 .tag47::after {content:"";position:absolute;left:50%;top:130%;height:4cqw;border-left:1px solid currentColor}
        </style>"""
        body += f"""<figure id="volley47"><div class="view47">
            <video src="{clip}" controls muted playsinline preload="metadata"></video>
            <div class="marks47" aria-hidden="true" hidden>
                <span class="tag47" style="left:27.6%;top:28%">Delta · Both wings</span>
                <span class="ring47" style="left:27.6%;top:41.2%"></span>
                <span class="ring47" style="left:26.9%;top:46.4%"></span>
                <span class="tag47 ice47" style="left:68%;top:41.2%">Glacier · Front</span>
                <span class="ring47 ice47" style="left:68%;top:54.45%"></span>
            </div></div>
            <figcaption><span class="code">47.1</span>Two amber wing shots on the left. One blue turret shot on the right.</figcaption>
            <div class="play29"><button class="freeze47" type="button">Freeze at 1.47 s</button>
            <button class="slow47" type="button">Replay at ¼ speed</button>
            <button class="full47" type="button">Full duel</button></div></figure>
            <script src="{script}" defer></script>"""
    else:
        body = "<p>The local replay is unavailable on this PC.</p>"
    body += """<p>The Windows test used the same build, equipment and starting positions as the recording.</p>
        <table><thead><tr><th>Fighter</th><th>Turret shots</th><th>Turret hits</th></tr></thead>
        <tbody><tr><td>Delta Tree</td><td>8 left and 9 right</td><td>11</td></tr>
        <tr><td>Glacier Tongue</td><td>8 front and 8 rear</td><td>16</td></tr></tbody></table>"""
    recap += decide.info_thread("aquila-unreal-r47-volley", "Range matters. The turrets did fire.",
                                body_html=body, short="Where to look")
    recap += decide.whats_next("aquila-unreal-r47-next", "Aquila stays closed. No game changes.",
                               short="Replay only")
    return page.entry(47, "Spot the turret shots", recap, when="2026-12-14 UTC")


def fighter_duel_video(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-fighter-duel-video.json").read_bytes())
    _, player = gallery_players(out, 46)
    recap = decide.recap(
        "Watch Delta Tree and Glacier Tongue fight from the opening pass to the finish.",
        [
            ("Delta Tree", "Gold trim and a turret on each wing."),
            ("Glacier Tongue", "Blue trim and turrets at the front and rear."),
            ("Equipment", "Standard pair with armor and two Pulse turrets each."),
            ("View", "Both fighters share the screen without controls or path dots."),
            ("Playback", "52 seconds of silent Windows gameplay at normal speed."),
        ],
        dict(did="Recorded one complete fight in the upgraded arena.",
             why="You wanted to see the fighters in action.",
             working="Both pilots fly and fight on their own.",
             not_working="No audio or score display in this recording.",
             next="Play from the start or jump to the last exchange."))
    body = player("duel", data["clip"], 1, "Delta Tree vs. Glacier Tongue · 1080p · 30 frames per second",
                  [(0, "Start"), (3, "First pass"), (46, "Final exchange")])
    recap += decide.info_thread("aquila-unreal-r46-duel", "Watch the upgraded fighters duel.", body_html=body, short="Full fight")
    recap += decide.whats_next("aquila-unreal-r46-next", "The replay is ready. Aquila is closed.", short="Local replay")
    return page.entry(46, "Delta Tree vs. Glacier Tongue", recap, when="2026-12-14 UTC")


def fighter_upgrades(out):
    root = HERE.parents[1]
    data = json.loads((root / "Docs/Testing/native-fighter-equipment.json").read_bytes())

    def show(key, number, caption):
        source = root / data["media"][key]["file"]
        name = f"r45-{key}.png"
        if source.is_file():
            src = page.copy_media(source, out, name=name)
        elif (out / "media" / name).is_file():
            src = "media/" + name
        else:
            return f"<p>{html.escape(caption)} unavailable on this PC.</p>"
        return page.figure(src, f"45.{number}", caption)

    recap = decide.recap(
        "Open Aquila Fighter Arena – Upgrades in Windows Start. Choose Equipment to change either fighter. "
        "Delta carries two wing turrets. Glacier has one forward and one aft. Both keep their forward gun.",
        [
            ("Turrets", "The automatic turrets track the other fighter independently."),
            ("Belly", "Fit an optional third turret. Follow that fighter and choose Below."),
            ("Missiles", "Echo turrets share the pilot’s four missiles."),
            ("Defense", "Damage passes through shield, armor and hull. Only the shield recharges."),
            ("Engines", "Short glows follow acceleration. Show paths brings back the dots."),
        ],
        dict(did="Added separate equipment choices for each fighter in a new Windows copy.",
             why="You wanted to try different turrets and defenses in the fighter duel.",
             working="Both original starts still give the same winners and times.",
             not_working="No human click test, performance measurements or Android run. Balance remains open.",
             next="Choose Original pair or Standard pair to compare them from the same start."))
    body = show("equipment", 1, "Equipment pauses the duel · Example with both belly slots fitted")
    body += """<p>Click a choice to cycle. <strong>Start duel</strong> restarts with the new choices.
        <strong>Cancel</strong> keeps the current fight. Replay and Swap starts keep the equipment.
        Returning to the main menu clears it.</p>"""
    body += page.grid(show("delta", 2, "Delta Tree · One turret per wing · Glacier crossing underneath"),
                      show("glacier", 3, "Glacier Tongue · Front and rear turrets"))
    body += show("belly", 4, "Below Delta · Optional Echo turret")
    body += """<p>I chose two Pulse turrets and eight armor points per fighter for the standard duel.
        Each Pulse turret has 18 shots. The pilot keeps 120 rounds.</p>
        <table><thead><tr><th>Points</th><th>Original pair</th><th>Standard pair</th><th>Upgraded</th></tr></thead>
        <tbody><tr><td>Shield</td><td>12</td><td>12</td><td>18</td></tr>
        <tr><td>Armor</td><td>0</td><td>8</td><td>16</td></tr>
        <tr><td>Hull</td><td>20</td><td>20</td><td>30</td></tr></tbody></table>"""
    body += page.grid(show("pass", 5, "First pass"), show("result", 6, "Standard duel · Final score"))
    body += """<h3>Windows results</h3>
        <table><thead><tr><th>Equipment</th><th>First start</th><th>Swapped start</th></tr></thead>
        <tbody><tr><td>Original pair</td><td>Delta · 68.225 s</td><td>Glacier · 45.758 s</td></tr>
        <tr><td>Standard pair</td><td>Delta · 50.650 s</td><td>Glacier · 45.592 s</td></tr>
        <tr><td>Maximum defenses and belly missiles</td><td>Draw · 90 seconds</td><td>Draw · 90 seconds</td></tr></tbody></table>
        <p>All four standard turrets fired in both starts.
        Swapping starts also swaps flight patterns. Two starts cannot settle balance.</p>
        <p>Windows checks used game actions directly. Both campaign journals and both original simulator wins stayed unchanged.</p>"""
    recap += decide.info_thread("aquila-unreal-r45-equipment", "The upgraded fighters run in a separate Windows arena.",
                                body_html=body, short="Equipment and results")
    recap += decide.whats_next("aquila-unreal-r45-next",
        "The original arena remains available. Carrier battles and permanent upgrades stay separate from this test.",
        short="Arena only")
    return page.entry(45, "Fighter upgrades", recap, when="2026-12-14 UTC")


def fighter_fittings(out):
    recap = decide.recap(
        "The dots show where each pilot flew. Both fighters already have a forward gun, four guided seekers, shields and hull. "
        "Your proposal adds small automatic turrets, armor and upgrades.",
        [
            ("Dots", "Follow either pilot to hide both paths."),
            ("Exhaust", "Real exhaust spreads in space and can glow."),
            ("Delta Tree", "One proposed turret on each wing."),
            ("Glacier Tongue", "One proposed turret up front and one at the rear."),
            ("Both", "Keep the forward gun and leave room for an optional belly turret."),
        ],
        dict(did="Checked the fight and both fighters’ current equipment.",
             why="The path markers look like exhaust.",
             working="Both pilots fire automatically. Shields recharge and protect the hull.",
             not_working="Neither fighter has independent turrets, separate armor or equipment upgrades yet.",
             next="Keep today’s duel for comparison if we test the proposed changes."))
    body = """<p>In <strong>Both</strong>, amber dots trace Delta’s turns. Blue dots trace Glacier’s.
        <strong>Follow Delta</strong> and <strong>Follow Glacier</strong> hide the dots.</p>"""
    # Round 43 has already copied the same frame into this report.
    frame = "media/r43-exchange.png"
    if (out / frame).is_file():
        body += page.figure(frame, "44.1", "Dots behind each fighter mark its path. The long streaks ahead are shots.")
    else:
        body += "<p>The first exchange is unavailable on this PC.</p>"
    body += """<p>Real exhaust <a href="https://ntrs.nasa.gov/citations/20220006025">spreads into a vacuum</a>.
        Some engines produce a <a href="https://www.jpl.nasa.gov/images/pia23879-ring-of-firepower/">visible plasma glow</a>.
        A short glow near each engine would look more natural than a dotted trail.</p>
        <h3>In the arena today</h3>
        <p>Each pilot fires one forward gun with 120 rounds. Shots alternate between two ports near the nose.
        Each fighter also carries four guided Echo seekers. Those are the game’s missiles.</p>
        <p>Each fighter has 12 rechargeable shield points and 20 hull points.
        Damage that gets through the shield goes straight to the hull.</p>
        <h3>Proposed additions</h3>
        <table><thead><tr><th>Fighter</th><th>Small automatic turrets</th><th>Optional third turret</th></tr></thead>
        <tbody><tr><td>Delta Tree</td><td>One on each wing</td><td>Under the belly</td></tr>
        <tr><td>Glacier Tongue</td><td>One forward and one aft</td><td>Under the belly</td></tr></tbody></table>
        <p>Keep the pilot’s forward gun. Let the turrets track enemy fighters independently.
        Offer different turret types, including a missile option.</p>
        <p>Give fighters upgrade choices like the big ships. Armor would protect the hull after shields fall.</p>"""
    recap += decide.info_thread("aquila-unreal-r44-layout", "The dots are flight paths.", body_html=body, short="Paths and equipment")
    recap += decide.whats_next("aquila-unreal-r44-next",
        "The arena stays unchanged. A future comparison could test the two main turrets before adding belly turrets.",
        short="Proposed test")
    return page.entry(44, "Fighter trails and turret layouts", recap, when="2026-12-14 UTC")


def fighter_arena(out):
    root = HERE.parents[1]
    data = json.loads((root / "Docs/Testing/native-fighter-arena.json").read_bytes())

    def show(key, number, title):
        item = data["media"][key]
        source = root / item["file"]
        filename = "r43-" + key + source.suffix
        if source.is_file():
            src = page.copy_media(source, out, name=filename)
        elif (out / "media" / filename).is_file():
            src = "media/" + filename
        else:
            return f"<p>{html.escape(title)} unavailable on this PC.</p>"
        return page.figure(src, f"43.{number}", title)

    recap = decide.recap(
        "Open Aquila Fighter Arena from Windows Start. Delta and Glacier fight alone. Swap starts to trade flight patterns.",
        [
            ("Arena", "One fighter each. No carriers or replacements."),
            ("Watch", "Follow either pilot or keep both fighters in view."),
            ("Replay", "Repeat the same opening or swap starts."),
            ("Result", "Delta won first. Glacier won after the swap."),
            ("Saves", "Both real journals and both original wins stayed unchanged."),
        ],
        dict(did="Added a fighter duel to a separate Windows copy.",
             why="You wanted to watch fighters take each other on without big ships.",
             working="Both pilots turn, fire, miss and take damage. The last shots can change the result.",
             not_working="Two starts cannot settle balance. Manual controls and Android remain untested.",
             next="Watch the first pass at quarter speed or replay from the other start."))
    body = """<p>In Windows Start, open <strong>Aquila Fighter Arena</strong>.
        This copy also has a <strong>Fighter Arena</strong> button in its main menu and carrier duel.
        Switching arenas ends the current unsaved fight.</p>"""
    body += show("fight", 1, "Full first fight · 70 seconds · Silent · Normal speed")
    body += """<p>Amber dots follow Delta. Blue dots follow Glacier. The overview keeps both fighters in frame.</p>
        <table><thead><tr><th>Start</th><th>Winner</th><th>Time</th><th>Delta hits / shots</th><th>Glacier hits / shots</th></tr></thead>
        <tbody><tr><td>Original</td><td>Delta</td><td>68.225 s</td><td>22 / 34</td><td>10 / 12</td></tr>
        <tr><td>Swapped</td><td>Glacier</td><td>45.758 s</td><td>8 / 12</td><td>17 / 24</td></tr></tbody></table>
        <p>Both winners flew the tighter turns. Starting position and flight pattern changed together.
        Replays matched at 24 and 120 frames per second.</p>"""
    body += page.grid(show("exchange", 2, "First shots · Amber for Delta and blue for Glacier"),
                      show("pass", 3, "First pass · Both shields down to 46%"))
    body += page.grid(show("delta", 4, "Follow Delta"), show("glacier", 5, "Follow Glacier"))
    body += page.grid(show("menu", 6, "Main menu"), show("carrier", 7, "Carrier duel"))
    body += """<p>Pause freezes combat. Speed switches between normal and quarter speed.
        The Windows checks used game actions directly. Nobody tested mouse clicks or measured performance.</p>"""
    recap += decide.info_thread("aquila-unreal-r43-arena", "Fighter Arena runs on Windows.", body_html=body, short="Fighter duel")
    recap += decide.whats_next("aquila-unreal-r43-next",
        "The arena stays available for replay. Battleships and mixed target selection remain out of this test.",
        short="Fighters only")
    return page.entry(43, "Delta against Glacier", recap, when="2026-12-14 UTC")


def fighter_handoff(out):
    root = HERE.parents[1]
    saved = json.loads((root / "Docs/Testing/native-fighter-publication.json").read_bytes())
    proof = json.loads((root / "Docs/Testing/native-fighter-movie.json").read_bytes())
    prompt = (root / "Docs/Handoffs/PROMPT_2026-12-13_fighters.txt").read_text(encoding="utf-8")
    recap = decide.recap(
        "Both fighter designs and carrier shops are saved. The next session starts paused.",
        [
            ("Source", "The remote branch contains the changes for both carriers."),
            ("Tests", "All 47 local tests passed. I also checked the saved results from 28 Windows runs."),
            ("Saves", "Both original wins and both real journals match their earlier copies."),
            ("Local files", "Both games, the art and all recordings stayed on this PC."),
            ("Next session", "The restart prompt keeps the game closed until you choose what to check."),
        ],
        dict(did="Saved the fighter work, test results and restart prompt.",
             why="The next session needs the approved designs and the remaining visual issues.",
             working="Both fighters launched, returned for repairs and flew again.",
             not_working="Older damaged models still appear during repairs. The camera briefly loses each fighter on return.",
             next="Wait for your choice before resuming."))
    _, player = gallery_players(out, 41)
    body = player("Both", proof["clips"]["Both"], 1, "Both fighters · 40 seconds",
                  [(0, "Delta Tree"), (10, "Return"), (12, "Repair"), (20, "Glacier Tongue"),
                   (30, "Return"), (32, "Repair")], label_turn=42)
    body += f"""<p>The wings change at 15 and 35 seconds. <a href="#h41">Round 41 has both full flights.</a></p>
        <table><thead><tr><th>Check</th><th>Result</th></tr></thead><tbody>
        <tr><td>Source</td><td>Verified <code>{saved['commit'][:10]}</code> on <code>origin/main</code>.
        The commit covers {saved['pathCount']} files. All 159 earlier changes stayed separate.</td></tr>
        <tr><td>Remaining checks</td><td>Manual controls, performance and Android remain untested.
        A link in the ship guide still points to a missing download.</td></tr>
        </tbody></table><h3>Restart prompt</h3><pre>{html.escape(prompt)}</pre>"""
    recap += decide.info_thread(
        "aquila-unreal-r42-saved", "Saved the fighter review and checked both flights.",
        body_html=body, short="Session handoff", follows="aquila-unreal-r41-flight")
    recap += decide.whats_next(
        "aquila-unreal-r42-next", "Paused. Repairs, the return camera and the faint outline on Glacier remain open.",
        short="Waiting for Jake", follows="aquila-unreal-r41-next")
    return page.entry(42, "Fighter review saved", recap, when="2026-12-14 UTC")


def fighter_movie(out):
    proof = json.loads((HERE.parents[1] / "Docs/Testing/native-fighter-movie.json").read_bytes())
    _, player = gallery_players(out, 41)
    result = decide.recap(
        "Watch both fighters leave the hangar, fly back for repairs and launch again. "
        "The 40-second cut shows both carriers. Both full runs follow.",
        [
            ("Delta Tree", "First in the highlights, with gold trim and honeycomb wings."),
            ("Glacier Tongue", "Starts at 20 seconds, with blue stripes and curved wings."),
            ("Repairs", "The damaged fighter uses older parts until repairs finish."),
            ("Camera", "The camera briefly loses each fighter on the way back."),
            ("Recording", "Silent Windows gameplay with the normal shield effects and the interface hidden."),
        ],
        {
            "did": "Recorded both fighters in the playable Windows copy.",
            "why": "You wanted to see how they look in motion.",
            "working": "Both surviving fighters returned, finished repairs and flew again.",
            "not_working": "The shape changes when the game switches from older damaged parts to the refined hull.",
            "next": "Both full runs are below. No decision due.",
        })
    body = player("Both", proof["clips"]["Both"], 1, "Both fighters · 40 seconds · Highlights",
                  [(0, "Delta Tree"), (10, "Return"), (12, "Repair"), (20, "Glacier Tongue"),
                   (30, "Return"), (32, "Repair")])
    body += """<p>Look at the wings near 15 and 35 seconds.
        The game swaps the older damaged parts for the new hull when repairs finish.</p>
        <h3>Full runs</h3>
        <p>These are the two uncut flights from the Windows simulator.
        The exercise scripts the damage and runs open space travel at five times normal speed.
        Launches, landings and repairs run at normal speed.</p>
        <p>Around 22 seconds, the camera loses both fighters briefly.
        Delta’s carrier fills the view. Glacier’s camera shows stars until the repair deck appears.</p>"""
    for number, (side, carrier) in enumerate((("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")), 2):
        clip = proof["clips"][side]
        marks = proof["runs"][side]["positions"]
        body += player(side, clip, number, carrier + " · Full run",
                       [(3, "Launch"), (10, "Flight"), (marks["saved"] // 30 - 4, "Return"),
                        (marks["repair"] // 30, "Repair"), (marks["rearm"] // 30 - 2, "Hull change"),
                        (marks["second"] // 30, "Fly again")])
    body += """<p>Silent 1080p video at 30 frames per second. The game interface stays hidden.
        Both carriers used separate simulator saves. I left both playable copies and your saves untouched.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r41-flight", "Play the 40-second cut for both fighters, or watch either full run below.",
        short="Watch both flights", body_html=body, follows="aquila-unreal-r40-result")
    result += decide.whats_next(
        "aquila-unreal-r41-next", "Paused after recording. No design changes.",
        short="Playback ready", follows="aquila-unreal-r40-next")
    return page.entry(41, "Watch both fighters fly", result, when="2026-12-14 UTC")


def fighter_player(out):
    root = HERE.parents[1]
    proof = json.loads((root / "Docs/Testing/native-fighter-player.json").read_bytes())
    media, _ = gallery_players(out, 40)
    names = {"Delta": "Delta Tree", "Glacier": "Glacier Tongue"}
    result = decide.recap(
        "Both refined fighters are playable in a separate Windows copy. Your earlier game and saves stayed intact. "
        "I spotted a faint blue outline around Glacier’s engines in flight.",
        [
            ("Play", "Each carrier has its own launcher and keeps its own progress."),
            ("Shop", "Both crews reached the counter, followed delivery and walked back."),
            ("Pilots", "Both pilots show through the glass after delivery."),
            ("Flight", "Each replacement flew alongside the survivor in the next duel."),
            ("Open issue", "The shield still follows the old hull shape."),
        ],
        {
            "did": "Built the new Windows copy and tested both carriers.",
            "why": "You wanted the reviewed fighters in a playable copy without replacing your current game.",
            "working": "Both ships finished delivery and launched. Reloading preserved the saved results.",
            "not_working": "Some trim still shimmers. Glacier shows a faint second outline in flight.",
            "next": "Compare the same flight with the shield visible and hidden.",
        })

    def pair(start, locations, caption):
        figures = []
        for offset, (side, label) in enumerate(names.items()):
            number = start + offset
            photo = media(locations(side), f"r40-view-{number}.png")
            figures.append(page.figure(photo, f"40.{number}", f"{label} · {caption}", look=number == 2)
                           if photo else f"<p>{label} · Local image unavailable.</p>")
        return page.grid(*figures)

    def flight(side, shot):
        run = 1 if shot == "launch" else 0
        return Path(proof["hangars"][side][run]["folder"]) / "frames" / (shot + ".png")

    def delivery(side):
        return Path(proof["playerWalks"][side]["folder"]) / "frames/crossing.png"

    def pilot(side):
        return Path(proof["tests"][side]["Immediate"]["folder"]) / "first/frames/pilot.png"

    body = """<p><strong>Play either carrier</strong></p>
        <p>Press <kbd>Windows</kbd> + <kbd>R</kbd>, paste one line and press <kbd>Enter</kbd>.</p>
        <table><thead><tr><th>Carrier</th><th>Windows launcher</th></tr></thead><tbody>"""
    for side, label in names.items():
        launcher = next(row["file"] for row in proof["localLaunchers"] if Path(row["file"]).stem == side)
        body += f"<tr><th>{label}</th><td><code>{html.escape(str(root / launcher))}</code></td></tr>"
    body += """</tbody></table>
        <p>The walk starts automatically. Press <kbd>B</kbd> at the counter for a fighter.
        After delivery, hold <kbd>Z</kbd> near the cockpit to see the pilot.
        Release to pull back. Press <kbd>R</kbd> to walk back.</p>
        <p>Each carrier starts from a copy of its own win. Returning keeps your progress.</p>
        <h3>First flight</h3><p>Look below Glacier’s engines and along the wing tips.
        The shield uses the earlier hull at 108% size. Some space around the fighter is intentional.
        These views alone cannot tell how much of the outline comes from the shield.</p>"""
    body += pair(1, lambda side: flight(side, "first"), "In flight")
    body += "<h3>Shop to hangar</h3>" + pair(3, delivery, "Crossing the doorway")
    body += pair(5, pilot, "Pilot aboard")
    body += """<details><summary>Restart and launch checks</summary>
        <p>Separate hangar test. Each carrier recovered one fighter.
        The same fighter launched again after I closed and reopened the game.</p>"""
    body += pair(7, lambda side: flight(side, "launch"), "Second launch")
    body += """<table><thead><tr><th>Carrier</th><th>Delivery time</th><th>Walk there and back</th><th>Clear camera frames</th></tr></thead><tbody>"""
    for side, label in names.items():
        seconds = proof["tests"][side]["Immediate"]["runs"]["first"]["wallSeconds"]
        walk = proof["playerWalks"][side]
        body += (f'<tr><th>{label}</th><td>{seconds:.3f} seconds</td><td>{walk["metres"]:.2f} m</td>'
                 f'<td>{walk["cameraFrames"]}</td></tr>')
    body += """</tbody></table>
        <p>Both orders used the normal game clock. Both cameras cleared the doorway and returned to eye level.</p>
        <p>All 28 automated Windows runs passed on this PC.
        All 22 comparable saves matched the earlier game.
        All 28 gallery views were closer to the reviewed fighters than to the older models.</p>
        <p>No simulated keys or clicks. Manual controls and Android remain untested.</p></details>"""
    result += decide.question(
        "aquila-unreal-r40-outline", "Should I record both fighters in flight with the shield glow visible and hidden?",
        [("compare", "Compare both flights (my recommendation)"), ("pause", "Pause here")],
        short="Play the new copy and inspect both flights", anchors_html=body,
        why="Matching camera angles would help isolate the outline. Only a separate test copy would change.",
        follows="aquila-unreal-r39-player")
    result += decide.info_thread(
        "aquila-unreal-r40-result", "Both refined fighters flew in the new Windows copy.",
        short="What changed", follows="aquila-unreal-r39-result",
        body_html="""<p>The game uses the same fighter surfaces and cockpit glass you reviewed.
            Both cockpit views show the seated pilot. The earlier build, original wins and campaign saves stayed intact.</p>
            <p>Fine gold trim and cockpit edges can still shimmer. The door frame briefly hides some wall lettering.</p>""")
    result += decide.whats_next(
        "aquila-unreal-r40-next", "Waiting for your choice. Both playable copies stay unchanged.",
        short="Possible flight comparison", follows="aquila-unreal-r39-next")
    return page.entry(40, "Both refined fighters are playable on Windows", result, when="2026-12-14 UTC")


def fighter_finish(out):
    proof = json.loads((HERE.parents[1] / "Docs/Testing/native-fighter-finish.json").read_bytes())
    media, player = gallery_players(out, 39)
    result = decide.recap(
        "Both fighters have smoother panel lines. The triangular patches in Delta’s glass are gone from the pilot view. "
        "I’d keep these versions for the next playable Windows build.",
        [
            ("Delta Tree", "A warmer canopy and softer honeycomb bring Delta closer to its painting."),
            ("Glacier Tongue", "The hatch outline stays continuous as the blue wing turns toward the hangar."),
            ("Pilots", "Both flight suits stay visible through the glass."),
            ("Assembly", "Both hulls stayed visible when the three sections became one."),
            ("Scope", "Only the test copy changed. Your current player still has the older fighters."),
        ],
        dict(did="Mapped the thin lines onto each surface and changed how the glass draws.",
             why="Raised lines broke into dots as the camera moved. The glass showed faint triangles.",
             working="The wing markings look steadier and both seated pilots stay clear.",
             not_working="Fine gold trim still shimmers in places. Manual controls and Android remain untested.",
             next="I recommend a new playable Windows build alongside the current one."))

    body = """<style>
    .pair39 {margin:1em 0}
    .pair39 summary {padding:.55em 0;cursor:pointer;font-weight:600}
    .pair39 label {display:inline-flex;align-items:center;gap:8px;cursor:pointer;margin:.35em 0;
        padding:.38em .7em;border:1px solid var(--line);border-radius:7px}
    .pair39 label input {width:17px;height:17px;accent-color:var(--accent)}
    .pair39 figure {margin:.35em 0}
    .pair39 figure img {display:block;width:100%;aspect-ratio:16/9;object-fit:contain}
    .pair39:not(:has(input:checked)) .earlier39,.pair39:has(input:checked) .revised39 {display:none}
    </style><p>Windows simulator · Two silent deliveries · 49 seconds each.
    Jump to 14 seconds for the panels or 44 seconds for the pilot.</p>"""
    marks = [(0, "Assembly"), (8, "Wings join"), (14, "Panels"), (22, "Turn"),
             (26, "Delivered"), (44, "Pilot"), (48, "Wide view")]
    number = 2
    checks = ""
    for idx, (side, label) in enumerate((("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")), 1):
        row = proof["carriers"][side]

        def photo(key, caption, item=row, prefix=side):
            nonlocal number
            number += 1
            src = media(item["images"][key]["file"], f"r39-{prefix}-{key}.png")
            if not src:
                return f"<p>{caption} · Local image unavailable.</p>"
            return page.figure(src, f"39.{number}", caption)

        body += f"<h3>{label}</h3>"
        body += player(side, row["clip"], idx, label + " · Refined fighter", marks)
        trim = "Wing honeycomb" if side == "Delta" else "Blue wing stripe"
        for key, title in (("finish", trim), ("turn", "Panel lines during the turn"), ("pilot", "Glass and pilot")):
            body += (f'<details class="pair39"><summary>{title} · Compare the same frame</summary>'
                     f'<label><input type="checkbox" aria-label="{label} · {title} · Show earlier version">Show earlier version</label>')
            body += '<div class="revised39">' + photo("after-" + key, label + " · Revised") + '</div>'
            body += '<div class="earlier39">' + photo("before-" + key, label + " · Earlier trial") + '</div></details>'

        checks += f"<details><summary>{label} · Assembly and delivery</summary>"
        if side == "Delta":
            checks += "<p>The first pass still left dots along the engine cover. I softened that seam across the adjacent panels.</p>"
            checks += photo("first-turn", "Delta Tree · First pass before the last seam correction")
        checks += page.grid(photo("assembly", "Separate sections"), photo("docked", "Fighter in its berth"))
        checks += page.grid(photo("pieces", "Last frame with three sections"),
                            photo("whole", "Next frame with the complete fighter")) + "</details>"

    result += decide.question(
        "aquila-unreal-r39-player", "Should I put these fighters in a new playable Windows build and keep your current build intact?",
        [("player", "Build and test a new copy (my recommendation)"),
         ("refine", "Refine the fighters further"), ("hold", "Pause here")],
        short="Watch both fighters", anchors_html=body,
        why="Both deliveries look cleaner. A separate copy would let you try both fighters while keeping your current game intact.",
        follows="aquila-unreal-r38-finish")

    tests = """<p>Each video has 1,477 frames at 30 fixed steps per game second.
        The automatic camera holds the pilot view for four seconds. Playback speed does not measure game performance.</p>
        <p>Both runs use the same camera and graphics settings as the earlier comparison.
        Only the outer face of the glass draws now. I also changed its tint and surface finish.</p>
        <p>Unreal first imported duplicate textures. Sharing the markings across materials left two textures for Delta and one for Glacier.
        The hulls also use fewer triangles, excluding pilots.</p>
        <table><thead><tr><th>Fighter</th><th>Earlier trial</th><th>Revised</th><th>Real delivery time</th></tr></thead><tbody>"""
    for side, label in (("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")):
        item = proof["carriers"][side]
        count = item["kit"]["meshes"]["FighterHull"]["unrealLOD0"]
        elapsed = item["tests"]["Immediatec"]["orderWallSeconds"]
        tests += (f'<tr><th>{label}</th><td>{item["formerHullLOD0"]:,}</td>'
                  f'<td>{count:,}</td><td>{elapsed:.3f} seconds</td></tr>')
    tests += """</tbody></table>
        <p>Eight final Windows runs passed. Both early and late visits worked.
        Each order took 26 game seconds and produced the same save as before.
        Both original wins and both journals stayed intact.</p>
        <p>The doorway briefly hides most of the assembly label on the wall. No room changes this round.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r39-result", "Both deliveries used the same camera and game clock as the earlier trial.",
        short="Assembly, timing and texture checks", body_html=tests + checks, follows="aquila-unreal-r38-result")
    result += decide.whats_next(
        "aquila-unreal-r39-next", "Waiting for your choice before making a playable build. The current game is untouched.",
        short="Local review", follows="aquila-unreal-r38-next")
    return page.entry(39, "Revised fighter panels and cockpit glass", result, when="2026-12-13 UTC")


def fighter_delivery(out):
    proof = json.loads((HERE.parents[1] / "Docs/Testing/native-fighter-deliveries.json").read_bytes())
    media, player = gallery_players(out, 38)
    result = decide.recap(
        "Both rebuilt fighters stayed visible through assembly and delivery. Both pilots showed through the glass. "
        "I’d keep the shapes and fix the dotted panel lines before installing either fighter.",
        [
            ("Delta Tree", "The gold curves and honeycomb panels now catch light evenly."),
            ("Glacier Tongue", "The blue stripe stays continuous around the wing opening."),
            ("Pilots", "The orange and blue suits come into view after delivery."),
            ("Remaining flaws", "Thin lines break into dots. Faint triangles show in Delta’s glass."),
            ("Player", "Only the separate Windows copy used these models."),
        ],
        dict(did="Tested the rebuilt fighters in both shops and recorded both deliveries.",
             why="The original fighters looked creased under the hangar lights.",
             working="Both hulls stayed visible at the nine second switch. Each order took 26 game seconds.",
             not_working="Extra smoothing softened some marks but left speckles. Both models also use more triangles.",
             next="Keep the shapes. Refine the panel lines and glass in the test copy."))

    body = """<p>Windows simulator · Silent · 49 seconds each. Jump to 44 seconds for the pilot.</p>"""
    checks = ""
    number = 2
    chapters = [(0, "Assembly"), (8, "Wings join"), (14, "Panels"), (22, "Turn"),
                (26, "Delivered"), (44, "Pilot"), (47, "Return")]
    for index, (side, title) in enumerate((("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")), 1):
        row = proof["carriers"][side]

        def photo(key, caption, item=row, prefix=side):
            nonlocal number
            number += 1
            src = media(item["images"][key]["file"], f"r38-{prefix}-{key}.png")
            if not src:
                return f"<p>{caption} · Local image unavailable.</p>"
            return page.figure(src, f"38.{number}", caption)

        body += f"<h3>{title}</h3>"
        body += player(side, row["clip"], index, title + " · From order to cockpit", chapters)
        detail = ("Gold trim and the wing panel" if side == "Delta" else "Blue stripe and the wing opening")
        body += f"<details><summary>{title} · {detail}</summary>"
        for key, angle in (("cart", "On the cart"), ("turn", "Turning into the hangar")):
            body += page.grid(photo("old-" + key, "Current · " + angle), photo("trial-" + key, "Trial · " + angle))
        body += page.grid(photo("concept", "Original painting · Different angle"),
                          photo("pilot", title + " · Seated pilot"))
        body += "</details>"

        checks += f"<details><summary>{title} · Wing joints and smoothing test</summary>"
        checks += page.grid(photo("assembly", "Two seconds · Separate sections"),
                            photo("berth", "After delivery · Both fighters aboard"))
        checks += page.grid(photo("before", "Last frame with three sections"),
                            photo("joined", "Next frame with the whole fighter"))
        checks += page.grid(photo("taa-cart", "Extra smoothing · Cart"),
                            photo("taa-turn", "Extra smoothing · Turn")) + "</details>"

    result += decide.question(
        "aquila-unreal-r38-finish", "Should I refine the panel lines and cockpit glass in the separate Windows copy?",
        [("refine", "Refine both and record again (my recommendation)"),
         ("shape", "Revisit the shapes first"), ("pause", "Pause here")],
        why="The new curves look smooth in motion. The dotted lines and patches in the glass still distract up close.",
        short="Watch both deliveries", anchors_html=body, follows="aquila-unreal-r37-fighters")

    tests = """<p>The recordings use the usual graphics settings and 30 fixed steps per game second.
        The test holds the pilot view for four seconds. Video speed does not measure game performance.</p>
        <p>The first Delta recording timed out while saving frames. I moved those writes off the game thread.
        Both finished videos include all 1,477 frames.</p>
        <p>Without recording, Delta took 26.384 seconds during video compression and 26.007 seconds afterward.
        Glacier took 26.004 seconds. Both early and late gallery visits passed.
        Saved results matched the current game. Both original wins and both journals stayed intact.</p>
        <p>Hull triangles in Unreal, excluding pilots. Delta rose from 54,820 to 111,035. Glacier rose from 55,885 to 71,154.
        Manual controls and Android remain untested.</p>
        <p>The doorway briefly hides part of the assembly label on the wall. No new signs.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r38-result", "Eleven complete Windows runs passed. The first recording stopped early.",
        short="Timing, assembly and smoothing", body_html=tests + checks, follows="aquila-unreal-r37-result")
    result += decide.whats_next(
        "aquila-unreal-r38-next", "Waiting for your choice. The installed fighters remain unchanged.",
        short="Local test only", follows="aquila-unreal-r37-next")
    return page.entry(38, "Both rebuilt fighters in the Windows hangars", result, when="2026-12-13 UTC")


def fighter_surfaces(out):
    proof = json.loads((HERE.parents[1] / "Docs/Testing/native-fighter-surfaces.json").read_bytes())
    media, _ = gallery_players(out, 37)
    result = decide.recap(
        "Both fighters look smoother and closer to their paintings. Delta has clean honeycomb panels. "
        "Glacier has wider openings and a continuous blue stripe. The game still uses the previous models.",
        [
            ("Cause", "Uneven shading broke up reflections. Several shapes also differed from the drawings."),
            ("Delta Tree", "Both engines show between the raised panels behind the cockpit."),
            ("Glacier Tongue", "Both wing openings now match the drawn width more closely."),
            ("Pilots", "Both kept their suits, seats and exact positions."),
            ("Tradeoff", "More detail costs more triangles. The game has not run these models."),
        ],
        dict(did="Rebuilt both outer shells around the existing crew.",
             why="Smoothing the old models left crooked edges and narrow openings.",
             working="Both silhouettes follow the overhead drawings more closely.",
             not_working="Delta still has a small step behind the cockpit. Glacier’s tips extend farther forward than drawn.",
             next="I recommend testing delivery in a separate Windows copy."))

    body = """<style>
        .surf37 {margin:16px 0 22px}
        .surf37 label {display:inline-flex;align-items:center;gap:8px;cursor:pointer;
            padding:7px 10px;border-radius:7px;border:1px solid var(--line);font-size:.9em;margin-bottom:10px}
        .surf37 input {width:17px;height:17px;accent-color:var(--accent)}
        .surf37 .grid figure.look {grid-column:auto}
        .surf37 .grid figure.look .lookat {position:absolute;inset:9px auto auto 9px;z-index:1}
        .surf37:not(:has(input:checked)) .grid figure:nth-child(2),
        .surf37:has(input:checked) .grid figure:first-child {display:none}
        .surf37 .grid figure img {aspect-ratio:1;object-fit:contain}
        @media (max-width:650px){.surf37 .grid {grid-template-columns:1fr}}
        </style><p>Blender previews. Each pair uses the same studio lights and glass tint for the models.
        I estimated the camera angle from each painting.</p>"""
    evidence = ""
    number = 0
    for side, title in (("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")):
        ship = proof["carriers"][side]

        def picture(label, caption, look=False, data=ship, prefix=side):
            nonlocal number
            number += 1
            src = media(data["images"][label]["path"], f"r37-{prefix}-{label}.png")
            if not src:
                return f"<p>{caption} · Local image unavailable.</p>"
            return page.figure(src, f"37.{number}", caption, look=look)

        body += f'<section class="surf37"><h3>{title}</h3>'
        body += '<label><input type="checkbox">Compare with the current model instead of the painting</label>'
        body += page.grid(picture("concept", "Original fighter painting"),
                          picture("baseline-painting", "Current game model in Blender"),
                          picture("review-painting", title + " · Reopened rebuild", True))
        if side == "Delta":
            body += """<p>Gold curves now cross the hexagons cleanly. The two engine faces match the painting’s paired lights.
                The side view still shows a thicker belly and a step where the rear housings meet the cockpit.</p>"""
        else:
            body += """<p>Blue stripes follow both wings. The far opening still hides behind the cabin at this angle.
                The front tips reach farther forward to keep the light mounts in place.</p>"""
        body += "</section>"
        body += f"<details><summary>{title} · Drawing, overhead, side and rear</summary>"
        body += page.grid(picture("sheet", "Original drawing · Four views"))
        for view, text in (("top", "Overhead"), ("port", "Side")):
            body += page.grid(picture("baseline-" + view, text + " · Current"),
                              picture("review-" + view, text + " · Rebuilt"))
        body += page.grid(picture("review-tail", "Rebuilt · Rear lights and housings"),
                          picture("review-below", "Rebuilt · Wing mounts from below"))
        body += "</details>"
        evidence += f"<details><summary>{title} · Surface tests and corrections</summary>"
        evidence += page.grid(picture("baseline-plain", "Current · No paint"), picture("review-plain", "Rebuilt · No paint"))
        evidence += page.grid(picture("normals-painting", "Only the surface normals changed"),
                              picture("soft-painting", "Smoothed mesh and simpler finish"))
        if side == "Delta":
            evidence += page.grid(picture("loft-painting", "First rebuild · Floating light, broken gold curve"),
                                  picture("refit-painting", "New supports and continuous trim"))
        else:
            evidence += page.grid(picture("line-top", "First rebuild · Rear supports poke through the wings"),
                                  picture("loft-top", "Shorter supports fit inside both blades"))
        evidence += "</details>"
        if side == "Delta":
            pilot = picture("review-crew", "Delta Tree · Orange flight suit")
        else:
            body += "<details><summary>Both pilots through the glass</summary>"
            body += page.grid(pilot, picture("review-crew", "Glacier Tongue · Blue flight suit")) + "</details>"

    result += decide.question(
        "aquila-unreal-r37-fighters", "Should I test both rebuilt fighters in a separate Windows copy?",
        [("test", "Test both and record delivery (my recommendation)"),
         ("refine", "Refine the shapes first"), ("stay", "Keep the current fighters")],
        short="Fighter comparison", anchors_html=body,
        why="The originals are still installed. A separate test would show assembly, lighting and pilot visibility in the hangars.")

    text = """<p>I checked the old texture layout first. Strong stretching covered less than 1% of either outer skin.
        Small overlaps remain. Changing only surface normals removed many sharp flashes but left uneven panel lines.
        Moving the old mesh also softened the edges.</p>
        <p>I rebuilt the shells with curved sections and separate materials for the lines, trim and lights.
        The new panels no longer rely on the old paint maps.</p>""" + evidence
    text += """<p><strong>How closely the outlines follow the drawings</strong></p>
        <p>Average distance to both outside edges across 580 rows per drawing. Lower is closer.
        I used those drawings to shape the models. These numbers cover the overhead outline only.</p>
        <table><thead><tr><th>Fighter</th><th>Current</th><th>Earlier fit</th><th>Rebuilt</th><th>Triangles with pilot</th></tr></thead><tbody>"""
    for side, label in (("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")):
        info = proof["carriers"][side]
        old, new = info["original"]["plan"], info["export"]
        text += (f'<tr><th>{label}</th><td>{old["edgeMeanPixels"]:.1f} px</td>'
                 f'<td>{info["priorFit"]["edgeMeanPixels"]:.1f} px</td><td>{new["edgeMeanPixels"]:.1f} px</td>'
                 f'<td>{old["triangles"]:,} to {new["triangles"]:,}</td></tr>')
    text += """</tbody></table>
        <p>Glacier’s left opening measured 28 pixels across the middle. The rebuild measures 51. The drawing shows 52.
        The largest remaining outline error measures 51 pixels near the forward tips.</p>
        <p>I reopened each Blender model and its export. Their positions and triangle counts matched for every part.
        Both pilots, cabin glass and wing lights kept their original coordinates.
        The pilots look smaller than the seats in the paintings.</p>"""
    result += decide.info_thread("aquila-unreal-r37-result", "Both shells needed changes to shape and shading.",
                                 short="Surface tests and measurements", body_html=text)
    result += decide.whats_next(
        "aquila-unreal-r37-next", "Waiting for your design choice before splitting the new hulls into assembly pieces or launching Unreal.",
        short="Local review")
    return page.entry(37, "Smoother fighters beside their original paintings", result, when="2026-12-13 UTC")


def shop_startup(out):
    root = HERE.parents[1]
    media, _ = gallery_players(out, 36)
    proof = json.loads((root / "Docs/Testing/native-shop-startup.json").read_bytes())
    orders = proof["firstOrders"]

    def photo(number, source, caption):
        local = media(source, f"r36-view-{number}.png")
        if not local:
            return f"<p>{caption} · Local image unavailable.</p>"
        return page.figure(local, f"36.{number}", caption, look=number <= 2)

    def assembly(number, case, caption):
        return photo(number, Path(orders[case]["folder"]) / "frames/assembly.png", caption)

    def delivery(number, side, mode, frame, caption):
        test = proof["tests"][side][mode]
        return photo(number, Path(test["folder"]) / "first/frames" / (frame + ".png"), caption)

    result = decide.recap(
        "All three pieces of each fighter appeared within one second in the slow startup test. "
        "The shop gets graphics priority when it opens. You can still order right away.",
        [
            ("Delta Tree", "The old build missed assembly. The new one showed all three pieces by 0.63 seconds."),
            ("Glacier Tongue", "All three pieces appeared by 0.57 seconds, down from 8.58 seconds."),
            ("Pilot", "The pilot boards only after delivery and once the hull can appear."),
            ("Clock", "Both orders still took 26 game seconds."),
            ("Scope", "Windows simulator. Manual controls and Android remain untested."),
        ],
        dict(did="Gave the shop and fighter priority over the rest of the crew route.",
             why="Ordering as soon as the shop opened could leave the whole room missing.",
             working="Both ships appeared before their assembly pieces started moving.",
             not_working="Slower computers can still show a delay. These times come from one PC.",
             next="Keep the immediate order and full walk checks for both carriers."))

    body = """<p>Same camera and order time. Each view shows the shop two seconds after ordering.
        I limited graphics preparation to two workers for these runs.</p>"""
    body += page.grid(
        assembly(1, "deltaBefore", "Delta Tree · Before"),
        assembly(2, "deltaAfter", "Delta Tree · Revised"))
    body += page.grid(
        assembly(3, "glacierBefore", "Glacier Tongue · Before"),
        assembly(4, "glacierAfter", "Glacier Tongue · Revised"))
    body += """<p><strong>When all three pieces first appeared</strong></p>
        <table><thead><tr><th>Carrier</th><th>Before</th><th>Revised</th><th>Old build repeated last</th></tr></thead><tbody>"""
    for side, label in (("delta", "Delta Tree"), ("glacier", "Glacier Tongue")):
        values = []
        for version in ("Before", "After", "Repeat"):
            row = orders.get(side + version)
            if row is None:
                values.append("No repeat")
            elif row["firstAllSections"] is None:
                values.append("Missed assembly")
            else:
                values.append(f'{row["firstAllSections"]:.2f} seconds')
        body += f"<tr><th>{label}</th>" + "".join(f"<td>{v}</td>" for v in values) + "</tr>"
    body += """</tbody></table>
        <p>The shop switches from pieces to the full hull at nine seconds.
        Delta’s original hull first appeared at 12.69 seconds.
        In the revised runs both complete hulls appeared by 9.02 seconds.</p>
        <p>These private copies ordered on the first frame that checked shop controls.
        The earlier real-time test started several seconds later.
        I used fresh game folders and left the graphics cache alone. Times vary between starts.</p>"""
    body += "<p><strong>Player build · Full walks and late gallery visits</strong></p>"
    body += page.grid(
        delivery(5, "Delta", "Route", "crossing", "Delta Tree · Crossing the doors"),
        delivery(6, "Glacier", "Route", "crossing", "Glacier Tongue · Crossing the doors"))
    body += page.grid(
        delivery(7, "Delta", "Late", "pilot", "Delta Tree · Pilot at the berth"),
        delivery(8, "Glacier", "Late", "pilot", "Glacier Tongue · Pilot at the berth"))
    body += """<p>The player build has no automatic first-frame order.
        All 22 Windows runs passed, covering both galleries, normal-speed orders, full walks and restarts.
        That includes all six shop choices. The original wins and both journals stayed intact.</p>
        <p>Unreal still reported five brief waits while loading graphics at startup across four runs.
        The longest lasted 69 milliseconds on Glacier’s full walk.</p>
        <p>Unreal flagged the header order in my first test copy. I corrected it before running the comparison.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r36-result", "Both shops and fighters appeared in time for assembly under the same slow test.",
        short="First order in each shop", body_html=body, follows="aquila-unreal-r35-result")
    result += decide.whats_next(
        "aquila-unreal-r36-next", "Windows shop startup checks complete. Manual controls and Android await separate playtests.",
        short="Windows results", follows="aquila-unreal-r35-next")
    return page.entry(36, "Both shops showed assembly in under a second", result, when="2026-12-13 UTC")


def delivery_checks(out):
    root = HERE.parents[1]
    media, _ = gallery_players(out, 35)
    proof = json.loads((root / "Docs/Testing/native-shop-graphics.json").read_bytes())
    tests = proof["tests"]

    def photo(number, caption, side=None, mode=None, frame=None):
        if side is None:
            source = proof["oldCrossing"]["file"]
        else:
            source = Path(tests[side][mode]["folder"]) / "first" / "frames" / (frame + ".png")
        local = media(source, f"r35-view-{number}.png")
        if not local:
            return f"<p>{caption} · Local image unavailable.</p>"
        return page.figure(local, f"35.{number}", caption, look=number <= 2)

    result = decide.recap(
        "Both carriers passed the new Windows delivery checks. The tests wait for graphics and check what Unreal drew. "
        "A separate run starts immediately at normal speed. Player timing stays the same.",
        [
            ("Delta", "The fighter crossed the doors under the same limit that previously left the cart empty."),
            ("Glacier", "The fighter and pilot appeared during both gallery visits and the full walk."),
            ("Wait", "The test stops after 60 seconds if graphics preparation stalls."),
            ("Evidence", "A clear camera path alone can no longer pass the check."),
            ("Player", "Orders still take 26 seconds. No player wait added."),
        ],
        dict(did="Added Windows checks for the assembly pieces, hull and seated pilot.",
             why="The cart could finish delivery while the ship was still missing.",
             working="Both carriers passed early entry, late entry, full walks and saved orders.",
             not_working="Slow graphics can still delay assembly during normal play.",
             next="Keep the immediate run alongside the tests that wait."))

    body = page.grid(
        photo(1, "Delta Tree · Earlier test · Empty cart"),
        photo(2, "Delta Tree · Revised test · Fighter aboard", "Delta", "Route", "crossing"))
    wait = proof["earlierStressChecks"]["Route"]["runs"]["first"]["graphics"]["seconds"]
    body += f"""<p>Same crossing, same two workers preparing graphics.
        One run waited {wait:.1f} seconds before walking. The next started without waiting.
        The order itself still took 26 game seconds.</p>"""
    body += page.grid(
        photo(3, "Glacier Tongue · Assembly", "Glacier", "Early", "assembly"),
        photo(4, "Glacier Tongue · Full walk", "Glacier", "Route", "crossing"))
    body += page.grid(
        photo(5, "Delta Tree · Pilot at the berth", "Delta", "Late", "pilot"),
        photo(6, "Glacier Tongue · Pilot at the berth", "Glacier", "Late", "pilot"))
    body += """<p><strong>Immediate orders at normal speed</strong></p>
        <p>These tests order as soon as Unreal starts the check. Loading the shop happens earlier.
        Times start at the order. Assembly means all three sections had appeared.</p>
        <table><thead><tr><th>Carrier</th><th>Assembly visible</th><th>Delivered</th><th>Graphics workers</th></tr></thead><tbody>"""
    for side, name in (("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")):
        row = tests[side]["Immediate"]
        timed = row["runs"]["first"]
        body += (f"<tr><td>{name}</td><td>{timed['firstAssemblySeconds']:.2f} seconds</td>"
                 f"<td>{timed['wallSeconds']:.2f} seconds</td><td>{row['workerLimit'] or 'Default'}</td></tr>")
    body += """</tbody></table><p>The worker limits differ. Neither run measures the first possible player input.</p>
        <p>The checks now fail when a required part has no recent draw.
        I checked the saved views too. Glacier’s far wing was hard to judge after the turn. The test now checks assembly from the wider shop view.</p>
        <p>The first test measured the camera heading while it was turning.
        I sampled the settled view before pilot inspection and kept the same tolerance.</p>
        <p>An early restart test checked a closed shop and crashed. I fixed that test and repeated both carriers’ restarts.</p>
        <p>Both original wins and journals stayed intact. No simulated input.
        Manual controls and Android remain untested.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r35-result", "Delta’s fighter stayed visible in the same slow test that exposed the empty cart.",
        short="Windows delivery checks", body_html=body, follows="aquila-unreal-r34-result")
    result += decide.whats_next(
        "aquila-unreal-r35-next", "Windows test changes complete. Player timing unchanged. Paused until you resume.",
        short="Checks complete", follows="aquila-unreal-r34-next")
    return page.entry(35, "Both carriers passed the new delivery checks", result, when="2026-12-13 UTC")


def delta_hull(out):
    root = HERE.parents[1]
    media, _ = gallery_players(out, 34)
    proof = json.loads((root / "Docs/Testing/native-delta-hull-visibility.json").read_bytes())
    runs = proof["cases"]

    def still(key, frame, number, caption):
        shot = runs[key]["frames"][frame]
        src = media(shot["file"], f"r34-{key}-{frame}.png")
        if not src:
            return f"<p>{caption} · Local image unavailable.</p>"
        return page.figure(src, f"34.{number}", caption, look=number < 3)

    result = decide.recap(
        "The cart moved before Unreal could draw Delta’s ship. I reproduced it on both routes by slowing graphics preparation. "
        "Waiting before the test order kept the ship visible. The player build hasn’t changed.",
        [
            ("Shortcut", "The pilot appeared about 1.3 seconds before the hull in one test."),
            ("Full walk", "The hull appeared two game seconds before parking."),
            ("Camera", "All 875 samples matched between the empty cart and the successful delivery."),
            ("Normal speed", "The complete ship appeared on time. Assembly pieces took up to 3.7 seconds to appear."),
            ("Limits", "The original failures lacked these measurements. Their exact cause remains unconfirmed."),
        ],
        dict(did="Measured when Delta’s hull was ready to draw on Windows.",
             why="The delivery finished even when the cart looked empty.",
             working="Waiting for graphics preparation before the test order kept the fighter visible.",
             not_working="When graphics preparation falls behind, the ship can appear after the pilot.",
             next="I’d check that the ship can be drawn before the automated delivery starts."))

    body = page.grid(
        still("four", "delivered", 1, "Delivered · Test started immediately"),
        still("wait", "delivered", 2, "Delivered · Test waited for graphics"))
    body += """<p>Same Windows build, starting save and camera. I limited graphics preparation to four workers in both runs.
        On the left, Unreal drew the hull about 1.5 seconds after delivery.
        On the right, the test waited before ordering. The 26-second game clock stayed the same.</p>"""
    body += page.grid(
        still("walkTwo", "crossing", 3, "Full walk · Empty cart at the doors"),
        still("walkTwo", "berth", 4, "Same walk · Ship at the berth"))
    body += """<p>With two workers, the full walk showed the same problem.
        The game requested the hull at nine seconds. Unreal first drew it around 24 seconds.
        Parts of the shop appeared late too.</p>"""
    body += page.grid(
        still("realtime", "crossing", 5, "Normal speed · Ship at the doors"),
        still("realtime", "pilot", 6, "Normal speed · Pilot aboard"))
    body += """<p>Both original failures ran fast. The 26-second delivery took 4.5 real seconds on the shortcut and 2.8 on foot.
        At normal speed with four workers, the complete fighter appeared on schedule.
        The first assembly pieces still took over three seconds to appear.</p>
        <p>Unreal held the loaded hull back while preparing its graphics.
        The new measurements explain the empty cart in these tests. The original runs recorded no such measurements.</p>
        <p>I excluded one trial with conflicting graphics settings.
        Tests used private saves. No simulated input. Both original wins and journals stayed intact.
        Manual controls and Android remain untested.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r34-result", "The camera stayed clear. Unreal was still preparing the hull when the cart crossed.",
        short="Delta on Windows", body_html=body, follows="aquila-unreal-r33-result")
    result += decide.whats_next(
        "aquila-unreal-r34-next",
        "I’d make Windows tests wait for graphics and fail if the ship stays missing. Paused for your go-ahead.",
        short="Check the ship before delivery", follows="aquila-unreal-r33-next")
    return page.entry(34, "Why Delta’s cart looked empty", result, when="2026-12-13 UTC")


def gallery_follow(out):
    media, player = gallery_players(out, 33)
    proof = json.loads((HERE.parents[1] / "Docs/Testing/native-gallery-follow.json").read_bytes())
    result = decide.recap(
        "The camera stays with the fighter until you clear the doors. Both carriers passed early and late entry checks. "
        "Delta’s hull disappeared twice on Windows. Both reruns showed the hull.",
        [
            ("Late entry", "The camera waits for you on the far side of the doors."),
            ("Early entry", "The view matched the previous run on both carriers."),
            ("Delivery", "Both fighters parked at 26 seconds. Walking speed and designs stayed the same."),
            ("Pilot", "Each close-up returned to the original heading and eye level."),
            ("Windows", "Delta’s hull was missing on two first runs. Cause unknown."),
        ],
        dict(did="Changed the follow camera on both carriers.",
             why="The door frame hid the cockpit twice when you joined a moving delivery.",
             working="Both entry times and both full walks passed the camera checks.",
             not_working="Delta’s hull sometimes failed to appear on Windows.",
             next="I’d check what happens when Windows first loads Delta’s fighter."))

    body = player("review", proof["review"], 1, "Previous view on the left · New view on the right · 46 seconds",
                  [(0, "Delta"), (5, "Door frame"), (12, "After parking"), (20, "Glacier"),
                   (25, "Door frame"), (32, "After parking"), (40, "Both pilots")])
    body += """<p>Watch the door frame at 5 and 25 seconds. Both sides start 18 seconds after ordering.
        The last six seconds show both new pilot views.</p>
        <p>On Windows, the largest backward camera movement fell from 38.3 metres to 1.3 metres.
        The door frame never crossed the view to the pilot seat during the new runs.</p>
        <p><strong>Four uncut Unreal recordings</strong></p>"""
    for i, (key, name) in enumerate((("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue"))):
        clips = []
        for j, (mode, title) in enumerate((("Before", "Before the cart moves"), ("During", "At the doors"))):
            row = proof["cases"][key + mode]["recording"]
            times = row["measurements"]["videoSeconds"]
            clips.append(player(key + mode, row, 2 + 2*i + j, f"{name} · {title} · {round(row['duration'])} seconds",
                                [(int(times["join"])-1, "Enter"), (int(times["delivery"])-1, "Parking"),
                                 (int(times["rejoin"])-1, "Eye level"), (int(times["pilot"]), "Pilot")]))
        body += page.grid(*clips)
    body += """<p>Silent, at game speed. No reported dropped frames. I repeated one early Delta recording after a stall.</p>
        <p><strong>Separate Windows issue</strong></p>
        <p>Delta’s hull was missing during the first late shortcut and the first full walk.
        Both reruns showed the ship with the same builds. Cause unknown.</p>"""
    first = proof["firstRuns"]
    for i, (key, label, earlier, repeat, frame) in enumerate((
        ("shortcut", "Late shortcut", Path(first["firstLate"]["log"]).parent,
         Path(proof["cases"]["DeltaDuring"]["packaged"]["log"]).parent, "turn.png"),
        ("walk", "Full walk", Path(first["firstWalk"]["folder"]),
         Path(proof["fullWalks"]["Delta"]["folder"]), "crossing.png"),
    )):
        pair = []
        for j, (folder, take) in enumerate(((earlier, "First run"), (repeat, "Rerun"))):
            src = media(folder / "frames" / frame, f"r33-{key}-{j}.png")
            caption = f"Delta Tree · {label} · {take}"
            pair.append(page.figure(src, f"33.{6+2*i+j}", caption) if src else f"<p>{caption} · Local image unavailable.</p>")
        body += page.grid(*pair)
    body += """<p>Both full walks passed 397 sightline checks each. Tests used private copies of both wins.
        Both journals and original wins stayed intact. No simulated input. Manual controls and Android remain untested.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r33-result", "Joining late now keeps the door frame clear of the cockpit on both carriers.",
        short="Camera comparison and Windows checks", body_html=body, follows="aquila-unreal-r32-result")
    result += decide.whats_next(
        "aquila-unreal-r33-next", "Camera work complete. I’d investigate Delta’s missing hull next. Paused until you resume.",
        short="Delta on Windows", follows="aquila-unreal-r32-next")
    return page.entry(33, "A clear view through the hangar doors", result, when="2026-12-13 UTC")


def gallery_shortcut(out):
    _, player = gallery_players(out, 32)
    proof = json.loads((HERE.parents[1] / "Docs/Testing/native-gallery-shortcut.json").read_bytes())

    result = decide.recap(
        "Joining early works on both carriers. Joining as the cart passes the doors pulls the camera back about 38 metres. "
        "The door frame hides the cockpit twice. I’d keep the camera beside the fighter until the walker clears the doors.",
        [
            ("Left", "Entered four seconds after ordering, before the cart moved."),
            ("Right", "Entered at 19 seconds, with the cart in the doorway."),
            ("First obstruction", "The camera pulls back to the walker, who started at the counter."),
            ("Second obstruction", "The walker passes the frame after the fighter has parked."),
            ("Pilot", "Every close-up returned to the original heading and eye level."),
        ],
        dict(did="Tested both entry times on both carriers in the editor and the separate Windows build.",
             why="The shortcut lets you start following a delivery already underway.",
             working="The early view stays clear. Both pilots are visible after arrival.",
             not_working="Joining late puts the door frame between the camera and cockpit twice.",
             next="I’d wait until the walker clears the doorway before easing the camera back."))

    body = player("review", proof["review"], 1, "Early entry on the left · Late entry on the right · 38 seconds",
                  [(0, "Delta"), (5, "Pullback"), (12, "After parking"), (16, "Glacier"), (22, "Pullback"),
                   (28, "After parking"), (32, "Both pilots")])
    body += """<p>Both sides start 17 seconds after the order. The final six seconds line up the two late arrivals.</p>
        <p>The cockpit stays visible at 76% on either route. Watch the right side at 88%.
        The camera races back to the walkway. At delivery, the walker still has about 57 metres to go.</p>
        <table><thead><tr><th>Late entry</th><th>Blocked on pullback</th><th>Blocked after parking</th></tr></thead><tbody>"""
    for key, name in (("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")):
        first, second = proof["cases"][key + "During"]["packaged"]["measurements"]["blockedSecondsFromOrder"]
        body += f"<tr><td>{name}</td><td>{first['duration']:.1f} seconds</td><td>{second['duration']:.1f} seconds</td></tr>"
    body += """</tbody></table><p>Times measure the door frame crossing the view to the pilot seat in the Windows build.</p>
        <p><strong>Four uncut Unreal recordings</strong></p>"""
    for i, (key, name) in enumerate((("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue"))):
        clips = []
        for j, (mode, heading) in enumerate((("Before", "Early entry"), ("During", "Late entry"))):
            row = proof["cases"][key + mode]["recording"]
            times = row["measurements"]["videoSeconds"]
            clips.append(player(key + mode, row, 2 + 2*i + j, f"{name} · {heading} · {round(row['duration'])} seconds",
                                [(int(times["join"])-1, "Enter"), (int(times["cross"])-1, "Doors"),
                                 (int(times["delivery"]), "Parked"), (int(times["pilot"]), "Pilot")]))
        body += page.grid(*clips)
    body += """<p>Silent recordings at game speed. No reported dropped frames.
        I used automatic tests with private copies of both wins. Both journals and original wins stayed intact.
        No simulated input or game changes. Manual controls and Android remain untested.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r32-result", "Both gallery shortcuts work early. Joining late hides the cockpit twice.",
        short="Timing and full recordings", body_html=body, follows="aquila-unreal-r31-result")
    result += decide.question(
        "aquila-unreal-r32-camera", "Should I fix the late gallery view on both carriers?",
        [("fix", "Fix and retest both (my recommendation)"), ("pause", "Leave the camera unchanged")],
        short="Late entry",
        why="I’d keep the fighter in view until the walker clears the door. That avoids both obstructions.",
        anchors_html="""<p>Change only the follow camera. Keep the designs, walking speed and delivery timing.
            Recheck both journals before each launch. Repeat early and late entries and both full walks on private saves.
            Record the result locally. No simulated input.</p>""")
    result += decide.whats_next(
        "aquila-unreal-r32-next", "Testing complete. The camera fix awaits your choice.",
        short="Waiting for your decision", follows="aquila-unreal-r31-next")
    return page.entry(32, "When you join a moving delivery", result, when="2026-12-13 UTC")


def next_gallery_check():
    result = decide.recap(
        "I’d test the gallery shortcut on both carriers. It lets you skip the walk and join a delivery already underway. "
        "That’s where I’d check for a camera jump.",
        [
            ("Approved", "Keep both designs and the revised delivery view."),
            ("Tested", "The camera cleared the doorway on both full crew walks."),
            ("Shortcut", "Enter the gallery while the cart is moving."),
            ("Arrival", "Check the pilot close-up and the return to eye level."),
            ("Later", "The AI core rooms are the next optional design discussion."),
        ],
        dict(did="Checked how the two routes start and what the last Windows tests covered.",
             why="The shortcut can put you beside a moving cart halfway through delivery.",
             working="Both full walks and all six shop comparisons passed.",
             not_working="The revised shortcut view, hands-on controls and Android remain untested.",
             next="I’d record both shortcut deliveries and judge the camera movement."))

    scope = """<p>On Delta Tree and Glacier Tongue, enter once before the cart moves and once while it passes the doors.
        Check the doorway, the parked pilot and the return to the normal view.</p>
        <p>Use a separate local Windows test build and Unreal’s automatic tests. Record both carriers for you to watch.
        Check both journals before each launch and use copies of the wins.
        No simulated input, design changes or uploads.</p>"""
    result += decide.question(
        "aquila-unreal-r31-direction", "What would you like to do next?",
        [("gallery", "Test and record both gallery shortcuts (my recommendation)"),
         ("core", "Discuss the AI core rooms"),
         ("pause", "Pause here")],
        short="Next step", anchors_html=scope,
        why="I’d check the shortcut first. It starts from a different spot and can pick up the cart mid-delivery.")
    result += decide.info_thread(
        "aquila-unreal-r31-result", "Both full walks passed. The gallery shortcut still needs a camera check.",
        short="What the walks covered",
        body_html="""<p>The crew walks start before you order. You can also enter the gallery directly from the shop.
        Both routes use the same camera. Only the full walks tested the revised view. Aquila stayed closed.</p>""",
        follows="aquila-unreal-r30-result")
    result += decide.whats_next(
        "aquila-unreal-r31-next", "Waiting for your choice. The room discussion would cover design only.",
        short="Scope", follows="aquila-unreal-r30-next")
    return page.entry(31, "Check the gallery shortcut", result, when="2026-12-13 UTC")


def delivery_camera(out):
    root = HERE.parents[1]
    proof = json.loads((root / "Docs/Testing/native-delivery-camera.json").read_bytes())

    def media(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def player(key, row, number, caption):
        clip = media(row["file"], f"r30-{key}.mp4")
        if not clip:
            return f"<p>{caption} · Local video unavailable.</p>"
        poster = media(row["poster"]["file"], f"r30-{key}.png")
        view = page.figure(clip, f"30.{number}", caption).replace(" muted loop playsinline", " muted playsinline")
        return view.replace("<video ", f'<video poster="{poster}" ') if poster else view

    result = decide.recap(
        "Both fighters stay in sight through the freight doors. The camera rises beside the cart, then settles back at eye level. "
        "Same ships, pilots and hangars.",
        [
            ("Compare", "Old view on the left. New view on the right."),
            ("Delta Tree", "At 0:03, the wide wing fits in the frame."),
            ("Glacier Tongue", "At 0:12, you can follow the nose and cockpit past the doorway."),
            ("Arrival", "The view returns to the walkway before the pilot boards."),
            ("Timing", "Each order still takes 26 seconds."),
        ],
        dict(did="Moved the camera during automatic delivery on both carriers.",
             why="The door frame blocked the cockpit when the cart passed the gallery.",
             working="The whole fighter stays visible through the crossing. The crew stays on the walkway.",
             not_working="Manual controls and Android remain untested.",
             next="No further changes planned."))

    body = player("review", proof["review"], 1, "Before and after · Delta Tree at 0:00 · Glacier Tongue at 0:09")
    body += """<p>Watch the counter reach 76%. On the right, both wingtips and the cart stay in view.
        I kept the railing in the foreground once the camera settles back.</p>
        <p><strong>New deliveries</strong></p>
        <p>Silent Unreal recordings at game speed. Each starts within a second of the order.
        The seated pilot comes into close view around 0:30.</p>"""
    body += page.grid(*(player(side, row, i, f"{row['walk']['carrier']} · {round(row['duration'])} seconds")
                        for i, (side, row) in enumerate(proof["carriers"].items(), 2)))
    checks = sum(row["walk"]["clearSamples"] for row in proof["carriers"].values())
    body += f"""<p>Both automatic Windows walks passed. All {checks} checks found a clear line from the camera to the cockpit.
        All six shop comparisons passed. Original wins and both live journals stayed intact.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r30-result", "The freight door no longer hides either cockpit during delivery.",
        short="Both deliveries and pilot views", body_html=body, follows="aquila-unreal-r29-result")
    result += decide.whats_next(
        "aquila-unreal-r30-next", "Camera change complete. Waiting for your next direction.",
        short="Paused", follows="aquila-unreal-r29-next")
    return page.entry(30, "Clear view through the freight doors", result, when="2026-12-13 UTC")


def crew_playback(out):
    root = HERE.parents[1]
    proof = json.loads((root / "Docs/Testing/native-crew-playback.json").read_bytes())

    def local(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def player(key, row, number, title, marks):
        clip = local(row["file"], f"r29-{key}.mp4")
        if not clip:
            return f"<p>{title} · Local video unavailable.</p>"
        poster = local(row["poster"]["file"], f"r29-{key}.png")
        view = page.figure(clip, f"29.{number}", title).replace(" muted loop playsinline", " muted playsinline")
        if poster:
            view = view.replace("<video ", f'<video poster="{poster}" ')
        buttons = []
        for label, seconds in marks:
            stamp = f"{int(seconds)//60}:{int(seconds)%60:02d}"
            buttons.append(f'<button type="button" data-tour-mark="{seconds}">{stamp} · {label}</button>')
        return view.replace("</figure>", '<div class="play29">' + "".join(buttons) + "</div></figure>")

    result = decide.recap(
        "I’d keep both hangars and pilots. The floor lines guide you to the shop, and the wall lettering stays clear. "
        "On both carriers, the freight door frame briefly hides the cockpit as the cart passes. "
        "Watch the short cut here. Both full walks are under What I did.",
        [
            ("Delta Tree", "Amber floor lights lead to the ramp. The shop name reads clearly on the turn."),
            ("Glacier Tongue", "The blue floor lights and swept supports make the two ships easy to tell apart."),
            ("Pilot", "You can see the helmet, suit and controls through the glass when parked."),
            ("Transfer", "The door frame blocks the view around three quarters of the way through the job."),
            ("Pacing", "Both walks back feel long. I’d keep the quick gallery option."),
        ],
        dict(did="Ran both crew tours in Unreal and recorded the game view.",
             why="You wanted to watch both visits and hear my verdict.",
             working="Both crews reached the counter, built a fighter, saw the seated pilot and walked back.",
             not_working="The cockpit slips behind a solid door frame during transfer.",
             next="I’d adjust the camera for the crossing and record that same moment again."))

    body = """<style>
        .play29{display:flex;gap:.45rem;flex-wrap:wrap;margin:.5rem 0 1rem}
        .play29 button{font:inherit;font-size:.88rem;line-height:1.4;cursor:pointer;border:1px solid #7193ac88;
          padding:.4rem .65rem;border-radius:.45rem;background:transparent;color:inherit;font-variant-numeric:tabular-nums}
        .play29 button:hover,.play29 button:focus-visible{background:#6aaac62a;outline:2px solid #6595ac}
        </style>"""
    body += player("review", proof["review"], 1, "Both carriers · 1:48 · New crew tours with flight clips from round 28",
                   [("Delta", 0), ("Door frame", 29), ("Pilot", 41), ("Flight", 48),
                    ("Glacier", 56), ("Door frame", 77), ("Pilot", 89), ("Flight", 95)])
    body += """<p>Silent footage at game speed. The short cut skips stretches of walking.
        I used Unreal’s built-in recording tools and the game’s automatic crew tour.
        The tour triggers the close view directly. Keyboard and mouse feel remain untested.</p>
        <p><strong>My verdict</strong></p>
        <p>Keep both layouts. I could follow the floor lights even before the wall text came into view.
        The suit and helmet read clearly in the close view. The parked pilot is hard to spot at walking distance.</p>
        <p>The empty seat during assembly makes sense. The door frame briefly hides the cockpit about 20 seconds after each order.
        I’d keep the cart in sight by adjusting the camera there. No game changes made.</p>"""
    for i, (side, name) in enumerate([("Delta", "Delta Tree"), ("Glacier", "Glacier Tongue")]):
        row = proof["carriers"][side]
        times = row["elapsedSeconds"]
        order = int(times["order"])
        length = round(row["duration"])
        body += player(side, row, 2 + i, f"{name} · Full crew tour · {length//60}:{length%60:02d}",
                       [("Hangar", int(times["out2"])), ("Ramp", int(times["out3"])-1),
                        ("Assembly", order-1), ("Door frame", order+17),
                        ("Pilot", order+29), ("Walk back", order+36)])
    script = page.copy_media(HERE / "crew-playback.js", out, name="r29-playback.js")
    body += f'<script src="{script}" defer></script>'
    result += decide.info_thread(
        "aquila-unreal-r29-result", "I’d keep both designs and fix the brief obstruction during delivery.",
        short="Both full walks and my verdict", body_html=body, follows="aquila-unreal-r28-result")
    result += decide.whats_next(
        "aquila-unreal-r29-next", "Playback is ready. The camera change is a recommendation and waits for your go-ahead.",
        short="Playback ready", follows="aquila-unreal-r28-next")
    return page.entry(29, "Ride along on both carriers", result, when="2026-12-13 UTC")


def crew_game(out):
    root = HERE.parents[1]
    checks = json.loads((root / "Docs/Testing/native-crew-runtime.json").read_bytes())
    sides = ("Delta", "Glacier")

    def media(path, name):
        if (root / path).is_file():
            return page.copy_media(root / path, out, name=name)
        return "media/" + name if (out / "media" / name).is_file() else None

    def frame(side, view, number, caption):
        folder = Path(checks["carriers"][side]["walk"]["directory"]) / "frames"
        src = media(folder / (view + ".png"), f"r28-{side}-{view}.png")
        return page.figure(src, f"28.{number}", caption) if src else f"<p>{caption} · Local view unavailable.</p>"

    def flight(side, number, caption):
        take = checks["carriers"][side]["flight"]
        clip = media(take["file"], f"r28-{side}.mp4")
        if not clip:
            return f"<p>{caption} · Local recording unavailable.</p>"
        poster = media(take["poster"], f"r28-{side}-poster.png")
        figure = page.figure(clip, f"28.{number}", caption)
        return figure.replace("<video ", f'<video poster="{poster}" ') if poster else figure

    result = decide.recap(
        "Yes. Both carriers have the approved designs in a separate Windows build. "
        "The aisles are open. Both pilots show through the glass. "
        "At the parked fighter, hold Z to look closer. Release to return. "
        "Both crew walks and all six shop comparisons passed.",
        [
            ("Hangars", "Doorway signs gone. Guide strips lead to lettering on the walls."),
            ("Shops", "Delta has forked supports. Glacier has curved ones."),
            ("Cockpits", "The seat stays empty during assembly. The pilot appears after delivery and flies with the fighter."),
            ("Fittings", "All four flashes line up with the recessed fittings."),
            ("Still open", "Manual controls and Android remain untested. AI core rooms stayed deferred."),
        ],
        dict(did="Installed both designs locally and built a separate Windows game.",
             why="You wanted to see the pilots and keep the hangar clear.",
             working="Both crews walked back and launched the surviving fighter and its replacement.",
             not_working="Manual input and Android still need testing.",
             next="Try the walk and pilot view by hand when you’re ready."))

    body = """<p>Both clips follow live simulator flights in the Unreal editor.
        The stills below come from the packaged Windows game.</p>"""
    body += page.grid(flight("Delta", 1, "Delta Tree · Orange flight suit and amber trim"),
                      flight("Glacier", 2, "Glacier Tongue · Blue flight suit and white helmet"))
    body += """<p><strong>Try it locally.</strong> Open either launcher in the project folder.
        Each starts with its own copy of a win and keeps your progress.</p>
        <pre><code>.runtime\\visual28b\\Delta.cmd
.runtime\\visual28b\\Glacier.cmd</code></pre>
        <p>At the counter, press <kbd>B</kbd> to build a fighter. Follow the cart until the pilot prompt appears.
        Hold <kbd>Z</kbd> to look closer. Release to return. Press <kbd>R</kbd> to walk back.</p>"""
    for i, (view, left, right) in enumerate([
        ("shuttle", "Delta · Open aisle and amber guide", "Glacier · Open aisle and blue guide"),
        ("ramp", "Delta · Lettering beside the ramp", "Glacier · Lettering beside the ramp"),
        ("counter", "Delta · Forked supports", "Glacier · Curved supports"),
        ("cart", "Delta · Empty cockpit during transfer", "Glacier · Empty cockpit during transfer"),
        ("pilot", "Delta · Parked pilot from the gallery", "Glacier · Parked pilot from the gallery"),
        ("restored", "Delta · View after release", "Glacier · View after release"),
    ]):
        body += page.grid(frame(sides[0], view, 3 + 2*i, left), frame(sides[1], view, 4 + 2*i, right))

    body += """<p>An early walk exposed camera drift after release. Both repeat walks restored the previous field of view and heading.
        The checks exercised the camera directly. No keys or mouse movements were simulated.</p>
        <p>Each carrier used copies of one win to compare building a fighter, building a turret and saving parts.
        Both real journals, both original wins and all 159 earlier local changes stayed intact.
        No uploads or publication.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r28-result", "Both pilots are visible on the ground and in flight.",
        short="Flights and Windows walks", body_html=body, follows="aquila-unreal-r27-result")
    result += decide.whats_next(
        "aquila-unreal-r28-next", "Next check is a hands-on Windows walk. The build is closed until you’re ready.",
        short="Manual check", follows="aquila-unreal-r27-next")
    return page.entry(28, "Both carriers in the Windows game", result, when="2026-12-13 UTC")


def game_status(out):
    result = decide.recap(
        "No. Both shops work in the game. The new rooms and visible pilots are still in Blender. "
        "You chose how the fittings should look. They still need modeling, and the flashes need lining up. "
        "I’d put the changes into a separate Windows build and test both carriers.",
        [
            ("In the game", "Both crew walks, assembly, delivery and shared parts work on Windows."),
            ("Approved", "Both pilot designs, clear canopies, open hangars and shops."),
            ("Gallery", "The hold control is a report preview only."),
            ("Fighters", "Keep the outlines. Finish the recessed fittings, canopy paint and flash placement."),
            ("Deferred", "The AI core rooms remain outside this pass."),
        ],
        dict(did="Checked the Windows game file, source and earlier tests against your choices.",
             why="You asked what you could see if you played today.",
             working="All six earlier Windows shop comparisons passed.",
             not_working="The game still has doorway signs and opaque cockpits.",
             next="Bring the designs into Unreal and check them during a walk, delivery and flight."))
    scope = """<p><strong>Both carriers.</strong> Open the hangars, put lettering on walls and fit the new shop supports.
        Add the pilots and clear canopies. Hold to see a parked pilot. Release to restore the previous view.</p>
        <p><strong>Fighter details.</strong> Clean up the canopy paint, model the recessed fittings and align all four flashes.
        Keep the flight paths and shop rules.</p>
        <p><strong>Local Windows test.</strong> Edit the local project and build a separate copy with Unreal 5.9.
        Run both crew walks, repeat the six shop checks and record close passes.
        Recheck both journals before launch. Use copies of the original wins. No simulated input, paid work, uploads or publication.</p>"""
    result += decide.question(
        "aquila-unreal-r27-windows", "Should I put these changes into a separate Windows build and test both carriers locally?",
        [("full", "Both carriers with fighter details (my recommendation)"),
         ("approved", "Rooms, pilots and gallery control only"),
         ("pause", "Keep game work paused")],
        short="Windows build", anchors_html=scope,
        why="I’d finish the fighters too. The same models appear in the shops and in flight.")
    body = """<p>The Windows game file matches the tested build. The source still places three sign frames along the walk.
        I checked the files without launching the game. Manual controls and Android remain untested.</p>
        <p>Earlier game views beside the approved Blender layouts. Camera positions differ.</p>"""
    for i, (side, key) in enumerate([("Delta", "delta-tree"), ("Glacier", "glacier-tongue")]):
        pair = []
        for j, (src, label) in enumerate([
            (f"media/r19-{side}-shuttle.png", f"{side} · Earlier game walk"),
            (f"media/r25-{key}-hangar.png", f"{side} · Approved Blender layout"),
        ]):
            pair.append(page.figure(src, f"27.{1+2*i+j}", label) if (out / src).is_file()
                        else f"<p>{label} · Local view unavailable.</p>")
        body += page.grid(*pair)
    result += decide.info_thread(
        "aquila-unreal-r27-result", "The Windows build still uses the earlier art.",
        short="Game and Blender comparison", body_html=body, follows="aquila-unreal-r26-result")
    result += decide.whats_next(
        "aquila-unreal-r27-next", "I’ll wait for your choice before editing the game or launching it.",
        short="Build scope", follows="aquila-unreal-r26-next")
    return page.entry(27, "What’s in the game today", result, when="2026-12-13 UTC")


def layout_choice(out):
    result = decide.recap(
        "You kept both hangars and shops. Floor lights lead to the ramp. Lettering stays on solid walls. "
        "No signs across the walk or above the entrance.",
        [
            ("Delta Tree", "Amber strips, forked ribs and paired wing supports."),
            ("Glacier Tongue", "Blue seams, swept silver panels and curved wing supports."),
            ("Hangars", "Keep the walk open between the shuttle wings."),
            ("Gallery", "Hold for a closer look at the parked pilot. Release to restore your view."),
            ("Game", "The current build still has doorway signs."),
        ],
        dict(did="Recorded both layouts as your choice.",
             why="You wanted a clear view across the hangar.",
             working="Both ramps are visible from the aisle in Blender.",
             not_working="The game still uses the earlier rooms and fighters.",
             next="Review paused. No further decision due."))
    pairs = []
    for i, (view, captions) in enumerate([
        ("approach", ("Delta Tree · Wall lettering beside the ramp.", "Glacier Tongue · Lettering clear of the shuttle.")),
        ("shop", ("Delta Tree · Forked supports.", "Glacier Tongue · Curved supports.")),
    ]):
        pair = []
        for j, key in enumerate(("delta-tree", "glacier-tongue")):
            src = f"media/r25-{key}-{view}.png"
            pair.append(page.figure(src, f"26.{1+2*i+j}", captions[j]) if (out / src).is_file()
                        else f"<p>{captions[j]} Local view unavailable.</p>")
        pairs.append(page.grid(*pair))
    result += decide.info_thread(
        "aquila-unreal-r26-result", "Your round 25 reply keeps both Blender layouts.",
        short="Selected rooms", body_html="".join(pairs), follows="aquila-unreal-r25-result")
    result += decide.whats_next(
        "aquila-unreal-r26-next", "Further art or game changes need your approval. The AI core stays deferred.",
        short="Review paused", follows="aquila-unreal-r25-next")
    return page.entry(26, "Both open layouts selected", result, when="2026-12-13 UTC")


def open_hangars(out):
    root = HERE.parents[1]
    study = json.loads((root / "Docs/Testing/native-crew-room-study.json").read_bytes())
    result = decide.recap(
        "Both hangars stay open. Floor lights lead to the ramp. The shop name sits on the side wall. "
        "At the berth, hold the button to see the pilot. Release to return. These are Blender views.",
        [
            ("Aisle", "No sign frames, posts or boards across the walk."),
            ("Delta Tree", "Amber strips climb the forked ribs along the walls."),
            ("Glacier Tongue", "Blue seams follow the swept silver panels."),
            ("Pilot", "The closer view aims at the helmet from the same spot."),
            ("Scope", "No changes to the game or its controls."),
        ],
        dict(did="Built separate local scenes for both routes.",
             why="You wanted an open hangar with any text on the walls.",
             working="You can see the ramp between the shuttle wings.",
             not_working="At walking distance, both pilots are still hard to make out.",
             next="Pick which layouts to keep."))

    stops = [
        ("hangar", "Hangar", "Amber lines run between the wings.", "Blue lines turn toward the ramp."),
        ("approach", "Turn", "Forks against the wall.", "Swept panels beside the entrance."),
        ("ramp", "Ramp", "Shop name on the right wall.", "The way in stays clear."),
        ("shop", "Shop", "Paired arms under each wing.", "Curved rests follow the wings."),
        ("berth", "Berth", "Parked, wide view.", "Parked, wide view."),
        ("pilot", "Pilot", "Orange suit and amber visor.", "Blue suit and white helmet."),
    ]
    style = ("font:inherit;cursor:pointer;border:1px solid #668aa1;background:transparent;"
             "color:inherit;border-radius:.5rem;padding:.5rem .75rem")
    buttons, views = [], []
    for i, (key, label, delta, glacier) in enumerate(stops):
        buttons.append(f'<button type="button" data-go="{key}" style="{style}">{label}</button>')
        pair = []
        for j, scene in enumerate(study["copies"]):
            filename = f'r25-{scene["key"]}-{key}.png'
            src = root / scene["folder"] / (key + ".png")
            caption = scene["label"] + " · " + (delta, glacier)[j]
            local = "media/" + filename
            if src.is_file():
                local = page.copy_media(src, out, name=filename)
            if (out / local).is_file():
                pair.append(page.figure(local, f"25.{1+2*i+j}", caption, look=key == "hangar"))
            else:
                pair.append(f"<p>{html.escape(caption)} Local view unavailable.</p>")
        views.append(f'<div data-room="{key}">{page.grid(*pair)}</div>')
    script = page.copy_media(HERE / "crew-rooms.js", out, name="r25-rooms.js")
    room = f'''<div id="r25-rooms">
        <p>Choose a stop. At Berth, hold for the pilot and release for the wide view.
        Choose Pilot to leave the closer view open.</p>
        <div data-controls hidden><div role="group" aria-label="Crew stops"
        style="display:flex;flex-wrap:wrap;gap:.45rem;margin:.7rem 0">{"".join(buttons)}
        <button type="button" data-hold hidden style="{style};touch-action:none;user-select:none;
        background:#166451;color:white">Hold for pilot</button></div></div>
        {"".join(views)}</div><script defer src="{script}"></script>
        <p>Layout choice only. The earlier game still has doorway signs.</p>'''
    result += decide.question(
        "aquila-unreal-r25-layout", "Which layouts should we keep?",
        [("both", "Keep both (my recommendation)"), ("delta", "Keep Delta, revisit Glacier"),
         ("glacier", "Keep Glacier, revisit Delta"), ("revisit", "Revisit both")],
        short="Open hangars and shops", anchors_html=room,
        why="I’d keep both. The wall shapes tell the carriers apart without blocking the walk.")

    proof = """<p>I reopened both scenes and checked the walk from the crossing to the parked fighter.
        The samples cover three lines across a 1.6 m strip. I checked from 6 cm to 3 m above the floor.</p>
        <table><thead><tr><th>Carrier</th><th>Clear samples</th><th>View through glass</th></tr></thead>
        <tbody><tr><td>Delta Tree</td><td>1,677</td><td>Helmet and near shoulder</td></tr>
        <tr><td>Glacier Tongue</td><td>1,527</td><td>Helmet and near shoulder</td></tr></tbody></table>
        <p>Each label sits against a solid wall. The shuttles show scale. The hangar walls simplify the hull.
        The shop shows the main bay only. The pilot appears once the fighter parks.</p>
        <p>The page switches between stills at 82° and 20°. No walking, game collision or live camera test.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r25-result", "Both Blender routes leave the sampled strip clear.",
        short="Route and cockpit checks", body_html=proof, follows="aquila-unreal-r24-result")
    result += decide.whats_next(
        "aquila-unreal-r25-next", "Waiting for your layout choice. Game work needs separate approval. The AI core stays deferred.",
        short="Room review", follows="aquila-unreal-r24-next")
    return page.entry(25, "Open hangars and wall lettering", result, when="2026-12-13 UTC")


def crew_route_review(out):
    root = HERE.parents[1]
    test = root / "Docs/Testing"
    study = json.loads((test / "native-gallery-framing.json").read_bytes())
    walks = json.loads((test / "native-shop-route.json").read_bytes())["capture"]
    carriers = [("Delta", "delta-tree"), ("Glacier", "glacier-tongue")]
    result = decide.recap(
        "The two walks look much alike. I’d repeat Delta’s fork and Glacier’s curved panels from the hangar to the shop. "
        "Keep the wide view while walking. At the berth, let the player look straight at the pilot.",
        [
            ("Delta Tree", "Branch the amber lights around the doorway and repeat the fork on the cart."),
            ("Glacier Tongue", "Overlap silver wall panels and tuck the blue lights into their seams."),
            ("Route", "Keep the aisle, ramp and cart path clear."),
            ("Camera", "Zooming toward the cart would miss both helmets."),
            ("Berth", "Offer a closer look once the crew reaches the parked fighter."),
        ],
        dict(did="Compared four stops on both walks and checked where a closer view would land.",
             why="The crew should recognize the carrier before reading its name.",
             working="The lit rail leads to the shop on both carriers.",
             not_working="Both shops use the same door shape and nearly identical work bays.",
             next="Choose whether to try the rooms in Blender and how the gallery view should work."))

    def existing(source, code, caption):
        if not (out / source).is_file():
            return f"<p>{html.escape(caption)} Local view unavailable.</p>"
        return page.figure(source, code, caption)

    stops = [
        ("Hangar", "shuttle", "r19-{}-shuttle.png",
         "Delta · Split the amber light over the workshop sign. Carry both arms down the outer posts.",
         "Glacier · Wrap the sign in two swept silver panels. Leave a narrow blue gap between them."),
        ("Ramp", "ramp", "r15-{}-poster.png",
         "Delta · Repeat the fork at the ramp crest. Mark the last landing with a wide amber band.",
         "Glacier · Stagger pale panels along the blank wall. Stop the last seam at the shop door."),
        ("Shop", "work", "r19-{}-work.png",
         "Delta · Pair the wing cradles on branching supports. Give the amber clamps a visible release.",
         "Glacier · Nest each wing in a curved cradle. Reveal a blue strip as the cradle drops."),
        ("Berth", "delivery", "r24-{}-arrival.png",
         "Delta · Frame the berth number between forked wall ribs. Put tool lockers below the number.",
         "Glacier · Recess the number between overlapping panels. Keep the sight line above the rail clear."),
    ]
    tabs, scenes, clips = [], [], []
    for i, (title, key, pattern, delta, glacier) in enumerate(stops):
        tabs.append(f'''<button type="button" data-index="{i}" style="font:inherit;border-radius:.5rem;
            border:1px solid #668aa1;padding:.42rem .72rem;cursor:pointer">{title}</button>''')
        pair = []
        for j, (side, _) in enumerate(carriers):
            source = root / walks[side]["stills"][key]["file"]
            name = pattern.format(side)
            src = page.copy_media(source, out, name=name) if source.is_file() else "media/" + name
            pair.append(existing(src, f"24.{1+2*i+j}", (delta, glacier)[j]))
        scenes.append(f'<div data-stop="{key}">{page.grid(*pair)}</div>')
    for i, (side, key) in enumerate(carriers):
        spec = study["carriers"][key]
        marks = json.dumps(spec["crewWalkSeconds"][:4])
        positions = " · ".join(f"{int(t)//60}:{int(t)%60:02d}" for t in spec["crewWalkSeconds"][:4])
        clip = existing(f"media/r15-{side}.mp4", f"24.{9+i}", f"{side} · {positions}")
        clips.append(clip.replace("<video ", f'<video data-marks="{marks}" poster="media/r19-{side}-shuttle.png" '))
    script = page.copy_media(HERE / "crew-route.js", out, name="r24-route.js")
    rooms = f'''<div id="r24-route">
        <p>Earlier game views. Captions describe proposed changes.</p>
        <div data-buttons hidden><div role="group" aria-label="Crew route stops"
        style="display:flex;gap:.4rem;flex-wrap:wrap;margin:.65rem 0">{"".join(tabs)}</div></div>
        {"".join(scenes)}
        <details><summary style="cursor:pointer">Watch the two walks from this stop</summary>
        <p>Pick a stop above to line up the walks. Play each recording separately.</p>
        {page.grid(*clips)}</details></div><script src="{script}" defer></script>
        <p>Keep the current paths and room heights. Try the new doors, wall panels, lights and cradles in separate scenes.
        Use the existing pilot designs. No game edits, launch or outside services.</p>'''
    result += decide.question(
        "aquila-unreal-r24-rooms", "Should I mock up both carriers’ hangars and shops locally in Blender?",
        [("both", "Mock up both routes (my recommendation)"),
         ("delta", "Try Delta Tree first"),
         ("glacier", "Try Glacier Tongue first"),
         ("discuss", "Keep discussing the rooms")],
        short="Hangars and shops", anchors_html=rooms,
        why="I’d compare the same four stops on both ships to see whether the shapes tell them apart.")

    gallery = """<p>The cart reaches the berth before the crew.
        I’d keep the normal view while walking and during assembly.
        Once a parked fighter has a pilot, hold to look through the canopy. Release to restore your view.</p>
        <p>Earlier Blender tests aimed at each pilot. The game still uses the original fighters.</p>"""
    for i, (side, key) in enumerate(carriers):
        gallery += page.grid(
            existing(f"media/r22-{key}-gallery.png", f"24.{11+2*i}", f"{side} · Wide, 82°"),
            existing(f"media/r22-{key}-detail.png", f"24.{12+2*i}", f"{side} · Closer, 20°"))
    result += decide.question(
        "aquila-unreal-r24-gallery", "When should the gallery show a closer view of the pilot?",
        [("hold", "While I hold a control (my recommendation)"),
         ("auto", "Briefly when I reach the berth"),
         ("wide", "Keep the wide view only")],
        short="Pilot view", anchors_html=gallery,
        why="I’d let you choose the moment so you can still watch the delivery.")

    body = """<p>At delivery, the crew trails the cart by about 12 m in the walking estimate.
        The crew catches up about 3.5 seconds later. The recorded angle changes during that stretch.
        Offer the closer view once the visitor reaches the berth.</p>
        <p>At the final stop, the camera follows the cart center. A tighter lens alone would put both helmets above the frame.
        Estimates below assume 1,600 by 900 pixels without manual turning.</p>
        <table><thead><tr><th>Fighter</th><th>Helmet above frame at 20°</th><th>Helmet width when centered</th></tr></thead><tbody>"""
    for side, key in carriers:
        record = study["carriers"][key]
        body += (f'<tr><td>{side}</td><td>{-record["cartClose"][1]:.0f} px</td>'
                 f'<td>{record["pilotClose"][2]:.0f} px</td></tr>')
    body += """</tbody></table><p>The Blender cameras stood beside the helmets, 5.75 m farther along for Delta and 0.50 m for Glacier.
        A game test would still need to check the rail, reflections and movement.</p>
        <p>The game’s conservative roof check leaves 1.10 m on Delta and 0.10 m on Glacier.
        The earlier 0.89 m figure measures Glacier’s sloping roof over the shop footprint.
        I’d fit the panels inside the existing walls.</p>"""
    result += decide.info_thread(
        "aquila-unreal-r24-result", "A closer view needs to aim at the cockpit.",
        short="Gallery and roof checks", body_html=body, follows="aquila-unreal-r23-result")
    result += decide.whats_next(
        "aquila-unreal-r24-next", "The room choice sets the Blender scope. The camera choice is design only. The AI core stays deferred.",
        short="Room study", follows="aquila-unreal-r23-next")
    return page.entry(24, "From the hangar to the pilot’s seat", result, when="2026-12-13 UTC")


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
    review, plans = visual_review(out)
    pilots, viewer = pilot_results(out)
    entry = pilot_choice(out, viewer) + pilots + pilot_study(out) + pilot_direction(out, plans) + review + entry
    entry = crew_route_review(out) + entry
    entry = open_hangars(out) + entry
    entry = layout_choice(out) + entry
    entry = game_status(out) + entry
    entry = crew_game(out) + entry
    entry = crew_playback(out) + entry
    entry = delivery_camera(out) + entry
    entry = next_gallery_check() + entry
    entry = gallery_shortcut(out) + entry
    entry = gallery_follow(out) + entry
    entry = delta_hull(out) + entry
    entry = delivery_checks(out) + entry
    entry = shop_startup(out) + entry
    entry = fighter_surfaces(out) + entry
    entry = fighter_delivery(out) + entry
    entry = fighter_finish(out) + entry
    entry = fighter_player(out) + entry
    entry = fighter_movie(out) + entry
    entry = fighter_handoff(out) + entry
    entry = fighter_arena(out) + entry
    entry = fighter_fittings(out) + entry
    entry = fighter_upgrades(out) + entry
    entry = fighter_duel_video(out) + entry
    entry = fighter_volley(out) + entry
    entry = fighter_effects(out) + entry
    entry = fighter_flight_review(out) + entry
    entry = fighter_momentum(out) + entry
    entry = fighter_cameras(out) + entry
    entry = fighter_tracking(out) + entry
    entry = carrier_cameras(out) + entry
    entry = carrier_replay(out) + entry
    entry = movie_night(out) + entry
    entry = replay_space() + entry
    entry = memory_room(out) + entry
    entry = replay_views() + entry
    entry = enter_replay(out) + entry
    entry = treasure_room(out) + entry
    entry = treasure_film(out) + entry
    entry = treasure_reveal(out) + entry
    entry = star_atlas(out) + entry
    entry = saved_session(out) + entry
    entry = extraction_trial(out) + entry
    entry = wave_trial(out) + entry
    entry = native_extraction(out) + entry
    entry = extraction_film(out) + entry
    entry = chart_polish(out) + entry
    entry = compare_extraction(out) + entry
    entry = flight_review(out) + entry
    entry = base_modules(out) + entry
    entry = orbital_city(out) + entry
    entry = orbital_scale() + entry
    entry = orbital_scale_review(out) + entry
    entry = engraved_review(out) + entry
    entry = information_mark(out) + entry
    entry = inspection_review(out) + entry
    entry = simulator_review(out) + entry
    entry = service_proposal() + entry
    entry = service_review(out) + entry
    entry = robot_review(out) + entry
    entry = captain_review(out) + entry
    entry = core_review(out) + entry
    entry = shore_trial(out) + entry
    entry = landing_review(out) + entry
    entry = squad_review(out) + entry
    entry = walker_review(out) + entry
    entry = civilization_direction() + entry
    entry = extraction_checkpoint() + entry
    entry = resume_extraction() + entry
    entry = three_civilizations() + entry
    entry = civilization_checkpoint() + entry
    doc = page.document("Aquila Unreal version", "<main>" + entry + "</main>", "aquila-unreal", folder=HERE)
    decide.require_ok(doc, root=out)
    decide.save_questions(doc, folder=HERE)
    questions = HERE / "questions.json"
    if sys.platform == "win32":
        questions.write_bytes(questions.read_bytes().replace(b"\r\n", b"\n"))
    (out / "index.html").write_text(doc, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
