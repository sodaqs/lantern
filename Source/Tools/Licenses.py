# Puts the licenses a release has to carry into one text file: Lantern's own, those of the code and fonts under Source/Lib, and those of
# the Wayland protocols its Linux build speaks. A library whose license is not found ends it with an error, and so the release.
#   python3 Source/Tools/Licenses.py <file to write>

import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parents[2]
names = {"Inter": "Inter, the interface's font", "Lucide": "Lucide, the icons", "plutosvg": "PlutoSVG", "plutovg": "PlutoVG", "stb": "stb_image and stb_image_write", "zstd": "Zstandard"}


def read(path):
    return path.read_text(encoding="utf-8").strip()


def comment(path):
    # The license written in a source file's comment, without the comment's own marks.
    for text in re.findall(r"/\*(.*?)\*/", path.read_text(encoding="utf-8"), re.S):
        if "Copyright" in text and "Permission is hereby granted" in text:
            return "\n".join(re.sub(r"^ \* ?", "", line).rstrip() for line in text.splitlines()).strip()
    sys.exit(f"Licenses.py: no license in {path}")


def library(folder):
    if (folder / "LICENSE").exists():
        return [read(folder / "LICENSE")]
    texts = sorted({comment(file) for file in folder.glob("*.h")})
    return texts or sys.exit(f"Licenses.py: no license in {folder}")


sections = [("Lantern", [read(root / "LICENSE")])]
for folder in sorted((root / "Source/Lib").iterdir(), key=lambda path: path.name.lower()):
    sections.append((names.get(folder.name, folder.name), library(folder)))
    if (folder / "FTL.TXT").exists():
        credit = "Portions of this software are copyright © 2014 The FreeType Project (www.freetype.org). All rights reserved."
        sections.append(("FreeType, the rasterizer and the stroker in PlutoVG", [credit, read(folder / "FTL.TXT")]))
protocols = sorted((root / "Source/Linux/Protocols").glob("*.generated.c"))
sections.append(("Wayland protocols, in the Linux build", [comment(file) for file in protocols]))

line = "=" * 80
text = "\n\n".join(f"{line}\n{title}\n{line}\n\n" + "\n\n".join(texts) for title, texts in sections)
pathlib.Path(sys.argv[1]).write_text(text + "\n", encoding="utf-8")
