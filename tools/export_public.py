"""公開するリポジトリへ、許可したものだけを写す（task public:export -- <出力先>）。"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIRECTORIES = (
    ".github/",
    ".agents/",
    "boards/",
    "config/",
    "dts/",
    "src/",
    "zephyr/",
    "tests/",
    "tools/",
    "guide/",
    "docs/",
    "LICENSES/",
)
FILES = frozenset(
    [
        ".claude/skills",
        "CMakeLists.txt",
        "Kconfig",
        "build.yaml",
        "LICENSE",
        "THIRD_PARTY_NOTICES.md",
        "README.md",
        "AGENTS.md",
        "CLAUDE.md",
        "Taskfile.yml",
        "pyproject.toml",
        "uv.lock",
        ".pre-commit-config.yaml",
        ".clang-format",
        ".editorconfig",
        ".gitattributes",
        ".gitignore",
    ]
)
EXCLUDED = frozenset([".claude/settings.json", "tools/agent_gate.py"])
"""Claude Code の中で動く仕組み。 手元の実験場にだけ置く。"""


def tracked(root: Path = ROOT) -> list[str]:
    out = subprocess.run(
        ["git", "ls-files", "-z"], cwd=root, capture_output=True, text=True, check=True
    ).stdout
    return [p for p in out.split("\0") if p]


def selected(paths: list[str]) -> list[str]:
    return [p for p in paths if p not in EXCLUDED and (p in FILES or p.startswith(DIRECTORIES))]


def export(dest: Path, root: Path = ROOT) -> list[str]:
    copied = []
    for rel in selected(tracked(root)):
        src = root / rel
        if not os.path.lexists(src):
            continue
        dst = dest / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if src.is_symlink():
            dst.symlink_to(src.readlink())
        else:
            shutil.copy2(src, dst)
        copied.append(rel)
    return copied


def main() -> int:
    parser = argparse.ArgumentParser(description="許可したものだけを公開用のフォルダへ写す")
    parser.add_argument("dest", type=Path, help="出力先（無いか、空のフォルダ）")
    dest = parser.parse_args().dest.resolve()
    if dest.exists() and any(dest.iterdir()):
        sys.exit(f"{dest} が空ではない")
    copied = export(dest)
    print(f"{len(copied)} 個を {dest} に写した")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
