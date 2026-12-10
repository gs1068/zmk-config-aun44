"""ビルドガイドの出荷時のキーマップの絵（いちばん新しい版の docs/img/keymap-*.svg）を出す。"""

from __future__ import annotations

from dataclasses import dataclass

import guide_site

OUT = guide_site.latest().images

U = 52.0
CAP = U - 6
GAP = U * 1.6
MARGIN = 14.0
TITLE_H = 34.0
ROWS = 4
COLS = 7
FONT = "Hiragino Sans, Hiragino Kaku Gothic ProN, Meiryo, sans-serif"
FONT_SIZE = 13
SMALL_SIZE = 10
SMALL_LEN = 6
LINE_H = 13

BALL_COL = 2.5
BALL_ROW = 3.19
BALL_D = 19 / 17
KNOB_COL = 6.06
KNOB_ROW = 1.45
KNOB_D = 16 / 17

TRANS = "·"

COLOR_KEY = "#ffffff"
COLOR_TRANS = "#eeeeee"
COLOR_HOLD = "#ffe08a"
COLOR_STROKE = "#555555"
COLOR_TEXT = "#222222"
COLOR_FAINT = "#999999"
COLOR_BALL = "#c9d7f0"


@dataclass(frozen=True)
class Layer:
    name: str
    left: tuple[tuple[str, ...], ...]
    right: tuple[tuple[str, ...], ...]
    left_thumb: tuple[str, ...]
    right_thumb: tuple[str, ...]
    shift: str
    knob: str
    hold: frozenset[str] = frozenset()


# config/aun44.keymap を変えたら、ここも直して出し直す
LAYERS = (
    Layer(
        "base",
        (
            ("Tab", "Q", "W", "E", "R", "T"),
            ("Ctrl", "A", "S", "D", "F", "G"),
            ("Shift", "Z", "X", "C", "V", "B"),
        ),
        (
            ("Y", "U", "I", "O", "P", "'"),
            ("H", "J", "K", "L", ";", "-"),
            ("N", "M", ",", ".", "/", "="),
        ),
        ("Alt", "⌘", "Esc", "Space", "NUM"),
        ("BS", "Enter"),
        "Shift",
        "音量",
        frozenset({"NUM"}),
    ),
    Layer(
        "num",
        (
            ("Spotlight", "1", "2", "3", "4", "5"),
            (TRANS, "!", "@", "#", "$", "%"),
            (TRANS, "-", "/", ":", "+", "="),
        ),
        (
            ("6", "7", "8", "9", "0", "SYS"),
            ("←", "↓", "↑", "→", "[", "]"),
            ("(", ")", TRANS, TRANS, "\\", "`"),
        ),
        (TRANS, TRANS, TRANS, TRANS, "NUM"),
        ("Delete", TRANS),
        TRANS,
        "ページ",
        frozenset({"NUM", "SYS"}),
    ),
    Layer(
        "sys",
        (
            ("接続を\n消す", "接続 1", "接続 2", "接続 3", "接続 4", "接続 5"),
            ("USB⇄BT", "USB", "BT", "電池\n残量", TRANS, TRANS),
            ("書き込み", "再起動", "接続\nリセット", TRANS, TRANS, "電源\nオフ"),
        ),
        (
            ("全部\n消す", TRANS, TRANS, TRANS, TRANS, "SYS"),
            (TRANS,) * 6,
            (TRANS, TRANS, TRANS, TRANS, "再起動", "書き込み"),
        ),
        (TRANS, TRANS, TRANS, TRANS, "NUM"),
        (TRANS, TRANS),
        TRANS,
        "明るさ",
        frozenset({"NUM", "SYS"}),
    ),
    Layer(
        "mouse",
        (
            (
                TRANS,
                "スクショ\nファイル",
                "スクショ\nコピー",
                "中\nクリック",
                "スクショ\nメニュー",
                TRANS,
            ),
            (TRANS, TRANS, "右\nクリック", "スクロール", "左\nクリック", "全選択"),
            (TRANS, "取り消し", "切り取り", "コピー", "貼り付け", "やり直し"),
        ),
        ((TRANS,) * 6, (TRANS,) * 6, (TRANS,) * 6),
        (TRANS,) * 5,
        (TRANS, TRANS),
        TRANS,
        "音量",
        frozenset({"スクロール"}),
    ),
)

LEFT_THUMB_COLS = (2, 3, 4, 5, 6)
RIGHT_THUMB_COLS = (0, 1)
RIGHT_MAIN_FIRST = 1
SHIFT_NICEVIEW = (0, 2)
SHIFT_MAIN = (4, 3)


