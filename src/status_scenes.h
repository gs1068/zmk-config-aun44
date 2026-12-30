#pragma once

#include <stdbool.h>

#include <lvgl.h>

lv_obj_t *status_scenes_blank(void);
/* ディープスリープの前に出す絵 */
lv_obj_t *status_scenes_sleep(void);
/* 最初に出す画面を返す。 演出が終わると main に替わる */
lv_obj_t *status_scenes_start(lv_obj_t *main);
/* 重ねて寝るなら背合わせの寝姿を送って真を返す。 表示の作業キューの上で呼ぶ */
bool status_scenes_rest(void);
