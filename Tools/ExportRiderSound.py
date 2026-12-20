"""Export private 2-channel Unreal submix excerpts. No gain changes or pitch correction."""

from array import array
from pathlib import Path
import math
import sys
import wave


SPEEDS = (30, 60, 80, 100)
SOLOS = [f"Wind-{mph:03}" for mph in SPEEDS]
MIXES = [f"Full-{mph:03}" for mph in SPEEDS]
POSES = ["Upright-100", "Tucked-100"]
FILM = {"Pull": 8, "Cruise100": 5, "Gentle": 3, "Lift": 3, "Overrun": 6}


def write(path, hz, pcm):
    with path.open("xb") as file, wave.open(file, "wb") as out:
        out.setparams((2, 2, hz, 0, "NONE", "not compressed"))
        out.writeframes(pcm)


def excerpt(label, source, hz):
    peak = max(map(abs, source))
    rms = math.sqrt(sum(x*x for x in source) / len(source))
    if not (0.00001 < peak < 1 and math.isfinite(rms)):
        raise ValueError(f"{label} has a silent, invalid or clipped signal")
    # One-pole 1.6 kHz high-pass residual and side energy, before export fades.
    smooth = [0., 0.]
    decay = math.exp(-2 * math.pi * 1600 / hz)
    highs = side = 0.
    pcm = array("h")
    frames = len(source)//2
    fade = round(hz*.020)
    for i in range(frames):
        side += (.5*(source[2*i]-source[2*i+1]))**2
        gain = min(1., i/fade, (frames-1-i)/fade)
        for channel in range(2):
            sample = source[2*i+channel]
            smooth[channel] += (1-decay)*(sample-smooth[channel])
            highs += (sample-smooth[channel])**2
            pcm.append(round(32767 * gain * sample))
    def db(level):
        return 20 * math.log10(max(1e-9, level))
    return pcm.tobytes(), (frames/hz, db(peak), db(rms), db(math.sqrt(highs/len(source))), db(math.sqrt(side/frames)))


def reel(path, clips):
    pieces = []
    duration = 0.
    index = []
    for clip in clips:
        with wave.open(str(clip), "rb") as src:
            if not pieces:
                hz = src.getframerate()
            if src.getparams()[:3] != (2, 2, hz):
                raise ValueError(f"Mismatched audio {clip.name}")
            index.append(f"{duration:.3f}\t{clip.parent.parent.name}\t{clip.stem}")
            pieces.append(src.readframes(src.getnframes()))
            duration += (src.getnframes()+round(.27*hz))/hz
    write(path, hz, bytes(4*round(.27*hz)).join(pieces))
    with path.with_suffix(".txt").open("x") as file:
        file.write("\n".join(index)+"\n")


def export(root):
    raw = root/"Saved"/"AudioReview"
    rate, *rows = (raw/"Marks.txt").read_text().splitlines()
    hz = int(rate)
    marks = {}
    for row in rows:
        frame, label = row.split("\t")
        marks[label] = int(frame)
    out = root/"Listening"
    out.mkdir()
    report = ["Clip\tSeconds\tPeak_dBFS\tRMS_dBFS\tHighResidual_dBFS\tSide_dBFS"]
    # Use complete, unretimed scenes for the film. Keep two video frames
    # for command propagation through the audio buffers. Each scene has a
    # 200 ms tail. This offset is approximate, not sample-accurate sync.
    film = "End" in marks
    if film:
        if set(marks) != set(FILM) | {"End"}:
            raise ValueError(f"Unexpected film scenes {list(marks)}")
        intervals = {}
        for label in marks:
            if label == "End":
                continue
            start = marks[label]+round(2*hz/30)
            intervals[label] = (start, start+FILM[label]*hz)
    else:
        # Skip 1.6 s of each live cruise to let airflow, posture and motor
        # gain settle. Keep a continuous waveform across throttle release.
        labels = SOLOS + MIXES + ["Acceleration"] + POSES
        intervals = {}
        for label, following in zip(labels, labels[1:]+["Muted-100"]):
            trim = 1.6 if label in SOLOS + MIXES else .45
            intervals[label] = (marks[label]+round(trim*hz), marks[following]-round(.06*hz))
    with (raw/"Main.f32").open("rb") as file:
        for label, (start, end) in intervals.items():
            if end-start < 2*hz or (label == "Acceleration" and not start < marks["Release"] < end):
                raise ValueError(f"Incomplete interval for {label}")
            if film and end > min(n for n in marks.values() if n > marks[label]):
                raise ValueError(f"Overlapping scenes after {label}")
            file.seek(start*8)
            samples = array("f")
            samples.fromfile(file, 2*(end-start))
            data, metrics = excerpt(label, samples, hz)
            write(out/(label+".wav"), hz, data)
            report.append(label+"\t"+"\t".join(f"{n:.3f}" for n in metrics))
    (out/"Levels.tsv").write_text("\n".join(report)+"\n")
    print("\n".join(report))
    if not film:
        reel(out/"Posture.wav", [out/(s+".wav") for s in POSES])
    print("Listening folder", out)


def compare(previous, revised):
    out = revised/"Listening"
    for title, labels in (("Airflow-AB", SOLOS), ("Full-AB", MIXES), ("Acceleration-AB", ["Acceleration"])):
        reel(out/(title+".wav"), [root/"Listening"/(s+".wav") for s in labels for root in (previous, revised)])


if __name__ == "__main__":
    if sys.byteorder != "little":
        raise RuntimeError("This export requires a little-endian host")
    if len(sys.argv) == 2:
        export(Path(sys.argv[1]))
    elif len(sys.argv) == 4 and sys.argv[1] == "--pair":
        compare(Path(sys.argv[2]), Path(sys.argv[3]))
    else:
        sys.exit("ExportRiderSound.py <capture> OR --pair <WindPrevious capture> <Wind capture>")
