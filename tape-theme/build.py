"""Build the standalone Night Tape theme and its 24-frame reel strips."""

import argparse
from io import BytesIO
from math import cos, sin, tau
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile

from PIL import Image, ImageColor, ImageDraw


PROJECT = Path(__file__).resolve().parent
COLORS = dict(re.findall(r"^  (\w+): '#([0-9A-F]{6})'$", (PROJECT / "DESIGN.md").read_text(encoding="utf-8"), re.M))
SKIN = "NightTape"
UI_FONT = "NightTape-UI20"
DATA_FONT = "NightTape-Data14"
FRAMES = 24
REEL_SIZE = 58
REEL_Y = 72
REELS_X = (55, 207)


def color(role):
    return "#" + COLORS[role]


def gradient(draw, rect, first, last):
    x, top, right, bottom = rect
    first, last = (ImageColor.getrgb(color(name)) for name in (first, last))
    for y in range(top, bottom + 1):
        fraction = (y - top) / (bottom - top)
        stroke = tuple(round(a + (b - a) * fraction) for a, b in zip(first, last))
        draw.line((x, y, right, y), fill=stroke)


def backdrop(playback):
    image = Image.new("RGB", (320, 240), color("background"))
    d = ImageDraw.Draw(image)
    gradient(d, (0, 0, 319, 32), "header", "background")
    d.line((0, 32, 319, 32), fill="#393945")
    d.rounded_rectangle((20, 12, 28, 19), radius=2, outline=color("signal"))
    d.line((22, 15, 26, 15), fill=color("signal"))
    d.rounded_rectangle((292, 12, 306, 19), radius=1, outline=color("muted"))
    d.line((308, 14, 308, 17), fill=color("muted"))
    if not playback:
        return image

    d.rounded_rectangle((14, 43, 306, 166), radius=10, fill="#090910")
    d.rounded_rectangle((17, 40, 302, 161), radius=9, fill=color("shell_bottom"), outline=color("edge"))
    gradient(d, (25, 44, 294, 152), "shell_top", "shell_bottom")
    d.line((27, 42, 292, 42), fill="#777583")
    d.line((27, 158, 292, 158), fill="#181922")
    for x, y in ((27, 50), (292, 50), (27, 150), (292, 150)):
        d.ellipse((x - 3, y - 3, x + 3, y + 3), fill="#171820", outline="#73717D")
        d.line((x - 1, y + 1, x + 1, y - 1), fill="#8D8997")

    d.rounded_rectangle((45, 59, 275, 137), radius=12, fill="#1F202B", outline="#706B78")
    d.rounded_rectangle((49, 64, 271, 133), radius=10, fill=color("tape_window"), outline="#080810")
    d.line((98, 117, 224, 117), fill="#705044", width=2)
    d.line((99, 83, 224, 83), fill="#553C3D", width=2)
    d.rounded_rectangle((126, 89, 193, 113), radius=4, fill="#24222E", outline="#514253")
    d.rounded_rectangle((112, 140, 208, 152), radius=2, fill="#181921", outline="#4D4B55")
    for x in (126, 194):
        d.ellipse((x - 3, 143, x + 3, 149), outline="#817381", fill="#292933")
    d.rounded_rectangle((17, 211, 302, 219), radius=2, fill="#24252E", outline="#474752")
    return image


def reel_face(frame, right):
    scale = 3
    center = (REEL_SIZE / 2 - 0.5) * scale
    face = Image.new("RGBA", (REEL_SIZE * scale, REEL_SIZE * scale))
    d = ImageDraw.Draw(face)

    def ring(r, fill, outline=None, width=1):
        r *= scale
        d.ellipse((center-r, center-r, center+r, center+r), fill=fill, outline=outline, width=width*scale)

    ring(28, "#0A0A10", "#575461")
    ring(25, "#29212B", "#75707E")
    ring(22 if right else 23, "#493239", "#9B7165")
    ring(19, "#171721", "#777181")
    ring(17, "#4E4C5A", "#948995")
    angle = tau * frame / FRAMES + (0.72 if right else 0.0)

    def polar(turn, radius):
        return (center + radius*scale*cos(turn), center + radius*scale*sin(turn))

    for tooth in range(6):
        turn = angle + tooth*tau/6
        d.polygon([polar(turn-0.16, 8), polar(turn-0.18, 15),
                   polar(turn+0.18, 15), polar(turn+0.16, 8)], fill="#272630")
        d.line((polar(turn-0.16, 9), polar(turn-0.18, 15)), fill="#B5A7B3", width=scale)
    ring(7, "#0E0E16", "#958690")
    ring(3, "#4A454F")
    d.line((polar(angle, 18), polar(angle, 25)), fill=color("signal"), width=2*scale)
    return face.resize((REEL_SIZE, REEL_SIZE), Image.Resampling.LANCZOS)


def reel_strip(base, index):
    x = REELS_X[index]
    region = base.crop((x, REEL_Y, x+REEL_SIZE, REEL_Y+REEL_SIZE)).convert("RGBA")
    strip = Image.new("RGB", (REEL_SIZE, REEL_SIZE * FRAMES))
    for n in range(FRAMES):
        frame = Image.alpha_composite(region, reel_face(n, index == 1))
        strip.paste(frame.convert("RGB"), (0, n * REEL_SIZE))
    return strip


def bmp(image):
    with BytesIO() as f:
        image.save(f, format="BMP")
        return f.getvalue()


