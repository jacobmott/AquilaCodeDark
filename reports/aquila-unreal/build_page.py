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
            if poster:
                return page.figure(poster, f"19.{number}", f"{caption} · Temporary playback removed after review.")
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

    # The flight master belongs to the earlier game-direction review. Keep its
    # still here without importing the other report's footage again.
    evidence = show(local("r19-flash.png", records["flightPoster"]), 1,
                    "Delta in flight · Flash at 8.44 seconds · Temporary playback removed after review.")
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
        poster = media(data["poster"]["file"], f"r{turn}-{key}.png")
        if not clip:
            if turn <= 141:
                note = f"{caption} · Temporary playback removed after review."
                return page.figure(poster, f"{label_turn}.{number}", note) if poster else f"<p>{note}</p>"
            return f"<p>{caption} · Local video unavailable.</p>"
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
        body += "<p>Original playback removed after review.</p>"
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


def mining_handoff():
    result = decide.recap(
        "The iron stacks tell the miner when to stop. That choice was unclear on the first visit.",
        [("Your role", "As the AI core, you choose how many trips the miner makes before the dropship leaves."),
         ("Short stack", "Two trips bring back four iron at either mine."),
         ("Tall stack", "Three trips bring back six iron at lower danger. At higher danger the ship gets hit during liftoff."),
         ("Globe", "Changing mines changes how soon the bomber arrives."),
         ("Lever", "Launch locks the orders. The crew does the rest.")],
        dict(did="Saved the Windows work and the open question about the first mining choice.",
             why="The next session needs to know which part of the prototype was confusing.",
             working="All four prepared browser flights reached their expected outcomes.",
             not_working="Manual controls and browser reload remain unverified. The new order exists only in the prototype.",
             next="Wait for your choice before changing the mine or bringing it to Windows."))
    result += decide.info_thread(
        "aquila-unreal-r169-save", "Saved the session handoff.",
        body_html=(
            '<p><a href="media/mine/index.html" target="_blank" rel="noopener">Open the local mine</a></p>'
            '<p>The last Windows build includes the timber contract, shipyard, guard orders and practice dials. '
            'Mining in Windows still accepts orders during the landing.</p>'
            '<p>The game is closed. The local report stays open. Assets, recordings and playable builds stay on this computer.</p>'),
        short="Handoff")
    result += decide.whats_next(
        "aquila-unreal-r169-next",
        "My recommendation is to show the miner rehearsing each order before launch. Waiting for your choice.",
        short="First visit")
    return page.entry(169, "Mining orders and session handoff", result, when="2026-12-24 UTC")


def last_cut(out):
    # Shared Three.js build and vehicles come from escort_trial above.
    for name in ("quarry.js", "bench.js", "sortie.js", "orders.js", "index.html"):
        url = page.copy_media(HERE / "mine" / name, out, folder="media/mine")
    result = decide.recap(
        "Pick the last load before launch. The same crew can bring six iron home or lose everything during liftoff.",
        [("Early lift", "Two trips. Four iron. Kestrel reaches orbit in 16 seconds."),
         ("Deep cut", "Three trips. Six iron. Getting clear takes 22 seconds."),
         ("Planet", "Tap the globe to switch mines. The last strike lands at 21 or 25 seconds."),
         ("Warning", "Look for an arc over Kestrel or a cross where the bomber will hit."),
         ("Orders", "The left lever locks the plan. The miner handles every trip.")],
        dict(did="Built a playable mine in the local browser.",
             why="You can see the price of one more trip while you can still change your mind.",
             working="I watched four iron escape at high danger. The third load survived only at low danger.",
             not_working="Manual controls and reload remain unverified. Windows and campaign saves stay unchanged.",
             next="Try both stacks before choosing a planet."))
    result += decide.info_thread(
        "aquila-unreal-r168-mine", "Set the return order.",
        body_html=(
            f'<p><a href="{url}" target="_blank" rel="noopener"><strong>Play the mine full size</strong></a></p>'
            f'<iframe loading="lazy" title="Choose the last iron load" src="{url}" '
            'style="display:block;width:100%;height:clamp(390px,58vw,750px);border:0;border-radius:12px"></iframe>'
            '<p>Pick either stack. Watch the clamps close and count the empty bays. '
            'Tap the globe to change the strike time. Pull the lever when ready.</p>'
            '<p>Press 1 for early lift, 2 for a deep cut, P to change planets and Enter to launch. '
            'Drag to look around. Home centers the camera. Space pauses the flight. Enter resets after the outcome.</p>'
            '<p>Watch three flights on a shortened clock. Each uses a fixed attack time. '
            f'<a href="{url}?watch=early" target="_blank" rel="noopener">Early lift</a> · '
            f'<a href="{url}?watch=deep" target="_blank" rel="noopener">One more trip</a> · '
            f'<a href="{url}?watch=quiet" target="_blank" rel="noopener">Same trip at lower danger</a></p>'),
        short="Play the mine")
    result += decide.whats_next(
        "aquila-unreal-r168-next", "After your review, bring the return order to Kestrel’s Windows deck.",
        short="Mining contract")
    return page.entry(168, "The last cut", result, when="2026-12-24 UTC")


def thalsir_comparison(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-thalsir.json").read_bytes())
    _, player = gallery_players(out, 167)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "The deck now shows which vehicle the guard leaves exposed before you launch.",
        [("Armor", "The guard protected the logger. Armor absorbed the bomber hit. Three logs came home."),
         ("Cargo rack", "Same guard order. The bomber destroyed Kestrel with two logs aboard."),
         ("Ramp guard", "Same rack. The guard saved Kestrel but the logger fell. Two logs came home."),
         ("Warning", "Watch the attack path at the lever. An arc means armor holds. A cross marks the vehicle you lose."),
         ("Trade", "On Kedom 4, the lighter bomber let the same rack and escort bring home five logs.")],
        dict(did="Kept the risk visible when you reach for the lever.",
             why="You can still change the plan at the lever. In flight, you can only watch.",
             working="Three flights resumed with the same orders. The wreck left the first crate intact.",
             not_working="Manual controls, other camera angles, reduced motion, speakers and Android remain unchecked.",
             next="I’d try a mining contract next."))
    body = show("compare", 1, "Change the fitting, then move the guard")
    body += (
        "<p>First pair changes only the fitting. Second pair changes only the guard order. "
        "The failed flight plays twice. Impacts run at half speed here.</p>"
        "<p>In <strong>Aquila – Extraction</strong>, press <strong>K</strong> at a founded base. "
        "Choose <strong>2</strong> for Thalsir 3. Press <strong>1</strong> for logger escort or <strong>2</strong> for ramp guard. "
        "<strong>A</strong> fits armor. <strong>C</strong> fits the rack. "
        "Pause before launch to see the attacker the guard misses.</p>"
        "<h3>One fresh Windows campaign</h3>")
    body += show("trip", 2, "From the first battle to both timber deliveries")
    body += (
        "<p>Full trip at normal speed with shorter waits. The first crate revealed three pine logs. Two logs stayed sealed in the next crate. "
        "The contract supplied the ships. The wreck cost the haul. Your own fleet stayed intact.</p>"
        "<p>Direct game orders in isolated saves. Both journals and both original wins stayed intact. "
        "No injected input or separate test scripts.</p>")
    result += decide.info_thread(
        "aquila-unreal-r167-thalsir", "Watch what changes when you move one guard.",
        body_html=body, short="Watch")
    result += decide.whats_next(
        "aquila-unreal-r167-next", "With your go-ahead, try choosing a deeper cut or an earlier return in a browser prototype.",
        short="Next")
    return page.entry(167, "Three ways to face the heavy bomber", result, when="2026-12-24 UTC")


def kestrel_contract(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-kestrel.json").read_bytes())
    _, player = gallery_players(out, 166)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "The dropship Kestrel flies timber contracts in Windows. At a base, press K.",
        [("World", "Kedom 4 sends a light bomber. Thalsir 3 can destroy an exposed ship."),
         ("Guard", "Escort the logger for a bigger haul. Guard the ramp to save the first two logs."),
         ("Fitting", "Armor stops a hit and holds three logs. The rack holds five and leaves the hull exposed."),
         ("Launch", "Pull the left lever. The center dock always belongs to the guard."),
         ("Risk", "Each contract supplies its own crew and equipment. A wreck costs the haul. Your fleet stays intact.")],
        dict(did="Built the accepted browser deck into PvE Extraction.",
             why="Set the crew’s orders before danger starts. Watch them carry out your plan.",
             working="Reloading at 7.2 seconds kept both orders. The crate held five pine logs.",
             not_working="Only flew Kedom 4. Manual controls, reduced motion, long runs, speakers and Android unchecked.",
             next="Try the heavy bomber with armor, then swap in the rack."))
    body = show("deck", 1, "From the fitting deck to the Treasure Room")
    body += (
        "<p>Watch the plates close over both engines. Two log bays open when the rack replaces them. "
        "The drone fires beside each post before settling on watch.</p>"
        "<p>In Windows Start, open <strong>Aquila – Extraction</strong>. At a founded base, press <strong>K</strong>. "
        "Select a planet, drag the guard to a vehicle and pick a fitting. "
        "Or press <strong>1</strong> or <strong>2</strong> for planet, then again for logger or ramp. "
        "<strong>A</strong> fits armor. <strong>C</strong> fits cargo. <strong>Enter</strong> launches.</p>"
        "<p>During flight you can move the camera. Opening the campaign again resumes the same orders. "
        "Keep using the current build for these saves. Open expeditions still take live orders.</p>"
        "<h3>Full trip</h3>")
    body += show("trip", 2, "Fresh campaign, combat, Pax’s yard and Kestrel")
    body += (
        "<p>Same flight in both videos. The shorter video skips the return through the station. "
        "The wood type stays hidden until the crate opens.</p>"
        "<p>Shorter expedition waits. Direct game orders in isolated saves. Both journals and both original wins stayed intact. "
        "I fixed water covering the raid warning in the first trip. No injected input or separate test scripts.</p>")
    result += decide.info_thread(
        "aquila-unreal-r166-kestrel", "One drone can stop only one of the two raiders.",
        body_html=body, short="Watch")
    result += decide.whats_next(
        "aquila-unreal-r166-hold", "Hands-on check still open for both guard posts and the launch lever. Further changes wait for your choice.", short="Next")
    return page.entry(166, "Kestrel takes orders before launch", result, when="2026-12-24 UTC")


def choice_feedback():
    deck = "media/escort/mission.html"
    result = decide.recap(
        "Kestrel changes shape when you fit it. The guard shows who it protects.",
        [("Armor", "Plates close around both engines. Lit seams stay visible. Room for three logs and protection from one hit."),
         ("Cargo", "Two extra log bays slide out. Five logs fit, with no armor."),
         ("Guard", "The drone fires twice at a practice target beside its assigned vehicle."),
         ("Dock", "The center stays a guard dock. Tap it to clear the assignment."),
         ("Launch", "The lever rises on the left when both choices are set.")],
        dict(did="Gave each choice a visible effect on the deck.",
             why="See the trade before committing the crew.",
             working="Practice fire causes no damage. Launch locks the plan until return.",
             not_working="Mouse and touch play unverified. Windows unchanged.",
             next="Compare both setups before sending the crew."))
    result += decide.info_thread(
        "aquila-unreal-r165-deck", "Try the new fittings.",
        body_html=(
            f'<p><a href="{deck}?site=thalsir" target="_blank" rel="noopener"><strong>Open the deck full size</strong></a></p>'
            f'<iframe loading="lazy" title="Fit Kestrel and assign its guard" src="{deck}?site=thalsir" '
            'style="display:block;width:100%;height:clamp(390px,55vw,720px);border:0;border-radius:12px"></iframe>'
            '<p>Watch a choice take effect. '
            f'<a href="{deck}?demo=armor" target="_blank" rel="noopener">Armor and logger escort</a> · '
            f'<a href="{deck}?demo=ramp" target="_blank" rel="noopener">Cargo and ramp defense</a></p>'
            '<p>Both examples stay editable. Use A or C for gear and 1 or 2 for the guard. '
            'Pull the left lever or press Enter to start the timber run.</p>'),
        short="Play")
    result += decide.whats_next(
        "aquila-unreal-r165-next", "Try switching sides on deck. Only launch sends the crew out.", short="Before flight")
    return page.entry(165, "See your choices take effect", result, when="2026-12-24 UTC")


def fitting_cues():
    deck = "media/escort/mission.html?site=thalsir"
    result = decide.recap(
        "Hover over the guard or a fitting to see where it can go.",
        [("Guard", "Two paths show what the drone can protect. Tap it to keep both choices lit."),
         ("Gear", "Armor and the cargo rack sit together beneath Kestrel."),
         ("Mount", "Point at either fitting. Follow the light up to the same clamps on Kestrel’s roof."),
         ("Fit", "Tap one. It moves onto the ship and the other returns to its cradle."),
         ("Launch", "The lever appears once the guard has a job and Kestrel has a fitting.")],
        dict(did="Linked each object to its possible destinations on the deck.",
             why="You should know who can use a part before you fit it.",
             working="The caption names each choice still open. Both orders lock at launch.",
             not_working="Hands-on mouse and touch checks remain open. Windows unchanged.",
             next="Try the deck with both decisions open."))
    result += decide.info_thread(
        "aquila-unreal-r164-fit", "Try Kestrel’s fitting deck.",
        body_html=(
            f'<p><a href="{deck}" target="_blank" rel="noopener"><strong>Play full size</strong></a></p>'
            f'<iframe loading="lazy" title="Choose an escort and a fitting" src="{deck}" '
            'style="display:block;width:100%;height:clamp(390px,55vw,720px);border:0;border-radius:12px"></iframe>'
            '<p>Open with one cue lit. '
            f'<a href="{deck}&amp;focus=guard" target="_blank" rel="noopener">Guard</a> · '
            f'<a href="{deck}&amp;focus=armor" target="_blank" rel="noopener">Armor</a> · '
            f'<a href="{deck}&amp;focus=cargo" target="_blank" rel="noopener">Cargo rack</a></p>'
            '<p>Use 1 or 2 to assign the guard. A fits armor. C fits the rack. Enter launches. '
            'Choose the small globe to change destinations before launch.</p>'),
        short="Play")
    result += decide.whats_next(
        "aquila-unreal-r164-next", "Keep these cues on the fitting deck. The crew still handles the flight.", short="After launch")
    return page.entry(164, "What goes where", result, when="2026-12-24 UTC")


def dropship_name():
    result = decide.recap(
        "The dropship is now Kestrel. Gold means the resource.",
        [("Ship", "Look above the ramp for Kestrel’s name."),
         ("Mount", "One fitting slot on the dropship."),
         ("Armor", "Survive a bomber hit and carry three logs."),
         ("Cargo rack", "Carry five logs without armor."),
         ("Guard", "Choose its assignment separately.")],
        dict(did="Renamed the ship in both local exercises.",
             why="A resource and a ship shared a name.",
             working="Equipment and guard orders still lock at launch in the mission.",
             not_working="The installed Windows build and earlier recordings still call the ship Gold.",
             next="Use Kestrel for this ship going forward."))
    result += decide.info_thread(
        "aquila-unreal-r163-name", "Kestrel has one equipment mount.",
        body_html=(
            '<p><a href="media/escort/mission.html?plan=armor" target="_blank" rel="noopener">'
            'Inspect Kestrel with armor fitted</a> · '
            '<a href="media/escort/mission.html" target="_blank" rel="noopener">Choose a mission</a></p>'
            '<p>Tap the cargo rack to replace the armor before launch.</p>'),
        short="Fitting deck")
    result += decide.whats_next(
        "aquila-unreal-r163-next", "The crew’s return conditions remain the next proposed order.", short="Return orders")
    return page.entry(163, "Dropship Kestrel", result, when="2026-12-24 UTC")


def before_launch(out):
    url = page.copy_media(HERE / "escort" / "mission.html", out, folder="media/escort")
    result = decide.recap(
        "Choose a destination. Equip Gold and assign the guard. Pull the lever. Your crew takes it from there.",
        [("Route", "Pick a planet. One system has a heavier bomber."),
         ("Gear", "Armor stops one hit. A cargo rack holds two more logs. Only one fits."),
         ("Orders", "Put the guard beside the logger or Gold. Change your mind freely before launch."),
         ("Launch", "The lever locks the plan. You can move the camera during the run."),
         ("Return", "Only cargo reaching orbit counts here. Refit after the outcome.")],
        dict(did="Built a second local exercise around your launch rule.",
             why="The challenge comes from preparing the crew for this particular destination.",
             working="The same guard and loadout stay with the crew through departure or loss.",
             not_working="Windows still takes live commands, including recall. The exercise leaves your saves alone.",
             next="Compare two loadouts against the same bomber."))
    result += decide.info_thread(
        "aquila-unreal-r162-go", "Try the mission here.",
        body_html=(
            f'<p><a href="{url}" target="_blank" rel="noopener"><strong>Open the mission full size</strong></a></p>'
            '<p>Choose a planet. Place the guard. Tap armor or cargo at the front of the deck. Pull the lever.</p>'
            f'<iframe loading="lazy" title="Prepare a timber mission" src="{url}" '
            'style="display:block;width:100%;height:clamp(400px,55vw,720px);border:0;border-radius:12px"></iframe>'
            '<p>With the deck focused, press 1 or 2 for the planet, then 1 or 2 for the guard. '
            'A fits armor. C fits the cargo rack. Esc returns to the chart before launch. Enter launches. '
            'Drag empty space to look around. After the result, Enter starts planning again.</p>'
            f'<p><a href="{url}?plan=cargo" target="_blank" rel="noopener">Edit a prepared loadout</a> or watch two runs on Thalsir 3. '
            'The guard escorts the logger in both. '
            f'<a href="{url}?watch=cargo" target="_blank" rel="noopener">Cargo rack</a> · '
            f'<a href="{url}?watch=armor" target="_blank" rel="noopener">Armor</a></p>'),
        short="Play")
    result += decide.info_thread(
        "aquila-unreal-r162-rule", "Set the return rule before launch, too.",
        body_html=(
            "<p>This trial starts with two logs aboard. Gold takes one more cut if it can, then leaves automatically. "
            "The crew brings only what you fitted. Losing Gold costs the entire load.</p>"
            "<p>For the full game, give each crew its return orders before departure. "
            "A warning during the mission should tell you what the crew is doing. "
            "The existing Windows pickup controls still work in that build.</p>"),
        short="Mission rules")
    result += decide.whats_next(
        "aquila-unreal-r162-next", "Next candidate for the fitting deck. Set the crew’s departure conditions before launch.",
        short="Return orders")
    return page.entry(162, "Before launch", result, when="2026-12-24 UTC")


def escort_trial(out):
    # Standalone miniature exercise. Serve the project's installed library locally.
    folder = "media/escort"
    lib = HERE.parents[1] / "node_modules/three"
    files = ("build/three.module.js", "build/three.core.js", "examples/jsm/geometries/RoundedBoxGeometry.js",
             "examples/jsm/utils/BufferGeometryUtils.js", "LICENSE")
    for relative in files:
        src = lib / relative
        if src.is_file():
            page.copy_media(src, out, folder=folder)
    ready = all((out / folder / Path(f).name).is_file() for f in files)
    for source in ("models.js", "environment.js", "fittings.js", "guidance.js", "demonstration.js", "mission.js", "flight.js", "index.html"):
        url = page.copy_media(HERE / "escort" / source, out, folder=folder)
    panel = (
        f'<p><a href="{url}" target="_blank" rel="noopener"><strong>Open the deck full size</strong></a></p>'
        '<p>Drag the hovering guard to the logger or Gold. Watch both raiders attack. Switch sides to compare.</p>'
        f'<iframe loading="lazy" title="One guard at Salt Reach" src="{url}" '
        'style="display:block;width:100%;height:clamp(360px,55vw,700px);border:0;border-radius:12px"></iframe>'
        '<p>Or select the guard and tap a vehicle. Drag empty space to look around. '
        'Press <b>1</b> for the logger, <b>2</b> for Gold, <b>R</b> to replay or <b>Esc</b> to return the guard. '
        'Space pauses the drill. Home centers the view.</p>'
    ) if ready else "<p>The local 3D library is unavailable on this machine.</p>"
    result = decide.recap(
        "Move one guard to give it a job. See what goes unprotected.",
        [("Deck", "One logger, Gold and one guard drone."),
         ("Escort", "Place the guard on the logger. It follows the machine into the trees."),
         ("Ramp", "Place the guard on Gold. It stays by the ramp."),
         ("Tradeoff", "The same two raiders attack each time. The guard can intercept one."),
         ("Retry", "Move the drone again to change its order.")],
        dict(did="Built a small playable exercise in this report.",
             why="Try giving an order by arranging equipment in the world.",
             working="The guard moves with the machine or holds its post beside Gold.",
             not_working="The Windows campaign has no link to this exercise.",
             next="Try both placements and judge whether this feels like commanding a unit."))
    result += decide.question(
        "aquila-unreal-r161-escort", "How does giving the guard an order this way feel?",
        options=[("keep", "Keep this pattern"), ("refine", "Keep the idea, change the interaction"),
                 ("other", "Try a different approach")], short="Try the guard",
        why="I’d judge it by whether you can predict where the guard will go before the raiders arrive.",
        anchors_html=panel)
    result += decide.info_thread(
        "aquila-unreal-r161-trial", "This is a local browser exercise with original miniatures.",
        body_html=(
            "<p>The rotating rings mark where the guard can go. The guard itself shows which order took effect. "
            "The caption below the deck gives the order and outcome.</p>"
            "<p>The attacks illustrate a choice. They do not predict campaign damage or change your saves. "
            "The rehearsal is silent.</p>"),
        short="About the exercise")
    result += decide.whats_next(
        "aquila-unreal-r161-next", "Try the deck before we apply this idea to other units.", short="Your call")
    return page.entry(161, "One guard, two jobs", result, when="2026-12-24 UTC")


def orders_through_play():
    result = decide.recap(
        "Giving an order should be part of playing Aquila. Arrange your forces, then watch them carry out the plan.",
        [("Place", "Imagine a harvester, two guards and a dropship floating above the fitting deck."),
         ("Escort", "Move both guards beside the harvester. It heads for the trees and they follow."),
         ("Split", "Leave one guard at the ramp. Now only one follows the harvester."),
         ("Risk", "The ship gets protection, but the logger has less help in the forest."),
         ("Mission", "Watch the same choice play out on the ground while you look after the rest of your empire.")],
        dict(did="Added the act of giving orders to the design review.",
             why="You want the depth of managing an empire without constant small commands.",
             working="The fitting deck already lets you choose each walker’s opening role.",
             not_working="The proposed formation exercise is still a design example.",
             next="On the first visit, see whether moving one guard makes the tradeoff clear."))
    result += decide.info_thread(
        "aquila-unreal-r160-play", "The place you leave a guard could tell it what to protect.",
        body_html=(
            "<p>Try moving the harvester after assigning its escort. "
            "The escort should move with it while the ramp guard holds position. "
            "Return a guard to the squad to undo its assignment.</p>"
            "<p>Give the order once. Let it carry across trips until you change it. "
            "Keep quick recall, accessible controls and clear warnings.</p>"),
        short="One possible interaction")
    result += decide.whats_next(
        "aquila-unreal-r160-hold", "Direction recorded. The exact interaction stays open. No gameplay changes.", short="Design")
    return page.entry(160, "Giving orders is part of the game", result, when="2026-12-24 UTC")


def standing_orders():
    result = decide.recap(
        "You’re the AI core. You set standing orders. Your forces carry them out while you’re elsewhere.",
        [("Army", "Give a whole force an order, then make exceptions for individual units."),
         ("Landing deck", "Choose a walker. Put the dropship you want it to protect beside it."),
         ("Rehearsal", "Watch the walker turn away from the road to intercept a drone. See what slips through."),
         ("Hangar", "Decide whether fighters escort the departing crew or chase attackers."),
         ("Weapons bay", "Tell a turret which targets deserve its last few heavy rounds.")],
        dict(did="Recorded standing orders as a central part of playing the AI core.",
             why="You should be able to grow an armada without aiming every gun yourself.",
             working="You can already choose each walker’s opening role before launch.",
             not_working="You can’t yet set lasting orders for a whole army or fleet.",
             next="I’d start on the fitting deck with a rehearsal of Gold’s pickup."))
    result += decide.info_thread(
        "aquila-unreal-r159-orders", "I’d give the player two separate decisions at Salt Reach.",
        body_html=(
            "<p><strong>What should the walker protect?</strong> Favoring drones spared Gold three hits. "
            "All six guards still fell.</p>"
            "<p><strong>When should the squad fall back?</strong> Try having four survivors cover each other back to Gold when Blue lifts. "
            "By Gold’s recall, only one remained.</p>"
            "<p>Let the player change an order and watch the same attack unfold again. "
            "The models should move, fire and react in open space. Keep exact values and the four-second recall warning available.</p>"
            "<p>Design direction only. The new orders and rehearsal are proposals. Campaign unchanged.</p>"),
        short="Standing orders")
    result += decide.whats_next(
        "aquila-unreal-r159-next", "First proposal for the fitting deck. Choose what to protect and watch the tradeoff before launch.", short="Fitting deck")
    return page.entry(159, "Command through standing orders", result, when="2026-12-24 UTC")


def guard_comparison(out):
    data = json.loads((HERE.parents[1] / "Docs/Testing/native-guard-targeting.json").read_bytes())
    _, player = gallery_players(out, 158)
    clip = data["film"]
    result = decide.recap(
        "Giving drones higher priority saved Gold 33 hull points. All six guards fell in both fights.",
        [("Landing", "Two dropships, four harvesters and six guards at Salt Reach."),
         ("Change", "Only guard priority changed, from 0% to 300%."),
         ("First difference", "At wave three, the siege walker aimed at a drone heading toward Gold."),
         ("Cost", "The last guard fell 0.97 seconds earlier with higher priority."),
         ("Cargo", "Blue saved four logs and Gold saved eight both times.")],
        dict(did="Recorded the same landing twice in Forest Practice.",
             why="The earlier comparison also changed firing speed and wave timing.",
             working="The drone went down before it could hit Gold.",
             not_working="The guards were already down to four when the drone appeared.",
             next="I’d let those four start falling back before the third wave."))
    body = player("guards", clip, 1, "Salt Reach · Two landings side by side · 0:55 · Silent", clip["marks"])
    body += (
        "<p><strong>Jump to Close replay.</strong> Watch the drone beside the gate. "
        "On the right, the first shell cuts its health from 46 to 7. "
        "It falls before reaching Gold. On the left it gets through.</p>"
        "<table><thead><tr><th>Guard priority</th><th>Guards left</th><th>Blue hull</th><th>Gold hull</th><th>Logs in orbit</th></tr></thead>"
        "<tbody><tr><td>Standard · 0%</td><td>0 of 6</td><td>300 of 300</td><td>267 of 300</td><td>12</td></tr>"
        "<tr><td>Incoming drones · 300%</td><td>0 of 6</td><td>300 of 300</td><td>300 of 300</td><td>12</td></tr></tbody></table>"
        "<p>The six small bars show individual guard health. The first minute plays at double speed, followed by real time. "
        "The final eight seconds replay the gate at half speed.</p>"
        "<p>Same guns, waves and recall times. No walls. "
        "One landing per setting at Danger 1. No campaign changes or separate test scripts. "
        "Both journals and both original wins stayed intact.</p>"
        "<p>The existing dial uses <a href='https://hypercho.com/dictionary/games/utility-ai'>weighted target selection</a>. "
        "It changes which enemy a guard favors while a dropship remains exposed.</p>")
    result += decide.info_thread(
        "aquila-unreal-r158-guard", "One change of target spared Gold three hits.",
        body_html=body, short="Both landings")
    result += decide.whats_next(
        "aquila-unreal-r158-hold", "I’d try retreat before wave three. Only one guard remained at Gold’s recall. Waiting for your choice.", short="Guard retreat")
    return page.entry(158, "Gold escapes without a hit", result, when="2026-12-24 UTC")


def next_after_recall():
    qid = "aquila-unreal-r157-next"
    choices = [
        ("priority", "Guard targeting", "Record the same landing twice. Give drones closing on the pads higher priority in the second fight."),
        ("retreat", "Guard retreat", "Let surviving guards cover each other as they fall back and board the last ship."),
        ("station", "A second station", "Plan where to build it, what it costs and how it supports another fleet."),
    ]
    result = decide.recap(
        "Blue and Gold saved twelve logs. All six guards fell. I’d try changing which drones they shoot first.",
        [("Place", "Use Forest Practice at Salt Reach."),
         ("Keep", "Same landing, cover, waves, firing speed and recall orders."),
         ("Change", "Turn up only guard priority."),
         ("Watch", "Follow the guns as drones slip around the flank."),
         ("Compare", "Count guards left, damage to each ship and logs in orbit.")],
        dict(did="Checked the last pickup and the earlier guard trial.",
             why="We need to know whether better aim choices can save guards without giving up cargo.",
             working="The practice dial already changes which drones the guards pick.",
             not_working="The earlier trial changed three settings together.",
             next="Choose a comparison, a retreat order or station planning."))
    rows = "".join(
        f'<tr><td>{decide.pick(qid, key, label, mode="single", text=label, mine=key == "priority")}</td>'
        f'<td>{detail}</td></tr>' for key, label, detail in choices)
    result += decide.question(
        qid, "What should we work on next?", options=[], short="Next step",
        why="I’d start with guard targeting. We can try it without making the guns stronger or the waves weaker.",
        anchors_html=(
            "<table><thead><tr><th>Choice</th><th>What we’d do</th></tr></thead>"
            f"<tbody>{rows}</tbody></table>"))
    result += decide.info_thread(
        "aquila-unreal-r157-guards", "Guards picked a different drone than usual three times during the earlier trial.",
        body_html=(
            "<p>They also fired faster against quicker waves. We still don’t know whether targeting alone would save anyone.</p>"
            "<p>Design reference · <a href='https://hypercho.com/dictionary/games/utility-ai'>Hypercho on weighing targets</a>.</p>"),
        short="Guard choices")
    result += decide.whats_next(
        "aquila-unreal-r157-hold", "Waiting for your choice. Scouting stays on hold. No game changes this round.", short="Your call")
    return page.entry(157, "What comes after crew recall?", result, when="2026-12-24 UTC")


