#include <math.h>
#include <stdbool.h>

#include "splash_parts.h"

#define BALL_ROLL 1.4f
#define BALL_HIDE 1.5f
#define BALL_VERSION 1.6f
#define BALL_R 12.0f
#define BALL_STOP 0.92f
#define BALL_LAG 0.3f
#define BALL_SPOTS 7
#define BALL_SPOT_R 1.5f
#define BALL_ORBIT 0.75f
#define BALL_TILT 0.7f
#define BALL_ROWS 3
#define BALL_SHINE_R 2.0f
#define BALL_SHINE_X 0.4f
#define BALL_SHINE_Y 0.45f

static void draw_sphere(struct splash_canvas *c, float cx, float cy, float r, float turned) {
    canvas_ellipse(c, cx, cy, r, r, true);
    for (int k = 0; k < BALL_SPOTS; k++) {
        float around = turned + k * 2 * SPLASH_PI / BALL_SPOTS;
        float tilt = (k % BALL_ROWS - 1) * BALL_TILT;
        if (cosf(around) <= 0) {
            continue;
        }
        float sx = cx + r * BALL_ORBIT * sinf(around) * cosf(tilt);
        float sy = cy + r * BALL_ORBIT * sinf(tilt);
        canvas_ellipse(c, sx, sy, BALL_SPOT_R, BALL_SPOT_R, false);
    }
    canvas_ellipse(c, cx - r * BALL_SHINE_X, cy - r * BALL_SHINE_Y, BALL_SHINE_R, BALL_SHINE_R,
                   false);
}

static void draw_ball(struct splash_canvas *c, float t, const char *version) {
    struct splash_box name = splash_name_place();
    float travel = (SPLASH_WIDTH + 2 * BALL_R) * BALL_STOP;
    float cx = -BALL_R + travel * splash_ease_out(t / BALL_ROLL);
    float cy = name.top + name.height / 2.0f;
    int reveal = (int)(cx - BALL_R * BALL_LAG);

    splash_name(c, name.left, name.top, true);
    canvas_rect(c, reveal, 0, SPLASH_WIDTH, SPLASH_HEIGHT, false);
    if (t < BALL_HIDE) {
        draw_sphere(c, cx, cy, BALL_R, cx / BALL_R);
    }
    splash_version(c, version, t, BALL_VERSION);
}

#define KEY_W 9
#define KEY_H 7
#define KEY_GAP 1
#define KEY_COLS 11
#define KEY_ROWS 4
#define KEY_PITCH_X (KEY_W + KEY_GAP)
#define KEY_PITCH_Y (KEY_H + KEY_GAP)
#define STEPS_PER_FRAME 3 /* キーを飛び越さない細かさ */
#define BREAK_STEPS_PER_S (STEPS_PER_FRAME * SPLASH_FPS)
#define BREAK_END 2.4f
#define BREAK_START_X 30.0f
#define BREAK_START_VX 1.9f
#define BREAK_START_VY -2.3f
#define BREAK_WALL 3.0f
#define BREAK_FLOOR 12.0f
#define BREAK_BALL_R 3.0f
#define BREAK_PADDLE_W 20
#define BREAK_PADDLE_H 2
#define BREAK_SHARD_STEPS 12
#define BREAK_SHARD 2
#define BREAK_RIPPLE 4
#define BREAK_SPARKLE 2.55f
#define BREAK_VERSION 2.7f

struct breakout {
    int left, top;
    int broken[KEY_COLS][KEY_ROWS];
    float x, y;
    float vx, vy;
};

static void breakout_reset(struct breakout *b) {
    b->x = BREAK_START_X;
    b->y = SPLASH_HEIGHT - BREAK_FLOOR;
    b->vx = BREAK_START_VX;
    b->vy = BREAK_START_VY;
    for (int i = 0; i < KEY_COLS; i++) {
        for (int j = 0; j < KEY_ROWS; j++) {
            b->broken[i][j] = -1;
        }
    }
}

static void breakout_move(struct breakout *b) {
    b->x += b->vx;
    b->y += b->vy;
    if (b->x < BREAK_WALL || b->x > SPLASH_WIDTH - BREAK_WALL) {
        b->vx = -b->vx;
    }
    if (b->y < BREAK_WALL) {
        b->vy = -b->vy;
    }
    if (b->y > SPLASH_HEIGHT - BREAK_FLOOR) {
        b->vy = -fabsf(b->vy);
    }
}

static void breakout_hit(struct breakout *b, int step) {
    int i = (int)floorf((b->x - b->left) / KEY_PITCH_X);
    int j = (int)floorf((b->y - b->top) / KEY_PITCH_Y);
    if (i >= 0 && i < KEY_COLS && j >= 0 && j < KEY_ROWS && b->broken[i][j] < 0) {
        b->broken[i][j] = step;
    }
}

static void breakout_run(struct breakout *b, int steps) {
    breakout_reset(b);
    for (int s = 0; s < steps; s++) {
        breakout_move(b);
        breakout_hit(b, s);
    }
}

static void draw_key(struct splash_canvas *c, int x, int y) {
    canvas_rect(c, x - 1, y - 1, KEY_W + 2, KEY_H + 2, false);
    canvas_rect(c, x, y, KEY_W, KEY_H, true);
    canvas_rect(c, x + 2, y + 1, KEY_W - 4, 1, false);
}

static void draw_shards(struct splash_canvas *c, int x, int y, int since) {
    int d = since / STEPS_PER_FRAME * BREAK_SHARD;
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sy = -1; sy <= 1; sy += 2) {
            canvas_rect(c, x + KEY_W / 2 + sx * d, y + KEY_H / 2 + sy * d, BREAK_SHARD, BREAK_SHARD,
                        true);
        }
    }
}

