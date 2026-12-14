"""Render the launcher's square illustrations as an RGB565 firmware header."""

from math import cos, exp, pi, sin
from PIL import Image, ImageDraw


SIZE = 64
PALETTES = (
    ((12, 30, 70), (48, 160, 249), (210, 244, 255)),   # Files
    ((34, 17, 71), (158, 91, 232), (239, 223, 255)),  # Database
    ((75, 14, 49), (235, 82, 104), (255, 223, 218)),  # Playback
    ((16, 43, 58), (44, 143, 151), (198, 252, 236)),  # Settings
    ((69, 39, 17), (230, 149, 60), (255, 236, 189)),  # Playlists
    ((26, 56, 26), (94, 170, 83), (228, 255, 208)),   # Plugins
    ((28, 38, 54), (109, 137, 175), (224, 240, 255)), # System
    ((70, 25, 46), (213, 94, 112), (255, 216, 211)),  # Shortcuts
)


def color_mix(first, second, amount):
    return tuple(round(a + (b - a) * amount) for a, b in zip(first, second))


def symbol(draw, index, ink):
    if index == 0:
        draw.polygon([(29, 49), (64, 49), (75, 62), (100, 62), (100, 99), (29, 99)], fill=ink)
        draw.line((29, 65, 100, 65), fill=(33, 102, 194), width=4)
    elif index == 1:
        for top in (35, 58, 81):
            draw.rounded_rectangle((30, top, 99, top + 15), radius=4, outline=ink, width=4)
            draw.rectangle((39, top + 6, 44, top + 10), fill=ink)
    elif index == 2:
        draw.polygon([(53, 37), (90, 65), (53, 92)], fill=ink)
    elif index == 3:
        for x, knob in ((42, 49), (64, 77), (86, 55)):
            draw.line((x, 34, x, 96), fill=ink, width=4)
            draw.rounded_rectangle((x - 6, knob - 5, x + 6, knob + 5), radius=2, fill=ink)
    elif index == 4:
        for row, width in enumerate((60, 52, 38, 31)):
            y = 40 + row * 15
            draw.line((32, y, 32 + width, y), fill=ink, width=5)
    elif index == 5:
        draw.rounded_rectangle((42, 47, 86, 78), radius=9, outline=ink, width=5)
        draw.line((53, 32, 53, 48), fill=ink, width=6)
        draw.line((75, 32, 75, 48), fill=ink, width=6)
        draw.line((64, 78, 64, 98), fill=ink, width=6)
    elif index == 6:
        draw.rectangle((41, 42, 87, 87), outline=ink, width=4)
        draw.rectangle((54, 55, 74, 74), fill=ink)
        for pin in (46, 58, 70, 82):
            draw.line((pin, 33, pin, 42), fill=ink, width=3)
            draw.line((pin, 87, pin, 96), fill=ink, width=3)
            draw.line((32, pin, 41, pin), fill=ink, width=3)
            draw.line((87, pin, 96, pin), fill=ink, width=3)
    else:
        draw.polygon([(70, 30), (44, 69), (62, 69), (54, 99), (87, 56), (67, 56)], fill=ink)


def illustration(index):
    shadow, light, ink = PALETTES[index]
    image = Image.new("RGB", (128, 128))
    pixels = image.load()
    for y in range(128):
        for x in range(128):
            u, v = x / 127, y / 127
            spot = exp(-3.2 * ((u - 0.71) ** 2 + (v - 0.24) ** 2))
            bands = sin(20 * u + 13 * v + index * pi / 3)
            grain = ((x * 153 + y * 397 + (x ^ y) * 193) % 101) / 100 - 0.5
            pixels[x, y] = color_mix(shadow, light, 0.12 + 0.76 * spot + 0.04 * bands + 0.035 * grain)

    draw = ImageDraw.Draw(image)
    accent = color_mix(shadow, ink, 0.68)
    if index == 2:
        for radius in (40, 47, 53, 59):
            draw.ellipse((64 - radius, 64 - radius, 64 + radius, 64 + radius), outline=accent)
    elif index in (1, 6):
        for pos in range(9, 125, 8):
            draw.line((pos, 7, pos, 121), fill=color_mix(shadow, light, 0.49))
            draw.line((7, pos, 121, pos), fill=color_mix(shadow, light, 0.49))
    else:
        for ring in range(5):
            points = []
            for step in range(100):
                t = step / 99 * 2 * pi
                cx = 65 + (26 + ring * 5) * cos(t) - (54 - ring * 4) * sin(t) * 0.48
                cy = 65 + (26 + ring * 5) * cos(t) * 0.42 + (54 - ring * 4) * sin(t)
                points.append((cx, cy))
            draw.line(points, fill=color_mix(shadow, light, 0.58 + ring * 0.055), width=1)
    symbol(draw, index, ink)
    for x, y, xs, ys in ((8, 12, 1, 0), (13, 116, 0, -1), (119, 108, -1, 0), (114, 11, 0, 1)):
        draw.line((x, y, x + 9 * xs, y + 9 * ys), fill=accent)
        draw.point((x + 12 * xs, y + 12 * ys), fill=ink)
    draw.line((1, 1, 126, 1), fill=color_mix(light, ink, 0.52))
    draw.line((1, 1, 1, 126), fill=color_mix(light, ink, 0.32))
    return image.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


def write_header(path):
    with path.open("w", encoding="ascii") as header:
        header.write(f"#define POSTER_SIZE {SIZE}\nstatic const fb_data poster_art[][POSTER_SIZE * POSTER_SIZE] = {{\n")
        for index in range(len(PALETTES)):
            pixels = [f"0x{((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3):04x}"
                      for r, g, b in illustration(index).getdata()]
            header.write("    {\n")
            for row in range(0, len(pixels), 16):
                header.write("        " + ", ".join(pixels[row:row + 16]) + ",\n")
            header.write("    },\n")
        header.write("};\n")
