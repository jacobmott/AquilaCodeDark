"""Verify and encode the isolated orbital exchanges and their outcomes."""
import argparse
from datetime import datetime, timezone
import json
import re
import wave

from aquila_engine import ROOT, validate_result
from extraction_film import render
from next_duel import require
from recordings import local

CHAPTERS = (
    ("yard", "Fitting deck"), ("bridge", "Contact dish"), ("contact", "First contact"),
    ("terms", "Aquila asks"), ("reply", "The offer"), ("signed", "Shipment received"),
    ("receipt", "Return to orbit"), ("jump", "Extract"), ("home", "Home port"),
)


RESCUE_CHAPTERS = (
    ("contact", "Mayday"), ("terms", "How much time?"), ("reply", "Eighteen seconds"),
    ("accepted", "Answer the call"), ("bridge", "Find the gold ring"), ("course", "Approach"),
    ("tether", "Hold position"), ("aboard", "Two aboard"), ("thanks", "Call back"),
    ("jump", "Jump home"), ("home", "Home port"), ("receipt", "Four supplies"),
)


WARNING_CHAPTERS = (
    ("contact", "A familiar voice"), ("reply", "Aquila answers"), ("mines", "Eight seconds"),
    ("course", "Blue lights"), ("clear", "Outside the ring"), ("blast", "Detonation"),
    ("hail", "Call back"), ("jump", "Jump home"), ("home", "Home port"), ("receipt", "Ship safe"),
)


DEPOT_CHAPTERS = (
    ("contact", "After the ambush"), ("terms", "Where did they go?"), ("reply", "Two signals"),
    ("signed", "Take the job"), ("trail", "Violet lights"), ("course", "Follow the trail"),
    ("signal", "Second signal"), ("depot", "Hidden depot"), ("aboard", "Cache aboard"),
    ("home", "Home port"), ("receipt", "Five supplies"),
)


REBUILD_CHAPTERS = (
    ("contact", "Call Salt Reach"), ("terms", "How can we help?"), ("reply", "What they need"),
    ("pledge", "Return five supplies"), ("rising", "Repairs begin"), ("restored", "Salt Reach restored"),
    ("jump", "Jump home"), ("home", "Home port"), ("receipt", "Check supplies"),
    ("return", "Revisit Salt Reach"), ("thanks", "A word of thanks"),
)


WATERFRONT_CHAPTERS = (
    ("contact", "Call Salt Reach"), ("terms", "Ask to land"), ("reply", "Permission granted"),
    ("descent", "Shuttle descent"), ("pier", "Approach the pier"), ("landing", "Touchdown"),
    ("waterfront", "Restored waterfront"), ("steps", "On the steps"), ("harbour", "Harbour view"),
    ("ascent", "Lift off"), ("orbit", "Back in orbit"), ("jump", "Jump home"), ("home", "Home port"),
)


FERRY_CHAPTERS = WATERFRONT_CHAPTERS[:9] + (
    ("beacon", "Light the beacon"), ("crossing", "The first crossing"), ("berth", "At the pier"),
    ("ramp", "Ramp down"), ("families", "Families ashore"), ("reunion", "Together again"),
    ("sailing", "Ferry departs"),
) + WATERFRONT_CHAPTERS[9:]


ISLANDS_CHAPTERS = (
    ("contact", "Call Salt Reach"), ("terms", "Ask to land"), ("reply", "Permission granted"),
    ("descent", "Shuttle descent"), ("landing", "Touchdown"), ("ticket", "Passage to the islands"),
    ("board", "Board the ferry"), ("channel", "Through the channel"), ("islands", "The outer islands"),
    ("berth", "Island berth"), ("jetty", "Step ashore"), ("lighthouse", "Lighthouse"),
    ("bridge", "Across the bridge"), ("bells", "Island bells"), ("harmony", "Bells in harmony"),
    ("overlook", "Island overlook"), ("return", "Board for home"), ("crossing", "Return crossing"),
    ("pier", "Salt Reach pier"), ("ascent", "Lift off"), ("orbit", "Back in orbit"),
    ("jump", "Jump home"), ("home", "Home port"),
)


OBSERVATORY_CHAPTERS = ISLANDS_CHAPTERS[:16] + (
    ("hatch", "Observatory hatch"), ("dive", "Below the waves"), ("reef", "The reef"),
    ("lens", "The lens"), ("stars", "Stars beneath the sea"), ("shoal", "The shoal"),
    ("surface", "Back to the surface"),
) + ISLANDS_CHAPTERS[16:]


