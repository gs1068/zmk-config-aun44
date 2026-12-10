"""確認のページ（ガイドの check-tool/）が読むキーの並びを書き出す（task check:layout）。

キーの並びは boards/shields/aun44/aun44.dtsi の配列（nice!view あり・なし）、
キーに書く文字は確認用のキーマップ（config/aun44_keytest.keymap）から読む。
"""

from __future__ import annotations

import json
import re
from pathlib import Path

import guide_site

ROOT = Path(__file__).resolve().parents[1]
DTSI = ROOT / "boards" / "shields" / "aun44" / "aun44.dtsi"
LAYOUTS = {"niceview": "aun44_layout", "main": "aun44_main_layout"}
KEY = re.compile(r"key_physical_attrs\s+(\d+)\s+(\d+)\s+(-?\d+)\s+(-?\d+)")
KEYMAP = ROOT / "config" / "aun44_keytest.keymap"
BINDING = re.compile(r"&(\w+)((?:\s+[A-Z0-9_()]+)*)")
SHORT = {
    "LCTRL": "Ctrl", "LSHFT": "Shift", "RSHFT": "Shift", "LALT": "Alt", "LGUI": "Cmd",
    "SPACE": "Space", "BSPC": "BS", "RET": "Enter", "TAB": "Tab", "ESC": "Esc", "SQT": "'",
    "SEMI": ";", "MINUS": "-", "COMMA": ",", "DOT": ".", "FSLH": "/", "EQUAL": "=",
    "LBKT": "[", "RBKT": "]", "BSLH": "\\", "N0": "0", "N1": "1", "N2": "2", "N3": "3", "N4": "4",
    "N5": "5", "N6": "6", "N7": "7", "N8": "8", "N9": "9",
}  # fmt: skip


def layouts() -> dict[str, list[list[int]]]:
    text = DTSI.read_text(encoding="utf-8")
    out = {}
    for name, label in LAYOUTS.items():
        start = text.index(f"{label}:")
        body = text[start : text.index(";", text.index("keys", start))]
        out[name] = [[int(v) for v in m.groups()] for m in KEY.finditer(body)]
    return out


def legends() -> list[str]:
    """確認用のキーマップで各キーが打つ文字（キーを探す目印）。"""
    text = KEYMAP.read_text(encoding="utf-8")
    start = text.index("bindings")
    body = text[text.index("<", start) + 1 : text.index(">;", start)]
    out = []
    for name, args in BINDING.findall(body):
        arg = args.split()[0] if args.split() else name
        out.append(SHORT.get(arg, arg))
    return out


OUT = guide_site.latest().docs / "check-tool" / "layout.json"
"""配列は今の版のもの。 書き出すのはいちばん新しい版のガイドだけで、前の版は配ったときのまま。"""


def text() -> str:
    """書き出す中身。"""
    return json.dumps({"layouts": layouts(), "legends": legends()}, ensure_ascii=False) + "\n"


def main() -> None:
    OUT.write_text(text(), encoding="utf-8")
    print(f"  {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
