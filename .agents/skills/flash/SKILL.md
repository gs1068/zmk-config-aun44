---
name: flash
description: aun44 の左右の XIAO にファームを書く。TRIGGER when 「焼いて」「書いて」「左（右）に入れて」と言われたとき、ファームを組み直して実機で確かめるとき、計測用の版（task build:diag）を入れるとき。リセットは要らない。
---

# ファームを書く

**`task flash`。** USB で挿してある XIAO に 1200 bps の合図を送ってブートローダーに入れ、
いま入っているファームで右か左かを見分けて `build/` の版を書く（`tools/flash.py`・`src/uf2_touch.c`）。
左右を挿していれば両方書く。 リセットを押す必要はない。

```bash
task build -- aun44_left aun44_right_WITH_niceview   # 先に組む
task flash                                           # 本番の版
task flash -- --right build/aun44_right_sleep.uf2    # 計測用の版に差し替え（左は --left）
```

| 出力 | 意味 | どうする |
|---|---|---|
| `右に … を書いた` | 済み | 次へ。macOS の cp の Input/output error は出ない（握りつぶしてある） |
| `XIAO が見えない` | USB で挿していない | 挿す（ここだけは人の手が要る） |
| `ブートローダーに入らない` | 合図を受けない古いファーム | この 1 回だけリセットを素早く 2 回押し、もう一度 `task flash` |

## 書くときに気にすること

- 右は nice!view を載せていれば `aun44_right_WITH_niceview`、載せていなければ `aun44_right_NO_niceview`
- 左右は同じ版にそろえる。 片方だけ古いと、左右の受け渡し（充電の状態など）がずれる
- 書けたことと動くことは別なので、キーを打つ・ボールを転がす・画面を見るなど、機能を使って確かめる
- 計測用の版はログを出すぶん本番と違うので、確かめ終わったら本番の版を書き直す