def record_mix(folder):
    """The audio-only importer accepts two remote providers. Use the generic record for local speech."""
    path = folder / "Channel.wav"
    log = (folder / "game.log").read_text("utf8", errors="replace")
    lines = re.findall(r"LogTemp: Display: Hail lines \| (\w+) \| (\d+) \| (.*?) \| ([^\r\n]+)", log)
    rescue = "-AquilaRescueReview" in log
    warning = "-AquilaWarningReview" in log
    depot = "-AquilaDepotReview" in log
    rebuild = "-AquilaRebuildReview" in log
    waterfront = "-AquilaWaterfrontReview" in log
    ferry = "-AquilaFerryReview" in log
    islands = "-AquilaIslandsReview" in log
    observatory = "-AquilaObservatoryReview" in log
    with wave.open(str(path), "rb") as take:
        channels, rate, frames = take.getnchannels(), take.getframerate(), take.getnframes()
    now = datetime.now(timezone.utc).isoformat()
    settings = dict(mixer="Unreal 5.9 deterministic", rate=rate, channels=channels, frames=frames,
                    core="English male +1", choir="English female -1", mera="English female 0",
                    performance="AquilaExchange.cpp", lines=lines)
    if observatory or islands:
        turns = lines[-2:]
        success = "Observatory verified |" if observatory else "Islands verified |"
        settings.update(first_speaker="core", second_speaker="Kes" if "-AquilaReducedMotion" in log else "Neri",
                        ambience="Procedural surf, engine, ferry horn and island bells synthesized in game")
        if observatory:
            settings.update(observatory="Procedural descent and underwater tones synthesized in game")
    elif ferry or waterfront:
        turns = lines[-2:]
        success = "Ferry verified |" if ferry else "Waterfront verified |"
        settings.update(first_speaker="core", second_speaker="Kes" if "-AquilaReducedMotion" in log else "Neri",
                        ambience="Procedural surf, shuttle engine and chimes synthesized in game")
        if ferry:
            settings.update(ferry="Procedural ferry horn and docking sounds synthesized in game")
    elif rebuild:
        turns = lines[-4:]
        success = "Rebuild verified |"
        settings.update(first_speaker="core", second_speaker="Kes" if "-AquilaReducedMotion" in log else "Neri")
    elif depot:
        turns = lines[-3:]
        success = "Depot verified |"
        settings.update(first_speaker="core", second_speaker="Kes" if "-AquilaReducedMotion" in log else "Neri",
                        signals="Two rising signal notes and a three-note recovery chime in AquilaAtlasContact.cpp")
    elif warning:
        turns = lines[-2:]
        success = "Warning verified |"
        settings.update(first_speaker="Kes" if "-AquilaReducedMotion" in log else "Neri",
                        mine_alarm_and_blast="local synthesis in AquilaAtlasContact.cpp")
    elif rescue:
        turns = lines[-4:]
        success = "Rescue verified |"
        settings.update(first_speaker="delegate", rescue_beacon="local synthesis in AquilaAtlasContact.cpp")
    else:
        turns = lines[-4:-1] if len(lines) >= 6 else lines[-3:]
        success = "Contact verified |"
    job = dict(id="aquila-channel-" + folder.name, provider="windows-sapi", model="Installed English desktop speech",
               prompt="\n".join(t for turn in turns for t in turn[2:]), settings=settings, inputs=[],
               outputs=["../../" + path.relative_to(ROOT).as_posix()], audio_kind="speech",
               created_at=datetime.fromtimestamp(path.stat().st_mtime, timezone.utc).isoformat(),
               status="succeeded" if success in log else "unknown", recorded_at=now)
    name = ROOT / "Docs/Testing" / ("channel-" + folder.name + ".ledger-record.json")
    with name.open("x", encoding="utf8") as fp:
        json.dump(dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]), fp, indent=2)


def verify_observatory(images, log, film):
    speaker = "Kes" if "-AquilaReducedMotion" in log else "Neri"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Observatory verified | {len(images)} frames | {speaker} | both bells, observatory, "
            "2 crates, 22 supplies" in log, "Missing observatory receipt")
    speech = log.partition("Observatory mark | contact | 0")[2]
    return verify_sequence(images, log, film, "Observatory", OBSERVATORY_CHAPTERS, 2, 1200, speech=speech)


def verify_islands(images, log, film):
    speaker = "Kes" if "-AquilaReducedMotion" in log else "Neri"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Islands verified | {len(images)} frames | {speaker} | two islands, round trip, "
            "2 crates, 22 supplies" in log, "Missing island receipt")
    speech = log.partition("Islands mark | contact | 0")[2]
    return verify_sequence(images, log, film, "Islands", ISLANDS_CHAPTERS, 2, 1200, speech=speech)


