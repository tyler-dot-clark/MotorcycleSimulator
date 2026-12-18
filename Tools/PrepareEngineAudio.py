"""Prepare the four local voice regions from the rider's December startup WAV.

Input is the original 48 kHz PCM16 soundtrack, decoded with the audio timeline
starting at zero. Timings are specific to this take. No source media is tracked.
"""
import argparse
from array import array
from math import cos, pi, sqrt
from pathlib import Path
import sys
import wave

RATE = 48000


def extract(samples, seconds, duration):
    start = round(seconds * RATE)
    return samples[start:start + round(duration * RATE)]


def fade(x):
    return .5 - .5 * cos(pi * max(0., min(1., x)))


def join(a, b, overlap):
    middle = []
    for i in range(overlap):
        mix = fade(i / overlap)
        middle.append(a[i - overlap] * (1. - mix) + b[i] * mix)
    return a[:-overlap] + middle + b[overlap:]


def idle_loop(samples):
    # Align the two ends to similar pressure cycles in the close exhaust pass.
    # Fit 36 two-revolution periods in 2.5 s (nominal playback at 1728 RPM).
    start = round(10.45 * RATE)
    blend = round(.14 * RATE)
    def error(period):
        return sum((samples[i] - samples[i + period])**2
                   for i in range(start, start + blend, 24))
    length = min(range(117000, 121000, 2), key=error)
    section = samples[start:start + length + blend]
    loop = join(section[blend:], section[:blend], blend)
    assert len(loop) == length
    print(f"Idle period {length} samples before resampling")
    result = []
    for i in range(120000):
        time = i * length / 120000.
        j = int(time)
        result.append(loop[j] + (time - j) * (loop[(j + 1) % length] - loop[j]))
    return result


def prepare(path):
    with wave.open(str(path), "rb") as src:
        if src.getsampwidth() != 2 or src.getframerate() != RATE or src.getnframes() < 29 * RATE:
            raise ValueError("Expected the complete 48 kHz 16-bit startup recording")
        pcm = array("h", src.readframes(29 * RATE))
        if sys.byteorder == "big":
            pcm.byteswap()
        # Use one mic to avoid low-frequency cancellation between phone channels.
        samples = [x / 32768. for x in pcm[::src.getnchannels()]]
    # Retain the relay and two parts of the motor whine at their original pitch.
    crank = join(extract(samples, 5.94, .105), extract(samples, 6.32, .21), 720)
    regions = [(crank, .113), (extract(samples, 6.55, .70), .205),
               (idle_loop(samples), .119), (extract(samples, 27.635, .50), .085)]
    output = array("h")
    for index, (data, target) in enumerate(regions):
        rms = sqrt(sum(v * v for v in data) / len(data))
        if rms < .001:
            raise ValueError(f"Silent region {index}")
        gain = min(.79 / max(map(abs, data)), target / rms)
        for i, value in enumerate(data):
            if index != 2:
                value *= fade(i / 180) * fade((len(data) - i - 1) / 640)
            output.append(round(value * gain * 32767))
    if len(output) != RATE * 4:
        raise ValueError("Unexpected region length")
    if abs(output[167999] - output[48000]) > .03 * 32768:
        raise ValueError("Check idle loop discontinuity")
    if sys.byteorder == "big":
        output.byteswap()
    return output


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    target = Path(__file__).resolve().parents[1] / "Saved/EngineAudio/MT07-v1.wav"
    bank = prepare(args.source)
    target.parent.mkdir(parents=True, exist_ok=True)
    # Keep an existing local recording intact on a second invocation.
    with target.open("xb") as file, wave.open(file, "wb") as out:
        out.setparams((1, 2, RATE, 0, "NONE", ""))
        out.writeframes(bank.tobytes())
    print(target)
