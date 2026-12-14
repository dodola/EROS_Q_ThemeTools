"""Build the independent Classic Blue skin for Rockbox 4.0 on the EROS Q."""

import argparse
from io import BytesIO
from math import cos, hypot, sin
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile

from PIL import Image, ImageColor, ImageDraw


ROOT = Path(__file__).resolve().parent
PALETTE = dict(re.findall(r"^  (\w+): '#([A-F0-9]{6})'$", (ROOT / "DESIGN.md").read_text(encoding="utf-8"), re.M))
SKIN = "ClassicBlue"
UI_FONT = "ClassicBlue-Menu22"
DATA_FONT = "ClassicBlue-Data14"


def rgb(role):
    return ImageColor.getrgb("#" + PALETTE[role])


def mix(a, b, amount):
    return tuple(round(x + (y - x) * amount) for x, y in zip(a, b))


def bitmap(image):
    output = BytesIO()
    image.save(output, format="BMP")
    return output.getvalue()


def background(playback):
    image = Image.new("RGB", (320, 240), rgb("paper"))
    draw = ImageDraw.Draw(image)
    for y in range(31):
        chroma = mix(rgb("silver_top"), rgb("silver_bottom"), y / 30)
        draw.line((0, y, 319, y), fill=chroma)
    draw.line((0, 0, 319, 0), fill="#FFFFFF")
    draw.line((0, 30, 319, 30), fill=rgb("rule"))
    draw.line((0, 31, 319, 31), fill="#FFFFFF")

    shell = (286, 10, 307, 20)
    draw.rounded_rectangle(shell, radius=2, fill="#F4F8FA", outline=rgb("muted"))
    draw.rectangle((308, 13, 309, 17), fill=rgb("muted"))

    if playback:
        draw.rectangle((17, 57, 131, 171), outline=rgb("rule"), fill="#DCE5ED")
        draw.line((18, 172, 132, 172), fill="#E2EAF0")
        draw.line((132, 58, 132, 172), fill="#E2EAF0")
        for y, color in enumerate(("#C9D4DF", "#D6E0EB", "#E4EBF3", "#E8EEF5", "#E8EEF5", "#E0E8F2", "#D8E2ED"), start=191):
            draw.line((18, y, 301, y), fill=color)
        draw.rounded_rectangle((16, 190, 303, 198), radius=2, outline="#92A7BD")
    return bitmap(image)


def fallback_art():
    size = 224
    image = Image.new("RGB", (size, size))
    pixels = image.load()
    top, bottom = (103, 188, 214), (14, 59, 108)
    for y in range(size):
        for x in range(size):
            tint = (0.7 * y + 0.3 * x) / (size - 1)
            plate = mix(top, bottom, tint)
            dx, dy = x - (114 + 0.16 * (y - 107)), y - 108
            radius = hypot(dx, dy)
            if 29 < radius <= 94:
                light = 0.28 + 0.15 * sin(dx / 14 + dy / 32) + 0.20 * cos((dx - dy) / 30)
                groove = 0.10 if round(radius * 1.4) % 3 == 0 else 0
                plate = mix((7, 20, 35), (98, 148, 173), max(0, min(1, light + groove)))
            elif radius <= 29:
                plate = mix((245, 225, 162), (216, 167, 79), (y - 78) / 60)
                if radius <= 4:
                    plate = (19, 47, 70)
            pixels[x, y] = plate
    draw = ImageDraw.Draw(image)
    draw.line((12, 197, 75, 197), fill="#A7D8E6", width=2)
    draw.line((12, 204, 46, 204), fill="#A7D8E6", width=2)
    return bitmap(image.resize((112, 112), Image.Resampling.LANCZOS))


def transport():
    image = Image.new("RGB", (12, 50), "#FF00FF")
    for index, mode in enumerate(("play", "pause", "forward", "back", "stop")):
        draw = ImageDraw.Draw(image)
        y = index * 10
        color = rgb("blue")
        if mode == "play":
            draw.polygon([(3, y), (10, y + 4), (3, y + 8)], fill=color)
        elif mode == "pause":
            for x in (2, 7):
                draw.rectangle((x, y + 1, x + 2, y + 7), fill=color)
        elif mode in ("forward", "back"):
            for x in (1, 6):
                points = [(x, y + 1), (x + 4, y + 4), (x, y + 7)]
                if mode == "back":
                    points = [(11 - col, row) for col, row in points]
                draw.polygon(points, fill=color)
        else:
            draw.rectangle((3, y + 1, 9, y + 7), fill=color)
    return bitmap(image)


def viewport(x, y, width, height, font, ink, expression):
    return f"%V({x},{y},{width},{height},{font})%Vf({PALETTE.get(ink, ink)})\n{expression}\n"


