# 開発者向けの資料

ファームの作りと、手元での組み方・測り方。 組み立てる方は [ビルドガイド](https://gs1068.github.io/zmk-config-aun44/) を、書き方の決まりは [conventions.md](conventions.md) をご覧ください。

## キーマップ・トラックボール・コンボを変えたい（フォーク不要）

**[DYA Studio](https://studio.dya.cormoran.works/) を Chrome / Edge で開いて、USB か Bluetooth で右半体に繋ぐ。**
その場で編集でき、キーボードに保存される。**再ビルドもフォークも GitHub アカウントも要らない。**
**[Netlify に置かれた DYA Studio](https://dyastudio-te9no.netlify.app/keymap) にも対応している。** 開き方と使い方は同じ。
ZMK 公式の [ZMK Studio](https://zmk.studio/) でもキーの割り当ては変えられるが、文字以外のキーは名前が出ない。

| 欄 | 変えられるもの |
|---|---|
| キーマップ | キーの割り当て・レイヤー・エンコーダー（レイヤーごと）・コンボ・マクロ・タップダンス |
| トラックボール | 感度・スクロールの量と向き・ボールを動かすと MOUSE に入る時間・軸のスナップ |
| 接続 | 接続先の名前・切り替え・消去・OS ごとの既定のレイヤー |
| 設定 | スリープまでの時間など。「すべての設定をリセット」でファームの既定に戻る |
| 診断 | ファームの版・キーのチャタリング・フリーズやクラッシュの記録 |

**ロックは切ってある。** 既定では `&studio_unlock` を割り当てた物理キーを押さないと
編集できないが、**置き忘れると再フラッシュするまで編集不能**になるため無効にした。

**ファームの既定はこのリポジトリのファイル**（`config/aun44.keymap`・右の overlay）。
DYA Studio で変えた値はキーボードの中にだけ残り、ここには戻らない。

## ファームを書き込む

どの `.uf2` をどちらに書くかと、書き込み待ちにする方法は [ビルドガイドの「ファームを書き直す」](https://gs1068.github.io/zmk-config-aun44/v1/firmware/) にある。
`.uf2` は [Releases](https://github.com/gs1068/zmk-config-aun44/releases) から落とせる（ログイン不要）。 push するたびに Actions の Artifacts にも出るが、ログインが要り 90 日で消える。

手元で組んだ版は、USB で挿して `task flash` で書く。 USB のシリアルを 1200 bps で開いて閉じる合図でブートローダーに入れ（`src/uf2_touch.c`）、いま入っているファームで右か左かを見分けて `build/` の版を書く。 左右を挿したままなら両方書く。 計測用の版は `task flash -- --right <UF2>` で差し替える。

組んだあと動かないときの切り分けは、ビルドガイドの [「困ったとき」](https://gs1068.github.io/zmk-config-aun44/v1/trouble/) にある。

## ピン割り当て

**手で書いていない。** 設計の側で基板と同じ元から生成したものを写している。 **ここで書き換えると基板とずれる。**

| | 左 | 右 |
|---|---|---|
| 行 0-3 | D2〜D5 | P1.03 / D1 / D4 / D5 |
| 列 0-6 | D0 / P0.15 / D1 / P0.19 / P1.01 / D6 / D10 | D6 / D8 / D7 / P1.05 / D9 / P1.07 / D10 |
| エンコーダー A/B | P1.05 / P1.03 | — |
| センサー SCK/SDIO/NCS/MOT | — | P0.02（D0）/ P0.19 / P0.28（D2）/ P1.01 |
| nice!view CS/MOSI/SCK | — | P0.29（D3）/ P0.10 / P0.09 |
| ホール素子（重ねたら寝る） | D9（P1.14） | P0.15 |

**`&xiao_spi`（spi2）と `&xiao_i2c`（i2c1）は無効化してある。** Zephyr の既定が有効なままだとマトリクスのピンを奪う。**ピン名は正しいままなので基板側の検査では気づけない。**

## 3線 SPI

PAW3222 の `SDIO` は入出力兼用。**pinctrl で MOSI と MISO に同じピンを指す。**

```dts
psels = <NRF_PSEL(SPIM_SCK,  0, 2)>,
        <NRF_PSEL(SPIM_MOSI, 0, 19)>,
        <NRF_PSEL(SPIM_MISO, 0, 19)>;   /* ← 同じ */
```

## 画面（nice!view）

`src/status_screen.c`。160 × 68 の白黒。
ケースの窓は表示の範囲より狭いので、読ませる絵は端から `PANEL_MARGIN`（`src/panel_window.h`）より内に置く。 主画面がはみ出すと `tests/repo/test_screen.py` が落ちる。

```
┌──────────────────────────────────┐
│ NUM                         BT1  │  キーのレイヤー ／ 接続先（USB のときは USB）
│ ○ SCROLL                ✕  CAPS  │  ボールのモード（POINT / SCROLL）／ 切れている印 ／ Caps Lock
│──────────────────────────────────│
│ L ▮▮▮▮▁▁▁▁▁▁ 42   ⚡ ▮▮▮▮▮▮▮▮▮ 95  │  左右の電池。充電中は L / R が ⚡
└──────────────────────────────────┘
```

| 欄 | 出し方 |
|---|---|
| レイヤー | キーのレイヤーだけ。**MOUSE・SCROLL は出さない**（MOUSE はボールを転がすたびに 0.3 秒入るので、出すとちらつく） |
| ボール | SCROLL に入っているときだけ変わる。ふだんは POINT |
| 接続先 | `BT1`（24 の字）。繋がっていれば印は無し ／ 下の段に `✕` ペアリング済みで切れている ／ `?` ペアリング待ち ／ USB のときは `USB` |
| Caps Lock | パソコンが知らせてくる状態。オンのときだけ白抜きの札 |
| 電池 | 残量（% の数字だけ）。左が繋がっていないときは `--` |
| 充電中 | `L` / `R` が `⚡` になる。左の状態は ZMK の入力の中継（`zmk,input-split`）で右へ届く（下の「充電の状態」） |

**触らなくなって 30 秒で画面の更新を止める。絵は消えない**（メモリ液晶）。キーを押すと描き直す。
**ディープスリープの前に `SLEEP` の絵に描き替える。** 寝ている間に古い残量を出し続けないため。

**nice!view は基板に 180° 回して載る。**パネルへ送る絵は全部 180° 回す（`src/panel_flip.c`）。

**部品と字の下書きは LVGL のメモリ（`LV_Z_MEM_POOL_SIZE`）に載る。** 足りないと部品が作れずに落ちるか、字の枠が砂嵐になる（LVGL は下書きが取れたかを確かめずに描く）。部品を足したら `task test` で確かめる。

### 起動の演出

電源を入れると 2〜4 秒の演出を流し、名前とファームの版を出してからふだんの画面に替える。
ふだんの 6 本から起動ごとに乱数で選び、44 回に 1 回は当たりを出す（絵は README）。
**ディープスリープから起きたときは流さない**（起きるのも再起動。チップのリセットの理由で見分ける・`status_screen.c` の `woke_from_sleep`）。

| ファイル | 役目 |
|---|---|
| `src/splash.c` | どれを出すか・場面の表・名前と版などの共通の部品 |
| `src/splash_motion.c`・`splash_reveal.c`・`splash_jackpot.c` | 場面（1 本 = 描く関数と、止まる時刻） |
| `src/splash_canvas.c` | 1 ビットの画面に描く道具 |
| `src/splash_font.c` | 字の点の並び（`task splash:font` が書き出す） |
| `src/splash_panel.c` | 40 ms ごとに描いてパネルへ送る（ZMK とつなぐ所） |

**LVGL の部品で組まず、パネルへ直接書く。** 毎コマ画面全体が変わり、LVGL の部品ではメモリ（`LV_Z_MEM_POOL_SIZE`）が足りない。
LVGL には空の画面を出しておき、LVGL が描き直さないようにする。 前のコマと同じ絵は送らない。

場面は ZMK に依存しないので、PC の上で確かめる。 `tests/unit/splash`（どれも最後は名前と版で止まる・当たりの割合）と、
`task splash:preview`（ファームと同じ C を動かして GIF にする）。 試験（`tests/ble`）は `CONFIG_AUN44_SPLASH_OPENING` で 1 本に固定する。

## LED（XIAO の RGB）

`src/status_led.c`。**電池のときは一瞬だけ光らせて消す。** 点けっぱなしにするのは USB を挿しているあいだだけ。

| いつ | 光り方 |
|---|---|
| USB を挿していて、充電中 | 赤（点けっぱなし） |
| USB を挿していて、充電が終わった・**電池が繋がっていない・電源スイッチが OFF** | 緑（点けっぱなし） |
| 起動した直後 | 残量の色を 0.5 秒 |
| Sys レイヤーの D（`&bat_led`）を押した | 残量の色を 1 秒（**左右とも**。それぞれ自分の残量） |
| 電池で 10% 未満 | 30 秒ごとに赤を 0.1 秒 |
| それ以外 | 消える |

**残量の色は 3 段。** 50% 以上が緑、20% 以上が黄、それ未満が赤。

**パソコンには残量を報告しない。** 残量は電池の電圧から出した目安で、充電中は高く、打鍵中は低く出る。
ずれた数字を OS の画面に出さず、LED の 3 色と nice!view で出す（`aun44_right.conf` の `CONFIG_BT_BAS`）。
前の版のファームで繋いだことがあり、OS に残量が残って見えるときは、OS で一度登録を解除して繋ぎ直す。

**すぐ脇の小さい赤（CHG0）は別物。** 充電 IC が直接点けていて、ファームとは関係なく充電中に光る。

**充電中を示すのは充電の最初の 1 回だけ。** 満充電のあとに少し減って充電し直しても赤には戻らない。
電源スイッチの入れ切りは充電 IC から見ると電池の抜き差しなので、入れ直すとまた赤から始まる。

## 充電の状態

`src/charge_state.c`。USB の有無（VBUS）と充電 IC の合図（CHG）を 1 秒ごとに読み、
**充電の状態を入力として出す**（`aun44,charge-state`）。 LED の色と右の画面の `⚡` はこれを見る。

| 状態 | LED | 画面 |
|---|---|---|
| USB なし | 消える | `L` / `R` |
| 充電中 | 赤 | `⚡` |
| 充電が終わった（電池が無い・電源スイッチが OFF も同じ） | 緑 | `L` / `R` |

- **挿してから 2 秒ほどで決まる。** 抜き差しの瞬間の揺れでは変えない（`src/charge_filter.c`・`tests/unit/charge`）
- **左は右へ中継する**（`aun44.dtsi` の `left_charge`・`zmk,input-split`）。中継は ZMK_POINTING の中にあるので、左でも入れる
- **変わったときだけ送る。** 左は加えて、右と繋がってから 5 秒後に今の状態を送り直す（右が取りこぼした分）。**周期的には送り直さない。** 右は届いた入力をすべて操作とみなして寝る時計を戻すので、送り直すと左を USB に挿しているあいだ右が寝ない
- **USB が来たとみなすのは、VBUS が 5 秒続いてから。** 電池だけのときの VBUS の短い瞬きのたびに出すと、寝る時計が戻り続けて寝られない

## 電池持ち

**右は左右の接続のまとめ役（中央）で、ボールと画面も持つ。** 何もしないと右だけが先に減るので、右を休ませる仕組みを入れている。

| 仕組み | どこ | 効く場面 |
|---|---|---|
| 触っていない間、左右の接続の間隔を 15 → 30 → 60 → 120 ms（15・30・60 秒後）に伸ばす。 打っている間も 15 ms（ZMK の既定の 7.5 ms の半分の電波）。キー・エンコーダー・ボールで即座に戻す | `src/split_idle.c`（右） | 起きていて手を止めているあいだ。いちばん長い |
| 30 秒探して左が見つからなければ、探す頻度を 60 ms ごと 30 ms → 640 ms ごと 30 ms に落とす | `src/radio_backoff.c`（右） | 左が寝ている・電源 OFF・電池切れ |
| パソコンは最初の 30 秒を 20 ms で呼び、繋がらなければ 1〜1.2 s に落とす | `src/radio_backoff.c`（右） | パソコンを閉じた・離れた |
| 使っていない外付けフラッシュを起動直後に眠らせる | `src/flash_sleep.c`（左右） | 起きているあいだずっと |
| ディープスリープの前にエンコーダーのプルアップを外す | `src/encoder_sleep.c`（左） | 寝ているあいだ |
| ディープスリープの前にボールのセンサーを Power down にする。 ZMK が寝る前にデバイスを止めると、ドライバが自分で書く。 runtime PM を入れると ZMK が止めなくなるので入れない（`tools/build.py` の `FORBIDS`） | `src/paw3222.c`（右） | 寝ているあいだ |
| 左右を磁石で背中合わせに重ねたら、ホール素子で知って 1 秒後に寝る。 重ねて寝たあいだはキーでは起きず、離すと起きる（ZMK の soft-off）。 離して起きたのに 3 分触られなければ、キーで起きる形で寝直す。 寝る途中で重ね・離しが変わったら再起動して起き直す（起こす割り込みを切ったまま寝ると起きられない）。 重ねたまま起きたときと USB を抜いたときも判定し直す。 ボールのセンサーは SPI より先に止める（soft-off は並びの順に止める） | `src/stack_sleep.c`・`src/stack_wake.c`（左右） | 鞄に入れたとき |
| 起きた直後、送り先（右はパソコン、左は右）が知らせを受けると言うまで、押したキーを預かって順に流す。 起こしたキーが消えない。 起動から 10 秒・16 打まで | `src/wake_keys.c`・`src/key_hold.c`（左右） | キーで起こしたとき |
| USB は VBUS が 5 秒続いてから認める。電池だけのときの瞬きで寝る時計を戻さない | `src/charge_filter.c`（左右） | 電池だけで置いたとき |
| 画面の更新のタイマーを 50 ms にする | `build.yaml`（nice!view 付きの右） | 起きて動いているあいだ |
| 触らなくなったら画面の更新を止める | `Kconfig.defconfig`（`ZMK_DISPLAY_BLANK_ON_IDLE`） | 手を止めているあいだ |

- **伸ばした状態で最初に押した左のキー 1 つだけ、最大 120 ms 遅れる。** 右のキーとボールは遅れない。USB のあいだは伸ばさない
- **左の探し方の 640 ms は、左が起きた直後の強い呼びかけ（1.28 s）の間に 2 回耳を開ける間隔。** キーで起こした左は 1 秒以内に見つかる
- **ZMK の中は触らない。** 探す・呼ぶ関数はリンクのときに差し替える（`CMakeLists.txt` の `--wrap`）

**やらないこと**

- nice!view の極性反転（33 ms）は伸ばさない：3 V 版のパネルは COM の周波数が 27〜32.5 Hz と決まっている（LS013B7DH03 のデータシート 表 6-3-1）
- 無線の時計の精度（`CLOCK_CONTROL_NRF_K32SRC_50PPM`）は詰めない：XIAO の水晶の精度が確かめられていない。実物より小さく見積もると接続が切れる

## 手元でビルド・テストする

要るのは Docker と [Task](https://taskfile.dev/) と [uv](https://docs.astral.sh/uv/) だけ。ZMK 一式は Docker のボリュームに置く。

```sh
task setup   # 初回と config/west.yml を変えたとき（数 GB）
task check   # 整形・静的検査・型・リポジトリの規則（[conventions.md](conventions.md)）
task build   # build.yaml の全部を build/ に出す（task build -- aun44_right_NO_niceview で 1 つだけ。名前は build.yaml の artifact-name）
task test    # 左右を BLE で繋いだ模擬（BabbleSim）で、右の画面を照合する
```

**書き方の決まりは [conventions.md](conventions.md)。** `task build` は、組めても効いていない設定
（Kconfig が捨てた設定・一緒に要る設定の抜け）があると落ちる。

`task test` は左右のファームを PC 上で動かし、**左の残量が BLE で右に届き、右の画面に描かれるまで**を確かめる。
画面は描かれた画素をそのまま文字の絵にしてスナップショット（`tests/ble/*/snapshot.log`）と照合する。
押さえている場面は 起動直後・左との接続・パソコンとの接続と Caps Lock・レイヤーとボールのモード・
MOUSE で表示が変わらないこと・左右の残量の変化・左右の充電中の印（左は中継）・左の切断（`L --`・充電中の印も消える）と再接続・ディープスリープ前の絵。

**ZMK がスリープを決める部分は模擬できない**（模擬のボードに電源断が無く `ZMK_SLEEP` が入らない）。
テストではスリープの通知だけを流して、絵の描き替えを確かめている。

## 実機で測る

本番とは別の、**USB のログに値を出す計測用のファーム**がある。測り終えたら本番を焼き直す
（ログを出すので DYA Studio は使えない）。右の配列は `RIGHT=aun44_right_main` で選ぶ。

```sh
task build:diag -- ball                           # build/aun44_right_ball.uf2: ボールのセンサーの読み
task ball                                         # ログを読み、ひと弾きごとに移動量をまとめる
task build:diag RIGHT=aun44_right_main -- trace   # build/aun44_{left,right}_trace.uf2: 充電と電池の電圧
```

| ファーム | 出すもの |
|---|---|
| `ball` | ボールが動いているあいだ 15 ms ごとに、センサーから読んだ移動量（`src/paw3222.c`）。向きの反転や加速を掛ける前の値 |
| `trace` | 1 秒ごとに、USB の有無・CHG・電池の電圧（ZMK の値と、分圧を入れた／切ったときの P0.31）・VDD（`src/charge_trace.c`）。**USB が無いあいだの値はためておき、挿すと吐く** |
| `sleep` | 左右の入力ごとの回数と最後に来た時刻（起動からの秒）、VBUS が来ていた区間（`src/sleep_trace.c`）。寝る時計を戻している入力を探す |
| `idle` | `sleep` に加えて、USB のあいだも左右の接続の間隔を伸ばす右。間隔が段ごとに伸びるかを USB のまま見る |
| `wake` | 寝るまでを 1 分にした右（`CONFIG_ZMK_IDLE_SLEEP_TIMEOUT=60000`）。寝る前の絵・起きたときの挙動を 15 分待たずに見る |

**`trace` は VBAT が 4.35V を超えて読めると充電を止める**（P0.13 を HIGH）。

## 踏んだ罠

| 症状 | 原因 |
|---|---|
| `Invalid SHIELD` | **`zephyr/module.yml` が無い。** `board_root: .` が無いと `boards/` が探索パスに載らない。`.gitignore` で `zephyr/` を丸ごと無視しないこと |
| `'reg' is marked as required` | `zmk,input-split` は `split_inputs` で包んで `#address-cells = <1>` を持たせ、`reg = <0>` を振る |
| nice!view が何も映らない | CS が `GPIO_ACTIVE_LOW` になっている。nice!view は **High で選択**（ZMK の nice_view_adapter も全ボードで `GPIO_ACTIVE_HIGH`）。生成物は High で出る |
| 白黒が逆に出る | **LVGL の黒はパネルの白。** LVGL は黒の画素に 1 を立て、`sharp,ls0xx` の MONO01 は 1 = 白。`status_screen.c` の `PANEL_WHITE` |
| 画面のコードがリンクできない | `zmk_split_central_get_peripheral_battery_level` は `ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING` が要る。Kconfig で `select` 済み |
| 画面の設定（白黒 1 bit など）が効かない | **モジュールの `Kconfig` に書いた既定値は負ける。** 既定値は先に読まれたものが勝ち、モジュールは Zephyr の LVGL より後に読まれる。シールドの `Kconfig.defconfig` に書く（ZMK の nice_view と同じ）。テストの `central.conf` にも同じ値 |
| DYA Studio でエンコーダーの割り当てを変えると、回しても何も起きない | `CONFIG_ZMK_BEHAVIOR_LOCAL_IDS_IN_BINDINGS` が要る。DYA Studio で変えた割り当ては動作の番号で保存され、無いと番号から動作を引けない。ファイルの初期値のままなら動くので気づきにくい |
| エンコーダーを時計回りに回すと ZMK は反時計回りと受け取る | 生成物の a-gpios は EC12E の A 端子のピン（P1.05）で、A 端子を a-gpios に置くと ZMK の向きと逆になる（実機で確かめた）。左の overlay の「ファームの持ち物」で A と B を入れ替えてある。**キーマップ側で上げ下げを逆に書いて合わせない** |
| 右に `EC11 was assigned the value` の警告 | エンコーダーのドライバの設定を左右共通の `config/aun44.conf` に書いていた。左の `aun44_left.conf` に置く |
| nice!view の文字の線が途切れて読めない | LVGL 9 は白黒にするとき明るさ 127 を超えた画素だけを残す。文字を LVGL の白で描くので細る。`CONFIG_AUN44_STATUS_SCREEN_I1_THRESHOLD`（95）で下げてある |
| `task test` のパソコン役や ztest が Kconfig の警告で止まる | 素の Zephyr のアプリが ZMK のモジュールを読む。`tests/west_env.py` の `plain_zephyr_modules()` で外して組む |
| Zephyr の UART が組めない（`half_duplex`） | 有線の左右接続用の Zephyr の枝。aun44 は使わない。Zephyr は ZMK の fork が指すものを使う |
| 画面を組み立てる途中で落ちる | LVGL のメモリ（`LV_Z_MEM_POOL_SIZE`）切れで部品が NULL。区画 20 個は共有のスタイルにし、大きさはシールドの `Kconfig.defconfig` で決めてある |
| テストで `ZMK_SLEEP` が入らない | `nrf52_bsim` に `HAS_POWEROFF` が無い。スリープの通知だけ `aun44,test-sleep` で流す |
| 「青」の LED が緑で光る | **Zephyr の XIAO のボード定義は Plus と色が違う。** Plus は 赤 P0.26・緑 P0.30・青 P0.06（Seeed の回路図）。`led0` / `led2` のノードで指す（`src/xiao_plus.h`） |
| CHG を読むと電流が増える | P0.17 をプルなしの入力にすると 50〜400µA 増える（Seeed のフォーラム）。**プルアップして読む** |
| ホール素子のピンの割り込みが HFCLK を回し続ける | エッジ割り込みは `sense-edge-mask` に入れないと GPIOTE の event mode になる。生成物がマスクに入れてある。SENSE のまま寝ると逆向きの SENSE が残り、重ねるのをやめた瞬間に起きるので、`src/stack_sleep.c` が寝る前に起こす向きの LEVEL に付け替える。 付け替えた後で向きが変わったら、割り込みを切らずに再起動する |
| 電池だけなのに寝ない | 電池だけのときに VBUS を短く読むと、充電の状態の入力が出るたびに寝る時計が戻る。USB は 5 秒続いてから認める（`CHARGE_PLUG_POLLS`） |
| 寝ているあいだもボールのセンサーが動く | PAW3222 のドライバは ZMK が寝る前にデバイスを止めるときに Power down を書く。 ZMK は runtime PM が入ったデバイスを止めないので、`CONFIG_PM_DEVICE_RUNTIME` を入れると止まらない（`tools/build.py` の `FORBIDS`） |
| 左の計測用の版で USB の口が 2 つ並ぶ | ログのスニペットのシリアルと、書き込みの合図用のシリアル（左の overlay）。計測用は `tools/diag/left_log.overlay` で合図用を消す |
| 電池だけのときのログが取れない | USB が無いとログは出ない。`trace` はためておき、USB があるあいだ 10 秒ごとに吐き直す |
| `task test` が構成で落ちる（`Linux.aarch64.cmake`） | `nrf52_bsim` は 32 bit の x86 向け。テストは `--platform linux/amd64` で回す |
| 画面の絵の行が化ける | 模擬のコンソールは長い行を折る。絵は ASCII だけで出す（`tests/drivers/test_display.c`） |

## 構成

| | |
|---|---|
| 中央 | **右**（トラックボールと nice!view がある側）。DYA Studio が応答するのも右 |
| 設定ファイル | 右の 2 つの配列は `aun44_right.conf` を共有する（`aun44_right_main.conf` はリンク）。左は `aun44_left.conf`。左右共通は `config/aun44.conf` |
| 右の配列 | **2 つ**。`aun44_right` = nice!view の配列（既定）／ `aun44_right_main` = main の配列（親指行 col4 あり・nice!view なし）。**キーの番号は揃えてある**ので、キーマップも左のファームも共通 |
| ペリフェラル | 左（エンコーダー。回転は ZMK が中央へ中継する） |
| トラックボール | 右の overlay でリスナーに**直結**（中継のノードは要らない）。処理は `mouse_runtime_input_processor` → `scroll_runtime_input_processor` → 加速（`src/input_processor_accel.c`）。前の 2 つは DYA Studio から変えられる |
| ボールのセンサー | **PAW3222**（`src/paw3222.c`・`pixart,paw3222`）。センサー基板に載り、FFC で右の J2 へ。 DYA Studio に専用の欄は無い |
| 3 線 SPI | pinctrl の **MOSI と MISO に同じ P0.19** |
| LED | `src/status_led.c`。USB のあいだは充電中が赤・終わったら緑。電池のときは起動時・`&bat_led`（Sys の D）・10% 未満でだけ一瞬光る。XIAO の中のピンは `src/xiao_plus.h` |
| 電池の残量 | **パソコンへは報告しない**（右の `CONFIG_BT_BAS=n`）。左は右へ渡すために電池サービスを残す |
| 計測用のファーム | `task build:diag -- ball` / `trace` / `sleep` / `idle`（「実機で測る」）。本番には入れない（`CONFIG_AUN44_CHARGE_TRACE` / `CONFIG_AUN44_SLEEP_TRACE` / `CONFIG_AUN44_SPLIT_IDLE_ON_USB`） |
| 書き込み | `task flash`（リセット不要・`.agents/skills/flash`） |
| nice!view | `src/status_screen.c`（レイヤー・ボールのモード・接続先・Caps Lock・左右の電池）。ZMK の `nice_view` シールドは使わない（`nice_view_spi` 前提で、ピンが違う）。ボールのレイヤーの番号は右の overlay の `aun44,status-screen` が渡す |
| テスト | `tests/ble/`（ケース）・`tests/drivers/`（テスト専用の電池・画面・切断・スリープ通知）・`dts/bindings/test/`。パソコン役は ZMK の `tests/ble/central` |
