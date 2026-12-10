"""起動の演出（src/splash*.c）が使う字の点の並びを、フォントから src/splash_font.c に書き出す。"""

from __future__ import annotations

import hashlib
import subprocess
import urllib.request
from dataclasses import dataclass
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "build" / "fonts"
OUT = ROOT / "src" / "splash_font.c"

MONTSERRAT_URL = (
    "https://raw.githubusercontent.com/JulietaUla/Montserrat/"
    "555facfb2a18c72c3c0380f0d9c0f060453a9058/fonts/ttf/Montserrat-Medium.ttf"
)
MONTSERRAT_SHA256 = "dae47428bb041f9716604e0e07b5b0c8585b3bdd8183362f75c69fe7bb3cfaf4"
NOTO_URL = (
    "https://raw.githubusercontent.com/notofonts/noto-cjk/"
    "f8d157532fbfaeda587e826d4cd5b21a49186f7c/Sans/SubsetOTF/JP/NotoSansJP-Bold.otf"
)
NOTO_SHA256 = "1b0edfb500b73a4fa8a4fcaae1bbbd403994e08e73e3e0da37e70d3853f42c5f"

INK_THRESHOLD = 96
"""画面の LVGL の字と同じ太さになる値（Kconfig の AUN44_STATUS_SCREEN_I1_THRESHOLD）。"""

ASCII = "".join(chr(code) for code in range(0x20, 0x7F))
BITS_PER_BYTE = 8


@dataclass(frozen=True)
class Table:
    name: str
    path: Path
    size: int
    chars: str


@dataclass(frozen=True)
class Glyph:
    code: int
    left: int
    top: int
    width: int
    height: int
    advance: int
    rows: list[bytes]


def fetch(url: str, sha256: str) -> Path:
    path = CACHE / url.rsplit("/", 1)[1]
    if not path.exists():
        CACHE.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(url) as response:
            path.write_bytes(response.read())
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest != sha256:
        msg = f"{path.name} のハッシュが違う: {digest}"
        raise SystemExit(msg)
    return path


def render(font: ImageFont.FreeTypeFont, char: str) -> Glyph:
    left, top, right, bottom = (int(v) for v in font.getbbox(char, anchor="la"))
    advance = round(font.getlength(char))
    width, height = right - left, bottom - top
    if width <= 0 or height <= 0:
        return Glyph(ord(char), 0, 0, 0, 0, advance, [])
    image = Image.new("L", (width, height), 0)
    ImageDraw.Draw(image).text((-left, -top), char, font=font, fill=255, anchor="la")
    stride = (width + BITS_PER_BYTE - 1) // BITS_PER_BYTE
    rows = []
    for y in range(height):
        row = bytearray(stride)
        for x in range(width):
            if image.getpixel((x, y)) > INK_THRESHOLD:  # type: ignore[operator]
                row[x // BITS_PER_BYTE] |= 0x80 >> (x % BITS_PER_BYTE)
        rows.append(bytes(row))
    return Glyph(ord(char), left, top, width, height, advance, rows)


def emit(table: Table) -> str:
    font = ImageFont.truetype(str(table.path), table.size)
    glyphs = [render(font, char) for char in sorted(set(table.chars))]
    ascent, descent = font.getmetrics()
    data: list[str] = []
    entries: list[str] = []
    offset = 0
    for g in glyphs:
        fields = (g.left, g.top, g.width, g.height, g.advance, offset)
        entries.append(f"    {{0x{g.code:04x}, {', '.join(map(str, fields))}}},")
        flat = b"".join(g.rows)
        data.extend(f"0x{byte:02x}," for byte in flat)
        offset += len(flat)
    body = " ".join(data) if data else "0"
    return (
        f"static const uint8_t {table.name}_bits[] = {{{body}}};\n\n"
        f"static const struct splash_glyph {table.name}_glyphs[] = {{\n"
        + "\n".join(entries)
        + "\n};\n\n"
        f"const struct splash_font splash_font_{table.name} = {{\n"
        f"    .glyphs = {table.name}_glyphs,\n"
        f"    .count = {len(glyphs)},\n"
        f"    .bits = {table.name}_bits,\n"
        f"    .line_height = {ascent + descent},\n"
        "};\n"
    )


def main() -> None:
    montserrat = fetch(MONTSERRAT_URL, MONTSERRAT_SHA256)
    noto = fetch(NOTO_URL, NOTO_SHA256)
    tables = [
        Table("big", montserrat, 24, "aun4*#%&@?"),
        Table("small", montserrat, 12, ASCII),
        Table("tiny", montserrat, 10, ASCII),
        Table("kanji", noto, 30, "阿吽"),
    ]
    head = (
        "/*\n"
        " * 起動の演出の字（tools/splash_font.py が書き出す。 手で直さない）。\n"
        " * Montserrat（SIL OFL 1.1）と Noto Sans JP（SIL OFL 1.1）の字を 1 ビットにしたもの。\n"
        " */\n\n"
        '#include "splash_font.h"\n\n'
    )
    OUT.write_text(head + "\n".join(emit(t) for t in tables), encoding="utf-8")
    subprocess.run(["clang-format", "-i", str(OUT)], check=True)


if __name__ == "__main__":
    main()
