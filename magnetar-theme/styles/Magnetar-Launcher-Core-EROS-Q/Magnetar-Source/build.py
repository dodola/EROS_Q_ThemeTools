"""Build Magnetar's Rockbox assets from its palette and the Rockbox 4.0 fonts."""

import argparse
from math import cos, exp, pi, sin
from pathlib import Path
import re
import subprocess
from zipfile import ZIP_DEFLATED, ZipFile

from PIL import Image, ImageColor, ImageDraw, ImageFont


PROJECT = Path(__file__).resolve().parent
COLORS = dict(re.findall(r"^  (\w+): '#([0-9A-F]{6})'$", (PROJECT / "DESIGN.md").read_text(encoding="utf-8"), re.M))
UI_FONT = "Magnetar-UI16"
DATA_FONT = "Magnetar-Data14"


def color(name):
    return "#" + COLORS[name]


def label(draw, position, text, font, ink, spacing=1):
    x, y = position
    for glyph in text:
        draw.text((x, y), glyph, font=font, fill=ink, anchor="lt")
        x += round(font.getlength(glyph)) + spacing


def backdrop(path, wordmark_font, playback):
    image = Image.new("RGB", (320, 240), color("background"))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, 319, 32), fill=color("panel"))
    draw.line((0, 32, 319, 32), fill=color("grid"))
    draw.line((15, 32, 85, 32), fill=color("signal"))
    draw.polygon([(17, 22), (24, 10), (31, 22), (24, 19)], fill=color("signal"))
    draw.point((24, 15), fill=color("background"))
    label(draw, (38, 11), "MAGNETAR", wordmark_font, color("text"))
    draw.rectangle((264, 12, 274, 18), outline=color("signal"))
    draw.line((275, 14, 275, 16), fill=color("signal"))
    if playback:
        for y in range(46, 162, 8):
            for x in range(16, 319, 8):
                draw.point((x, y), fill="#18243A")
        draw.rectangle((15, 51, 120, 156), outline=color("grid"))
        for x, direction in ((15, 1), (120, -1)):
            for y, vertical in ((51, 1), (156, -1)):
                draw.line((x, y, x + direction * 6, y), fill=color("orbit"))
                draw.line((x, y, x, y + vertical * 6), fill=color("orbit"))
        draw.rectangle((133, 52, 304, 155), fill=color("background"))
        draw.line((15, 171, 304, 171), fill=color("grid"))
        for index in range(25):
            x = 16 + index * 12
            length = 5 if index % 6 == 0 else 2
            draw.line((x, 182 - length, x, 182), fill=color("muted") if length == 5 else color("grid"))
        draw.rectangle((15, 185, 304, 191), outline=color("grid"), fill=color("panel"))
        draw.rectangle((0, 220, 319, 239), fill=color("panel"))
        draw.line((0, 219, 319, 219), fill=color("grid"))
    else:
        draw.line((15, 60, 304, 60), fill=color("grid"))
        draw.rectangle((0, 211, 319, 239), fill=color("panel"))
        draw.line((0, 210, 319, 210), fill=color("grid"))
        draw.line((15, 210, 37, 210), fill=color("orbit"))
    image.save(path)


def field_art(path):
    size = 104
    scale = 3
    image = Image.new("RGB", (size * scale, size * scale))
    for y in range(size * scale):
        for x in range(size * scale):
            px, py = (x / scale - 51) / 52, (y / scale - 52) / 52
            halo = exp(-3.6 * (px * px + py * py))
            image.putpixel((x, y), (round(13 + 28 * halo), round(17 + 22 * halo), round(33 + 52 * halo)))
    draw = ImageDraw.Draw(image)
    for px in range(8, 98, 8):
        for py in range(8, 98, 8):
            draw.point((px * scale, py * scale), fill="#47538A")

    def point(x, y):
        angle = -0.47
        return (round((52 + x * cos(angle) - y * sin(angle)) * scale),
                round((52 + x * sin(angle) + y * cos(angle)) * scale))

    orbit = ImageColor.getrgb(color("orbit"))
    signal = ImageColor.getrgb(color("signal"))
    for side, accent in ((-1, orbit), (1, signal)):
        for index in range(6, 0, -1):
            opacity = 1 - 0.085 * (index - 1)
            ink = tuple(round(base + (light - base) * opacity) for base, light in zip((28, 35, 72), accent))
            curve = []
            for step in range(121):
                theta = step * pi / 120
                r = (9 + index * 6.65) * sin(theta) ** 2
                curve.append(point(r * cos(theta), side * 1.09 * r * sin(theta)))
            draw.line(curve, fill=ink, width=scale)

    for x, y, accent in ((17, 21, orbit), (88, 78, signal), (79, 17, signal), (23, 86, orbit)):
        draw.line((x * scale - 4, y * scale, x * scale + 4, y * scale), fill=accent, width=2)
        draw.line((x * scale, y * scale - 4, x * scale, y * scale + 4), fill=accent, width=2)
    draw.polygon((point(-46, 0), point(-8, -1), point(0, -8), point(8, -1), point(46, 0),
                  point(8, 1), point(0, 8), point(-8, 1)), fill=color("text"))
    image.resize((size, size), Image.Resampling.LANCZOS).save(path)


def viewport(rect, font, ink, contents):
    x, y, width, height = rect
    return f"%V({x},{y},{width},{height},{font})%Vf({COLORS[ink]})\n{contents}\n"