def verify_ferry(images, log, film):
    speaker = "Kes" if "-AquilaReducedMotion" in log else "Neri"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Ferry verified | {len(images)} frames | {speaker} | route reopened, families home, "
            "2 crates, 22 supplies" in log, "Missing ferry receipt")
    speech = log.partition("Ferry mark | contact | 0")[2]
    return verify_sequence(images, log, film, "Ferry", FERRY_CHAPTERS, 2, 1200, speech=speech)


def verify_waterfront(images, log, film):
    speaker = "Kes" if "-AquilaReducedMotion" in log else "Neri"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Waterfront verified | {len(images)} frames | {speaker} | peaceful visit, orbit resumed, "
            "2 crates, 22 supplies" in log, "Missing waterfront receipt")
    speech = log.partition("Waterfront mark | contact | 0")[2]
    return verify_sequence(images, log, film, "Waterfront", WATERFRONT_CHAPTERS, 2, 600, speech=speech)


def verify_rebuild(images, log, film):
    speaker = "Kes" if "-AquilaReducedMotion" in log else "Neri"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Rebuild verified | {len(images)} frames | {speaker} | supplies returned, restored, revisit, "
            "2 crates, 22 supplies" in log, "Missing rebuild receipt")
    speech = log.partition("Rebuild mark | contact | 0")[2]
    revisit = speech.partition("Rebuild mark | return | ")[2]
    require(len(re.findall(r"Hail voice \| .*? \| playing 1", revisit)) == 1, "Missing exchange on return")
    return verify_sequence(images, log, film, "Rebuild", REBUILD_CHAPTERS, 4, 600, speech=speech)


def verify_depot(images, log, film):
    speaker = "Kes" if "-AquilaReducedMotion" in log else "Neri"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Depot verified | {len(images)} frames | {speaker} | two signals, reload, cache, "
            "2 crates, 27 supplies" in log, "Missing depot receipt")
    # The earlier mine warning is outside this recording.
    speech = log.partition("Depot mark | contact | 0")[2]
    return verify_sequence(images, log, film, "Depot", DEPOT_CHAPTERS, 3, 600, speech=speech)


def verify_warning(images, log, film):
    speaker = "Kes" if "-AquilaReducedMotion" in log else "Neri"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Warning verified | {len(images)} frames | {speaker} | pause, route, fuse reload, evasion, "
            "2 crates, 22 supplies" in log, "Missing ambush receipt")
    stops = verify_sequence(images, log, film, "Warning", WARNING_CHAPTERS, 2, 750)
    if film:
        require(abs(stops["blast"]-stops["mines"]-246) <= 2 and
                stops["clear"] < stops["blast"]-6, "Check fuse and escape timing")
    return stops


def verify_rescue(images, log, film):
    speaker = "Mera" if "-AquilaReducedMotion" in log else "Choir"
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log and
            f"Rescue verified | {len(images)} frames | {speaker} | pause, decline, transfer reload, "
            "2 survivors, 2 crates, 22 supplies" in log, "Missing rescue receipt")
    return verify_sequence(images, log, film, "Rescue", RESCUE_CHAPTERS, 4, 900)


