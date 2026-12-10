"""ビルドガイドの規則。"""

from __future__ import annotations

import re
import sys
from pathlib import Path

import pytest
import yaml
from conftest import ROOT, read

sys.path.insert(0, str(ROOT / "tools"))
import guide_keymap


@pytest.mark.parametrize("layer", guide_keymap.LAYERS, ids=lambda layer: layer.name)
def test_キーマップの絵が出し直してある(layer: guide_keymap.Layer) -> None:
    path = guide_keymap.OUT / f"keymap-{layer.name}.svg"
    assert read(path) == guide_keymap.render(layer), (
        f"{path.name} が古い。 uv run python tools/guide_keymap.py で出し直す"
    )


UF2 = re.compile(r"`([\w.-]+\.uf2)`")


def release_files() -> set[str]:
    """artifact-name が無ければ ZMK の既定の名前（シールド・ボード・zmk をつなぎ、`/` は `_`）。"""
    include: list[dict[str, str]] = yaml.safe_load(read(ROOT / "build.yaml"))["include"]
    names = set()
    for entry in include:
        default = f"{entry['shield']}-{entry['board'].replace('/', '_')}-zmk"
        names.add(f"{entry.get('artifact-name', default)}.uf2")
    return names


@pytest.mark.parametrize(
    "page", sorted((ROOT / "guide").glob("v*/docs/*.md")), ids=lambda p: str(p.relative_to(ROOT))
)
def test_ガイドのファイル名が_Release_にある(page: Path) -> None:
    missing = set(UF2.findall(read(page))) - release_files()
    assert not missing, (
        f"{page.name} の {sorted(missing)} は Release に無い（build.yaml の名前と合わせる）"
    )


GUIDES = sorted(p for p in (ROOT / "guide").glob("v*") if (p / "mkdocs.yml").is_file())
CHAPTER_REF = re.compile(r"\[?(\d+) 章(?:の (\d+))?\]?(?:\(([\w./-]+?)(?:#[\w-]+)?\))?")


def _chapters(guide: Path) -> dict[str, str]:
    """nav の「N. 題」から、章の番号 → ページ。"""
    found: dict[str, str] = {}

    def walk(items: list[object]) -> None:
        for item in items:
            if isinstance(item, dict):
                for title, target in item.items():
                    if isinstance(target, list):
                        walk(target)
                    elif m := re.match(r"(\d+)\. ", str(title)):
                        found[m.group(1)] = str(target)

    walk(yaml.safe_load(read(guide / "mkdocs.yml").replace("INHERIT", "#INHERIT"))["nav"])
    return found


def _pages(guide: Path) -> list[Path]:
    docs = guide / "docs"
    return [*docs.glob("*.md"), *docs.glob("check-tool/*.html")]


@pytest.mark.parametrize("guide", GUIDES, ids=lambda g: g.name)
def test_本文の章番号が目次の章を指している(guide: Path) -> None:
    chapters = _chapters(guide)
    wrong = []
    for page in _pages(guide):
        for m in CHAPTER_REF.finditer(read(page)):
            number, _, link = m.groups()
            if number not in chapters:
                wrong.append(f"{page.name}: {m.group(0)}（{number} 章は無い）")
            elif link and link.endswith(".md") and link != chapters[number]:
                wrong.append(f"{page.name}: {m.group(0)}（{number} 章は {chapters[number]}）")
    assert not wrong, "章を並べ替えたら本文の章番号も直す\n" + "\n".join(wrong)


@pytest.mark.parametrize("guide", GUIDES, ids=lambda g: g.name)
def test_絵は全部どこかのページが使っている(guide: Path) -> None:
    text = "".join(read(p) for p in _pages(guide))
    unused = sorted(
        p.name for p in (guide / "docs" / "img").iterdir() if p.is_file() and p.name not in text
    )
    assert not unused, (
        "使わない絵は消す（3D の場面なら aun44 の scenes.js からも消す）\n" + "\n".join(unused)
    )


@pytest.mark.parametrize("guide", GUIDES, ids=lambda g: g.name)
def test_ガイドは自分の版の置き場だけを指す(guide: Path) -> None:
    other = [
        f"{p.name}: guide/{m}"
        for p in _pages(guide)
        for m in re.findall(r"guide/(v\d+)/", read(p))
        if m != guide.name
    ]
    assert not other, "版ごとのガイドは、ほかの版の置き場を指さない\n" + "\n".join(other)


def test_READMEの写真はいちばん新しい版のガイドの絵() -> None:
    latest = max(GUIDES, key=lambda g: int(g.name.removeprefix("v")))
    for name in ("3d-hero.jpg", "3d-hero-main.jpg"):
        hero = f"{latest.relative_to(ROOT)}/docs/img/{name}"
        assert f"]({hero})" in read(ROOT / "README.md"), (
            f"README の写真は {hero} を使う。 写しを置くと形を変えたときに古いまま残る"
        )


NOT_PROSE = {
    ".md": re.compile(r"```.*?```|`[^`\n]*`|<!--.*?-->", re.DOTALL),
    ".html": re.compile(r"<!--.*?-->|/\*.*?\*/|(?<=\s)//[^\n]*", re.DOTALL),
}


def _blank(m: re.Match[str]) -> str:
    """コードとコメントを、行の番号がずれないよう改行だけ残して 1 文字に置き換える。"""
    return "x" + "\n" * m.group(0).count("\n")


@pytest.mark.parametrize("guide", GUIDES, ids=lambda g: g.name)
def test_句読点の後ろに空白を入れない(guide: Path) -> None:
    found = [
        f"{page.relative_to(guide / 'docs')}:{line}: {text.strip()}"
        for page in _pages(guide)
        for line, text in enumerate(NOT_PROSE[page.suffix].sub(_blank, read(page)).splitlines(), 1)
        if re.search(r"[。、] ", text)
    ]
    assert not found, "句読点の後ろに空白を入れない\n" + "\n".join(found)
