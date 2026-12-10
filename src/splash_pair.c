#include "splash_parts.h"

#define PART_TIME 0.8f
#define MEET_TIME 0.8f
#define MOON_X 80.0f
#define MOON_Y 11.0f
#define MOON_R 6.0f
#define MOON_BITE 3.0f
#define REST_TEXT "apart to wake"
#define REST_TEXT_TOP 54

/* p は 0 で左右の外、1 で中央に並ぶ */
void splash_pair(struct splash_canvas *c, float p, int shake) {
    const struct splash_glyph *a = canvas_glyph(&splash_font_kanji, SPLASH_CHAR_A);
    const struct splash_glyph *un = canvas_glyph(&splash_font_kanji, SPLASH_CHAR_UN);
    int y = (SPLASH_HEIGHT - a->height) / 2;
    int reach = (int)(p * (SPLASH_WIDTH / 2.0f - 1));
    canvas_clear(c, true);
    canvas_bitmap(c, &splash_font_kanji, a, -a->width + reach, y + shake, false);
    canvas_bitmap(c, &splash_font_kanji, un, SPLASH_WIDTH - reach, y - shake, false);
}

static void draw_part(struct splash_canvas *c, float t, const char *version) {
    (void)version;
    splash_pair(c, 1.0f - splash_ease_out(t / PART_TIME), 0);
    canvas_invert(c);
}

static void draw_meet(struct splash_canvas *c, float t, const char *version) {
    (void)version;
    splash_pair(c, splash_ease_out(t / MEET_TIME), 0);
    canvas_invert(c);
}

/* 重ねて寝た間に残る絵。 キーでは起きないので、離すと起きることを書く。 地が墨なので白で描いて返す
 */
static void draw_rest(struct splash_canvas *c, float t, const char *version) {
    (void)t;
    (void)version;
    splash_pair(c, 1.0f, 0);
    canvas_ellipse(c, MOON_X, MOON_Y, MOON_R, MOON_R, false);
    canvas_ellipse(c, MOON_X + MOON_BITE, MOON_Y - MOON_BITE / 2, MOON_R, MOON_R, true);
    struct splash_box text = canvas_text_box(&splash_font_tiny, REST_TEXT);
    canvas_text(c, &splash_font_tiny, REST_TEXT, (SPLASH_WIDTH - text.width) / 2, REST_TEXT_TOP,
                false);
    canvas_invert(c);
}

const struct splash_scene splash_scene_part = {draw_part, PART_TIME};

const struct splash_scene splash_scene_meet = {draw_meet, MEET_TIME};

const struct splash_scene splash_scene_rest = {draw_rest, 0.0f};