def crew_recall(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-crew-recall.json").read_bytes())
    _, player = gallery_players(out, 156)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Blue answers while you watch Gold. The camera stays put until you choose another view.",
        [("Pickup", "After unloading, you have four seconds to call a crew back if another trip remains."),
         ("Answer", "Only the called robot raises its arms and rolls inside."),
         ("Departure", "The ramp closes and engines flare. A hit can still cost you the entire load."),
         ("Bridge", "One stripe for Blue, two for Gold. Each indicator follows its own dropship."),
         ("Recovery", "Only the logs in orbit can come home when you jump.")],
        dict(did="Separated a queued call, acceptance, liftoff and recovery.",
             why="You can keep watching one crew while giving orders to the other.",
             working="Blue brought four logs to orbit. Gold stayed for eight. All twelve reached the Treasure Room.",
             not_working="Manual key timing, camera comfort, speakers and Android remain unchecked.",
             next="Play Blue’s answer at half speed to see its deck robot board."))
    body = show("fleet", 1, "Blue from the forest and Gold from orbit")
    body += (
        "<p>At <strong>0:32</strong> watch Gold’s two stripes. I called Blue with one second left, then switched cameras to see Blue’s robot board. "
        "At <strong>1:02</strong> watch the right armrest for Gold’s second load.</p>"
        "<p>From the ground or orbit, press <strong>J</strong> for Blue or <strong>N</strong> for Gold. "
        "An early press can queue. Wait for acceptance. Let the window close to send that crew back for more. "
        "A full ship leaves automatically.</p>"
        "<p>All six guards fell covering the escape. Blue kept all 300 hull points. Gold made it back with 267. "
        "The deck robots serve the ships. They don’t replace fallen guards.</p>"
        "<p>The first recording showed dark captions and a ramp hiding the signal. "
        "I fixed the lighting, let the robot clear the hinge and moved the indicators clear of the jump control.</p>"
        "<h3>Fresh expedition</h3>")
    body += show("trip", 2, "Combat, Pax’s shop and treasure")
    body += (
        "<p>Same eight crates and six ore as the previous trip. Different loot on opening. Shorter waits. Direct game orders in isolated saves. Both journals and both original wins stayed intact. "
        "No injected input or separate test scripts.</p>"
        "<p><a href='https://hypercho.com/dictionary/games/diegetic-ui'>In-world cues</a> informed the bridge mechanisms. "
        "<a href='https://hypercho.com/dictionary/games/anticipation'>Anticipation</a> shaped the robot’s signal before the ramp moves.</p>")
    result += decide.info_thread(
        "aquila-unreal-r156-recall", "The first crew can escape while the second keeps working under fire.",
        body_html=body, short="Crew recall")
    result += decide.whats_next(
        "aquila-unreal-r156-hold", "Scouting stays on hold. Further changes wait for your choice.", short="Next")
    return page.entry(156, "Blue and Gold answer separately", result, when="2026-12-23 UTC")


def next_after_harvest():
    qid = "aquila-unreal-r155-next"
    choices = [
        ("scout", "Scout Salt Reach", "Follow a scout from the landing pad along the patrol road to the enemy stronghold."),
        ("recall", "Blue and Gold recall", "Have the right crew answer. Show ramp closure, liftoff and safe cargo separately. Keep the four-second prompt."),
        ("station", "A second station", "Plan where to build it and how it could support another fleet."),
    ]
    result = decide.recap(
        "I’d let you scout Salt Reach from orbit before committing your guards.",
        [("Start", "Send a scout ahead or go straight down."),
         ("Patrol", "Watch a patrol moving along the road near the trees."),
         ("Stronghold", "See reserves forming behind the gate that feeds the next wave."),
         ("Choice", "One machine needs more trips. A larger crew draws waves that can destroy the dropship."),
         ("Timing", "Scouting would finish before the ten seconds for giving orders begin.")],
        dict(did="Checked the warnings you get in orbit and on the ground.",
             why="You should know what the larger crew risks while you still have time to plan.",
             working="The game already warns about waves during crew selection.",
             not_working="You can’t scout the route from orbit yet.",
             next="Choose scouting, crew recall or station planning."))
    rows = "".join(
        f'<tr><td>{decide.pick(qid, key, label, mode="single", text=label, mine=key == "scout")}</td>'
        f'<td>{detail}</td></tr>' for key, label, detail in choices)
    result += decide.question(
        qid, "Which part should we work on next?", options=[], short="Next step",
        why="I’d start with scouting. In the same fight, the second trip cost the solo crew its last four guards.",
        anchors_html=(
            "<table><thead><tr><th>Choice</th><th>What we’d do</th></tr></thead>"
            f"<tbody>{rows}</tbody></table>"))
    result += decide.info_thread(
        "aquila-unreal-r155-scout", "The scout would show where the danger comes from without covering the bridge windows.",
        body_html=(
            "<p>Use the road, moving troops and gate machinery. Keep the short warning for anyone who skips the flight. "
            "Check whether you can tell which crew risks the ship with sound off.</p>"
            "<p>Design reference · <a href='https://hypercho.com/dictionary/games/diegetic-ui'>Hypercho on in-world cues</a>.</p>"),
        short="Scout flight")
    result += decide.whats_next(
        "aquila-unreal-r155-hold", "Waiting for your choice. No game changes this round.", short="Your call")
    return page.entry(155, "What comes after the forest comparison?", result, when="2026-12-23 UTC")


