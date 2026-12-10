"""ZMK・Zephyr の定番から外れる書き方を、理由つきの一覧に載せたものだけに留める。"""

from __future__ import annotations

import re
from typing import cast

import yaml
from conftest import ROOT, SHIELD, read

SRC = ROOT / "src"
BINDINGS = ROOT / "dts" / "bindings"
OUR_VENDOR = "aun44"
OFFICIAL_BUILD = "zmkfirmware/zmk/.github/workflows/build-user-config.yml@"

LINK_WRAPS = {
    "src/radio_backoff.c": (
        "相手が見つからないあいだ探す・呼ぶ頻度を落とす。 ZMK に設定が無い。"
        " ZMK が bt_le_scan_start / bt_le_adv_start を呼ばなくなると黙って効かなくなる。"
        " ZMK に同じ働きが入ったら消す"
    ),
}

VENDORED_DRIVERS = {
    "pixart,paw3222": (
        "sekigon-gonnoc/zmk-driver-paw3222 に Y 軸の解像度と設定の再試行を足した写し。"
        " 実機で確かめたら、変更を元のドライバへ出し、west.yml のモジュールに戻す"
    ),
}

SOC_REGISTERS = {
    "src/charge_state.c": "左は ZMK の USB を持たないので、VBUS を POWER から読む",
    "src/charge_trace.c": "計測用。 本番には入らない",
    "src/sleep_trace.c": "計測用。 本番には入らない",
}

ZMK_FORK = {
    "cormoran": "DYA Studio に対応した fork（main+dya）。 モジュールもここに揃える",
}

TAKEN_OVER = {
    "sys_poweroff": {
        "src/stack_sleep.c": "重ねたらすぐ寝る。 ZMK は時間でしか寝ない",
    },
    "bt_conn_le_param_update": {
        "src/split_idle.c": "触っていない間だけ左右の接続の間隔を伸ばす。 ZMK は固定",
    },
    "lv_display_set_flush_cb": {
        "src/panel_flip.c": "nice!view を 180° 回して載せる。 白黒のパネルは LVGL の回転が使えない",
    },
    "bootmode_set": {
        "src/uf2_touch.c": "リセットを押さずに書き込む（task flash）",
    },
}
"""ZMK・Zephyr が受け持つ仕事を自分で呼ぶ所。"""

WRAP_FLAG = re.compile(r"--wrap=(\w+)")
WRAP_DEF = re.compile(r"\b__wrap_(\w+)\s*\(")
HAL_INCLUDE = re.compile(r"#include\s+<hal/nrf_\w+\.h>")
PRIVATE_INCLUDE = re.compile(r'#include\s+[<"][^>"]*(?:\.\./|app/src/)[^>"]*[>"]')
COMPATIBLE = re.compile(r'^compatible:\s*"([^",]+),([^"]+)"', re.M)


def sources() -> list[str]:
    return sorted(str(p.relative_to(ROOT)) for p in (*SRC.glob("*.c"), *SRC.glob("*.h")))


def test_関数の差し替えは一覧にあるものだけ() -> None:
    wrapping = {f for f in sources() if WRAP_DEF.search(read(ROOT / f))}
    assert wrapping == set(LINK_WRAPS)
    flagged = set(WRAP_FLAG.findall(read(ROOT / "CMakeLists.txt")))
    defined = {name for f in wrapping for name in WRAP_DEF.findall(read(ROOT / f))}
    assert flagged == defined


def test_よそのドライバの写しは一覧にあるものだけ() -> None:
    compatibles = {
        f"{vendor},{name}"
        for path in BINDINGS.glob("*.yaml")
        for vendor, name in COMPATIBLE.findall(read(path))
        if vendor != OUR_VENDOR
    }
    assert compatibles == set(VENDORED_DRIVERS)


def test_レジスタを直接読むのは一覧にあるものだけ() -> None:
    assert {f for f in sources() if HAL_INCLUDE.search(read(ROOT / f))} == set(SOC_REGISTERS)


def test_ZMKの内側のヘッダを読まない() -> None:
    assert not [f for f in sources() if PRIVATE_INCLUDE.search(read(ROOT / f))]


def test_ZMKの出どころは一覧にあるものだけ() -> None:
    manifest = yaml.safe_load(read(ROOT / "config" / "west.yml"))["manifest"]
    remotes = {r["name"] for r in manifest["remotes"]}
    assert remotes - {"zmkfirmware"} == set(ZMK_FORK)


def test_CIは公式のワークフローで組む() -> None:
    build = cast(
        "dict[str, dict[str, dict[str, str]]]",
        yaml.safe_load(read(ROOT / ".github" / "workflows" / "build.yml")),
    )
    assert build["jobs"]["build"]["uses"].startswith(OFFICIAL_BUILD)


def test_シールドは公式の雛形のファイルを持つ() -> None:
    for name in ("Kconfig.shield", "Kconfig.defconfig", "aun44.zmk.yml", "aun44.dtsi"):
        assert (SHIELD / name).is_file(), name
    assert (ROOT / "zephyr" / "module.yml").is_file()


def test_ZMKの仕事を自分で呼ぶのは一覧にあるものだけ() -> None:
    for call, allowed in TAKEN_OVER.items():
        used = {f for f in sources() if re.search(rf"\b{call}\s*\(", read(ROOT / f))}
        assert used == set(allowed), (call, used)
