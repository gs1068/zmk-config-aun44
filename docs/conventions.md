# 規約

このリポジトリでファームを書くときの決まり。 **守れているかは `task check` が確かめる**（中身は `.pre-commit-config.yaml`。 コミットの前と GitHub Actions の `Check` も同じ）。
検査で確かめられない決まりには「（目で見る）」と書いてある。

```sh
task check   # 機械で見る決まりを全部。push の前に通す
task fmt     # 整形し直す
task build   # build.yaml の全部を組み、効いていない設定が無いか確かめる
task test    # C の計算のテスト（ztest）と、左右とパソコンを BLE で繋いだ模擬で画面と打鍵を照合する
```

ファームに関わるファイルを変えた push では、`task build` と `task test` を pre-push のフックが回す（`task setup` が入れる）。

## 1. 一次情報を 1 か所に置く

同じ値は 1 か所にだけ書く。 2 か所にあると片方だけ直してずれる。

| 何を | どこに | 読む側 |
|---|---|---|
| 組むファームの組み合わせ | `build.yaml` | GitHub Actions・`tools/build.py`（`task build`） |
| 計測用のファーム | `tools/build.py` の `DIAG` | `task build:diag` |
| 依存（ZMK・Zephyr・モジュール）の版 | `config/west.yml`（**コミットで固定**） | west |
| レイヤーの番号 | `boards/shields/aun44/aun44.dtsi` の `#define` | キーマップ・右の overlay |
| キーの位置の名前 | `config/aun44_positions.h` | キーマップのコンボ |
| 左右共通の設定 | `config/aun44.conf` | 左右 |
| 片側だけの設定 | `boards/shields/aun44/<シールド>.conf` | その側。右と中身が同じシールド（main の配列・はんだチェック用）は `aun44_right.conf` を共有する（リンク） |
| ボールの向き・速さ・スクロールの初期値 | 右の overlay の `mouse_runtime_input_processor` / `scroll_runtime_input_processor` | ファーム |
| ピン・キーの並び・物理配置 | シールドの「自動生成」のブロック（設計の側で基板と同じ元から生成したもの） | シールド |

## 2. 直書きしない

- **レイヤーは名前で指す。** `<MOUSE>`・`<(1 << SCROLL)>`。番号を書かない（検査）
- **キーの位置は名前で指す。** `key-positions = <LT4 LT3>`。番号を書かない（検査）
- **C の数は名前を付けた定数にする。** レジスタの番地・時間・大きさは `#define` か `static const`（目で見る）
- **Python の数も名前を付ける。** ruff の `PLR2004`（マジックナンバー）が落とす。テストの期待値だけは直に書いてよい
- **ピンは「自動生成」のブロックから動かさない。** 生成物が誤っているときは、ブロックの後ろ（「ファームの持ち物」）で上書きし、理由を書く（目で見る）

## 3. 原因の側で直す

**合わないものを、見えている側で打ち消さない。**

- エンコーダーの向きが逆なら、**左の overlay で A と B を入れ替える。** キーマップで上げ下げを逆に書かない。
  時計回り（`cw`）は上げる・進む側（検査）
- ボールの向きが逆なら、`mouse_runtime_input_processor` の `x-invert` / `y-invert` で直す。測る道具はその設定を読む
- 設定が効かないなら、効かない理由を突き止める。**`task build` は Kconfig が捨てた設定で落ちる**
  （`was assigned the value ... but got`）。警告を消すために設定を消さない

### 定番から外れない

足す前に、ZMK・Zephyr・既存のモジュールに同じ働きが無いかを調べ、あればそれを使う。

外れた書き方は組めて動くので気づきにくく、ZMK を上げたときに黙って効かなくなる。
次の書き方は、理由と「いつ外せるか」を `tests/repo/test_upstream.py` の一覧に載せたものだけ通る（検査）。

- リンクのときに関数を差し替える（`--wrap`）
- よそのドライバを `src/` に写して持つ（定番は `config/west.yml` のモジュール。 直すなら元のドライバへ出す）
- マイコンのレジスタを直接読む（`hal/nrf_*.h`）
- ZMK の内側のヘッダを読む（これは一覧に載せても通らない）
- zmkfirmware 以外の ZMK を使う
- ZMK・Zephyr が受け持つ仕事を自分で呼ぶ（電源を落とす・接続の間隔を変える・画面への書き出しを差し替える・ブートローダーに入る）

## 4. DYA Studio で変えられるものはそちらに寄せる

キットの購入者が再ビルドしなくても変えられるようにしておく。