static void draw_breakout(struct splash_canvas *c, float t, const char *version) {
    struct breakout b;
    struct splash_box name = splash_name_place();
    int now = (int)(t * BREAK_STEPS_PER_S);
    int end = (int)(BREAK_END * BREAK_STEPS_PER_S);

    b.left = (SPLASH_WIDTH - KEY_COLS * KEY_PITCH_X + KEY_GAP) / 2;
    b.top = name.top + name.height / 2 - KEY_ROWS * KEY_PITCH_Y / 2;
    breakout_run(&b, now < end ? now : end);

    splash_name(c, name.left, name.top, true);
    for (int i = 0; i < KEY_COLS; i++) {
        for (int j = 0; j < KEY_ROWS; j++) {
            int x = b.left + i * KEY_PITCH_X;
            int y = b.top + j * KEY_PITCH_Y;
            int at = b.broken[i][j] >= 0 ? b.broken[i][j]
                                         : end + (i + j) % BREAK_RIPPLE * STEPS_PER_FRAME;
            if (now < at) {
                draw_key(c, x, y);
            } else if (now < at + BREAK_SHARD_STEPS) {
                draw_shards(c, x, y, now - at);
            }
        }
    }
    if (now < end) {
        canvas_ellipse(c, b.x, b.y, BREAK_BALL_R, BREAK_BALL_R, true);
        int paddle = splash_clamp((int)b.x - BREAK_PADDLE_W / 2, 0, SPLASH_WIDTH - BREAK_PADDLE_W);
        canvas_rect(c, paddle, (int)(SPLASH_HEIGHT - BREAK_FLOOR + BREAK_BALL_R), BREAK_PADDLE_W,
                    BREAK_PADDLE_H, true);
    }
    if (t > BREAK_SPARKLE) {
        splash_twinkle(c, name, t - BREAK_SPARKLE);
    }
    splash_version(c, version, t, BREAK_VERSION);
}

#define DUST_GATHER_FROM 0.3f
#define DUST_GATHER 0.8f
#define DUST_DELAY 0.6f
#define DUST_SWEEP_DELAY 0.4f
#define DUST_SPREAD_X 20.0f
#define DUST_SPREAD_Y 10.0f
#define DUST_SWIRL 6.0f
#define DUST_SPIN 6.0f
#define DUST_PHASE 0.7f
#define SHINE_FROM 1.9f
#define SHINE_TIME 0.35f
#define SHINE_LEAD 10
#define SHINE_SLANT 0.5f
#define SHINE_HALF 3.0f
#define SHINE_LINE 1.0f
#define SHINE_OVER 3
#define DUST_VERSION 2.2f

static void draw_dust(struct splash_canvas *c, const struct splash_canvas *name_layer,
                      struct splash_box name, float t) {
    uint32_t i = 0;
    for (int ty = name.top; ty < name.top + name.height; ty++) {
        for (int tx = name.left; tx < name.left + name.width; tx++) {
            if (!canvas_get(name_layer, tx, ty)) {
                continue;
            }
            float sx = -DUST_SPREAD_X + splash_unit(i * 3) * (SPLASH_WIDTH + 2 * DUST_SPREAD_X);
            float sy =
                -DUST_SPREAD_Y + splash_unit(i * 3 + 1) * (SPLASH_HEIGHT + 2 * DUST_SPREAD_Y);
            float delay =
                splash_unit(i * 3 + 2) * DUST_DELAY + (float)tx / SPLASH_WIDTH * DUST_SWEEP_DELAY;
            float e = splash_ease_out((t - DUST_GATHER_FROM - delay) / DUST_GATHER);
            float swirl = (1 - e) * DUST_SWIRL;
            float angle = t * DUST_SPIN + i * DUST_PHASE;
            canvas_set(c, (int)lroundf(sx + (tx - sx) * e + cosf(angle) * swirl),
                       (int)lroundf(sy + (ty - sy) * e + sinf(angle) * swirl), true);
            i++;
        }
    }
}

static void draw_shine(struct splash_canvas *c, const struct splash_canvas *name_layer,
                       struct splash_box name, float t) {
    float sweep = (t - SHINE_FROM) / SHINE_TIME;
    if (sweep < 0 || sweep > 1) {
        return;
    }
    float at = name.left - SHINE_LEAD + sweep * (name.width + 2 * SHINE_LEAD);
    for (int y = name.top - SHINE_OVER; y < name.top + name.height + SHINE_OVER; y++) {
        for (int x = 0; x < SPLASH_WIDTH; x++) {
            float d = fabsf(x - at + (y - name.top) * SHINE_SLANT);
            if (d < SHINE_LINE) {
                canvas_set(c, x, y, true);
            } else if (d < SHINE_HALF && canvas_get(name_layer, x, y)) {
                canvas_set(c, x, y, false);
            }
        }
    }
}

static void draw_particles(struct splash_canvas *c, float t, const char *version) {
    static struct splash_canvas name_layer;
    static bool ready;
    struct splash_box name = splash_name_place();
    if (!ready) {
        canvas_clear(&name_layer, false);
        splash_name(&name_layer, name.left, name.top, true);
        ready = true;
    }
    draw_dust(c, &name_layer, name, t);
    draw_shine(c, &name_layer, name, t);
    splash_version(c, version, t, DUST_VERSION);
}

const struct splash_scene splash_scene_ball = {draw_ball, BALL_VERSION + SPLASH_VERSION_RISE};

const struct splash_scene splash_scene_breakout = {draw_breakout,
                                                   BREAK_VERSION + SPLASH_VERSION_RISE};

const struct splash_scene splash_scene_particles = {draw_particles,
                                                    DUST_VERSION + SPLASH_VERSION_RISE};