def field_comparison(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-harvester-comparison.json").read_bytes())
    _, player = gallery_players(out, 154)

    def show(key, number, title):
        film = run["films"][key]
        return player(key, film, number, title + " · Double speed · Silent", film["marks"])

    result = decide.recap(
        "Pax’s second harvester brought four logs to orbit 30.7 seconds sooner. The larger crew also drew tougher enemies.",
        [("Site", "Salt Reach on Danger 1, with the same cutter and six guards."),
         ("Order", "I paid four supplies, collected the machine and reloaded the shipyard."),
         ("First load", "At 36 seconds the pair had four logs aboard. One machine had two."),
         ("Pickup", "I called the pair back immediately. The solo crew needed a second trip."),
         ("Jump", "Both crews kept all four logs through the jump.")],
        dict(did="Filmed both normal orders and a separate experiment with equal waves.",
             why="Changing crew size also changes which enemies can attack the dropship.",
             working="The pair got clear before the third wave.",
             not_working="One run each. Instant recall leaves out human reaction time.",
             next="Watch the second comparison to see what waiting for another load costs."))
    body = show("campaign", 1, "Normal orders")
    body += (
        "<p>At <strong>0:18</strong> watch the ramps. Both crews started with two cargo spaces free. "
        "The pair needed only one. The clock starts with the descent and stops at orbit.</p>"
        "<table><thead><tr><th>Order</th><th>Four aboard</th><th>Orbit</th><th>Guards left</th><th>Hull left</th></tr></thead>"
        "<tbody><tr><td>One · patrol</td><td>66 s</td><td>73 s</td><td>6 of 6</td><td>300 of 300</td></tr>"
        "<tr><td>Two · waves</td><td>36 s</td><td>42.3 s</td><td>4 of 6</td><td>300 of 300</td></tr>"
        "<tr><td>One · waves, experiment</td><td>66 s</td><td>73 s</td><td>0 of 6</td><td>278 of 300</td></tr></tbody></table>"
        "<p>Normally the solo crew faces a patrol. The larger crew faces repeated attacks that can destroy the dropship. "
        "The pair lost two guards <strong>after</strong> accepting recall.</p>"
        "<h3>What if the solo crew faced those same waves?</h3>")
    body += show("matched", 2, "Same stronghold on both sides")
    body += (
        "<p>Only the left side changes. This recording gives one harvester the same waves, ship vulnerability and escape rules. "
        "Guard counts and health matched across all 635 shared frames. Four guards remained when the pair escaped. Wave three killed the last four solo guards. The dropship took 22 damage but kept all four logs through the jump.</p>"
        "<p>The clocks and counters appear only in the films. The faster side freezes at orbit. "
        "I used game orders in isolated saves. No injected input. Both journals and both original wins stayed intact. "
        "No manual play or separate test scripts.</p>")
    result += decide.info_thread(
        "aquila-unreal-r154-logs", "Two harvesters made one trip. One had to go back into the forest.",
        body_html=body, short="Four logs")
    result += decide.whats_next(
        "aquila-unreal-r154-wait", "I’d keep the price for now. Next I’d make the danger clear before launch. Waiting for your choice.",
        short="Next")
    return page.entry(154, "One harvester versus two", result, when="2026-12-23 UTC")


def next_after_pax():
    qid = "aquila-unreal-r153-next"
    choices = [
        ("harvest", "One harvester versus two", "Record two forest runs. Compare time to orbit, dropship damage and guards left when four logs are safe."),
        ("recall", "Blue and Gold recall", "Have the right crew answer. Show departure and safe cargo separately. Keep the four-second prompt."),
        ("stations", "A second station", "Choose where to expand and what a second station would do for your fleet in that galaxy."),
    ]
    result = decide.recap(
        "I’d take Pax’s extra harvester into a forest fight. Can two machines get four logs home before the next wave?",
        [("Goal", "Four opened logs buy two reusable barricades."),
         ("One machine", "The guards must hold through two trips into the trees."),
         ("Two machines", "Each brings back two logs on the first trip."),
         ("Fair comparison", "Keep the same cutter, forest, guards and wave timing."),
         ("Result", "Count the cargo only when the dropship reaches orbit.")],
        dict(did="Checked what the extra machine changes for a cutter.",
             why="A shorter fight could save guards or spare the ship another wave.",
             working="Pax sells the machine for four supplies. The cutter can then send two together.",
             not_working="We haven’t measured the difference in the same fight yet.",
             next="Choose a field comparison, clearer recalls or station planning."))
    rows = "".join(
        f'<tr><td>{decide.pick(qid, key, label, mode="single", text=label, mine=key == "harvest")}</td>'
        f'<td>{detail}</td></tr>' for key, label, detail in choices)
    result += decide.question(
        qid, "What should we work on next?", options=[], short="Next step",
        why="I’d compare harvesters first. We can see whether the first purchase changes the fight before adjusting prices.",
        anchors_html=(
            "<table><thead><tr><th>Choice</th><th>What we’d do</th></tr></thead>"
            f"<tbody>{rows}</tbody></table>"))
    result += decide.info_thread(
        "aquila-unreal-r153-timber", "The key moment comes when the first two logs reach the ramp.",
        body_html=(
            "<p>Follow the machines from the trees to the ramp. Recall each crew as soon as four logs are aboard. "
            "The dropship can still lose the entire load on its way up.</p>"
            "<p>Proposed comparison only. The current game and prices stay unchanged.</p>"),
        short="Forest comparison")
    result += decide.whats_next(
        "aquila-unreal-r153-hold", "The next pass waits for your choice.", short="Your call")
    return page.entry(153, "What comes after Pax’s shop?", result, when="2026-12-23 UTC")


def floating_yard(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-floating-yard.json").read_bytes())
    _, player = gallery_players(out, 152)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Pax’s shop has only a floor. Pick a floating model and watch it sail over the edge, then grow.",
        [("Shop", "Open space on every side. No walls, stands, shelves or tables."),
         ("Choice", "Four ships and a harvester drift at different heights."),
         ("Launch", "The model pulls back, lifts and glides past the deck lights."),
         ("Size", "The camera follows it into orbit beside the ruler and two service ships."),
         ("Order", "Pax sends a quote and a separate handle floating toward you.")],
        dict(did="Gave each model a path from the shop to open space.",
             why="You can follow your choice from miniature to full size.",
             working="Both purchases survived a reload with fourteen supplies left.",
             not_working="Manual aim, reduced motion, sound, long runs and Android remain unchecked.",
             next="Watch the first launch or jump to the harvester for the smallest comparison."))
    body = show("yard", 1, "Pax’s space shop and five launches")
    body += (
        "<p>Jump to <strong>Battleship launch</strong> at 0:28 to see Pax and the whole deck shrink beside the ship. "
        "On the harvester pass, both service ships fly farther back.</p>"
        "<p>At your base press 6. Click any model. F repeats or ends the pass. "
        "The arrow keys change subjects. Reduced motion opens a steady full-size view.</p>"
        "<p>Click the ship or press H for a quote. The handle or Enter pays or collects. "
        "Use the station ring to go back, the crate for work and the truss for expansion.</p>"
        "<h3>Fresh expedition</h3>")
    body += show("trip", 2, "Campaign, shipyard and treasure")
    body += (
        "<p>The deck vanished early behind the battleship. I kept it in view as it receded. Two full trips with shorter waits. Both journals and both original wins stayed intact. No input injection or separate test scripts.</p>"
        "<p><a href='https://hypercho.com/dictionary/games/anticipation'>Anticipation</a> informed the small pullback before launch. "
        "<a href='https://hypercho.com/dictionary/games/easing-curves'>Easing</a> shaped the move into orbit. "
        "<a href='https://hypercho.com/dictionary/games/scale-reference'>Scale references</a> informed keeping the edge visible as the model leaves.</p>")
    result += decide.info_thread(
        "aquila-unreal-r152-shop", "The model you pick stays in view from the shop to full size.",
        body_html=body, short="Space shop")
    result += decide.whats_next(
        "aquila-unreal-r152-next", "Further changes wait for your take on the launch.",
        short="Review")
    return page.entry(152, "Pax’s floating shop", result, when="2026-12-23 UTC")


def open_workshop(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-pax-workshop.json").read_bytes())
    _, player = gallery_players(out, 151)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Pax works on an open deck. You move between the floating models and his workbench.",
        [("Aisle", "Five models float above separate stands at different depths."),
         ("Orbit", "The ruler stays alongside the keel as you fly around the ship."),
         ("Quote", "The stands lower as a drafting arm lifts the slip."),
         ("Build", "The handle drops when you pay and rises when you can collect."),
         ("Elsewhere", "Future feature reviews check whether the layout still looks flat as you move.")],
        dict(did="Removed the two rows of controls and the menu that followed the orbit camera.",
             why="Putting a flat layout on a wall left the same problem.",
             working="The harvester and corvette survived a reload with fourteen supplies left.",
             not_working="Manual aim, reading comfort, sound, long runs and Android remain unchecked.",
             next="Judge the depth as the camera approaches Pax and returns to the aisle."))
    body = show("yard", 1, "Pax’s workshop and five orbits")
    body += (
        "<p>Jump to <strong>Step over to Pax</strong> to see the camera move past the models.</p>"
        "<p>At your base, press 6. Click a model to inspect it. Use the arrow keys to switch during the orbit. "
        "Click the full-size ship to ask Pax. Click the ruler to return.</p>"
        "<p>Click Pax or press H at the workshop. Read the clamped slip. Back cancels a quote. "
        "Use the handle or Enter to confirm, then again for pickup.</p>"
        "<p>The door leads to the station. The crate gives work and the hoist expands the yard. "
        "Use the wheel to change ships or the wrench to open fitting.</p>"
        "<h3>Fresh expedition</h3>")
    body += show("trip", 2, "Campaign, workshop and treasure")
    body += (
        "<p>I moved the supports and lowered the parked handle after they blocked labels. Three fresh trips with shorter waits. Both journals and both original wins stayed intact. No injected inputs or separate test scripts.</p>"
        "<p>Pax’s glove briefly crosses the distant harvester measurement. The slip and the inspection rail show the same 5.5 m.</p>"
        "<p><a href='https://hypercho.com/dictionary/games/composition'>Composition</a> informed the sightline through the stands. "
        "<a href='https://hypercho.com/dictionary/games/visual-clutter'>Visual clutter</a> informed clearing the view when you approach Pax. "
        "<a href='https://playcraft.space/gallery/patterns/diegetic-controls/'>Physical controls</a> informed the winch.</p>")
    result += decide.info_thread(
        "aquila-unreal-r151-workshop", "The models stay on the deck when you fly outside.",
        body_html=body, short="The workshop")
    result += decide.whats_next(
        "aquila-unreal-r151-next", "Further changes wait for your read on the new layout.",
        short="Review")
    return page.entry(151, "Pax’s open workshop", result, when="2026-12-23 UTC")


def pax_order_desk(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-pax-counter.json").read_bytes())
    _, player = gallery_players(out, 150)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Pax prints a quote beneath the floating models. Check what you’ll have left and pull the lever to pay. "
        "It locks until the order is ready.",
        [("Browse", "The five floating models still open the outside view."),
         ("Ask", "The dish calls Pax. You can also click him or press H."),
         ("Check", "The ticket shows the price, time and remaining supplies."),
         ("Build", "The strip fills beneath the ticket as the yard works."),
         ("Collect", "The raised grip and the word Collect mark a finished order.")],
        dict(did="Replaced the flat row of controls with tools, a ticket and an order lever.",
             why="You wanted the yard to show what each action does.",
             working="Both purchases survived a save and reload.",
             not_working="Hands-on clicks, legibility from other angles and motion comfort remain open.",
             next="Use the quote chapters to compare the two purchases."))
    body = show("yard", 1, "Pax takes two orders")
    body += (
        "<table><thead><tr><th>Order</th><th>Start</th><th>Cost</th><th>Wait</th><th>Left</th></tr></thead>"
        "<tbody><tr><td>Harvester</td><td>26 supplies</td><td>4</td><td>5 s</td><td>22</td></tr>"
        "<tr><td>Corvette</td><td>22 supplies</td><td>8</td><td>8 s</td><td>14</td></tr></tbody></table>"
        "<p>At your base, press 6. Choose a model. H returns to Pax with the quote. "
        "Back cancels it. Picking a different model clears it too. "
        "The lever and Enter confirm a valid quote. Use either again when the order says Ready.</p>"
        "<p>The station tower takes you back. The crate handles work. The plus expands the yard. "
        "The tug selects a docked ship. The wrench opens fitting when there’s no matching hull.</p>"
        "<h3>Fresh expedition</h3>")
    body += show("trip", 2, "Combat, five shipyard views, both orders and treasure")
    body += (
        "<p>The first build stopped because I left part of the counter out of the build copy. "
        "I restored it before launch. In the first trip, Pax covered part of the harvester label. I moved him, darkened the shelves and repeated the trip. Both original wins and both journals stayed intact. "
        "Shorter waits. No separate test scripts. No manual controls, speaker, long session or Android check.</p>"
        "<p><a href='https://hypercho.com/dictionary/games/diegetic-ui'>Hypercho</a> informed the lever. "
        "PlayCraft’s <a href='https://playcraft.space/gallery/patterns/diegetic-controls/'>controls</a> and "
        "<a href='https://playcraft.space/gallery/patterns/diegetic-document/'>records</a> informed the counter and quote. "
        "The labels and keyboard controls stay available without sound or color.</p>")
    result += decide.info_thread(
        "aquila-unreal-r150-pax", "The harvester and corvette leave fourteen supplies after pickup.",
        body_html=body, short="Orders at Pax’s counter")
    result += decide.whats_next(
        "aquila-unreal-r150-next", "Next options are crew recall and comparing one harvester with two. Waiting for your choice.",
        short="Field work")
    return page.entry(150, "Pax’s new counter", result, when="2026-12-23 UTC")


def next_yard_pass():
    qid = "aquila-unreal-r149-next"
    choices = [
        ("counter", "Finish Pax’s counter", "Pax sets the quote beside the chosen model. A separate press confirms the order."),
        ("recall", "Crew recall responses", "Blue or Gold answers the order. A closing ramp shows departure. The load stays at risk until orbit."),
        ("harvest", "Compare one and two harvesters", "Race to four logs under identical waves. Compare time, hull and surviving guards."),
    ]
    result = decide.recap(
        "The yard has five floating models. Picking one starts a moving view over the planet. "
        "The counter still has a flat row of buttons. I’d finish that next.",
        [("Game", "Round 147 is the latest playable build."),
         ("Trip", "The harvester and corvette both arrived."),
         ("Design", "Round 148 added a check for what players can learn from the world itself."),
         ("Ground crews", "The recall response remains a proposal."),
         ("Testing", "Extra test scripts remain paused.")],
        dict(did="Reviewed how Pax shows prices and confirms orders.",
             why="A player needs to know when looking turns into spending.",
             working="The current game already separates inspecting, asking and paying.",
             not_working="The order desk still looks like a menu.",
             next="Choose the next gameplay pass."))
    rows = "".join(
        f'<tr><td>{decide.pick(qid, key, label, mode="single", text=label, mine=key == "counter")}</td>'
        f'<td>{detail}</td></tr>' for key, label, detail in choices)
    result += decide.question(
        qid, "Which gameplay pass should we start next?", options=[], short="Next pass",
        why="I’d finish the counter while the new ship views are fresh.",
        anchors_html=(
            "<table><thead><tr><th>Choice</th><th>What changes</th></tr></thead>"
            f"<tbody>{rows}</tbody></table>"))
    result += decide.info_thread(
        "aquila-unreal-r149-counter", "A corvette order shows where the new design check helps.",
        body_html=(
            "<p>The last trip left 22 supplies after buying the harvester. "
            "Before paying again, the player needs to know what the corvette will leave for the next expedition.</p>"
            "<table><thead><tr><th>At the counter</th><th>Proposed response</th></tr></thead>"
            "<tbody><tr><td>Ask Pax</td><td>Pax slides the quote under the corvette. Read 8 supplies, 8 seconds to build, 14 supplies left.</td></tr>"
            "<tr><td>Change models</td><td>Pax withdraws the quote. Browsing costs nothing.</td></tr>"
            "<tr><td>Confirm</td><td>The order lever locks. The first hull section moves into the berth.</td></tr></tbody></table>"
            "<p>Keep readable prices, the keyboard shortcut and a separate confirmation. "
            "A returning player must see the paid order without hearing Pax or recognizing a color.</p>"
            "<p>Proposed check only. Browse a locked hull, switch back, pay once, then leave and return during construction. "
            "No new build or playtest.</p>"
            "<p><a href='https://hypercho.com/dictionary/games/diegetic-ui'>Hypercho</a> and "
            "<a href='https://playcraft.space/gallery/patterns/diegetic-controls/'>PlayCraft</a> informed the lever. "
            "<a href='https://playcraft.space/gallery/patterns/diegetic-document/'>PlayCraft’s records</a> informed the quote.</p>"),
        short="Pax and the corvette")
    result += decide.whats_next(
        "aquila-unreal-r149-wait", "Gameplay changes wait for your choice.", short="Next feature")
    return page.entry(149, "Back to the shipyard", result, when="2026-12-23 UTC")


def world_cue_review():
    result = decide.recap(
        "For every new or changed game feature, ask during design and again at review, even when nobody mentions UI. "
        "“Can the game world itself communicate what the player needs to know?”",
        [("Start", "Identify the decision, deadline and camera view."),
         ("Skip", "Move on if nobody needs information."),
         ("Look", "Study one relevant example before choosing a display."),
         ("Protect", "Keep exact numbers, accessible warnings and a fallback wherever needed."),
         ("Review", "Record the cue, fallback and what you checked in the usual feature review.")],
        dict(did="Added one shared rule and a short guide to the existing interface notes.",
             why="Players need to know which ship answered even while watching the other crew.",
             working="All three clients have a file route to the same guide.",
             not_working="Fresh client loading and the crew response remain untested.",
             next="Apply the rule to the next feature. No game changes this round."))
    body = (
        "<h3>Example request</h3><p>Let one logging crew head home while the other keeps cutting.</p>"
        "<table><thead><tr><th>Client</th><th>Starting instructions</th></tr></thead><tbody>"
        "<tr><td>Codex</td><td><code>AGENTS.md</code></td></tr>"
        "<tr><td>Claude Code</td><td><code>CLAUDE.md</code> imports <code>AGENTS.md</code>.</td></tr>"
        "<tr><td>Cursor editor and CLI</td><td>Shared root <code>AGENTS.md</code>. No keyword hook required.</td></tr>"
        "</tbody></table>"
        "<p>The task index routes game features to the Hypercho review. Both link to the interface guide.</p>"
        "<h3>Pickup exercise only</h3>"
        "<p>Follow Gold under fire. Keep Blue’s four-second prompt. Press J for Blue or N for Gold. "
        "Only the crew whose order succeeds should answer. A queued order can still fail. "
        "The ramp closes and engines flare during liftoff. The ship can still be hit. "
        "Count that load aboard the flagship only when the dropship reaches orbit intact. The flagship still needs to escape.</p>"
        "<p>Repeat from orbit, muted and looking away. Can the player identify Blue and act before time runs out? "
        "Keep names, stripes, keys and countdowns readable without color.</p>"
        "<h3>Files and checks</h3>"
        "<table><thead><tr><th>Change</th><th>Files</th></tr></thead><tbody>"
        "<tr><td>Rule and task index</td><td><code>AGENTS.md</code> · <code>Docs/TaskRoutes.md</code></td></tr>"
        "<tr><td>Review</td><td><code>Docs/Plans/FEATURE_DIALS.md</code> · <code>Docs/Plans/HYPERCHO_COVERAGE.md</code></td></tr>"
        "<tr><td>Guide with six references</td><td><code>knowledge/interface-direction.md</code> · Diegetic design check</td></tr>"
        "<tr><td>Decision and restart</td><td><code>Docs/DECISIONS.md</code> · <code>HANDOFF.md</code> · Unreal checkpoint, restart prompt and archive</td></tr>"
        "</tbody></table>"
        "<p>All six references opened. The new links and the startup size checks passed. "
        "The full check found one existing missing download in the ship guide. That link remains unchanged.</p>"
        "<p>Existing chats can use this line.</p>"
        "<pre>Reread AGENTS.md and the Diegetic design check in knowledge/interface-direction.md before continuing this feature.</pre>")
    result += decide.info_thread(
        "aquila-unreal-r148-design", "The shared question applies even to a request about crew behavior alone.",
        body_html=body, short="Shared feature review")
    result += decide.whats_next(
        "aquila-unreal-r148-next", "The pickup exercise remains a proposal. Gameplay work waits for your choice.",
        short="Design only")
    return page.entry(148, "Can the world tell the player?", result, when="2026-12-23 UTC")


def showroom_orbits(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-shipyard-orbits.json").read_bytes())
    _, player = gallery_players(out, 147)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Pick one of five floating models. The camera moves in and circles the full-size ship or harvester above the planet. "
        "A ruler shows its length. The two yellow ships stay 20 metres long.",
        [("Models", "Four ships and one harvester replace the catalog buttons."),
         ("Camera", "Each choice starts an eight-second pass by default."),
         ("Size", "The ruler gives the length even when you’re looking along the hull."),
         ("Details", "Price and build time float beside the model."),
         ("Buying", "Ask Pax for a quote before paying.")],
        dict(did="Replaced the five shipyard buttons with floating models.",
             why="You wanted to judge size while the camera moves around each choice.",
             working="The full trip shows five passes, then construction and delivery of a harvester and a corvette.",
             not_working="Manual clicks, keyboard controls and camera comfort still need hands-on review.",
             next="The chapter buttons jump to each choice."))
    body = show("yard", 1, "Five models over the planet")
    body += (
        "<p>The camera travels a 102-degree arc from the engine side toward the bow. "
        "Two yellow service ships bank alongside each hull. They fly farther behind the 5.5 m harvester, so they look smaller despite being longer. "
        "The ruler shows the actual length at each viewing distance.</p>"
        "<table><thead><tr><th>Action</th><th>Control</th></tr></thead><tbody>"
        "<tr><td>Choose</td><td>Press 6 at your base. Click a floating model or use Left and Right.</td></tr>"
        "<tr><td>Switch</td><td>Choose another model during the pass.</td></tr>"
        "<tr><td>Repeat or return</td><td>F starts the pass at the counter and ends it early outside.</td></tr>"
        "<tr><td>Change speed</td><td>Press F10. In Travel, set Ship flyby to 5–15 seconds. Reduced motion holds a still view.</td></tr>"
        "<tr><td>Buy</td><td>Press H for a quote at Pax’s counter. Enter pays. Press Enter again when ready to collect.</td></tr>"
        "</tbody></table>"
        "<h3>Fresh expedition</h3>")
    body += show("trip", 2, "Combat, all five views, orders and treasure")
    body += (
        "<p>Both orders delivered. Fourteen supplies left and eight crates still sealed at pickup. "
        "Shorter waits. I fixed a dark crescent on the planet and moved the service ships clear of the harvester specs. "
        "One recording reached its 19-minute limit after delivery. I extended the full trip recording limit and started again. "
        "Both journals and original wins stayed intact. No separate test run. "
        "Manual controls, camera comfort, speakers, long sessions and Android remain unchecked.</p>"
        "<p>Hypercho’s <a href='https://hypercho.com/dictionary/games/scale-reference'>scale reference</a> informed the paired service ships. "
        "<a href='https://hypercho.com/dictionary/games/cinematic-camera'>Cinematic camera</a> informed the arc. "
        "<a href='https://hypercho.com/dictionary/games/composition'>Composition</a> informed the floating specs.</p>")
    result += decide.info_thread(
        "aquila-unreal-r147-yard", "Each floating model opens its own moving view above the planet.",
        body_html=body, short="Five automatic orbits")
    result += decide.whats_next(
        "aquila-unreal-r147-next", "Hands-on camera comfort remains open. Further test scripts stay paused.",
        short="Camera comfort")
    return page.entry(147, "Floating models and automatic orbits", result, when="2026-12-23 UTC")


def ship_size_comparison(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-shipyard-scale.json").read_bytes())
    _, player = gallery_players(out, 146)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "I cut the extra yard preview from routine checks. The full trip already shows all six views. "
        "The first ten seconds below compare four ships at one berth.",
        [("Scope", "Aquila has 96 Unreal test groups."),
         ("This pass", "Only the preview ran before the pause."),
         ("Time", "Script time crossed 5% during the yard preview."),
         ("Cut", "Use the full trip for ship sizes. Save the broad suite for wider changes."),
         ("Keep", "Every launch still protects both journals and both original wins.")],
        dict(did="Audited the tests and put all four ships at the same distance from Pax.",
             why="An extra launch repeated six views already in the trip.",
             working="The fresh trip showed the size changes, flyby and delivery of both orders.",
             not_working="The separate preview timed out before the yard. Further test scripts remain paused.",
             next="Use the trip for visual checks. Group related checks when the rules change."))
    body = (
        "<h3>Where the time went</h3>"
        "<p>Unreal listed 2,014 available tests, including engine tests. The preview selected one. "
        "It timed out before the yard. I closed its isolated process after shutdown stalled.</p>"
        "<table><thead><tr><th>Earlier run</th><th>Tests in one launch</th><th>Time in engine log</th></tr></thead><tbody>"
        "<tr><td>Round 144 preview</td><td>1</td><td>30.442 s</td></tr>"
        "<tr><td>Round 144 gameplay</td><td>15</td><td>22.674 s</td></tr>"
        "<tr><td>Round 145 preview</td><td>1</td><td>24.431 s</td></tr></tbody></table>"
        "<p>The alert came at 48.8 seconds of 887.5 seconds, or 5.50%. "
        "Including shutdown, I counted 179 seconds of 1,018 seconds at that point. "
        "No retry or further test scripts. The requested recording runs separately.</p>"
        "<h3>What runs when</h3>"
        "<table><thead><tr><th>Area</th><th>Count</th><th>Use</th></tr></thead><tbody>"
        "<tr><td>Unreal</td><td>96 groups</td><td>Only the affected systems.</td></tr>"
        "<tr><td>Tool tests</td><td>16 files</td><td>Only when that tool changes.</td></tr>"
        "<tr><td>Browser models, interface and browser checks</td><td>32 files</td><td>Separate web work.</td></tr>"
        "<tr><td>Report prototypes</td><td>4 files</td><td>Only when those prototypes change.</td></tr></tbody></table>"
        "<p>Keep payment, reload and duplicate delivery checks for order changes. Group compatible checks in one launch. "
        "I found three matching web test files in the templates. They add no Unreal runtime. No tests deleted.</p>"
        "<h3>Ship sizes at the counter</h3>")
    body += show("yard", 1, "Ship sizes at the counter · Cutter through battleship")
    body += (
        "<p>Press <b>6</b> at your base. Use <b>Left</b> and <b>Right</b> to switch ships. "
        "The cutter spans 226 metres. The battleship spans 1,280.</p>"
        "<p>Choose <b>5.5 m harvester</b> below the player to see it beside Pax. "
        "The cutter stays in sight. The order card lists cargo and crew separately.</p>"
        "<p>The yellow tender above Pax sits much closer and looks larger than the cutter. "
        "The battleship mast touches the top edge.</p>"
        "<h3>Full expedition</h3>")
    body += show("trip", 2, "Fresh trip · Combat, orders and treasure")
    body += (
        "<p>The harvester and corvette arrived with 14 supplies left and eight crates still sealed. "
        "Shorter waits. Both journals and original wins stayed intact. No manual play, speaker, endurance or Android check.</p>"
        "<p>Hypercho’s <a href='https://hypercho.com/dictionary/games/scale-reference'>scale reference</a> informed the shared deck. "
        "<a href='https://hypercho.com/dictionary/games/leading-lines'>Leading lines</a> informed the row of lights toward the berth. "
        "Aquila supplied the measurements.</p>")
    result += decide.info_thread(
        "aquila-unreal-r146-yard", "I dropped the extra shipyard launch from routine checks. The full trip covers those views.",
        body_html=body, short="Test audit and ship sizes")
    result += decide.whats_next(
        "aquila-unreal-r146-next", "Further automated checks stay paused. The next visual pass can use its required playthrough.",
        short="Test scripts paused")
    return page.entry(146, "Test audit and ship sizes", result, when="2026-12-23 UTC")


def open_space_yard(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-open-shipyard.json").read_bytes())
    _, player = gallery_players(out, 145)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Pax shows each ship at full size in orbit behind him. "
        "Watch the little service craft beside the cutter, then beside the battleship. "
        "Press F to fly along the hull.",
        [("Size", "The cutter spans 226 metres. The battleship spans 1,280."),
         ("Distance", "The larger ships sit farther out in space."),
         ("Scale", "Each yellow service craft stays 20 metres long."),
         ("Inspection", "The camera travels from stern to bow and returns to Pax."),
         ("Construction", "The service craft weld the hull in orbit. The harvester keeps its smaller bay.")],
        dict(did="Moved the ships into open space behind Pax.",
             why="You wanted to see the real size of the ship you’re buying.",
             working="All four ships appeared. The battleship flyby returned to the counter. Both orders survived a reload.",
             not_working="Manual controls and camera comfort still need a hands-on check.",
             next="Compare the ships from the counter or take a closer look."))
    body = show("yard", 1, "Ships in open space · Four hulls and a battleship flyby")
    body += (
        "<p>The battleship pass starts ten seconds in. Choose <b>Assemble in orbit</b> to watch the corvette come together.</p>"
        "<h3>Try it in Extraction</h3>"
        "<table><thead><tr><th>Action</th><th>Control</th></tr></thead><tbody>"
        "<tr><td>Visit Pax</td><td>Press <b>6</b> at your base.</td></tr>"
        "<tr><td>Compare ships</td><td>Click a name or use Left and Right. Locked ships appear too.</td></tr>"
        "<tr><td>Inspect</td><td>Press <b>F</b>. Press it again or Esc to return early.</td></tr>"
        "<tr><td>Set the pace</td><td>Press F10 and choose Travel. Ship flyby takes 5–15 seconds. Default 8. Reduced motion holds a still view.</td></tr>"
        "<tr><td>Order</td><td>Press H for a quote. Enter confirms. Press Enter again when the order is ready.</td></tr>"
        "</tbody></table>"
        "<h3>Full expedition</h3>")
    body += show("trip", 2, "Fresh trip · Combat, shipyard and treasure")
    body += (
        "<p>The cutter returned with eight sealed crates. The harvester and corvette cost twelve supplies together. "
        "After pickup, 14 supplies remained. The first crate opened in the Treasure Room.</p>"
        "<p>Shorter expedition waits. Construction follows playback time. Checks accepted both older dial formats. "
        "Both journals and original wins stayed intact. No manual play, speaker, endurance or Android check.</p>"
        "<p>Hypercho’s <a href='https://hypercho.com/dictionary/games/scale-reference'>scale reference</a> informed the service craft. "
        "<a href='https://hypercho.com/dictionary/games/composition'>Composition</a> informed the low counter. "
        "<a href='https://hypercho.com/dictionary/games/cinematic-camera'>Cinematic camera</a> informed the inspection path. Aquila supplied the hull lengths.</p>")
    result += decide.info_thread(
        "aquila-unreal-r145-yard", "The ships float at their original size behind Pax.", body_html=body, short="Ships in open space")
    result += decide.whats_next(
        "aquila-unreal-r145-next", "Next, I’d compare how quickly one harvester and two bring home four logs. Waiting for your choice.",
        short="Next comparison")
    return page.entry(145, "Ships in open space", result, when="2026-12-23 UTC")


def meet_the_builder(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-shipbuilder.json").read_bytes())
    _, player = gallery_players(out, 144)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Meet Pax in the shipyard. Pick a model, get a price and watch the welding arms work. "
        "You can leave and come back for pickup.",
        [("Visit", "Press 6 at a base in Extraction."),
         ("Browse", "Compare all four ships and the logging machine, including locked models."),
         ("Quote", "Pax shows the cost, build time and what you’ll have left."),
         ("Order", "Each galaxy can build one order at a time, even while you’re away."),
         ("Collect", "Take delivery to fly the ship or send a larger crew.")],
        dict(did="Added a working shipyard with a robot builder.",
             why="A good haul can pay for a stronger fleet in that galaxy.",
             working="Both purchases stayed with your fleet after reloading. All eight crates stayed sealed.",
             not_working="Pax gestures and gives written quotes. No voice yet.",
             next="Compare one machine and two at the same forest."))
    body = show("yard", 1, "Meet Pax · Harvester and corvette")
    body += (
        "<p>Started with 26 supplies. Paid four for the extra machine and eight for the corvette. "
        "After pickup, 14 remained. The new ship took the active berth.</p>"
        "<h3>Try it at your base</h3>"
        "<p>Open <b>Aquila – Extraction</b> from Windows Start. Found a base or return to one. Press <b>6</b>.</p>"
        "<table><thead><tr><th>Action</th><th>Control</th></tr></thead><tbody>"
        "<tr><td>Compare</td><td>Click a model or press Left or Right. Select a locked ship to see its requirements.</td></tr>"
        "<tr><td>Get a quote</td><td>Click Pax or press H. Change models to cancel the quote.</td></tr>"
        "<tr><td>Confirm</td><td>Choose Build or press Enter. The yard charges once.</td></tr>"
        "<tr><td>Pick up</td><td>Return to the same base. Choose Take delivery or press Enter.</td></tr>"
        "<tr><td>Adjust sparks</td><td>F10 opens the dials. Choose Stations, then Welding sparks. Reduced motion keeps them off.</td></tr>"
        "</tbody></table>"
        "<h3>First build times</h3>"
        "<table><thead><tr><th>Model</th><th>Local supplies</th><th>Seconds</th><th>What you get</th></tr></thead><tbody>"
        "<tr><td>Harvester</td><td>4</td><td>5</td><td>One extra machine for this galaxy, up to three per ship.</td></tr>"
        "<tr><td>Cutter</td><td>4</td><td>6</td><td>Six cargo spaces before pods.</td></tr>"
        "<tr><td>Corvette</td><td>8</td><td>8</td><td>Eleven cargo spaces before pods.</td></tr>"
        "<tr><td>Frigate</td><td>16</td><td>10</td><td>Sixteen cargo spaces before pods.</td></tr>"
        "<tr><td>Research battleship</td><td>30</td><td>12</td><td>Twenty-one cargo spaces and the two-ship landing.</td></tr>"
        "</tbody></table>"
        "<p>Ship prices and unlocks stay the same. Harvester price and build times are provisional. "
        "Use this build for saves with an open order or purchased harvester. Earlier builds cannot read them.</p>"
        "<p>Press <b>G</b> at a contested forest. Within ten seconds, <b>J</b> sends two machines with an upgraded cutter. "
        "A corvette or frigate now sends three. <b>L</b> still sends one. <b>U</b> still sends two pairs from a research battleship.</p>"
        "<h3>Full trip</h3>")
    body += show("trip", 2, "Fresh start · Combat, port, shipyard and treasure")
    body += (
        "<p>Shorter waits on the expedition. The assembly clock follows playback time. "
        "The trip ends at the Treasure Room. The upgraded logging crew had a separate game check.</p>"
        "<p>Fifteen groups passed. Both journals and original victories stayed unchanged. "
        "Manual controls, speakers, long sessions and Android remain untested.</p>"
        "<p>Hypercho’s <a href='https://hypercho.com/dictionary/games/diegetic-ui'>physical controls</a> informed the model rail. "
        "Its <a href='https://hypercho.com/dictionary/games/core-loop'>core loop</a> informed reinvesting a haul. "
        "The <a href='https://hypercho.com/dictionary/games/risk-reward'>risk and reward</a> check shaped the remaining budget in each quote.</p>")
    result += decide.info_thread(
        "aquila-unreal-r144-yard", "Watch Pax build a harvester and a corvette at your base.",
        body_html=body, short="Meet Pax")
    result += decide.whats_next(
        "aquila-unreal-r144-next", "I’d compare one harvester with two. Same cutter, forest and guards. Measure time and damage to bring home four logs.",
        short="One saw or two")
    return page.entry(144, "Meet Pax at the shipyard", result, when="2026-12-23 UTC")


def next_expedition():
    qid = "aquila-unreal-r143-expedition"
    choices = [
        ("yard", "Buy another harvester",
         "Spend supplies at the local shipyard. Watch the extra machine roll down the ramp and cut its own tree."),
        ("guards", "Test guard tactics",
         "Repeat the same landing in Forest Practice. Compare defending the ramp with intercepting attackers near the road."),
        ("ore", "Mine copper and silica",
         "Choose the deposit that supplies the missing parts for a hauler or scout. Protect the drill until pickup."),
    ]
    result = decide.recap(
        "I’d start with one upgrade you can see. Bring a haul home, buy another harvester, then watch both machines work together.",
        [("Today", "Your ship determines how many harvesters you can send."),
         ("Shipyard", "A purchase would stay with the fleet in that galaxy."),
         ("Landing", "Each machine would work a different tree and return to the same dropship."),
         ("Risk", "You could lift earlier with enough timber or stay for more under fire."),
         ("Comparison", "Try the same forest with one machine and two. Compare cargo and damage at pickup.")],
        dict(did="Checked where fleet growth could change the next expedition.",
             why="A successful trip should help you take on a harder one.",
             working="Two crews can harvest together and leave at different times.",
             not_working="You cannot buy a harvester separately yet.",
             next="Choose the next feature or practice comparison."))
    rows = "".join(
        f'<tr><td>{decide.pick(qid, key, label, mode="single", text=label, mine=key == "yard")}</td>'
        f'<td>{detail}</td></tr>' for key, label, detail in choices)
    result += decide.question(
        qid, "What should we work on next?", options=[], short="Next expedition",
        why="I’d pick the harvester. You could grow a crew between trips while keeping the same ship.",
        anchors_html=(
            "<table><thead><tr><th>Choice</th><th>What would change</th></tr></thead>"
            f"<tbody>{rows}</tbody></table>"))
    result += decide.info_thread(
        "aquila-unreal-r143-ground", "Last time, both dropships got away with twelve logs between them. All six guards fell.",
        body_html=(
            "<p>For the upgrade, I’d measure when the crew reaches the same timber target with one machine and two. "
            "Keep the same wave schedule and guard orders. Check whether leaving sooner saves guards or hull.</p>"
            "<p>Hypercho’s <a href='https://hypercho.com/dictionary/games/core-loop'>core loop</a> and "
            "<a href='https://hypercho.com/dictionary/games/risk-reward'>risk and reward</a> informed this proposal. "
            "The purchase and comparison are Aquila ideas. No price set.</p>"),
        short="What to compare")
    result += decide.whats_next(
        "aquila-unreal-r143-next", "Waiting for your choice. The Windows game still runs round 141.", short="Your call")
    return page.entry(143, "Growing the ground crew", result, when="2026-12-23 UTC")


def cleanup_walkthroughs():
    record = json.loads((HERE.parents[1] / "Docs/Testing/native-review-cleanup.json").read_bytes())
    total = record["totalBytes"] / 1e9
    removed = record["inventories"]
    d = (removed["d"]["removed"]["bytes"] + record["compilation"]["bytes"]) / 1e9
    c = total - d
    frames = sum(area["types"]["frame"]["count"] for area in removed.values())
    body = decide.recap(
        f"Cleared {total:.1f} GB from Aquila. Kept playable builds, saves, artwork and review notes.",
        [("Drive D", f"Removed {d:.1f} GB including three compiler files."),
         ("Drive C", f"Removed {c:.1f} GB of finished review footage and unused frames."),
         ("History", "Earlier rounds keep their stills and results."),
         ("Game", "Both Start shortcuts keep the round 141 build."),
         ("Check", "Every remaining recording matched its label.")],
        dict(did="Cleared watched walkthroughs through round 141 and leftover compiler files.",
             why="You finished reviewing everything.",
             working="Earlier reports keep their notes and results.",
             not_working="Old playback links no longer play.",
             next="Keep future walkthroughs until you finish watching them."))
    body += decide.info_thread(
        "aquila-unreal-r142-clean", f"Removed {total:.1f} GB of temporary files.",
        body_html=(
            f"<p>Removed 68 watched walkthroughs, their 68 playback copies, 14 intermediate exports and {frames:,} unused frames. "
            "Kept 297 frames used by reports or test records. No unexpected recording losses.</p>"
            "<p>Also cleared three compiler files. The next source build can recreate them.</p>"),
        short="Cleanup")
    body += decide.whats_next(
        "aquila-unreal-r142-next", "Future walkthroughs stay until you finish watching them.", short="Retention")
    return page.entry(142, "Watched walkthroughs cleared", body, when="2026-12-23 UTC")


def live_dials(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-live-dials.json").read_bytes())
    _, player = gallery_players(out, 141)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Press F10 to tune 50 settings while you play. Watch the gate warning jump from three seconds to twelve. "
        "Compare with the original timing without losing your changes. Save three setups.",
        [("Open", "Press F10 or Insert in Extraction or Forest Practice. Waves keep coming."),
         ("Tune", "Choose a group and drag a bar. The amber tick marks the original value."),
         ("Compare", "Q switches one setting. End switches all 50. Press again to return."),
         ("Save", "Hold Shift and press 1, 2 or 3. The number alone restores that setup."),
         ("Close", "Hide the panel to give those keys back to your crew. Your settings stay active.")],
        dict(did="Added nine groups of dials to the Windows game.",
             why="You can try a different warning, camera or sound while the same action continues.",
             working="The saved warning returned during the landing. Both ships escaped. A fresh trip reached the Treasure Room.",
             not_working="Hands-on controls, camera comfort and sound still need checking.",
             next="Try a single change during play and switch back to judge it."))
    body = show("fleet", 1, "Live dials · Two dropships at Salt Reach")
    body += (
        "<p>Choose <b>Load setup 1</b>. The warning appears above the harvesters with more than nine seconds left. "
        "<b>Compare all</b> hides it because the original warning starts at three seconds. "
        "<b>Resume live</b> brings it back. The same wave is still coming.</p>"
        "<p>Blue escaped with four logs and Gold with eight. Both hulls matched the previous run. All six guards fell. The sealed haul revealed twelve cedar logs at home.</p>"
        "<h3>Try it in Windows</h3>"
        "<p>Start <b>Aquila – Extraction</b> or <b>Aquila – Forest Practice</b>. Set dials in the menu or during play. "
        "Choose gestures and voices before a call. The panel closes during voiced meetings.</p>"
        "<table><thead><tr><th>Action</th><th>Control</th></tr></thead><tbody>"
        "<tr><td>Open or hide</td><td>F10 or Insert. Escape closes the panel first.</td></tr>"
        "<tr><td>Choose</td><td>Click a tab or use Page Up and Page Down. Up and Down select a row.</td></tr>"
        "<tr><td>Adjust</td><td>Drag, scroll or press Left and Right. Shift plus Left or Right moves five steps.</td></tr>"
        "<tr><td>Compare</td><td>Q for one dial. End for the whole panel. Press again to return.</td></tr>"
        "<tr><td>Reset</td><td>Right-click or Backspace resets one dial. Shift and Backspace reset that group.</td></tr>"
        "<tr><td>Store and recall</td><td>Shift and a number from 1 to 3 saves a setup. The number alone loads it.</td></tr>"
        "</tbody></table>"
        "<p>Current values save locally, separate from your campaign. A <b>Session only</b> notice means changes may last only until exit. "
        "The ten Forest Practice dials still handle experimental combat rules. "
        "In practice, use those for ground warnings, early orders and hit detail. Hide the main panel first.</p>"
        "<h3>All 50 settings</h3>"
        "<p>Hypercho supplied ideas including <a href='https://hypercho.com/dictionary/games/telegraphing'>early warnings</a>, "
        "<a href='https://hypercho.com/dictionary/games/input-buffering'>early presses</a>, "
        "<a href='https://hypercho.com/dictionary/games/camera-smoothing'>camera smoothing</a> and "
        "<a href='https://hypercho.com/dictionary/games/spatial-audio'>directional sound</a>. "
        "Combat Duel Lab inspired the comparison and preset controls. I chose the settings and ranges for Aquila.</p>")
    for group in dict.fromkeys(d["group"] for d in run["dials"]):
        rows = [d for d in run["dials"] if d["group"] == group]
        body += (
            f'<details><summary><b>{html.escape(group)} · {len(rows)}</b></summary>'
            "<table><thead><tr><th>Dial</th><th>Effect</th><th>Default</th><th>Range</th><th>Step</th></tr></thead><tbody>")
        for d in rows:
            unit = html.escape(d["unit"])
            body += (
                f'<tr><td>{html.escape(d["label"])}</td><td>{html.escape(d["hint"])}</td>'
                f'<td>{d["default"]:g} {unit}</td><td>{d["minimum"]:g} to {d["maximum"]:g} {unit}</td>'
                f'<td>{d["step"]:g} {unit}</td></tr>')
        body += "</tbody></table></details>"
    body += "<h3>Fresh trip with original settings</h3>"
    body += show("trip", 2, "Fight, repair, build and open a crate")
    body += (
        "<p>Shorter waits. First fight took 443 frames again. The crew collected one supply, then built a corvette with eighteen supplies left.</p>"
        "<p>Fifteen groups of checks passed, including limits, comparisons, presets and protection against conflicting saves. "
        "Both journals and both original wins stayed intact.</p>"
        "<p>The tour changed settings directly in the running game. It shows every group and demonstrates the gate warning. "
        "Other effects still need hands-on review. No keyboard or mouse input was sent. Long sessions and Android remain untested.</p>")
    result += decide.info_thread(
        "aquila-unreal-r141-dials", "F10 opens 50 live dials across the Windows game.",
        body_html=body, short="Game dials")
    result += decide.whats_next(
        "aquila-unreal-r141-next", "Hands-on checks remain for controls, camera comfort and speakers. No decision needed now.",
        short="Remaining checks")
    return page.entry(141, "Game-wide dials", result, when="2026-12-22 UTC")


def systems_pass(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-systems.json").read_bytes())
    media, player = gallery_players(out, 140)

    def forecast_panels():
        views = []
        for number, shot in enumerate(run["forecasts"], 1):
            source = media(shot["file"], f"r140-wave-{number}.png")
            if not source:
                return "<p>Return forecasts unavailable here.</p>"
            figure = page.figure(source, f"140.1{chr(64+number)}", shot["caption"])
            # Show the live forecast at reading size. The viewer still opens the complete frame.
            frame = '<div style="position:relative;overflow:hidden;aspect-ratio:2.6;border-radius:8px">'
            zoom = 'position:absolute;width:350%;max-width:none;left:50%;top:50%;transform:translate(-50%,-88.4%)'
            views.append(figure.replace("<img ", frame + f'<img style="{zoom}" ').replace("<figcaption>", "</div><figcaption>"))
        return '<div class="grid thumbs">' + "".join(views) + "</div>"

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "The first pass covered selected parts of the game. This time I followed 18 actions through Aquila. "
        "When you’re deciding whether to stay for more wood, both crews can compare their return against the next attack.",
        [("Landing", "See whether a ship could beat the next wave before you call it back."),
         ("Combat", "Check how much time a repair would leave before the next attack."),
         ("Stations", "Check what the next ship needs and how much stock a purchase would leave."),
         ("Workshop", "See what you can rebuild with the parts on hand."),
         ("Travel", "Boarding can remember a slightly early press while you approach the same entrance.")],
        dict(did="Applied useful Hypercho ideas wherever I found the same problem in current Windows play.",
             why="The same decision should have the same clues whichever ship or crew you follow.",
             working="The crew brought home twelve logs. The workshop replaced both robots. Two fresh trips reached the Treasure Room.",
             not_working="Several changes still need hands-on checks, especially camera movement, boarding and sound.",
             next="Check the last step into a lift, a turn near a wall and the direction of a distress call."))
    body = show("fleet", 1, "Two ships · Gold’s last pickup")
    body += forecast_panels()
    body += (
        "<p>Choose <b>Eight logs on Gold</b>. Between 1:02.8 and 1:03.8, watch Gold lose its lead over wave four. "
        "Blue already has four logs in orbit. Gold escaped with eight. All six guards fell. "
        "A lead measures time. Enemies already on the ground can still hit the ship. The old guard counter still uses the plural at one.</p>"
        "<h3>Repairs, stock and treasure</h3>")
    body += show("trip", 2, "Final trip · Fight, repair, build and open a crate")
    body += (
        "<p>Choose <b>Service the ship</b>. At 0:52.3 one pack buys a repair, leaving 92.9 seconds before wave two. "
        "At 1:28.4 the recycler offers one supply. The new total of 26 survived a reload. "
        "At 1:37 the corvette costs eight and leaves eighteen.</p>"
        "<h3>Replacing a lost crew</h3>")
    body += show("shop", 3, "Workshop · Magazine, fighter loss and replacement")
    body += (
        "<p><b>Scout recipe</b> shows four iron left after the rebuild. <b>Hauler recipe</b> uses those four and two copper. Watch the press lights as each job advances. "
        "The workshop run preceded the final wording fixes.</p>"
        "<h3>How far this went</h3>"
        "<p>Hypercho describes the techniques. I chose the timings, colors and rules for Aquila. "
        "The ten practice dials stay separate from campaign saves. No new dials this round.</p>"
        "<table><thead><tr><th>Dictionary idea</th><th>Where it applies</th><th>Evidence this round</th></tr></thead><tbody>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/telegraphing'>Telegraphing</a></td>"
        "<td>Recall forecasts cover logging, mining, practice and the orbital view. Jump warnings name outstanding ships.</td>"
        "<td>Two crews filmed. Timing checked on both sides of wave four.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/cooldown'>Cooldown</a></td>"
        "<td>The repair lamp and order check the same deadline, spare parts and damage.</td>"
        "<td>One tick left works. Zero ticks left blocks the job.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/risk-reward'>Risk and reward</a></td>"
        "<td>Fittings, freight, new hulls, rescue and workshop orders show costs or risks before commitment.</td>"
        "<td>Station and workshop filmed. Rescue and freight previews still need a look.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/value-hierarchy'>Visual priority</a> and "
        "<a href='https://hypercho.com/dictionary/games/impact-effects'>impacts</a></td>"
        "<td>Bridge damage shows the struck side. Fighter weapons distinguish a shared delay from an empty magazine. "
        "Replay shots follow the incoming hit.</td><td>Combat checks passed. These views still need visual review.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/input-buffering'>Input buffering</a> and "
        "<a href='https://hypercho.com/dictionary/games/camera-look-ahead'>camera lead</a></td>"
        "<td>A lift or shuttle remembers a press for up to 0.15 seconds. Walking cameras pull in near walls. "
        "Ferry and taxi views look ahead during travel.</td><td>Built. No manual control or comfort check.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/spatial-audio'>Spatial audio</a> and "
        "<a href='https://hypercho.com/dictionary/games/anticipation'>anticipation</a></td>"
        "<td>A distress call signals direction. The speaking hologram prepares each gesture and settles afterward.</td>"
        "<td>Built. No speaker check or new conversation recording.</td></tr></tbody></table>"
        "<h3>First trip for comparison</h3>")
    body += show("first", 4, "Earlier trip · Before the count and timing fixes")
    body += (
        "<p>At 0:52.3 the first repair card used a plural for one pack. "
        "The final build also shows a margin under a tenth of a second when only one tick remains. "
        "Both trips used shorter waits. The first fight took 443 frames each time.</p>"
        "<h3>Where to play</h3>"
        "<p>Windows Start has <b>Aquila – Extraction</b> and <b>Aquila – Forest Practice</b>. "
        "Both open the latest local build. Earlier standalone shortcuts keep their original versions.</p>"
        "<p>Fourteen groups of combat and economy checks passed. Both journals and both original wins stayed intact. "
        "Long sessions and Android remain untested.</p>")
    result += decide.info_thread(
        "aquila-unreal-r140-actions", "The first pass was selective. This pass followed 18 actions across the Windows game.",
        body_html=body, short="How far it went")
    result += decide.whats_next(
        "aquila-unreal-r140-next", "Hands-on checks remain for boarding, camera comfort and sound. Future features will include older modes with the same problem.",
        short="Remaining checks")
    return page.entry(140, "Following 18 player actions", result, when="2026-12-22 UTC")


def game_wide(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-techniques.json").read_bytes())
    _, player = gallery_players(out, 139)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "I started with forest practice. I’ve now applied useful techniques to regular missions, battles, construction and deliveries. "
        "Aquila’s shared instructions now cover future features and older parts of the game that face the same problem.",
        [("Ground", "Gate lights warn both mining and logging crews three seconds ahead."),
         ("Recall", "An order sent up to a fifth of a second early waits for pickup."),
         ("Combat", "Ships, fighters and turrets give clues about when they can fire again."),
         ("Station", "Shipbuilding shows what you’ll have left or how much more you need."),
         ("Future work", "Each feature review now looks for other places the same technique could help.")],
        dict(did="Applied techniques from Hypercho beyond the forest practice window.",
             why="You should get the same warning wherever the same danger appears.",
             working="Both dropships made it back with twelve logs between them. The next trip reached the Treasure Room.",
             not_working="Manual early recalls still need a hands-on check. The guard targeting experiment stays in practice.",
             next="Compare guard choices while keeping firing speed, recall timing and enemy waves steady."))
    body = show("trip", 1, "Full trip · Orbit, salvage, construction and treasure")
    body += (
        "<p>Choose <b>Wave one</b>. At 0:34, watch the small diamonds beside the health bars on both sides. "
        "A closed diamond means the gun can fire. Pause at <b>1:37</b>, before the purchase. The corvette costs eight supplies and leaves eighteen.</p>"
        "<h3>Two ships at Salt Reach</h3>")
    body += show("fleet", 2, "Forest defense · Blue and Gold")
    body += (
        "<p>Jump to <b>Stow the logs</b>. The wave countdown stays visible inside the loading bay. "
        "Choose <b>Call Gold back</b> to follow the second ship into its climb.</p>"
        "<h3>Where the techniques went</h3>"
        "<p>Each link opens the Hypercho entry. The times, colors and controls are choices for Aquila.</p>"
        "<table><thead><tr><th>Technique</th><th>In play</th></tr></thead><tbody>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/telegraphing'>Telegraphing</a></td><td>Forest and mine gates signal three seconds before an attack. "
        "The <a href='https://hypercho.com/dictionary/games/diegetic-ui'>orbital clock</a> marks the last five seconds in amber.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/utility-ai'>Threat scoring</a> and <a href='https://hypercho.com/dictionary/games/off-screen-indicators'>off-screen indicators</a></td><td>An arrow points to the most urgent threatened ship outside your view. "
        "A hit takes priority over a nearby attacker. I haven’t seen that arrow trigger in this run.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/input-buffering'>Input buffering</a></td><td>Call a dropship from the ground or orbit up to 0.2 seconds before pickup. "
        "The ship still has to survive until loading finishes.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/camera-look-ahead'>Camera look-ahead</a></td><td>The crew camera follows a climb. The wide view stays with the pads.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/impact-effects'>Impact effects</a></td><td>Timber sheds chips. Armor scatters sparks along the plate. Shields ripple.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/cooldown'>Cooldown</a> and <a href='https://hypercho.com/dictionary/games/anticipation'>anticipation</a></td><td>A diamond closes when an orbital gun finishes reloading. Fighters light the next firing port. "
        "Arena turrets show reload progress.</td></tr>"
        "<tr><td><a href='https://hypercho.com/dictionary/games/risk-reward'>Risk and reward</a> and <a href='https://hypercho.com/dictionary/games/easing-curves'>easing</a></td><td>Construction previews remaining stock. Workshop orders show time to handoff. "
        "The Treasure Room shuttle slows into stops and shows time left in each stage.</td></tr></tbody></table>"
        "<h3>Where to play</h3>"
        "<p>Use <b>Aquila – Extraction</b> in Windows Start for the current game. "
        "<b>Aquila – Forest Practice</b> keeps ten adjustable dials. "
        "Changing guard priorities could alter previously saved fights. That experiment stays separate.</p>"
        "<h3>What I checked</h3>"
        "<p>The full trip uses shorter waits. Both recordings match the earlier chapter times. "
        "The first battle still ended after 443 frames with full hull and 89.3 shield. "
        "Eight groups of combat and economy checks passed. Both journals and original wins stayed intact.</p>"
        "<p>No manual input, speaker, long-session or Android checks. "
        "I haven’t seen the mine, workshop, shuttle, patrol, arena or fighter changes in play yet.</p>"
        "<h3>Other areas reviewed</h3>"
        "<p>I kept the scouting preview, the warning before an ambush and the robot press moving with construction. "
        "The walking camera already checks walls. Replay cameras already aim ahead of a crossing. "
        "These are existing Aquila features. I found them in the code.</p>"
        "<h3>Future features</h3>"
        "<p>Look up each new problem in the live dictionary. Check older modes that share it. "
        "For future stations, I’d preview how buying a ship affects the next upgrade. "
        "Record what changed, what a dial could adjust and how to compare it.</p>")
    result += decide.info_thread(
        "aquila-unreal-r139-techniques", "Hypercho techniques now reach regular missions, combat and the shipyard.",
        body_html=body, short="Across Aquila")
    result += decide.whats_next(
        "aquila-unreal-r139-next", "I’d compare guard targeting alone before changing campaign combat. Waiting for your call.",
        short="Guard choices")
    return page.entry(139, "Techniques across Aquila", result, when="2026-12-22 UTC")


def forest_practice(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-forest-practice.json").read_bytes())
    _, player = gallery_players(out, 138)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Open Aquila – Forest Practice from Windows Start. Tune the fight as it happens. "
        "Calling Gold one second earlier saved 11 hull. Both crews still brought home twelve logs together.",
        [("Defense", "Guards can favor drones closing on the landing pads."),
         ("Warning", "Lights count down to the next wave at the stronghold."),
         ("Orders", "A ship can hold an early recall until its rack fills."),
         ("Camera", "Follow one dropship through its climb or stay with the other crew."),
         ("Practice", "Ten dials and three personal setups stay separate from the campaign.")],
        dict(did="Added a Windows practice landing with two ships and four harvesters.",
             why="Try a change in the same fight and see what it costs.",
             working="An earlier order got Gold clear before wave four with more hull left.",
             not_working="All six guards fell in both runs. Manual controls still need a hands-on check.",
             next="I’d warn you when a drone reaches the other pad while you’re watching a saw."))
    body = show("practice", 1, "Salt Reach · Six moments from forest practice")
    body += (
        "<h3>One second changed the return</h3>"
        "<p>Same Danger 1 forest, six guards and four harvesters. Blue left with four logs. "
        "Only Gold’s wait after the second load changed.</p>"
        "<table><thead><tr><th>Setup</th><th>Wait</th><th>Gold in orbit</th><th>Wave</th><th>Gold hull</th><th>Logs safe</th></tr></thead><tbody>"
        "<tr><td>1 · Stock</td><td>1.5 s</td><td>73.83 s</td><td>4</td><td>267</td><td>12</td></tr>"
        "<tr><td>2 · Earlier</td><td>0.5 s</td><td>72.83 s</td><td>3</td><td>278</td><td>12</td></tr>"
        "</tbody></table><p>No guards survived either run.</p>"
        "<h3>Try the techniques from Hypercho</h3>"
        "<p>Open <b>Aquila – Forest Practice</b> from Windows Start. "
        "Choose a setup, then press <b>R</b> to replay the landing. <b>Space</b> pauses or resumes.</p>"
        "<table><thead><tr><th>Setup</th><th>What to watch</th></tr></thead><tbody>"
        "<tr><td>3 · Signal<br>Telegraphing and impacts</td><td>Press <b>F2</b>. Amber lights fill toward the center before the gate opens. "
        "Hull and wall hits throw fragments where shots land.</td></tr>"
        "<tr><td>4 · Guard<br>Target scoring</td><td>Press <b>F7</b>. Guards weigh how close attacking drones are to the pads. "
        "Green corners show a target lock. Three redirects recorded with faster guard fire and waves.</td></tr>"
        "<tr><td>5 · Crews<br>Camera look-ahead</td><td>Follow Blue with <b>F3</b> or Gold with <b>F4</b>. "
        "Extra speed starts on repeat trips. The camera leads each ship during lift-off.</td></tr>"
        "<tr><td>6 · Rush</td><td>Waves arrive faster. Try <b>Y</b> in the first ten seconds for timber cover. "
        "Press <b>F8</b> to watch the walls.</td></tr>"
        "<tr><td>7 · Manual<br>Input buffering</td><td>Call Blue with <b>J</b> or Gold with <b>N</b> up to one second early. "
        "The order waits for that ship’s pickup. <b>P</b> switches automatic recall.</td></tr>"
        "</tbody></table>"
        "<h3>Change one thing at a time</h3>"
        "<table><thead><tr><th>Action</th><th>Controls</th></tr></thead><tbody>"
        "<tr><td>Tune</td><td>Drag a bar or use the arrow keys. <b>Q</b> compares one dial with its original value. "
        "<b>Backspace</b> restores all originals.</td></tr>"
        "<tr><td>Watch</td><td><b>Z</b> slows to quarter speed. <b>X</b> runs four times faster. "
        "<b>H</b> hides the dials. <b>F1</b> shows both pads.</td></tr>"
        "<tr><td>Save</td><td>Hold <b>Shift</b> and press <b>8</b>, <b>9</b> or <b>0</b>. "
        "Press that number alone to recall the setup. <b>Esc</b> exits.</td></tr>"
        "</tbody></table>"
        "<p>Practice keeps the latest settings. A saved setup reloaded with its dial switch intact. "
        "The fight ends at extraction. No campaign rewards or spending.</p>"
        "<h3>Fresh full trip</h3>")
    body += show("trip", 2, "Normal campaign · Orbit, combat, shipyard and treasure")
    body += (
        "<p>Shorter waits. Eight crates and six ore reached port. One crate yielded six titanium and fifteen copper. Seven stayed sealed. Both journals and both original wins stayed intact. "
        "Mouse and keyboard play, speakers, long sessions and Android remain unchecked.</p>")
    result += decide.info_thread(
        "aquila-unreal-r138-practice", "Ten live dials now change forest defense, harvesting and lift-off in Windows practice.",
        body_html=body, short="Forest practice")
    result += decide.whats_next(
        "aquila-unreal-r138-next", "I’d add a warning for attacks outside the camera view. Waiting for your call.",
        short="Protect the other pad")
    return page.entry(138, "Forest practice with live dials", result, when="2026-12-22 UTC")


def tuning_drill(out):
    # Same-origin, local only. The drill never reads profile files or report answers.
    for source in ("clock.js", "chart.js", "panel.js", "panel.css", "index.html"):
        url = page.copy_media(HERE / "timing" / source, out, folder="media/salt-reach")
    result = decide.recap(
        "Yes. Give each feature a practice mode with live dials. Try the forest clock here. "
        "Switch from Original to Early call and watch Gold clear the gate a second sooner. "
        "Windows gameplay stays unchanged.",
        [("Source", "Hypercho’s Game Dev Dictionary covers 411 techniques in 28 categories."),
         ("Combat Lab", "Its practice window puts 20 techniques on 22 dials."),
         ("Try it", "Play the same landing with two pickup orders."),
         ("Save", "Keep three setups in this browser."),
         ("Next", "I recommend real guards and incoming fire in a separate Windows practice mode.")],
        dict(did="Asked Combat Duel Lab how you tune fights. Built a browser drill with seven dials.",
             why="See how much time the last ship needs before you risk another load.",
             working="Calling Gold one second sooner beats wave four by half a second.",
             not_working="The drill models timing only. It cannot tell you whether a ship survives.",
             next="Choose whether to add the controls to a Windows practice landing."))
    panel = (
        f'<p><a href="{url}" target="_blank" rel="noopener"><b>Open the timing drill full size</b></a></p>'
        '<p>Press <b>Play</b>. Try <b>Original</b>, then <b>Early call</b>. '
        'Press <b>Play</b> again after a finish. Change a dial while the clock runs.</p>'
        f'<iframe title="Salt Reach timing drill" src="{url}" style="display:block;width:100%;height:910px;border:0;border-radius:12px"></iframe>'
        '<p>Turn off Auto recall to give both orders yourself. Use <b>J</b> for Blue and <b>N</b> for Gold. '
        'The clock starts at 32 seconds. Copy settings to share a favorite.</p>')
    result += decide.question(
        "aquila-unreal-r137-practice", "Should I add live dials to a separate Windows practice landing?",
        options=[("native", "Yes, start with forest defense (my recommendation)"),
                 ("browser", "Keep the browser drill for now")],
        why="Real guards, hits and lost loads would show whether the timing feels right. Your campaign would stay separate.",
        anchors_html=panel, short="Try the dials")
    fits = [
        ("Gate", "telegraphing", "Warning lead", "Can you spot the next wave while watching the saw?"),
        ("Pickup", "input-buffering", "Early orders", "Count early calls that still launch the right ship."),
        ("Guards", "utility-ai", "Priority for threats to the ship", "Which guard turns toward a flanking drone?"),
        ("Walls", "line-of-sight", "Wall height", "Check which shots hit timber and which pass over it."),
        ("Guns", "cooldown", "Seconds between shots", "Compare surviving guards and hull damage."),
        ("Walkers", "anticipation", "Time before a strike", "Watch the attacking arm before contact."),
        ("Damage", "impact-effects", "Spark duration", "Tell a hull hit from a hit on the wall."),
        ("Crews", "local-avoidance", "Room between harvesters", "Watch four loaded machines approach two ramps."),
        ("Logging", "secondary-motion", "Grapple settling time", "Follow the last log onto the rack."),
        ("Mine", "risk-reward", "Time per drill load", "Compare a safe pickup with one more trip."),
        ("Orbit", "steering-behaviors", "Fighter turn rate", "Watch for overshoots at the carrier."),
        ("Escort", "flocking", "Wing spacing", "Check whether fighters block each other."),
        ("Camera", "camera-look-ahead", "Distance ahead", "Keep the cutter and its next tree in sight."),
        ("Tracking", "camera-smoothing", "Follow delay", "Follow the grapple through a turn."),
        ("Warnings", "off-screen-indicators", "Edge cue size", "Spot the threatened pad from the forest."),
        ("Cargo", "diegetic-ui", "Rack lighting", "Count loads on the ship without opening a menu."),
        ("Ships", "silhouette-readability", "Roof mark size", "Tell Blue from Gold without color."),
        ("Audio", "dynamic-mixing", "How far saws fade during warnings", "Hear a recall over gunfire."),
        ("Sound", "spatial-audio", "Distance before sound fades", "Locate the other pad by ear."),
        ("Forests", "poisson-disk-sampling", "Tree spacing", "Keep paths clear without thinning the whole forest."),
        ("Worlds", "biome-rules", "Wet ground near trees", "Compare forests along different shores."),
        ("Lake", "shoreline-waves", "Surf strength", "Keep the pad edge visible."),
        ("Treasure", "loot-tables", "Rare wood odds by danger", "Compare many sealed hauls after opening."),
        ("Shipyard", "core-loop", "Cost of another harvester", "Count hauls until a new machine joins the crew."),
        ("Armadas", "difficulty-curve", "Strength of later waves", "Compare which systems a larger fleet can handle."),
        ("Stations", "skill-tree", "Steps before a second station", "Compare expansion with improving the current base.")]
    rows = "".join(
        f'<tr><td><a href="https://hypercho.com/dictionary/games/{term}">{area}</a></td>'
        f'<td>{dial}</td><td>{watch}</td></tr>' for area, term, dial, watch in fits)
    body = (
        '<h3>What Combat Duel Lab told me</h3>'
        '<p>The practice window shows the selected effect, where to look and the original motion. '
        'Arrows adjust it. Q switches it off and back. Z slows time. R restarts with the same dials. '
        'Seven starting setups leave three keys for yours.</p>'
        '<p>Impact changes can take effect on the next hit. A swing already underway keeps its timing. '
        'Saved setups return next session. The lab records dial changes and time spent with each setup. '
        'Its 20 practice techniques have not shipped.</p>'
        '<h3>What the half second means</h3>'
        '<p>In the Windows run, Gold cleared the ground at 73.83 seconds. Wave four began at 73.33 seconds. '
        'Both ships survived. The drill uses that gate as a finish line. It makes no damage prediction.</p>'
        '<p>Gold’s delay changes its next automatic order. An open pickup keeps its original length. '
        'Speed changes affect the remaining work. Bypass restores the starting value. '
        'The drill limits speed to 10–400%. Combat Lab allows larger swings.</p>'
        '<h3>Where I would use dials</h3>'
        '<p>Aquila already calls for a live lookup before game design or coding. '
        'Its hooks suggest categories. They do not load the whole dictionary. '
        'I scanned all 28 categories and checked 40 entries in detail.</p>'
        '<p>These are proposals. Only the seven controls above work here. '
        'Each area links to its <a href="https://hypercho.com/dictionary">Hypercho</a> reference.</p>'
        '<table><thead><tr><th>Area</th><th>Dial to try</th><th>What to watch</th></tr></thead>'
        f'<tbody>{rows}</tbody></table>'
        '<p>Keep the same site and walker orders for comparisons. '
        'Skip camera shake, global freezes and hidden changes to difficulty. '
        'Keep wood hidden until the Treasure Room. Leave saved campaigns alone.</p>')
    result += decide.info_thread(
        "aquila-unreal-r137-review", "Try moving Gold’s pickup one second earlier. The timing changes while the drill runs.",
        body_html=body, short="Combat Lab and 26 uses for dials")
    result += decide.whats_next(
        "aquila-unreal-r137-next", "Waiting for your pick. Windows still runs build 136.", short="Practice landing")
    return page.entry(137, "Live dials for Aquila", result, when="2026-12-22 UTC")


def forest_fleet(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-forest-fleet.json").read_bytes())
    _, player = gallery_players(out, 136)

    def show(key, number, title):
        film = run["films"][key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Blue brought four logs into orbit while Gold kept cutting. Gold brought back eight. "
        "You can recall either ship first. Losing the second ship costs only its own load.",
        [("Landing", "Two dropships share one forest and six guards."),
         ("Logging", "Four harvesters take separate trails back to their own racks."),
         ("Pickup", "Each ship gets its own recall order."),
         ("Treasure", "The sealed haul revealed twelve pine logs in the Treasure Room."),
         ("Empire", "The long-term goal is an armada in each galaxy.")],
        dict(did="Added two logging crews to the research battleship.",
             why="A larger fleet lets you get some cargo out before risking another trip.",
             working="Both pickup orders survived a reload. The first ship kept its logs when the second went down.",
             not_working="You cannot buy the second dropship separately yet.",
             next="I’d let your first haul help pay for a new harvester at the local shipyard."))
    body = show("fleet", 1, "Blue and Gold at one forest")
    body += (
        "<p>Jump to <b>Call Blue back</b> for the split. Watch Gold head inland as Blue lifts off. "
        "Six guards defend both crews from one stronghold. Each ship has its own hull and cargo.</p>"
        "<h3>When to leave</h3>"
        "<table><thead><tr><th>Order</th><th>Logs recovered</th></tr></thead><tbody>"
        "<tr><td>Jump once the first ship reaches orbit</td><td>4</td></tr>"
        "<tr><td>Recall the other ship after its second load</td><td>12</td></tr>"
        "<tr><td>Wait for its third load</td><td>4. The second ship went down.</td></tr></tbody></table>"
        "<p>The table covers separate Danger 1 ground fights with Siege and Flight. "
        "I tested each ship leaving first. Orbital attackers and automatic collection were off for these fights. "
        "The recording includes orbital combat. That crew started with enough local progress and supplies to build the battleship.</p>"
        "<h3>Try it in Aquila – Extraction</h3>"
        "<table><thead><tr><th>When</th><th>Order</th></tr></thead><tbody>"
        "<tr><td>At the station</td><td>Take the research battleship and fighter stores. Leave four cargo spaces free, six for three trips each.</td></tr>"
        "<tr><td>At contested Salt Reach</td><td>Press <b>G</b> in orbit, then <b>U</b> within ten seconds. Order early to watch both land.</td></tr>"
        "<tr><td>On the ground</td><td><b>U</b> follows each crew in turn. <b>L</b> shows the cutting tools. <b>1</b> shows both pads.</td></tr>"
        "<tr><td>During each four-second pickup prompt</td><td><b>J</b> recalls Blue. <b>N</b> recalls Gold. Both work from orbit too.</td></tr>"
        "<tr><td>After liftoff</td><td>Defend the flagship and jump home. Select <b>Open Timber Crate</b> in the Treasure Room.</td></tr>"
        "</tbody></table>"
        "<h3>Growing the empire</h3>"
        "<p>Your goal as the AI core is to grow an empire across star systems and galaxies. "
        "Build stations and raise an armada in each galaxy. Use the haul to upgrade faster and take on harder fights. "
        "The endgame stays open. New stations and individual fleet purchases are future work.</p>"
        "<h3>Fresh full trip</h3>")
    body += show("trip", 2, "New profile · Orbit, combat, shipyard and treasure")
    body += (
        "<p>Shorter waits. Eight crates and six ore reached port. Both original wins and both journals stayed intact. "
        "Manual controls, speakers, long sessions and Android remain unchecked.</p>")
    result += decide.info_thread(
        "aquila-unreal-r136-fleet", "Two dropships can now leave the same forest at different times.",
        body_html=body, short="Two dropships")
    result += decide.whats_next(
        "aquila-unreal-r136-next", "I’d start with a shipyard purchase you can see on the next landing. Waiting for your call.",
        short="Fleet upgrades")
    return page.entry(136, "Two dropships at one forest", result, when="2026-12-22 UTC")


def next_landing():
    qid = "aquila-unreal-r135-landing"
    choices = [
        ("fleet", "Land two dropships",
         "Split the guards between two forest crews. Send the first ship up with logs while the second keeps cutting."),
        ("warning", "Scout the next wave",
         "Watch heavy units gather at the enemy gate. Decide whether the drill can finish before they reach the pad."),
        ("yard", "Buy more harvesters",
         "Spend the last haul at the shipyard. Watch your new machine take the next empty bay."),
        ("ore", "Mine copper and silica",
         "Pick a deposit based on what you need to rebuild. Copper helps replace haulers and silica helps replace scouts."),
        ("water", "Pump lake water",
         "Follow a crew to the shoreline. Protect the pumps as the dropship’s tanks fill."),
    ]
    result = decide.recap(
        "I’d land two dropships at one forest. Get the first load safely into orbit. "
        "Then decide how long the second crew can stay under fire.",
        [("Scale", "Put two crews on the ground at once."),
         ("Defense", "Spot heavy attackers before they reach the guards."),
         ("Upgrades", "Earn a bigger logging crew at the shipyard."),
         ("Mining", "Choose which mineral to bring home."),
         ("Water", "Give the lakeshore its own operation.")],
        dict(did="Picked five ways to expand ground operations.",
             why="The harder mine showed how much a crew can lose on one extra trip.",
             working="Several harvesters can work together and load one ship.",
             not_working="You cannot recall one crew while another stays on the ground.",
             next="Choose the next change for the Windows build."))
    rows = "".join(
        f'<tr><td>{decide.pick(qid, key, label, mode="single", text=label, mine=key == "fleet")}</td>'
        f'<td>{detail}</td></tr>' for key, label, detail in choices)
    result += decide.question(
        qid, "What should we work on next?", options=[], short="Next landing",
        why="Two dropships would let you risk part of the haul. At Danger 3, one loss cost all six iron.",
        anchors_html=(
            "<table><thead><tr><th>Choice</th><th>What you could do</th></tr></thead>"
            f"<tbody>{rows}</tbody></table>"))
    result += decide.whats_next(
        "aquila-unreal-r135-next", "Waiting for your pick. Build 134 stays playable.", short="Your call")
    return page.entry(135, "Five choices for the next landing", result, when="2026-12-22 UTC")


def timber_barricades(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-timber-barricades.json").read_bytes())
    films = run["films"]
    _, player = gallery_players(out, 134)

    def show(key, number, title):
        film = films[key]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{title} · {duration // 60}:{duration % 60:02d} · Silent", marks)

    result = decide.recap(
        "Take four iron home at the harder mine. Going for six cost the dropship. "
        "The same crew got all six home at the easier mine. Four logs now buy cover for both flanks.",
        [("Early pickup", "Both ships returned four iron with full hull strength."),
         ("Danger 1", "Staying earned two extra iron."),
         ("Danger 3", "The fourth wave destroyed the dropship with all six iron aboard."),
         ("Timber", "Four logs buy a reusable kit that raises two walls."),
         ("Guards", "Three guards survived at the easier mine with cover.")],
        dict(did="Compared two mines with the same battleship and tried timber walls at both.",
             why="Wood from a forest run can help protect the next landing.",
             working="The guards can shoot over the logs while the walls take incoming fire.",
             not_working="The walls cannot stop flanking drones. These results cover one pair of walker orders.",
             next="At the harder mine, call for pickup before the heavy wave arrives."))
    body = show("comparison", 1, "Same orders at two mines")
    body += (
        "<p>First, both crews leave with four iron. Then both stay. Jump to <b>Watch the two gates</b> to see the difference. "
        "The last wreck frame holds until the other ship escapes.</p>"
        "<table><thead><tr><th>Order</th><th>Danger 1</th><th>Danger 3</th></tr></thead><tbody>"
        "<tr><td>Recall after two loads</td><td>Four iron, four guards, full hull</td>"
        "<td>Four iron, five guards, full hull</td></tr>"
        "<tr><td>Stay for three loads</td><td>Six iron, no guards, 256 of 300 hull points</td>"
        "<td>Lost ship and iron</td></tr>"
        "<tr><td>Stay with timber walls</td><td>Six iron, three guards, full hull</td>"
        "<td>Lost ship and iron 1.6 seconds later</td></tr></tbody></table>"
        "<p>Both dropships looked safe at the second pickup. The harder site even had one more guard. "
        "Each flight used the same research battleship and crew. "
        "Each review started with enough supplies and local progress to build it. "
        "Siege and Flight guarded the road. Both sites had real orbital fights. "
        "At Danger 3 the flagship still escaped with 22 other crates.</p>"
        "<h3>What four logs buy</h3>"
        "<p>Three foresters earned a sealed haul in a separate battle. Opening it gave six logs. "
        "I set the first kit at four logs. Two remained after purchase. The walls together absorbed 96 damage before breaking.</p>")
    body += show("3cover", 2, "Danger 3 · Watch the walls take fire")
    body += show("1cover", 3, "Danger 1 · Bring three guards through the fight")
    body += (
        "<h3>Try it in Aquila – Extraction</h3>"
        "<table><thead><tr><th>When</th><th>Order</th></tr></thead><tbody>"
        "<tr><td>After logging</td><td>Open Timber Crate in the Treasure Room. You need four loose logs.</td></tr>"
        "<tr><td>At a contested mine</td><td>Press <b>G</b> in orbit. On the surface, press <b>M</b> and <b>Y</b> within ten seconds.</td></tr>"
        "<tr><td>First use</td><td><b>Y</b> buys the kit once. It spends common wood first, then rarer wood if needed. Later deployments are free.</td></tr>"
        "<tr><td>During the fight</td><td>Press <b>Y</b> again to inspect each wall. <b>M</b> returns to the drill.</td></tr>"
        "<tr><td>When unloading</td><td><b>N</b> orders another load. <b>J</b> recalls the dropship during the four-second prompt. Jump home once it reaches orbit.</td></tr>"
        "</tbody></table>"
        "<details><summary>All four flights without cover</summary>")
    body += show("1early", 4, "Danger 1 · Recall")
    body += show("3early", 5, "Danger 3 · Recall")
    body += show("1stay", 6, "Danger 1 · Third load")
    body += show("3stay", 7, "Danger 3 · Third load")
    body += "</details><h3>Fresh full trip</h3>"
    body += show("trip", 8, "New profile · Orbit, combat, shipyard and treasure")
    body += (
        "<p>Shorter waits. Eight crates and six ore reached port. Both original wins and both journals stayed intact. "
        "The wall display now has a light backing for shadowed views. "
        "Manual keys, speakers, long sessions and Android remain unchecked.</p>")
    result += decide.info_thread(
        "aquila-unreal-r134-field", "At Danger 3, the third trip cost all six iron, even with the walls.",
        body_html=body, short="Mine comparison")
    result += decide.whats_next(
        "aquila-unreal-r134-next", "I’d try two dropships next. Recall one while the other keeps working. Waiting for your call.",
        short="Larger operations")
    return page.entry(134, "Two mines and timber cover", result, when="2026-12-22 UTC")



def next_ground_operation():
    qid = "aquila-unreal-r133-operation"
    choices = [
        ("mine", "Test a harder mine",
         "Take the same battleship and guards to Danger 1 and 3. Compare early pickup with risking a third load."),
        ("cover", "Build timber barricades",
         "Use wood from a forest run to shield guards on the next landing. Watch the barricades take hits."),
        ("fleet", "Send two dropships",
         "Split the guards between two crews. Pull one ship out while the other keeps working."),
        ("ore", "Mine copper and silica",
         "Choose a deposit based on which fighter you need to replace. Copper helps build haulers and silica helps build scouts."),
        ("lake", "Collect water at a lake",
         "Follow a pump crew to the shore. Watch tanks fill while the guards defend the route back."),
    ]
    intro = decide.recap(
        "I’d take the battleship to a tougher mine first. It brought home every third load we tried in easy ground fights. "
        "A harder fight could give you a reason to leave early.",
        [("Harder mine", "Find out when the battleship should leave with two loads."),
         ("Timber", "Build cover for the guards with wood you brought home."),
         ("Fleet", "Give two dropships separate pickup orders."),
         ("Minerals", "Send the drill after copper or silica for the fighter workshop."),
         ("Lake", "Defend a water crew while its tanks fill.")],
        dict(did="Compared five next steps for ground crews.",
             why="The best time to leave should depend on how the fight is going.",
             working="Logging and mining both let you recall the dropship under fire.",
             not_working="We haven’t compared the same battleship crew across mine danger levels in the campaign.",
             next="Pick the next operation. The game stays on build 132 until then."))
    rows = "".join(
        f'<tr><td>{decide.pick(qid, value, label, mode="single", text=label, mine=value == "mine")}</td>'
        f'<td>{detail}</td></tr>' for value, label, detail in choices)
    intro += decide.question(
        qid, "Which ground operation should we work on next?", options=[], short="Next operation",
        why="In Danger 1 ground fights, the battleship saved 13 of 13 third loads. The cutter saved none of 13.",
        anchors_html=(
            "<table><thead><tr><th>Operation</th><th>What you’d see</th></tr></thead>"
            f"<tbody>{rows}</tbody></table>"))
    intro += decide.whats_next(
        "aquila-unreal-r133-next", "Waiting for your choice. No game changes this round.", short="Your call")
    return page.entry(133, "Five ways to expand ground operations", intro, when="2026-12-22 UTC")


def mine_defense(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-mine-defense.json").read_bytes())
    _, player = gallery_players(out, 132)

    def play(which, key, number, caption):
        film = run[which]
        stops = film["stream"]["stops"]
        duration = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        length = f"{duration // 60}:{duration % 60:02d}"
        return player(key, film, number, f"{caption} · {length} · Silent", marks)

    intro = decide.recap(
        "Same mine, same crew, same four iron in the hold. Calling for pickup saved all four. "
        "Staying for a third load cost the dropship.",
        [("Mine", "The drill cuts deeper on each trip. A hoist moves the ore into a bin you can see."),
         ("Guards", "The stronghold sends more waves. Higher system danger brings them sooner."),
         ("Cargo", "One or two reserved crates hold up to three loads."),
         ("Choice", "Call the dropship back during unloading, even if you already ordered another trip."),
         ("Loss", "Your flagship can still escape with cargo already in orbit.")],
        dict(did="Brought guard waves and early pickup to the mountain mine.",
             why="You can watch the road and decide whether more iron is worth another fight.",
             working="Both flights reached the same decision with four guards and full hull strength.",
             not_working="One drill and one mineral. Manual controls, speakers, long sessions and Android remain unchecked.",
             next="The next comparison would show how much cover a tougher mine needs."))
    body = play("clip", "mine", 1, "First flight · Take the iron home")
    body += (
        "<p>Danger 1 at Salt Reach. Starter cutter with Siege and Flight guards. "
        "Skip to <b>Four iron aboard</b> to compare the two flights. All four guards fell during liftoff. The dropship reached orbit with 289 of 300 hull points.</p>")
    body += play("breach", "breach", 2, "Second flight · Stay for more")
    body += (
        "<p>The same orders brought both dropships to wave three. "
        "Wave four broke through on the second flight. Seven other crates made it home.</p>"
        "<h3>Can a third load make it home?</h3>"
        "<p>Yes. I compared 16 starting guard pairs per hull on Danger 1. "
        "Thirteen could order a third trip in each group.</p>"
        "<table><thead><tr><th>Ship</th><th>Extra cover before heavy waves</th><th>Third loads saved</th></tr></thead><tbody>"
        "<tr><td>Starter cutter</td><td>None</td><td>0 of 13</td></tr>"
        "<tr><td>Research battleship</td><td>24 seconds</td><td>13 of 13</td></tr></tbody></table>"
        "<p>This comparison used ground combat alone. Live orders and orbital fire can change the outcome.</p>"
        "<h3>Try it in Aquila – Extraction</h3>"
        "<table><thead><tr><th>When</th><th>Order</th></tr></thead><tbody>"
        "<tr><td>At Salt Reach</td><td>Press <b>G</b> in orbit, then <b>M</b> within ten seconds on the ground.</td></tr>"
        "<tr><td>As the tray fills</td><td>Press <b>N</b> on the surface to risk another 28 seconds.</td></tr>"
        "<tr><td>During the four-second pickup prompt</td><td>Press <b>J</b> to lift now. Without a queued trip, the ship leaves automatically.</td></tr>"
        "<tr><td>During the climb</td><td>Keep defending. Wait for the iron to reach orbit before jumping home.</td></tr></tbody></table>"
        "<h3>Fresh full trip</h3>")
    body += play("trip", "extraction", 3, "Separate fresh start · Combat, salvage, shipyard and treasure")
    body += (
        "<p>Shorter waits. The regular trip returned eight crates and six ore. "
        "Both journals and both original wins stayed intact.</p>")
    intro += decide.info_thread(
        "aquila-unreal-r132-mine", "Watch the pickup, then see what happens if the drill heads back underground.",
        body_html=body, short="Mine")
    intro += decide.whats_next(
        "aquila-unreal-r132-next", "I’d try a harder mine with a larger ship next. Waiting for your call.", short="Higher danger")
    return page.entry(132, "Defend the mountain mine", intro, when="2026-12-22 UTC")


def timber_campaign(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-timber-haul.json").read_bytes())
    _, player = gallery_players(out, 131)

    def play(which, key, number, caption):
        film = run[which]
        stops = film["stream"]["stops"]
        seconds = round(float(film["stream"]["duration"]))
        marks = [(round(stops[k] / 30, 3), name) for k, name in film["marks"]]
        return player(key, film, number, f"{caption} · {seconds // 60}:{seconds % 60:02d} · Silent", marks)

    intro = decide.recap(
        "Three harvesters brought back six logs under fire. You can count them on the dropship. "
        "Open the crate in the Treasure Room to find out what wood you got.",
        [("Forest", "System danger affects forest size and your chances of rare wood."),
         ("Crew", "Corvettes and frigates send two harvesters. The research battleship sends three."),
         ("Defense", "Guards fight waves from the stronghold while the machines cut and haul."),
         ("Pickup", "When the racks fill, call for pickup or risk another trip."),
         ("Loss", "If the dropship goes down, you lose its whole load. Your ship in orbit can keep fighting.")],
        dict(did="Added larger logging crews, enemy waves and sealed timber to the Windows campaign.",
             why="You can see how much you risk while the wood stays a surprise.",
             working="Reloading kept the pickup order, sealed cargo and final reward. The usual crate prizes stayed intact.",
             not_working="One dropship per landing. Mining still uses one worker. Timber has no spending use yet.",
             next="My pick for the next location is the mountain mine."))
    body = play("clip", "timber", 1, "Salt Reach · Three harvesters through the Treasure Room")
    body += (
        "<p>I supplied the base for this recording so it could build the research battleship. "
        "The guards fought on Danger 1. The dropship left during the second wave.</p>"
        "<h3>Try it in Aquila – Extraction</h3>"
        "<table><thead><tr><th>At Salt Reach</th><th>Order</th></tr></thead><tbody>"
        "<tr><td>Orbit</td><td>Press <b>G</b> to send the guards.</td></tr>"
        "<tr><td>First ten seconds</td><td>Press <b>L</b> for one harvester or <b>J</b> for the larger crew.</td></tr>"
        "<tr><td>Four-second pickup prompt</td><td>Press <b>J</b> to leave early. Wait to send them out again.</td></tr>"
        "<tr><td>After liftoff</td><td>Wait until the logs reach orbit before jumping home.</td></tr>"
        "<tr><td>Treasure Room</td><td>Select <b>Open Timber Crate</b>.</td></tr></tbody></table>"
        "<h3>Fresh full trip</h3>")
    body += play("trip", "extraction", 2, "Separate fresh start · Combat, salvage, shipyard and treasure")
    body += (
        "<p>Shorter waits for this trip. No supplies added. "
        "Manual controls, speakers, long sessions and Android remain unchecked.</p>"
        "<p>Four checks passed after correcting a wave check that expected reinforcements one second early. "
        "Both journals and both original wins stayed intact.</p>")
    intro += decide.info_thread(
        "aquila-unreal-r131-timber", "Watch the three harvesters, or skip to the crate opening.",
        body_html=body, short="Timber")
    intro += decide.whats_next(
        "aquila-unreal-r131-next", "I’d give mine crews the same choice to leave early or defend another load. Waiting for your call.",
        short="Mine")
    return page.entry(131, "Timber under fire", intro, when="2026-12-22 UTC")


def timber_treasure():
    intro = decide.recap(
        "Yes. You can see six logs aboard and still wonder what you got. "
        "Open the haul in the Treasure Room to find out.",
        [("Survey", "System danger gives a clue to the odds of rare wood."),
         ("Forest", "Watch the machines cut trees and bring back logs."),
         ("Risk", "You know how many logs you could lose by staying."),
         ("Return", "Docking leaves the cargo sealed."),
         ("Opening", "The latch turns, the wood rises into view and its name appears.")],
        dict(did="Recorded your change to how the crew brings home timber.",
             why="The trip home keeps the surprise intact.",
             working="The Treasure Room already opens sealed crates and shows what you found.",
             not_working="The playable game names the wood on the chart and puts it straight into stock.",
             next="Use the existing opening for timber. The playable build stays unchanged for now."))
    intro += decide.info_thread(
        "aquila-unreal-r130-timber", "The wood itself becomes the treasure.",
        body_html=("<p>A fixed wood type at each site would spoil the surprise on return visits. "
                   "Distinctive log colors could also give it away.</p>"
                   "<p>Round 129 keeps the larger crew results and a still after your review.</p>"),
        short="Timber")
    intro += decide.whats_next(
        "aquila-unreal-r130-next", "The next timber change should keep the wood type hidden until opening.", short="Reveal")
    return page.entry(130, "Open the timber haul in the Treasure Room", intro, when="2026-12-22 UTC")


def harvest_crews(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-crew-trial.json").read_bytes())
    film = run["clip"]
    stops = film["stream"]["stops"]
    trial = run["runs"][-1]["trial"]
    if stops != trial["stops"]:
        raise ValueError("Crew chapter mismatch")
    intro = decide.recap(
        "Yes, those guards were fighting on purpose. I tested wider dropships with two and three harvesters. "
        "At Danger 2, calling the larger ship back saved six logs after one trip or twelve after two.",
        [("Crew", "Each machine cuts a different tree and returns through its own gate."),
         ("Threat", "A stronghold sends increasingly heavy waves. System danger runs from 1 to 5. Higher danger brings them sooner."),
         ("Cargo", "The smaller ship carries four logs per trip. The larger ship carries six."),
         ("Decision", "Call the ship back after unloading or send the harvesters out again."),
         ("Breach", "Waiting for a third load cost every crew its ship and all its cargo.")],
        dict(did="Tested two crew sizes at all five danger levels.",
             why="Extra time on the ground should give you a chance to earn more and a reason to leave.",
             working="No guards left at the second pickup. The ship escaped with 16% hull.",
             not_working="This forest trial runs separately from the campaign. Mine defense still uses the earlier rules.",
             next="Your Windows shortcut still opens the single-harvester game."))
    _, player = gallery_players(out, 129)
    chapters = (("twins", "Two harvesters"), ("heavy", "Wider ship"), ("stronghold", "Stronghold"),
                ("threeTrees", "Three trees"), ("defend", "Guards"), ("threeCranes", "Unload"),
                ("leave", "Leave now"), ("stay", "Stay"), ("secondExit", "Second pickup"),
                ("lastStand", "Stay again"), ("breach", "Breach"), ("lost", "Wreck"))
    duration = float(film["stream"]["duration"])
    view = player("crew", film, 1, f'Danger {trial["danger"]} · {trial["wood"]} trial after the pine landing · {duration:.1f} seconds · Silent',
                  [(round(stops[k]/30, 3), title) for k, title in chapters])
    if "<video " in view:
        js = page.copy_media(HERE / "crew-choice.js", out, name="r129-crew-choice.js")
        times = {"unload": "threeCranes", "leave": "leave", "stay": "stay", "second": "secondExit", "final": "lastStand"}
        attrs = " ".join(f'data-{name}="{stops[stop]/30:.6f}"' for name, stop in times.items())
        panel = f"""<div id="crew129" hidden {attrs} data-end="{duration}">
          <output aria-live="polite">Choose when to leave in this recorded trial.</output>
          <div><button type="button">Try the decision</button>
          <button type="button" hidden>Recall ship</button><button type="button" hidden>Stay</button></div>
          </div><style>
          #crew129:not([hidden]){{display:flex;align-items:center;flex-wrap:wrap;gap:.55rem;justify-content:space-between;
              color:#e9fcff;background:#0a2536;padding:12px 16px;border-left:4px solid #7bdacc;border-radius:5px;margin:8px 0}}
          #crew129 button{{color:#092535;background:#a1eedf;font-weight:650;padding:.5em .9em;border:0;border-radius:5px;cursor:pointer}}
          #crew129 button:first-child{{background:#e2f2fe}} #crew129 button:last-child{{background:#ffcc86}}
          #crew129 button[hidden]{{display:none}} #crew129 button:focus-visible{{outline:3px solid #59b8ff;outline-offset:2px}}
          </style><script src="{js}" defer></script>"""
        view = view.replace("</video>", "</video>" + panel, 1)
        view += '<p>Play straight through for both returns and the loss. “Try the decision” pauses for your order after unloading.</p>'
    body = view + ('<p>Both options start with the same guards, damage and cargo. These recorded choices never change your save.</p>'
                   '<h3>Logs recovered by the crew</h3>'
                   '<table><thead><tr><th>Danger</th><th>Harvesters</th><th>1 trip</th>'
                   '<th>2 trips</th><th>3 trips</th></tr></thead><tbody>')
    for case in sorted(trial["cases"], key=lambda s: (s["danger"], s["machines"])):
        def result(key):
            return str(case[key]) if case[key] else "Lost"
        body += (f'<tr><td>{case["danger"]}</td><td>{case["machines"]}</td><td>{result("first")}</td>'
                 f'<td>{result("second")}</td><td>{result("stayed")}</td></tr>')
    body += ('</tbody></table><p>Both crews used the same ship tier and guard orders at each danger level. Those changed across levels. Lost includes ships destroyed before the next return order.</p>'
             '<p>In the first trial no ship survived a second load. I delayed reinforcements and weakened the first enemy patrol.</p>'
             '<p>Four seconds to call for pickup after either unload. The ship stays vulnerable during liftoff.</p>'
             '<p>Trial settings only. The ground fight runs without orbital attackers. No timber enters campaign stock.</p>')
    intro += decide.info_thread("aquila-unreal-r129-trial", "The crew faced two pickup decisions during the landing.",
                                body_html=body, short="Larger crews")
    intro += decide.whats_next("aquila-unreal-r129-next", "Campaign upgrades and mine defense wait for your direction.", short="Scope")
    return page.entry(129, "Larger dropships under fire", intro, when="2026-12-22 UTC")


def forest_movie(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-forest-film.json").read_bytes())
    film = run["clip"]
    stops = film["stream"]["stops"]
    sites = run["sites"]
    if len(sites) != 5 or [stops[s["wood"].lower()] for s in sites] != list(range(0, 3000, 600)):
        raise ValueError("Expected five forest chapters")
    _, player = gallery_players(out, 128)
    chapters = [(stops[s["wood"].lower()] // 30, f'Danger {s["danger"]} · {s["wood"]}') for s in sites]
    intro = decide.recap(
        "Watch all five forests in motion. Each chapter follows a dropship down to the coast and a forester back aboard.",
        [("Length", "100 seconds, silent."),
         ("Compare", "Each chapter starts at the same height above the water."),
         ("Scale", "The shoreline grows from 2.14 to 8.78 hectares."),
         ("Wood", "Each site shows the rarest wood available at its danger level."),
         ("Cargo", "Watch the cut ends as the crane stows the first pair of logs.")],
        dict(did="Recorded five landings in the Windows game.",
             why="You can judge the size of each forest from above and beside the machine.",
             working="Chapter buttons jump straight to each wood.",
             not_working="This staged comparison skips travel between sites and awards no cargo.",
             next="The playable build stays on round 127."))
    body = player("forests", film, 1, "From pine to starwood · 100 seconds · Silent", chapters)
    body += ('<p>The labels show land above water and the number of background trees. Each shot runs at normal speed.</p>'
             '<p><a href="#h127">Compare the five forests side by side in round 127.</a></p>'
             '<p>I also saved your rule for automated test scripts. I’ll flag 5% or more per change, including reruns.</p>')
    intro += decide.info_thread("aquila-unreal-r128-forest-film", "Choose a wood below the player to jump to its landing.",
                                body_html=body, short="Five forests")
    intro += decide.whats_next("aquila-unreal-r128-next", "Cleanup waits until you finish watching.", short="Review")
    return page.entry(128, "Five forests from the air and the ground", intro, when="2026-12-22 UTC")


def forest_scale(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-forest-scale.json").read_bytes())
    stands = run["forestSurvey"]
    samples = next(row["sites"] for row in run["runs"] if row["passed"] and
                   row["buildTag"] == run["buildTag"] and row["test"] == "OrbitWaves")
    if len(stands) != 6 or stands[0]["wood"] != stands[-1]["wood"] or len(samples) != 5:
        raise ValueError("Incomplete comparison")
    intro = decide.recap(
        "The star system sets danger for all its planets. Danger 1 keeps the original shoreline forest. "
        "Harder systems grow larger forests and give you better odds of rarer wood.",
        [("Chart", "Inspect an ocean planet to see its forest size and wood before launching."),
         ("Start", "One dropship and one forester still make the smallest crew."),
         ("Range", "Danger 5 forests cover about four times the land of Danger 1."),
         ("Return", "A forest keeps its wood when you revisit it or reload."),
         ("Storage", "Stock tracks each wood separately. Earlier timber counts as pine.")],
        dict(did="Added five forest sizes and five types of wood.",
             why="You can weigh the wood against the fight before committing your guards.",
             working="Bark, crowns and cut ends distinguish the trees and their cargo.",
             not_working="Larger crews and timber recipes remain open.",
             next="Tune the size and odds after seeing the forests side by side."))
    media, player = gallery_players(out, 127)
    sites = stands[:5]
    def shot(i, key, caption):
        number = {"coast": 1, "landing": 6, "tree": 11, "stowed": 16}[key] + i
        path = media(sites[i]["views"][key]["file"], f"r127-{key}-{i+1}.png")
        return page.figure(path, f"127.{number}", caption) if path else "<p>Local view unavailable.</p>"
    rows = []
    for i, (site, sample) in enumerate(zip(sites, samples)):
        if site["danger"] != sample["danger"] or site["wood"] != sample["name"]:
            raise ValueError("Check wood at each danger level")
        odds = "Pine only" if not i else f'{75-10*i}% {sites[i-1]["wood"]} · {25+10*i}% {site["wood"]}'
        rows.append(f'<tr><td>{i+1}</td><td>{site["squareMetres"]/10000:.2f} ha</td>'
                    f'<td>{site["trees"]:,}</td><td>{odds}</td></tr>')
    body = ('<p>Same camera position above each landing. The figures measure land above water and standing background trees.</p>'
            '<table><thead><tr><th>Danger</th><th>Forest</th><th>Trees</th><th>Wood across sites</th></tr></thead>'
            '<tbody>' + "".join(rows) + '</tbody></table>')
    body += '<h3>Smallest and largest</h3>'
    def overhead(i):
        return shot(i, "coast", f'Danger {i+1} · {sites[i]["wood"]} · {sites[i]["trees"]:,} trees')
    body += page.grid(overhead(0), overhead(4))
    body += '<h3>Between those sizes</h3>'
    body += page.grid(*(overhead(i) for i in (1, 2, 3)))
    body += '<h3>From the dropship</h3>'
    body += page.grid(*(shot(i, "landing", f'Danger {i+1} · {s["wood"]}') for i, s in enumerate(sites)))
    body += '<h3>From tree to rack</h3>'
    for i, s in enumerate(sites):
        body += page.grid(shot(i, "tree", f'{s["wood"]} · Before cutting'), shot(i, "stowed", f'{s["wood"]} · First pair aboard'))
    body += ('<p>Each example shows the rarest wood available at that danger. The odds apply across sites. Each site keeps one kind.</p>'
             '<p>The game rendered these comparisons at fixed points in the landing. They award no cargo.</p>'
             f'<p>Checked {sum(s["sample"] for s in samples):,} ocean sites. Of {samples[-1]["sample"]:,} Danger 5 forests, '
             f'{samples[-1]["upper"]:,} carried starwood.</p>'
             '<p>I chose the wood names, size targets and odds for this first pass.</p>'
             '<h3>Getting starwood home</h3>'
             '<p>At Danger 5, all 16 opening pairs lost the road with starter gear. Six held with 20% more guard health.</p>'
             '<p>I added extra guard health for new logging jobs above Danger 1. Enemy strength stays the same.</p>'
             '<p>Corvette adds 5%, frigate 15% and research battleship 20%. The cutter gets no bonus.</p>'
             '<p>With the battleship, Assault and Auto held through three trips. Six starwood logs survived the jump and reload.</p>'
             '<p>That test left out orbital attackers. The separate full playthrough below includes orbital combat.</p>'
             '<p>Open Aquila – Extraction from Windows Start. Send guards with G. Press L on the ground within ten seconds.</p>'
             '<p><a href="#h125">Watch the earlier three-trip timber run in round 125.</a></p>'
             f'<p>{run["finalRuns"]} Windows checks passed. Older saves, loading, delivery retries and both iron routes passed.</p>')
    body += inspection_tours(player, run, start=21)
    intro += decide.info_thread("aquila-unreal-r127-tiers", "The star system sets danger. The planet tells you which wood grows there.",
                                body_html=body, short="Five forests")
    intro += decide.whats_next("aquila-unreal-r127-next",
                               "More workers and ships wait for your next direction.", short="Growth")
    return page.entry(127, "Larger forests in more dangerous systems", intro, when="2026-12-22 UTC")


def logging_scale():
    intro = decide.recap(
        "One dropship and one forester make up the smallest logging operation. Larger crews and fleets come later.",
        [("Site", "Salt Reach sets the starting scale."),
         ("Worker", "One forester can make repeated trips."),
         ("Ship", "One dropship waits for its load."),
         ("Capacity", "Three trips fill the current rack."),
         ("Growth", "More machines and ships will let you run larger operations.")],
        dict(did="Saved your direction in the logging plan.",
             why="The size of the first crew leaves room for growth.",
             working="The forester unloads each pair of logs before returning to the trees.",
             not_working="Only one logging robot can work at a time today.",
             next="Leave crew sizes and upgrade costs open for the next design pass."))
    intro += decide.info_thread(
        "aquila-unreal-r126-scale", "The three-trip limit applies to the current setup only.",
        body_html='<p><a href="#h125">Round 125</a> remains the playable build. No game changes this round.</p>',
        short="Starting scale")
    intro += decide.whats_next(
        "aquila-unreal-r126-next", "Larger operations wait for your next direction.", short="Growth")
    return page.entry(126, "The smallest logging operation", intro, when="2026-12-22 UTC")


def repeat_logging(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-repeat-logging.json").read_bytes())
    battle = next(row for row in run["runs"] if row["test"] == "ForestFilm" and row["passed"]
                  and row["buildTag"] == run["buildTag"])
    intro = decide.recap(
        "The forester now unloads inside the dropship and heads back out empty. "
        "You can watch the rack fill while the guards hold the road.",
        [("Coast", "The forest covers about 3.6 times its old area. Salt Reach sits farther back."),
         ("Start", "At Salt Reach, send guards with G. Press L on the ground within ten seconds."),
         ("Space", "The ship reserves one space per pair of logs, up to three spaces."),
         ("Fight", "A patrol attacks during the first unload if the robot has another trip to make."),
         ("Home", "Wait for pickup and jump home alive. An early jump costs the entire load.")],
        dict(did="Built three clearings and a rack inside the ship. The crane stows each pair of logs.",
             why="You can see each load stay aboard when the forester leaves for another tree.",
             working="All six guards survived. All six logs stayed in stock after a reload.",
             not_working="One logging robot per landing. No fleet upgrades or timber recipes yet.",
             next="Keep this run for review before expanding the crew."))
    _, player = gallery_players(out, 125)
    clip = run["forest"]
    stops = clip["stream"]["stops"]
    cues = [
        ("fitting", "Deck"), ("pair", "Walkers"), ("swap", "Roles"), ("wings", "Air support"),
        ("brief", "Orders"), ("ready", "Launch"), ("orbital", "Send guards"), ("drop", "Coast"),
        ("ramp", "Ramp"), ("chase", "Guards"), ("forester", "Forester"), ("turn", "Turn"),
        ("grove", "Trail"), ("clearing", "Clearing"), ("saw", "Saw camera"), ("fall", "First tree"),
        ("trim", "Cut logs"), ("grip", "First log"), ("stack", "Second log"), ("haul", "Haul"),
        ("rack", "Robot rack"), ("trail", "Return"), ("board", "Board"), ("unload", "Unload"),
        ("stowed", "Two logs aboard"), ("guardRoad", "Patrol"), ("outAgain", "Second trip"),
        ("deepTrail", "Past the stump"), ("nextTree", "Second tree"), ("nextLogs", "Lift logs"),
        ("nextHaul", "Head back"), ("nextUnload", "Second unload"), ("fourLogs", "Four logs aboard"),
        ("lastRun", "Third trip"), ("farGrove", "Far clearing"), ("lastTree", "Third tree"),
        ("lastHaul", "Final load"), ("lastUnload", "Last unload"), ("fullRack", "Six logs aboard"),
        ("lift", "Lift off"), ("return", "Orbit"), ("jump", "Extract"), ("home", "Home")]
    if list(stops) != [k for k, _ in cues] or battle["timber"] != 6 or battle["survivors"] != 6:
        raise ValueError("Check logging chapters and return receipt")
    body = player("forest", clip, 1, f'Salt Reach · {float(clip["stream"]["duration"]):.1f} seconds · Silent',
                  [(round(stops[k]/30, 3), label) for k, label in cues])
    body += (f'<p>The ship brought back {battle["crates"]} sealed crates in total. Three came from the forest.</p>'
             '<p>Open Aquila – Extraction from Windows Start. Pick a contested ocean mine at danger one. Try siege and flight orders. Bring one fighter pack.</p>'
             '<p>One trip takes 43 seconds from the guard order. Two take 73 seconds. Three take 103 seconds. '
             'Use L to change cameras. A full hold keeps the forester aboard.</p>'
             f'<p>{run["finalRuns"]} Windows checks passed. Tests covered interrupted loading, older saves, cargo limits, both iron runs and delivery retries.</p>')
    cargo = run["cargo"]
    body += (f'<p>The separate full trip brought back {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'After opening one crate and reloading, {cargo["sealed"]} stayed sealed.</p>')
    body += '<p>The films are silent. Speaker output remains untested.</p>'
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r125-logging", "Choose Unload for the first delivery. At 0:52 the empty forester leaves both logs aboard.",
                                body_html=body, short="Three logging trips")
    intro += decide.whats_next("aquila-unreal-r125-next",
                               "More robots, ships and forest types can wait until you choose the next change.", short="Next")
    return page.entry(125, "Three trips for timber", intro, when="2026-12-22 UTC")


def forest_layout():
    intro = decide.recap(
        "Keep the water. Set Salt Reach farther back so the forest fills the view as the ship lands.",
        [("Approach", "Give the forest roughly three to four times its current area."),
         ("Shore", "Keep the water visible through the trees."),
         ("Settlement", "The buildings stay in the distance."),
         ("Unloading", "Leave a few logs visible aboard when the robot heads out again."),
         ("Departure", "Keep collecting until the ship has enough timber.")],
        dict(did="Saved your choice for the forest landing.",
             why="You should know where the robot is headed before the ramp opens.",
             working="The current forester cuts a tree and brings back two logs.",
             not_working="The game still ends the job after one trip.",
             next="Show the first load aboard while the robot goes back for more."))
    intro += decide.info_thread(
        "aquila-unreal-r124-layout", "The landing plan now puts the settlement behind the forest.",
        body_html="<p>Round 121 remains the latest playable build. No game changes this round.</p>",
        short="Forest landing")
    intro += decide.whats_next(
        "aquila-unreal-r124-next", "When work resumes, check the view from the ship and the logging robot on its second trip.",
        short="Return trip")
    return page.entry(124, "Forest first, settlement in the distance", intro, when="2026-12-22 UTC")


def logging_direction(out):
    intro = decide.recap(
        "The rocking tower beside the trees pumps brine for Salt Reach. The buildings beyond it belong to the settlement. "
        "The low gun beside the ramp defends your side. It’s there before your robots land.",
        [("Landing", "Keep the water and give the forest three to four times its current area."),
         ("Cargo", "Show a few logs stored aboard so you can see what the ship carries."),
         ("Trips", "Robots unload and head back for more until the ship has enough to leave."),
         ("Growth", "Upgrades, more foresters and more ships let you run a larger operation."),
         ("Other sites", "Forests could offer different woods and scenery. At a mine, the mountain and cave should dominate the view.")],
        dict(did="Matched the buildings and guns in the landing to their roles in the game.",
             why="The forest should catch your eye first when you come for timber.",
             working="The forester brings two logs up the ramp.",
             not_working="Both logs stay on the robot. You never see them move into storage.",
             next="Keep the current landing until work on repeat trips begins."))
    clip = json.loads((HERE.parents[1] / "Docs/Testing/native-forest.json").read_bytes())["forest"]
    _, player = gallery_players(out, 121)
    body = player("forest", clip, 1, "Round 121 · Salt Reach · Silent",
                  [(15.2, "Brine pump and settlement"), (22.7, "Road gun"),
                   (39.5, "Logs on the robot"), (43.2, "Boarding"), (50.8, "Forest and water")],
                  label_turn=123)
    body += ("<p>On descent, look right of the ship for the moving beam. The salt works stand behind it.</p>"
             "<p>The pump sets the scene. It supplies no timber. The guns on opposite sides of the battle fire and take damage.</p>"
             "<p>Watch the forester board. The ramp closes before you see any logs in storage.</p>")
    intro += decide.info_thread(
        "aquila-unreal-r123-shore", "Salt Reach was here before the logging crew arrived.",
        body_html=body, short="What’s beside the forest")
    intro += decide.whats_next(
        "aquila-unreal-r123-next",
        "When work resumes, show the robot leaving empty while its logs stay aboard.",
        short="Visible cargo")
    return page.entry(123, "What’s beside the forest?", intro, when="2026-12-22 UTC")


def surface_checkpoint():
    intro = decide.recap(
        "The forest and mountain mine work on Windows. You can bring timber home, but there's no way to spend it yet. "
        "My next pick is letting guards build cover from timber.",
        [("Forest", "One worker cuts one tree per landing."),
         ("Mine", "The miner can make a second trip if the guards hold the road."),
         ("Cargo", "Timber and iron reach storage when the shuttle gets home safely."),
         ("Checks", "The last Windows build passed 15 automated checks and a full trip with shorter waits."),
         ("Pause", "The game is closed. No build or capture is running.")],
        dict(did="Saved the restart instructions and the last playable build’s test results.",
             why="The next session can pick up with combat and gathering resources.",
             working="You can follow either worker and switch back to the guards.",
             not_working="Timber has no use yet. Manual controls, speakers, long runs and Android remain untested.",
             next="Wait for your choice before starting another change."))
    intro += decide.info_thread(
        "aquila-unreal-r122-wrap", "Saved the forest checkpoint and separated this session’s work from 159 earlier changes.",
        body_html=("<p>All 38 local tests for recording and playback tools passed. Both journals and the original wins remain intact.</p>"
                   "<p>The ship guide still links to a missing download. Builds, assets and recordings stay local.</p>"),
        short="Session handoff")
    intro += decide.whats_next(
        "aquila-unreal-r122-next",
        "Timber cover could help guards hold the road during a second mining trip. Waiting for your direction.",
        short="Next session")
    return page.entry(122, "Forest and mine checkpoint", intro, when="2026-12-22 UTC")


def forest_run(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-forest.json").read_bytes())
    intro = decide.recap(
        "Your robot can now fell a pine, cut two logs and haul them out of the forest. "
        "The guards have to hold the road until pickup. Lose the fight or jump early and the timber stays behind.",
        [("Pack", "Choose a contested ocean mine at danger one. Bring fighter stores and leave two cargo spaces."),
         ("Dispatch", "Press G in orbit, then L within ten seconds of sending the guards."),
         ("Choose", "The dropship takes one worker. L sends the forester. M sends the miner."),
         ("Watch", "L switches between the tracking camera and the robot’s own view. Use 7 or 8 to follow a walker."),
         ("Return", "Hold for 40 seconds, then jump home alive. Each ground crate that fits carries one timber.")],
        dict(did="Built a coastal forest, a logging robot and a place for timber in the hold.",
             why="You can follow the logs from the tree to the ship while your guards fight.",
             working="Two timber reached port. Reloading kept every crate sealed.",
             not_working="One tree per landing. Timber has no use yet. Manual play and speaker checks remain open.",
             next="My pick is to use timber to build cover for your guards."))
    _, player = gallery_players(out, 121)
    clip = run["forest"]
    times = clip["stream"]["stops"]
    cues = [("fitting", "Fitting"), ("pair", "Walkers"), ("swap", "Set roles"), ("wings", "Air support"),
            ("brief", "Flight orders"), ("ready", "Launch"), ("orbital", "Send guards"), ("drop", "Descent"),
            ("ramp", "Ramp"), ("chase", "Guards"), ("forester", "Forester"), ("turn", "Leave the ramp"),
            ("grove", "Forest trail"), ("clearing", "Clearing"), ("saw", "Saw camera"), ("fall", "Fell the tree"),
            ("trim", "Cut logs"), ("grip", "Lift log"), ("stack", "Second log"), ("haul", "Haul timber"),
            ("rack", "Rack camera"), ("trail", "Return trail"), ("board", "Board"), ("lift", "Lift off"),
            ("return", "Timber aboard"), ("jump", "Extract"), ("home", "Home")]
    body = player("forest", clip, 1, f'From the forest to orbit · {float(clip["stream"]["duration"]):.1f} seconds · Silent',
                  [(round(times[key]/30, 3), title) for key, title in cues])
    battle = next(r for r in run["runs"] if r["test"] == "ForestFilm" and r["passed"] and r["buildTag"] == run["buildTag"])
    body += (f'<p>Choose Fell the tree for the cut or Second log to watch the crane. '
             f'{battle["survivors"]} guards survived. The ship returned with {battle["crates"]} sealed crates and {battle["timber"]} timber.</p>'
             "<p>With the shuttle docked, select Stock in the Treasure Room to check the timber count. "
             "Sealed crates still roll their own contents. Use the updated game for forest saves.</p>"
             f'<p>{run["finalRuns"]} automated Windows checks passed on the final build. '
             "They covered saving mid-fall, switching views, both mine routes, cargo limits and retries after delivery. "
             "Both original wins and both journals stayed intact.</p>"
             "<p>A name clash stopped the first build. I fixed it, then changed the camera because the tree hid the robot. "
             "I also fixed black patches on the leaves.</p>")
    cargo = run["cargo"]
    contents = " and ".join(f'{row["amount"]} {row["item"].lower()}' for row in cargo["awards"])
    body += (f'<p>The separate full playthrough returned {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'One crate gave {contents}. Reload kept {cargo["sealed"]} sealed.</p>')
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r121-forest", "The forester brought two logs back to the dropship.",
                                body_html=body, short="Watch the harvest")
    intro += decide.whats_next("aquila-unreal-r121-next",
                               "A timber barricade could protect the landing road on your next trip. That choice stays open.", short="Next")
    return page.entry(121, "Timber from the forest", intro, when="2026-12-22 UTC")


def second_load(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-second-load.json").read_bytes())
    intro = decide.recap(
        "When the first bin fills, you can send the miner back for twice the iron. "
        "Four more attackers come down the road. Your guards keep their damage and any scouts they have left. "
        "Lose the fight or jump early and both loads stay behind.",
        [("Start", "At a contested ocean mine, send guards with G. Press M within ten seconds."),
         ("One load", "Let the countdown expire. The dropship returns after 40 seconds."),
         ("Two loads", "Press N during the countdown on any surface camera. Hold another 24 seconds."),
         ("Defend", "Use 7 or 8 to follow a walker. Press M to check the miner."),
         ("Extract", "Jump home alive. Each ground crate that fits brings two iron after a second trip.")],
        dict(did="Added a second cut into the same seam and a counterattack during the return trip.",
             why="Keeping the dropship on the ground puts the first load at risk.",
             working="Four iron reached the workshop. Reloading kept the crates sealed.",
             not_working="Iron only. No manual play or speaker checks yet.",
             next="My pick is a forest where robots cut and carry timber."))
    _, player = gallery_players(out, 120)
    ore = run["mine"]
    times = ore["stream"]["stops"]
    cues = [("fitting", "Fitting"), ("pair", "Walkers"), ("swap", "Set roles"),
            ("wings", "Air support"), ("brief", "Flight orders"), ("ready", "Launch"),
            ("orbital", "Send guards"), ("drop", "Descent"), ("ramp", "Ramp"), ("chase", "Guards"),
            ("miner", "Miner"), ("turn", "Leave the pad"), ("portal", "Mountain"), ("enter", "Cave mouth"),
            ("tunnel", "Tunnel"), ("face", "Iron vein"), ("cut", "Cut iron"), ("optic", "Cutter camera"),
            ("bin", "Fill the bin"), ("commit", "Decide"), ("back", "Reverse"), ("rear", "Rear camera"),
            ("loaded", "Send again"), ("out", "Haul out"), ("daylight", "Daylight"), ("returning", "Unload"),
            ("counter", "Counterattack"), ("guard", "Defend"), ("again", "Second approach"),
            ("secondface", "Deeper seam"), ("secondcut", "Cut again"), ("secondbin", "Second load"),
            ("secondback", "Reverse"), ("secondout", "Haul out"), ("board", "Board"),
            ("lift", "Lift off"), ("return", "Iron aboard"), ("jump", "Extract"), ("home", "Home")]
    body = player("mine", ore, 1, f'Two loads under fire · {float(ore["stream"]["duration"]):.1f} seconds · Silent',
                  [(round(times[key]/30, 3), title) for key, title in cues])
    battle = next(event for event in run["runs"] if event["test"] == "SecondFilm" and event["passed"] and event["buildTag"] == run["buildTag"])
    body += (f'<p>Jump to Decide for the countdown or Counterattack for the fight. '
             f'{battle["survivors"]} guards survived. The ship brought home {battle["crates"]} crates in all.</p>'
             "<p>One fighter pack covers both trips. One free space allows two iron. Two spaces allow four. "
             "Use the updated game for saved second trips.</p>"
             f'<p>{run["finalRuns"]} automated Windows checks passed on the final build. '
             "They covered the order window, an early jump, a full hold and a save during the attack. "
             "Both journals and both original wins stayed intact.</p>")
    checks = next(test for test in run["runs"] if test["test"] == "OrbitWaves" and test["buildTag"] == run["buildTag"])
    body += ("<h3>Which guards held the mine?</h3>"
             "<p>Each number counts winning walker pairs out of 16. Both walkers kept their opening roles. "
             "The last column sends available scouts back out when the four attackers arrive.</p>"
             "<table><thead><tr><th>Danger</th><th>One load</th><th>Two loads</th><th>Two with scouts</th></tr></thead><tbody>")
    for band, scouts in zip(checks["patrol"], checks["scoutWins"], strict=True):
        body += (f'<tr><td>{band["danger"]}</td><td>{band["singleWins"]}</td>'
                 f'<td>{band["doubleWins"]}</td><td>{scouts}</td></tr>')
    body += ("</tbody></table><p>These are ground battles with fixed opening orders. "
             "The counts do not predict your odds with different orders or damage in orbit.</p>"
             "<p>At danger three, two pairs held after sending scouts again. "
             "Follow a walker or rifle robot and press R to launch an available scout.</p>"
             "<p>Four early checks failed around pickup. The first patrol overwhelmed the guards even at danger one. "
             "I lightened the patrol’s armor and adjusted the camera and countdown inside the cave.</p>")
    cargo = run["cargo"]
    contents = " and ".join(f'{row["amount"]} {row["item"].lower()}' for row in cargo["awards"])
    body += (f'<p>The separate full playthrough returned {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'One crate gave {contents}. Reload kept {cargo["sealed"]} sealed. '
             "Chapter times match round 119.</p>")
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r120-second", "The miner made two trips while the same squad held the road.",
                                body_html=body, short="Watch both loads")
    intro += decide.whats_next("aquila-unreal-r120-next",
                               "A forest would give the robots a different job. Wood has no storage or recipe yet.", short="Next")
    return page.entry(120, "A second load under fire", intro, when="2026-12-21 UTC")


def mine_run(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-mountain-mine.json").read_bytes())
    intro = decide.recap(
        "You can now follow a mining robot into the mountain at Salt Reach. "
        "The robot cuts iron and backs out with a full bin. "
        "Defend the pickup and jump home to keep the iron.",
        [("Prepare", "Choose an ocean world with a contested mine. Bring one fighter pack and leave two cargo spaces."),
         ("Dispatch", "In orbit, press G to send guards. Press M within ten seconds."),
         ("Watch", "Press M again to switch between the miner and its cutter camera."),
         ("Fight", "Use 7 or 8 to follow a walker. The miner keeps working."),
         ("Return", "Each ground crate brings one iron. Two iron make a fighter magazine.")],
        dict(did="Added a mountain, a working drill and a way to supply the workshop.",
             why="You can follow the same cargo from the rock face back to your ship.",
             working="The iron survived a reload. The crates stayed sealed.",
             not_working="One trip per landing. Only iron so far. Speaker playback untested.",
             next="My pick is to let you risk a second pickup under fire."))
    _, player = gallery_players(out, 119)
    ore = run["mine"]
    times = ore["stream"]["stops"]
    cues = [("fitting", "Fitting"), ("pair", "Walkers"), ("swap", "Set roles"),
            ("wings", "Air support"), ("brief", "Flight orders"), ("ready", "Launch"),
            ("orbital", "Send guards"), ("drop", "Descent"), ("ramp", "Ramp"), ("chase", "Guards"),
            ("miner", "Miner"), ("turn", "Leave the pad"), ("portal", "Mountain"), ("enter", "Cave mouth"),
            ("tunnel", "Tunnel"), ("face", "Iron vein"), ("cut", "Cut iron"), ("optic", "Cutter camera"),
            ("bin", "Fill the bin"), ("back", "Reverse"), ("rear", "Rear camera"), ("loaded", "Full bin"), ("out", "Haul out"), ("daylight", "Daylight"),
            ("returning", "Return to ship"), ("lift", "Lift off"), ("return", "Iron aboard"),
            ("jump", "Extract"), ("home", "Home")]
    body = player("mine", ore, 1, f'From the cave to the ship · {float(ore["stream"]["duration"]):.1f} seconds · Silent',
                  [(round(times[key]/30, 3), label) for key, label in cues])
    body += ("<p>Choose Mountain for the approach or Cut iron for the drill. "
             "The walkers start on siege and air support.</p>"
             "<p>Earlier views hid the ramp and clipped rock when the miner reversed. Both views now clear the mountain.</p>"
             "<p>The miner rides with the guards. No extra pack. "
             "A full hold, a lost battle or jumping before pickup earns no iron. "
             "Use the new build for saved mining trips.</p>"
             f'<p>{run["finalRuns"]} automated Windows checks passed on the final build. '
             "They covered a saved drill order, camera switches, cargo limits, earlier landings and delivery retries. "
             "Both journals and both original wins stayed intact.</p>")
    cargo = run["cargo"]
    contents = " and ".join(f'{row["amount"]} {row["item"].lower()}' for row in cargo["awards"])
    body += (f'<p>The separate full trip returned {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'One crate gave {contents}. Reload kept {cargo["sealed"]} sealed. '
             "Chapter times match round 114.</p>")
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r119-mine", "Two iron reached the workshop without opening a crate.",
                                body_html=body, short="Follow the miner")
    intro += decide.whats_next("aquila-unreal-r119-next",
                               "Next choice stays open. Another load would keep the guards exposed longer.", short="Next")
    return page.entry(119, "Iron from the mountain", intro, when="2026-12-21 UTC")


def resource_sites():
    intro = decide.recap(
        "Keep the list small. Follow your robots into the forest, inside the mountain and down to the water. "
        "Give the planet an ordinary city. A military base can be a separate, optional location.",
        [("Forest", "Cut trees and haul out wood."),
         ("Mountain", "Enter a cave and mine different deposits of iron, copper, silica or titanium."),
         ("Lake", "Pump water into tanks."),
         ("Ocean", "Robots could catch fish for food."),
         ("City", "A city can be home to a friendly or hostile civilization.")],
        dict(did="Recorded the places and jobs you described.",
             why="A robot’s camera should show where the cargo came from.",
             working="The ship already stores the four mining materials, water and nutrients.",
             not_working="Wood has no cargo entry. The new gathering jobs remain unbuilt.",
             next="My pick is to follow one miner underground and back to the dropship."))
    intro += decide.info_thread(
        "aquila-unreal-r118-resources", "Salt Reach currently awards sealed crates for defending the mine.",
        body_html=("<p>I checked the cargo rules. Crates roll their contents when opened. "
                   "I’d keep that surprise for salvage and let miners bring back what you saw them cut. "
                   "Fish could supply nutrients.</p><p>Design only. The game and saves are unchanged.</p>"),
        short="What comes home")
    intro += decide.whats_next(
        "aquila-unreal-r118-next",
        "First proposed test. Guard the cave entrance while a robot cuts iron. Leave with one load or risk another.",
        short="Mining first")
    return page.entry(118, "Where robots gather resources", intro, when="2026-12-21 UTC")


def unit_cameras():
    intro = decide.recap(
        "Build the places your units can reach. Their cameras give you eyes on the ground. "
        "You might see city lights from the mine. To see inside the freight yard, send a unit there.",
        [("Scope", "We only need detailed ground where your units operate."),
         ("Resources", "Give the mine a loading yard and a road the ore travels."),
         ("Military base", "A scout over the ridge could spot patrols leaving the gate."),
         ("City", "An attack could reach the docks that normally receive the ore."),
         ("Extraction", "Take a load now or hold the road for another while the ship fights overhead.")],
        dict(did="Recorded how your units determine which parts of a planet need detail.",
             why="Sending a scout should let you see something you could otherwise miss.",
             working="You can already switch between robots and look through their eyes.",
             not_working="The free camera and fixed views can still reveal ground ahead of your squad.",
             next="My pick is to connect the mine to a nearby base by one road."))
    intro += decide.info_thread(
        "aquila-unreal-r117-areas", "Salt Reach already sends two cargo skimmers out when the road clears.",
        body_html=("<p>I checked the landing and camera code. Today the skimmers appear after the fighting. "
                   "The squad has no convoy to protect on that road yet.</p>"
                   "<p>My proposal keeps room to look around your robots. "
                   "If the only scout watching the base goes down, that view goes with it. "
                   "Switch to another unit or return to orbit.</p>"
                   "<p>Design only. The Windows game stays unchanged.</p>"),
        short="What the squad sees")
    intro += decide.whats_next(
        "aquila-unreal-r117-next",
        "I’d test whether spotting one approaching patrol changes when you leave Salt Reach.",
        short="One patrol")
    return page.entry(117, "Where your units can go", intro, when="2026-12-21 UTC")


def planet_surface(out):
    intro = decide.recap(
        "Yes. Each system has six planets. Only the ocean world lets you land. "
        "Every ocean world uses the same coast, Salt Reach. You can fight for its mine on your first trip. "
        "Later, you can visit a town you helped repair.",
        [("Descent", "Follow the dropship to a pad beside the water."),
         ("Squad", "Two walkers, two rifle robots and two drones face six raiders."),
         ("Command", "Look through robot eyes, send scouts or switch walkers between artillery, close combat and flight."),
         ("Risk", "The battle in orbit continues while your squad fights below."),
         ("Reward", "Win and bring home up to two crates if you have room and escape alive.")],
        dict(did="Checked the landing rules and the last Windows tests.",
             why="Recent additions expanded the peaceful visit. The ground battle still centers on one mine.",
             working="As the AI core, you can switch between the ground and your ship during combat.",
             not_working="No walking character, choice of landing site or whole planet to explore.",
             next="My pick is a second landing site with different terrain and defenses."))
    root = HERE.parents[1] / "Docs/Testing"
    earlier = json.loads((root / "native-walkers.json").read_bytes())["landing"]
    media, _ = gallery_players(out, 88)
    ramp = media(earlier["poster"]["file"], "r88-walkers.png")
    body = ("<p>Bring one pack of fighter stores. Press G above a contested ocean mine to send guards. "
            "The dropship returns after about 40 seconds. Jumping early leaves the mine cargo behind.</p>")
    body += page.figure(ramp, "116.1", "Walkers leaving the dropship · Round 88") if ramp else "<p>Ramp view unavailable.</p>"
    body += ("<p>For a peaceful descent, return to the friendly mine where you repaired the sea wall or relay. "
             "Hail with H, choose 2 after the greeting and press Enter after the invitation. "
             "Orbital combat pauses for this visit.</p>")
    film = json.loads((root / "native-observatory.json").read_bytes())["observatory"]
    stops = film["stream"]["stops"]
    _, player = gallery_players(out, 114)
    marks = [("descent", "Shuttle descent"), ("landing", "Harbor"), ("board", "Ferry"),
             ("islands", "Outer islands"), ("lighthouse", "Lighthouse"), ("bells", "Grove"),
             ("dive", "Dive"), ("stars", "Underwater observatory"), ("ascent", "Lift off")]
    body += player("observatory", film, 2, "Peaceful visit · Round 114",
                   [(round(stops[key]/30, 3), title) for key, title in marks],
                   label_turn=116).replace(" muted playsinline", " playsinline")
    body += ("<p>Round 114 passed automated Windows checks for combat landings and shore visits. "
             "No new game build or manual test this round.</p>")
    intro += decide.info_thread("aquila-unreal-r116-surface", "The mine fight needs no rescue or quest.",
                                body_html=body, short="Mine and harbor")
    intro += decide.whats_next("aquila-unreal-r116-next",
                               "Give the landing choice a cost. A safer approach could take longer under fire in orbit. Proposal only.",
                               short="Ground combat")
    return page.entry(116, "What’s on a planet?", intro, when="2026-12-21 UTC")


def combat_priority():
    intro = decide.recap(
        "Combat and extraction come first. Keep side quests occasional. The navigator story can wait.",
        [("Prepare", "Choose what to carry into a fight."),
         ("Fight", "Give the AI core meaningful orders during each wave."),
         ("Salvage", "Protect the shuttle while it brings cargo aboard."),
         ("Extract", "Weigh another wave against the haul already aboard."),
         ("Refit", "Use what came home to prepare for the next fight.")],
        dict(did="Changed the development priority.",
             why="Fighting and getting home with cargo matter on every expedition.",
             working="Guns aim automatically. The flagship can pursue or defend.",
             not_working="Holding the flagship back still leaves fighters chasing enemies.",
             next="My pick is a separate order to recall fighters during combat."))
    intro += decide.info_thread(
        "aquila-unreal-r115-priority", "The last expedition cleared its first wave with full hull and no fighters left.",
        body_html=("<p>Shields still had 89.3% charge. That was one automated fight.</p>"
                   "<p>Compare the same wave twice. Keep attacking once, then recall the fighters in the second run. "
                   "Check survivors, hull damage, cargo recovered and time to clear.</p>"
                   "<p>Planning only. The current game and existing quests stay unchanged.</p>"),
        short="First wave")
    intro += decide.whats_next("aquila-unreal-r115-next",
                               "Fighter recall is a proposal. No quest work planned.", short="Combat first")
    return page.entry(115, "Combat and extraction first", intro, when="2026-12-21 UTC")


def observatory(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-observatory.json").read_bytes())
    intro = decide.recap(
        "Ring both bells to open the observatory by the bridge. Dive through the hatch and wake the lens. "
        "Six planets rise over the reef. Look for the pale ring around the world you’re visiting.",
        [("Visit", "Hail the repaired town with H, choose 2 after the greeting and press Enter after the reply."),
         ("Cross", "After landing, open the ferry with B if needed, then press R to ride."),
         ("Open", "Ring both bells with 2 and 4 in either order."),
         ("Dive", "Press 6 to descend, then 3 to light the star chart."),
         ("Return", "Press 6 to surface, R to sail back to town or G for orbit.")],
        dict(did="Added a flooded observatory at both towns.",
             why="The answer from the second bell leads to a discovery.",
             working="Explore freely, light the chart and watch the fish. The ferry waits.",
             not_working="Models remain temporary. Manual controls, speakers, long sessions and Android remain untested.",
             next="My pick is to follow a lost navigator’s signal from the chart."))
    media, player = gallery_players(out, 114)
    film = run["observatory"]
    stream = film["stream"]
    labels = [("contact", "Hail Neri"), ("terms", "Ask to ride"), ("reply", "The invitation"),
              ("descent", "Approach"), ("landing", "Touchdown"), ("ticket", "Wait at the pier"),
              ("board", "Board the ferry"), ("channel", "Through the channel"), ("islands", "First sight"),
              ("berth", "Docking"), ("jetty", "Island jetty"), ("lighthouse", "Lighthouse bell"),
              ("bridge", "Across the bridge"), ("bells", "Grove chimes"), ("harmony", "The hatch rises"),
              ("overlook", "Both islands"), ("hatch", "Open hatch"), ("dive", "Dive"),
              ("reef", "The reef"), ("lens", "Inside the observatory"), ("stars", "Wake the lens"),
              ("shoal", "Passing fish"), ("surface", "Surface"), ("return", "Board for town"),
              ("crossing", "Return crossing"), ("pier", "At the pier"), ("ascent", "Lift off"),
              ("orbit", "Return to orbit"), ("jump", "Jump home"), ("home", "Home port")]
    view = player("observatory", film, 1, f'Neri’s observatory · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = view.replace(" muted playsinline", " playsinline")
    body += ("<p>Choose “Grove chimes” to watch the hatch open. Jump to “Wake the lens” for the six notes.</p>"
             "<p>Underwater, 1 shows the reef, 2 the lens, 4 the fish and 5 the view from above. "
             "The chart stays lit until you leave for orbit. Both bells reset then too.</p>"
             "<p>The recording begins after reloading the open ferry route. Earlier flights used shorter waits. "
             "Two crates and 22 supplies stayed in storage.</p>"
             f'<p>{run["finalRuns"]} of {run["finalAttempts"]} automated Windows runs passed on the final build. '
             "One reduced motion run stopped during repairs. A separate island run stopped after one frame. "
             "Cause unknown. Three retries passed for each. "
             "Both journals and original wins stayed intact. Recordings stay local until you finish watching.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'Opening one yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    relay = media(run["relay"]["file"], "r114-relay.png")
    body += page.figure(relay, "114.2", "Kes’s star chart · Reduced motion") if relay else "<p>Chart view unavailable.</p>"
    body += inspection_tours(player, run, start=3)
    intro += decide.info_thread("aquila-unreal-r114-observatory",
                                "Neri shows Aquila where to find the stars beneath the waves.",
                                body_html=body, short="Dive beneath the bridge")
    intro += decide.whats_next("aquila-unreal-r114-next",
                               "My pick is to follow a lost navigator’s signal from the star chart. Awaiting your direction.",
                               short="Next")
    return page.entry(114, "The submerged observatory", intro, when=run["utc"][:10]+" UTC")


def islands(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-islands.json").read_bytes())
    intro = decide.recap(
        "Ride the ferry to two islands. Ring the lighthouse bell and the chimes across the bridge. "
        "Listen for the answer and watch the water light up. Stay as long as you like.",
        [("Visit", "Hail a repaired town with H, choose 2 after the greeting and press Enter after the reply."),
         ("Ride", "After landing, press B to open the route if needed, then R for the next boat."),
         ("Explore", "Choose 1 for the jetty, 3 for the bridge or 5 to see both islands."),
         ("Listen", "Press 2 and 4 in either order to play both bells."),
         ("Return", "Press R to sail back to town or G to leave for orbit.")],
        dict(did="Added the crossing, two islands and a musical bridge at both towns.",
             why="Aquila can explore the places the rescued families came from.",
             working="The ferry waits while you explore. Your cargo and supplies stay safe.",
             not_working="Models remain temporary. Manual controls, physical speakers, long sessions and Android remain untested.",
             next="My pick is a submerged observatory that opens when both bells ring."))
    media, player = gallery_players(out, 113)
    film = run["islands"]
    stream = film["stream"]
    labels = [("contact", "Hail Neri"), ("terms", "Ask to ride"), ("reply", "The invitation"),
              ("descent", "Approach"), ("landing", "Touchdown"), ("ticket", "Wait at the pier"),
              ("board", "Board the ferry"), ("channel", "Through the channel"), ("islands", "First sight"),
              ("berth", "Docking"), ("jetty", "Island jetty"), ("lighthouse", "Lighthouse bell"),
              ("bridge", "Across the bridge"), ("bells", "Grove chimes"), ("harmony", "The water lights up"),
              ("overlook", "Both islands"), ("return", "Board for town"), ("crossing", "Return crossing"),
              ("pier", "Back at the pier"), ("ascent", "Lift off"), ("orbit", "Return to orbit"),
              ("jump", "Jump home"), ("home", "Home port")]
    view = player("islands", film, 1, f'Neri’s islands · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = view.replace(" muted playsinline", " playsinline")
    body += ("<p>Choose “Lighthouse bell” for the first note or “Grove chimes” for the answer.</p>"
             "<p>The recording starts above the planet after reloading the open route. Earlier flights used shorter waits.</p>"
             "<p>Press R again while waiting to cancel. On the first crossing, families leave the boat before you board. "
             "Fly freely on arrival. Both bells reset when you leave for orbit.</p>"
             "<p>The trip costs nothing. Two crates and 22 supplies stayed in storage.</p>"
             f'<p>All {run["finalRuns"]} automated Windows runs passed on the final build. '
             "Both journals and original wins stayed intact. Recordings stay local until you finish watching.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'Opening one yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    relay = media(run["relay"]["file"], "r113-relay.png")
    body += page.figure(relay, "113.2", "Kes’s crossing · Reduced motion") if relay else "<p>Crossing view unavailable.</p>"
    body += inspection_tours(player, run, start=3)
    intro += decide.info_thread("aquila-unreal-r113-islands",
                                "Neri invites Aquila to play the bells on two islands.",
                                body_html=body, short="Play the bells")
    intro += decide.whats_next("aquila-unreal-r113-next",
                               "My pick is to let both bells open a submerged observatory beneath the bridge. Awaiting your direction.",
                               short="Next")
    return page.entry(113, "The outer islands", intro, when=run["utc"][:10]+" UTC")


def ferry(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-ferry.json").read_bytes())
    intro = decide.recap(
        "Light the beacon to bring families home. Watch the ferry cross the bay, extend its ramp and reunite two families. "
        "The ferry keeps running when you come back.",
        [("Return", "Go back to the friendly town whose sea wall or relay you repaired."),
         ("Ask", "Press H to hail the crew, then 2 after the greeting."),
         ("Land", "Press Enter after the invitation and wait for touchdown."),
         ("Signal", "Press B to open the route. Leave the light off to decide later."),
         ("Leave", "Press G to fly back to orbit. You can still trade.")],
        dict(did="Added a working ferry at both repaired towns.",
             why="Families who left during the raids can come home.",
             working="Only the town you signalled changes. Reloading keeps the ferry running.",
             not_working="The figures remain temporary. Manual controls, speakers, long sessions and Android remain untested.",
             next="My pick is a ride to the outer islands."))
    media, player = gallery_players(out, 112)
    film = run["ferry"]
    stream = film["stream"]
    labels = [("contact", "Hail Neri"), ("terms", "Ask to land"), ("reply", "The invitation"),
              ("descent", "Approach"), ("pier", "Over the pier"), ("landing", "Touchdown"),
              ("waterfront", "The sea wall"), ("steps", "On the steps"), ("harbour", "Harbour view"),
              ("beacon", "Light the beacon"), ("crossing", "First crossing"), ("berth", "Alongside"),
              ("ramp", "Ramp open"), ("families", "Coming ashore"), ("reunion", "Together again"),
              ("sailing", "Ferry departs"), ("ascent", "Lift off"), ("orbit", "Return to orbit"),
              ("jump", "Jump home"), ("home", "Home port")]
    view = player("ferry", film, 1, f'Neri’s harbour · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = view.replace(" muted playsinline", " playsinline")
    body += ("<p>Choose “Light the beacon” to jump to the crossing. Listen for the ferry answering the two high notes.</p>"
             "<p>The recording starts on the fifth flight. The first four trips used shorter waits.</p>"
             "<p>Once you signal, you can leave early. On return, the families are ashore. "
             "Press B again to follow the regular service. The raid stays paused during your visit.</p>"
             "<p>Opening the route costs nothing. Two crates and 22 supplies remained in storage.</p>"
             f'<p>All {run["finalRuns"]} automated Windows runs passed on this build. '
             "Both journals and original wins stayed intact. Recordings stay local until you finish watching.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'Opening one yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    relay = media(run["relay"]["file"], "r112-relay.png")
    body += page.figure(relay, "112.2", "Families at Kes’s pier · Reduced motion") if relay else "<p>Pier view unavailable.</p>"
    body += inspection_tours(player, run, start=3)
    intro += decide.info_thread("aquila-unreal-r112-ferry",
                                "Two adults and two children cross the bay to meet their families.",
                                body_html=body, short="First crossing")
    intro += decide.whats_next("aquila-unreal-r112-next",
                               "My pick is to ride the ferry to the outer islands. Awaiting your direction.",
                               short="Next")
    return page.entry(112, "The first ferry home", intro, when=run["utc"][:10]+" UTC")


def waterfront(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-waterfront.json").read_bytes())
    intro = decide.recap(
        "Neri and Kes invite you down after you rebuild their town. "
        "Talk above the planet, then take a shuttle to the pier. Stay as long as you like.",
        [("Return", "Fly back to the same friendly town after the repair trip."),
         ("Hail", "Press H and wait for both voices."),
         ("Choose", "Press 2 to ask to land or 1 to trade when you have room."),
         ("Land", "Press Enter after the invitation. Escape declines it."),
         ("Explore", "Use 1 to 4 for views, or fly freely. Press G to return to orbit.")],
        dict(did="Added a peaceful shuttle flight to the sea wall and island relay.",
             why="You can see who came home after your shipment arrived.",
             working="Both towns welcomed Aquila. Your ship, supplies and cargo stayed safe during the visit.",
             not_working="Models remain temporary. Manual controls, speakers, long sessions and Android remain untested.",
             next="My pick is a ferry bringing families home to the pier."))
    media, player = gallery_players(out, 111)
    film = run["waterfront"]
    stream = film["stream"]
    labels = [("contact", "Hail Neri"), ("terms", "Ask to visit"), ("reply", "Invitation"),
              ("descent", "Approach"), ("pier", "Over the pier"), ("landing", "Touchdown"),
              ("waterfront", "Sea wall"), ("steps", "On the steps"), ("harbour", "Harbour view"),
              ("ascent", "Lift off"), ("orbit", "Back in orbit"), ("jump", "Jump"), ("home", "Home port")]
    view = player("waterfront", film, 1, f'Neri’s waterfront · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = view.replace(" muted playsinline", " playsinline")
    body += ("<p>The recording starts on the fifth trip. The first four trips used shorter waits. "
             "The crew speaks in orbit. On the surface, listen for the engines, surf and chimes.</p>"
             "<p>After touchdown, move with W, A, S and D. E rises and Q descends. Hold the right mouse button and drag to turn. "
             "Reduced motion uses fixed views.</p>"
             "<p>The raid pauses during your visit. Reloading brings you back to orbit. "
             "You still had two crates and 22 supplies after returning home.</p>"
             f'<p>All {run["finalRuns"]} automated Windows runs passed on this build. '
             "Both journals and original wins stayed intact. Recordings stay local until you finish watching.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'Opening one yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    relay = media(run["relay"]["file"], "r111-relay.png")
    body += page.figure(relay, "111.2", "Kes’s island relay from the water · Reduced motion") if relay else "<p>Relay view unavailable.</p>"
    body += inspection_tours(player, run, start=3)
    intro += decide.info_thread("aquila-unreal-r111-waterfront",
                                "Follow the amber lights to the pier and see the town you helped rebuild.",
                                body_html=body, short="Waterfront")
    intro += decide.whats_next("aquila-unreal-r111-next",
                               "My pick is to reopen the ferry route and bring families home. Awaiting your direction.",
                               short="Next")
    return page.entry(111, "A peaceful landing", intro, when=run["utc"][:10]+" UTC")


def rebuilding(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-rebuilding.json").read_bytes())
    intro = decide.recap(
        "Give back the supplies and watch the town rebuild between the two holograms. "
        "Neri seals the sea wall. Kes reconnects the islands. Come back to hear what changed.",
        [("Keep", "Jump home safely with the cache for five supplies."),
         ("Call", "With the cache aboard, press H to speak to the crew."),
         ("Ask", "After both voices finish, press 2 to hear their plan."),
         ("Choose", "Press Enter after the offer to give all five, or Escape to keep them aboard."),
         ("Visit", "Return to the same friendly mine and hail the crew again.")],
        dict(did="The recovered supplies can repair the settlement that helped Aquila.",
             why="The people who saved your ship can use those parts to get home.",
             working="Both repairs survived a reload. The town kept its shipment even after a ship loss.",
             not_working="The speakers still use temporary hologram models. Physical audio output remains untested.",
             next="My pick is a peaceful landing to visit the restored waterfront."))
    media, player = gallery_players(out, 110)
    film = run["rebuild"]
    stream = film["stream"]
    labels = [("contact", "The breach"), ("terms", "Aquila offers help"), ("reply", "Before high tide"),
              ("pledge", "Send five"), ("rising", "Gates closing"), ("restored", "Lights on"),
              ("jump", "Leave orbit"), ("home", "Home port"), ("receipt", "Delivery receipt"),
              ("return", "Return visit"), ("thanks", "Neri’s answer")]
    view = player("rebuild", film, 1, f'Neri’s sea wall · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = view.replace(" muted playsinline", " playsinline")
    body += ("<p>The recording starts after the depot pickup. The next visit follows a shortened flight.</p>"
             "<p>Confirming delivers the whole cache immediately. Port stock stayed at 22 instead of rising to 27. "
             "Each partner can rebuild one settlement per region. Only that mine changes.</p>"
             "<p>If you already brought the cache home, you can send five spare supplies on a later friendly visit. "
             "The crew asks before you spend them. That option and the amount are provisional.</p>"
             f'<p>All {run["finalRuns"]} automated Windows runs passed on this build. '
             "Both journals and original wins stayed intact.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'Opening one yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    relay = media(run["relay"]["file"], "r110-relay.png")
    body += page.figure(relay, "110.2", "Kes with the island relay restored · Reduced motion") if relay else "<p>Relay view unavailable.</p>"
    body += inspection_tours(player, run, start=3)
    intro += decide.info_thread("aquila-unreal-r110-rebuilding",
                                "Watch the gates close and the lights come back on.",
                                body_html=body, short="Rebuilding")
    intro += decide.whats_next("aquila-unreal-r110-next",
                               "My pick is to land peacefully and see the repairs from the waterfront. Awaiting your direction.",
                               short="Next")
    return page.entry(110, "Rebuilding Salt Reach", intro, when=run["utc"][:10]+" UTC")


def raider_depot(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-raider-depot.json").read_bytes())
    intro = decide.recap(
        "The crew you rescued can trace the raiders. Take the ore or follow two signals to their hidden depot. "
        "Get home with the cache to earn five supplies.",
        [("Call", "Press H after the mine blast or return to a friendly mine later."),
         ("Choose", "After the reply, press 1 for ore or 2 for the trail."),
         ("Agree", "Wait for the offer, press Enter, then close the call with H."),
         ("Scan", "Press B for each violet light, then once more for the depot."),
         ("Return", "When the bay turns green, jump home with the supplies.")],
        dict(did="Neri and Kes can help Aquila track the ships that laid the mines.",
             why="Following the raiders puts the ship at risk for a bigger return.",
             working="Both routes resumed midflight and paid once after a safe jump.",
             not_working="The holograms still use temporary models. Physical speakers remain untested.",
             next="My pick is to let you return the supplies to the crew’s settlement."))
    _, player = gallery_players(out, 109)
    film = run["depot"]
    stream = film["stream"]
    labels = [("contact", "Call Neri"), ("terms", "Ask about the raiders"), ("reply", "Two echoes"),
              ("signed", "Take the trail"), ("trail", "First light"), ("course", "Approach"),
              ("signal", "Second signal"), ("depot", "Depot revealed"), ("aboard", "Cache aboard"),
              ("home", "Home port"), ("receipt", "Five supplies")]
    view = player("depot", film, 1, f'Neri’s trail · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = view.replace(" muted playsinline", " playsinline")
    body += ("<p>The recording starts after the escape on Aquila’s fourth trip. "
             "Neri hears echoes in the static. Kes picks up engine signals through the relay.</p>"
             "<p>Click a signal or steer there yourself. Stop nearby to scan. "
             "Listen for a rising note at each stop and three notes when the cache comes aboard.</p>"
             "<p>Taking the trail rules out a trade or landing that trip. Losing the ship leaves the trail open. "
             "Each partner offers one cache per regional port. The reward is provisional.</p>"
             f'<p>{run["finalRuns"]} of {run["finalAttempts"]} automated Windows runs passed. '
             "One rescue stopped without a result. Three repeats passed on the same build. Cause unknown.</p>"
             "<p>The test crew declined, called back and accepted. Port stock rose from 22 to 27. "
             "Both journals and original wins stayed intact.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'Opening one yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r109-depot",
                                "Aquila follows two echoes to the raiders’ loading bay.",
                                body_html=body, short="Depot")
    intro += decide.whats_next("aquila-unreal-r109-next",
                               "My pick is to offer a choice between keeping the supplies and helping rebuild the settlement. Awaiting your direction.",
                               short="Next")
    return page.entry(109, "The raiders’ hidden depot", intro, when=run["utc"][:10]+" UTC")


def crew_warning(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-crew-warning.json").read_bytes())
    intro = decide.recap(
        "Someone you saved calls back. Raiders mined your entry point. "
        "Follow the blue lights or steer your own way out. You have eight seconds after the call.",
        [("Return", "Visit a friendly mine after bringing the crew home."),
         ("Listen", "Neri or Kes interrupts with a warning. The fight pauses while you talk."),
         ("Move", "Press B or click the blue beacon to take their route."),
         ("Escape", "Stay outside the red ring when the mines go off. Your guns keep firing."),
         ("Reply", "Press H after the blast to tell the crew how you fared.")],
        dict(did="Gave two survivors a chance to return the favor.",
             why="Your earlier rescue changes what happens on a later trip.",
             working="Aquila cleared both minefields after reloading midflight.",
             not_working="The survivors share the current hologram models and local voices. Speakers remain untested.",
             next="My pick is to trace the raiders to a hidden depot."))
    _, player = gallery_players(out, 108)
    film = run["warning"]
    stream = film["stream"]
    labels = [("contact", "Neri calls"), ("reply", "Aquila answers"), ("mines", "Eight seconds"),
              ("course", "Blue lights"), ("clear", "Outside the ring"), ("blast", "Detonation"),
              ("hail", "Call back"), ("jump", "Jump home"), ("home", "Home port"), ("receipt", "Receipt")]
    view = player("warning", film, 1, f'Neri’s warning · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = view.replace(" muted playsinline", " playsinline")
    body += ("<p>Neri sings in the Tide Choir. Kes worked on Mera’s relay. Each calls once per regional port. "
             "The recording starts on the fourth trip, after two trades and a rescue.</p>"
             "<p>Escape skips the call and starts the clock. The lower tone means you’re clear. "
             "A hit costs 45 points, shields first. A blast can destroy your ship as the jump completes.</p>"
             "<p>Afterward, trade and landing reopen. The crew responds differently if you got hit. "
             "Earlier saves load. Use the new build for saves with the warning.</p>"
             f'<p>All {run["finalRuns"]} automated Windows checks passed on the final build. '
             "The crew called first in both runs. Steering off the marked course worked too. "
             "Both journals and original wins stayed intact.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'Opening one yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r108-warning",
                                "The singer you rescued warns Aquila about three mines.",
                                body_html=body, short="Warning")
    intro += decide.whats_next("aquila-unreal-r108-next",
                               "My pick is to follow the raiders’ trail to a hidden depot. Awaiting your direction.",
                               short="Next")
    return page.entry(108, "The crew calls back", intro, when=run["utc"][:10]+" UTC")


def partner_rescue(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-partner-rescue.json").read_bytes())
    intro = decide.recap(
        "The Tide Choir needs you. Two singers have 18 seconds of air. "
        "Find their pod, hold beside it for three seconds and bring them home. Mera can call about two engineers too.",
        [("Return", "Bring home their cutter plans, then visit the same friendly mine."),
         ("Answer", "Press H before landing. Your partner speaks first."),
         ("Choose", "After the greeting, press 2 for rescue terms or 1 for ore."),
         ("Accept", "After the reply, press Enter to agree. Escape closes the call."),
         ("Fly", "Press B to approach the gold ring. Stay still until both are aboard, then jump home.")],
        dict(did="Added a voiced distress call and a rescue under fire.",
             why="You can return a favor to someone who helped you.",
             working="Both crews made it home. Each port paid four supplies once.",
             not_working="The holograms still need better models. Manual controls and speakers remain unchecked.",
             next="My pick is to have a rescued crew guide you past an ambush."))
    _, player = gallery_players(out, 107)
    film = run["rescue"]
    stream = film["stream"]
    labels = [("contact", "Mayday"), ("terms", "How much time?"), ("reply", "The offer"),
              ("accepted", "Answer"), ("bridge", "Gold ring"), ("course", "Approach"),
              ("tether", "Hold"), ("aboard", "Two aboard"), ("thanks", "Call back"),
              ("jump", "Jump"), ("home", "Home port"), ("receipt", "Payment")]
    body = player("rescue", film, 1, f'Tide Choir · {float(stream["duration"]):.1f} seconds · Stereo',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body = body.replace(" muted playsinline", " playsinline")
    body += ("<p>The fight and air clock pause during calls. No controls appear between the holograms. "
             "After pickup, press H to tell the Choir.</p>"
             "<p>Moving breaks the hold. Keep firing while the green lights fill. "
             "The passengers need no cargo slots. Accepting rules out trade and landing that trip.</p>"
             "<p>Running out of air, leaving early or losing the ship lets you retry. "
             "Each partner pays once per region. Timing and reward remain open.</p>"
             f'<p>All {run["finalRuns"]} automated Windows checks on the final build passed. '
             "Both rescues resumed during boarding. Each port went from 18 supplies to 22. Both crates stayed sealed.</p>"
             "<p>The first run showed the pod’s underside. Both windows now face the bridge. "
             "The recording starts after two trades and uses local game voices.</p>")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>A separate fresh trip returned {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'One crate yielded {awards}. Reload kept {cargo["sealed"]} sealed. Both journals and original wins stayed intact.</p>')
    body += inspection_tours(player, run)
    intro += decide.info_thread("aquila-unreal-r107-rescue",
                                "Hear the Choir call for help and watch both singers reach safety.",
                                body_html=body, short="Rescue")
    intro += decide.whats_next("aquila-unreal-r107-next",
                               "My pick is a warning from the rescued crew before your next ambush. Awaiting your direction.",
                               short="Next")
    return page.entry(107, "Mayday over Salt Reach", intro, when=run["utc"][:10]+" UTC")


def design_trade(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-design-trade.json").read_bytes())
    intro = decide.recap(
        "Return to a mine that trusts you. Take two ore now, or teach your shipyard a new cutter design. "
        "You get a crate either way. Bring the plans home safely.",
        [("Return", "Visit the same mine after a peaceful deal."),
         ("Hail", "Press H before landing. Wait for the delegate to finish."),
         ("Choose", "Press 2 to ask for plans or 1 for ore."),
         ("Sign", "After the offer, press Enter to agree. Escape leaves the call."),
         ("Fit", "Jump home. Press T with a cutter selected to try the design.")],
        dict(did="Added two spoken deals above Salt Reach.",
             why="Peace can change what your shipyard builds.",
             working="Both designs survived the trip home, installation and another launch.",
             not_working="The hologram models still need replacing. Manual controls and speakers remain unchecked.",
             next="My pick is a rescue where you can repay the favor."))
    media, player = gallery_players(out, 106)

    def meeting(key, number, title):
        film = run[key]
        stream = film["stream"]
        marks = [("contact", "The choice"), ("terms", "Aquila asks"),
                 ("reply", "The price"), ("signed", "Plans aboard")]
        view = player(key, film, number, f'{title} · {float(stream["duration"]):.1f} seconds · Stereo',
                      [(round(stream["stops"][cue]/30, 3), label) for cue, label in marks])
        return view.replace(" muted playsinline", " playsinline")

    body = meeting("choir", 1, "Tide Choir · Ice shield")
    body += ("<p>Hold your cutter still on defense to shield a nearby shuttle. "
             "The Choir offers the plans at ports that need them.</p>")
    body += meeting("mera", 2, "Mera · Silk drive · Reduced motion")
    body += ("<p>Mera’s drive makes pursuit and travel to a waypoint 85% faster. "
             "The dish shows the controls before you call. Both meetings use the game’s voices.</p>"
             "<p>Loss before the jump costs the plans. Once learned, the design stays at that port even after a cutter falls.</p>"
             "<p>Try silk with 2 or ice with 3. After the trial, Enter shows the price. Y spends four supplies. "
             "One refit per ship. Prices remain open.</p>"
             f'<p>All {run["finalRuns"]} Windows checks on the final build passed. '
             "Both trades survived reloading. Each port went from 18 supplies to 14 after fitting.</p>"
             "<p>Both journals and original wins stayed intact. Long sessions and Android remain untested.</p>")
    body += "<h3>Back at the shipyard</h3>"
    for key, number, title in (("choir", 3, "Xanen · Ice shield installed at a silk port"),
                               ("mera", 4, "Thalrum · Silk drive installed at an ice port")):
        shot = media(run[key]["installed"]["file"], f"r106-{key}-installed.png")
        body += page.figure(shot, f"106.{number}", title) if shot else "<p>Installation view unavailable.</p>"
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += (f'<p>The separate stock trip returned {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'One crate yielded {awards}. Reload kept {cargo["sealed"]} sealed.</p>')
    body += inspection_tours(player, run, start=5)
    intro += decide.info_thread("aquila-unreal-r106-designs",
                                "Hear Aquila trade ore for the plans to protect a shuttle.",
                                body_html=body, short="Trade")
    intro += decide.whats_next("aquila-unreal-r106-next",
                               "My pick is a distress call from a trading partner. Awaiting your direction.",
                               short="Next")
    return page.entry(106, "Cutter plans for ore", intro, when=run["utc"][:10]+" UTC")


def repo_cleanup_rule():
    intro = decide.recap(
        "Cleanup now applies across Aquila. Remove disposable files when the work is verified. Check again before ending the session.",
        [("Plan", "Check free space before large jobs."),
         ("Work", "Keep temporary files separate from finished work."),
         ("Retries", "Remove leftovers from failed attempts once they serve no purpose."),
         ("Review", "Keep walkthroughs until you finish watching them."),
         ("Handoff", "Note why large temporary files remain and when they can go.")],
        dict(did="Added cleanup to the shared project instructions and session checklist.",
             why="Temporary files can fill the drive across many small tasks.",
             working="The same rule covers game work, art, tests and reports.",
             not_working="No background process deletes files.",
             next="Check ownership and dependencies before removing anything."))
    intro += decide.info_thread(
        "aquila-unreal-r105-rule", "The task index now points to the cleanup steps.",
        body_html=("<p>Keep original assets, saves, test evidence and files still in use. "
                   "Leave shared files and anything uncertain alone.</p>"
                   "<p>No additional files removed this round.</p>"), short="Project rule")
    intro += decide.whats_next("aquila-unreal-r105-next",
                               "Apply this rule as work continues. No further decision needed.", short="Next session")
    return page.entry(105, "Routine cleanup across Aquila", intro, when="2026-12-20 UTC")


def reviewed_walkthroughs():
    proof = json.loads((HERE.parents[1] / "Docs/Testing/native-recording-cleanup.json").read_bytes())
    removed = proof["removed"]
    total = proof["removedBytes"] / 1e9
    frames = removed["frames"]
    movies = (proof["removedBytes"] - frames["bytes"]) / 1e9
    free = proof["driveFreeImmediatelyAfter"] / 1e9
    intro = decide.recap(
        f"Removed {total:.1f} GB after you confirmed watching all Aquila walkthroughs. "
        "Future walkthroughs stay until you finish watching them.",
        [("Raw frames", f'{frames["count"]:,} unused images accounted for {frames["bytes"]/1e9:.1f} GB.'),
         ("Videos", f"Finished previews, working copies and report copies accounted for another {movies:.1f} GB."),
         ("Free space", f"The drive had {free:.1f} GB available immediately afterward."),
         ("History", "Earlier rounds keep their results. The retired walkthroughs can no longer play."),
         ("Check", "All remaining recording files matched their original contents.")],
        dict(did="Cleared temporary walkthroughs you had finished watching.",
             why="Each playthrough left thousands of files on a nearly full drive.",
             working="Game assets, builds, saves and test results stayed intact.",
             not_working="Old walkthroughs cannot be replayed after removal.",
             next="Keep recording a fresh full trip after each polish pass."))
    intro += decide.info_thread(
        "aquila-unreal-r104-reviewed", f'{proof["removedFiles"]:,} temporary files removed.',
        body_html=(f'<p>Checked all {proof["after"]["paths"]:,} remaining files against the earlier inventory. '
                   'No unexpected losses. All 35 files marked for keeping remain.</p>'
                   '<p>Another report still uses one shared source. I left it in place. '
                   'No game launch or gameplay changes.</p>'),
        short="Storage check", follows="aquila-unreal-r103-frames")
    intro += decide.whats_next("aquila-unreal-r104-next",
                               "After you finish watching future walkthroughs, I’ll clear their disposable copies and unused frames.",
                               short="Future reviews")
    return page.entry(104, "Walkthrough cleanup", intro, when="2026-12-20 UTC")


def recording_space():
    intro = decide.recap(
        "No. I marked recordings temporary and kept them. Most space goes to individual frames saved while making videos. "
        "I recommend removing unused frames after checking playback and report history.",
        [("Temporary recordings", "258.2 GB across the project."),
         ("Free space", "57.6 GB left on the project drive at the check."),
         ("Last round", "Raw frames alone added 11.3 GB."),
         ("Review first", "Up to 197.1 GB of frames match completed recordings and passed the first screening."),
         ("Keep", "Preserve finished videos, reports, test evidence, assets, saves and builds.")],
        dict(did="Checked storage use and free drive space.",
             why="Repeated playthroughs leave thousands of separate images behind.",
             working="All 6,406 files from round 102 have storage labels.",
             not_working="Marking a file temporary never removes it.",
             next="Choose whether to clear unused frames once or after each round."))
    intro += decide.question(
        "aquila-unreal-r103-frames", "When may I permanently delete unused raw frames from verified Aquila recordings?",
        [("ongoing", "Now and after future checks (my recommendation)"),
         ("once", "Once for existing recordings"),
         ("keep", "Keep everything")],
        short="Raw frames",
        excerpt_html=("Raw frames and video storage",
                      "<table><thead><tr><th>Temporary files</th><th>Recorded size</th><th>Proposed action</th></tr></thead>"
                      "<tbody><tr><td>Raw frames matching completed exports</td><td>197.10 GB</td><td>Check before removal</td></tr>"
                      "<tr><td>Video files, including report copies</td><td>12.76 GB</td><td>Keep all</td></tr>"
                      "<tr><td>Other temporary files in the inventory</td><td>48.35 GB</td><td>Keep all</td></tr></tbody></table>"),
        why="I recommend ongoing cleanup because each playthrough leaves more frames. You cannot recover every original detail from compressed video.")
    intro += decide.info_thread(
        "aquila-unreal-r103-space", "Nothing deleted. Aquila’s storage rules require separate approval.",
        body_html=("<p>43 test runs matched 68 completed exports by file size and frame count. "
                   "The first check excluded shared files and known report or test references. "
                   "The remaining 118,329 frames still need review. Actual savings may be lower.</p>"
                   "<p>After approval, rescan and check playback, links, report rebuilds and test needs before deleting anything. "
                   "Keep anything uncertain.</p>"), short="Disk check")
    intro += decide.whats_next("aquila-unreal-r103-next",
                               "Cleanup waits for your choice. Game work stays paused.", short="Approval")
    return page.entry(103, "Recording storage", intro, when="2026-12-20 UTC")


def regional_refits(out):
    root = HERE.parents[1]
    run = json.loads((root / "Docs/Testing/native-cutter-refits.json").read_bytes())
    intro = decide.recap(
        "Run the same rescue free at any base. The silk drive gets you into range sooner. "
        "The ice shield protects your shuttle while you hold position.",
        [("Practice", "Select a cutter at the station and press T."),
         ("Pursuit", "The Xanen silk drive adds 85% to pursuit and waypoint speed."),
         ("Defense", "Hold still to recharge the ice shield and cover the nearby shuttle."),
         ("Price", "Silk and ice ports sell their own designs for four local supplies each."),
         ("Risk", "Lose the cutter and its equipment goes with it.")],
        dict(did="Added two cutter upgrades and a free rescue trial.",
             why="Try both tactics before risking your ship or spending supplies.",
             working="Both purchases survived a reload and worked in orbit.",
             not_working="Earlier builds cannot read saves with the new equipment.",
             next="Consider trading with another civilization for its design."))
    media, player = gallery_players(out, 102)
    film = run["refit"]
    stream = film["stream"]
    marks = [("yard", "Fitting wrench"), ("stock", "Standard pursuit"), ("jump", "Jump under fire"),
             ("standard", "Standard result"), ("silk", "Silk drive"), ("drive", "Engines"),
             ("speed", "Pursuit results"), ("hold", "Standard defense"), ("fire", "Incoming fire"),
             ("baseline", "Defense result"), ("ice", "Shield link"), ("cover", "Jump with ice"),
             ("cooling", "Defense results"), ("quote", "Check price"), ("paid", "Installed"),
             ("hull", "Inspect the hull"), ("live", "Live deployment")]
    body = player("refit", film, 1, f'Four rescues and a paid launch · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key] / 30, 3), label) for key, label in marks])
    body += ("<p>Windows Start · Aquila – Extraction. Press T at the station with a cutter selected. "
             "Use 1 for stock, 2 for silk or 3 for ice. Space switches between intercept and hold.</p>"
             "<p>Finish the local trial. Enter shows the price. Y pays once. Escape returns to the dock. "
             "Silk ports sell drives. Ice ports sell shields. Other ports offer practice only.</p>"
             "<p>The recording speeds through one extra silk run before checkout. "
             "Practice left 15 supplies. Fitting left 11. Launch left four.</p>")
    ice = media(run["ice"]["file"], "r102-ice.png")
    body += (page.figure(ice, "102.2", "Ice radiators on the second test cutter · Reduced motion")
             if ice else "<p>Ice cutter view unavailable.</p>")
    body += ("<h3>Same wave, one crate saved every time</h3>"
             "<p>Each run starts with 15% shield. The jump starts nine seconds in and lasts four seconds.</p>"
             "<table><thead><tr><th>Order</th><th>Cutter</th><th>First shot</th><th>Shuttle docked</th>"
             "<th>Hull damage</th><th>Shuttle health</th></tr></thead><tbody>")
    for score in run["results"]:
        body += (f'<tr><td>{score["order"].title()}</td><td>{score["kit"].title()}</td>'
                 f'<td>{score["firstShotFrame"]/30:.2f} s</td><td>{score["dockFrame"]/30:.2f} s</td>'
                 f'<td>{score["hullDamage"]}%</td><td>{score["shuttle"]}%</td></tr>')
    cargo = run["cargo"]
    body += ("</tbody></table><p>Every cutter sank in the first version. I tried four sites and three jump timings. "
             "The easier wave shows the difference between both tactics. Price and combat tuning remain provisional.</p>"
             "<p>Two early checks tried to click the inspection camera. Corrected the test route. "
             f'All {run["finalRuns"]} final Windows checks passed, including older saves and lost ships. '
             "Both original wins and both journals stayed unchanged. No audio check this round.</p>"
             f'<p>The separate full trip used a stock cutter. It returned {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'After opening one crate, the reload kept {cargo["reloadedUnits"]} units and {cargo["sealed"]} sealed crates.</p>')
    body += inspection_tours(player, run, start=3)
    old, _ = gallery_players(out, 99)
    prior = json.loads((root / run["source"]["previous"]["file"]).read_bytes())
    last = old(prior["clip"]["file"], "r99-extraction.mp4")
    if last:
        body += f'<p>Compare the <a href="{last}">round 99 trip</a> at the same chapter times.</p>'
    intro += decide.info_thread("aquila-unreal-r102-trials",
                                "Silk fired 0.23 seconds sooner. Ice kept the cutter intact and the shuttle at 90% health.",
                                body_html=body, short="Rescue trials")
    intro += decide.whats_next("aquila-unreal-r102-next",
                               "My pick is trading for a foreign design during a voiced meeting. That waits for your call.",
                               short="Trade")
    return page.entry(102, "Regional cutter refits", intro, when="2026-12-20 UTC")


def cutter_refit_proposal():
    intro = decide.recap(
        "My pick is regional refits. Try two versions of your cutter in the same wreck rescue before spending supplies.",
        [("Mission", "Bring a lost crate home while raiders close on your shuttle."),
         ("Xanen silk", "A lighter drive lets you race out and intercept the raiders."),
         ("Local ice", "A cooled shield lets you hold position under fire while the shuttle docks."),
         ("Trial", "Keep the wreck, enemy wave and starting positions identical."),
         ("Decision", "Compare the cargo saved and hull damage before choosing a refit.")],
        dict(did="Checked how local materials already affect combat.",
             why="Your choice of galaxy should change how you protect your cargo.",
             working="The shipyard already unlocks regional weapons at city level three.",
             not_working="You cannot try these two refits at the dock yet.",
             next="Start with one cutter and a free practice fight."))
    intro += decide.info_thread(
        "aquila-unreal-r101-refits", "The existing silk and ice regions already favor speed and shield recovery.",
        body_html=("<p>The proposal gives you a chance to fly both versions before buying. "
                   "A practice run would leave your real ship and wreck untouched.</p>"
                   "<p>Prices and balance remain open. No game changes this round.</p>"), short="Refits")
    intro += decide.whats_next("aquila-unreal-r101-next",
                               "If you pick refits, test the stock cutter first so each upgrade has a fair comparison.",
                               short="First test")
    return page.entry(101, "Two ways to bring a crate home", intro, when="2026-12-20 UTC")


def hologram_art_note():
    intro = decide.recap(
        "Keep the meeting scene. Replace the hologram character models in a later art pass.",
        [("Your core", "Aquila keeps speaking for you."),
         ("Delegates", "The Tide Choir and Mera keep their voices."),
         ("Movement", "Keep the gestures and facial animation."),
         ("Camera", "Keep the wide views and close-ups above the planet."),
         ("View", "No menus or labels during the conversation.")],
        dict(did="Added the model replacements to the art backlog.",
             why="The characters need more detail.",
             working="Round 99 remains playable.",
             not_working="The current models are temporary.",
             next="Leave the artwork for later."))
    intro += decide.info_thread(
        "aquila-unreal-r100-art", "The meeting plan now names all three characters.",
        body_html="<p>No game changes or new build.</p>", short="Art note")
    intro += decide.whats_next("aquila-unreal-r100-next",
                               "New models can wait until you return to character art.", short="Later")
    return page.entry(100, "Hologram models for later", intro, when="2026-12-20 UTC")


def orbital_dialogue(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-orbital-dialogue.json").read_bytes())
    intro = decide.recap(
        "Two holograms hover above the planet. Your core and the delegate speak face to face. No cockpit, menus or cursor.",
        [("Call", "Press H above a contested ocean mine before sending guards."),
         ("Ask", "After the greeting, press 1 to hear the terms."),
         ("Agree", "After the offer, press Enter to give your word."),
         ("Leave", "H or Escape ends the call. A signed deal still stands."),
         ("Return", "Past visits change the greeting and the price.")],
        dict(did="Aquila speaks for you. The Tide Choir or Mera answers.",
             why="You wanted to meet the people who live below.",
             working="The battle pauses. You choose whether to take the deal.",
             not_working="Spoken lines need English Windows voices. No microphone input.",
             next="Regional refits remain open."))
    _, player = gallery_players(out, 99)

    def meeting(key, number, title):
        film = run[key]
        stream = film["stream"]
        marks = [("contact", "First words"), ("terms", "Aquila asks"),
                 ("reply", "Their offer"), ("signed", "Agreement")]
        view = player(key, film, number, f'{title} · {float(stream["duration"]):.1f} seconds · Stereo',
                      [(round(stream["stops"][cue]/30, 3), label) for cue, label in marks])
        return view.replace(" muted playsinline", " playsinline")

    body = meeting("choir", 1, "The Tide Choir")
    body += ("<p>The camera moves closer for the offer. Watch the hands, eyes and jaw as each speaker takes a turn.</p>"
             "<p>Both meetings use the game’s stereo mix. Two local Windows voices read the scripted lines. "
             "The delegates share one voice. The Choir speaks in layers. Mera has a faint echo.</p>")
    body += meeting("mera", 2, "Mera · Reduced motion")
    cargo = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in cargo["awards"])
    body += ("<p>Reduced motion holds the camera and hands still. The jaw and visor follow the voices.</p>"
             "<p>Left-click once after each pause to ask, then agree. Right-click to leave.</p>"
             f'<p>All {run["finalRuns"]} automated Windows checks passed. Both calls had six speaking turns. '
             "Declining paid nothing. Each agreement survived a reload and counted once.</p>"
             "<p>An early test timed out after the longer conversation. I extended the test and fixed faces showing through the projections.</p>"
             "<p>Local speech recognition picked up both sides. Physical speakers remain unchecked. Both journals and both original wins stayed intact.</p>"
             "<p>The separate full trip skipped the optional call and landing. "
             f'It brought home {cargo["delivered"]} crates and {cargo["ore"]} ore. '
             f'One crate yielded {awards}. After reloading, {cargo["sealed"]} crates remained sealed.</p>')
    body += inspection_tours(player, run, start=3)
    old, _ = gallery_players(out, 98)
    prior = json.loads((HERE.parents[1] / run["source"]["previous"]["file"]).read_bytes())
    last = old(prior["clip"]["file"], "r98-extraction.mp4")
    if last:
        body += f'<p>Compare the <a href="{last}">round 98 trip</a> at the same chapter times.</p>'
    intro += decide.info_thread("aquila-unreal-r99-speech",
                                "Hear Aquila answer the Tide Choir’s call for help.",
                                body_html=body, short="Meetings")
    intro += decide.whats_next("aquila-unreal-r99-next",
                               "Waiting for your direction before changing the shipyard.",
                               short="Next")
    return page.entry(99, "Voices above Salt Reach", intro, when="2026-12-20 UTC")


def wreck_recovery(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-wreck-recovery.json").read_bytes())
    film = run["wreck"]
    stock = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in stock["awards"])
    intro = decide.recap(
        "Your cutter breaks apart. One crate survives. Take another ship back to the planet and send your shuttle.",
        [("What survives", "Your best sealed crate. An empty hull leaves gray scrap."),
         ("Find it", "Press R on the star chart or select the tug inside the gold rings."),
         ("Return", "Choose a spare ship or build one. Keep one cargo slot free."),
         ("Recover", "Press R in orbit. Wait for the tug’s light to turn green, then jump home."),
         ("Jump early", "The signal stays if the crate hasn’t docked yet.")],
        dict(did="New losses leave a broken hull and a signal at the planet.",
             why="The AI core can return for cargo even after losing its ship.",
             working="Recover one wreck per trip, oldest first at that planet. Shuttle replacements retry the order.",
             not_working="Past losses had no saved location. Older builds cannot read a shipyard with wrecks.",
             next="My next pick is regional refits. Try a local engine or shield before buying it."))
    media, player = gallery_players(out, 98)
    stream = film["stream"]
    marks = [("cargo", "First cutter"), ("hit", "Last stand"), ("lost", "Loss receipt"),
             ("chart", "Follow the signal"), ("rebuild", "Replacement cutter"), ("fit", "Check destination"),
             ("wreck", "Broken hull"), ("inspect", "Recovery order"), ("send", "Send shuttle"),
             ("inbound", "Crate inbound"), ("aboard", "Back aboard"), ("jump", "Jump home"),
             ("home", "Delivery"), ("receipt", "Secured")]
    body = player("wreck", film, 1, f'One loss, two cutters · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), label) for key, label in marks])
    body += ("<p>The first cutter fell in wave two. The loss paid nothing. The second cutter brought back one green crate.</p>"
             "<p>The game reloaded after the order, during the return flight and after docking. The crate counted once.</p>"
             "<p>The recording shortens the losing fight, travel and shipyard work.</p>")
    chart = media(run["second"]["file"], "r98-chart.png")
    body += (page.figure(chart, "98.2", "Gold rings mark the lost cutter · Reduced motion") if chart else
             "<p>Local chart view unavailable.</p>")
    body += (f'<p>{run["finalRuns"]} automated Windows runs passed. Checked two wrecks at one planet, a loaded shuttle, early departure and another loss. '
             "The game rejected five damaged saves. Both journals and both original wins stayed intact.</p>"
             "<p>Only the cutter wreck got a visual check. Audio remains untested.</p>"
             f'<p>A separate fresh trip without a landing or workshop crew returned {stock["delivered"]} crates and {stock["ore"]} ore. '
             f'One crate yielded {awards}. Reload kept those supplies and {stock["sealed"]} sealed crates.</p>')
    body += inspection_tours(player, run, start=3)
    old, _ = gallery_players(out, 97)
    prior = json.loads((HERE.parents[1] / run["source"]["previous"]["file"]).read_bytes())
    last = old(prior["clip"]["file"], "r97-extraction.mp4")
    visits = old(prior["visits"]["file"], "r97-visits.mp4")
    if last and visits:
        body += (f'<p>Compare the <a href="{last}">round 97 trip</a> at the same chapter times. '
                 f'Or watch <a href="{visits}">four visits to Salt Reach</a>.</p>')
    intro += decide.info_thread("aquila-unreal-r98-wreck",
                                "Watch the second cutter find the first one above Iovos 2.",
                                body_html=body, short="Recovery")
    intro += decide.whats_next("aquila-unreal-r98-next",
                               "Regional refits await your go-ahead. Start with one ship and compare how two local upgrades change the same fight.",
                               short="Next")
    return page.entry(98, "Recover your lost cargo", intro, when="2026-12-20 UTC")


def return_visits(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-settlement-memory.json").read_bytes())
    film = run["visits"]
    stock = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in stock["awards"])
    intro = decide.recap(
        "The Tide Choir used your ore to hold back the sea. Return and they offer you an extra ore.",
        [("First deal", "One crate and one ore."),
         ("After sharing", "One crate and two ore. The crossing lights up."),
         ("After sending guards", "One crate without ore. The crossing closes."),
         ("Make peace", "Accept those terms once. They trust you again next time."),
         ("Walk away", "Leave without signing or deploying to keep the previous terms.")],
        dict(did="Each mine remembers the last deal you signed or the guards you sent.",
             why="Your choice changes the next offer at that mine. Nearby settlements set their own terms.",
             working="Check the offer before launch. In orbit, press H to hail, 1 to discuss and Enter to sign.",
             not_working="Older builds cannot load a shipyard once it records a visit.",
             next="My next pick is a wreck you can return to salvage."))
    media, player = gallery_players(out, 97)
    stream = film["stream"]
    marks = [("yard", "Fitting"), ("first", "First call"), ("split", "Equal shares"),
             ("share", "Sign"), ("welcome", "Second visit"), ("bonus", "Extra ore"),
             ("guards", "Send guards"), ("wary", "Third visit"), ("repair", "Their terms"),
             ("peace", "Make peace"), ("restored", "Fourth visit"), ("reward", "Trust restored"),
             ("trusted", "Shipment"), ("home", "Home port")]
    body = player("visits", film, 1, f'Four visits · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), label) for key, label in marks])
    body += ("<p>On the second visit, the core closes the call with H and deploys guards with G. "
             "That costs one fighter pack. The trip skips part of the fight and most travel.</p>"
             "<p>Only a safe jump banks your cargo. The mine remembers your choice even if you lose the ship.</p>")
    guest = media(run["second"]["file"], "r97-mera.png")
    body += (page.figure(guest, "97.2", "Mera’s relay after the landing · Reduced motion") if guest else
             "<p>Local view of Mera unavailable.</p>")
    body += (f'<p>{run["finalRuns"]} automated Windows runs passed. Both delegates remembered the same choices across four trips with four reloads each.</p>'
             "<p>Checked neighboring mines, crew, early jumps, loss, repeat claims, older saves and all 16 walker pairs. "
             "The game rejected four damaged histories. Both journals and both original wins stayed intact.</p>"
             "<p>Ore amounts are provisional. Audio remains untested.</p>"
             f'<p>A separate fresh trip without a landing or workshop crew returned {stock["delivered"]} crates and {stock["ore"]} ore. '
             f'One crate yielded {awards}. Reload kept those supplies and {stock["sealed"]} sealed crates.</p>')
    body += inspection_tours(player, run, start=3)
    old, _ = gallery_players(out, 96)
    prior = json.loads((HERE.parents[1] / run["source"]["previous"]["file"]).read_bytes())
    last = old(prior["clip"]["file"], "r96-extraction.mp4")
    call = old(prior["contact"]["file"], "r96-contact.mp4")
    if last and call:
        body += (f'<p>Compare the <a href="{last}">round 96 trip</a> at the same chapter times. '
                 f'Or watch <a href="{call}">first contact</a>.</p>')
    intro += decide.info_thread("aquila-unreal-r97-return",
                                "Watch the Tide Choir close the crossing, then reopen it when the core makes peace.",
                                body_html=body, short="Four visits")
    intro += decide.whats_next("aquila-unreal-r97-next",
                               "After a ship loss, mark the wreck on the chart. Recovery rules and regional refits remain open.",
                               short="Next")
    return page.entry(97, "Return to Salt Reach", intro, when="2026-12-20 UTC")


def first_contact(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-contact.json").read_bytes())
    film = run["contact"]
    stock = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in stock["awards"])
    intro = decide.recap(
        "The Tide Choir needs ore to mend a sea wall. Your ship’s AI can split the shipment or send guards. "
        "Mera, a cybernetic visitor at another mine, needs a new relay.",
        [("Hail", "In orbit over a contested ocean mine, press H or select the upper right dish."),
         ("Offer", "Press 1 or choose the crate. Orbit pauses while you talk."),
         ("Sign", "Press Enter or choose the gate. Each side gets one crate and one ore."),
         ("Decline", "Close with H before signing. You can still send guards with G."),
         ("Return", "After signing, close with H. Extract safely to keep your share.")],
        dict(did="Added two delegates with different signals and reasons to share the mine.",
             why="The core can get cargo without risking a ground fight.",
             working="Signing keeps your fighter pack. You cannot claim the same shipment again after a reload.",
             not_working="No counteroffers or lasting treaties. The orbital fleet still attacks.",
             next="A second visit could show what happened to the sea wall."))
    media, player = gallery_players(out, 96)
    stream = film["stream"]
    marks = [("yard", "Fitting"), ("bridge", "Find the dish"), ("contact", "Tide Choir"),
             ("terms", "Equal shares"), ("inspect", "Read terms"), ("signed", "Agreement"),
             ("receipt", "Receipt"), ("jump", "Jump"), ("home", "Home port")]
    body = player("contact", film, 1, f'First contact · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), label) for key, label in marks])
    body += ("<table><thead><tr><th>Choice</th><th>Fighter packs spent</th><th>Surface cargo</th></tr></thead><tbody>"
             "<tr><td>Share</td><td>None</td><td>One sealed crate and one local ore. No landing this trip.</td></tr>"
             "<tr><td>Send guards</td><td>One</td><td>Up to two sealed crates if the guards hold the mine.</td></tr></tbody></table>"
             "<p>Sharing needs a free slot beyond any cargo on the returning shuttle. Losing the ship costs your share.</p>"
             "<p>The circled i shows the terms. Dismiss a pinned note before choosing. An offer alone costs nothing.</p>")
    guest = media(run["second"]["file"], "r96-mera.png")
    body += (page.figure(guest, "96.2", "Mera · Cybernetic visitor · Reduced motion") if guest else
             "<p>Local view of Mera unavailable.</p>")
    body += ("<p>The mine determines who answers. Neither visitor claims an entire galaxy.</p>"
             "<p>I backed the receiver with a solid disc after passing ships showed through the signal.</p>"
             f'<p>{run["finalRuns"]} automated Windows runs passed on the final build. '
             "Both delegates returned one crate and one ore. Home supplies rose from 15 to 17.</p>"
             "<p>Checked all five danger grades, withdrawal, full holds, loss, repeat claims, earlier saves and all 16 walker pairs.</p>"
             "<p>Both journals and both original wins stayed intact. Audio remains untested.</p>"
             f'<p>A separate fresh trip without a landing or workshop crew returned {stock["delivered"]} crates and {stock["ore"]} ore. '
             f'One crate yielded {awards}. Reload kept those supplies and {stock["sealed"]} sealed crates.</p>')
    body += inspection_tours(player, run, start=3)
    old, _ = gallery_players(out, 95)
    prior = json.loads((HERE.parents[1] / run["source"]["previous"]["file"]).read_bytes())
    last = old(prior["clip"]["file"], "r95-extraction.mp4")
    guards = old(prior["landing"]["file"], "r95-plans.mp4")
    if last and guards:
        body += (f'<p>Compare the <a href="{last}">round 95 trip</a> at the same chapter times. '
                 f'Or watch the <a href="{guards}">guard landing</a>.</p>')
    intro += decide.info_thread("aquila-unreal-r96-contact",
                                "Watch the core negotiate with the Tide Choir and bring its share home.",
                                body_html=body, short="First contact")
    intro += decide.whats_next("aquila-unreal-r96-next",
                               "My next pick is a return visit. Let the settlement remember whether you shared or sent guards. Still open.",
                               short="Next")
    return page.entry(96, "First contact at Salt Reach", intro, when="2026-12-20 UTC")


def landing_orders(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-landing-plans.json").read_bytes())
    landing = run["landing"]
    stock = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in stock["awards"])
    intro = decide.recap(
        "You can give each walker a job before the ship leaves port. "
        "Try putting the taller one on siege duty and sending the shorter one up for air cover.",
        [("Open", "At an ocean base with a contested mine, press G or select the robot on the fitting deck."),
         ("Assign", "Select a control below each walker. Left arrow cycles the taller walker’s orders. Right arrow cycles the shorter walker’s orders."),
         ("Inspect", "Read the circled i without changing an order. Green marks your choice."),
         ("Save", "Press G to return to fitting. Pack fighter stores. Launch saves the plan for one trip."),
         ("Drop", "In orbit, press G to send the squad. One fighter pack covers all six robots.")],
        dict(did="Added a staging deck with the same weapons and moving wings you see in battle.",
             why="Set up the first attack without racing the orbital fight.",
             working="All 16 pairs kept their starting orders after reload. Later commands still work.",
             not_working="Leaving the site before launch clears the draft. Squad size stays fixed.",
             next="Manual playtesting can show whether the two sets of controls are easy to read."))
    _, player = gallery_players(out, 95)
    stream = landing["stream"]
    marks = [("fitting", "Find the deck"), ("pair", "Both walkers"), ("swap", "Swap guns"),
             ("wings", "Unfold wings"), ("brief", "Air orders"), ("ready", "Review"),
             ("orbital", "Deploy"), ("drop", "Descent"), ("ramp", "Ramp"), ("chase", "Infantry"),
             ("field", "Takeoff"), ("sensor", "Siege cannon"), ("mine", "Air cover"),
             ("city", "Firing line"), ("flight", "Battlefield"), ("lift", "Cargo"),
             ("return", "Orbit"), ("jump", "Jump"), ("home", "Home port")]
    body = player("plans", landing, 1, f'Salt Reach · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), label) for key, label in marks])
    body += ("<table><thead><tr><th>Control</th><th>Opening order</th></tr></thead><tbody>"
             "<tr><td>Circular arrow</td><td>Auto. The 8 m walker shells the battery, then flies. The 6.2 m walker closes in.</td></tr>"
             "<tr><td>Cannon</td><td>Siege. Stay grounded and fire shells at range.</td></tr>"
             "<tr><td>Two chevrons</td><td>Assault. Close with the rotary gun and maul.</td></tr>"
             "<tr><td>Wings</td><td>Air support. Walk clear of the ramp, then take off.</td></tr></tbody></table>"
             "<p>Both frames keep their height, armor and scout. No extra cost for swapping weapons.</p>"
             "<p>After landing, follow a walker with 7 or 8. Use Z for siege, C for assault, V for flight or T for auto.</p>"
             f'<p>{landing["survivors"]} guards survived. The ship brought home {landing["crates"]} crates, including two from the mine.</p>'
             "<p>Older trips keep their original squads. Earlier builds cannot resume trips with custom orders.</p>"
             "<p>Moved the deck inward after the sky cut into the planet. Checked the horizon again in the new view.</p>"
             f'<p>{run["finalRuns"]} automated Windows runs passed on the final build. Both journals and original victories stayed intact.</p>'
             "<p>The separate full trip followed round 94’s route without the optional workshop crew or a landing.</p>"
             f'<p>The cutter returned with {stock["delivered"]} crates and {stock["ore"]} ore. '
             f'One crate yielded {awards}. Reload kept those supplies and {stock["sealed"]} sealed crates.</p>')
    body += inspection_tours(player, run)
    prior = json.loads((HERE.parents[1] / run["source"]["previous"]["file"]).read_bytes())["clip"]
    old_media, _ = gallery_players(out, 94)
    previous = old_media(prior["file"], "r94-extraction.mp4")
    if previous:
        body += f'<p>Compare the <a href="{previous}">round 94 trip</a> at the same chapter times.</p>'
    intro += decide.info_thread("aquila-unreal-r95-orders",
                                "Watch the walkers trade weapons, then follow the smaller one off the ramp.",
                                body_html=body, short="Landing orders")
    intro += decide.whats_next("aquila-unreal-r95-next",
                               "My next pick is first contact at the mine. Offer to share the ore before sending guards. Still open.", short="Next")
    return page.entry(95, "Walker orders before launch", intro, when="2026-12-20 UTC")


def workshop_review(out):
    run = json.loads((HERE.parents[1] / "Docs/Testing/native-workshop.json").read_bytes())
    haul = run["cargo"]
    awards = " and ".join(f'{a["amount"]} {a["item"].lower()}' for a in haul["awards"])
    intro = decide.recap(
        "Your cargo robot brings a fresh magazine to the fighter. You decide whether both robots join the next trip. "
        "If you lose them, the same presses can build replacements from opened crates.",
        [("Workshop", "Open the AI core. Select the mill between the arrow and vault."),
         ("Magazine", "Select the three rounds. Spend 2 iron on 12 heavy shots."),
         ("Risk", "The scout flies the lead fighter. The hauler rides the ship."),
         ("Loss", "Losing the fighter costs the scout. Losing the ship costs both robots."),
         ("Recovery", "Use the Treasure Room shuttle for more supplies, even with both presses empty.")],
        dict(did="Connected opened crates, the mill, the cargo robot and the lead fighter.",
             why="You can spend iron to hit harder and risk the two robots you built.",
             working="The crew survived a safe jump. A separate defeat led to two paid replacements.",
             not_working="One magazine per trip. Costs still need playtesting.",
             next="The workshop stays optional. Ordinary trips keep their existing loadout."))
    _, player = gallery_players(out, 94)
    film = run["workshop"]
    stream = film["stream"]
    labels = [("core", "AI core"), ("mill", "Mill"), ("iron", "Iron"), ("press", "Press"),
              ("drive", "Pickup"), ("carry", "Delivery"), ("handoff", "Handoff"), ("loaded", "Risk"),
              ("armed", "Assigned"), ("combat", "Danger five"), ("fire", "Fighter fire"), ("loss", "Ship lost"),
              ("scout", "Scout price"), ("assembly", "Scout"), ("hauler", "Hauler price"),
              ("rebuild", "Hauler"), ("restored", "Both back")]
    body = player("workshop", film, 1, f'Workshop and losses · {float(stream["duration"]):.1f} seconds · Silent',
                  [(round(stream["stops"][key]/30, 3), title) for key, title in labels])
    body += ("<p>Test crew started with both free kits, 8 iron, 2 copper and 1 silica.</p>"
             "<p>The magazine turns green on delivery. Twelve amber lamps below the fighter mean the crew stays home.</p>"
             "<p>Select the small fighter to assign both robots. The lamps turn green. Select again before launch to stand down.</p>"
             "<p>The first twelve shots hit with 14 force before armor. Later shots use the usual 8.</p>"
             "<p>The test skips ahead after the opening shots. The ship went down at danger level five.</p>"
             "<table><thead><tr><th>Order</th><th>Iron</th><th>Other cost</th><th>Time</th></tr></thead><tbody>"
             "<tr><td>Magazine</td><td>2</td><td>None</td><td>12 seconds</td></tr>"
             "<tr><td>Scout</td><td>2</td><td>1 silica</td><td>5 seconds</td></tr>"
             "<tr><td>Hauler</td><td>4</td><td>2 copper</td><td>5 seconds</td></tr></tbody></table>"
             "<p>Inspect each press for prices. Orders spend stock immediately and cannot be canceled. Paid jobs resume after restart.</p>"
             "<p>Both robots came back with zero materials left. Older builds cannot read workshop saves.</p>"
             "<p>One early test replaced the cargo count after salvage. The corrected check keeps what the shuttle brought back.</p>"
             f'<p>{run["finalRuns"]} Windows runs passed on the final build. Both journals and both original victories stayed intact.</p>'
             "<p>The full trip used a separate fresh profile without the optional crew.</p>"
             f'<p>The cutter returned with {haul["delivered"]} crates and {haul["ore"]} ore. '
             f'One crate yielded {awards}. Reload kept the materials and {haul["sealed"]} sealed crates.</p>')
    body += inspection_tours(player, run)
    earlier = json.loads((HERE.parents[1] / run["source"]["previous"]["file"]).read_bytes())["clip"]
    if run["clip"]["stream"]["stops"] != earlier["stream"]["stops"]:
        raise ValueError("Check the full trip against round 88")
    old_media, _ = gallery_players(out, 88)
    earlier_movie = old_media(earlier["file"], "r88-extraction.mp4")
    if earlier_movie:
        body += f'<p>Same route and chapter times as the <a href="{earlier_movie}">round 88 trip</a>.</p>'
    intro += decide.info_thread("aquila-unreal-r94-workshop",
                                "Watch the hauler deliver a magazine, then rebuild both lost robots.",
                                body_html=body, short="Supply run")
    intro += decide.whats_next("aquila-unreal-r94-next",
                               "Prices and crew risks stay provisional until a manual playtest. No decision needed.", short="Playtest")
    return page.entry(94, "Ammunition and replacement robots", intro, when="2026-12-20 UTC")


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
            '<p>At 23 seconds the corvette took the main berth. The cutter sat to one side.</p>')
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
    if "<video " in body:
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
    body += "<p>The camera watches for firing turrets, close passes, incoming rounds and breakups. No preset shot times.</p>"
    if "<video " in body:
        body += '<p><a href="media/r55-movie.mp4" download="MovieNight.mp4">Save this preview for offline playback</a></p>'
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
        body = "<p>Temporary playback removed after review.</p>"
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
        if key == "fight" and not source.is_file() and not (out / "media" / filename).is_file():
            return f"<p>{html.escape(title)} · Temporary playback removed after review.</p>"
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
            return f"<p>{caption} · Temporary playback removed after review.</p>"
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
            return f"<p>{title} · Temporary playback removed after review.</p>"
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
            return f"<p>{caption} · Temporary playback removed after review.</p>"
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
            if source.endswith(".mp4"):
                return f"<p>{html.escape(caption)} · Temporary playback removed after review.</p>"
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
            return f"<p>{html.escape(caption)} Temporary playback removed after review.</p>"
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
            return f"<p>{html.escape(caption)} Temporary playback removed after review.</p>"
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
            return f"<p>{html.escape(caption)} Temporary playback removed after review.</p>"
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
        body = "<p>Temporary playback removed after review.</p>"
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
    entry = workshop_review(out) + entry
    entry = landing_orders(out) + entry
    entry = first_contact(out) + entry
    entry = return_visits(out) + entry
    entry = wreck_recovery(out) + entry
    entry = orbital_dialogue(out) + entry
    entry = hologram_art_note() + entry
    entry = cutter_refit_proposal() + entry
    entry = regional_refits(out) + entry
    entry = recording_space() + entry
    entry = reviewed_walkthroughs() + entry
    entry = repo_cleanup_rule() + entry
    entry = design_trade(out) + entry
    entry = partner_rescue(out) + entry
    entry = crew_warning(out) + entry
    entry = raider_depot(out) + entry
    entry = rebuilding(out) + entry
    entry = waterfront(out) + entry
    entry = ferry(out) + entry
    entry = islands(out) + entry
    entry = observatory(out) + entry
    entry = combat_priority() + entry
    entry = planet_surface(out) + entry
    entry = unit_cameras() + entry
    entry = resource_sites() + entry
    entry = mine_run(out) + entry
    entry = second_load(out) + entry
    entry = forest_run(out) + entry
    entry = surface_checkpoint() + entry
    entry = logging_direction(out) + entry
    entry = forest_layout() + entry
    entry = repeat_logging(out) + entry
    entry = logging_scale() + entry
    entry = forest_scale(out) + entry
    entry = forest_movie(out) + entry
    entry = harvest_crews(out) + entry
    entry = timber_treasure() + entry
    entry = timber_campaign(out) + entry
    entry = mine_defense(out) + entry
    entry = next_ground_operation() + entry
    entry = timber_barricades(out) + entry
    entry = next_landing() + entry
    entry = forest_fleet(out) + entry
    entry = tuning_drill(out) + entry
    entry = forest_practice(out) + entry
    entry = game_wide(out) + entry
    entry = systems_pass(out) + entry
    entry = live_dials(out) + entry
    entry = cleanup_walkthroughs() + entry
    entry = next_expedition() + entry
    entry = meet_the_builder(out) + entry
    entry = open_space_yard(out) + entry
    entry = ship_size_comparison(out) + entry
    entry = showroom_orbits(out) + entry
    entry = world_cue_review() + entry
    entry = next_yard_pass() + entry
    entry = pax_order_desk(out) + entry
    entry = open_workshop(out) + entry
    entry = floating_yard(out) + entry
    entry = next_after_pax() + entry
    entry = field_comparison(out) + entry
    entry = next_after_harvest() + entry
    entry = crew_recall(out) + entry
    entry = next_after_recall() + entry
    entry = guard_comparison(out) + entry
    entry = standing_orders() + entry
    entry = orders_through_play() + entry
    entry = escort_trial(out) + entry
    entry = before_launch(out) + entry
    entry = dropship_name() + entry
    entry = fitting_cues() + entry
    entry = choice_feedback() + entry
    entry = kestrel_contract(out) + entry
    entry = thalsir_comparison(out) + entry
    entry = last_cut(out) + entry
    entry = mining_handoff() + entry
    doc = page.document("Aquila Unreal version", "<main>" + entry + "</main>", "aquila-unreal", folder=HERE)
    decide.require_ok(doc, root=out)
    decide.save_questions(doc, folder=HERE)
    questions = HERE / "questions.json"
    if sys.platform == "win32":
        questions.write_bytes(questions.read_bytes().replace(b"\r\n", b"\n"))
    (out / "index.html").write_text(doc, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
