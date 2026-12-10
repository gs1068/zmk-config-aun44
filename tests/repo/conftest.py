"""リポジトリの規則の検査（task check）で共通に使うもの。"""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SHIELD = ROOT / "boards" / "shields" / "aun44"
CONFIG = ROOT / "config"
KEYMAP = CONFIG / "aun44.keymap"
POSITIONS = CONFIG / "aun44_positions.h"
DTSI = SHIELD / "aun44.dtsi"
RIGHT_OVERLAY = SHIELD / "aun44_right.overlay"

DEFINE = re.compile(r"^#define\s+(\w+)\s+(\d+)\s*$", re.M)
BLOCK_COMMENT = re.compile(r"/\*.*?\*/", re.S)
LINE_COMMENT = re.compile(r"//[^\n]*")


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def code(path: Path) -> str:
    """コメントを除く。 規則はコメントの中の例に反応させない。"""
    return LINE_COMMENT.sub("", BLOCK_COMMENT.sub("", read(path)))


def defines(path: Path) -> dict[str, int]:
    return {name: int(value) for name, value in DEFINE.findall(read(path))}


def conf_settings(path: Path) -> list[tuple[str, str]]:
    rows = []
    for line in read(path).splitlines():
        stripped = line.strip()
        if stripped and not stripped.startswith("#"):
            name, _, value = stripped.partition("=")
            rows.append((name, value))
    return rows
