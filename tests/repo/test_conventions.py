"""docs/conventions.md に文で書いた決まりのうち、ファイルを読めば確かめられるもの。"""

from __future__ import annotations

import ast
import re
import subprocess
import sys
from pathlib import Path

import pytest
import yaml
from conftest import CONFIG, ROOT, SHIELD, conf_settings, read

sys.path.insert(0, str(ROOT / "tools"))
import build

SRC = ROOT / "src"
CMAKE = ROOT / "CMakeLists.txt"
KCONFIG = ROOT / "Kconfig"

CMAKE_COMMENT = re.compile(r"#[^\n]*")
CMAKE_SOURCE = re.compile(r"\bsrc/\w+\.c\b")
CMAKE_SWITCH = re.compile(r"\bCONFIG_(AUN44_\w+|PAW3222\w*)\b")
KCONFIG_NAME = re.compile(r"^(?:menu)?config\s+(\w+)\s*$", re.M)

DOCS = sorted(
    [
        ROOT / "AGENTS.md",
        ROOT / "README.md",
        ROOT / ".github" / "CONTRIBUTING.md",
        *(ROOT / "docs").glob("*.md"),
        *(ROOT / ".agents" / "skills").glob("*/SKILL.md"),
    ]
)
QUOTED = re.compile(r"(?<!設計リポジトリ )(?<!設計リポジトリの )(?<!ZMK の )`([^`\s]+)`")
"""前に持ち主を書いた、ほかのリポジトリの場所は引き当てない。"""
PLACE = re.compile(
    r"^(?:\.agents|\.claude|\.github|boards|config|docs|dts|guide|src|tests|tools|zephyr)/[\w./*,-]+$"
)
NOT_TRACKED = ("build/", "site/")
NOT_YET = frozenset(["guide/v2/"])

WEST_BUILD = re.compile(r'"west",\s*"build"(?P<rest>[^\]]*)')
UV_WITH = re.compile(r"\buv\s+run\b[^\n]*\s--with\b")
RUNNERS = [
    ROOT / "Taskfile.yml",
    *(ROOT / ".github" / "workflows").glob("*.yml"),
    *(ROOT / "tools").glob("*.py"),
    *(ROOT / "tests").rglob("*.py"),
]


def cmake() -> str:
    return CMAKE_COMMENT.sub("", read(CMAKE))


def test_Cのファイルは全部CMakeListsに載っている() -> None:
    listed = {Path(p).name for p in CMAKE_SOURCE.findall(cmake())}
    assert listed == {p.name for p in SRC.glob("*.c")}


def test_CMakeListsの入り切りはKconfigにある() -> None:
    switches = set(CMAKE_SWITCH.findall(cmake()))
    assert switches <= set(KCONFIG_NAME.findall(read(KCONFIG))), switches


def test_計測用の設定を本番に入れない() -> None:
    diag = {k for d in build.DIAG.values() for k in d.kconfig}
    builds = yaml.safe_load(read(ROOT / "build.yaml"))["include"]
    production = {
        name
        for conf in (*SHIELD.glob("*.conf"), *CONFIG.glob("*.conf"))
        for name, _ in conf_settings(conf)
    }
    args = " ".join(str(b.get("cmake-args", "")) for b in builds)
    assert not diag & production
    assert not [k for k in diag if k in args]


@pytest.mark.parametrize("doc", DOCS, ids=lambda p: str(p.relative_to(ROOT)))
def test_文書に書いた場所が実在する(doc: Path) -> None:
    places = {p.rstrip(".,") for p in QUOTED.findall(read(doc)) if PLACE.match(p)}
    missing = sorted(
        p
        for p in places - NOT_YET
        if not p.startswith(NOT_TRACKED) and not any(ROOT.glob(p.rstrip("/")))
    )
    assert not missing, missing


def test_テストは毎回まっさらから組む() -> None:
    calls = [
        (path.name, m["rest"])
        for path in (ROOT / "tests").rglob("*.py")
        for m in WEST_BUILD.finditer(read(path))
    ]
    assert calls
    assert not [name for name, rest in calls if not re.search(r'"-p",\s*"always"', rest)]


def test_依存をuv_runのwithで足さない() -> None:
    this = Path(__file__)
    assert not [str(p.relative_to(ROOT)) for p in RUNNERS if p != this and UV_WITH.search(read(p))]


