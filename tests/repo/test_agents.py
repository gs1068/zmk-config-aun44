"""AI のエージェント向けの手引きを、道具を問わず 1 か所から読ませる。"""

from __future__ import annotations

import re
from pathlib import Path

import pytest
import yaml
from conftest import ROOT, read

SKILLS = ROOT / ".agents" / "skills"
SKILL_KEYS = {"name", "description", "license", "compatibility", "metadata", "allowed-tools"}
NAME = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*$")
DESCRIPTION_MAX = 1024
FRONTMATTER = re.compile(r"\A---\n(.*?)\n---\n", re.S)


def frontmatter(path: Path) -> dict[str, object]:
    m = FRONTMATTER.match(read(path))
    assert m, f"{path} に frontmatter が無い"
    data: dict[str, object] = yaml.safe_load(m[1])
    return data


@pytest.mark.parametrize("path", sorted(SKILLS.glob("*/SKILL.md")), ids=lambda p: p.parent.name)
def test_スキルはAgent_Skillsの仕様に収まる(path: Path) -> None:
    meta = frontmatter(path)
    assert set(meta) <= SKILL_KEYS, set(meta) - SKILL_KEYS
    assert meta["name"] == path.parent.name
    assert NAME.match(str(meta["name"]))
    assert 0 < len(str(meta["description"])) <= DESCRIPTION_MAX


@pytest.mark.parametrize(
    ("link", "target"),
    [(".claude/skills", "../.agents/skills")],
)
def test_道具ごとのスキルの置き場所は正を指すだけ(link: str, target: str) -> None:
    path = ROOT / link
    assert path.is_symlink()
    assert str(path.readlink()) == target


def test_道具ごとの手引きはAGENTS_mdを読むだけ() -> None:
    assert read(ROOT / "CLAUDE.md").strip() == "@AGENTS.md"