def viewport(x, y, w, h, font, ink, tags):
    return f"%V({x},{y},{w},{h},{font})%Vf({COLORS[ink]})\n{tags}\n"


def header(title):
    return (
        f"%Fl(2,{DATA_FONT}.fnt)\n"
        + viewport(38, 5, 153, 20, 1, "text", title)
        + viewport(180, 9, 38, 14, 2, "warning", "%ac%?mh<LOCK|>")
        + viewport(220, 9, 40, 14, 2, "muted", "%ac%?cc<%cH:%cM|>")
        + viewport(260, 9, 30, 14, 2, "signal", "%ar%bl%%")
        + viewport(294, 14, 11, 4, 2, "signal", "%bl(0,0,11,4,noborder)")
    )


def write_skins():
    def reels(phase):
        frame = phase % FRAMES + 1
        return f"%xd(L,{frame})%xd(R,{frame})"

    # A zero-duration branch makes the alternator skip all candidates while paused.
    # Seek redraws are driven by button repeat, so seek also covers more angle per redraw.
    timers = "%t(0.0)%?mp<%t(0.0)|%t(0.3)|%t(0.0)|%t(0.1)|%t(0.1)>"
    fields = []
    for phase in range(FRAMES):
        still = reels(phase)
        fields.append(f"{timers}%?mp<{still}|{still}|{still}|{reels(3*phase)}|{reels(-3*phase)}>")
    motion = ";".join(fields)
    sbs = "%X(menu.bmp)\n" + header("%s%?Lt<%Lt|Rockbox>") + "%Vi(-,13,39,294,190,1)\n"
    wps = (
        "%wd\n%X(deck.bmp)\n"
        + header("Tape Deck")
        + f"%V({REELS_X[0]},{REEL_Y},{REELS_X[1]-REELS_X[0]+REEL_SIZE},{REEL_SIZE},-)\n"
        + f"%xl(L,left.bmp,0,0,{FRAMES})\n%xl(R,right.bmp,{REELS_X[1]-REELS_X[0]},0,{FRAMES})\n"
        + motion + "\n"
        + viewport(127, 94, 66, 14, 2, "signal", "%ac%?mp<STOP|PLAY|PAUSE|FF|REW>")
        + viewport(17, 169, 286, 20, 1, "text", "%s%?it<%it|%fn>")
        + viewport(17, 188, 221, 20, 1, "muted", "%s%?ia<%ia|%?id<%id|>>")
        + viewport(243, 192, 60, 14, 2, "muted", "%ar%pp/%pe")
        + viewport(18, 212, 284, 7, 2, "signal", "%pb(0,0,284,7,noborder)")
        + viewport(17, 223, 286, 14, 2, "muted", "%al%pc%ar%?mv(1.6)<VOL %pv dB|-%pr>")
    )
    return sbs, wps


def config():
    fields = {
        "wps": f"/.rockbox/wps/{SKIN}.wps", "sbs": f"/.rockbox/wps/{SKIN}.sbs",
        "font": f"/.rockbox/fonts/{UI_FONT}.fnt", "backdrop": "-", "ui viewport": "-",
        "statusbar": "top", "selector type": "bar (gradient)",
        "scrollbar": "right", "scrollbar width": "4", "list separator height": "off",
        "foreground color": COLORS["text"], "background color": COLORS["background"],
        "line selector start color": "4B3938", "line selector end color": "342C34",
        "line selector text color": COLORS["signal"],
    }
    return "".join(f"{key}: {value}\n" for key, value in fields.items())


def package(source, output):
    output.mkdir(parents=True, exist_ok=True)
    deck = backdrop(True)
    assets = {"menu.bmp": backdrop(False), "deck.bmp": deck,
              "left.bmp": reel_strip(deck, 0), "right.bmp": reel_strip(deck, 1)}
    sbs, wps = write_skins()
    with TemporaryDirectory(dir=output) as work:
        stage = Path(work)
        fonts = ((UI_FONT, "16-GNU-Unifont", ["-a", "2!", "-d", "2!"]),
                 (DATA_FONT, "14-Terminus", ["-s", "32", "-l", "126"]))
        for name, origin, flags in fonts:
            subprocess.run([source / "tools/convbdf", "-f", *flags, "-o", stage / f"{name}.fnt",
                            source / "fonts" / f"{origin}.bdf"], check=True)
        target = stage / "Night-Tape-Theme-EROS-Q.zip"
        with ZipFile(target, "w", compression=ZIP_DEFLATED) as zip:
            zip.writestr(".rockbox/themes/Night Tape.cfg", config())
            zip.writestr(f".rockbox/wps/{SKIN}.sbs", sbs)
            zip.writestr(f".rockbox/wps/{SKIN}.wps", wps)
            for name, image in assets.items():
                zip.writestr(f".rockbox/wps/{SKIN}/{name}", bmp(image))
            for name, _, _ in fonts:
                zip.write(stage / f"{name}.fnt", f".rockbox/fonts/{name}.fnt")
            zip.write(PROJECT / "README.md", "Night-Tape-README.md")
            zip.write(PROJECT / "FONT-NOTICES.txt", "Night-Tape-Font-Notices.txt")
            zip.write(source / "fonts/COPYING", "Night-Tape-Font-Licenses.txt")
        target.replace(output / target.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rockbox_source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    package(args.rockbox_source.resolve(), args.output.resolve())
