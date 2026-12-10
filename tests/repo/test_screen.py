"""模擬テストが記録した画面の絵が、ケースの窓に隠れないか。"""

from __future__ import annotations

from conftest import ROOT, defines, read

SNAPSHOT = ROOT / "tests" / "ble" / "split-battery-display" / "snapshot.log"
MARGIN = defines(ROOT / "src" / "panel_window.h")["PANEL_MARGIN"]
DIVIDER = "#" * 100
"""主画面にだけある区切り線。 起動の演出は端まで動くので、主画面だけを見る。"""


def frames() -> list[list[str]]:
    found: list[list[str]] = []
    for line in read(SNAPSHOT).splitlines():
        if "frame begin" in line:
            found.append([])
        elif "frame |" in line:
            found[-1].append(line.split("|")[1])
    return found


def test_主画面の絵は窓に隠れる帯に入らない() -> None:
    mains = [f for f in frames() if any(DIVIDER in row for row in f)]
    assert mains, "主画面が 1 枚も記録されていない"
    for frame in mains:
        inked = [(x, y) for y, row in enumerate(frame) for x, c in enumerate(row) if c == "#"]
        xs, ys = [x for x, _ in inked], [y for _, y in inked]
        width, height = len(frame[0]), len(frame)
        assert min(xs) >= MARGIN, f"左が {min(xs)} 画素（src/panel_window.h の PANEL_MARGIN）"
        assert max(xs) < width - MARGIN, f"右が {width - 1 - max(xs)} 画素"
        assert min(ys) >= MARGIN, f"上が {min(ys)} 画素"
        assert max(ys) < height - MARGIN, f"下が {height - 1 - max(ys)} 画素"
