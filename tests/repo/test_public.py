"""公開するリポジトリへ写したもの（tools/export_public.py）に、外へ出さないものが混ざらない。"""

from __future__ import annotations

import hashlib
import os
import re
import sys
from pathlib import Path

import pytest
from conftest import ROOT

sys.path.insert(0, str(ROOT / "tools"))
import export_public

PRIVATE = {
    "設計のリポジトリ": re.compile(r"github\.com/gs1068/aun44(?!-dev)"),
    "仕様書の節": re.compile(r"SPEC §"),
    "秘密保持の資料": re.compile(r"Confidential"),
    "メールアドレス": re.compile(r"[\w.+-]+@[\w-]+(?:\.[\w-]+)*\.[A-Za-z]{2,}\b"),
    "手元のパス": re.compile(r"/Users/"),
}
NAME_HASHES = frozenset(
    [
        "fc963465507fce74b578588706e6a2313f3b76215392845ec1dccde21d715c1d",
        "1a7e42579136056b8a345e7e29675410f79ce20be29b227f50662e35356104ee",
        "9436772ac147060a8fb1cbaa61a475fbc8ad8053857abe55549b42ddab08af83",
        "19091b85bfc4c84fc1b11b807dfe9b113de8f3334d5d5bf8e105d37d7260b8c3",
    ]
)
"""個人名（漢字 2 字・ローマ字 5 字）の sha256。 名前そのものをここに書かない。"""
KANJI = re.compile(r"[一-鿿]{2,}")
LATIN = re.compile(r"[A-Za-z]{5,}")
LINK = re.compile(r"\]\(([^)\s]+)(?:\s+\"[^\"]*\")?\)|(?:src|href)=\"([^\"]+)\"")
EXTERNAL = re.compile(r"^(?:[a-z]+:|#|/|\{|<)")
ME = "tests/repo/test_public.py"
THIRD_PARTY = ("LICENSES/",)
"""第三者の原文は作者の連絡先を含めてそのまま写す。"""
SHIELD = "boards/shields/aun44/"
FIRMWARE_PART = "ここからファームの持ち物"


@pytest.fixture(scope="module")
def public(tmp_path_factory: pytest.TempPathFactory) -> Path:
    dest = tmp_path_factory.mktemp("public")
    export_public.export(dest)
    return dest


def texts(root: Path) -> dict[str, str]:
    out = {}
    for path in root.rglob("*"):
        if path.is_symlink() or not path.is_file():
            continue
        try:
            out[str(path.relative_to(root))] = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            continue
    return out


def grams(text: str) -> set[str]:
    words = {w.lower() for w in LATIN.findall(text)} | set(KANJI.findall(text))
    return {w[i : i + n] for w in words for n in (2, 5) for i in range(len(w) - n + 1)}


def hashed(text: str) -> bool:
    return any(hashlib.sha256(g.encode()).hexdigest() in NAME_HASHES for g in grams(text))


def leaks(text: str, rel: str) -> list[str]:
    return [
        f"{rel}: {what}"
        for what, pattern in PRIVATE.items()
        if pattern.search(text) and not (what == "メールアドレス" and rel.startswith(THIRD_PARTY))
    ]


def split_generated(rel: str, text: str) -> tuple[str, str]:
    """シールドの「自動生成」の側と、ファームの持ち物の側に分ける。"""
    if rel.startswith(SHIELD) and FIRMWARE_PART in text:
        head, _, tail = text.partition(FIRMWARE_PART)
        return head, tail
    return "", text


def test_外へ出さない文字列が無い(public: Path) -> None:
    hits = [
        hit
        for rel, text in texts(public).items()
        if rel != ME
        for hit in leaks(split_generated(rel, text)[1], rel)
    ]
    assert not hits, hits


def test_自動生成のブロックにも外へ出さない文字列が無い(public: Path) -> None:
    hits = [
        hit
        for rel, text in texts(public).items()
        for hit in leaks(split_generated(rel, text)[0], rel)
    ]
    assert not hits, hits


def test_個人名が無い(public: Path) -> None:
    hits = [rel for rel, text in texts(public).items() if hashed(text)]
    assert not hits, hits


@pytest.mark.parametrize("rel", sorted(export_public.EXCLUDED))
def test_外す仕組みは写さない(public: Path, rel: str) -> None:
    assert not os.path.lexists(public / rel)


def test_シンボリックリンクが切れていない(public: Path) -> None:
    broken = [
        str(p.relative_to(public)) for p in public.rglob("*") if p.is_symlink() and not p.exists()
    ]
    assert not broken, broken


def test_文書の相対リンクが切れていない(public: Path) -> None:
    broken = []
    for rel, text in texts(public).items():
        if not rel.endswith((".md", ".html")):
            continue
        for m in LINK.finditer(text):
            target = (m[1] or m[2]).split("#")[0]
            if (
                target
                and not EXTERNAL.match(target)
                and not (public / rel).parent.joinpath(target).exists()
            ):
                broken.append(f"{rel}: {target}")
    assert not broken, broken
