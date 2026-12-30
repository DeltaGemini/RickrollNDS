#!/usr/bin/env python3
"""Convert any video into the ROM's raw paletted format (.rvid).

    python3 tools/make_video.py music_video.mp4 rickroll.rvid [--fps 15] [--fit]

Needs only ffmpeg and the Python standard library. The picture is scaled to
136x102 (4:3, the size of the touch-screen window); wider videos are cropped
at the sides unless --fit is given, which letterboxes them instead.

File layout (little-endian):
    "RVID", u16 width, u16 height, u16 fps*100, u16 colour count, u32 frame count,
    colour count x u16 RGB15 palette, then width*height palette indices per frame.
Indices start at 16 so the HUD's own colours stay untouched.
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile

W, H = 136, 102
PAL_BASE = 16
COLOURS = 256 - PAL_BASE


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input")
    ap.add_argument("output")
    ap.add_argument("--fps", type=float, default=15.0, help="frames per second (default 15)")
    ap.add_argument("--fit", action="store_true", help="letterbox instead of cropping to 4:3")
    a = ap.parse_args()

    if a.fit:
        scale = (f"scale={W}:{H}:force_original_aspect_ratio=decrease:flags=area,"
                 f"pad={W}:{H}:(ow-iw)/2:(oh-ih)/2:black")
    else:
        scale = f"scale={W}:{H}:force_original_aspect_ratio=increase:flags=area,crop={W}:{H}"
    base = f"fps={a.fps},{scale},setsar=1"

    with tempfile.TemporaryDirectory() as tmp:
        pal_png = os.path.join(tmp, "pal.png")
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", a.input, "-vf",
                        f"{base},palettegen=max_colors={COLOURS}:reserve_transparent=0:stats_mode=full",
                        pal_png], check=True)
        proc = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-i", a.input, "-i", pal_png, "-lavfi",
                                 f"[0:v]{base}[v];[v][1:v]paletteuse=dither=bayer:bayer_scale=4",
                                 "-f", "rawvideo", "-pix_fmt", "pal8", "-"], stdout=subprocess.PIPE)
        # each pal8 frame is W*H indices followed by a 256-entry BGRA palette
        frame_size = W * H + 1024
        remap = bytes(min(i, COLOURS - 1) + PAL_BASE for i in range(256))
        count = 0
        with open(a.output, "wb") as out:
            out.write(b"\0" * (16 + 2 * COLOURS))   # header, filled in at the end
            palette = None
            while True:
                buf = proc.stdout.read(frame_size)
                if len(buf) < frame_size:
                    break
                if palette is None:
                    palette = buf[W * H:]
                out.write(buf[:W * H].translate(remap))
                count += 1
            if proc.wait() != 0 or not count:
                sys.exit("ffmpeg failed to decode any video frames")
            out.seek(0)
            out.write(b"RVID" + struct.pack("<HHHHI", W, H, round(a.fps * 100), COLOURS, count))
            for i in range(COLOURS):
                b, g, r = palette[i * 4], palette[i * 4 + 1], palette[i * 4 + 2]
                out.write(struct.pack("<H", (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)))
    mb = os.path.getsize(a.output) / 1e6
    print(f"{count} frames at {a.fps:g} fps, {mb:.1f} MB -> {a.output}")


if __name__ == "__main__":
    main()
