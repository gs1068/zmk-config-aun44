"""キーマップと右の overlay の規則。"""

from __future__ import annotations

import re

import pytest
from conftest import DTSI, KEYMAP, POSITIONS, RIGHT_OVERLAY, code, defines, read

LAYER = re.compile(r'display-name\s*=\s*"([^"]+)";\s*bindings\s*=')
"""動作（`&bat_led`）にも display-name があるので bindings で見分ける。"""
KEY_POSITIONS = re.compile(r"key-positions\s*=\s*<([^>]*)>")
PHYSICAL_KEY = re.compile(r"&key_physical_attrs\b")
PHYSICAL_LAYOUT = re.compile(r'compatible = "zmk,physical-layout";(.*?)\n\s*;', re.S)
RSR = re.compile(r"(\w+):\s*\w+\s*\{[^}]*?behavior-runtime-sensor-rotate[^}]*\}", re.S)
CW = re.compile(r"cw-binding\s*=\s*<([^>]*)>")
CCW = re.compile(r"ccw-binding\s*=\s*<([^>]*)>")
LAYER_PROPS = re.compile(r"(temp-layer|active-layers|mouse-layer|scroll-layer)\s*=\s*<([^>]*)>")

UP_WORDS = ("UP", "NEXT", "INC")
DOWN_WORDS = ("DN", "DOWN", "PREV", "DEC")


def layer_defines() -> dict[str, int]:
    return {n: v for n, v in defines(DTSI).items() if n.isupper() and len(n) > 1}


def test_レイヤーの並びが番号の定義と同じ() -> None:
    """ずれると、ボールの処理が別のレイヤーに掛かる。"""
    names = [name.upper() for name in LAYER.findall(code(KEYMAP))]
    by_number = sorted(layer_defines().items(), key=lambda item: item[1])
    assert names == [name for name, _ in by_number]
    assert [n for _, n in by_number] == list(range(len(names)))


def test_位置の名前はキーの数だけあり重ならない() -> None:
    values = sorted(defines(POSITIONS).values())
    layouts = PHYSICAL_LAYOUT.findall(read(DTSI))
    assert layouts
    for layout in layouts:
        assert values == list(range(len(PHYSICAL_KEY.findall(layout))))


def test_コンボは位置の名前で書く() -> None:
    for positions in KEY_POSITIONS.findall(code(KEYMAP)):
        assert not re.search(r"\b\d+\b", positions), f"番号を直に書かない: {positions}"


def test_エンコーダーは_DYA_Studio_で変えられる動作にする() -> None:
    sensor = re.findall(r"sensor-bindings\s*=\s*<([^>]*)>", code(KEYMAP))
    assert sensor
    assert all(binding.strip().startswith("&rsr_") for binding in sensor)


ENCODER_BEHAVIORS = {m[1]: m[0] for m in RSR.finditer(code(KEYMAP))}


def test_エンコーダーの動作がある() -> None:
    assert ENCODER_BEHAVIORS


@pytest.mark.parametrize("name", sorted(ENCODER_BEHAVIORS))
def test_エンコーダーは時計回りで上げる(name: str) -> None:
    """向きはキーマップで逆に書いて合わせない。 逆なら左の overlay で A と B を入れ替える。"""
    block = ENCODER_BEHAVIORS[name]
    cw, ccw = CW.search(block), CCW.search(block)
    assert cw and ccw, f"{name} に cw-binding と ccw-binding を書く"
    assert any(w in cw[1] for w in UP_WORDS), f"{name}: 時計回り（cw）は上げる側 {cw[1]}"
    assert any(w in ccw[1] for w in DOWN_WORDS), f"{name}: 反時計回り（ccw）は下げる側 {ccw[1]}"


def test_overlay_はレイヤーを名前で指す() -> None:
    for prop, value in LAYER_PROPS.findall(code(RIGHT_OVERLAY)):
        assert not re.search(r"(?<![A-Z_])\d+\b(?!\s*<<)", value.replace("1 <<", "")), (
            f"{prop} は MOUSE・SCROLL などの名前で書く: {value}"
        )
