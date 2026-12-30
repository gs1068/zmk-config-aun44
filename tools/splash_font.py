"""起動の演出の字（src/splash_font.c）と画面の札の字（src/status_font.c）をフォントから書き出す。"""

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
LVGL_OUT = ROOT / "src" / "status_font.c"
LVGL_CHARS = "あ↔↕許可待ち返事"
"""ラテン文字と数字は fallback の Montserrat 12 で描く。"""
"""画面の札（status_ime.c・status_tune.c）の字。 LVGL の字として描く（絵にすると実機で落ちた）。"""
LVGL_SIZE = 13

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


def packed(g: Glyph) -> bytes:
    """LVGL の 1 ビットの字は行の切れ目を詰めて並べる（lv_font_conv と同じ）。"""
    bits = [
        (row[x // BITS_PER_BYTE] >> (7 - x % BITS_PER_BYTE)) & 1
        for row in g.rows
        for x in range(g.width)
    ]
    bits += [0] * (-len(bits) % BITS_PER_BYTE)
    return bytes(
        int("".join(map(str, bits[i : i + BITS_PER_BYTE])), 2)
        for i in range(0, len(bits), BITS_PER_BYTE)
    )


def emit_lvgl(path: Path) -> str:
    font = ImageFont.truetype(str(path), LVGL_SIZE)
    ascent, _ = font.getmetrics()
    glyphs = [render(font, c) for c in sorted(LVGL_CHARS)]
    # 行の高さは字の上端から下端まで。 フォントの行間のままだと札が下の区切り線にかかる
    top = min(g.top for g in glyphs)
    line_height = max(g.top + g.height for g in glyphs) - top
    base_line = line_height - (ascent - top)
    bitmap: list[str] = []
    dscs = ["    {0},"]
    index = 0
    for g in glyphs:
        data = packed(g)
        bitmap.extend(f"0x{b:02x}," for b in data)
        ofs_y = ascent - g.top - g.height
        dscs.append(
            f"    {{.bitmap_index = {index}, .adv_w = {g.advance * 16}, .box_w = {g.width},"
            f" .box_h = {g.height}, .ofs_x = {g.left}, .ofs_y = {ofs_y}}},"
        )
        index += len(data)
    first = glyphs[0].code
    offsets = ", ".join(str(g.code - first) for g in glyphs)
    return (
        "/*\n"
        " * 画面の札の字（tools/splash_font.py が書き出す。 手で直さない）。\n"
        " * Noto Sans JP（SIL OFL 1.1）の字を 1 ビットにしたもの。\n"
        " */\n\n"
        "#include <lvgl.h>\n\n"
        f"static const uint8_t bitmap[] = {{{' '.join(bitmap)}}};\n\n"
        "static const lv_font_fmt_txt_glyph_dsc_t glyphs[] = {\n" + "\n".join(dscs) + "\n};\n\n"
        f"static const uint16_t codes[] = {{{offsets}}};\n\n"
        "static const lv_font_fmt_txt_cmap_t cmaps[] = {{\n"
        f"    .range_start = 0x{first:04x},\n"
        f"    .range_length = {glyphs[-1].code - first + 1},\n"
        "    .glyph_id_start = 1,\n"
        "    .unicode_list = codes,\n"
        f"    .list_length = {len(glyphs)},\n"
        "    .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY,\n"
        "}};\n\n"
        "static const lv_font_fmt_txt_dsc_t dsc = {\n"
        "    .glyph_bitmap = bitmap,\n"
        "    .glyph_dsc = glyphs,\n"
        "    .cmaps = cmaps,\n"
        "    .cmap_num = 1,\n"
        "    .bpp = 1,\n"
        "};\n\n"
        "const lv_font_t status_font_kana = {\n"
        "    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,\n"
        "    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,\n"
        f"    .line_height = {line_height},\n"
        f"    .base_line = {base_line},\n"
        "    .dsc = &dsc,\n"
        "    .fallback = &lv_font_montserrat_12,\n"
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
    LVGL_OUT.write_text(emit_lvgl(noto), encoding="utf-8")
    subprocess.run(["clang-format", "-i", str(OUT), str(LVGL_OUT)], check=True)


if __name__ == "__main__":
    main()
