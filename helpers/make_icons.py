from pathlib import Path
from PIL import Image

# Project layout:
#   helpers/make_icons.py   (this file)
#   image/                  (source PNGs)
#   icons.h                 (generated output, written to project root)
ROOT = Path(__file__).resolve().parent.parent
IMAGE_DIR = ROOT / "image"
OUTPUT = ROOT / "main" / "gui" / "icons.h"


ICON_W, ICON_H = 120, 180


def convert(path: Path, name: str) -> str:
    img = Image.open(path).convert("L").resize((ICON_W, ICON_H))
    raw = img.tobytes()   # one byte per pixel, 0-255, row by row
    row_bytes = (ICON_W + 7) // 8
    data = []
    for y in range(ICON_H):
        for bx in range(row_bytes):
            byte = 0
            for bit in range(8):
                x = bx * 8 + bit
                on = x < ICON_W and raw[y * ICON_W + x] > 127
                byte = (byte << 1) | (1 if on else 0)
            data.append(byte)

    lines = []
    for i in range(0, len(data), 12):
        chunk = ", ".join(f"0x{b:02X}" for b in data[i:i + 12])
        lines.append(f"  {chunk},")
    return f"const uint8_t {name}[] PROGMEM = {{\n" + "\n".join(lines) + "\n};\n\n"


def main():
    with OUTPUT.open("w") as f:
        f.write("#pragma once\n#include <pgmspace.h>\n\n")
        f.write(convert(IMAGE_DIR / "desk_lamp_315x560.png", "desk_lamp_bits"))
        f.write(convert(IMAGE_DIR / "floor_lamp_315x560.png", "floor_lamp_bits"))
    print(f"Wrote {OUTPUT}")


if __name__ == "__main__":
    main()