| 変えたいもの | 部品 |
|---|---|
| ボールの速さ・向き・自動で入る MOUSE | `mouse_runtime_input_processor` |
| スクロール | `scroll_runtime_input_processor`（効くレイヤーで切り替える） |
| エンコーダー | `rsr_*`（`zmk,behavior-runtime-sensor-rotate`）。`inc_dec_kp` を使わない（検査） |
| コンボ・マクロ・タップダンス | DYA Studio で作る。キーマップに書くのは出荷時の既定だけ |

**一緒に要る設定は `tools/build.py` の `REQUIRES` / `FORBIDS` に書く。** 組んだ `.config` で確かめる。
例: エンコーダーの部品には `CONFIG_ZMK_BEHAVIOR_LOCAL_IDS_IN_BINDINGS` が要る。中央では Studio のロックを入れない。

## 5. C（`src/`・`tests/drivers/`）

- **整形は clang-format**（ZMK と同じ `.clang-format`）。手で揃えない（検査）
- 1 ファイル 1 役。`Kconfig` の 1 つの `config AUN44_*` で入り切りし、`CMakeLists.txt` で同じ名前の条件で足す（検査）
- 計測用のコードは本番に入れない（検査）。`depends on ZMK_USB_LOGGING` にする
- **計算は ZMK・Zephyr に依存しないファイルに切り出し、`tests/unit/` の ztest で PC の上で確かめる**（例: `src/accel.c` と `tests/unit/accel`）。ZMK につなぐファイルは薄くする。 ZMK・Zephyr を読まないファイルにテストが無いと落ちる（検査）
- 関数は短く、名前で役目が分かるようにする。 分岐の数（循環的複雑度）10 まで・50 行まで・引数 6 つまで（検査・lizard）。 ファイルは 500 行まで（検査）。 コメントは §10
- ZMK・ドライバの関数を使うときは、その版のヘッダで名前を確かめる（例: ZMK main では `zmk_endpoint_*`）

## 6. devicetree・Kconfig

- 「自動生成」のブロックは手で書き換えない。直すのは設計の側の生成器（目で見る）
- 自分で足すノードは「ファームの持ち物」の側に置き、**なぜ要るか**を書く（目で見る）
- Kconfig の既定値はシールドの `Kconfig.defconfig` に書く。モジュールの `Kconfig` に書いた既定値は負ける
- `imply` されている設定は `.conf` で明示しないと外れない（例: `ZMK_STUDIO_LOCKING`）

## 7. Python（`tools/`・`tests/`）

- **ruff（lint と整形）と mypy（strict）を通す**（検査）。設定は `pyproject.toml`
- 複雑さ（10 まで）・無効にしたコード・使っていないコード・重複も落ちる（検査・ruff の `C90` と `ERA`・vulture・pylint）
- 依存は `pyproject.toml` に書く。`uv run --with` で足さない（検査）
- 共通の処理はモジュールに切り出す（USB のログを読むのは `tools/usb_log.py`）
- `tests/ble/run.py` は Docker の中の Python 3.12 で動く。3.12 で書ける構文に留める

## 8. 依存を上げる

- `config/west.yml` は**全部コミットで固定**する（検査）。枝の名前で指さない
- 組み合わせは DYA2（同じ fork で動いているキーボード）の設定に揃える。1 つだけ上げない
- 上げたら `task build`・`task test`・実機での確認（DYA Studio の各欄が開くか、キー・ボール・エンコーダー）を通す

## 9. 確かめ方

- テストは毎回まっさらから組む（`-p always`・検査）。前のビルドを使い回すと、設定の変更を拾わずに通る
- スナップショットを `task test:accept` で書き換える前に、差分を 1 行ずつ読む。説明できない違いは不具合として直す

**「組めた」は「動く」ではない。** 機能を足したら、その機能を実機で 1 回使って確かめる。
確かめる手順は、変更と一緒に書いて渡す。

## 10. コメントと文書

