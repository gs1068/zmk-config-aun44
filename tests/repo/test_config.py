"""Kconfig の設定ファイル（.conf）の規則。"""

from __future__ import annotations

from collections import Counter
from pathlib import Path

import pytest
from conftest import CONFIG, SHIELD, conf_settings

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