COMMENT_RUN_MAX = 2
DOCSTRING_MAX = 6
C_LIKE = (".c", ".h", ".overlay", ".dtsi", ".keymap")
HASH_LIKE = (".py", ".conf", ".yml", ".yaml", ".toml", ".defconfig", ".shield", "Kconfig", ".txt")
LONG_ALLOWED = ("Copyright", "SPDX", "OFL")
"""著作権とライセンスの表示は続けてよい。"""
DIAGRAMS = frozenset(["config/aun44.keymap", "config/aun44_positions.h"])
"""キーの並びの図を持つファイル。"""


def tracked() -> list[Path]:
    out = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split()
    skip = ("guide/", "LICENSES/", "docs/")
    return [ROOT / f for f in out if not f.startswith(skip) and (ROOT / f).is_file()]


def comment_runs(path: Path) -> list[list[str]]:
    c_like = path.name.endswith(C_LIKE)
    runs: list[list[str]] = [[]]
    in_block = False
    for line in read(path).splitlines():
        s = line.strip()
        if c_like:
            is_comment = in_block or s.startswith(("/*", "//"))
            if s.startswith("/*") or in_block:
                in_block = "*/" not in s
        else:
            is_comment = s.startswith("#") and not s.startswith("#!")
        if is_comment:
            runs[-1].append(s)
        elif runs[-1]:
            runs.append([])
    return [r for r in runs if r]


def test_コメントは長く続けない() -> None:
    long = [
        f"{path.relative_to(ROOT)}: {run[0]}"
        for path in tracked()
        if path.name.endswith(C_LIKE + HASH_LIKE) and str(path.relative_to(ROOT)) not in DIAGRAMS
        for run in comment_runs(path)
        if len(run) > COMMENT_RUN_MAX and not any(k in line for line in run for k in LONG_ALLOWED)
    ]
    assert not long, long


def test_docstringは長く書かない() -> None:
    long = []
    for path in tracked():
        if path.suffix != ".py":
            continue
        for node in ast.walk(ast.parse(read(path))):
            if not isinstance(node, ast.Module | ast.ClassDef | ast.FunctionDef):
                continue
            doc = ast.get_docstring(node)
            if doc and len(doc.splitlines()) > DOCSTRING_MAX:
                long.append(f"{path.relative_to(ROOT)}: {doc.splitlines()[0]}")
    assert not long, long


C_FILE_MAX = 500
NOT_OURS = frozenset(["paw3222.c", "paw3222.h", "splash_font.c"])
"""取り込んだドライバと、道具が書き出す字。"""
NEEDS_TARGET = re.compile(r"#include\s+<(?:zephyr|zmk|lvgl|drivers|hal)[/.]")
UNIT_SOURCE = re.compile(r"\$\{SRC\}/(\w+\.c)")


def test_ZMKに頼らないCのファイルにはテストがある() -> None:
    pure = {p.name for p in SRC.glob("*.c") if not NEEDS_TARGET.search(read(p))}
    tested = {
        name
        for cmake_lists in (ROOT / "tests" / "unit").glob("*/CMakeLists.txt")
        for name in UNIT_SOURCE.findall(read(cmake_lists))
    }
    assert pure - NOT_OURS <= tested, pure - NOT_OURS - tested


def test_Cのファイルは長くしない() -> None:
    long = {
        p.name: n
        for p in (*SRC.glob("*.c"), *SRC.glob("*.h"))
        if p.name not in NOT_OURS and (n := len(read(p).splitlines())) > C_FILE_MAX
    }
    assert not long, long


def test_ヘッダは2度読まれても壊れない() -> None:
    bare = [
        p.name for p in SRC.glob("*.h") if p.name not in NOT_OURS and "#pragma once" not in read(p)
    ]
    assert not bare, bare


EVENT_POINTER_KEPT = re.compile(r"^static\s+(?:const\s+)?zmk_event_t\s*\*", re.M)


@pytest.mark.parametrize("path", sorted(SRC.glob("*.c")), ids=lambda p: p.name)
def test_ZMKの出来事は指したまま取っておかない(path: Path) -> None:
    """ZMK は出来事をスタックに置いて流す。 預かるなら copy_raised_* で写す。"""
    assert not EVENT_POINTER_KEPT.search(read(path))
