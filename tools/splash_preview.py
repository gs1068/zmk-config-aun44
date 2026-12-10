"""起動の演出（src/splash*.c）を PC の C コンパイラで組んで動かし、演出ごとの GIF にする。"""

from __future__ import annotations

import subprocess
import tempfile
from pathlib import Path

import splash_font
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "src"
OUT = ROOT / "docs" / "img"
SOURCES = ["splash.c", "splash_canvas.c", "splash_font.c", "splash_motion.c", "splash_reveal.c",
           "splash_jackpot.c", "splash_pair.c"]  # fmt: skip
NAMES = ["ball", "breakout", "slot", "particles", "keys", "glitch", "jackpot", "part", "meet",
         "rest"]  # fmt: skip
"""src/splash.h の enum splash_opening の並び。"""

VERSION = "v0.1.0"
WIDTH, HEIGHT = 160, 68
STRIDE = WIDTH // 8
FRAME_MS = 40
"""src/splash.h の SPLASH_FRAME_MS と同じ。"""
LAST_FRAME_MS = 1500
SCALE = 4
BORDER = 16
INK = (34, 36, 40)
PAPER = (196, 200, 190)
BEZEL = (20, 20, 22)

SLEEP_LINES = (("SLEEP", 24, -8), ("press any key", 12, 18))
"""src/status_screen.c の create_sleep と同じ（字・大きさ・中央からのずれ）。"""


def build(workdir: Path) -> Path:
    exe = workdir / "splash_preview"
    flags = ["-O2", "-std=c11", "-Wall", "-Wextra", "-Werror", f"-I{SRC}"]
    sources = [ROOT / "tools" / "splash_preview.c", *(SRC / s for s in SOURCES)]
    cmd = ["cc", *flags, "-o", str(exe), *map(str, sources), "-lm"]
    subprocess.run(cmd, check=True)
    return exe


def frames(exe: Path, opening: int) -> list[Image.Image]:
    raw = subprocess.run([str(exe), str(opening), VERSION], capture_output=True, check=True).stdout
    size = HEIGHT * STRIDE
    out = []
    for start in range(0, len(raw), size):
        chunk = raw[start : start + size]
        panel = Image.new("RGB", (WIDTH, HEIGHT), PAPER)
        pixels = panel.load()
        assert pixels is not None
        for y in range(HEIGHT):
            for x in range(WIDTH):
                if chunk[y * STRIDE + x // 8] >> (x % 8) & 1:
                    pixels[x, y] = INK
        out.append(framed(panel))
    return out


def framed(panel: Image.Image) -> Image.Image:
    out = Image.new("RGB", (WIDTH * SCALE + 2 * BORDER, HEIGHT * SCALE + 2 * BORDER), BEZEL)
    out.paste(panel.resize((WIDTH * SCALE, HEIGHT * SCALE), Image.Resampling.NEAREST),
              (BORDER, BORDER))  # fmt: skip
    return out


def sleep_screen() -> Image.Image:
    """寝たときの画面（重ねていないとき）。 LVGL の字を同じしきい値で白黒にする。"""
    ttf = splash_font.fetch(splash_font.MONTSERRAT_URL, splash_font.MONTSERRAT_SHA256)
    gray = Image.new("L", (WIDTH, HEIGHT), 0)
    draw = ImageDraw.Draw(gray)
    for text, size, dy in SLEEP_LINES:
        draw.text((WIDTH / 2, HEIGHT / 2 + dy), text, fill=255, anchor="mm",
                  font=ImageFont.truetype(str(ttf), size))  # fmt: skip
    ink = gray.point(lambda v: 255 if v >= splash_font.INK_THRESHOLD else 0)
    panel = Image.new("RGB", (WIDTH, HEIGHT), PAPER)
    panel.paste(INK, mask=ink)
    return framed(panel)


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        exe = build(Path(tmp))
        for opening, name in enumerate(NAMES):
            images = frames(exe, opening)
            durations = [FRAME_MS] * len(images)
            durations[-1] = LAST_FRAME_MS
            path = OUT / f"splash-{name}.gif"
            images[0].save(path, save_all=True, append_images=images[1:], duration=durations,
                           loop=0, optimize=True)  # fmt: skip
            print(path.relative_to(ROOT), len(images))
    path = OUT / "screen-sleep.png"
    sleep_screen().save(path)
    print(path.relative_to(ROOT))


if __name__ == "__main__":
    main()
