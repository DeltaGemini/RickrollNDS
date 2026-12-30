#!/usr/bin/env python3
"""Pre-renders the title-card text stamps, HUD font and banner icon.

Outputs (committed, so building the ROM only needs devkitARM):
  source/assets_gen.c   1bpp text stamps + 6x10 HUD font
  source/assets_gen.h   stamp IDs
  icon.bmp              32x32 16-colour banner icon

Requires Pillow plus the Liberation and IPAGothic fonts (Debian/Ubuntu:
fonts-liberation, fonts-ipafont-gothic).
"""
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

FONT_DIRS = ["/usr/share/fonts/truetype/liberation", "/usr/share/fonts/opentype/ipafont-gothic",
             "/usr/share/fonts/truetype/dejavu", "/usr/share/fonts/truetype"]


def font_path(name):
    for d in FONT_DIRS:
        p = os.path.join(d, name)
        if os.path.exists(p):
            return p
    raise SystemExit("font not found: " + name)


SERIF = font_path("LiberationSerif-Bold.ttf")      # stands in for a heavy condensed serif
SANS = font_path("LiberationSans-Bold.ttf")        # HUD labels
JP = font_path("ipag.ttf")                         # Japanese subtitle lines
MONO = font_path("DejaVuSansMono-Bold.ttf")        # 6x10 HUD font

# (id, text, font, height px, horizontal squash, max width px)
STAMPS = [
    # word flashes
    ("W_NEVER", "NEVER", SERIF, 120, 0.62, 244),
    ("W_GONNA", "GONNA", SERIF, 120, 0.62, 244),
    ("W_GIVE", "GIVE", SERIF, 120, 0.66, 244),
    ("W_YOU", "YOU", SERIF, 120, 0.70, 244),
    ("W_UP", "UP", SERIF, 150, 0.75, 244),
    ("W_JP_GIVEUP", "決して諦めない", JP, 26, 0.85, 230),

    # main title card
    ("T_EPISODE01", "EPISODE:01", SERIF, 13, 0.85, 200),
    ("T_NEVER", "NEVER", SERIF, 58, 0.72, 230),
    ("T_GENESIS", "GENESIS", SERIF, 30, 0.72, 230),
    ("T_RICKANGELION", "RICKANGELION", SERIF, 40, 0.62, 228),
    ("T_JP_TITLE", "新世紀リックロール", JP, 13, 0.85, 120),

    # episode cards
    ("E_02", "EPISODE:02", SERIF, 13, 0.85, 200),
    ("E_02A", "ROLL", SERIF, 46, 0.70, 228),
    ("E_02B", "ATTACK", SERIF, 46, 0.70, 228),
    ("E_03", "EPISODE:03", SERIF, 13, 0.85, 200),
    ("E_03A", "THE MAN WHO", SERIF, 34, 0.62, 228),
    ("E_03B", "WOULD NOT", SERIF, 34, 0.62, 228),
    ("E_03C", "GIVE UP", SERIF, 46, 0.66, 228),
    ("E_04", "EPISODE:04", SERIF, 13, 0.85, 200),
    ("E_04A", "1987,", SERIF, 34, 0.70, 228),
    ("E_04B", "THE YEAR", SERIF, 34, 0.66, 228),
    ("E_04C", "OF THE ROLL", SERIF, 34, 0.62, 228),
    ("E_05", "EPISODE:05", SERIF, 13, 0.85, 200),
    ("E_05A", "DANCE,", SERIF, 40, 0.70, 228),
    ("E_05B", "TRENCHCOAT", SERIF, 40, 0.60, 228),
    ("E_05C", "DANCE", SERIF, 40, 0.70, 228),
    ("E_26", "EPISODE:26", SERIF, 13, 0.85, 200),
    ("E_26A", "THE ROLL", SERIF, 40, 0.66, 228),
    ("E_26B", "THAT NEVER", SERIF, 40, 0.62, 228),
    ("E_26C", "ENDS", SERIF, 40, 0.70, 228),

    # warning screen
    ("WARNING", "WARNING", SERIF, 40, 0.70, 236),
    ("PATTERN", "PATTERN ORANGE", SANS, 13, 0.80, 236),
    ("ROLL_DETECTED", "ROLL CONFIRMED", SANS, 13, 0.80, 236),

    # target screen
    ("TARGET", "TARGET LOCKED", SANS, 13, 0.80, 236),
    ("TARGET_YOU", "YOU", SERIF, 30, 0.75, 236),

    # end / error cards
    ("CONGRATS", "CONGRATULATIONS!", SERIF, 34, 0.56, 240),
    ("ROLLED", "YOU HAVE BEEN ROLLED", SERIF, 16, 0.70, 236),
    ("JP_CONGRATS", "おめでとう", JP, 22, 0.9, 200),
    ("E_00", "EPISODE:00", SERIF, 13, 0.85, 200),
    ("ERR_A", "AUDIO", SERIF, 50, 0.72, 228),
    ("ERR_B", "NOT FOUND", SERIF, 40, 0.62, 228),

    # bottom HUD labels
    ("L_TIME", "ROLL TIME REMAINING", SANS, 9, 0.85, 200),
    ("L_SYNC", "SYNC RATIO", SANS, 9, 0.85, 120),
    ("L_SPEAKER", "SPEAKER", SANS, 7, 0.85, 60),
    ("L_INTERNAL", "INTERNAL", SANS, 7, 0.85, 60),
    ("L_EXTERNAL", "EXTERNAL", SANS, 7, 0.85, 60),
    ("L_WAVE", "AUDIO WAVEFORM / CH.1", SANS, 7, 0.85, 160),
    ("L_ROLL", "ROLL", SANS, 8, 0.85, 40),
]


