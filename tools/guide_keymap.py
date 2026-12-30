"""ビルドガイドの出荷時のキーマップの絵（いちばん新しい版の docs/img/keymap-*.svg）を出す。"""

from __future__ import annotations

import re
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


KEYMAP = guide_site.ROOT / "config" / "aun44.keymap"
KEYMAP_MAIN = guide_site.ROOT / "boards" / "shields" / "aun44" / "aun44_right_main.overlay"
"""nice!view なしの右。 キーマップより先に読まれ、マクロで右の内側のキーだけ差し替える。"""
DEFINE = re.compile(r"^#define (\w+) (&.+)$", re.M)
BINDING = re.compile(r"&\w+(?:\s+(?!&)[A-Z0-9_()]+)*")
ROW = 6
"""1 行の片側のキー。 3 行目だけ、右の内側に配列で動くキーが 1 つ挟まる。"""
LEFT_THUMB = 5

LETTERS = {f"&kp {c}": c for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ"}
DIGITS = {f"&kp N{d}": str(d) for d in range(10)}
LABELS = {
    **LETTERS,
    **DIGITS,
    "&trans": TRANS,
    "&kp TAB": "Tab",
    "&kp LCTRL": "Ctrl",
    "&kp LSHFT": "Shift",
    "&kp RSHFT": "Shift",
    "&kp LALT": "Alt",
    "&kp LGUI": "⌘",
    "&kp ESC": "Esc",
    "&kp SPACE": "Space",
    "&kp BSPC": "BS",
    "&kp RET": "Enter",
    "&kp DEL": "Delete",
    "&kp SQT": "'",
    "&kp SEMI": ";",
    "&kp MINUS": "-",
    "&kp COMMA": ",",
    "&kp DOT": ".",
    "&kp FSLH": "/",
    "&kp EQUAL": "=",
    "&kp EXCL": "!",
    "&kp AT": "@",
    "&kp HASH": "#",
    "&kp DLLR": "$",
    "&kp PRCNT": "%",
    "&kp COLON": ":",
    "&kp PLUS": "+",
    "&kp LPAR": "(",
    "&kp RPAR": ")",
    "&kp LBKT": "[",
    "&kp RBKT": "]",
    "&kp BSLH": "\\",
    "&kp GRAVE": "`",
    "&kp LEFT": "←",
    "&kp DOWN": "↓",
    "&kp UP": "↑",
    "&kp RIGHT": "→",
    "&kp LG(SPACE)": "Spotlight",
    "&mo NUM": "NUM",
    "&mo SYS": "SYS",
    "&mo SCROLL": "スクロール",
    "&gesture_lt GESTURE ESC": "Esc\n長押し",
    "&bt BT_CLR": "接続を\n消す",
    "&bt BT_CLR_ALL": "全部\n消す",
    **{f"&bt BT_SEL {n}": f"接続 {n + 1}" for n in range(5)},
    "&out OUT_TOG": "USB⇄BT",
    "&out OUT_USB": "USB",
    "&out OUT_BLE": "BT",
    "&bat_led": "電池\n残量",
    "&tog TUNE": "ボールの\n速さ",
    "&bootloader": "書き込み",
    "&sys_reset": "再起動",
    "&bt_reset": "接続\nリセット",
    "&soft_off": "電源\nオフ",
    "&mkp LCLK": "左\nクリック",
    "&mkp RCLK": "右\nクリック",
    "&mkp MCLK": "中\nクリック",
    "&kp LG(LS(N4))": "スクショ\nファイル",
    "&kp LG(LC(LS(N4)))": "スクショ\nコピー",
    "&kp LG(LS(N5))": "スクショ\nメニュー",
    "&kp LG(A)": "全選択",
    "&kp LG(Z)": "取り消し",
    "&kp LG(X)": "切り取り",
    "&kp LG(C)": "コピー",
    "&kp LG(V)": "貼り付け",
}
"""キーマップの割り当て → 絵の字。 無い割り当てを足したら、ここに足すまで絵が出せない。"""


@dataclass(frozen=True)
class Layer:
    name: str
    left: tuple[tuple[str, ...], ...]
    right: tuple[tuple[str, ...], ...]
    left_thumb: tuple[str, ...]
    right_thumb: tuple[str, ...]
    shift: str
    shift_main: str
    """nice!view なしのときの同じキー（点線）。"""
    knob: str
    hold: frozenset[str] = frozenset()


def bindings(name: str, *, main: bool = False) -> list[str]:
    """そのレイヤーの割り当て（並びの順）。 `main` なら nice!view なしの右のマクロで読む。"""
    text = KEYMAP.read_text(encoding="utf-8")
    macros = dict(DEFINE.findall(text))
    if main:
        macros |= dict(DEFINE.findall(KEYMAP_MAIN.read_text(encoding="utf-8")))
    body = re.search(rf"{name}_layer \{{.*?bindings = <(.*?)>;", text, re.S)
    if body is None:
        msg = f"{name}_layer が無い"
        raise ValueError(msg)
    expanded = re.sub(
        r"\b[A-Z_]+\b(?=\s)", lambda m: macros.get(m.group(0), m.group(0)), body.group(1)
    )
    return [" ".join(b.split()) for b in BINDING.findall(expanded)]


def _labels(
    name: str, below: tuple[str, ...], hold: frozenset[str], *, main: bool = False
) -> list[str]:
    """字の並び。 透過は、下のレイヤーで押さえているキー（`hold`）ならその字を出す。"""
    out = [LABELS[b] for b in bindings(name, main=main)]
    for lower in below:
        under = [LABELS[b] for b in bindings(lower, main=main)]
        out = [u if s == TRANS and u in hold else s for s, u in zip(out, under, strict=True)]
    return out


def layer(name: str, knob: str, hold: frozenset[str], below: tuple[str, ...] = ()) -> Layer:
    s = _labels(name, below, hold)
    row3 = 2 * ROW + 2 * ROW
    rows = [s[0:ROW], s[ROW : 2 * ROW], s[2 * ROW : 3 * ROW], s[3 * ROW : 4 * ROW]]
    third = s[row3 : row3 + 2 * ROW + 1]
    thumbs = s[row3 + 2 * ROW + 1 :]
    shift_main = _labels(name, below, hold, main=True)[row3 + ROW]
    return Layer(
        name,
        (tuple(rows[0]), tuple(rows[2]), tuple(third[:ROW])),
        (tuple(rows[1]), tuple(rows[3]), tuple(third[ROW + 1 :])),
        tuple(thumbs[:LEFT_THUMB]),
        tuple(thumbs[LEFT_THUMB:]),
        third[ROW],
        shift_main,
        knob,
        hold,
    )


LAYERS = (
    layer("base", "音量", frozenset({"NUM"})),
    layer("num", "ページ", frozenset({"NUM", "SYS"}), ("base",)),
    layer("sys", "明るさ", frozenset({"NUM", "SYS"}), ("num", "base")),
    layer("mouse", "音量", frozenset({"スクロール"})),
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
    parts.append(_key(*at(rx, *SHIFT_MAIN), layer.shift_main, hold=layer.hold, dashed=True))
    parts.append(_circle(at(rx, BALL_COL, BALL_ROW), BALL_D, "ボール", fill=COLOR_BALL))
    parts.append(_circle(at(lx, KNOB_COL, KNOB_ROW), KNOB_D, layer.knob, fill=COLOR_KEY))
    title = (
        f'<text x="{lx}" y="{TITLE_H / 2}" font-size="{FONT_SIZE + 2}" fill="{COLOR_TEXT}" '
        f'dominant-baseline="central">左</text>'
        f'<text x="{rx}" y="{TITLE_H / 2}" font-size="{FONT_SIZE + 2}" fill="{COLOR_TEXT}" '
        f'dominant-baseline="central">右（点線：nice!view なしのときの位置）</text>'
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
