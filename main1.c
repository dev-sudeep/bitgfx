/*
 * main.c — vertical flip diagnostic
 *
 * Top half should be RED, bottom half should be BLUE.
 * If it shows blue on top and red on bottom, the blit is vertically flipped.
 *
 * Build — Linux:
 *   gcc -o demo main.c -lX11
 *
 * Build — macOS:
 *   clang -o demo main.c -framework Cocoa -framework CoreGraphics -lobjc
 */

#define BITGFX_IMPLEMENTATION
#include "bitgfx.h"

int main(void) {
    bg_init(800, 600, "Flip Test");

    /* Top half: red */
    for (int y = 0; y < 300; y++)
        for (int x = 0; x < 800; x++)
            bg_set_pixel(x, y, 255, 0, 0);

    /* Bottom half: blue */
    for (int y = 300; y < 600; y++)
        for (int x = 0; x < 800; x++)
            bg_set_pixel(x, y, 0, 0, 255);

    /* Label so we know which half is which */
    bg_draw_text(340, 140, "RED",  255, 255, 255);
    bg_draw_text(330, 440, "BLUE", 255, 255, 255);

    bg_swap_buffers();

    while (!bg_should_close())
        bg_poll_events();

    bg_terminate();
    return 0;
}