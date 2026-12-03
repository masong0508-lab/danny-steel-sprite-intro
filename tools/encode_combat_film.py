"""Encode consecutive mGBA scanouts and their original stereo game audio."""
import argparse
import array
import csv
from fractions import Fraction
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import zlib


VIDEO_HZ = Fraction(16777216, 280896)
AUDIO_HZ = 48000
RIVALS = ("Ratio Rat", "Badge Lord", "Lore Warden")


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def street_capture(args, log):
    with (args.capture / "bouts.csv").open(newline="") as stream:
        rows = [{k: int(v) for k, v in row.items()} for row in csv.DictReader(stream)]
    if [r["film_frame"] for r in rows] != list(range(len(rows))) or not rows:
        raise ValueError("missing film frames")
    moving = re.search(r"^Active 3D combat .*: (\d+) video frames, (\d+) displayed pages, "
                       r"[\d.]+ page changes/s, longest complete gap (\d+),", log, re.MULTILINE)
    if not moving or int(moving[1]) != 600:
        raise ValueError("missing 600-frame movement benchmark")
    # Both windows have even length, start in settled combat, and include
    # the page-bit transition from their preceding sample on frame one.
    # At one publication per two VBlanks there is no boundary rounding.
    if args.enforce_cadence and (int(moving[2]) < 300 or int(moving[3]) > 2):
        raise ValueError(f"retreat cadence: {moving[2]}/600 flips, longest complete gap {moving[3]}; "
                         "need at least 300 and maximum gap 2")
    segments = []
    for rival, name in enumerate(RIVALS):
        location = re.search(r"^Active street bout " + re.escape(name.upper()) +
                             r" \(world (\d+), tile (\d+),(\d+) facing (\d+)\)", log, re.MULTILINE)
        if not location:
            raise ValueError(f"missing cartridge location for {name}")
        segment = [r for r in rows if r["rival"] == rival]
        if not segment or any(b["video_frame"] != a["video_frame"] + 1 or
                              b["film_frame"] != a["film_frame"] + 1
                              for a, b in zip(segment, segment[1:])):
            raise ValueError(f"discontinuous native scanout for {name}")
        flips = [r["film_frame"] for r in segment if r["flip"]]
        if len(segment) != 180:
            raise ValueError(f"{name} has {len(segment)} frames, expected 180")
        gaps = [b - a for a, b in zip(flips, flips[1:])]
        if args.enforce_cadence and (len(flips) < 90 or max(gaps, default=180) > 2):
            raise ValueError(f"{name} cadence: {len(flips)}/180 flips, longest complete gap "
                             f"{max(gaps, default=180)}; need at least 90 and maximum gap 2")
        hits = [r for a, r in zip(segment, segment[1:]) if r["damage"] > a["damage"]]
        if any(r["dropped"] for r in segment) or not gaps or len(hits) != 3:
            raise ValueError(f"incomplete active fight for {name}")
        # Wait for the health bar in actual scanout. A changed Mode 4 page
        # register alone can precede the visible consequences of this hit.
        pictures = {}
        for attack, codes in (("jab", (1,)), ("kick", (2, 3))):
            hit = next(r for r in hits if r["contact"] in codes)
            index = next(r["film_frame"] for r in segment if r["film_frame"] >= hit["film_frame"]
                         and r["visible_damage"] == hit["damage"])
            path = args.output / f"cartridge-combat-{rival + 1}-{attack}.png"
            shutil.copyfile(args.capture / f"bout-{index:03}.png", path)
            pictures[attack] = {"file": path.name, "film_frame": index, "sha256": sha256(path)}
        segments.append({
            "rival": name, "world_seed": int(location[1]), "tile": [int(location[2]), int(location[3])],
            "facing": int(location[4]), "first_film_frame": segment[0]["film_frame"],
            "first_emulator_frame": segment[0]["video_frame"],
            "last_emulator_frame": segment[-1]["video_frame"], "native_frames": len(segment),
            "flips": len(flips), "displayed_pages_per_second": float(VIDEO_HZ * len(flips) / len(segment)),
            "max_complete_flip_gap": max(gaps), "simulated_ticks": sum(r["tick_delta"] for r in segment),
            "contacts": [{"attack": {1: "jab", 2: "kick", 3: "linked kick"}[r["contact"]],
                          "film_frame": r["film_frame"]}
                         for r in hits], "stills": pictures,
        })
    if sum(s["native_frames"] for s in segments) != len(rows):
        raise ValueError("unknown rival")
    return "bout-%03d.png", len(rows), {
        "frame_observations_sha256": sha256(args.capture / "bouts.csv"),
        "cuts": "Each rival is one uninterrupted sequence. Travel and menu transitions occur between sequences.",
        "retreat_comparison": {"native_frames": int(moving[1]), "flips": int(moving[2]),
                               "max_complete_flip_gap": int(moving[3])},
        "encounters": segments,
    }


