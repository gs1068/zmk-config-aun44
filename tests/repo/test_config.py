"""Kconfig の設定ファイル（.conf）の規則。"""

from __future__ import annotations

import sys
from collections import Counter
from pathlib import Path

import pytest
from conftest import CONFIG, ROOT, SHIELD, conf_settings

sys.path.insert(0, str(ROOT / "tools"))
import build

COMMON = CONFIG / "aun44.conf"
SHIELD_CONFS = sorted(p for p in SHIELD.glob("*.conf") if not p.is_symlink())


@pytest.mark.parametrize("shield", ["aun44_right_main", "aun44_keytest", "aun44_keytest_main"])
def test_右と中身が同じシールドは設定を共有する(shield: str) -> None:
    conf = SHIELD / f"{shield}.conf"
    assert conf.is_symlink()
    assert conf.resolve() == (SHIELD / "aun44_right.conf").resolve()


@pytest.mark.parametrize("path", [COMMON, *SHIELD_CONFS], ids=lambda p: p.name)
def test_1つのファイルで同じ設定を2度書かない(path: Path) -> None:
    counts = Counter(name for name, _ in conf_settings(path))
    assert not [n for n, c in counts.items() if c > 1]


@pytest.mark.parametrize("path", SHIELD_CONFS, ids=lambda p: p.name)
def test_左右共通の設定を片側にも書かない(path: Path) -> None:
    common = {name for name, _ in conf_settings(COMMON)}
    assert not common & {name for name, _ in conf_settings(path)}


def _host(min_int: int, max_int: int, latency: int, timeout: int) -> dict[str, str]:
    return {
        "CONFIG_BT_GAP_AUTO_UPDATE_CONN_PARAMS": "y",
        "CONFIG_BT_PERIPHERAL_PREF_MIN_INT": str(min_int),
        "CONFIG_BT_PERIPHERAL_PREF_MAX_INT": str(max_int),
        "CONFIG_BT_PERIPHERAL_PREF_LATENCY": str(latency),
        "CONFIG_BT_PERIPHERAL_PREF_TIMEOUT": str(timeout),
    }


def test_パソコンへの接続の条件はAppleの決まりの中なら通す() -> None:
    assert build.host_link(_host(12, 24, 30, 400)) == []
    assert build.host_link(_host(12, 12, 0, 100)) == []


@pytest.mark.parametrize(
    "values",
    [_host(6, 12, 30, 400), _host(12, 20, 30, 400), _host(12, 24, 31, 400), _host(12, 80, 30, 600)],
    ids=["ZMK の既定", "最長が近すぎる", "休みすぎ", "黙る時間が 2 s 超え"],
)
def test_パソコンへの接続の条件がAppleの決まりから外れたら止める(values: dict[str, str]) -> None:
    assert build.host_link(values)


def test_左右の左はパソコンにつながないので見ない() -> None:
    left = {**_host(6, 12, 30, 400), "CONFIG_ZMK_SPLIT": "y"}
    assert build.host_link(left) == []
