/* 起動の演出の全部のコマを標準出力へ流す（tools/splash_preview.py が GIF にする）。 */

#include <stdio.h>
#include <stdlib.h>

#include "splash.h"

#define ARG_OPENING 1
#define ARG_VERSION 2
#define ARG_COUNT 3

int main(int argc, char **argv) {
    if (argc != ARG_COUNT) {
        fprintf(stderr, "使い方: %s <演出の番号> <版>\n", argv[0]);
        return EXIT_FAILURE;
    }
    enum splash_opening opening = (enum splash_opening)atoi(argv[ARG_OPENING]);
    static struct splash_canvas c;
    for (int ms = 0; ms <= splash_length_ms(opening) + SPLASH_HOLD_MS; ms += SPLASH_FRAME_MS) {
        splash_draw(&c, opening, ms, argv[ARG_VERSION]);
        fwrite(c.rows, sizeof(c.rows), 1, stdout);
    }
    return EXIT_SUCCESS;
}