def header():
    return (
        viewport((135, 10, 57, 14), 2, "alert", "%ar%?mh<LOCK|>")
        + viewport((204, 10, 43, 14), 2, "muted", "%ac%?cc<%cH:%cM|>")
        + viewport((277, 10, 37, 14), 2, "signal", "%ar%?bp<+|>%bl%%")
    )


def write_skins(rockbox):
    wps = rockbox / "wps"
    fonts = f"%Fl(2,{DATA_FONT}.fnt)\n"
    playback = (
        "%wd\n%X(playback.bmp)\n" + fonts + "%xl(field,field.bmp,0,0)\n"
        "%?C<%Vd(cover)|%Vd(field)>\n"
        + header()
        + "%Vl(cover,16,52,104,104,-)\n%Cl(0,0,104,104,c,c)\n%Cd\n"
        + "%Vl(field,16,52,104,104,-)\n%xd(field)\n"
        + viewport((137, 53, 167, 14), 2, "signal", "%pp / %pe")
        + viewport((137, 75, 167, 16), 1, "text", "%s%?it<%it|%fn>")
        + viewport((137, 99, 167, 16), 1, "muted", "%s%?ia<%ia|%?iA<%iA|>>")
        + viewport((137, 121, 167, 16), 1, "orbit", "%s%?id<%id|>")
        + viewport((137, 144, 167, 14), 2, "muted", "%fc  %?fk<%fk kHz|>")
        + viewport((16, 186, 288, 5), 2, "signal", "%pb(0,0,288,5,noborder)")
        + viewport((16, 198, 288, 14), 2, "text", "%al%pc%ar%pt")
        + viewport((16, 223, 94, 14), 2, "signal", "%?mp<STOP|PLAY|PAUSE|SEEK +|SEEK ->")
        + viewport((110, 223, 104, 14), 2, "orbit", "%ac%?ps<MIX|>%?mm<| LOOP| ONE| MIX| A/B>")
        + viewport((224, 223, 80, 14), 2, "muted", "%ar%pv dB")
    )
    menu = (
        "%X(menu.bmp)\n" + fonts + header()
        + viewport((16, 42, 288, 16), 1, "orbit", "%s%?Lt<%Lt|Rockbox>")
        + "%Vi(-,14,69,292,134,1)\n"
        + viewport((16, 219, 44, 14), 2, "signal", "%?mp<STOP|PLAY|PAUSE|SEEK|SEEK>")
        + viewport((67, 218, 237, 16), 1, "muted", "%s%?mp<|%?it<%it|%fn>|%?it<%it|%fn>|%fn|%fn>")
    )
    (wps / "Magnetar.wps").write_text(playback, encoding="ascii")
    (wps / "Magnetar.sbs").write_text(menu, encoding="ascii")
    cfg = {
        "wps": "/.rockbox/wps/Magnetar.wps",
        "sbs": "/.rockbox/wps/Magnetar.sbs",
        "font": f"/.rockbox/fonts/{UI_FONT}.fnt",
        "backdrop": "-",
        "statusbar": "top",
        "ui viewport": "-",
        "selector type": "bar (gradient)",
        "line selector start color": "354969",
        "line selector end color": COLORS["grid"],
        "line selector text color": COLORS["text"],
        "foreground color": COLORS["text"],
        "background color": COLORS["background"],
        "scrollbar": "right",
        "scrollbar width": "4",
        "list separator height": "2",
        "list separator color": COLORS["grid"],
    }
    (rockbox / "themes" / "Magnetar.cfg").write_text(
        "# Magnetar for Rockbox EROS Q Native (320x240)\n"
        + "".join(f"{name}: {value}\n" for name, value in cfg.items()), encoding="ascii"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rockbox_source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--wordmark-font", type=Path, default=Path("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"))
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    rockbox = output / ".rockbox"
    assets = rockbox / "wps" / "Magnetar"
    for folder in (assets, rockbox / "themes", rockbox / "fonts"):
        folder.mkdir(parents=True, exist_ok=True)
    wordmark_font = ImageFont.truetype(args.wordmark_font, 12)
    backdrop(assets / "playback.bmp", wordmark_font, True)
    backdrop(assets / "menu.bmp", wordmark_font, False)
    field_art(assets / "field.bmp")
    write_skins(rockbox)

    source = args.rockbox_source.resolve()
    for name, bdf, glyph_range in (
        (UI_FONT, "16-GNU-Unifont", []),
        (DATA_FONT, "14-Terminus", ["-s", "32", "-l", "126"]),
    ):
        subprocess.run([source / "tools" / "convbdf", "-f", *glyph_range, "-o",
                        rockbox / "fonts" / f"{name}.fnt", source / "fonts" / f"{bdf}.bdf"], check=True)
    with ZipFile(output / "Magnetar-Rockbox-EROS-Q.zip", "w", compression=ZIP_DEFLATED) as archive:
        for path in sorted(rockbox.rglob("*")):
            if path.is_file():
                archive.write(path, path.relative_to(output))
        archive.write(PROJECT / "README.md", "Magnetar-README.md")
        archive.write(PROJECT / "FONT-NOTICES.txt", "Magnetar-Font-Notices.txt")
        archive.write(source / "fonts" / "COPYING", "Magnetar-Font-Licenses.txt")


if __name__ == "__main__":
    main()