def render_stamp(text, font, height, squash, max_w):
    f = ImageFont.truetype(font, 220)
    l, t, r, b = f.getbbox(text)
    img = Image.new("L", (r - l + 20, b - t + 20), 0)
    ImageDraw.Draw(img).text((10 - l, 10 - t), text, font=f, fill=255)
    img = img.crop(img.getbbox())
    w = round(img.width * height / img.height * squash)
    w = max(1, min(w, max_w))
    img = img.resize((w, height), Image.LANCZOS)
    return img.point(lambda v: 255 if v >= 110 else 0)


def pack_1bpp(img):
    stride = (img.width + 7) // 8
    out = bytearray(stride * img.height)
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            if px[x, y]:
                out[y * stride + x // 8] |= 0x80 >> (x % 8)
    return out


def render_font():
    """ASCII 32..127, 6x10 cells, one byte per row (top 6 bits used)."""
    f = ImageFont.truetype(MONO, 10)
    out = bytearray()
    for c in range(32, 128):
        img = Image.new("L", (6, 10), 0)
        ImageDraw.Draw(img).text((0, -1), chr(c), font=f, fill=255)
        px = img.load()
        for y in range(10):
            row = 0
            for x in range(6):
                if px[x, y] >= 100:
                    row |= 0x80 >> x
            out.append(row)
    return out


def c_bytes(data):
    lines = []
    for i in range(0, len(data), 24):
        lines.append("\t" + ",".join("0x%02x" % b for b in data[i:i + 24]) + ",")
    return "\n".join(lines)


def make_icon():
    pal = [(0, 0, 0), (110, 50, 160), (60, 20, 90), (40, 255, 80), (255, 110, 0),
           (255, 255, 255), (200, 20, 20), (20, 80, 30)]
    img = Image.new("P", (32, 32), 0)
    img.putpalette(sum(pal, ()) + (0, 0, 0) * (256 - len(pal)))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 31, 31], fill=2)
    # hazard band
    for x in range(-32, 32, 6):
        d.polygon([(x, 31), (x + 3, 31), (x + 7, 26), (x + 4, 26)], fill=4)
    d.rectangle([0, 25, 31, 25], fill=0)
    # horn-like chevron and visor
    d.polygon([(16, 1), (19, 9), (13, 9)], fill=3)
    d.polygon([(6, 10), (26, 10), (22, 22), (10, 22)], fill=1)
    d.rectangle([9, 13, 23, 15], fill=3)
    d.rectangle([12, 18, 20, 19], fill=0)
    img.save(os.path.join(ROOT, "icon.bmp"))


def main():
    h = ["// generated by tools/gen_assets.py - do not edit", "#pragma once", "#include <nds/ndstypes.h>", "",
         "typedef struct { u16 w, h; const u8 *bits; } Stamp;", "", "enum {"]
    c = ["// generated by tools/gen_assets.py - do not edit", '#include "assets_gen.h"', ""]
    table = []
    for sid, text, font, height, squash, max_w in STAMPS:
        img = render_stamp(text, font, height, squash, max_w)
        name = "st_" + sid.lower()
        c.append("static const u8 %s[] = {\n%s\n};" % (name, c_bytes(pack_1bpp(img))))
        table.append("\t{%d, %d, %s}," % (img.width, img.height, name))
        h.append("\tS_%s," % sid)
    h += ["\tS_COUNT", "};", "", "extern const Stamp stamps[S_COUNT];",
          "extern const u8 hud_font[96 * 10];", ""]
    c += ["", "const Stamp stamps[S_COUNT] = {"] + table + ["};", ""]
    c.append("const u8 hud_font[96 * 10] = {\n%s\n};\n" % c_bytes(render_font()))
    with open(os.path.join(ROOT, "source", "assets_gen.h"), "w") as fh:
        fh.write("\n".join(h))
    with open(os.path.join(ROOT, "source", "assets_gen.c"), "w") as fh:
        fh.write("\n".join(c))
    make_icon()


if __name__ == "__main__":
    main()
