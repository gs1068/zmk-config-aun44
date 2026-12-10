"""GitHub の設定（ワークフロー・PR の決まり・リポジトリの設定）が食い違わない。"""

from __future__ import annotations

import json
import re
import sys
from typing import cast

import pytest
import yaml
from conftest import ROOT, read

sys.path.insert(0, str(ROOT / "tools"))
import pr_label

GITHUB = ROOT / ".github"
WORKFLOWS = GITHUB / "workflows"


def workflow(name: str) -> dict[str, object]:
    return cast("dict[str, object]", yaml.safe_load(read(WORKFLOWS / name)))


def triggers(name: str) -> dict[str, dict[str, list[str]]]:
    """YAML 1.1 は `on` を真偽値として読むので、キーが True になる。"""
    raw = cast("dict[object, object]", yaml.safe_load(read(WORKFLOWS / name)))
    return cast("dict[str, dict[str, list[str]]]", raw[True])


def jobs(name: str) -> dict[str, dict[str, object]]:
    return cast("dict[str, dict[str, object]]", workflow(name)["jobs"])


def title_inputs() -> dict[str, str]:
    steps = cast("list[dict[str, object]]", jobs("pr.yml")["title"]["steps"])
    return cast("dict[str, str]", steps[0]["with"])


def test_タイトルの型はラベルの対応と同じ() -> None:
    assert title_inputs()["types"].split() == list(pr_label.TYPE_LABEL)


def test_説明の決まりは手元とCIで同じ() -> None:
    assert title_inputs()["subjectPattern"] == pr_label.SUBJECT


def test_区分のラベルは全部リリースノートの区分にある() -> None:
    drafter = yaml.safe_load(read(GITHUB / "release-drafter.yml"))
    shown = {lb for c in drafter["categories"] for lb in c["labels"]}
    assert set(pr_label.CATEGORIES) == shown | set(drafter["exclude-labels"])
    resolver = drafter["version-resolver"]
    versioned = {lb for k in ("major", "minor", "patch") for lb in resolver[k]["labels"]}
    assert set(pr_label.CATEGORIES) == versioned


def test_区分のラベルは全部リポジトリの設定にある() -> None:
    names = {lb["name"] for lb in json.loads(read(GITHUB / "settings" / "labels.json"))}
    assert set(pr_label.CATEGORIES) <= names


@pytest.mark.parametrize(
    ("title", "label"),
    [
        ("feat: 同時押しで英数を切り替える", "enhancement"),
        ("perf: 寝ているあいだの電流を減らす", "enhancement"),
        ("fix(ble): 左がつながらない", "bug"),
        ("feat(keymap): 英数とかなを同時押しで切り替える", "keymap"),
        ("feat(keymap)!: レイヤーの番号を並べ替える", "breaking"),
        ("ci: 検査を足す", "chore"),
        ("feat: add a combo for IME", "enhancement"),
    ],
)
def test_タイトルからラベルが1つ決まる(title: str, label: str) -> None:
    t = pr_label.parse(title)
    assert t is not None
    assert pr_label.label_of(t) == label


@pytest.mark.parametrize(
    "title",
    [
        "Add combo for IME",
        "feat: add a combo for IME.",
        "feat: 同時押しで英数を切り替える。",
        "feature: 同時押しで英数を切り替える",
        "feat:同時押しで英数を切り替える",
    ],
)
def test_決まりに合わないタイトルは通さない(title: str) -> None:
    assert pr_label.parse(title) is None


def test_キーマップを変えたらscopeはkeymap() -> None:
    t = pr_label.parse("feat: 同時押しで英数を切り替える")
    assert t is not None
    assert pr_label.keymap_error(t, ["config/aun44.keymap"]) is not None
    assert pr_label.keymap_error(t, ["src/accel.c"]) is None


HEADING = re.compile(r'"(## [^"]+)"')


def test_本文の検査が見る見出しは雛形にある() -> None:
    steps = cast("list[dict[str, str]]", jobs("pr.yml")["body"]["steps"])
    wanted = HEADING.findall(steps[0]["run"])
    template = read(GITHUB / "pull_request_template.md").splitlines()
    assert wanted
    assert [h for h in wanted if h not in template] == []


def test_必須の検査はどれもワークフローのジョブにある() -> None:
    ruleset = json.loads(read(GITHUB / "settings" / "ruleset-main.json"))
    required = {
        c["context"]
        for r in ruleset["rules"]
        if r["type"] == "required_status_checks"
        for c in r["parameters"]["required_status_checks"]
    }
    names = {
        str(job.get("name", job_id))
        for path in WORKFLOWS.glob("*.yml")
        for job_id, job in jobs(path.name).items()
    }
    assert required <= names, required - names


def test_スカッシュだけでマージする() -> None:
    repo = json.loads(read(GITHUB / "settings" / "repository.json"))
    assert (repo["allow_squash_merge"], repo["allow_merge_commit"], repo["allow_rebase_merge"]) == (
        True,
        False,
        False,
    )
    assert repo["squash_merge_commit_title"] == "PR_TITLE"
    ruleset = json.loads(read(GITHUB / "settings" / "ruleset-main.json"))
    pr = next(r for r in ruleset["rules"] if r["type"] == "pull_request")
    assert pr["parameters"]["allowed_merge_methods"] == ["squash"]


def test_ラベル付けはPRのコードを取り出さない() -> None:
    """pull_request_target は書き込みの権限を持つ。 PR 側のコードを動かすと乗っ取られる。"""
    for job in jobs("pr-label.yml").values():
        for step in cast("list[dict[str, dict[str, str]]]", job["steps"]):
            assert "ref" not in step.get("with", {})
            assert "repository" not in step.get("with", {})


@pytest.mark.parametrize("name", ["build.yml", "check.yml", "test.yml", "pr.yml"])
def test_ドラフトのPRではCIが走らない(name: str) -> None:
    assert "ready_for_review" in triggers(name)["pull_request"]["types"]
    assert all("draft" in str(job.get("if", "")) for job in jobs(name).values())


def test_Dependabotのタイトルは決まりに合い_ラベルも同じになる() -> None:
    update = yaml.safe_load(read(GITHUB / "dependabot.yml"))["updates"][0]
    title = pr_label.parse(
        f"{update['commit-message']['prefix']}: bump actions/checkout from 1 to 2"
    )
    assert title is not None
    assert update["labels"] == [pr_label.label_of(title)]