def verify_sequence(images, log, film, sequence, chapters, voices, minimum, *, speech=None):
    marks = [(k, int(i)) for k, i in re.findall(rf"{sequence} mark \| (\w+) \| (\d+)", log)]
    require([k for k, _ in marks] == [k for k, _ in chapters] and marks[0][1] == 0 and
            all(a[1] < b[1] for a, b in zip(marks, marks[1:])) and marks[-1][1] < len(images) and
            (len(images) > minimum if film else len(images) == len(chapters)) and
            all(p.name == f"Call{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            f"Incomplete {sequence} recording")
    playback = log if speech is None else speech
    require(len(re.findall(r"Hail voice \| .*? \| playing 1", playback)) == voices and "-DeterministicAudio" in log,
            f"Missing {sequence} speech")
    start, size, rate, peak = map(int, re.search(
        r"Hail mix \| frame (\d+) \| (\d+) samples \| (\d+) Hz \| peak (\d+)", log).groups())
    with wave.open(str(images[0].parents[1] / "Channel.wav"), "rb") as take:
        require(start == 0 and peak > 1000 and (take.getnchannels(), take.getnframes(), take.getframerate(),
                take.getsampwidth()) == (2, size, rate, 2), f"Incorrect {sequence} stereo capture")
    if film:
        require(abs(size/rate - len(images)/30) < .12, f"{sequence} audio drift")
    return dict(marks)


def verify_contact(images, log, film):
    require("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}" in log,
            "Expected a passed extraction run")
    result = re.findall(r"Contact verified \| (\d+) frames \| (\d+) crates \| (\d+) supplies\b", log)
    require(len(result) == 1, "Expected one delivery")
    frames, cargo, stock = map(int, result[0])
    speaker = "cybernetic" if "-AquilaReducedMotion" in log else "biological"
    trade = "-AquilaDesignReview" in log
    if trade:
        kit = 1 if speaker == "cybernetic" else 2
        require(f"Design flown | kit {kit} | cutter 1 | 15 to 17 to 18 to 14" in log and
                cargo == 2 and stock == 18, "Missing imported kit or wrong price")
    require(f"Contact signed | {speaker} |" in log and
            f"| 1 crate {0 if trade else 1} ore 1 pack | pause, decline and reload verified" in log and
            cargo >= 1 and stock == 16 + cargo, "Incorrect settlement")
    require(frames == len(images) and (frames > 650 if film else frames == len(CHAPTERS) + (3 if trade else 0)) and
            all(p.name == f"Call{i:04d}.png" and not p.is_symlink() for i, p in enumerate(images)),
            "Incomplete contact recording")
    marks = [(k, int(i)) for k, i in re.findall(r"Contact mark \| (\w+) \| (\d+)", log)]
    voiced = "-DeterministicAudio" in log
    keys = [k if voiced or k != "reply" else "inspect" for k, _ in CHAPTERS]
    if trade:
        keys.extend(("quote", "installed", "flight"))
    require([k for k, _ in marks] == keys and marks[0][1] == 0 and
            marks[-1][1] < frames and all(a[1] < b[1] for a, b in zip(marks, marks[1:])),
            "Check contact chapters")
    if voiced:
        require(len(re.findall(r"Hail voice \| .*? \| playing 1", log)) == 3, "Missing voice playback")
        start, size, rate, peak = map(int, re.search(
            r"Hail mix \| frame (\d+) \| (\d+) samples \| (\d+) Hz \| peak (\d+)", log).groups())
        require(start == dict(marks)["contact"] and peak > 1000, "Missing speech")
        with wave.open(str(images[0].parents[1] / "Channel.wav"), "rb") as take:
            require((take.getnchannels(), take.getnframes(), take.getframerate(), take.getsampwidth()) ==
                    (2, size, rate, 2), "Incorrect stereo capture")
        if film:
            require(abs(size/rate - (dict(marks)["receipt"]-start)/30) < .12, "Dialogue drift")
    return dict(marks)


def encode(stamp):
    require(re.fullmatch(r"\d{8}T\d{6}\.\d{6}Z", stamp), "Invalid capture timestamp")
    folder = local(ROOT, ROOT / ".runtime/fighter-arena" / stamp)
    validate_result(folder / "result.json", 0)
    log = (folder / "game.log").read_text("utf8", errors="replace")
    images = sorted(local(ROOT, folder / "frames").glob("*.png"))
    if "-AquilaObservatoryReview" in log:
        render(folder, "Call", len(images), verify_observatory(images, log, True), OBSERVATORY_CHAPTERS)
        return
    if "-AquilaIslandsReview" in log:
        render(folder, "Call", len(images), verify_islands(images, log, True), ISLANDS_CHAPTERS)
        return
    if "-AquilaFerryReview" in log:
        render(folder, "Call", len(images), verify_ferry(images, log, True), FERRY_CHAPTERS)
        return
    if "-AquilaWaterfrontReview" in log:
        render(folder, "Call", len(images), verify_waterfront(images, log, True), WATERFRONT_CHAPTERS)
        return
    if "-AquilaRebuildReview" in log:
        render(folder, "Call", len(images), verify_rebuild(images, log, True), REBUILD_CHAPTERS)
        return
    if "-AquilaDepotReview" in log:
        render(folder, "Call", len(images), verify_depot(images, log, True), DEPOT_CHAPTERS)
        return
    if "-AquilaWarningReview" in log:
        render(folder, "Call", len(images), verify_warning(images, log, True), WARNING_CHAPTERS)
        return
    if "-AquilaRescueReview" in log:
        render(folder, "Call", len(images), verify_rescue(images, log, True), RESCUE_CHAPTERS)
        return
    stops = verify_contact(images, log, True)
    if "reply" in stops:
        # Only the continuous conversation, from the first projection to the last.
        # The source keeps the bridge, withdrawal check, return and delivery frames.
        first, end = stops["contact"], stops["receipt"]
        chapters = CHAPTERS[2:6]
        if "-AquilaDesignReview" in log:
            chapters = (("contact", "The return"), ("terms", "Aquila asks"), ("reply", "The price"), ("signed", "Plans aboard"))
        render(folder, "Call", end-first, {k: stops[k]-first for k, _ in chapters}, chapters, first=first)
    else:
        chapters = tuple(("inspect", "Read the agreement") if k == "reply" else (k, title)
                         for k, title in CHAPTERS)
        render(folder, "Call", len(images), stops, chapters)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stamp")
    encode(parser.parse_args().stamp)
