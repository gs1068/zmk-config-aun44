"""テストを Docker の中のワークスペース（/ws）で組むときの共通の部品。"""

from __future__ import annotations

import os
import subprocess
from pathlib import Path

ZMK_APP = Path(os.environ.get("ZMK_APP", "/ws/zmk/app"))


def plain_zephyr_modules() -> str:
    """ZMK のモジュール（zmk-*）は外す。 素の Zephyr のアプリが読むと「型の無い設定」で止まる。"""
    listed = subprocess.run(
        ["west", "list", "--format", "{abspath}"],
        cwd=ZMK_APP,
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split()
    modules = [
        p
        for p in map(Path, listed)
        if (p / "zephyr" / "module.yml").exists() and not p.name.startswith("zmk")
    ]
    return ";".join(str(p) for p in modules)
