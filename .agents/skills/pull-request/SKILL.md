---
name: pull-request
description: このリポジトリに変更を出す手順（ブランチ・検査・ドラフトの PR・Open）。PR を作るとき、変更を push する前、PR の検査（タイトル・本文・ラベル）が落ちたときに使う。
---

# 変更を出す

main へは PR のスカッシュでしか入らない。 **PR のタイトルが main の件名とリリースノートの 1 行になる。**
中の 1 つずつのコミットは消えるので、書き方は問わない。

```sh
git switch main && git pull
git switch -c <型/短い説明>      # 名前は問わない。 1 つの PR に 1 つの変更
# 変更する
task fmt                       # 整形
task check                     # 機械で見る決まりを全部（コミットの前にも同じものが走る）
git push -u origin HEAD
task pr -- --title 'feat(keymap): 英数とかなを同時押しで切り替える' --body-file <本文のファイル>
# 実機で確かめ終えたら
gh pr ready
```

1. **`task pr` はドラフトで作る。** ドラフトのあいだ CI は走らず、`gh pr ready` で Open にした時点で走る
2. **タイトルは `型(scope): 説明`**（句点やピリオドで終えない・言葉は問わない）。 `task pr` が作る前に確かめる

   | 型 | いつ | ラベル（自動） |
   |---|---|---|
   | `feat` / `perf` | 機能を足した・速さや電池持ちを良くした | enhancement |
   | `fix` | 不具合を直した | bug |
   | `docs` | 文書だけ | documentation |
   | `refactor` / `test` / `build` / `ci` / `chore` | 使う人に関わらない | chore（ノートに出ない） |
   | `(keymap)` | キーマップの既定を変えた（**`config/*.keymap` を触ったら必須**） | keymap |
   | 型の後ろに `!` | 焼き直したあとに作業が要る（ペアリングのやり直しなど） | breaking |

3. **本文は `.github/pull_request_template.md` を写して埋める。** 見出しは「本文」の検査が見る
4. **ラベルはタイトルから CI が付ける。** 手で付ける必要はない

## 検査が落ちたとき

| 落ちた検査 | 直し方 |
|---|---|
| `check` | 手元で `task check`。 整形の差なら `task fmt` |
| `タイトル` | `gh pr edit --title '…'`。 直すと自動で走り直す |
| `本文` | 雛形の見出しを戻す |
| `ラベル` | キーマップを変えたのに scope が keymap でない。 タイトルを直す |
