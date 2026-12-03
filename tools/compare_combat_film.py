"""Align two genuine Badge Lord encounters on the first visible linked kick."""
import argparse
import csv
from fractions import Fraction
import hashlib
import io
import json
from pathlib import Path
import subprocess
import tempfile


BASELINE = "12c94454fb2e9b383ce41b3f341bbb7e74260aad"
PUBLICATION = "2ccd0953f90b6bfba1c1d8d15698999d1aef9de3"
OLD_FILM = "e61b3a49e4b412ed7850b3723bb9d43969a2e234b39778ee68629694c689fc86"
RATE = Fraction(262144, 4389)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def badge(frames):
    encounter = next(e for e in frames["encounters"] if e["rival"] == "Badge Lord")
    event = next(h for h in encounter["contacts"] if h["attack"] == "linked kick")
    visible = encounter["stills"]["kick"]["film_frame"]
    first = encounter["first_film_frame"]
    last = first + encounter["native_frames"] - 1
    if not first <= event["film_frame"] <= visible <= last or visible - event["film_frame"] > 6:
        raise ValueError("linked kick and its visible rival-health change must be in the same bout")
    return first, visible, last


def badge_inputs(data, manifest):
    if hashlib.sha256(data).hexdigest() != manifest["frame_observations_sha256"]:
        raise ValueError("input observations must belong to the verified film")
    rows = csv.DictReader(io.StringIO(data.decode("utf-8")))
    return [int(row["keys"]) for row in rows if row["rival"] == "1"]


def compose(old_path, new_path, marks, output):
    lead = min(visible - first for first, visible, last in marks)
    tail = min(last - visible for first, visible, last in marks)
    count = lead + 1 + tail
    # Replay the wind-up through recovery, bounded inside this actual encounter.
    replay_first = max(0, lead - 32)
    replay_end = min(count, lead + 28)
    replay_frames = 4 * (replay_end - replay_first)
    layers = []
    for i, (_, visible, _) in enumerate(marks):
        start = visible - lead
        layers.append(f"[{i}:v]trim=start_frame={start}:end_frame={start+count},"
                      f"settb=1/262144,setpts=N*4389[v{i}]")
    font = "fontfile=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    labels = (f"pad=1440:540:0:60:color=0x15212c,"
              f"drawtext={font}:text='BEFORE':fontsize=26:fontcolor=white:x=24:y=13,"
              f"drawtext={font}:text='AFTER':fontsize=26:fontcolor=white:x=744:y=13")
    layers.append(f"[v0][v1]hstack=inputs=2,{labels},split[real][excerpt]")
    layers.append(f"[real]drawtext={font}:text='Real time':fontsize=20:fontcolor=0xd2dae0:"
                  "x=w-tw-24:y=17[normal]")
    layers.append(f"[excerpt]trim=start_frame={replay_first}:end_frame={replay_end},"
                  f"setpts=4*(PTS-STARTPTS),fps={RATE},tpad=stop_mode=clone:stop=4,"
                  f"trim=end_frame={replay_frames},drawtext={font}:text='Quarter-speed replay':"
                  "fontsize=20:fontcolor=0xd2dae0:x=w-tw-24:y=17[replay]")
    layers.append("[normal][replay]concat=n=2:v=1:a=0,settb=1/262144,setpts=N*4389[video]")
    subprocess.run(["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", str(old_path),
                    "-i", str(new_path), "-filter_complex_threads", "2", "-filter_complex",
                    ";".join(layers), "-map", "[video]", "-r", str(RATE), "-video_track_timescale",
                    "262144", "-c:v", "libx264", "-preset", "fast", "-crf", "17", "-pix_fmt", "yuv420p",
                    "-movflags", "+faststart", str(output)], check=True)
    return lead, count, replay_first, replay_end, replay_frames


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="directory containing the current combat-bouts film and manifest")
    parser.add_argument("--observations", type=Path, help="current three-bout cartridge observations CSV")
    args = parser.parse_args()
    new_path = args.output / "combat-bouts.mp4"
    new = json.loads((args.output / "combat-bouts.json").read_text())
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    if new["film_sha256"] != sha256(new_path) or new["source_commit"] != head or head == BASELINE:
        raise ValueError("current film must match the new source capture manifest")
    with tempfile.TemporaryDirectory() as tmp:
        old_path = Path(tmp) / "before.mp4"
        old_path.write_bytes(subprocess.check_output(["git", "show", f"{PUBLICATION}:docs/screenshots/combat-bouts.mp4"]))
        old = json.loads(subprocess.check_output(["git", "show", f"{PUBLICATION}:docs/screenshots/combat-bouts.json"]))
        if old["source_commit"] != BASELINE or old["film_sha256"] != OLD_FILM or sha256(old_path) != OLD_FILM:
            raise ValueError("historical film failed the verified release fingerprints")
        if any(Fraction(s["video_hz"]) != RATE or s["native_size"] != [240, 160] for s in (old, new)):
            raise ValueError("Badge Lord captures must use the same native frame clock and size")
        before_csv = subprocess.check_output(["git", "show", f"{PUBLICATION}:docs/screenshots/combat/bouts.csv"])
        after_csv = (args.observations or (args.output / "combat" / "bouts.csv")).read_bytes()
        inputs = badge_inputs(before_csv, old)
        if len(inputs) != 180 or inputs != badge_inputs(after_csv, new):
            raise ValueError("the old and new Badge Lord bouts must have the same 180 controller samples")
        district = next(e for e in new["encounters"] if e["rival"] == "Badge Lord")
        # These facts are recorded in the immutable published combat_cadence.txt.
        if (district["world_seed"], district["tile"], district["facing"]) != (152, [17, 8], 3):
            raise ValueError("comparison requires world 152, tile 17,8, facing north")
        marks = [badge(old), badge(new)]
        output = args.output / "badge-before-after.mp4"
        lead, count, replay_first, replay_end, replay_frames = compose(old_path, new_path, marks, output)
    video = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0",
                       "-show_streams", "-of", "json", str(output)]))["streams"][0]
    if int(video["nb_frames"]) != count + replay_frames or Fraction(video["avg_frame_rate"]) != RATE:
        raise ValueError("comparison edit changed the requested number or timing of frames")
    sides = []
    for release, (_, visible, _) in zip((old, new), marks):
        sides.append({"source_commit": release["source_commit"], "rom_sha256": release["rom_sha256"],
                      "film_sha256": release["film_sha256"], "emulator": release["emulator"],
                      "first_source_frame": visible - lead, "visible_linked_kick": visible})
    report = {"before": sides[0], "after": sides[1], "comparison_film": output.name,
              "sha256": sha256(output), "video_hz": str(RATE), "audio": False,
              "real_time_frames": count, "real_time_contact_frame": lead,
              "replay_speed": "1/4", "replay_source_frames": [replay_first, replay_end - 1],
              "total_frames": count + replay_frames, "identical_controller_samples": len(inputs),
              "world_seed": 152, "tile": [17, 8], "facing": 3,
              "alignment": "First visible rival health-bar change from Badge Lord's linked kick."}
    (args.output / "badge-before-after.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