def continuous_capture(capture, prefix, cues, description):
    with (capture / "frames.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    film = [r for r in rows if r["capture"].startswith(f"{prefix}-frame-")]
    if not film:
        raise ValueError(f"no continuous {prefix} recording")
    first = int(film[0]["video_frame"])
    if any(r["capture"] != f"{prefix}-frame-{i:04}" or int(r["video_frame"]) != first + i
           or int(r["dropped"]) != 0 for i, r in enumerate(film)):
        raise ValueError(f"missing native scanout or dropped input in {prefix} recording")
    markers = {r["capture"]: int(r["video_frame"]) - first for r in rows
               if r["capture"] in cues and first <= int(r["video_frame"]) < first + len(film)}
    for moment in cues:
        if moment not in markers:
            raise ValueError(f"{prefix} film omitted {moment}")
    return f"{prefix}-frame-%04d.png", len(film), {
        "frame_observations_sha256": sha256(capture / "frames.csv"),
        "first_emulator_frame": first, "last_emulator_frame": first + len(film) - 1,
        "cuts": description,
        "markers": markers,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("capture", "rom", "elf", "log", "output"):
        parser.add_argument(argument, type=Path)
    parser.add_argument("--source", required=True, help="full source commit")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--park", action="store_true", help="encode the continuous optional ring visit")
    mode.add_argument("--quick", action="store_true", help="encode the continuous full street encounter")
    parser.add_argument("--enforce-cadence", action="store_true",
                        help="apply cartridge release floors to the separately measured street windows")
    args = parser.parse_args()
    source = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    if source != args.source:
        raise ValueError("capture source must equal the checked-out commit")
    subprocess.run(["git", "diff", "--quiet", "HEAD", "--", "src", "assets", "tools",
                    "Makefile", ".github/workflows/screenshots.yml"], check=True)
    log = args.log.read_text()
    match = re.search(r"^mGBA ([^,]+), ROM CRC32 ([a-f0-9]{8}), ELF CRC32 ([a-f0-9]{8}), "
                      r"(\d+) matching load bytes,", log, re.MULTILINE)
    if not match or f"Source commit: {source}\n" not in log:
        raise ValueError("probe log has no matching source and ROM/ELF record")
    for path, crc in ((args.rom, match[2]), (args.elf, match[3])):
        if zlib.crc32(path.read_bytes()) != int(crc, 16):
            raise ValueError(f"capture checksum disagrees with {path.name}")
    if args.park:
        pattern, count, detail = continuous_capture(args.capture, "park",
            ("spar-check-in", "spar-menu", "spar-bout", "spar-result", "spar-return",
             "spar-drill", "spar-drill-complete"),
            "One uninterrupted visit from outdoor check-in through the spar and coach drill.")
        ring = re.search(r"^Park ring movement and out-of-range attacks: 300 frames, (\d+) displayed pages, "
                         r"[\d.]+ pages/s, longest complete gap (\d+),", log, re.MULTILINE)
        if not ring or (args.enforce_cadence and (int(ring[1]) < 150 or int(ring[2]) > 2)):
            raise ValueError("moving ring capture must show 150 flips per 300 frames with maximum gap 2")
        detail["ring_movement"] = {"native_frames": 300, "flips": int(ring[1]),
                                   "max_complete_flip_gap": int(ring[2])}
        basename = "park-coach"
    elif args.quick:
        pattern, count, detail = continuous_capture(args.capture, "quick",
            ("quick-approach", "quick-start", "quick-stance", "quick-deflect", "quick-link",
             "quick-round-two", "quick-finish", "quick-result", "quick-conversation"),
            "One uninterrupted street visit from approaching Badge Lord through the two-round result.")
        basename = "street-quick-start"
    else:
        pattern, count, detail = street_capture(args, log)
        basename = "combat-bouts"
    audio_path = args.capture / "game.s16le"
    pcm = array.array("h")
    pcm.frombytes(audio_path.read_bytes())
    duration = count / VIDEO_HZ
    if len(pcm) % 2 or abs(len(pcm) / (2 * AUDIO_HZ) - duration) > .004 or max(pcm) == min(pcm):
        raise ValueError("cartridge audio is silent, incomplete or out of sync with native scanout")
    movie = args.output / f"{basename}.mp4"
    subprocess.run([
        "ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-framerate", str(VIDEO_HZ),
        "-i", str(args.capture / pattern), "-f", "s16le", "-ar", str(AUDIO_HZ),
        "-ac", "2", "-i", str(audio_path), "-vf", "scale=720:480:flags=neighbor", "-c:v", "libx264",
        "-preset", "fast", "-crf", "18", "-pix_fmt", "yuv420p", "-video_track_timescale",
        str(VIDEO_HZ.numerator), "-c:a", "aac", "-b:a", "160k", "-movflags", "+faststart", str(movie),
    ], check=True)
    probe = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-show_streams",
                                                "-of", "json", str(movie)]))
    video = next(s for s in probe["streams"] if s["codec_type"] == "video")
    audio = next(s for s in probe["streams"] if s["codec_type"] == "audio")
    if (video["codec_name"] != "h264" or int(video["nb_frames"]) != count
            or Fraction(video["avg_frame_rate"]) != VIDEO_HZ or audio["codec_name"] != "aac"
            or int(audio["sample_rate"]) != AUDIO_HZ or audio["channels"] != 2):
        raise ValueError("encoded streams differ from the verified native inputs")
    report = {
        "source_commit": source, "rom_sha256": sha256(args.rom), "elf_sha256": sha256(args.elf),
        "emulator": f"mGBA {match[1]}", "verified_elf_rom_bytes": int(match[4]),
        "native_size": [240, 160], "video_hz": str(VIDEO_HZ), "frames": count,
        "duration_seconds": float(duration), "audio_source": "stereo mGBA output from the same frames",
        "audio_samples_per_channel": len(pcm) // 2, "audio_sample_rate_hz": AUDIO_HZ,
        "film": movie.name, "film_sha256": sha256(movie), "cadence_log_sha256": sha256(args.log),
        "capture_inputs_sha256": sha256(args.capture / "inputs.csv"),
        **detail,
    }
    (args.output / f"{basename}.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