def _width(s: str) -> int:
    return sum(1 if c.isascii() else 2 for c in s)


def _key(x: float, y: float, label: str, *, hold: frozenset[str], dashed: bool = False) -> str:
    fill = COLOR_HOLD if label in hold else (COLOR_TRANS if label == TRANS else COLOR_KEY)
    dash = ' stroke-dasharray="4,3"' if dashed else ""
    color = COLOR_FAINT if dashed or label == TRANS else COLOR_TEXT
    lines = label.split("\n")
    size = SMALL_SIZE if max(_width(s) for s in lines) > SMALL_LEN else FONT_SIZE
    cx, cy = x + CAP / 2, y + CAP / 2 - (len(lines) - 1) * LINE_H / 2
    text = "".join(
        f'<text x="{cx:.1f}" y="{cy + i * LINE_H:.1f}" font-size="{size}" fill="{color}" '
        f'text-anchor="middle" dominant-baseline="central">{s}</text>'
        for i, s in enumerate(lines)
    )
    return (
        f'<rect x="{x:.1f}" y="{y:.1f}" width="{CAP}" height="{CAP}" rx="6" '
        f'fill="{"none" if dashed else fill}" stroke="{COLOR_STROKE}"{dash}/>' + text
    )


def _circle(center: tuple[float, float], d: float, label: str, *, fill: str) -> str:
    cx, cy = center[0] + CAP / 2, center[1] + CAP / 2
    return (
        f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{d * U / 2:.1f}" '
        f'fill="{fill}" stroke="{COLOR_STROKE}"/>'
        f'<text x="{cx:.1f}" y="{cy:.1f}" font-size="{FONT_SIZE}" fill="{COLOR_TEXT}" '
        f'text-anchor="middle" dominant-baseline="central">{label}</text>'
    )


def at(ox: float, col: float, row: float) -> tuple[float, float]:
    return ox + col * U, TITLE_H + row * U


def render(layer: Layer) -> str:
    lx, rx = MARGIN, MARGIN + COLS * U + GAP
    parts: list[str] = []
    for r, row in enumerate(layer.left):
        parts += [_key(*at(lx, c, r), s, hold=layer.hold) for c, s in enumerate(row)]
    parts += [
        _key(*at(lx, c, ROWS - 1), s, hold=layer.hold)
        for c, s in zip(LEFT_THUMB_COLS, layer.left_thumb, strict=True)
    ]
    for r, row in enumerate(layer.right):
        parts += [
            _key(*at(rx, RIGHT_MAIN_FIRST + c, r), s, hold=layer.hold) for c, s in enumerate(row)
        ]
    parts += [
        _key(*at(rx, c, ROWS - 1), s, hold=layer.hold)
        for c, s in zip(RIGHT_THUMB_COLS, layer.right_thumb, strict=True)
    ]
    parts.append(_key(*at(rx, *SHIFT_NICEVIEW), layer.shift, hold=layer.hold))
    parts.append(_key(*at(rx, *SHIFT_MAIN), layer.shift, hold=layer.hold, dashed=True))
    parts.append(_circle(at(rx, BALL_COL, BALL_ROW), BALL_D, "ボール", fill=COLOR_BALL))
    parts.append(_circle(at(lx, KNOB_COL, KNOB_ROW), KNOB_D, layer.knob, fill=COLOR_KEY))
    title = (
        f'<text x="{lx}" y="{TITLE_H / 2}" font-size="{FONT_SIZE + 2}" fill="{COLOR_TEXT}" '
        f'dominant-baseline="central">左</text>'
        f'<text x="{rx}" y="{TITLE_H / 2}" font-size="{FONT_SIZE + 2}" fill="{COLOR_TEXT}" '
        f'dominant-baseline="central">右（点線：nice!view なしのときの Shift の位置）</text>'
    )
    width = rx + COLS * U + MARGIN
    height = TITLE_H + ROWS * U + U * (BALL_ROW - (ROWS - 1)) + MARGIN
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width:.0f} {height:.0f}" '
        f'font-family="{FONT}"><rect width="100%" height="100%" fill="#ffffff"/>'
        + title
        + "".join(parts)
        + "</svg>\n"
    )


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for layer in LAYERS:
        (OUT / f"keymap-{layer.name}.svg").write_text(render(layer), encoding="utf-8")


if __name__ == "__main__":
    main()
