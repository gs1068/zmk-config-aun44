/* XIAO nRF52840 Plus の中の配線。 どれも gpio0。 */

#pragma once

/* 充電中は LOW。 プルアップして読む（プルなしは 50〜400µA 余計に流れる）。 出力にしない */
#define XIAO_CHG_PIN 17

/* 電池の分圧（VBAT─1MΩ─P0.31─499kΩ─P0.14）の下側。 LOW に落としたときだけ分圧が効く */
#define XIAO_READ_BAT_PIN 14

/* 充電 IC の ISET。 入力のまま 50mA・LOW で 100mA・HIGH で充電が止まる */
#define XIAO_HICHG_PIN 13

#define XIAO_VBAT_R_TOP_KOHM 1000
#define XIAO_VBAT_R_BOTTOM_KOHM 499

/* LOW で点く。 Zephyr のボード定義は緑と青の名前が逆なので、ノードで指す */
#define XIAO_LED_RED DT_NODELABEL(led0)
#define XIAO_LED_GREEN DT_NODELABEL(led1)
#define XIAO_LED_BLUE DT_NODELABEL(led2)