- **個人名を書かない**（公開リポジトリ）。参照が要るときはリポジトリやキーボードの名前で書く（検査）
- **コメントはできるだけ書かない。** 名前と構成で伝える。 残すのは、消すと次の人が壊す制約だけ。 1 つにつき 1 行で、経緯・表・強調は書かない。 3 行以上は続けない（検査。 著作権の表示とキーの並びの図は別）
- **文書に書く場所は `` ` `` で囲む。** 実在するかを確かめる（検査）。 ほかのリポジトリの場所は、前に「ZMK の」のように持ち主を書く

## 11. 変更の出し方

**main へは PR のスカッシュでしか入らない**（`.github/settings/` を `task repo:settings` で当てる。 ruleset が main への直接の push を止める。 リポジトリの管理者だけは、PR の上で必須の検査を外してマージできる）。
手順は `.agents/skills/pull-request/SKILL.md`。

- **PR のタイトルが main の件名とリリースノートの 1 行になる。** `型(scope): 説明`（`pr.yml` の「タイトル」の検査）。
  型は Conventional Commits（ZMK と同じ）。 説明の言葉は問わない
- **PR の中の 1 つずつのコミットは消える。** 書き方は問わない
- **PR はドラフトで作る**（`task pr`）。 ドラフトでは CI が走らない。 確かめ終えて Open にした時点で走る
- 本文は `.github/pull_request_template.md` の見出しを残して埋める（「本文」の検査）
- main の件名には PR のタイトルだけが入り、本文やトレーラーは入らない（スカッシュの本文は空）
- Dependabot の PR は、タイトル・本文・ラベルの検査の対象から外してある。 タイトルは `ci: bump …` の形で出る（`.github/dependabot.yml`）

### ブランチ

GitHub Flow。 長く残るブランチは `main` だけ。

| | |
|---|---|
| `main` | いつでも組めて配れる状態に保つ。 リリースはここから出す（§12） |
| 作業のブランチ | `main` から切り、1 つの PR に 1 つの変更。 マージすると自動で消える |
| 名前 | 問わない。 迷ったら `型/短い説明`（例: `fix/encoder-direction`） |
| `main` に追いつく | PR の「Update branch」でよい。 途中のコミットはスカッシュで消えるので、マージでもリベースでもかまわない |
| 作らないもの | リリース用・版ごと・開発用（`develop`）のブランチ。 版はタグ（§12）と `guide/v<N>/`（§13）で分ける |
| fork から出すとき | 同じ。 fork の `main` ではなく、作業のブランチから PR を出す |

## 12. リリース

**人がするのは、下書きの Release を Publish することだけ。** ラベル・版の番号・ノート・タグ・`.uf2` の添付は自動。

```
PR（タイトルの型でラベルが付く）→ main にスカッシュ → Release の下書きが書き直される
  → GitHub の Releases で下書きを Publish（タグもここで作られる）→ .uf2 が添付される
```

| タイトル | ラベル | 版 | ノート |
|---|---|---|---|
| 型の後ろに `!` | `breaking` | major | 先頭に出す（焼き直したあとに作業が要る） |
| `…(keymap):`（`config/*.keymap` を触ったら必須） | `keymap` | minor | 「初期状態に戻す」で反映と添える |
| `feat` / `perf` | `enhancement` | minor | |
| `fix` | `bug` | patch | |
| `docs` | `documentation` | patch | |
| `refactor` / `test` / `build` / `ci` / `chore` | `chore` | patch | 出さない |

対応は `tools/pr_label.py`、ノートは `.github/release-drafter.yml`、添付は `.github/workflows/release.yml`。

## 13. 版（製品 v1・ファーム v0.2.0）

**版は 2 種類あり、形で見分ける。**

| 版 | 名前 | 一次情報 |
|---|---|---|
| 製品（基板・ガイド） | `v1`・`v2`（数字 1 つ） | 基板に `aun44 L rev1` と刷ってある番号 |
| ファーム | `v0.2.0` など（数字 3 つ） | §12 のラベルで自動。 札（git tag）はこれだけ |
| ケース | 持たない | 基板が同じならケースだけの変更は同じ版の中の更新 |

買う人は、基板に刷ってある `rev<N>` と同じ番号の版（`v<N>`）のガイドとファイルを選ぶ。 前の版で作り途中の人のガイドとファイル名は変えない。

| 物 | 版の分け方 |
|---|---|
| ガイド | `guide/v<N>/`（`mkdocs.yml` と `docs/`）。 全部の版を `main` に置く。 共通の見た目は `guide/mkdocs.base.yml` |
| 公開 | `tools/guide_site.py` が全部の版を `site/v<N>/` に並べ、ページ上部で切り替える。 入口はいちばん新しい版へ送る |
| 絵 | 設計の側で版ごとに `guide/v<N>/docs/img/` へ書き出す。 キーマップの絵はいちばん新しい版へ |
| ファーム | 1 つの Release に全部の版の `.uf2` を並べ、版はファイル名で分ける。 いまの名前は v1 のもので変えない。 v2 からは `artifact-name` に版を入れる（例 `aun44_v2_left`） |

ガイドに書いた `.uf2` の名前は `build.yaml` と照らす（`tests/repo/test_guide.py`）。

**次の版を始めるとき:**

1. `guide/v1/` を `guide/v2/` に写し、`mkdocs.yml` の `site_name`・`site_url`・`edit_uri` を v2 にする
2. v2 のシールドを `build.yaml` に足し、`artifact-name` に版を入れる。 v1 の組み合わせは消さない
3. v2 のガイドを書き替える。 v1 のガイドは直すときだけ触る