def header(title):
    return (
        f"%Fl(2,{DATA_FONT}.fnt)\n%xl(T,transport.bmp,0,0,5)\n"
        + viewport(15, 8, 38, 14, 2, "ink", "%?cc<%cH:%cM|>")
        + viewport(59, 8, 30, 14, 2, "lock", "%?mh<LOCK|>")
        + viewport(89, 4, 142, 22, 1, "ink", title)
        + viewport(238, 10, 12, 10, 2, "blue", "%?mp<|%xd(Ta)|%xd(Tb)|%xd(Tc)|%xd(Td)|%xd(Te)>")
        + viewport(254, 8, 28, 14, 2, "ink", "%ar%bl%%")
        + viewport(288, 12, 17, 7, 2, "327841", "%bl(0,0,17,7,noborder)")
    )


def skins():
    sbs = "%X(menu.bmp)\n" + header("%s%ac%?Lt<%Lt|Rockbox>") + "%Vi(-,1,35,318,198,1)\n"
    wps = (
        "%wd\n%X(playback.bmp)\n%xl(F,record.bmp,0,0)\n"
        "%?C<%Vd(cover)|%Vd(record)>\n"
        + header("%ac%Sx(Now Playing)")
        + "%Vl(cover,18,58,112,112,-)\n%Cl(0,0,112,112,c,c)\n%Cd\n"
        + "%Vl(record,18,58,112,112,-)\n%xd(F)\n"
        + viewport(148, 58, 156, 22, 1, "ink", "%s%?it<%it|%fn>")
        + viewport(148, 86, 156, 22, 1, "muted", "%s%?ia<%ia|%?iA<%iA|>>")
        + viewport(148, 111, 156, 22, 1, "muted", "%s%?id<%id|>")
        + viewport(148, 153, 156, 14, 2, "blue", "%al%pp / %pe%ar%?ps<SHUF|>%?mm<|  RPT|  ONE|  RPT|  A/B>")
        + viewport(17, 191, 286, 7, 2, "blue", "%pb(0,0,286,7,noborder)")
        + viewport(17, 206, 286, 14, 2, "ink", "%al%pc%ar%?mv(1.6)<VOL %pv dB|-%pr>")
    )
    return sbs, wps


def cfg():
    settings = {
        "wps": f"/.rockbox/wps/{SKIN}.wps", "sbs": f"/.rockbox/wps/{SKIN}.sbs",
        "font": f"/.rockbox/fonts/{UI_FONT}.fnt", "backdrop": "-", "ui viewport": "-",
        "statusbar": "top", "selector type": "bar (gradient)", "scrollbar": "right", "scrollbar width": "5",
        "foreground color": PALETTE["ink"], "background color": PALETTE["paper"],
        "line selector start color": PALETTE["blue_top"], "line selector end color": PALETTE["blue_bottom"],
        "line selector text color": "FFFFFF", "list separator height": "off",
    }
    return "# Classic Blue for Rockbox 4.0 EROS Q Native\n" + "".join(f"{key}: {value}\n" for key, value in settings.items())


def package(source, output):
    output.mkdir(parents=True, exist_ok=True)
    image_assets = {"menu.bmp": background(False), "playback.bmp": background(True),
                    "transport.bmp": transport(), "record.bmp": fallback_art()}
    sbs, wps = skins()
    with TemporaryDirectory(dir=output) as work:
        stage = Path(work)
        for name, origin, flags in (
            (UI_FONT, "16-GNU-Unifont", ["-a", "3!", "-d", "3!"]),
            (DATA_FONT, "14-Terminus", ["-s", "32", "-l", "126"]),
        ):
            subprocess.run([source / "tools/convbdf", "-f", *flags, "-o", stage / f"{name}.fnt",
                            source / "fonts" / f"{origin}.bdf"], check=True)
        temporary = stage / "Classic-Blue-Theme-EROS-Q.zip"
        with ZipFile(temporary, "w", compression=ZIP_DEFLATED) as zip:
            zip.writestr(".rockbox/themes/Classic Blue.cfg", cfg())
            zip.writestr(f".rockbox/wps/{SKIN}.wps", wps)
            zip.writestr(f".rockbox/wps/{SKIN}.sbs", sbs)
            for asset, contents in image_assets.items():
                zip.writestr(f".rockbox/wps/{SKIN}/{asset}", contents)
            for font in (UI_FONT, DATA_FONT):
                zip.write(stage / f"{font}.fnt", f".rockbox/fonts/{font}.fnt")
            zip.write(ROOT / "README.md", "Classic-Blue-README.md")
            zip.write(source / "fonts/COPYING", "Classic-Blue-Font-Licenses.txt")
            zip.write(ROOT / "FONT-NOTICES.txt", "Classic-Blue-Font-Notices.txt")
        temporary.replace(output / temporary.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rockbox_source", type=Path)
    parser.add_argument("output", type=Path)
    options = parser.parse_args()
    package(options.rockbox_source.resolve(), options.output.resolve())
