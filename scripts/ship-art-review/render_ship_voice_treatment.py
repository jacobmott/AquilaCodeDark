"""Render the close ship voice, its quiet harmony and an optional volume-matched reference."""
import argparse
import json
import math
import subprocess
from pathlib import Path

import numpy as np


RATE = 44100
PRESETS = {
    "delta": dict(tempo=.966, core_pitch=.993, warmth_hz=215, harmony=2.0,
                  room_seconds=.78, predelay_ms=27, room_db=-19.5, harmony_db=-22.0, seed=3661),
    "glacier": dict(tempo=.971, core_pitch=.990, warmth_hz=155, harmony=.5,
                    room_seconds=.94, predelay_ms=34, room_db=-19.0, harmony_db=-22.5, seed=3662),
}
NATURAL_PRESETS = {
    "delta": dict(tempo=1., core_pitch=1., warmth_hz=215, warmth_db=.3, presence_db=-.4,
                  harmony=2., room_seconds=.58, predelay_ms=23, room_db=-23., harmony_db=-26., seed=3671),
    "glacier": dict(tempo=1., core_pitch=1., warmth_hz=155, warmth_db=0., presence_db=-.3,
                    harmony=1.5, room_seconds=.66, predelay_ms=26, room_db=-23., harmony_db=-27., seed=3672),
}
PROFILES = {"presence": PRESETS, "natural": NATURAL_PRESETS}


def run_audio(args, data=None):
    return subprocess.run(["ffmpeg", "-nostdin", "-v", "error", *args],
                          input=data, capture_output=True, check=True).stdout


def mono(source):
    samples = run_audio(["-i", str(source), "-map", "0:a:0", "-ac", "1", "-ar", str(RATE), "-f", "f32le", "-"])
    return np.frombuffer(samples, dtype="<f4")


def raw_input(channels):
    return ["-f", "f32le", "-ar", str(RATE), "-ac", str(channels), "-i", "-"]


def filter_mono(samples, filters):
    data = run_audio([*raw_input(1), "-af", filters, "-f", "f32le", "-"], samples.astype("<f4").tobytes())
    return np.frombuffer(data, dtype="<f4")


def diffuse_tail(samples, seconds, predelay_ms, seed):
    """Convolve with a dense, band-limited stereo room. The predelay keeps consonants in front."""
    length = max(1, round(RATE * seconds))
    rng = np.random.default_rng(seed)
    frequencies = np.fft.rfftfreq(length, 1 / RATE)
    band = (1 - np.exp(-(frequencies / 220)**2)) / (1 + (frequencies / 3250)**3)
    t = np.arange(length) / RATE
    envelope = (1 - np.exp(-t / .015)) * np.exp(-6.91 * t / seconds)
    delay = round(RATE * predelay_ms / 1000)
    size = len(samples) + length - 1
    fft_size = 1 << (size - 1).bit_length()
    signal = np.fft.rfft(samples, n=fft_size)
    channels = []
    for _ in range(2):
        noise = rng.standard_normal(length)
        room = np.fft.irfft(np.fft.rfft(noise) * band, n=length) * envelope
        room /= np.linalg.norm(room)
        tail = np.fft.irfft(signal * np.fft.rfft(room, n=fft_size), n=fft_size)[:size]
        channels.append(np.pad(tail, (delay, 0)))
    return np.column_stack(channels)


def rms(samples):
    return float(np.sqrt(np.mean(samples.astype(np.float64)**2)))


def mix_voice(source, ship, profile="presence"):
    config = PROFILES[profile][ship]
    voice = mono(source)
    if len(voice) == 0 or rms(voice) < .0001:
        raise ValueError(f"No usable speech in {source}")
    time_and_pitch = ""
    if (config["tempo"], config["core_pitch"]) != (1., 1.):
        time_and_pitch = f"rubberband=tempo={config['tempo']}:pitch={config['core_pitch']}:formant=preserved,"
    core = filter_mono(voice, (
        f"{time_and_pitch}highpass=f=55,equalizer=f={config['warmth_hz']}:t=o:w=1.2:g={config.get('warmth_db', 1.2)},"
        f"equalizer=f=3600:t=o:w=1.1:g={config.get('presence_db', -1.1)},"
        "acompressor=threshold=0.14:ratio=1.45:attack=22:release=145:knee=2:detection=rms"
    ))
    harmonic = filter_mono(core, (
        "highpass=f=130,lowpass=f=1700,"
        f"rubberband=pitch={config['harmony']}:formant=preserved:transients=smooth,"
        "highpass=f=105,lowpass=f=3200"
    ))
    room = diffuse_tail(core, config["room_seconds"], config["predelay_ms"], config["seed"])
    harmony = diffuse_tail(harmonic, config["room_seconds"] * 1.15, config["predelay_ms"] + 16, config["seed"] + 100)
    mixed = np.zeros((max(len(room), len(harmony), len(core)), 2))
    mixed[:len(core)] = core[:, None]
    core_level = rms(core)
    for layer, db in ((room, config["room_db"]), (harmony, config["harmony_db"])):
        scale = 10**(db / 20) * core_level / max(rms(layer[:len(core)]), 1e-8)
        mixed[:len(layer)] += scale * layer
    return mixed, np.column_stack((voice, voice))


def loudness(samples):
    process = subprocess.run(["ffmpeg", "-nostdin", "-hide_banner", "-nostats", *raw_input(2),
                              "-af", "loudnorm=I=-19:TP=-1.5:LRA=9:print_format=json", "-f", "null", "-"],
                             input=samples.astype("<f4").tobytes(), capture_output=True, check=True)
    log = process.stderr.decode("utf8", errors="replace")
    measured, _ = json.JSONDecoder().raw_decode(log[log.rindex("{"):])
    return float(measured["input_i"]), float(measured["input_tp"])


def save_audio(samples, path, measured_lufs, target):
    path.parent.mkdir(parents=True, exist_ok=True)
    formats = {".mp3": ["-c:a", "libmp3lame", "-b:a", "192k"], ".wav": ["-c:a", "pcm_s24le"]}
    gain = 10**((target - measured_lufs) / 20)
    run_audio([*raw_input(2), *formats[path.suffix.lower()], "-y", str(path)], (samples * gain).astype("<f4").tobytes())


def render(source, ship, output, reference=None, *, profile="presence"):
    if source.resolve() in {output.resolve(), reference.resolve() if reference else None}:
        raise ValueError("Use a separate output for the treated voice and its reference.")
    if reference and reference.resolve() == output.resolve():
        raise ValueError("The two renders need separate destinations.")
    mixed, original = mix_voice(source, ship, profile)
    wet_lufs, wet_peak = loudness(mixed)
    dry_lufs, dry_peak = loudness(original)
    # Use one linear gain per file, with headroom for peaks introduced by MP3 encoding.
    target = min(-19.0, wet_lufs - wet_peak - 2.3, dry_lufs - dry_peak - 2.3)
    if not math.isfinite(target):
        raise ValueError("Could not measure the voice level.")
    save_audio(mixed, output, wet_lufs, target)
    if reference:
        save_audio(original, reference, dry_lufs, target)
    return round(target, 2)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ship", choices=PRESETS)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--reference", type=Path)
    parser.add_argument("--profile", choices=PROFILES, default="presence")
    args = parser.parse_args()
    print(f"{render(args.source, args.ship, args.output, args.reference, profile=args.profile):.2f} LUFS")
