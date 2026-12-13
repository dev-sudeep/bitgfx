/*
 * termux_demo.c - Interactive 3x4 sub-pixel terminal demo for bitgfx.h
 *
 * Tests:
 *   - bg_init(0, 0, ...) auto-sizing via TIOCGWINSZ & live SIGWINCH resize
 *   - bg_get_width() / bg_get_height() dynamic layout
 *   - Diagonal Bresenham lines, filled/outlined rectangles, 8x8 bitmap text
 *   - Rising-edge bg_draw_button (touch / mouse)
 *   - Multiple BgTextbox widgets with independent focus & key handling
 *
 * Build (Termux / Android):
 *   clang examples/termux_demo.c -O2 -o termux_demo
 *
 * Build (Linux / macOS terminal test):
 *   clang -DBITGFX_TERMINAL examples/termux_demo.c -O2 -o termux_demo
 */

#define BITGFX_IMPLEMENTATION
#include "../bitgfx.h"

#include <stdio.h>
#include <time.h>
#include <unistd.h>

static uint64_t now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)(ts.tv_nsec / 1000L);
}

int main(void) {
    if (!bg_init(0, 0, "Termux 3x4")) {
        fprintf(stderr, "Failed to initialize bitgfx\n");
        return 1;
    }

    static const char *const term_modes[] = {
        "quadrant", "block", "octant", "gfx", "3x4", "halfblock", "braille", "ascii"
    };
    enum { NUM_MODES = (int)(sizeof(term_modes) / sizeof(term_modes[0])) };
    int mode_idx = 0;
    {
        const char *cur = bg_get_mode();
        if (strcmp(cur, "kitty") == 0 || strcmp(cur, "iterm2") == 0 || strcmp(cur, "sixel") == 0) {
            cur = "gfx";
        }
        for (int i = 0; i < NUM_MODES; i++) {
            if (strcmp(cur, term_modes[i]) == 0) { mode_idx = i; break; }
        }
    }

    static BgTextbox tb_name;
    static BgTextbox tb_note;
    char submitted[BG_TEXTBOX_MAX + 1] = {0};
    int  clicks = 0;
    int  frame  = 0;

    while (!bg_should_close()) {
        uint64_t frame_start = now_us();
        bg_poll_events();

        int w = bg_get_width();
        int h = bg_get_height();

        bg_clear(14, 18, 28);

        /* Border + diagonal Bresenham lines across the full sub-pixel grid */
        bg_draw_rect(0, 0, w, h, 70, 95, 145);
        bg_draw_line(0, 0, w - 1, h - 1, 255, 110, 70);
        bg_draw_line(w - 1, 0, 0, h - 1, 70, 210, 255);

        /* Animated horizontal bar */
        int bar_y = h < 80 ? 2 : 8;
        int bar_w = w > 40 ? w - 40 : w;
        int bar_x = (w - bar_w) / 2;
        int bar_pos = (frame * 2) % (bar_w > 16 ? bar_w - 16 : 1);
        bg_fill_rect(bar_x, bar_y, bar_w, 4, 30, 38, 56);
        bg_fill_rect(bar_x + bar_pos, bar_y, 16, 4, 120, 240, 160);

        /* Resolution & touch/mouse HUD */
        int mx = 0, my = 0;
        bg_get_mouse_pos(&mx, &my);
        char hud[128];
        snprintf(hud, sizeof(hud), "%s | %dx%d | Ptr:%d,%d | C:%d [M:Mode]",
                 bg_get_mode(), w, h, mx, my, clicks);
        int hud_y = h < 80 ? 8 : 20;
        bg_draw_text(8, hud_y, hud, 220, 230, 255);

        /* Centered UI panel (adapts vertically for lower-res terminal modes) */
        int panel_w = w - 16;
        if (panel_w > 260) panel_w = 260;
        if (panel_w < 60)  panel_w = w > 60 ? 60 : w;
        int compact = (h < 160);
        int panel_h = compact ? (h - (hud_y + 12)) : 128;
        if (panel_h < 28) panel_h = 28;
        int px = (w - panel_w) / 2;
        int py = compact ? (hud_y + 10) : (h - panel_h) / 2;
        if (!compact && py < 34) py = 34;

        bg_fill_rect(px, py, panel_w, panel_h, 24, 28, 44);
        bg_draw_rect(px, py, panel_w, panel_h, 90, 120, 190);

        int btn_h = compact ? 12 : 22;
        int btn_w = (panel_w - 24) / 3;
        if (btn_w < 20) btn_w = 20;
        if (bg_draw_button(px + 6, py + 4, btn_w, btn_h, "+1")) {
            clicks++;
        }
        if (bg_draw_button(px + 12 + btn_w, py + 4, btn_w, btn_h, "Mode")) {
            for (int attempt = 0; attempt < NUM_MODES; attempt++) {
                mode_idx = (mode_idx + 1) % NUM_MODES;
                if (bg_set_mode(term_modes[mode_idx])) break;
            }
        }
        if (bg_draw_button(px + 18 + btn_w * 2, py + 4, btn_w, btn_h, "Quit")) {
            break;
        }

        int cur_y = py + 4 + btn_h + (compact ? 2 : 8);
        if (!compact && cur_y + 30 <= py + panel_h) {
            bg_draw_text(px + 8, cur_y, "Name:", 170, 185, 220);
            cur_y += 10;
        }
        if (cur_y + 12 <= py + panel_h) {
            int tb_h = compact ? 12 : 20;
            if (bg_draw_textbox(px + 6, cur_y, panel_w - 12, tb_h, &tb_name)) {
                snprintf(submitted, sizeof(submitted), "Name: %s", tb_name.buf);
            }
            cur_y += tb_h + (compact ? 2 : 6);
        }

        if (!compact && cur_y + 30 <= py + panel_h) {
            bg_draw_text(px + 8, cur_y, "Note:", 170, 185, 220);
            cur_y += 10;
        }
        if (cur_y + 12 <= py + panel_h) {
            int tb_h = compact ? 12 : 20;
            if (bg_draw_textbox(px + 6, cur_y, panel_w - 12, tb_h, &tb_note)) {
                snprintf(submitted, sizeof(submitted), "Note: %s", tb_note.buf);
            }
            cur_y += tb_h + 4;
        }

        if (submitted[0] && cur_y + 8 <= py + panel_h) {
            bg_draw_text(px + 8, cur_y, submitted, 130, 240, 160);
        }

        /* Drain remaining keys if neither textbox is focused */
        if (!tb_name.focused && !tb_note.focused) {
            uint32_t k;
            while ((k = bg_next_key()) != BG_KEY_NONE) {
                if (k == BG_KEY_TAB) {
                    tb_name.focused = 1;
                    break;
                }
                if (k == 'm' || k == 'M') {
                    for (int attempt = 0; attempt < NUM_MODES; attempt++) {
                        mode_idx = (mode_idx + 1) % NUM_MODES;
                        if (bg_set_mode(term_modes[mode_idx])) break;
                    }
                }
                if (k == BG_KEY_ESCAPE || k == 'q') {
                    bg_terminate();
                    return 0;
                }
            }
        }

        bg_swap_buffers();
        frame++;

        const uint64_t target_us = 33333ULL; /* 30 FPS budget */
        uint64_t elapsed_us = now_us() - frame_start;
        if (elapsed_us < target_us) {
            usleep((useconds_t)(target_us - elapsed_us));
        }
    }

    bg_terminate();
    return 0;
}
