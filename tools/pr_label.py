"""PR のタイトルを確かめ、型から区分のラベルをちょうど 1 つに付け直す（.github/workflows/pr.yml）。

    python3 tools/pr_label.py create --title 'feat(keymap): …' --body-file b.md  # task pr
    GH_TOKEN=… PR=12 TITLE='feat(keymap): …' GITHUB_REPOSITORY=gs1068/zmk-config-aun44 \
        python3 tools/pr_label.py label                                          # CI
"""

from __future__ import annotations

# CI の素の Python で動かす。 依存を足さない
import os
import re
import subprocess
import sys
from dataclasses import dataclass

TYPE_LABEL = {
    "feat": "enhancement",
    "perf": "enhancement",
    "fix": "bug",
    "docs": "documentation",
    "refactor": "chore",
    "test": "chore",
    "build": "chore",
    "ci": "chore",
    "chore": "chore",
}

BREAKING = "breaking"
KEYMAP = "keymap"
CATEGORIES = (BREAKING, KEYMAP, *dict.fromkeys(TYPE_LABEL.values()))

SUBJECT = r"^(?!.*[。.]$).+$"

KEYMAP_FILES = re.compile(r"^config/(.*\.keymap|aun44_positions\.h)$")
TITLE = re.compile(r"^(?P<type>[a-z]+)(\((?P<scope>[^)]+)\))?(?P<bang>!)?: (?P<subject>.+)$")


@dataclass(frozen=True, slots=True)
class Title:
    type: str
    scope: str | None
    breaking: bool


def parse(title: str) -> Title | None:
    m = TITLE.match(title)
    if m is None or m["type"] not in TYPE_LABEL or not re.match(SUBJECT, m["subject"]):
        return None
    return Title(m["type"], m["scope"], m["bang"] is not None)


TITLE_HELP = (
    "タイトルは「型(scope): 説明」（句点やピリオドで終えない・言葉は問わない）。"
    f" 型は {' / '.join(TYPE_LABEL)}、"
    "`!` を付けると焼き直したあとに作業が要る変更。"
    " 例: feat(keymap): 英数とかなを同時押しで切り替える"
)


def label_of(t: Title) -> str:
    if t.breaking:
        return BREAKING
    if t.scope == KEYMAP:
        return KEYMAP
    return TYPE_LABEL[t.type]


def keymap_error(t: Title, files: list[str]) -> str | None:
    if t.scope != KEYMAP and any(KEYMAP_FILES.match(f) for f in files):
        return "キーマップを変えた PR は scope を keymap にする（例: feat(keymap): …）"
    return None


def _gh(*args: str) -> str:
    repo = os.environ["GITHUB_REPOSITORY"]
    pr = os.environ["PR"]
    return subprocess.run(
        ["gh", "pr", *args, pr, "--repo", repo], check=True, capture_output=True, text=True
    ).stdout


def create(args: list[str]) -> int:
    title = next((args[i + 1] for i, a in enumerate(args[:-1]) if a in ("--title", "-t")), None)
    if title is None or parse(title) is None:
        print(TITLE_HELP)
        return 1
    return subprocess.run(["gh", "pr", "create", "--draft", *args], check=False).returncode


def label() -> int:
    t = parse(os.environ["TITLE"])
    if t is None:
        print(f"::error::{TITLE_HELP}")
        return 1
    if (err := keymap_error(t, _gh("diff", "--name-only").split())) is not None:
        print(f"::error::{err}")
        return 1
    want = label_of(t)
    have = set(_gh("view", "--json", "labels", "-q", ".labels[].name").split())
    drop = sorted(have & set(CATEGORIES) - {want})
    edit = ["--add-label", want]
    for d in drop:
        edit += ["--remove-label", d]
    _gh("edit", *edit)
    print(f"区分のラベル: {want}" + (f"（外した: {', '.join(drop)}）" if drop else ""))
    return 0


def main() -> int:
    match sys.argv[1:]:
        case ["create", *rest]:
            return create(rest)
        case ["label"]:
            return label()
        case _:
            print(__doc__)
            return 2


if __name__ == "__main__":
    sys.exit(main())
