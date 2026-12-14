"""Create matching status-bar skins and native submenu colors for the launchers."""

from io import BytesIO
from pathlib import Path
import re

from PIL import Image, ImageColor, ImageDraw


PROJECT = Path(__file__).resolve().parents[1]
COLORS = dict(re.findall(r"^  (\w+): '#([0-9A-F]{6})'$", (PROJECT / "DESIGN.md").read_text(encoding="utf-8"), re.M))
TINTS = {
    "Flow": ("171B22", "1C2637", "BFD5FF"),
    "Grid": ("F9FAFC", "C5D8FA", "234C90"),
    "Deck": ("243239", "2B3F46", "FFE0AD"),
}


def strip(draw, top, bottom, start, finish):
    a = ImageColor.getrgb("#" + start)
    b = ImageColor.getrgb("#" + finish)
    for y in range(top, bottom + 1):
        color = tuple(round(x + (z - x) * (y - top) / (bottom - top)) for x, z in zip(a, b))
        draw.line((0, y, 319, y), fill=color)


def skin_files(style, config, playback, playback_bitmap, fallback):
    leaf = "Magnetar" + style
    key = style.lower()
    bg, ink, accent, dim = (COLORS[key + "_" + name] for name in ("bg", "ink", "accent", "dim"))
    chrome, selector, selected_text = TINTS[style]
    battery = COLORS["flow_accent"] if style == "Flow" else accent
    image = Image.new("RGB", (320, 240), "#" + bg)
    draw = ImageDraw.Draw(image)
    strip(draw, 0, 32, chrome, bg)
    strip(draw, 210, 239, bg, chrome)
    draw.line((0, 33, 319, 33), fill="#" + dim)
    draw.line((0, 209, 319, 209), fill="#" + dim)
    draw.line((14, 33, 32, 33), fill="#" + accent)
    draw.line((287, 209, 305, 209), fill="#" + accent)
    draw.polygon([(15, 23), (23, 9), (31, 23), (23, 20)], fill="#" + accent)
    draw.rectangle((265, 13, 275, 19), outline="#" + battery)
    draw.line((276, 15, 276, 17), fill="#" + battery)
    bitmap = BytesIO()
    image.save(bitmap, format="BMP")

    def viewport(x, y, w, h, font, color, tags):
        return f"%V({x},{y},{w},{h},{font})%Vf({color})\n{tags}\n"

    skin = (
        "%X(menu.bmp)\n%Fl(2,Magnetar-Data14.fnt)\n"
        + viewport(40, 9, 127, 16, 1, ink, "%s%?Lt<%Lt|Rockbox>")
        + viewport(171, 10, 44, 14, 2, ("803525" if style == "Grid" else "FFC39F"), "%ar%?mh<LOCK|>")
        + viewport(222, 10, 39, 14, 2, ink, "%ac%?cc<%cH:%cM|>")
        + viewport(277, 10, 37, 14, 2, battery, "%ar%?bp<+|>%bl%%")
        + "%Vi(-,14,40,292,166,1)\n"
        + viewport(15, 218, 44, 14, 2, accent, "%?mp<STOP|PLAY|PAUSE|SEEK|SEEK>")
        + viewport(67, 217, 237, 16, 1, ink, "%s%?mp<|%?it<%it|%fn>|%?it<%it|%fn>|%fn|%fn>")
    )
    settings = dict(line.split(": ", 1) for line in config.splitlines() if ": " in line and not line.startswith("#"))
    settings.update({
        "sbs": f"/.rockbox/wps/{leaf}.sbs",
        "wps": f"/.rockbox/wps/{leaf}.wps",
        "foreground color": ink,
        "background color": bg,
        "line selector start color": selector,
        "line selector end color": selector,
        "line selector text color": selected_text,
        "list separator height": "1",
        "list separator color": dim,
    })
    yield f".rockbox/themes/Magnetar {style}.cfg", "".join(f"{name}: {value}\n" for name, value in settings.items())
    yield f".rockbox/wps/{leaf}.sbs", skin
    yield f".rockbox/wps/{leaf}/menu.bmp", bitmap.getvalue()

    captions = {"Flow": ("AAB7CC", "B8A9FF"), "Grid": ("495D74", "52538B"), "Deck": ("B5C2C7", "A7D3CB")}
    muted, secondary = captions[style]
    colors = {
        COLORS["background"]: bg, COLORS["panel"]: chrome, COLORS["grid"]: dim,
        COLORS["text"]: ink, COLORS["muted"]: muted, COLORS["signal"]: accent,
        COLORS["orbit"]: secondary, "18243A": dim,
        COLORS["alert"]: "803525" if style == "Grid" else COLORS["alert"],
    }
    pattern = re.compile("|".join(colors))
    yield f".rockbox/wps/{leaf}.wps", pattern.sub(lambda m: colors[m[0]], playback)

    rgb = {ImageColor.getrgb("#" + src): ImageColor.getrgb("#" + dst) for src, dst in colors.items()}
    backdrop = Image.open(BytesIO(playback_bitmap)).convert("RGB")
    pixels = list(backdrop.getdata())
    converted = [rgb.get(pixel, pixel) for pixel in pixels]
    old_panel = ImageColor.getrgb("#" + COLORS["panel"])
    old_text = ImageColor.getrgb("#" + COLORS["text"])
    new_panel, new_text = rgb[old_panel], rgb[old_text]
    for y in range(8, 26):
        for x in range(36, 131):
            index = 320 * y + x
            amount = (pixels[index][0] - old_panel[0]) / (old_text[0] - old_panel[0])
            amount = min(1, max(0, amount))
            converted[index] = tuple(round(a + (b - a) * amount) for a, b in zip(new_panel, new_text))
    backdrop.putdata(converted)
    backdrop_data = BytesIO()
    backdrop.save(backdrop_data, format="BMP")
    yield f".rockbox/wps/{leaf}/playback.bmp", backdrop_data.getvalue()
    yield f".rockbox/wps/{leaf}/field.bmp", fallback
