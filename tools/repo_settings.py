"""GitHub のリポジトリの設定を `.github/settings/` に合わせる（task repo:settings）。"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path
from typing import cast

ROOT = Path(__file__).resolve().parents[1]
SETTINGS = ROOT / ".github" / "settings"

type Json = dict[str, object]


def _gh(*args: str, body: object = None) -> object:
    cmd = ["gh", "api", *args]
    if body is not None:
        cmd += ["--input", "-"]
    out = subprocess.run(
        cmd,
        input=None if body is None else json.dumps(body),
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    return json.loads(out) if out.strip() else None


def _load(name: str) -> object:
    return json.loads((SETTINGS / name).read_text(encoding="utf-8"))


def _repo() -> str:
    return subprocess.run(
        ["gh", "repo", "view", "--json", "nameWithOwner", "-q", ".nameWithOwner"],
        cwd=ROOT,
        check=True,
        capture_output=True,
        text=True,
    ).stdout.strip()


def _covers(have: object, want: object) -> bool:
    """GitHub は書いていない項目を既定値で足して返すので、足された分は見ない。"""
    if isinstance(want, dict) and isinstance(have, dict):
        return all(_covers(have.get(k), v) for k, v in want.items())
    if isinstance(want, list) and isinstance(have, list):
        return len(want) == len(have) and all(any(_covers(h, w) for h in have) for w in want)
    return have == want


def _diff(name: str, want: Json, have: Json) -> list[str]:
    return [
        f"{name}.{k}: {have.get(k)!r} → {v!r}"
        for k, v in want.items()
        if not _covers(have.get(k), v)
    ]


def repository(repo: str, *, apply: bool) -> list[str]:
    want = cast("Json", _load("repository.json"))
    diffs = _diff("repository", want, cast("Json", _gh(f"repos/{repo}")))
    if apply and diffs:
        _gh(f"repos/{repo}", "--method", "PATCH", body=want)
    return diffs


def labels(repo: str, *, apply: bool) -> list[str]:
    want = cast("list[Json]", _load("labels.json"))
    have = {
        str(lb["name"]): lb for lb in cast("list[Json]", _gh(f"repos/{repo}/labels", "--paginate"))
    }
    diffs = []
    for lb in want:
        name = str(lb["name"])
        cur = have.get(name)
        if cur is None:
            diffs.append(f"label {name}: 無い → 足す")
            if apply:
                _gh(f"repos/{repo}/labels", "--method", "POST", body=lb)
        elif d := _diff(f"label {name}", lb, cur):
            diffs += d
            if apply:
                _gh(f"repos/{repo}/labels/{name}", "--method", "PATCH", body=lb)
    return diffs


def ruleset(repo: str, *, apply: bool) -> list[str]:
    want = cast("Json", _load("ruleset-main.json"))
    try:
        sets = cast("list[Json]", _gh(f"repos/{repo}/rulesets"))
    except subprocess.CalledProcessError as e:
        # 非公開で無料のリポジトリでは ruleset が使えない。 違いには数えない
        print(f"ruleset: 使えない（{e.stderr.strip()[:60]}）。 公開したら当てる")
        return []
    cur = next((s for s in sets if s["name"] == want["name"]), None)
    if cur is None:
        if apply:
            _gh(f"repos/{repo}/rulesets", "--method", "POST", body=want)
        return ["ruleset main: 無い → 足す"]
    full = cast("Json", _gh(f"repos/{repo}/rulesets/{cur['id']}"))
    diffs = _diff("ruleset main", want, full)
    if apply and diffs:
        _gh(f"repos/{repo}/rulesets/{cur['id']}", "--method", "PUT", body=want)
    return diffs


def main() -> int:
    parser = argparse.ArgumentParser(
        description="GitHub のリポジトリの設定を .github/settings/ に合わせる"
    )
    parser.add_argument("--apply", action="store_true", help="違いを当てる")
    args = parser.parse_args()
    repo = _repo()
    diffs = [
        *repository(repo, apply=args.apply),
        *labels(repo, apply=args.apply),
        *ruleset(repo, apply=args.apply),
    ]
    for d in diffs:
        print(d)
    if not diffs:
        print(f"{repo}: .github/settings/ と同じ")
    return 1 if diffs and not args.apply else 0


if __name__ == "__main__":
    sys.exit(main())
