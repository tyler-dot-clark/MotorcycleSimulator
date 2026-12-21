"""Private, unnormalized stereo listening copies from a completed Night pass."""

from array import array
import math
from pathlib import Path
import sys

from ExportRiderSound import excerpt, reel, write


def export(root):
    raw = root / "Saved" / "AudioReview"
    rate, *rows = (raw / "Marks.txt").read_text(encoding="utf-8").splitlines()
    hz = int(rate)
    marks = {label: int(frame) for frame, label in (r.split("\t") for r in rows)}
    start = marks["Canoe Landing - engine off"] + hz
    end = start + 90 * hz
    if end > marks["Pause"]:
        raise ValueError("Night capture lacks 90 uninterrupted seconds at the landing")
    out = root / "Listening"
    out.mkdir()

    # The review harness writes two isolated 12 s reads, each starting at
    # the same fractional sample. The first uses the previous looping reader.
    clips = []
    with (raw / "Crickets.f32").open("rb") as pair:
        for label in ("Before", "After"):
            source = array("f")
            source.fromfile(pair, 12 * 48000 * 2)
            pcm, _ = excerpt(label, source, 48000)
            clips.append(out / (label + ".wav"))
            write(clips[-1], 48000, pcm)
    reel(out / "Crickets-AB.wav", clips)

    # Sample both channels of the actual mix at the original loop period.
    # The isolated test additionally measures every sample in the mixer.
    with (raw / "Main.f32").open("rb") as master:
        master.seek(start * 8)
        parked = array("f")
        parked.fromfile(master, (end-start) * 2)
    lag = 2 * round(22.5 * hz)
    for channel in range(2):
        left = parked[channel:-lag:74]
        right = parked[channel+lag::74]
        rho = math.sumprod(left, right) / math.sqrt(math.sumprod(left, left) * math.sumprod(right, right))
        print(f"Landing 90 s, channel {channel+1}, 22.5 s correlation {rho:.6f}")
        if not abs(rho) < .50:
            raise ValueError("Strong recurrence in the parked mix")
    pcm = array("h", (round(v * 32767) for v in parked))
    write(out / "Canoe-Landing.wav", hz, pcm.tobytes())
    print("Private night review", out)


if __name__ == "__main__":
    if sys.byteorder != "little":
        raise RuntimeError("Night export requires a little-endian host")
    export(Path(sys.argv[1]))
