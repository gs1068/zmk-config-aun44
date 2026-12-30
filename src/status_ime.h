/* 英数／かなの札。 パソコンは入力モードを返さないので、最後に送った英数・かなのキーで決める。 */

#pragma once

#include <stdbool.h>

#include <lvgl.h>

enum status_ime { STATUS_IME_UNKNOWN, STATUS_IME_EISU, STATUS_IME_KANA };

void status_ime_create(lv_obj_t *screen, lv_coord_t y);
/* 札の部品。 分からないときは NULL */
lv_obj_t *status_ime_sign(enum status_ime ime);
void status_ime_show(enum status_ime ime, bool visible);
/* 変わったとき表示の作業キューの上で呼ばれる（status_screen.c） */
void status_ime_changed(enum status_ime ime);
