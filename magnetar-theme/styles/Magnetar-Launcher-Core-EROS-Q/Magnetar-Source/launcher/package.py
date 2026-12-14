"""Package three independent Magnetar themes and their shared EROS Q launcher."""

import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile

from skins import TINTS, skin_files


HERE = Path(__file__).resolve().parent
COMMON = (
    ".rockbox/fonts/Magnetar-Data14.fnt",
    ".rockbox/fonts/Magnetar-UI16.fnt",
    "Magnetar-Font-Notices.txt",
    "Magnetar-Font-Licenses.txt",
)


def write_theme(target, style, config, common, playback, backdrop, fallback):
    with ZipFile(target, "x", compression=ZIP_DEFLATED) as package:
        for name, content in common.items():
            package.writestr(name, content)
        for name, content in skin_files(style, config, playback, backdrop, fallback):
            package.writestr(name, content)
        package.write(HERE / "README.md", "Magnetar-README.md")


def write_launcher(target, image, rockbox_source):
    with ZipFile(target, "x", compression=ZIP_DEFLATED) as package:
        package.writestr(".rockbox/rockbox.erosq", image)
        package.write(HERE / "README.md", "Magnetar-README.md")
        package.write(rockbox_source / "docs" / "COPYING", "Rockbox-COPYING.txt")
        for name in ("build.sh", "package.py", "pager.inc", "prepare.py", "README.md",
                     "posters.py", "scenes.inc", "skins.py"):
            package.write(HERE / name, f"Magnetar-Source/launcher/{name}")
        for name in ("DESIGN.md", "README.md", "build.py", "FONT-NOTICES.txt"):
            package.write(HERE.parent / name, f"Magnetar-Source/{name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("firmware", type=Path)
    parser.add_argument("rockbox_source", type=Path)
    parser.add_argument("base_theme_zip", type=Path)
    parser.add_argument("output_dir", type=Path)
    args = parser.parse_args()
    image = args.firmware.read_bytes()
    checksum = int.from_bytes(image[:4], "big")
    if image[4:8] != b"eros" or checksum != ((116 + sum(image[8:])) & 0xffffffff):
        raise ValueError("Invalid EROS Q Native firmware image")

    with ZipFile(args.base_theme_zip) as base_theme:
        config = base_theme.read(".rockbox/themes/Magnetar.cfg").decode("ascii")
        common = {name: base_theme.read(name) for name in COMMON}
        playback = base_theme.read(".rockbox/wps/Magnetar.wps").decode("ascii")
        backdrop = base_theme.read(".rockbox/wps/Magnetar/playback.bmp")
        fallback = base_theme.read(".rockbox/wps/Magnetar/field.bmp")
    args.output_dir.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=args.output_dir) as stage:
        folder = Path(stage)
        for style in TINTS:
            write_theme(folder / f"Magnetar-{style}-Theme-EROS-Q.zip", style, config, common,
                        playback, backdrop, fallback)
        write_launcher(folder / "Magnetar-Launcher-Core-EROS-Q.zip", image, args.rockbox_source)
        for target in folder.iterdir():
            target.replace(args.output_dir / target.name)


if __name__ == "__main__":
    main()
