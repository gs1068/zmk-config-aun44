"""確認のページが読むキーの並び（check-tool/layout.json）が、配列とキーマップと合うか。"""

from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import check_layout  # noqa: E402


def test_確認のページのキーの並びが配列とキーマップから書き出したものと同じ() -> None:
    assert check_layout.OUT.read_text(encoding="utf-8") == check_layout.text(), (
        "配列か確認用のキーマップが変わった。 task check:layout で書き出し直す"
    )
