/*
 * bitgfx.h - Single-file, header-only 2D graphics library
 *
 * Supports Linux (X11), macOS (ObjC runtime + CoreGraphics), and
 * Android/Termux or ANSI terminals (3x4 PUA sub-pixel renderer via
 * __ANDROID__ or -DBITGFX_TERMINAL).
 * No .m files, no [] syntax on macOS. Pure C throughout.
 *
 * USAGE:
 *   In exactly ONE .c file, before including this header:
 *     #define BITGFX_IMPLEMENTATION
 *   Then in all files:
 *     #include "bitgfx.h"
 *
 * LICENSE: MIT
 */

#ifndef BITGFX_H
#define BITGFX_H

#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* =========================================================================
 * PUBLIC API DECLARATIONS
 * ========================================================================= */

/* -- Lifecycle -- */
int  bg_init(int width, int height, const char *title);
void bg_terminate(void);
int  bg_get_width(void);
int  bg_get_height(void);
int  bg_set_mode(const char *mode);
const char *bg_get_mode(void);

/* -- Event loop -- */
void bg_poll_events(void);
int  bg_should_close(void);

/* -- Rendering -- */
void bg_swap_buffers(void);
void bg_clear(uint8_t r, uint8_t g, uint8_t b);

/* -- Drawing -- */
void bg_set_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b);
void bg_draw_line(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b);
void bg_fill_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b);
void bg_draw_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b);

/* -- Text -- */
void bg_draw_text(int x, int y, const char *text, uint8_t r, uint8_t g, uint8_t b);

/* -- Input -- */
void bg_get_mouse_pos(int *x, int *y);
int  bg_is_mouse_down(int button); /* 0=left, 1=right, 2=middle */
int  bg_is_key_down(int keycode);

/* Special key codes returned by bg_next_key() */
#define BG_KEY_NONE       0
#define BG_KEY_BACKSPACE  8
#define BG_KEY_TAB        9
#define BG_KEY_ENTER      13
#define BG_KEY_ESCAPE     27
#define BG_KEY_LEFT       0x10001u
#define BG_KEY_RIGHT      0x10002u
#define BG_KEY_UP         0x10003u
#define BG_KEY_DOWN       0x10004u
#define BG_KEY_DELETE     0x10005u
#define BG_KEY_HOME       0x10006u
#define BG_KEY_END        0x10007u

/*
 * Dequeue one key event from the internal ring buffer.
 * Returns BG_KEY_NONE (0) when the queue is empty.
 * Printable ASCII characters are returned as their char value (32-126).
 * Special keys are returned as one of the BG_KEY_* constants above.
 */
uint32_t bg_next_key(void);

/* -- UI -- */
/* Returns 1 on the frame the button is clicked (rising edge of left mouse button) */
int bg_draw_button(int x, int y, int w, int h, const char *label);

/*
 * Text input box  --  immediate-mode, caller owns the BgTextbox struct.
 *
 * Usage:
 *   static BgTextbox tb;          // zero-initialise once
 *   bg_draw_textbox(10, 10, 200, 24, &tb);
 *   // tb.buf holds the current text, tb.len is its length.
 *
 * The box gains focus when clicked and loses it when Escape is pressed or
 * the user clicks elsewhere.  Backspace deletes the last character.
 * Returns 1 on the frame that Enter is pressed while the box is focused.
 */
#define BG_TEXTBOX_MAX 255

typedef struct {
    char     buf[BG_TEXTBOX_MAX + 1]; /* null-terminated text            */
    int      len;                      /* current character count         */
    int      focused;                  /* 1 = this box has keyboard focus */
    uint32_t cursor_timer;             /* frame counter for cursor blink  */
} BgTextbox;

int bg_draw_textbox(int x, int y, int w, int h, BgTextbox *tb);

/* =========================================================================
 * 8x8 BITMAP FONT  (visible in header so client can reference glyph data)
 * ========================================================================= */

/* Each character is 8 rows of 8 bits.  Only printable ASCII (32-126). */
extern const uint8_t bg_font8x8[95][8];

/* =========================================================================
 * IMPLEMENTATION
 * ========================================================================= */
#ifdef BITGFX_IMPLEMENTATION

const uint8_t bg_font8x8[95][8] = {
    /* 0x20 SPACE */ {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 0x21 !     */ {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00},
    /* 0x22 "     */ {0x36,0x36,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 0x23 #     */ {0x36,0x36,0x7F,0x36,0x7F,0x36,0x36,0x00},
    /* 0x24 $     */ {0x0C,0x3E,0x03,0x1E,0x30,0x1F,0x0C,0x00},
    /* 0x25 %     */ {0x00,0x63,0x33,0x18,0x0C,0x66,0x63,0x00},
    /* 0x26 &     */ {0x1C,0x36,0x1C,0x6E,0x3B,0x33,0x6E,0x00},
    /* 0x27 '     */ {0x06,0x06,0x03,0x00,0x00,0x00,0x00,0x00},
    /* 0x28 (     */ {0x18,0x0C,0x06,0x06,0x06,0x0C,0x18,0x00},
    /* 0x29 )     */ {0x06,0x0C,0x18,0x18,0x18,0x0C,0x06,0x00},
    /* 0x2A *     */ {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00},
    /* 0x2B +     */ {0x00,0x0C,0x0C,0x3F,0x0C,0x0C,0x00,0x00},
    /* 0x2C ,     */ {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x06},
    /* 0x2D -     */ {0x00,0x00,0x00,0x3F,0x00,0x00,0x00,0x00},
    /* 0x2E .     */ {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x00},
    /* 0x2F /     */ {0x60,0x30,0x18,0x0C,0x06,0x03,0x01,0x00},
    /* 0x30 0     */ {0x3E,0x63,0x73,0x7B,0x6F,0x67,0x3E,0x00},
    /* 0x31 1     */ {0x0C,0x0E,0x0C,0x0C,0x0C,0x0C,0x3F,0x00},
    /* 0x32 2     */ {0x1E,0x33,0x30,0x1C,0x06,0x33,0x3F,0x00},
    /* 0x33 3     */ {0x1E,0x33,0x30,0x1C,0x30,0x33,0x1E,0x00},
    /* 0x34 4     */ {0x38,0x3C,0x36,0x33,0x7F,0x30,0x78,0x00},
    /* 0x35 5     */ {0x3F,0x03,0x1F,0x30,0x30,0x33,0x1E,0x00},
    /* 0x36 6     */ {0x1C,0x06,0x03,0x1F,0x33,0x33,0x1E,0x00},
    /* 0x37 7     */ {0x3F,0x33,0x30,0x18,0x0C,0x0C,0x0C,0x00},
    /* 0x38 8     */ {0x1E,0x33,0x33,0x1E,0x33,0x33,0x1E,0x00},
    /* 0x39 9     */ {0x1E,0x33,0x33,0x3E,0x30,0x18,0x0E,0x00},
    /* 0x3A :     */ {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x00},
    /* 0x3B ;     */ {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x06},
    /* 0x3C <     */ {0x18,0x0C,0x06,0x03,0x06,0x0C,0x18,0x00},
    /* 0x3D =     */ {0x00,0x00,0x3F,0x00,0x00,0x3F,0x00,0x00},
    /* 0x3E >     */ {0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00},
    /* 0x3F ?     */ {0x1E,0x33,0x30,0x18,0x0C,0x00,0x0C,0x00},
    /* 0x40 @     */ {0x3E,0x63,0x7B,0x7B,0x7B,0x03,0x1E,0x00},
    /* 0x41 A     */ {0x0C,0x1E,0x33,0x33,0x3F,0x33,0x33,0x00},
    /* 0x42 B     */ {0x3F,0x66,0x66,0x3E,0x66,0x66,0x3F,0x00},
    /* 0x43 C     */ {0x3C,0x66,0x03,0x03,0x03,0x66,0x3C,0x00},
    /* 0x44 D     */ {0x1F,0x36,0x66,0x66,0x66,0x36,0x1F,0x00},
    /* 0x45 E     */ {0x7F,0x46,0x16,0x1E,0x16,0x46,0x7F,0x00},
    /* 0x46 F     */ {0x7F,0x46,0x16,0x1E,0x16,0x06,0x0F,0x00},
    /* 0x47 G     */ {0x3C,0x66,0x03,0x03,0x73,0x66,0x7C,0x00},
    /* 0x48 H     */ {0x33,0x33,0x33,0x3F,0x33,0x33,0x33,0x00},
    /* 0x49 I     */ {0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00},
    /* 0x4A J     */ {0x78,0x30,0x30,0x30,0x33,0x33,0x1E,0x00},
    /* 0x4B K     */ {0x67,0x66,0x36,0x1E,0x36,0x66,0x67,0x00},
    /* 0x4C L     */ {0x0F,0x06,0x06,0x06,0x46,0x66,0x7F,0x00},
    /* 0x4D M     */ {0x63,0x77,0x7F,0x7F,0x6B,0x63,0x63,0x00},
    /* 0x4E N     */ {0x63,0x67,0x6F,0x7B,0x73,0x63,0x63,0x00},
    /* 0x4F O     */ {0x1C,0x36,0x63,0x63,0x63,0x36,0x1C,0x00},
    /* 0x50 P     */ {0x3F,0x66,0x66,0x3E,0x06,0x06,0x0F,0x00},
    /* 0x51 Q     */ {0x1E,0x33,0x33,0x33,0x3B,0x1E,0x38,0x00},
    /* 0x52 R     */ {0x3F,0x66,0x66,0x3E,0x36,0x66,0x67,0x00},
    /* 0x53 S     */ {0x1E,0x33,0x07,0x0E,0x38,0x33,0x1E,0x00},
    /* 0x54 T     */ {0x3F,0x2D,0x0C,0x0C,0x0C,0x0C,0x1E,0x00},
    /* 0x55 U     */ {0x33,0x33,0x33,0x33,0x33,0x33,0x3F,0x00},
    /* 0x56 V     */ {0x33,0x33,0x33,0x33,0x33,0x1E,0x0C,0x00},
    /* 0x57 W     */ {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},
    /* 0x58 X     */ {0x63,0x63,0x36,0x1C,0x1C,0x36,0x63,0x00},
    /* 0x59 Y     */ {0x33,0x33,0x33,0x1E,0x0C,0x0C,0x1E,0x00},
    /* 0x5A Z     */ {0x7F,0x63,0x31,0x18,0x4C,0x66,0x7F,0x00},
    /* 0x5B [     */ {0x1E,0x06,0x06,0x06,0x06,0x06,0x1E,0x00},
    /* 0x5C \     */ {0x03,0x06,0x0C,0x18,0x30,0x60,0x40,0x00},
    /* 0x5D ]     */ {0x1E,0x18,0x18,0x18,0x18,0x18,0x1E,0x00},
    /* 0x5E ^     */ {0x08,0x1C,0x36,0x63,0x00,0x00,0x00,0x00},
    /* 0x5F _     */ {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF},
    /* 0x60 `     */ {0x0C,0x0C,0x18,0x00,0x00,0x00,0x00,0x00},
    /* 0x61 a     */ {0x00,0x00,0x1E,0x30,0x3E,0x33,0x6E,0x00},
    /* 0x62 b     */ {0x07,0x06,0x06,0x3E,0x66,0x66,0x3B,0x00},
    /* 0x63 c     */ {0x00,0x00,0x1E,0x33,0x03,0x33,0x1E,0x00},
    /* 0x64 d     */ {0x38,0x30,0x30,0x3e,0x33,0x33,0x6E,0x00},
    /* 0x65 e     */ {0x00,0x00,0x1E,0x33,0x3f,0x03,0x1E,0x00},
    /* 0x66 f     */ {0x1C,0x36,0x06,0x0f,0x06,0x06,0x0F,0x00},
    /* 0x67 g     */ {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x1F},
    /* 0x68 h     */ {0x07,0x06,0x36,0x6E,0x66,0x66,0x67,0x00},
    /* 0x69 i     */ {0x0C,0x00,0x0E,0x0C,0x0C,0x0C,0x1E,0x00},
    /* 0x6A j     */ {0x30,0x00,0x30,0x30,0x30,0x33,0x33,0x1E},
    /* 0x6B k     */ {0x07,0x06,0x66,0x36,0x1E,0x36,0x67,0x00},
    /* 0x6C l     */ {0x0E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00},
    /* 0x6D m     */ {0x00,0x00,0x33,0x7F,0x7F,0x6B,0x63,0x00},
    /* 0x6E n     */ {0x00,0x00,0x1F,0x33,0x33,0x33,0x33,0x00},
    /* 0x6F o     */ {0x00,0x00,0x1E,0x33,0x33,0x33,0x1E,0x00},
    /* 0x70 p     */ {0x00,0x00,0x3B,0x66,0x66,0x3E,0x06,0x0F},
    /* 0x71 q     */ {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x78},
    /* 0x72 r     */ {0x00,0x00,0x3B,0x6E,0x66,0x06,0x0F,0x00},
    /* 0x73 s     */ {0x00,0x00,0x1E,0x03,0x1E,0x30,0x1F,0x00},
    /* 0x74 t     */ {0x08,0x0C,0x3E,0x0C,0x0C,0x2C,0x18,0x00},
    /* 0x75 u     */ {0x00,0x00,0x33,0x33,0x33,0x33,0x6E,0x00},
    /* 0x76 v     */ {0x00,0x00,0x33,0x33,0x33,0x1E,0x0C,0x00},
    /* 0x77 w     */ {0x00,0x00,0x63,0x6B,0x7F,0x7F,0x36,0x00},
    /* 0x78 x     */ {0x00,0x00,0x63,0x36,0x1C,0x36,0x63,0x00},
    /* 0x79 y     */ {0x00,0x00,0x33,0x33,0x33,0x3E,0x30,0x1F},
    /* 0x7A z     */ {0x00,0x00,0x3F,0x19,0x0C,0x26,0x3F,0x00},
    /* 0x7B {     */ {0x38,0x0C,0x0C,0x07,0x0C,0x0C,0x38,0x00},
    /* 0x7C |     */ {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00},
    /* 0x7D }     */ {0x07,0x0C,0x0C,0x38,0x0C,0x0C,0x07,0x00},
    /* 0x7E ~     */ {0x6E,0x3B,0x00,0x00,0x00,0x00,0x00,0x00},
};

/* =========================================================================
 * SHARED IMPLEMENTATION STATE
 * ========================================================================= */

/* -------------------------------------------------------------------------
 * Shared pixel buffer state
 * ------------------------------------------------------------------------- */
static int      bg__width  = 0;
static int      bg__height = 0;
static uint32_t *bg__pixels = NULL;  /* XRGB / BGRX depending on platform */

static int bg__should_close  = 0;
static int bg__mouse_x       = 0;
static int bg__mouse_y       = 0;
static int        bg__mouse_buttons = 0;   /* bit 0=left, 1=right, 2=middle */
static int        bg__mouse_click   = 0;   /* 1 on the frame LMB transitions low->high */
static BgTextbox *bg__focused_tb    = NULL; /* currently focused textbox */

/* Key event ring buffer (platform-independent) */
#define BG__KEY_QUEUE_SIZE 64
static uint32_t bg__key_queue[BG__KEY_QUEUE_SIZE];
static int      bg__key_head = 0; /* read  index */
static int      bg__key_tail = 0; /* write index */

static inline void bg__key_push(uint32_t k) {
    int next = (bg__key_tail + 1) % BG__KEY_QUEUE_SIZE;
    if (next != bg__key_head) {
        bg__key_queue[bg__key_tail] = k;
        bg__key_tail = next;
    }
}

/* -------------------------------------------------------------------------
 * Internal helpers (shared)
 * ------------------------------------------------------------------------- */
static inline int bg__clamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline void bg__put_pixel_raw(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (x < 0 || x >= bg__width || y < 0 || y >= bg__height) return;
#if defined(__APPLE__) && !defined(BITGFX_TERMINAL)
    /* CoreGraphics with kCGBitmapByteOrder32Little|kCGImageAlphaNoneSkipFirst:
       bytes in memory are [B, G, R, X] — on a little-endian machine this is
       stored as 0x00RRGGBB in a uint32_t with the alpha/skip byte in bits 24-31.
       We write 0xFF in the high byte so CGImageCreate sees a valid pixel. */
    bg__pixels[y * bg__width + x] = (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
#else
    /* X11 / Terminal: 32-bit pixel = 0x00RRGGBB */
    bg__pixels[y * bg__width + x] = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
#endif
}

static inline void bg__put_text_pixel_raw(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (x < 0 || x >= bg__width || y < 0 || y >= bg__height) return;
#if defined(__APPLE__) && !defined(BITGFX_TERMINAL)
    bg__pixels[y * bg__width + x] = (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
#elif defined(__ANDROID__) || defined(BITGFX_TERMINAL)
    /* Bit 24 marks bg_draw_text pixels so Braille mode never renders text as solid blocks. */
    bg__pixels[y * bg__width + x] = 0x01000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
#else
    bg__pixels[y * bg__width + x] = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
#endif
}

/* =========================================================================
 * TERMUX / ANSI TERMINAL SUB-PIXEL IMPLEMENTATION
 *   Modes (via BITGFX_MODE env var or auto-detection):
 *     - 3x4       (U+E000..U+EFFF custom PUA font, default on Termux if ~/.termux/font.ttf exists)
 *     - halfblock (U+2580 '▀', 1x2 exact RGB, default fallback without custom font or over SSH)
 *     - braille   (U+2800..U+28FF, 2x4 quantized RGB)
 * ========================================================================= */
#if defined(__ANDROID__) || defined(BITGFX_TERMINAL)

#include <errno.h>
#include <poll.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ioctl.h>

typedef enum {
    BG__TERM_3X4       = 0,
    BG__TERM_QUADRANT  = 1,
    BG__TERM_HALFBLOCK = 2,
    BG__TERM_BRAILLE   = 3,
    BG__TERM_BLOCK     = 4,
    BG__TERM_ASCII     = 5,
    BG__TERM_OCTANT    = 6,
    BG__TERM_GFX       = 7
} BgTermMode;

typedef enum {
    BG__GFX_NONE   = 0,
    BG__GFX_KITTY  = 1,
    BG__GFX_ITERM2 = 2,
    BG__GFX_SIXEL  = 3
} BgGfxProto;

static struct termios          bg__orig_termios;
static int                     bg__termios_saved = 0;
static char                   *bg__term_buf      = NULL;
static size_t                  bg__term_buf_cap  = 0;
static uint64_t               *bg__prev_cells    = NULL;
static size_t                  bg__prev_cells_cap= 0;
static int                     bg__prev_cols     = 0;
static int                     bg__prev_rows     = 0;
static int                     bg__term_cols     = 80;
static int                     bg__term_rows     = 24;
static int                     bg__term_raw_rows = 25;
static int                     bg__term_xpx      = 0;
static int                     bg__term_ypx      = 0;
static int                     bg__csi_xpx       = 0;
static int                     bg__csi_ypx       = 0;
static int                     bg__sixel_w          = 0;
static int                     bg__sixel_h          = 0;
static int                     bg__mouse_1016       = 0;
static int                     bg__auto_resize   = 0;
static BgTermMode              bg__term_mode     = BG__TERM_QUADRANT;
static int                     bg__cell_w        = 2;
static int                     bg__cell_h        = 2;
static volatile sig_atomic_t   bg__winch_flag    = 0;
static int                     bg__gfx_probed_csi   = 0;
static int                     bg__gfx_probed_kitty = 0;
static int                     bg__gfx_da1_seen     = 0;
static unsigned                bg__gfx_caps         = 0; /* bitmask: 1=kitty, 2=iterm2, 4=sixel */
static BgGfxProto              bg__gfx_proto        = BG__GFX_NONE;
static BgGfxProto              bg__gfx_want         = BG__GFX_NONE;
static uint32_t                bg__gfx_prev_hash    = 0;
static int                     bg__gfx_has_prev     = 0;
static uint64_t                bg__gfx_last_us      = 0;
static char                   *bg__gfx_out_buf      = NULL;
static size_t                  bg__gfx_out_cap      = 0;
static uint8_t                *bg__gfx_raw_buf      = NULL;
static size_t                  bg__gfx_raw_cap      = 0;

static int bg__eq_nocase(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (ca != cb) return 0;
        a++; b++;
    }
    return *a == *b;
}

static int bg__parse_term_mode(const char *mode, BgTermMode *out_mode, BgGfxProto *out_gfx_want) {
    if (!mode || !mode[0]) return 0;
    if (out_gfx_want) *out_gfx_want = BG__GFX_NONE;
    if (bg__eq_nocase(mode, "braille") || bg__eq_nocase(mode, "2x4")) {
        *out_mode = BG__TERM_BRAILLE;
    } else if (bg__eq_nocase(mode, "halfblock") ||
               bg__eq_nocase(mode, "half") ||
               bg__eq_nocase(mode, "1x2")) {
        *out_mode = BG__TERM_HALFBLOCK;
    } else if (bg__eq_nocase(mode, "quadrant") ||
               bg__eq_nocase(mode, "quad") ||
               bg__eq_nocase(mode, "2x2")) {
        *out_mode = BG__TERM_QUADRANT;
    } else if (bg__eq_nocase(mode, "block") ||
               bg__eq_nocase(mode, "blocks") ||
               bg__eq_nocase(mode, "4x8")) {
        *out_mode = BG__TERM_BLOCK;
    } else if (bg__eq_nocase(mode, "ascii")) {
        *out_mode = BG__TERM_ASCII;
    } else if (bg__eq_nocase(mode, "octant") || bg__eq_nocase(mode, "octants")) {
        *out_mode = BG__TERM_OCTANT;
    } else if (bg__eq_nocase(mode, "3x4") || bg__eq_nocase(mode, "pua")) {
        *out_mode = BG__TERM_3X4;
    } else if (bg__eq_nocase(mode, "gfx") ||
               bg__eq_nocase(mode, "graphics") ||
               bg__eq_nocase(mode, "protocol")) {
        *out_mode = BG__TERM_GFX;
        if (out_gfx_want) *out_gfx_want = BG__GFX_NONE;
    } else if (bg__eq_nocase(mode, "kitty")) {
        *out_mode = BG__TERM_GFX;
        if (out_gfx_want) *out_gfx_want = BG__GFX_KITTY;
    } else if (bg__eq_nocase(mode, "iterm2") || bg__eq_nocase(mode, "iterm")) {
        *out_mode = BG__TERM_GFX;
        if (out_gfx_want) *out_gfx_want = BG__GFX_ITERM2;
    } else if (bg__eq_nocase(mode, "sixel")) {
        *out_mode = BG__TERM_GFX;
        if (out_gfx_want) *out_gfx_want = BG__GFX_SIXEL;
    } else {
        return 0;
    }
    return 1;
}

static void bg__sync_cell_dims(void) {
    if (bg__term_mode == BG__TERM_3X4) {
        bg__cell_w = 3;
        bg__cell_h = 4;
    } else if (bg__term_mode == BG__TERM_BRAILLE ||
               bg__term_mode == BG__TERM_ASCII ||
               bg__term_mode == BG__TERM_OCTANT) {
        bg__cell_w = 2;
        bg__cell_h = 4;
    } else if (bg__term_mode == BG__TERM_BLOCK) {
        bg__cell_w = 4;
        bg__cell_h = 8;
    } else if (bg__term_mode == BG__TERM_GFX) {
        bg__cell_w = 8;
        bg__cell_h = 16;
        if (bg__gfx_proto == BG__GFX_SIXEL && bg__term_xpx > 0 && bg__term_ypx > 0 &&
            bg__term_cols > 0 && bg__term_raw_rows > 1) {
            int cw = bg__term_xpx / bg__term_cols;
            int ch = bg__term_ypx / bg__term_raw_rows;
            if (cw >= 4 && cw <= 14 && ch >= 8 && ch <= 28) {
                bg__cell_w = cw;
                bg__cell_h = ch;
            }
        }
    } else if (bg__term_mode == BG__TERM_QUADRANT) {
        bg__cell_w = 2;
        bg__cell_h = 2;
    } else {
        bg__cell_w = 1;
        bg__cell_h = 2;
    }
}

static void bg__write_all(int fd, const char *data, size_t len);

static void bg__debug_log_probe(const char *tag, const char *resp, size_t rlen) {
    const char *dbg = getenv("BITGFX_GFX_DEBUG");
    if (!dbg || !dbg[0] || strcmp(dbg, "0") == 0) return;
    fprintf(stderr, "[bitgfx %s] caps=0x%x mouse1016=%d resp(%zu)=\"", tag, bg__gfx_caps, bg__mouse_1016, rlen);
    for (size_t i = 0; i < rlen; i++) {
        unsigned char c = (unsigned char)resp[i];
        if (c == 0x1b) fputs("\\e", stderr);
        else if (c < 32 || c >= 127) fprintf(stderr, "\\x%02x", c);
        else fputc((int)c, stderr);
    }
    fputs("\"\n", stderr);
}

static size_t bg__read_probe_until(char *resp, size_t cap, int timeout_ms,
                                   int (*done_fn)(const char *buf)) {
    size_t rlen = 0;
    struct timespec t0, now;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    resp[0] = '\0';

    while (rlen + 1 < cap) {
        clock_gettime(CLOCK_MONOTONIC, &now);
        long elapsed_ms = (long)((now.tv_sec - t0.tv_sec) * 1000L +
                                 (now.tv_nsec - t0.tv_nsec) / 1000000L);
        int rem_ms = (int)((long)timeout_ms - elapsed_ms);
        if (rem_ms <= 0) break;

        struct pollfd pfd;
        pfd.fd      = STDIN_FILENO;
        pfd.events  = POLLIN;
        pfd.revents = 0;
        int pr = poll(&pfd, 1, rem_ms);
        if (pr < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (pr == 0) break;
        if (pfd.revents & POLLIN) {
            ssize_t nr = read(STDIN_FILENO, resp + rlen, cap - 1 - rlen);
            if (nr < 0) {
                if (errno == EINTR || errno == EAGAIN) continue;
                break;
            }
            if (nr == 0) break;
            rlen += (size_t)nr;
            resp[rlen] = '\0';
            if (done_fn && done_fn(resp)) break;
        }
    }
    resp[rlen] = '\0';
    return rlen;
}

static int bg__probe_has_da1(const char *buf) {
    const char *p = buf;
    while ((p = strstr(p, "\x1b[")) != NULL) {
        const char *q = p + 2;
        if (*q == '?') q++;
        int has_digit = 0;
        while (*q && ((*q >= '0' && *q <= '9') || *q == ';')) {
            if (*q >= '0' && *q <= '9') has_digit = 1;
            q++;
        }
        if (has_digit && *q == 'c') return 1;
        p += 2;
    }
    return 0;
}

static int bg__probe_has_dsr_or_ok(const char *buf) {
    if (strstr(buf, "\x1b[0n") || strstr(buf, "\x1b[3n")) return 1;
    const char *kp = strstr(buf, "\x1b_Gi=31337");
    if (kp && strstr(kp, "\x1b\\")) return 1;
    return 0;
}

static void bg__probe_gfx_caps(BgGfxProto want) {
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        bg__gfx_probed_csi   = 1;
        bg__gfx_probed_kitty = 1;
        return;
    }

    int need_csi   = !bg__gfx_probed_csi;
    int need_kitty = (!bg__gfx_probed_kitty && (want == BG__GFX_NONE || want == BG__GFX_KITTY));
    if (!need_csi && !need_kitty) return;

    struct termios saved_t;
    int restored = 0;
    if (!bg__termios_saved && tcgetattr(STDIN_FILENO, &saved_t) == 0) {
        struct termios raw = saved_t;
        raw.c_lflag &= ~(tcflag_t)(ECHO | ICANON | ISIG);
        raw.c_iflag &= ~(tcflag_t)(IXON | ICRNL);
        raw.c_cc[VMIN]  = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
        restored = 1;
    }

    if (need_csi) {
        bg__gfx_probed_csi = 1;
        /* Pure CSI probe: SGR-Pixels 1016 DECRQM, XTSMGRAPHICS, XTVERSION, text-area px (14t), DA1. */
        const char *csi_seq = "\x1b[?1016h\x1b[?1016$p\x1b[?1;1;0S\x1b[>q\x1b[14t\x1b[c";
        bg__write_all(STDOUT_FILENO, csi_seq, strlen(csi_seq));

        char resp[1024];
        size_t rlen = bg__read_probe_until(resp, sizeof(resp), 250, bg__probe_has_da1);
        int da1_seen = bg__probe_has_da1(resp);
        bg__gfx_da1_seen = da1_seen;

        /* Verify SGR-Pixels Mouse Mode (1016) via DECRPM "\x1b[?1016;<Pm>$y" (1=set, 3=perm set) */
        const char *mp = strstr(resp, "\x1b[?1016;");
        if (mp) {
            int pm = -1;
            if (sscanf(mp + 8, "%d$y", &pm) == 1 && (pm == 1 || pm == 3)) {
                bg__mouse_1016 = 1;
            }
        }

        /* 0. Text-area pixel size via CSI 14t "\x1b[4;<height_px>;<width_px>t" */
        const char *tp14 = strstr(resp, "\x1b[4;");
        if (tp14) {
            int ph = 0, pw = 0;
            if (sscanf(tp14 + 4, "%d;%dt", &ph, &pw) == 2 && pw > 0 && ph > 0) {
                bg__csi_xpx = pw;
                bg__csi_ypx = ph;
                if (bg__term_xpx <= 0 || bg__term_ypx <= 0) {
                    bg__term_xpx = pw;
                    bg__term_ypx = ph;
                }
            }
        }

        /* 1. Sixel via DA1 "\x1b[?...;4...c" (with optional '?') */
        const char *dp = resp;
        while ((dp = strstr(dp, "\x1b[")) != NULL) {
            const char *q = dp + 2;
            if (*q == '?') q++;
            while (*q && ((*q >= '0' && *q <= '9') || *q == ';')) {
                int val = 0, any = 0;
                while (*q >= '0' && *q <= '9') {
                    val = val * 10 + (*q - '0');
                    any = 1;
                    q++;
                }
                if (any && val == 4 && (*q == ';' || *q == 'c')) {
                    bg__gfx_caps |= (1u << 2);
                    break;
                }
                if (*q == ';') q++;
            }
            dp += 2;
        }

        /* 2. Sixel via XTSMGRAPHICS "\x1b[?1;0;<N>S" (N > 0 color registers) */
        const char *sp = resp;
        while ((sp = strstr(sp, "\x1b[?1;0;")) != NULL) {
            const char *q = sp + 7;
            int nregs = 0, any = 0;
            while (*q >= '0' && *q <= '9') {
                nregs = nregs * 10 + (*q - '0');
                any = 1;
                q++;
            }
            if (any && nregs > 0 && (*q == 'S' || *q == ';')) {
                bg__gfx_caps |= (1u << 2);
                break;
            }
            sp += 7;
        }

        /* 3. iTerm2 Inline (OSC 1337): verify via XTVERSION reply (or iTerm.app + DA1 locally) */
        const char *xt = strstr(resp, "\x1bP>|");
        if (xt) {
            const char *st = strstr(xt, "\x1b\\");
            size_t xtlen = st ? (size_t)(st - xt) : strlen(xt);
            char xbuf[256];
            if (xtlen >= sizeof(xbuf)) xtlen = sizeof(xbuf) - 1;
            memcpy(xbuf, xt, xtlen);
            xbuf[xtlen] = '\0';
            if (strstr(xbuf, "iTerm2") || strstr(xbuf, "WezTerm") || strstr(xbuf, "mintty")) {
                bg__gfx_caps |= (1u << 1);
            }
        } else if (da1_seen && !getenv("SSH_CONNECTION")) {
            const char *tp = getenv("TERM_PROGRAM");
            if (tp && (strcmp(tp, "iTerm.app") == 0 || strcmp(tp, "WezTerm") == 0)) {
                bg__gfx_caps |= (1u << 1);
            }
        }
        bg__debug_log_probe("csi", resp, rlen);
    }

    if (need_kitty) {
        bg__gfx_probed_kitty = 1;
        const char *k_seq = "\x1b_Gi=31337,s=1,v=1,a=q,t=d,f=24;AAAA\x1b\\\x1b[5n";
        bg__write_all(STDOUT_FILENO, k_seq, strlen(k_seq));

        char resp[512];
        size_t rlen = bg__read_probe_until(resp, sizeof(resp), 300, bg__probe_has_dsr_or_ok);
        const char *kp = strstr(resp, "\x1b_Gi=31337");
        if (kp) {
            const char *st = strstr(kp, "\x1b\\");
            const char *ok = strstr(kp, ";OK");
            if (ok && (!st || ok < st)) {
                bg__gfx_caps |= (1u << 0);
            }
        }
        bg__debug_log_probe("kitty", resp, rlen);
    }

    if (restored) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved_t);
    }
}

static BgGfxProto bg__select_gfx_proto(BgGfxProto want) {
    bg__probe_gfx_caps(want);
    if (want == BG__GFX_KITTY)  return (bg__gfx_caps & (1u << 0)) ? BG__GFX_KITTY  : BG__GFX_NONE;
    if (want == BG__GFX_ITERM2) return (bg__gfx_caps & (1u << 1)) ? BG__GFX_ITERM2 : BG__GFX_NONE;
    if (want == BG__GFX_SIXEL)  return (bg__gfx_caps & (1u << 2)) ? BG__GFX_SIXEL  : BG__GFX_NONE;
    if (bg__gfx_caps & (1u << 0)) return BG__GFX_KITTY;
    if (bg__gfx_caps & (1u << 1)) return BG__GFX_ITERM2;
    if (bg__gfx_caps & (1u << 2)) return BG__GFX_SIXEL;
    return BG__GFX_NONE;
}

static void bg__detect_term_mode(void) {
    const char *mode = getenv("BITGFX_MODE");
    BgGfxProto want = BG__GFX_NONE;
    int parsed = bg__parse_term_mode(mode, &bg__term_mode, &want);
    if (parsed && bg__term_mode == BG__TERM_GFX) {
        BgGfxProto chosen = bg__select_gfx_proto(want);
        if (chosen != BG__GFX_NONE) {
            bg__gfx_proto = chosen;
            bg__gfx_want  = want;
            bg__sync_cell_dims();
            return;
        }
        parsed = 0; /* Requested graphics protocol unsupported; fall back safely */
    }
    if (!parsed) {
        if (getenv("SSH_TTY") || getenv("SSH_CONNECTION")) {
            bg__term_mode = BG__TERM_QUADRANT;
        } else {
            bg__term_mode = BG__TERM_QUADRANT;
#ifdef __ANDROID__
            const char *home = getenv("HOME");
            if (home && home[0]) {
                char font_path[512];
                int n = snprintf(font_path, sizeof(font_path), "%s/.termux/font.ttf", home);
                if (n > 0 && (size_t)n < sizeof(font_path) && access(font_path, R_OK) == 0) {
                    bg__term_mode = BG__TERM_3X4;
                }
            }
#endif
        }
    }
    bg__gfx_proto = BG__GFX_NONE;
    bg__sync_cell_dims();
}

static void bg__on_sigwinch(int sig) {
    (void)sig;
    bg__winch_flag = 1;
}

static void bg__write_all(int fd, const char *data, size_t len) {
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, data + off, len - off);
        if (w > 0) {
            off += (size_t)w;
        } else if (w < 0 && (errno == EINTR || errno == EAGAIN)) {
            continue;
        } else {
            break;
        }
    }
}

static void bg__query_winsize(int *cols, int *rows) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 1) {
        bg__term_raw_rows = (int)ws.ws_row;
        *cols = (int)ws.ws_col;
        *rows = (int)ws.ws_row - 1; /* keep 1 bottom row free to prevent scroll */
        if (ws.ws_xpixel > 0 && ws.ws_ypixel > 0) {
            bg__term_xpx = (int)ws.ws_xpixel;
            bg__term_ypx = (int)ws.ws_ypixel;
        } else {
            bg__term_xpx = bg__csi_xpx;
            bg__term_ypx = bg__csi_ypx;
        }
    } else {
        bg__term_raw_rows = 25;
        *cols = 80;
        *rows = 24;
        bg__term_xpx = bg__csi_xpx;
        bg__term_ypx = bg__csi_ypx;
    }
}

static int bg__ensure_term_buf(int cells_x, int cells_y) {
    if (cells_x < 1) cells_x = 1;
    if (cells_y < 1) cells_y = 1;
    size_t cell_count = (size_t)cells_x * (size_t)cells_y;
    /* Worst-case cell: cursor jump (12) + FG SGR (19) + BG SGR (19) + UTF-8 (4) = 54 <= 58 */
    size_t need_cap = cell_count * 58u + (size_t)cells_y * 16u + 64u;

    if (!bg__term_buf || need_cap > bg__term_buf_cap) {
        char *new_tbuf = (char *)malloc(need_cap);
        if (!new_tbuf) return 0;
        free(bg__term_buf);
        bg__term_buf     = new_tbuf;
        bg__term_buf_cap = need_cap;
    }

    if (!bg__prev_cells || cell_count > bg__prev_cells_cap) {
        uint64_t *new_prev = (uint64_t *)calloc(cell_count, sizeof(uint64_t));
        if (!new_prev) return 0;
        free(bg__prev_cells);
        bg__prev_cells     = new_prev;
        bg__prev_cells_cap = cell_count;
        bg__prev_cols      = 0;
        bg__prev_rows      = 0;
    }
    return 1;
}

static int bg__resize_buffers(int new_w, int new_h) {
    if (new_w < bg__cell_w) new_w = bg__cell_w;
    if (new_h < bg__cell_h) new_h = bg__cell_h;

    uint32_t *new_px = (uint32_t *)calloc((size_t)new_w * (size_t)new_h, sizeof(uint32_t));
    if (!new_px) return 0;

    int cells_x = (new_w + bg__cell_w - 1) / bg__cell_w;
    int cells_y = (new_h + bg__cell_h - 1) / bg__cell_h;
    if (bg__term_cols > cells_x) cells_x = bg__term_cols;
    if (bg__term_rows > cells_y) cells_y = bg__term_rows;

    if (!bg__ensure_term_buf(cells_x, cells_y)) {
        free(new_px);
        return 0;
    }

    if (bg__pixels) {
        int copy_w = new_w < bg__width  ? new_w : bg__width;
        int copy_h = new_h < bg__height ? new_h : bg__height;
        for (int y = 0; y < copy_h; y++) {
            memcpy(new_px + (size_t)y * (size_t)new_w,
                   bg__pixels + (size_t)y * (size_t)bg__width,
                   (size_t)copy_w * sizeof(uint32_t));
        }
        free(bg__pixels);
    }

    bg__pixels = new_px;
    bg__width  = new_w;
    bg__height = new_h;
    return 1;
}

int bg_init(int width, int height, const char *title) {
    (void)title;
    bg__should_close  = 0;
    bg__mouse_buttons = 0;
    bg__mouse_click   = 0;
    bg__key_head      = 0;
    bg__key_tail      = 0;
    bg__focused_tb    = NULL;
    bg__gfx_has_prev  = 0;

    if (!bg__termios_saved && tcgetattr(STDIN_FILENO, &bg__orig_termios) == 0) {
        bg__termios_saved = 1;
        struct termios raw = bg__orig_termios;
        raw.c_lflag &= ~(tcflag_t)(ECHO | ICANON | ISIG);
        raw.c_iflag &= ~(tcflag_t)(IXON | ICRNL);
        /* Non-blocking reads via VMIN=0/VTIME=0 so we do not set O_NONBLOCK
           on a file description shared with STDOUT_FILENO. */
        raw.c_cc[VMIN]  = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    }

    bg__query_winsize(&bg__term_cols, &bg__term_rows);
    bg__probe_gfx_caps(BG__GFX_SIXEL); /* Probe CSI once (1016 pixel mouse, 14t size, Sixel/iTerm2) without Kitty APC */
    bg__detect_term_mode();
    bg__sync_cell_dims();

    if (width <= 0 || height <= 0) {
        bg__auto_resize = 1;
        width  = bg__term_cols * bg__cell_w;
        height = bg__term_rows * bg__cell_h;
    } else {
        bg__auto_resize = 0;
    }

    if (!bg__resize_buffers(width, height)) {
        if (bg__termios_saved) {
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &bg__orig_termios);
            bg__termios_saved = 0;
        }
        return 0;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = bg__on_sigwinch;
    sigaction(SIGWINCH, &sa, NULL);

    const char *init_seq = bg__mouse_1016
        ? "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[?1000h\x1b[?1002h\x1b[?1006h\x1b[?1016h"
        : "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[?1000h\x1b[?1002h\x1b[?1006h";
    bg__write_all(STDOUT_FILENO, init_seq, strlen(init_seq));
    return 1;
}

void bg_poll_events(void) {
    bg__mouse_click = 0;

    if (bg__winch_flag) {
        bg__winch_flag = 0;
        bg__query_winsize(&bg__term_cols, &bg__term_rows);
        bg__sync_cell_dims();
        if (bg__auto_resize) {
            bg__resize_buffers(bg__term_cols * bg__cell_w, bg__term_rows * bg__cell_h);
        } else {
            bg__ensure_term_buf(bg__term_cols, bg__term_rows);
        }
        if (bg__prev_cells && bg__prev_cells_cap > 0) {
            memset(bg__prev_cells, 0, bg__prev_cells_cap * sizeof(uint64_t));
        }
        bg__prev_cols = 0;
        bg__prev_rows = 0;
        bg__gfx_has_prev = 0;
        bg__write_all(STDOUT_FILENO, "\x1b[2J", 4);
    }

    unsigned char buf[128];
    ssize_t n;
    while ((n = read(STDIN_FILENO, buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';
        size_t i = 0;
        while (i < (size_t)n) {
            if (buf[i] == 3) {
                bg__should_close = 1;
                return;
            }

            if (i + 5 < (size_t)n && buf[i] == 0x1b && buf[i + 1] == '[' && buf[i + 2] == '<') {
                int btn = 0, col = 1, row = 1;
                char kind = 0;
                int consumed = 0;
                if (sscanf((const char *)buf + i + 3, "%d;%d;%d%c%n",
                           &btn, &col, &row, &kind, &consumed) == 4 &&
                    (kind == 'M' || kind == 'm') && consumed > 0) {
                    int px, py;
                    if (bg__mouse_1016) {
                        /* SGR-Pixels Mode 1016: col/row are 1-based terminal pixel coordinates. */
                        int64_t tpx = (int64_t)(col - 1);
                        int64_t tpy = (int64_t)(row - 1);
                        if (tpx < 0) tpx = 0;
                        if (tpy < 0) tpy = 0;
                        if (bg__term_mode == BG__TERM_GFX && bg__gfx_proto == BG__GFX_SIXEL &&
                            bg__sixel_w > 0 && bg__sixel_h > 0) {
                            px = (int)((tpx * bg__width)  / bg__sixel_w);
                            py = (int)((tpy * bg__height) / bg__sixel_h);
                        } else {
                            int act_w = (bg__term_xpx > 0) ? bg__term_xpx : (bg__term_cols * 8);
                            int act_h = (bg__term_ypx > 0 && bg__term_raw_rows > 0)
                                ? (int)(((int64_t)bg__term_ypx * bg__term_rows) / bg__term_raw_rows)
                                : (bg__term_rows * 16);
                            if (act_w < 1) act_w = 1;
                            if (act_h < 1) act_h = 1;
                            px = (int)((tpx * bg__width)  / act_w);
                            py = (int)((tpy * bg__height) / act_h);
                        }
                    } else if (bg__term_mode == BG__TERM_GFX && bg__gfx_proto == BG__GFX_SIXEL &&
                               bg__term_xpx > 0 && bg__term_ypx > 0 &&
                               bg__sixel_w > 0 && bg__sixel_h > 0 &&
                               bg__term_cols > 0 && bg__term_raw_rows > 0) {
                        int64_t tpx = ((int64_t)(col - 1) * 2 + 1) * bg__term_xpx / (2 * (int64_t)bg__term_cols);
                        int64_t tpy = ((int64_t)(row - 1) * 2 + 1) * bg__term_ypx / (2 * (int64_t)bg__term_raw_rows);
                        px = (int)((tpx * bg__width)  / bg__sixel_w);
                        py = (int)((tpy * bg__height) / bg__sixel_h);
                    } else {
                        px = (col - 1) * bg__cell_w + (bg__cell_w / 2);
                        py = (row - 1) * bg__cell_h + (bg__cell_h / 2);
                        if (!bg__auto_resize && bg__term_cols > 0 && bg__term_rows > 0) {
                            px = (px * bg__width)  / (bg__term_cols * bg__cell_w);
                            py = (py * bg__height) / (bg__term_rows * bg__cell_h);
                        }
                    }
                    bg__mouse_x = bg__clamp(px, 0, bg__width  - 1);
                    bg__mouse_y = bg__clamp(py, 0, bg__height - 1);

                    int base_btn = btn & 3;
                    if ((btn & (32 | 64)) == 0) {
                        if (kind == 'M') {
                            if (base_btn == 0) { bg__mouse_buttons |= (1 << 0); bg__mouse_click = 1; }
                            if (base_btn == 2)   bg__mouse_buttons |= (1 << 1);
                            if (base_btn == 1)   bg__mouse_buttons |= (1 << 2);
                        } else {
                            if (base_btn == 0) bg__mouse_buttons &= ~(1 << 0);
                            if (base_btn == 2) bg__mouse_buttons &= ~(1 << 1);
                            if (base_btn == 1) bg__mouse_buttons &= ~(1 << 2);
                        }
                    } else if (kind == 'm' && (btn & 64) == 0) {
                        if (base_btn == 0) bg__mouse_buttons &= ~(1 << 0);
                        if (base_btn == 2) bg__mouse_buttons &= ~(1 << 1);
                        if (base_btn == 1) bg__mouse_buttons &= ~(1 << 2);
                    }
                    i += (size_t)(3 + consumed);
                    continue;
                }
            }

            if (i + 2 < (size_t)n && buf[i] == 0x1b && buf[i + 1] == '[') {
                uint32_t k = BG_KEY_NONE;
                switch (buf[i + 2]) {
                    case 'A': k = BG_KEY_UP;    i += 3; break;
                    case 'B': k = BG_KEY_DOWN;  i += 3; break;
                    case 'C': k = BG_KEY_RIGHT; i += 3; break;
                    case 'D': k = BG_KEY_LEFT;  i += 3; break;
                    case 'H': k = BG_KEY_HOME;  i += 3; break;
                    case 'F': k = BG_KEY_END;   i += 3; break;
                    case '1':
                    case '7':
                        if (i + 3 < (size_t)n && buf[i + 3] == '~') {
                            k = BG_KEY_HOME;
                            i += 4;
                        }
                        break;
                    case '3':
                        if (i + 3 < (size_t)n && buf[i + 3] == '~') {
                            k = BG_KEY_DELETE;
                            i += 4;
                        }
                        break;
                    case '4':
                    case '8':
                        if (i + 3 < (size_t)n && buf[i + 3] == '~') {
                            k = BG_KEY_END;
                            i += 4;
                        }
                        break;
                    default: break;
                }
                if (k != BG_KEY_NONE) {
                    bg__key_push(k);
                    continue;
                }
            }

            if (i + 2 < (size_t)n && buf[i] == 0x1b && buf[i + 1] == 'O') {
                uint32_t k = BG_KEY_NONE;
                if (buf[i + 2] == 'H')      { k = BG_KEY_HOME; i += 3; }
                else if (buf[i + 2] == 'F') { k = BG_KEY_END;  i += 3; }
                if (k != BG_KEY_NONE) {
                    bg__key_push(k);
                    continue;
                }
            }

            unsigned char c = buf[i++];
            if (c == 127 || c == 8)        bg__key_push(BG_KEY_BACKSPACE);
            else if (c == 9)               bg__key_push(BG_KEY_TAB);
            else if (c == 13 || c == 10)   bg__key_push(BG_KEY_ENTER);
            else if (c == 27)              bg__key_push(BG_KEY_ESCAPE);
            else if (c >= 32 && c <= 126)  bg__key_push((uint32_t)c);
        }
    }
}

static inline uint32_t bg__sample_pixel(int tx, int ty, int disp_w, int disp_h) {
    if (disp_w == bg__width && disp_h == bg__height) {
        int sx = tx < bg__width  ? tx : bg__width  - 1;
        int sy = ty < bg__height ? ty : bg__height - 1;
        return bg__pixels[(size_t)sy * (size_t)bg__width + (size_t)sx] & 0x00FFFFFFu;
    }

    int sx0 = (int)(((int64_t)tx * bg__width) / disp_w);
    int sy0 = (int)(((int64_t)ty * bg__height) / disp_h);
    int sx1 = (int)(((int64_t)(tx + 1) * bg__width) / disp_w);
    int sy1 = (int)(((int64_t)(ty + 1) * bg__height) / disp_h);

    if (sx0 >= bg__width)  sx0 = bg__width  - 1;
    if (sy0 >= bg__height) sy0 = bg__height - 1;
    if (sx1 <= sx0) sx1 = sx0 + 1;
    if (sy1 <= sy0) sy1 = sy0 + 1;
    if (sx1 > bg__width)  sx1 = bg__width;
    if (sy1 > bg__height) sy1 = bg__height;

    if (sx1 - sx0 == 1 && sy1 - sy0 == 1) {
        return bg__pixels[(size_t)sy0 * (size_t)bg__width + (size_t)sx0] & 0x00FFFFFFu;
    }

    int step_x = (sx1 - sx0) > 4 ? (sx1 - sx0) / 4 : 1;
    int step_y = (sy1 - sy0) > 4 ? (sy1 - sy0) / 4 : 1;
    uint32_t sr = 0, sg = 0, sb = 0, cnt = 0;
    for (int sy = sy0; sy < sy1; sy += step_y) {
        const uint32_t *row = bg__pixels + (size_t)sy * (size_t)bg__width;
        for (int sx = sx0; sx < sx1; sx += step_x) {
            uint32_t c = row[sx];
            sr += (c >> 16) & 0xFFu;
            sg += (c >> 8)  & 0xFFu;
            sb += c & 0xFFu;
            cnt++;
        }
    }
    return ((sr / cnt) << 16) | ((sg / cnt) << 8) | (sb / cnt);
}

static inline int bg__block_has_text_tag(
    int tx, int ty, int bw, int bh, int disp_w, int disp_h) {
    int sx0 = (int)(((int64_t)tx * bg__width) / disp_w);
    int sy0 = (int)(((int64_t)ty * bg__height) / disp_h);
    int sx1 = (int)(((int64_t)(tx + bw) * bg__width + disp_w - 1) / disp_w);
    int sy1 = (int)(((int64_t)(ty + bh) * bg__height + disp_h - 1) / disp_h);
    if (sx0 < 0) sx0 = 0;
    if (sy0 < 0) sy0 = 0;
    if (sx1 > bg__width)  sx1 = bg__width;
    if (sy1 > bg__height) sy1 = bg__height;
    for (int sy = sy0; sy < sy1; sy++) {
        const uint32_t *row = bg__pixels + (size_t)sy * (size_t)bg__width;
        for (int sx = sx0; sx < sx1; sx++) {
            if (row[sx] & 0x01000000u) return 1;
        }
    }
    return 0;
}

static inline int bg__is_solid_region_2x4(
    int bx, int by, int disp_w, int disp_h, uint32_t fg) {
    for (int dy = 0; dy < 4; dy++) {
        int y = by + dy;
        if (y >= disp_h) break;
        int w = 2;
        for (int s = 1; s <= 2 && bx - s >= 0; s++) {
            if (bg__sample_pixel(bx - s, y, disp_w, disp_h) == fg) w++; else break;
        }
        for (int s = 0; s < 2 && bx + 2 + s < disp_w; s++) {
            if (bg__sample_pixel(bx + 2 + s, y, disp_w, disp_h) == fg) w++; else break;
        }
        if (w < 4) return 0;
    }
    for (int dx = 0; dx < 2; dx++) {
        int x = bx + dx;
        if (x >= disp_w) break;
        int h = 4;
        for (int s = 1; s <= 2 && by - s >= 0; s++) {
            if (bg__sample_pixel(x, by - s, disp_w, disp_h) == fg) h++; else break;
        }
        for (int s = 0; s < 2 && by + 4 + s < disp_h; s++) {
            if (bg__sample_pixel(x, by + 4 + s, disp_w, disp_h) == fg) h++; else break;
        }
        if (h < 5) return 0;
    }
    return 1;
}

static inline uint32_t bg__find_contrast_bg(
    int bx, int by, int disp_w, int disp_h, uint32_t fg) {
    int best_d2 = 0x7FFFFFFF;
    uint32_t best_c = fg;
    int best_nontext_d2 = 0x7FFFFFFF;
    uint32_t best_nontext_c = fg;
    int x0 = bx - 4; if (x0 < 0) x0 = 0;
    int y0 = by - 4; if (y0 < 0) y0 = 0;
    int x1 = bx + 6; if (x1 > disp_w) x1 = disp_w;
    int y1 = by + 8; if (y1 > disp_h) y1 = disp_h;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            if (x >= bx && x < bx + 2 && y >= by && y < by + 4) continue;
            uint32_t c = bg__sample_pixel(x, y, disp_w, disp_h);
            if (c == fg) continue;
            int dx = (x < bx) ? (bx - x) : (x >= bx + 2 ? x - (bx + 1) : 0);
            int dy = (y < by) ? (by - y) : (y >= by + 4 ? y - (by + 3) : 0);
            int d2 = dx * dx + dy * dy;
            if (d2 < best_d2) { best_d2 = d2; best_c = c; }
            if (!bg__block_has_text_tag(x, y, 1, 1, disp_w, disp_h) && d2 < best_nontext_d2) {
                best_nontext_d2 = d2;
                best_nontext_c = c;
            }
        }
    }
    return (best_nontext_c != fg) ? best_nontext_c : best_c;
}

static inline uint32_t bg__encode_block_quantized(
    int x0, int y0, int bw, int bh, int disp_w, int disp_h,
    const uint32_t *bit_lut, uint32_t base_cp, uint32_t full_mask,
    uint32_t *out_fg, uint32_t *out_bg) {
    uint32_t px[12];
    int count = bw * bh;

    int all_same = 1;
    int min_r = 255, max_r = 0, min_g = 255, max_g = 0, min_b = 255, max_b = 0;

    for (int dy = 0; dy < bh; dy++) {
        for (int dx = 0; dx < bw; dx++) {
            uint32_t c = bg__sample_pixel(x0 + dx, y0 + dy, disp_w, disp_h);
            int idx = dy * bw + dx;
            px[idx] = c;
            if (idx > 0 && c != px[0]) all_same = 0;

            int r = (int)((c >> 16) & 0xFFu);
            int g = (int)((c >> 8)  & 0xFFu);
            int b = (int)(c & 0xFFu);
            if (r < min_r) min_r = r;
            if (r > max_r) max_r = r;
            if (g < min_g) min_g = g;
            if (g > max_g) max_g = g;
            if (b < min_b) min_b = b;
            if (b > max_b) max_b = b;
        }
    }

    if (all_same) {
        *out_fg = px[0];
        *out_bg = px[0];
        return base_cp + full_mask;
    }

    /* Seed 2-means from widest RGB channel endpoints (handles equal-luminance colors) */
    int sr = max_r - min_r, sg = max_g - min_g, sb = max_b - min_b;
    int axis = (sg > sr && sg >= sb) ? 1 : (sb > sr && sb >= sg ? 2 : 0);
    uint32_t c0 = px[0], c1 = px[0];
    int lo = 999, hi = -1;
    for (int i = 0; i < count; i++) {
        int v = (axis == 0) ? (int)((px[i] >> 16) & 0xFFu)
                            : (axis == 1 ? (int)((px[i] >> 8) & 0xFFu) : (int)(px[i] & 0xFFu));
        if (v < lo) { lo = v; c0 = px[i]; }
        if (v > hi) { hi = v; c1 = px[i]; }
    }

    int fg_r = (int)((c1 >> 16) & 0xFFu), fg_g = (int)((c1 >> 8) & 0xFFu), fg_b = (int)(c1 & 0xFFu);
    int bg_r = (int)((c0 >> 16) & 0xFFu), bg_g = (int)((c0 >> 8) & 0xFFu), bg_b = (int)(c0 & 0xFFu);
    uint32_t mask = 0;

    for (int pass = 0; pass < 2; pass++) {
        int fr = 0, fg_ = 0, fb = 0, fc = 0;
        int br = 0, bg_ = 0, bb = 0, bc = 0;
        mask = 0;
        for (int i = 0; i < count; i++) {
            int r = (int)((px[i] >> 16) & 0xFFu);
            int g = (int)((px[i] >> 8)  & 0xFFu);
            int b = (int)(px[i] & 0xFFu);

            int d_fg = (r - fg_r) * (r - fg_r) + (g - fg_g) * (g - fg_g) + (b - fg_b) * (b - fg_b);
            int d_bg = (r - bg_r) * (r - bg_r) + (g - bg_g) * (g - bg_g) + (b - bg_b) * (b - bg_b);
            if (d_fg <= d_bg) {
                mask |= bit_lut[i];
                fr += r; fg_ += g; fb += b; fc++;
            } else {
                br += r; bg_ += g; bb += b; bc++;
            }
        }
        if (fc == 0 || bc == 0) {
            uint32_t mean = (fc > 0)
                ? (((uint32_t)(fr / fc) << 16) | ((uint32_t)(fg_ / fc) << 8) | (uint32_t)(fb / fc))
                : (((uint32_t)(br / bc) << 16) | ((uint32_t)(bg_ / bc) << 8) | (uint32_t)(bb / bc));
            *out_fg = mean;
            *out_bg = mean;
            return base_cp + full_mask;
        }
        fg_r = fr / fc; fg_g = fg_ / fc; fg_b = fb / fc;
        bg_r = br / bc; bg_g = bg_ / bc; bg_b = bb / bc;
    }

    *out_fg = ((uint32_t)fg_r << 16) | ((uint32_t)fg_g << 8) | (uint32_t)fg_b;
    *out_bg = ((uint32_t)bg_r << 16) | ((uint32_t)bg_g << 8) | (uint32_t)bg_b;
    return base_cp + mask;
}

static inline char *bg__write_sgr_rgb(char *p, int is_bg, uint32_t rgb) {
    *p++ = '\x1b';
    *p++ = '[';
    *p++ = is_bg ? '4' : '3';
    *p++ = '8';
    *p++ = ';';
    *p++ = '2';
    *p++ = ';';

    uint8_t comps[3] = {
        (uint8_t)((rgb >> 16) & 0xFFu),
        (uint8_t)((rgb >> 8)  & 0xFFu),
        (uint8_t)(rgb & 0xFFu)
    };
    for (int c = 0; c < 3; c++) {
        uint8_t v = comps[c];
        if (v >= 100) {
            *p++ = (char)('0' + (v / 100));
            *p++ = (char)('0' + ((v / 10) % 10));
            *p++ = (char)('0' + (v % 10));
        } else if (v >= 10) {
            *p++ = (char)('0' + (v / 10));
            *p++ = (char)('0' + (v % 10));
        } else {
            *p++ = (char)('0' + v);
        }
        *p++ = (c < 2) ? ';' : 'm';
    }
    return p;
}

static inline char *bg__write_cursor_pos(char *p, int row1, int col1) {
    /* Writes 1-based "\x1b[row;colH" without sprintf */
    *p++ = '\x1b';
    *p++ = '[';
    int vals[2] = { row1, col1 };
    for (int k = 0; k < 2; k++) {
        int v = vals[k];
        if (v < 1) v = 1;
        char tmp[12];
        int len = 0;
        while (v > 0) {
            tmp[len++] = (char)('0' + (v % 10));
            v /= 10;
        }
        while (len > 0) {
            *p++ = tmp[--len];
        }
        *p++ = (k == 0) ? ';' : 'H';
    }
    return p;
}

static inline uint32_t bg__encode_quadrant(
    int x0, int y0, int disp_w, int disp_h,
    uint32_t *out_fg, uint32_t *out_bg) {
    static const uint32_t quad_cp[16] = {
        0x0020u, /* 0000: ' ' */
        0x2598u, /* 0001: quadrant upper left */
        0x259Du, /* 0010: quadrant upper right */
        0x2580u, /* 0011: upper half block */
        0x2596u, /* 0100: quadrant lower left */
        0x258Cu, /* 0101: left half block */
        0x259Eu, /* 0110: quadrant upper right & lower left */
        0x259Bu, /* 0111: quadrant upper left, upper right & lower left */
        0x2597u, /* 1000: quadrant lower right */
        0x259Au, /* 1001: quadrant upper left & lower right */
        0x2590u, /* 1010: right half block */
        0x259Cu, /* 1011: quadrant upper left, upper right & lower right */
        0x2584u, /* 1100: lower half block */
        0x2599u, /* 1101: quadrant upper left, lower left & lower right */
        0x259Fu, /* 1110: quadrant upper right, lower left & lower right */
        0x2588u  /* 1111: full block */
    };

    uint32_t p[4];
    p[0] = bg__sample_pixel(x0,     y0,     disp_w, disp_h);
    p[1] = bg__sample_pixel(x0 + 1, y0,     disp_w, disp_h);
    p[2] = bg__sample_pixel(x0,     y0 + 1, disp_w, disp_h);
    p[3] = bg__sample_pixel(x0 + 1, y0 + 1, disp_w, disp_h);

    if (p[0] == p[1] && p[1] == p[2] && p[2] == p[3]) {
        *out_fg = p[0];
        *out_bg = p[0];
        return 0x0020u;
    }

    int r[4], g[4], b[4];
    for (int i = 0; i < 4; i++) {
        r[i] = (int)((p[i] >> 16) & 0xFFu);
        g[i] = (int)((p[i] >> 8)  & 0xFFu);
        b[i] = (int)(p[i] & 0xFFu);
    }

    int best_err = 0x7FFFFFFF;
    int best_m = 3;
    uint32_t best_fg = p[0], best_bg = p[2];

    for (int m = 1; m <= 7; m++) {
        int fr = 0, fg_ = 0, fb = 0, fc = 0;
        int br = 0, bg_ = 0, bb = 0, bc = 0;
        for (int i = 0; i < 4; i++) {
            if ((m >> i) & 1) {
                fr += r[i]; fg_ += g[i]; fb += b[i]; fc++;
            } else {
                br += r[i]; bg_ += g[i]; bb += b[i]; bc++;
            }
        }
        fr /= fc; fg_ /= fc; fb /= fc;
        br /= bc; bg_ /= bc; bb /= bc;

        int err = 0;
        for (int i = 0; i < 4; i++) {
            int dr, dg, db;
            if ((m >> i) & 1) {
                dr = r[i] - fr; dg = g[i] - fg_; db = b[i] - fb;
            } else {
                dr = r[i] - br; dg = g[i] - bg_; db = b[i] - bb;
            }
            err += dr * dr + dg * dg + db * db;
        }
        if (err < best_err) {
            best_err = err;
            best_m   = m;
            best_fg  = ((uint32_t)fr << 16) | ((uint32_t)fg_ << 8) | (uint32_t)fb;
            best_bg  = ((uint32_t)br << 16) | ((uint32_t)bg_ << 8) | (uint32_t)bb;
            if (err == 0) break;
        }
    }

    if (best_fg == best_bg) {
        *out_fg = best_bg;
        *out_bg = best_bg;
        return 0x0020u;
    }

    *out_fg = best_fg;
    *out_bg = best_bg;
    return quad_cp[best_m];
}

typedef struct {
    uint32_t cp;
    uint64_t m[3]; /* 8x24 sub-cell bitmap: m[y >> 3] bit (((y & 7) << 3) + x) */
} BgBlockGlyph;

#define BG__MAX_BLOCK_GLYPHS 528
static BgBlockGlyph bg__block_lut[BG__MAX_BLOCK_GLYPHS];
static int          bg__block_lut_count = 0;

static inline int bg__popcnt64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(x);
#else
    x = x - ((x >> 1) & 0x5555555555555555ULL);
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
    return (int)((x * 0x0101010101010101ULL) >> 56);
#endif
}

static inline void bg__blk_rect(uint64_t m[3], int x0, int y0, int x1, int y1) {
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > 8) x1 = 8; if (y1 > 24) y1 = 24;
    for (int y = y0; y < y1; y++) {
        uint64_t row_bits = 0;
        for (int x = x0; x < x1; x++) row_bits |= (1ULL << x);
        m[y >> 3] |= (row_bits << ((y & 7) << 3));
    }
}

static inline void bg__blk_halfplane(uint64_t m[3], int ax, int ay, int bx, int by, int tx, int ty) {
    /* Coordinates in 0..8 x 0..24; evaluated on 2x grid so pixel centers are odd (2x+1, 2y+1). */
    int dax = bx * 2 - ax * 2, day = by * 2 - ay * 2;
    int ref = dax * (ty * 2 - ay * 2) - day * (tx * 2 - ax * 2);
    for (int y = 0; y < 24; y++) {
        int py = y * 2 + 1;
        uint64_t row_bits = 0;
        for (int x = 0; x < 8; x++) {
            int px = x * 2 + 1;
            int val = dax * (py - ay * 2) - day * (px - ax * 2);
            if ((ref > 0 && val >= 0) || (ref < 0 && val <= 0)) row_bits |= (1ULL << x);
        }
        m[y >> 3] |= (row_bits << ((y & 7) << 3));
    }
}

static inline void bg__blk_line(uint64_t m[3], int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        bg__blk_rect(m, x0, y0, x0 + 1, y0 + 1);
        if (x0 == x1 && y0 == y1) break;
        int e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

static inline void bg__blk_add(uint32_t cp, const uint64_t m[3]) {
    if (bg__block_lut_count >= BG__MAX_BLOCK_GLYPHS) return;
    bg__block_lut[bg__block_lut_count].cp   = cp;
    bg__block_lut[bg__block_lut_count].m[0] = m[0];
    bg__block_lut[bg__block_lut_count].m[1] = m[1];
    bg__block_lut[bg__block_lut_count].m[2] = m[2];
    bg__block_lut_count++;
}

static inline uint32_t bg__octant_cp(uint8_t mask);

static void bg__init_block_lut(void) {
    if (bg__block_lut_count > 0) return;
    uint64_t m[3];

    /* 1. Block Elements (U+2580..U+259F, excluding shades U+2591..U+2593) */
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 8, 12); bg__blk_add(0x2580u, m); /* upper half */
    for (int k = 1; k <= 7; k++) {
        memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 24 - k * 3, 8, 24);
        bg__blk_add(0x2580u + (uint32_t)k, m); /* lower 1/8..7/8 */
    }
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 8, 24); bg__blk_add(0x2588u, m); /* full block */
    for (int k = 1; k <= 7; k++) {
        memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 8 - k, 24);
        bg__blk_add(0x2588u + (uint32_t)k, m); /* left 7/8..1/8 (2589..258F) */
    }
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 4, 0, 8, 24); bg__blk_add(0x2590u, m); /* right half */
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 8, 3);  bg__blk_add(0x2594u, m); /* upper 1/8 */
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 7, 0, 8, 24); bg__blk_add(0x2595u, m); /* right 1/8 */

    static const uint32_t quad_cps[10] = {
        0x2596u, 0x2597u, 0x2598u, 0x2599u, 0x259Au,
        0x259Bu, 0x259Cu, 0x259Du, 0x259Eu, 0x259Fu
    };
    static const uint8_t quad_masks[10] = {
        0x4u, 0x8u, 0x1u, 0xDu, 0x9u, 0x7u, 0xBu, 0x2u, 0x6u, 0xEu
    };
    for (int i = 0; i < 10; i++) {
        memset(m, 0, sizeof(m));
        if (quad_masks[i] & 1u) bg__blk_rect(m, 0, 0,  4, 12);
        if (quad_masks[i] & 2u) bg__blk_rect(m, 4, 0,  8, 12);
        if (quad_masks[i] & 4u) bg__blk_rect(m, 0, 12, 4, 24);
        if (quad_masks[i] & 8u) bg__blk_rect(m, 4, 12, 8, 24);
        bg__blk_add(quad_cps[i], m);
    }

    /* 2. Geometric Shapes Corner Wedges & Triangles (U+25E2..25E5, U+25F8..25FA, U+25FF) */
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 0, 24, 8, 0,  8, 24); bg__blk_add(0x25E2u, m);
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 0, 0,  8, 24, 0, 24); bg__blk_add(0x25E3u, m);
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 0, 24, 8, 0,  0, 0);  bg__blk_add(0x25E4u, m);
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 0, 0,  8, 24, 8, 0);  bg__blk_add(0x25E5u, m);
    /* U+25F8..25FA, U+25FF: smaller corner triangles (~5/8 cell) */
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 0, 15, 5, 0,  0, 0);  bg__blk_add(0x25F8u, m);
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 3, 0,  8, 15, 8, 0);  bg__blk_add(0x25F9u, m);
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 0, 9,  5, 24, 0, 24); bg__blk_add(0x25FAu, m);
    memset(m, 0, sizeof(m)); bg__blk_halfplane(m, 3, 24, 8, 9,  8, 24); bg__blk_add(0x25FFu, m);

    /* 3a. Sextants (U+1FB00..U+1FB3B — 60 chars, 2x3 grid) */
    {
        uint32_t scp = 0x1FB00u;
        for (int mask = 1; mask <= 62; mask++) {
            if (mask == 21 || mask == 42) continue; /* U+258C / U+2590 halves */
            memset(m, 0, sizeof(m));
            for (int r = 0; r < 3; r++) {
                for (int c = 0; c < 2; c++) {
                    if ((mask >> (r * 2 + c)) & 1) {
                        bg__blk_rect(m, c * 4, r * 8, c * 4 + 4, r * 8 + 8);
                    }
                }
            }
            bg__blk_add(scp++, m);
        }
    }

    /* 3b. Smooth Mosaic Wedges & Diagonals (U+1FB3C..U+1FB6F — 52 chars) */
    {
        static const uint8_t diag[22][6] = {
            {0,16, 4,24, 0,24}, {0,16, 8,24, 0,24}, {0, 8, 4,24, 0,24}, {0, 8, 8,24, 0,24},
            {0, 0, 4,24, 0,24}, {0, 8, 4, 0, 8,24}, {0, 8, 8, 0, 8,24}, {0,16, 4, 0, 8,24},
            {0,16, 8, 0, 8,24}, {0,24, 4, 0, 8,24}, {0,16, 8, 8, 8,24}, {4,24, 8,16, 8,24},
            {0,24, 8,16, 8,24}, {4,24, 8, 8, 8,24}, {0,24, 8, 8, 8,24}, {4,24, 8, 0, 8,24},
            {4, 0, 8, 8, 0,24}, {0, 0, 8, 8, 0,24}, {4, 0, 8,16, 0,24}, {0, 0, 8,16, 0,24},
            {4, 0, 8,24, 0,24}, {0, 8, 8,16, 0,24}
        };
        for (int i = 0; i < 22; i++) {
            memset(m, 0, sizeof(m));
            bg__blk_halfplane(m, diag[i][0], diag[i][1], diag[i][2], diag[i][3], diag[i][4], diag[i][5]);
            bg__blk_add(0x1FB3Cu + (uint32_t)i, m);
            uint64_t comp[3] = { ~m[0], ~m[1], ~m[2] };
            bg__blk_add(0x1FB52u + (uint32_t)i, comp);
        }

        /* Triangular quarter blocks (1FB6C..1FB6F) and their 3/4 complements (1FB68..1FB6B) */
        uint64_t qtri[4][3];
        memset(qtri, 0, sizeof(qtri));
        /* Left quarter: x <= 4 && y >= 3*x && 24-y >= 3*x */
        bg__blk_halfplane(qtri[0], 0, 0, 4, 12, 0, 12);
        {
            uint64_t t2[3] = {0};
            bg__blk_halfplane(t2, 0, 24, 4, 12, 0, 12);
            qtri[0][0] &= t2[0]; qtri[0][1] &= t2[1]; qtri[0][2] &= t2[2];
        }
        /* Upper quarter: y <= 12 && y <= 3*x && y <= 3*(8-x) */
        bg__blk_halfplane(qtri[1], 0, 0, 4, 12, 4, 0);
        {
            uint64_t t2[3] = {0};
            bg__blk_halfplane(t2, 8, 0, 4, 12, 4, 0);
            qtri[1][0] &= t2[0]; qtri[1][1] &= t2[1]; qtri[1][2] &= t2[2];
        }
        /* Right & Lower quarters are complements of Left & Upper along center diagonals */
        qtri[2][0] = ~qtri[0][0]; qtri[2][1] = ~qtri[0][1]; qtri[2][2] = ~qtri[0][2];
        /* Mask out top/bottom halves of qtri[0] complement via intersection of (4,12)->(8,0) & (4,12)->(8,24) */
        memset(qtri[2], 0, sizeof(qtri[2]));
        bg__blk_halfplane(qtri[2], 8, 0, 4, 12, 8, 12);
        {
            uint64_t t2[3] = {0};
            bg__blk_halfplane(t2, 8, 24, 4, 12, 8, 12);
            qtri[2][0] &= t2[0]; qtri[2][1] &= t2[1]; qtri[2][2] &= t2[2];
        }
        memset(qtri[3], 0, sizeof(qtri[3]));
        bg__blk_halfplane(qtri[3], 0, 24, 4, 12, 4, 24);
        {
            uint64_t t2[3] = {0};
            bg__blk_halfplane(t2, 8, 24, 4, 12, 4, 24);
            qtri[3][0] &= t2[0]; qtri[3][1] &= t2[1]; qtri[3][2] &= t2[2];
        }
        for (int i = 0; i < 4; i++) {
            uint64_t comp[3] = { ~qtri[i][0], ~qtri[i][1], ~qtri[i][2] };
            bg__blk_add(0x1FB68u + (uint32_t)i, comp);
            bg__blk_add(0x1FB6Cu + (uint32_t)i, qtri[i]);
        }
        /* Triangular half blocks: 1FB9A (upper+lower), 1FB9B (left+right) */
        for (int j = 0; j < 3; j++) m[j] = qtri[1][j] | qtri[3][j];
        bg__blk_add(0x1FB9Au, m);
        for (int j = 0; j < 3; j++) m[j] = qtri[0][j] | qtri[2][j];
        bg__blk_add(0x1FB9Bu, m);
    }

    /* 3c. Combined Edge Eighths & Quarters (U+1FB70..U+1FB8B — 28 chars) */
    for (int k = 0; k < 6; k++) {
        memset(m, 0, sizeof(m)); bg__blk_rect(m, k + 1, 0, k + 2, 24);
        bg__blk_add(0x1FB70u + (uint32_t)k, m); /* vertical 1/8 -2..-7 */
        memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, (k + 1) * 3, 8, (k + 2) * 3);
        bg__blk_add(0x1FB76u + (uint32_t)k, m); /* horizontal 1/8 -2..-7 */
    }
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 1, 24); bg__blk_rect(m, 0, 21, 8, 24); bg__blk_add(0x1FB7Cu, m);
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 1, 24); bg__blk_rect(m, 0, 0,  8, 3);  bg__blk_add(0x1FB7Du, m);
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 7, 0, 8, 24); bg__blk_rect(m, 0, 0,  8, 3);  bg__blk_add(0x1FB7Eu, m);
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 7, 0, 8, 24); bg__blk_rect(m, 0, 21, 8, 24); bg__blk_add(0x1FB7Fu, m);
    memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 8, 3);  bg__blk_rect(m, 0, 21, 8, 24); bg__blk_add(0x1FB80u, m);
    memset(m, 0, sizeof(m));
    bg__blk_rect(m, 0, 0, 8, 3); bg__blk_rect(m, 0, 6, 8, 9);
    bg__blk_rect(m, 0, 12, 8, 15); bg__blk_rect(m, 0, 21, 8, 24);
    bg__blk_add(0x1FB81u, m); /* horizontal 1/8 -1358 */
    static const int upper_rows[5] = { 6, 9, 15, 18, 21 };
    static const int right_cols[5] = { 2, 3, 5, 6, 7 };
    for (int k = 0; k < 5; k++) {
        memset(m, 0, sizeof(m)); bg__blk_rect(m, 0, 0, 8, upper_rows[k]);
        bg__blk_add(0x1FB82u + (uint32_t)k, m); /* upper 1/4..7/8 */
        memset(m, 0, sizeof(m)); bg__blk_rect(m, 8 - right_cols[k], 0, 8, 24);
        bg__blk_add(0x1FB87u + (uint32_t)k, m); /* right 1/4..7/8 */
    }

    /* 3d. Light Diagonal Box Strokes (U+1FBA0..U+1FBAE, excluding shades U+1FB9C..1FB9F) */
    for (uint32_t dcp = 0x1FBA0u; dcp <= 0x1FBAEu; dcp++) {
        uint32_t idx = dcp - 0x1FBA0u;
        memset(m, 0, sizeof(m));
        if (idx == 0 || idx == 4 || idx == 7 || idx == 8 || idx == 11 || idx == 12 || idx == 13 || idx == 14)
            bg__blk_line(m, 4, 0,  0, 12);
        if (idx == 1 || idx == 5 || idx == 7 || idx == 9 || idx == 10 || idx == 12 || idx == 13 || idx == 14)
            bg__blk_line(m, 4, 0,  7, 12);
        if (idx == 2 || idx == 4 || idx == 6 || idx == 9 || idx == 10 || idx == 11 || idx == 13 || idx == 14)
            bg__blk_line(m, 0, 12, 4, 23);
        if (idx == 3 || idx == 5 || idx == 6 || idx == 8 || idx == 10 || idx == 11 || idx == 12 || idx == 14)
            bg__blk_line(m, 7, 12, 4, 23);
        bg__blk_add(dcp, m);
    }

    /* 4a. Unicode 16.0 Octants (U+1CD00..U+1CDE5 — 230 chars) */
    for (int mask = 0; mask < 256; mask++) {
        uint32_t ocp = bg__octant_cp((uint8_t)mask);
        if (ocp < 0x1CD00u || ocp > 0x1CDE5u) continue;
        memset(m, 0, sizeof(m));
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 2; c++) {
                if ((mask >> (r * 2 + c)) & 1) {
                    bg__blk_rect(m, c * 4, r * 6, c * 4 + 4, r * 6 + 6);
                }
            }
        }
        bg__blk_add(ocp, m);
    }

    /* 4b. Separated Block Sextants (U+1CE51..U+1CE8F — 63 chars) */
    for (int mask = 1; mask <= 63; mask++) {
        memset(m, 0, sizeof(m));
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 2; c++) {
                if ((mask >> (r * 2 + c)) & 1) {
                    bg__blk_rect(m, c * 4, r * 8 + 1, c * 4 + 3, r * 8 + 7);
                }
            }
        }
        bg__blk_add(0x1CE51u + (uint32_t)(mask - 1), m);
    }

    /* 4c. Sixteenth Blocks (U+1CE90..U+1CE9F — 16 chars, 4x4 grid) */
    for (int idx = 0; idx < 16; idx++) {
        int r = idx >> 2, c = idx & 3;
        memset(m, 0, sizeof(m));
        bg__blk_rect(m, c * 2, r * 6, c * 2 + 2, r * 6 + 6);
        bg__blk_add(0x1CE90u + (uint32_t)idx, m);
    }

    /* 4d. Fractional 1/4 & 3/4 Edge Blocks (U+1CEA0..U+1CEAF — 16 chars) */
    {
        static const uint8_t edge16[16][4] = {
            {4,18,8,24}, {2,18,8,24}, {0,18,6,24}, {0,18,4,24},
            {0,12,2,24}, {0, 6,2,24}, {0, 0,2,18}, {0, 0,2,12},
            {0, 0,4, 6}, {0, 0,6, 6}, {2, 0,8, 6}, {4, 0,8, 6},
            {6, 0,8,12}, {6, 0,8,18}, {6, 6,8,24}, {6,12,8,24}
        };
        for (int i = 0; i < 16; i++) {
            memset(m, 0, sizeof(m));
            bg__blk_rect(m, edge16[i][0], edge16[i][1], edge16[i][2], edge16[i][3]);
            bg__blk_add(0x1CEA0u + (uint32_t)i, m);
        }
    }
}

static inline uint32_t bg__encode_block_unicode(
    int x0, int y0, int disp_w, int disp_h,
    uint32_t *out_fg, uint32_t *out_bg) {
    bg__init_block_lut();

    static const uint8_t stretch4[16] = {
        0x00u, 0x03u, 0x0Cu, 0x0Fu, 0x30u, 0x33u, 0x3Cu, 0x3Fu,
        0xC0u, 0xC3u, 0xCCu, 0xCFu, 0xF0u, 0xF3u, 0xFCu, 0xFFu
    };

    uint32_t px[192];
    int count = 32;
    int is_1x = (bg__width == disp_w && bg__height == disp_h);
    if (!is_1x) count = 192;

    int all_same = 1;
    int min_r = 255, max_r = 0, min_g = 255, max_g = 0, min_b = 255, max_b = 0;
    if (is_1x) {
        for (int dy = 0; dy < 8; dy++) {
            for (int dx = 0; dx < 4; dx++) {
                uint32_t c = bg__sample_pixel(x0 + dx, y0 + dy, disp_w, disp_h);
                int idx = dy * 4 + dx;
                px[idx] = c;
                if (idx > 0 && c != px[0]) all_same = 0;
                int r = (int)((c >> 16) & 0xFFu), g = (int)((c >> 8) & 0xFFu), b = (int)(c & 0xFFu);
                if (r < min_r) min_r = r; if (r > max_r) max_r = r;
                if (g < min_g) min_g = g; if (g > max_g) max_g = g;
                if (b < min_b) min_b = b; if (b > max_b) max_b = b;
            }
        }
    } else {
        int gx0 = x0 * 2, gy0 = y0 * 3, gw = disp_w * 2, gh = disp_h * 3;
        for (int dy = 0; dy < 24; dy++) {
            for (int dx = 0; dx < 8; dx++) {
                uint32_t c = bg__sample_pixel(gx0 + dx, gy0 + dy, gw, gh);
                int idx = dy * 8 + dx;
                px[idx] = c;
                if (idx > 0 && c != px[0]) all_same = 0;
                int r = (int)((c >> 16) & 0xFFu), g = (int)((c >> 8) & 0xFFu), b = (int)(c & 0xFFu);
                if (r < min_r) min_r = r; if (r > max_r) max_r = r;
                if (g < min_g) min_g = g; if (g > max_g) max_g = g;
                if (b < min_b) min_b = b; if (b > max_b) max_b = b;
            }
        }
    }

    if (all_same) {
        *out_fg = px[0];
        *out_bg = px[0];
        return 0x2588u;
    }

    /* Seed 2-means from widest RGB channel endpoints */
    int sr_w = max_r - min_r, sg_w = max_g - min_g, sb_w = max_b - min_b;
    int axis = (sg_w > sr_w && sg_w >= sb_w) ? 1 : (sb_w > sr_w && sb_w >= sg_w ? 2 : 0);
    uint32_t c0 = px[0], c1 = px[0];
    int lo = 999, hi = -1;
    for (int i = 0; i < count; i++) {
        int v = (axis == 0) ? (int)((px[i] >> 16) & 0xFFu)
                            : (axis == 1 ? (int)((px[i] >> 8) & 0xFFu) : (int)(px[i] & 0xFFu));
        if (v < lo) { lo = v; c0 = px[i]; }
        if (v > hi) { hi = v; c1 = px[i]; }
    }

    int fg_r = (int)((c1 >> 16) & 0xFFu), fg_g = (int)((c1 >> 8) & 0xFFu), fg_b = (int)(c1 & 0xFFu);
    int bg_r = (int)((c0 >> 16) & 0xFFu), bg_g = (int)((c0 >> 8) & 0xFFu), bg_b = (int)(c0 & 0xFFu);
    uint64_t t[3] = {0, 0, 0};

    for (int pass = 0; pass < 2; pass++) {
        int fr = 0, fg_ = 0, fb = 0, fc = 0;
        int br = 0, bg_ = 0, bb = 0, bc = 0;
        t[0] = t[1] = t[2] = 0;
        if (is_1x) {
            for (int dy = 0; dy < 8; dy++) {
                uint8_t row4 = 0;
                for (int dx = 0; dx < 4; dx++) {
                    uint32_t c = px[dy * 4 + dx];
                    int r = (int)((c >> 16) & 0xFFu), g = (int)((c >> 8) & 0xFFu), b = (int)(c & 0xFFu);
                    int d_fg = (r - fg_r) * (r - fg_r) + (g - fg_g) * (g - fg_g) + (b - fg_b) * (b - fg_b);
                    int d_bg = (r - bg_r) * (r - bg_r) + (g - bg_g) * (g - bg_g) + (b - bg_b) * (b - bg_b);
                    if (d_fg <= d_bg) { row4 |= (uint8_t)(1u << dx); fr += r; fg_ += g; fb += b; fc++; }
                    else              { br += r; bg_ += g; bb += b; bc++; }
                }
                if (pass == 1 && row4) {
                    uint64_t r8 = (uint64_t)stretch4[row4];
                    for (int s = 0; s < 3; s++) {
                        int y = dy * 3 + s;
                        t[y >> 3] |= (r8 << ((y & 7) << 3));
                    }
                }
            }
        } else {
            for (int dy = 0; dy < 24; dy++) {
                uint64_t r8 = 0;
                for (int dx = 0; dx < 8; dx++) {
                    uint32_t c = px[dy * 8 + dx];
                    int r = (int)((c >> 16) & 0xFFu), g = (int)((c >> 8) & 0xFFu), b = (int)(c & 0xFFu);
                    int d_fg = (r - fg_r) * (r - fg_r) + (g - fg_g) * (g - fg_g) + (b - fg_b) * (b - fg_b);
                    int d_bg = (r - bg_r) * (r - bg_r) + (g - bg_g) * (g - bg_g) + (b - bg_b) * (b - bg_b);
                    if (d_fg <= d_bg) { r8 |= (1ULL << dx); fr += r; fg_ += g; fb += b; fc++; }
                    else              { br += r; bg_ += g; bb += b; bc++; }
                }
                if (pass == 1 && r8) t[dy >> 3] |= (r8 << ((dy & 7) << 3));
            }
        }
        if (pass == 0) {
            if (fc > 0) { fg_r = fr / fc; fg_g = fg_ / fc; fg_b = fb / fc; }
            if (bc > 0) { bg_r = br / bc; bg_g = bg_ / bc; bg_b = bb / bc; }
        }
    }

    int best_d = 193, best_idx = 0, best_inv = 0;
    for (int k = 0; k < bg__block_lut_count; k++) {
        const uint64_t *gm = bg__block_lut[k].m;
        int d = bg__popcnt64(t[0] ^ gm[0])
              + bg__popcnt64(t[1] ^ gm[1])
              + bg__popcnt64(t[2] ^ gm[2]);
        if (d < best_d || (d == best_d && best_inv)) {
            best_d = d; best_idx = k; best_inv = 0;
            if (d == 0) break;
        }
        int di = 192 - d;
        if (di < best_d) {
            best_d = di; best_idx = k; best_inv = 1;
        }
    }

    uint64_t wm[3] = {
        best_inv ? ~bg__block_lut[best_idx].m[0] : bg__block_lut[best_idx].m[0],
        best_inv ? ~bg__block_lut[best_idx].m[1] : bg__block_lut[best_idx].m[1],
        best_inv ? ~bg__block_lut[best_idx].m[2] : bg__block_lut[best_idx].m[2]
    };

    uint32_t fr = 0, fg_ = 0, fb = 0, wfg = 0;
    uint32_t br = 0, bg_ = 0, bb = 0, wbg = 0;
    if (is_1x) {
        for (int dy = 0; dy < 8; dy++) {
            for (int dx = 0; dx < 4; dx++) {
                uint32_t wf = 0;
                for (int s = 0; s < 3; s++) {
                    int y = dy * 3 + s;
                    uint8_t pair = (uint8_t)((wm[y >> 3] >> (((y & 7) << 3) + dx * 2)) & 3u);
                    wf += (pair & 1u) + ((pair >> 1) & 1u);
                }
                uint32_t wb = 6u - wf;
                uint32_t c = px[dy * 4 + dx];
                uint32_t r = (c >> 16) & 0xFFu, g = (c >> 8) & 0xFFu, b = c & 0xFFu;
                fr += r * wf; fg_ += g * wf; fb += b * wf; wfg += wf;
                br += r * wb; bg_ += g * wb; bb += b * wb; wbg += wb;
            }
        }
    } else {
        for (int dy = 0; dy < 24; dy++) {
            uint8_t row = (uint8_t)((wm[dy >> 3] >> ((dy & 7) << 3)) & 0xFFu);
            for (int dx = 0; dx < 8; dx++) {
                uint32_t c = px[dy * 8 + dx];
                uint32_t r = (c >> 16) & 0xFFu, g = (c >> 8) & 0xFFu, b = c & 0xFFu;
                if ((row >> dx) & 1u) { fr += r; fg_ += g; fb += b; wfg++; }
                else                  { br += r; bg_ += g; bb += b; wbg++; }
            }
        }
    }

    if (wfg == 0 || wbg == 0) {
        uint32_t col = (wfg > 0)
            ? (((fr / wfg) << 16) | ((fg_ / wfg) << 8) | (fb / wfg))
            : (((br / wbg) << 16) | ((bg_ / wbg) << 8) | (bb / wbg));
        *out_fg = col;
        *out_bg = col;
        return 0x2588u;
    }

    uint32_t fg_col = ((fr / wfg) << 16) | ((fg_ / wfg) << 8) | (fb / wfg);
    uint32_t bg_col = ((br / wbg) << 16) | ((bg_ / wbg) << 8) | (bb / wbg);
    if (best_inv) {
        uint32_t tmp = fg_col; fg_col = bg_col; bg_col = tmp;
    }
    if (fg_col == bg_col) {
        *out_fg = fg_col;
        *out_bg = fg_col;
        return 0x2588u;
    }
    *out_fg = fg_col;
    *out_bg = bg_col;
    return bg__block_lut[best_idx].cp;
}

static inline uint32_t bg__encode_ascii(
    int x0, int y0, int disp_w, int disp_h,
    uint32_t *out_fg, uint32_t *out_bg) {
    static const uint32_t lut_ascii[8] = {
        0x01u, 0x02u,
        0x04u, 0x08u,
        0x10u, 0x20u,
        0x40u, 0x80u
    };
    static const char cand_chars[] = " `'\".:-_=|/\\[]()+*#%@<>^~!";
    enum { NUM_CANDS = (int)(sizeof(cand_chars) - 1) };
    static uint8_t glyph_cov[NUM_CANDS][8];
    static int     cov_inited = 0;

    if (!cov_inited) {
        for (int gi = 0; gi < NUM_CANDS; gi++) {
            const uint8_t *bm = bg_font8x8[(unsigned char)cand_chars[gi] - 32u];
            for (int dy = 0; dy < 4; dy++) {
                for (int dx = 0; dx < 2; dx++) {
                    int cnt = 0;
                    for (int y = dy * 2; y < dy * 2 + 2; y++)
                        for (int x = dx * 4; x < dx * 4 + 4; x++)
                            if (bm[y] & (1 << x)) cnt++;
                    glyph_cov[gi][dy * 2 + dx] = (uint8_t)cnt; /* 0..8 */
                }
            }
        }
        cov_inited = 1;
    }

    uint32_t fg = 0, bg = 0;
    uint32_t mask = bg__encode_block_quantized(x0, y0, 2, 4, disp_w, disp_h,
                                               lut_ascii, 0u, 0xFFu, &fg, &bg);
    if (mask == 0x00u) {
        *out_fg = bg; *out_bg = bg;
        return 0x0020u;
    }
    if (mask == 0xFFu) {
        *out_fg = fg; *out_bg = fg;
        return 0x0020u;
    }

    int best_err = 0x7FFFFFFF;
    uint8_t best_ch = ' ';
    int best_inv = 0;

    for (int gi = 0; gi < NUM_CANDS; gi++) {
        int e0 = 0, e1 = 0;
        for (int k = 0; k < 8; k++) {
            int target = ((mask >> k) & 1u) ? 8 : 0;
            int ccov   = (int)glyph_cov[gi][k];
            int d0 = target - ccov;
            int d1 = target - (8 - ccov);
            e0 += d0 * d0;
            e1 += d1 * d1;
        }
        if (e0 < best_err) { best_err = e0; best_ch = (uint8_t)cand_chars[gi]; best_inv = 0; }
        if (e1 < best_err) { best_err = e1; best_ch = (uint8_t)cand_chars[gi]; best_inv = 1; }
    }

    if (best_inv) {
        *out_fg = bg;
        *out_bg = fg;
    } else {
        *out_fg = fg;
        *out_bg = bg;
    }
    return (uint32_t)best_ch;
}

static inline uint32_t bg__octant_cp(uint8_t mask) {
    static uint32_t lut[256];
    static int      inited = 0;
    if (!inited) {
        static const struct { uint8_t m; uint32_t cp; } spec[26] = {
            { 0x00u, 0x0020u  },
            { 0x01u, 0x1CEA8u }, { 0x02u, 0x1CEABu }, { 0x40u, 0x1CEA3u }, { 0x80u, 0x1CEA0u },
            { 0x03u, 0x1FB82u }, { 0x0Fu, 0x2580u  }, { 0x3Fu, 0x1FB85u },
            { 0xC0u, 0x2582u  }, { 0xF0u, 0x2584u  }, { 0xFCu, 0x2586u  }, { 0xFFu, 0x2588u  },
            { 0x05u, 0x2598u  }, { 0x0Au, 0x259Du  }, { 0x50u, 0x2596u  }, { 0xA0u, 0x2597u  },
            { 0x55u, 0x258Cu  }, { 0xAAu, 0x2590u  }, { 0x5Au, 0x259Eu  }, { 0xA5u, 0x259Au  },
            { 0x5Fu, 0x259Bu  }, { 0xAFu, 0x259Cu  }, { 0xF5u, 0x2599u  }, { 0xFAu, 0x259Fu  },
            { 0x14u, 0x1FBE6u }, { 0x28u, 0x1FBE7u }
        };
        uint8_t is_spec[256] = {0};
        for (int i = 0; i < 26; i++) {
            lut[spec[i].m]     = spec[i].cp;
            is_spec[spec[i].m] = 1;
        }
        uint32_t next_cp = 0x1CD00u;
        for (int m = 0; m < 256; m++) {
            if (!is_spec[m]) lut[m] = next_cp++;
        }
        inited = 1;
    }
    return lut[mask];
}

static int bg__gfx_ensure_out(size_t need) {
    if (bg__gfx_out_buf && need <= bg__gfx_out_cap) return 1;
    size_t cap = need < 4096u ? 4096u : (need + (need >> 1));
    char *nb = (char *)realloc(bg__gfx_out_buf, cap);
    if (!nb) return 0;
    bg__gfx_out_buf = nb;
    bg__gfx_out_cap = cap;
    return 1;
}

static int bg__gfx_ensure_raw(size_t need) {
    if (bg__gfx_raw_buf && need <= bg__gfx_raw_cap) return 1;
    size_t cap = need < 4096u ? 4096u : (need + (need >> 1));
    uint8_t *nb = (uint8_t *)realloc(bg__gfx_raw_buf, cap);
    if (!nb) return 0;
    bg__gfx_raw_buf = nb;
    bg__gfx_raw_cap = cap;
    return 1;
}

static size_t bg__b64_encode(const uint8_t *in, size_t len, char *out) {
    static const char tbl[65] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i = 0, j = 0;
    while (i + 3 <= len) {
        uint32_t v = ((uint32_t)in[i] << 16) | ((uint32_t)in[i + 1] << 8) | (uint32_t)in[i + 2];
        out[j++] = tbl[(v >> 18) & 63u];
        out[j++] = tbl[(v >> 12) & 63u];
        out[j++] = tbl[(v >> 6)  & 63u];
        out[j++] = tbl[v & 63u];
        i += 3;
    }
    if (i < len) {
        uint32_t v = (uint32_t)in[i] << 16;
        if (i + 1 < len) v |= (uint32_t)in[i + 1] << 8;
        out[j++] = tbl[(v >> 18) & 63u];
        out[j++] = tbl[(v >> 12) & 63u];
        out[j++] = (i + 1 < len) ? tbl[(v >> 6) & 63u] : '=';
        out[j++] = '=';
    }
    return j;
}

static void bg__write_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xFFu);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >> 8)  & 0xFFu);
    p[3] = (uint8_t)(v & 0xFFu);
}

static uint32_t bg__crc32(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint32_t)data[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

static void bg__gfx_swap_kitty(int cols, int rows) {
    int w = bg__width, h = bg__height;
    size_t total_px = (size_t)w * (size_t)h;
    /* Each chunk holds up to 1024 pixels = 3072 RGB bytes = 4096 base64 chars */
    size_t chunks = (total_px + 1023u) / 1024u;
    size_t est = 32u + chunks * (4096u + 64u);
    if (!bg__gfx_ensure_out(est)) return;

    char *p = bg__gfx_out_buf;
    memcpy(p, "\x1b[?2026h\x1b[H", 11);
    p += 11;

    uint8_t rgb[3072];
    size_t off = 0;
    int first = 1;
    while (off < total_px) {
        size_t n = total_px - off;
        if (n > 1024u) n = 1024u;
        int more = (off + n < total_px) ? 1 : 0;
        for (size_t k = 0; k < n; k++) {
            uint32_t c = bg__pixels[off + k];
            rgb[k * 3 + 0] = (uint8_t)((c >> 16) & 0xFFu);
            rgb[k * 3 + 1] = (uint8_t)((c >> 8)  & 0xFFu);
            rgb[k * 3 + 2] = (uint8_t)(c & 0xFFu);
        }
        if (first) {
            p += sprintf(p, "\x1b_Ga=T,f=24,s=%d,v=%d,c=%d,r=%d,i=1,C=1,q=2,m=%d;",
                         w, h, cols, rows, more);
            first = 0;
        } else {
            p += sprintf(p, "\x1b_Gm=%d;", more);
        }
        p += bg__b64_encode(rgb, n * 3u, p);
        *p++ = '\x1b';
        *p++ = '\\';
        off += n;
    }

    memcpy(p, "\x1b[?2026l", 8);
    p += 8;
    bg__write_all(STDOUT_FILENO, bg__gfx_out_buf, (size_t)(p - bg__gfx_out_buf));
}

static void bg__gfx_swap_iterm2(int cols, int rows) {
    int w = bg__width, h = bg__height;
    size_t row_bytes = 1u + (size_t)w * 3u;
    size_t raw_img_len = row_bytes * (size_t)h;
    size_t nblocks = (raw_img_len + 65534u) / 65535u;
    if (nblocks == 0) nblocks = 1;
    size_t zlib_len = 2u + nblocks * 5u + raw_img_len + 4u;
    size_t png_len = 8u + (12u + 13u) + (12u + zlib_len) + 12u;

    if (!bg__gfx_ensure_raw(png_len)) return;
    uint8_t *q = bg__gfx_raw_buf;

    /* PNG signature + IHDR */
    static const uint8_t png_sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    memcpy(q, png_sig, 8); q += 8;
    bg__write_be32(q, 13u); q += 4;
    uint8_t *ihdr_start = q;
    memcpy(q, "IHDR", 4); q += 4;
    bg__write_be32(q, (uint32_t)w); q += 4;
    bg__write_be32(q, (uint32_t)h); q += 4;
    q[0] = 8; q[1] = 2; q[2] = 0; q[3] = 0; q[4] = 0; /* 8-bit RGB, deflate, non-interlaced */
    q += 5;
    bg__write_be32(q, bg__crc32(ihdr_start, 17u)); q += 4;

    /* IDAT with uncompressed zlib stored blocks (BTYPE=00) */
    bg__write_be32(q, (uint32_t)zlib_len); q += 4;
    uint8_t *idat_start = q;
    memcpy(q, "IDAT", 4); q += 4;
    *q++ = 0x78u;
    *q++ = 0x01u;

    uint32_t s1 = 1u, s2 = 0u;
    size_t written = 0;
    size_t cur_block_rem = 0;
    uint8_t *blk_hdr = NULL;

    for (int y = 0; y < h; y++) {
        for (int pass = 0; pass < 1 + w * 3; pass++) {
            uint8_t byte_val;
            if (pass == 0) {
                byte_val = 0u; /* PNG filter type 0 */
            } else {
                int pix_off = pass - 1;
                uint32_t c = bg__pixels[(size_t)y * (size_t)w + (size_t)(pix_off / 3)];
                int ch = pix_off % 3;
                byte_val = (uint8_t)((c >> ((2 - ch) * 8)) & 0xFFu);
            }

            if (cur_block_rem == 0) {
                size_t left = raw_img_len - written;
                size_t blen = left > 65535u ? 65535u : left;
                int bfinal = (left <= 65535u) ? 1 : 0;
                blk_hdr = q;
                blk_hdr[0] = (uint8_t)bfinal;
                blk_hdr[1] = (uint8_t)(blen & 0xFFu);
                blk_hdr[2] = (uint8_t)((blen >> 8) & 0xFFu);
                uint16_t nlen = (uint16_t)(~((uint16_t)blen));
                blk_hdr[3] = (uint8_t)(nlen & 0xFFu);
                blk_hdr[4] = (uint8_t)((nlen >> 8) & 0xFFu);
                q += 5;
                cur_block_rem = blen;
            }
            *q++ = byte_val;
            s1 += byte_val; if (s1 >= 65521u) s1 -= 65521u;
            s2 += s1;       if (s2 >= 65521u) s2 -= 65521u;
            written++;
            cur_block_rem--;
        }
    }
    bg__write_be32(q, (s2 << 16) | s1); q += 4;
    bg__write_be32(q, bg__crc32(idat_start, 4u + zlib_len)); q += 4;

    /* IEND */
    bg__write_be32(q, 0u); q += 4;
    memcpy(q, "IEND", 4); q += 4;
    bg__write_be32(q, 0xAE426082u); q += 4;

    size_t actual_png = (size_t)(q - bg__gfx_raw_buf);
    size_t b64_est = ((actual_png + 2u) / 3u) * 4u + 160u;
    if (!bg__gfx_ensure_out(b64_est)) return;

    char *p = bg__gfx_out_buf;
    p += sprintf(p, "\x1b[H\x1b]1337;File=inline=1;width=%d;height=%d;preserveAspectRatio=0;size=%zu:",
                 cols, rows, actual_png);
    p += bg__b64_encode(bg__gfx_raw_buf, actual_png, p);
    *p++ = '\x07';
    bg__write_all(STDOUT_FILENO, bg__gfx_out_buf, (size_t)(p - bg__gfx_out_buf));
}

static uint32_t bg__sample_pixel(int tx, int ty, int disp_w, int disp_h);

static void bg__gfx_swap_sixel(void) {
    int w = bg__width, h = bg__height;
    /* Fit Sixel pixel dims inside terminal viewport when TIOCGWINSZ pixel size is known */
    if (bg__term_xpx > 0 && bg__term_ypx > 0 && bg__term_raw_rows > 1) {
        int vp_w = bg__term_xpx;
        int vp_h = (bg__term_ypx * bg__term_rows) / bg__term_raw_rows;
        if (vp_w > 0 && w > vp_w) {
            h = (int)(((int64_t)h * vp_w) / w);
            w = vp_w;
        }
        if (vp_h > 0 && h > vp_h) {
            w = (int)(((int64_t)w * vp_h) / h);
            h = vp_h;
        }
        if (w < 1) w = 1;
        if (h < 1) h = 1;
    }
    bg__sixel_w = w;
    bg__sixel_h = h;

    size_t npix = (size_t)w * (size_t)h;
    if (!bg__gfx_ensure_raw(npix)) return;

    /* Collect up to 256 exact colors; fall back to 6x6x6 dithered palette if >256 */
    uint32_t hkeys[512];
    uint8_t  hvals[512];
    uint32_t pal[256];
    int n_colors = 0;
    int exact = 1;
    int is_1x = (w == bg__width && h == bg__height);
    memset(hkeys, 0xFF, sizeof(hkeys));

    for (int y = 0; y < h && exact; y++) {
        for (int x = 0; x < w; x++) {
            uint32_t c = is_1x
                ? (bg__pixels[(size_t)y * (size_t)w + (size_t)x] & 0x00FFFFFFu)
                : bg__sample_pixel(x, y, w, h);
            uint32_t slot = (c ^ (c >> 11) ^ (c >> 19)) & 511u;
            while (hkeys[slot] != 0xFFFFFFFFu && hkeys[slot] != c) {
                slot = (slot + 1u) & 511u;
            }
            if (hkeys[slot] == 0xFFFFFFFFu) {
                if (n_colors >= 256) { exact = 0; break; }
                hkeys[slot] = c;
                hvals[slot] = (uint8_t)n_colors;
                pal[n_colors++] = c;
            }
            bg__gfx_raw_buf[(size_t)y * (size_t)w + (size_t)x] = hvals[slot];
        }
    }

    uint8_t pal_used[256] = {0};
    if (exact) {
        for (int i = 0; i < n_colors; i++) pal_used[i] = 1;
    } else {
        static const uint8_t bayer4[4][4] = {
            {  0,  8,  2, 10 }, { 12,  4, 14,  6 },
            {  3, 11,  1,  9 }, { 15,  7, 13,  5 }
        };
        n_colors = 216;
        for (int r = 0; r < 6; r++)
            for (int g = 0; g < 6; g++)
                for (int b = 0; b < 6; b++)
                    pal[r * 36 + g * 6 + b] = ((uint32_t)(r * 51) << 16) |
                                              ((uint32_t)(g * 51) << 8) |
                                               (uint32_t)(b * 51);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                uint32_t c = is_1x
                    ? (bg__pixels[(size_t)y * (size_t)w + (size_t)x] & 0x00FFFFFFu)
                    : bg__sample_pixel(x, y, w, h);
                int d = (int)bayer4[y & 3][x & 3] * 3 - 24;
                int r = bg__clamp((int)((c >> 16) & 0xFFu) + d, 0, 255);
                int g = bg__clamp((int)((c >> 8)  & 0xFFu) + d, 0, 255);
                int b = bg__clamp((int)(c & 0xFFu) + d, 0, 255);
                int qi = ((r * 5 + 127) / 255) * 36 + ((g * 5 + 127) / 255) * 6 + ((b * 5 + 127) / 255);
                bg__gfx_raw_buf[(size_t)y * (size_t)w + (size_t)x] = (uint8_t)qi;
                pal_used[qi] = 1;
            }
        }
    }

    /* Upper bound: header + 256 palette entries + worst-case sixel bytes */
    size_t max_bytes = 128u + 256u * 20u + (size_t)((h + 5) / 6) * (size_t)n_colors * ((size_t)w + 16u);
    if (max_bytes > 16u * 1024u * 1024u) max_bytes = npix * 3u + 8192u;
    if (!bg__gfx_ensure_out(max_bytes)) return;

    char *p = bg__gfx_out_buf;
    size_t used = 0;
    #define BG__SX_ENSURE(NEED) do { \
        if (used + (size_t)(NEED) > bg__gfx_out_cap) { \
            if (!bg__gfx_ensure_out(bg__gfx_out_cap + (size_t)(NEED) + 65536u)) return; \
            p = bg__gfx_out_buf + used; \
        } \
    } while (0)

    /* Disable Sixel scrolling (DECSDM ?80h), home cursor, and emit DCS Sixel without ?2026h. */
    p += sprintf(p, "\x1b[?80h\x1b[H\x1bP0;1;0q\"1;1;%d;%d", w, h);
    used = (size_t)(p - bg__gfx_out_buf);

    for (int i = 0; i < n_colors; i++) {
        if (!pal_used[i]) continue;
        BG__SX_ENSURE(24u);
        int rr = (int)(((pal[i] >> 16) & 0xFFu) * 100u + 127u) / 255;
        int gg = (int)(((pal[i] >> 8)  & 0xFFu) * 100u + 127u) / 255;
        int bb = (int)((pal[i] & 0xFFu) * 100u + 127u) / 255;
        p += sprintf(p, "#%d;2;%d;%d;%d", i, rr, gg, bb);
        used = (size_t)(p - bg__gfx_out_buf);
    }

    for (int y0 = 0; y0 < h; y0 += 6) {
        int bh = (y0 + 6 <= h) ? 6 : (h - y0);
        uint64_t bmask[4] = {0, 0, 0, 0};
        for (int dy = 0; dy < bh; dy++) {
            const uint8_t *row = bg__gfx_raw_buf + (size_t)(y0 + dy) * (size_t)w;
            for (int x = 0; x < w; x++) {
                uint8_t ci = row[x];
                bmask[ci >> 6] |= (1ULL << (ci & 63));
            }
        }

        int first_color = 1;
        for (int ci = 0; ci < n_colors; ci++) {
            if (!((bmask[ci >> 6] >> (ci & 63)) & 1ULL)) continue;
            BG__SX_ENSURE((size_t)w + 32u);
            if (!first_color) *p++ = '$';
            first_color = 0;
            p += sprintf(p, "#%d", ci);

            int last_nz = -1;
            for (int x = w - 1; x >= 0; x--) {
                int any = 0;
                for (int dy = 0; dy < bh; dy++) {
                    if (bg__gfx_raw_buf[(size_t)(y0 + dy) * (size_t)w + (size_t)x] == (uint8_t)ci) {
                        any = 1; break;
                    }
                }
                if (any) { last_nz = x; break; }
            }

            int x = 0;
            while (x <= last_nz) {
                uint8_t bits = 0;
                for (int dy = 0; dy < bh; dy++) {
                    if (bg__gfx_raw_buf[(size_t)(y0 + dy) * (size_t)w + (size_t)x] == (uint8_t)ci) {
                        bits |= (uint8_t)(1u << dy);
                    }
                }
                char ch = (char)('?' + bits);
                int run = 1;
                while (x + run <= last_nz) {
                    uint8_t nbits = 0;
                    for (int dy = 0; dy < bh; dy++) {
                        if (bg__gfx_raw_buf[(size_t)(y0 + dy) * (size_t)w + (size_t)(x + run)] == (uint8_t)ci) {
                            nbits |= (uint8_t)(1u << dy);
                        }
                    }
                    if ((char)('?' + nbits) != ch) break;
                    run++;
                }
                if (run >= 4) {
                    p += sprintf(p, "!%d%c", run, ch);
                } else {
                    for (int k = 0; k < run; k++) *p++ = ch;
                }
                x += run;
            }
            used = (size_t)(p - bg__gfx_out_buf);
        }
        if (y0 + 6 < h) {
            BG__SX_ENSURE(4u);
            *p++ = '-';
            used++;
        }
    }

    BG__SX_ENSURE(8u);
    *p++ = '\x1b';
    *p++ = '\\';
    used = (size_t)(p - bg__gfx_out_buf);
    #undef BG__SX_ENSURE
    bg__write_all(STDOUT_FILENO, bg__gfx_out_buf, used);
}

static void bg__gfx_swap_buffers(int cols, int rows) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t now_us = (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)(ts.tv_nsec / 1000L);
    if (bg__gfx_has_prev &&
        (bg__gfx_proto == BG__GFX_SIXEL || bg__gfx_proto == BG__GFX_ITERM2) &&
        (now_us - bg__gfx_last_us) < 60000ULL) {
        return; /* Pace Sixel/iTerm2 redraws (~16 FPS cap) so tight loops do not flood the PTY */
    }

    size_t npix = (size_t)bg__width * (size_t)bg__height;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < npix; i++) {
        h ^= (bg__pixels[i] & 0x00FFFFFFu);
        h *= 16777619u;
    }
    h ^= ((uint32_t)cols << 16) ^ (uint32_t)rows ^ ((uint32_t)bg__gfx_proto << 28);
    if (bg__gfx_has_prev && h == bg__gfx_prev_hash) return;
    bg__gfx_prev_hash = h;
    bg__gfx_has_prev  = 1;
    bg__gfx_last_us   = now_us;

    if (bg__gfx_proto == BG__GFX_KITTY)       bg__gfx_swap_kitty(cols, rows);
    else if (bg__gfx_proto == BG__GFX_ITERM2) bg__gfx_swap_iterm2(cols, rows);
    else if (bg__gfx_proto == BG__GFX_SIXEL)  bg__gfx_swap_sixel();
}

void bg_swap_buffers(void) {
    if (!bg__pixels) return;

    int cols = bg__term_cols;
    int rows = bg__term_rows;
    if (cols < 1) cols = 1;
    if (rows < 1) rows = 1;

    if (bg__term_mode == BG__TERM_GFX && bg__gfx_proto != BG__GFX_NONE) {
        bg__gfx_swap_buffers(cols, rows);
        return;
    }

    static const uint32_t lut_3x4[12] = {
        1u << 0, 1u << 1, 1u << 2,
        1u << 3, 1u << 4, 1u << 5,
        1u << 6, 1u << 7, 1u << 8,
        1u << 9, 1u << 10, 1u << 11
    };
    static const uint32_t lut_braille[8] = {
        0x01u, 0x08u,
        0x02u, 0x10u,
        0x04u, 0x20u,
        0x40u, 0x80u
    };
    static const uint32_t lut_octant[8] = {
        0x01u, 0x02u,
        0x04u, 0x08u,
        0x10u, 0x20u,
        0x40u, 0x80u
    };

    if (!bg__ensure_term_buf(cols, rows)) return;

    if (cols != bg__prev_cols || rows != bg__prev_rows) {
        memset(bg__prev_cells, 0, (size_t)cols * (size_t)rows * sizeof(uint64_t));
        bg__prev_cols = cols;
        bg__prev_rows = rows;
    }

    int disp_w = cols * bg__cell_w;
    int disp_h = rows * bg__cell_h;
    char *p = bg__term_buf;
    memcpy(p, "\x1b[?2026h", 8); /* Begin synchronized frame update */
    p += 8;

    uint32_t cached_fg = 0xFFFFFFFFu;
    uint32_t cached_bg = 0xFFFFFFFFu;
    int cur_cx = -1, cur_cy = -1;

    for (int cy = 0; cy < rows; cy++) {
        for (int cx = 0; cx < cols; cx++) {
            uint32_t fg = 0, bg = 0, cp = 0, sig_cp = 0;
            int solid_bg = 0, solid_fg = 0;

            if (bg__term_mode == BG__TERM_HALFBLOCK) {
                fg = bg__sample_pixel(cx, cy * 2,     disp_w, disp_h);
                bg = bg__sample_pixel(cx, cy * 2 + 1, disp_w, disp_h);
                if (fg == bg) {
                    solid_bg = 1;
                } else {
                    cp = 0x2580u; /* UPPER HALF BLOCK '▀' */
                }
            } else if (bg__term_mode == BG__TERM_QUADRANT) {
                cp = bg__encode_quadrant(cx * 2, cy * 2, disp_w, disp_h, &fg, &bg);
                solid_bg = (cp == 0x0020u);
            } else if (bg__term_mode == BG__TERM_BLOCK) {
                cp = bg__encode_block_unicode(cx * 4, cy * 8, disp_w, disp_h, &fg, &bg);
                /* Only emit allowed block characters (no ASCII space), using unique 16-bit tag for SMP. */
                sig_cp = (cp == 0x2588u && fg == bg) ? 0x2588u : (0x4000u + (uint32_t)(cp & 0x0FFFu));
            } else if (bg__term_mode == BG__TERM_ASCII) {
                cp = bg__encode_ascii(cx * 2, cy * 4, disp_w, disp_h, &fg, &bg);
                solid_bg = (cp == 0x0020u);
            } else if (bg__term_mode == BG__TERM_OCTANT) {
                uint32_t mask = bg__encode_block_quantized(cx * 2, cy * 4, 2, 4, disp_w, disp_h,
                                                           lut_octant, 0u, 0xFFu, &fg, &bg);
                if (mask == 0x00u) {
                    solid_bg = 1;
                } else if (mask == 0xFFu) {
                    solid_fg = 1;
                } else {
                    cp = bg__octant_cp((uint8_t)mask);
                    sig_cp = 0x3000u + mask; /* unique 16-bit signature for SMP octants */
                }
            } else if (bg__term_mode == BG__TERM_BRAILLE) {
                int bx = cx * 2, by = cy * 4;
                int is_text = bg__block_has_text_tag(bx, by, 2, 4, disp_w, disp_h);
                cp = bg__encode_block_quantized(bx, by, 2, 4, disp_w, disp_h,
                                                lut_braille, 0x2800u, 0xFFu, &fg, &bg);
                solid_bg = (!is_text && cp == 0x2800u);
                if (is_text && cp > 0x2800u && cp < 0x28FFu) {
                    /* Ensure dark-on-light text is still drawn as FG Braille dots, never inverted BG. */
                    int sx0 = (int)(((int64_t)bx * bg__width) / disp_w);
                    int sy0 = (int)(((int64_t)by * bg__height) / disp_h);
                    int sx1 = (int)(((int64_t)(bx + 2) * bg__width + disp_w - 1) / disp_w);
                    int sy1 = (int)(((int64_t)(by + 4) * bg__height + disp_h - 1) / disp_h);
                    if (sx0 < 0) sx0 = 0; if (sy0 < 0) sy0 = 0;
                    if (sx1 > bg__width) sx1 = bg__width;
                    if (sy1 > bg__height) sy1 = bg__height;
                    int t_fg = 0, t_bg = 0;
                    int fr = (int)((fg >> 16) & 0xFFu), fgg = (int)((fg >> 8) & 0xFFu), fb = (int)(fg & 0xFFu);
                    int br = (int)((bg >> 16) & 0xFFu), bgg = (int)((bg >> 8) & 0xFFu), bb = (int)(bg & 0xFFu);
                    for (int sy = sy0; sy < sy1; sy++) {
                        const uint32_t *prow = bg__pixels + (size_t)sy * (size_t)bg__width;
                        for (int sx = sx0; sx < sx1; sx++) {
                            if (prow[sx] & 0x01000000u) {
                                int r = (int)((prow[sx] >> 16) & 0xFFu);
                                int g = (int)((prow[sx] >> 8)  & 0xFFu);
                                int b = (int)(prow[sx] & 0xFFu);
                                int df = (r - fr)*(r - fr) + (g - fgg)*(g - fgg) + (b - fb)*(b - fb);
                                int db = (r - br)*(r - br) + (g - bgg)*(g - bgg) + (b - bb)*(b - bb);
                                if (db < df) t_bg++; else t_fg++;
                            }
                        }
                    }
                    if (t_bg > t_fg) {
                        uint32_t tmp = fg; fg = bg; bg = tmp;
                        cp = 0x2800u + (0xFFu ^ (cp - 0x2800u));
                    }
                } else if (cp == 0x28FFu && fg == bg) {
                    if (is_text) {
                        bg = bg__find_contrast_bg(bx, by, disp_w, disp_h, fg);
                    } else if (!bg__block_has_text_tag(bx > 1 ? bx - 2 : 0, by > 1 ? by - 2 : 0,
                                                       6, 8, disp_w, disp_h) &&
                               !bg__is_solid_region_2x4(bx, by, disp_w, disp_h, fg)) {
                        uint32_t cl = bx > 0 ? bg__sample_pixel(bx - 1, by, disp_w, disp_h) : fg;
                        uint32_t cr = bx + 2 < disp_w ? bg__sample_pixel(bx + 2, by, disp_w, disp_h) : fg;
                        uint32_t ct = by > 0 ? bg__sample_pixel(bx, by - 1, disp_w, disp_h) : fg;
                        uint32_t cb = by + 4 < disp_h ? bg__sample_pixel(bx, by + 4, disp_w, disp_h) : fg;
                        int lc  = (int)(((fg >> 16) & 0xFFu) * 2u + ((fg >> 8) & 0xFFu) * 3u + (fg & 0xFFu));
                        int lcl = (int)(((cl >> 16) & 0xFFu) * 2u + ((cl >> 8) & 0xFFu) * 3u + (cl & 0xFFu));
                        int lcr = (int)(((cr >> 16) & 0xFFu) * 2u + ((cr >> 8) & 0xFFu) * 3u + (cr & 0xFFu));
                        int lct = (int)(((ct >> 16) & 0xFFu) * 2u + ((ct >> 8) & 0xFFu) * 3u + (ct & 0xFFu));
                        int lcb = (int)(((cb >> 16) & 0xFFu) * 2u + ((cb >> 8) & 0xFFu) * 3u + (cb & 0xFFu));
                        if (lcl < lc && lcr < lc)      bg = (lcl <= lcr) ? cl : cr;
                        else if (lct < lc && lcb < lc) bg = (lct <= lcb) ? ct : cb;
                        else                           solid_fg = 1;
                    } else {
                        solid_fg = 1;
                    }
                } else if (is_text && cp == 0x2800u) {
                    bg = bg__find_contrast_bg(bx, by, disp_w, disp_h, fg);
                    cp = 0x28FFu;
                }
            } else {
                cp = bg__encode_block_quantized(cx * 3, cy * 4, 3, 4, disp_w, disp_h,
                                                lut_3x4, 0xE000u, 0xFFFu, &fg, &bg);
                solid_bg = (cp == 0xE000u);
                solid_fg = (cp == 0xEFFFu);
            }

            /* Pack canonical cell signature to detect unchanged cells */
            uint32_t eff_cp = (solid_bg || solid_fg) ? 0x20u : (sig_cp ? sig_cp : cp);
            uint32_t eff_fg = (solid_bg || solid_fg) ? 0u : fg;
            uint32_t eff_bg = solid_fg ? fg : bg;
            uint64_t sig = ((uint64_t)eff_cp << 48) | ((uint64_t)eff_fg << 24) | (uint64_t)eff_bg;

            size_t cell_idx = (size_t)cy * (size_t)cols + (size_t)cx;
            if (bg__prev_cells[cell_idx] == sig) continue;
            bg__prev_cells[cell_idx] = sig;

            /* Move cursor only if not immediately following the last drawn cell */
            if (cy != cur_cy || cx != cur_cx) {
                p = bg__write_cursor_pos(p, cy + 1, cx + 1);
            }

            if (solid_bg || solid_fg) {
                if (eff_bg != cached_bg) {
                    p = bg__write_sgr_rgb(p, 1, eff_bg);
                    cached_bg = eff_bg;
                }
                *p++ = ' ';
            } else {
                if (eff_fg != cached_fg) {
                    p = bg__write_sgr_rgb(p, 0, eff_fg);
                    cached_fg = eff_fg;
                }
                if (eff_bg != cached_bg) {
                    p = bg__write_sgr_rgb(p, 1, eff_bg);
                    cached_bg = eff_bg;
                }
                if (cp < 0x80u) {
                    *p++ = (char)cp;
                } else if (cp < 0x10000u) {
                    *p++ = (char)(0xE0u | ((cp >> 12) & 0x0Fu));
                    *p++ = (char)(0x80u | ((cp >> 6)  & 0x3Fu));
                    *p++ = (char)(0x80u | (cp & 0x3Fu));
                } else {
                    *p++ = (char)(0xF0u | ((cp >> 18) & 0x07u));
                    *p++ = (char)(0x80u | ((cp >> 12) & 0x3Fu));
                    *p++ = (char)(0x80u | ((cp >> 6)  & 0x3Fu));
                    *p++ = (char)(0x80u | (cp & 0x3Fu));
                }
            }
            cur_cy = cy;
            cur_cx = cx + 1;
        }
    }

    if (p == bg__term_buf + 8) return; /* No cells changed this frame */

    memcpy(p, "\x1b[0m\x1b[?2026l", 12); /* Reset attributes + end sync update */
    p += 12;
    bg__write_all(STDOUT_FILENO, bg__term_buf, (size_t)(p - bg__term_buf));
}

void bg_terminate(void) {
    if (bg__term_mode == BG__TERM_GFX && bg__gfx_proto == BG__GFX_KITTY) {
        const char *del = "\x1b_Ga=d,d=I,i=1,q=2\x1b\\";
        bg__write_all(STDOUT_FILENO, del, strlen(del));
    } else if (bg__term_mode == BG__TERM_GFX && bg__gfx_proto == BG__GFX_SIXEL) {
        bg__write_all(STDOUT_FILENO, "\x1b[?80l", 6);
    }
    const char *reset_seq = bg__mouse_1016
        ? "\x1b[0m\x1b[?1016l\x1b[?1006l\x1b[?1002l\x1b[?1000l\x1b[?25h\x1b[?1049l"
        : "\x1b[0m\x1b[?1006l\x1b[?1002l\x1b[?1000l\x1b[?25h\x1b[?1049l";
    bg__write_all(STDOUT_FILENO, reset_seq, strlen(reset_seq));
    if (bg__termios_saved) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &bg__orig_termios);
        bg__termios_saved = 0;
    }
    free(bg__term_buf);   bg__term_buf   = NULL;
    bg__term_buf_cap = 0;
    free(bg__prev_cells); bg__prev_cells = NULL;
    bg__prev_cells_cap = 0;
    bg__prev_cols = 0;
    bg__prev_rows = 0;
    free(bg__gfx_out_buf); bg__gfx_out_buf = NULL;
    bg__gfx_out_cap = 0;
    free(bg__gfx_raw_buf); bg__gfx_raw_buf = NULL;
    bg__gfx_raw_cap = 0;
    bg__gfx_probed_csi   = 0;
    bg__gfx_probed_kitty = 0;
    bg__gfx_da1_seen     = 0;
    bg__gfx_caps         = 0;
    bg__gfx_proto        = BG__GFX_NONE;
    bg__gfx_has_prev     = 0;
    bg__gfx_last_us      = 0;
    bg__csi_xpx          = 0;
    bg__csi_ypx          = 0;
    bg__sixel_w          = 0;
    bg__sixel_h          = 0;
    bg__mouse_1016       = 0;
    free(bg__pixels);     bg__pixels     = NULL;
    bg__focused_tb = NULL;
}

int bg_is_key_down(int keycode) {
    (void)keycode;
    return 0;
}

const char *bg_get_mode(void) {
    switch (bg__term_mode) {
        case BG__TERM_3X4:       return "3x4";
        case BG__TERM_QUADRANT:  return "quadrant";
        case BG__TERM_BLOCK:     return "block";
        case BG__TERM_HALFBLOCK: return "halfblock";
        case BG__TERM_BRAILLE:   return "braille";
        case BG__TERM_ASCII:     return "ascii";
        case BG__TERM_OCTANT:    return "octant";
        case BG__TERM_GFX:
            if (bg__gfx_proto == BG__GFX_KITTY)  return "kitty";
            if (bg__gfx_proto == BG__GFX_ITERM2) return "iterm2";
            if (bg__gfx_proto == BG__GFX_SIXEL)  return "sixel";
            return "gfx";
        default:                 return "quadrant";
    }
}

int bg_set_mode(const char *mode) {
    BgTermMode next_mode = bg__term_mode;
    BgGfxProto next_want = BG__GFX_NONE;
    if (!bg__parse_term_mode(mode, &next_mode, &next_want)) return 0;

    BgGfxProto next_proto = BG__GFX_NONE;
    if (next_mode == BG__TERM_GFX) {
        next_proto = bg__select_gfx_proto(next_want);
        if (next_proto == BG__GFX_NONE) return 0; /* Only enable after verifying terminal support */
        if (next_mode == bg__term_mode && next_proto == bg__gfx_proto && bg__pixels != NULL) return 1;
    } else {
        if (next_mode == bg__term_mode && bg__pixels != NULL) return 1;
    }

    if (bg__term_mode == BG__TERM_GFX && bg__gfx_proto == BG__GFX_KITTY &&
        (next_mode != BG__TERM_GFX || next_proto != BG__GFX_KITTY)) {
        const char *del = "\x1b_Ga=d,d=I,i=1,q=2\x1b\\";
        bg__write_all(STDOUT_FILENO, del, strlen(del));
    } else if (bg__term_mode == BG__TERM_GFX && bg__gfx_proto == BG__GFX_SIXEL &&
               (next_mode != BG__TERM_GFX || next_proto != BG__GFX_SIXEL)) {
        bg__write_all(STDOUT_FILENO, "\x1b[?80l", 6);
    }

    bg__term_mode = next_mode;
    bg__gfx_proto = next_proto;
    bg__gfx_want  = next_want;
    bg__sync_cell_dims();

    if (bg__pixels) {
        if (bg__auto_resize) {
            if (!bg__resize_buffers(bg__term_cols * bg__cell_w, bg__term_rows * bg__cell_h)) {
                return 0;
            }
        } else if (!bg__ensure_term_buf(bg__term_cols, bg__term_rows)) {
            return 0;
        }
        if (bg__prev_cells && bg__prev_cells_cap > 0) {
            memset(bg__prev_cells, 0, bg__prev_cells_cap * sizeof(uint64_t));
        }
        bg__prev_cols = 0;
        bg__prev_rows = 0;
        bg__gfx_has_prev = 0;
        bg__write_all(STDOUT_FILENO, "\x1b[2J", 4);
    }
    return 1;
}

/* =========================================================================
 * LINUX / X11 IMPLEMENTATION
 * ========================================================================= */
#elif defined(__linux__)

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

static Display  *bg__dpy    = NULL;
static Window    bg__win    = 0;
static GC        bg__gc     = 0;
static XImage   *bg__ximg   = NULL;
static Atom      bg__wm_delete;

int bg_init(int width, int height, const char *title) {
    bg__width  = width;
    bg__height = height;
    bg__pixels = (uint32_t*)calloc((size_t)(width * height), sizeof(uint32_t));
    if (!bg__pixels) return 0;

    bg__dpy = XOpenDisplay(NULL);
    if (!bg__dpy) { free(bg__pixels); return 0; }

    int screen = DefaultScreen(bg__dpy);
    Visual *vis = DefaultVisual(bg__dpy, screen);
    int depth   = DefaultDepth(bg__dpy, screen);

    XSetWindowAttributes wa;
    wa.background_pixel = BlackPixel(bg__dpy, screen);
    wa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask |
                    ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
                    StructureNotifyMask;

    bg__win = XCreateWindow(bg__dpy, RootWindow(bg__dpy, screen),
                            0, 0, (unsigned)width, (unsigned)height, 0,
                            depth, InputOutput, vis,
                            CWBackPixel | CWEventMask, &wa);

    XStoreName(bg__dpy, bg__win, title);

    bg__wm_delete = XInternAtom(bg__dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(bg__dpy, bg__win, &bg__wm_delete, 1);

    bg__gc = XCreateGC(bg__dpy, bg__win, 0, NULL);

    /* XCreateImage: bitmap_pad=32, bytes_per_line=0 (auto-calculated).
       Works on both 24-bit and 32-bit TrueColor visuals because X11 uses
       32bpp storage for 24-bit depth internally.  If DefaultVisual is not
       TrueColor (very rare on modern systems) XPutImage will produce wrong
       colours but won't crash. */
    bg__ximg = XCreateImage(bg__dpy, vis, (unsigned)depth, ZPixmap, 0,
                             (char*)bg__pixels,
                             (unsigned)width, (unsigned)height, 32, 0);
    if (!bg__ximg) { free(bg__pixels); return 0; }

    XMapWindow(bg__dpy, bg__win);
    XFlush(bg__dpy);
    return 1;
}

void bg_poll_events(void) {
    bg__mouse_click = 0; /* cleared at the start of every poll */
    XEvent ev;
    while (XPending(bg__dpy)) {
        XNextEvent(bg__dpy, &ev);
        switch (ev.type) {
            case ClientMessage:
                if ((Atom)ev.xclient.data.l[0] == bg__wm_delete)
                    bg__should_close = 1;
                break;
            case MotionNotify:
                bg__mouse_x = ev.xmotion.x;
                bg__mouse_y = ev.xmotion.y;
                break;
            case ButtonPress:
                if (ev.xbutton.button == Button1) { bg__mouse_buttons |= (1<<0); bg__mouse_click = 1; }
                if (ev.xbutton.button == Button3)   bg__mouse_buttons |= (1<<1);
                if (ev.xbutton.button == Button2)   bg__mouse_buttons |= (1<<2);
                break;
            case ButtonRelease:
                if (ev.xbutton.button == Button1) bg__mouse_buttons &= ~(1 << 0);
                if (ev.xbutton.button == Button3) bg__mouse_buttons &= ~(1 << 1);
                if (ev.xbutton.button == Button2) bg__mouse_buttons &= ~(1 << 2);
                break;
            case DestroyNotify:
                bg__should_close = 1;
                break;
            case KeyPress: {
                char    buf[8] = {0};
                KeySym  sym    = 0;
                int     n      = XLookupString(&ev.xkey, buf, sizeof(buf)-1, &sym, NULL);
                uint32_t k     = BG_KEY_NONE;
                /* Map special keys first */
                switch (sym) {
                    case XK_BackSpace: k = BG_KEY_BACKSPACE; break;
                    case XK_Tab:       k = BG_KEY_TAB;       break;
                    case XK_Return:
                    case XK_KP_Enter:  k = BG_KEY_ENTER;     break;
                    case XK_Escape:    k = BG_KEY_ESCAPE;     break;
                    case XK_Left:      k = BG_KEY_LEFT;       break;
                    case XK_Right:     k = BG_KEY_RIGHT;      break;
                    case XK_Up:        k = BG_KEY_UP;         break;
                    case XK_Down:      k = BG_KEY_DOWN;       break;
                    case XK_Delete:    k = BG_KEY_DELETE;     break;
                    case XK_Home:      k = BG_KEY_HOME;       break;
                    case XK_End:       k = BG_KEY_END;        break;
                    default:
                        if (n > 0 && (unsigned char)buf[0] >= 32 && (unsigned char)buf[0] <= 126)
                            k = (uint32_t)(unsigned char)buf[0];
                        break;
                }
                if (k != BG_KEY_NONE) bg__key_push(k);
                break;
            }
            default: break;
        }
    }
}

void bg_swap_buffers(void) {
    XPutImage(bg__dpy, bg__win, bg__gc, bg__ximg,
              0, 0, 0, 0, (unsigned)bg__width, (unsigned)bg__height);
    XFlush(bg__dpy);
}

void bg_terminate(void) {
    if (bg__ximg) {
        bg__ximg->data = NULL; /* we own the buffer */
        XDestroyImage(bg__ximg);
        bg__ximg = NULL;
    }
    if (bg__gc)  { XFreeGC(bg__dpy, bg__gc);      bg__gc  = 0; }
    if (bg__win) { XDestroyWindow(bg__dpy, bg__win); bg__win = 0; }
    if (bg__dpy) { XCloseDisplay(bg__dpy);           bg__dpy = NULL; }
    free(bg__pixels); bg__pixels = NULL;
    bg__focused_tb = NULL;
}

int bg_is_key_down(int keycode) {
    if (!bg__dpy) return 0;
    KeySym sym = (KeySym)keycode;
    switch ((uint32_t)keycode) {
        case BG_KEY_BACKSPACE: sym = XK_BackSpace; break;
        case BG_KEY_TAB:       sym = XK_Tab;       break;
        case BG_KEY_ENTER:     sym = XK_Return;    break;
        case BG_KEY_ESCAPE:    sym = XK_Escape;    break;
        case BG_KEY_LEFT:      sym = XK_Left;      break;
        case BG_KEY_RIGHT:     sym = XK_Right;     break;
        case BG_KEY_UP:        sym = XK_Up;        break;
        case BG_KEY_DOWN:      sym = XK_Down;      break;
        case BG_KEY_DELETE:    sym = XK_Delete;    break;
        case BG_KEY_HOME:      sym = XK_Home;      break;
        case BG_KEY_END:       sym = XK_End;       break;
        default: break;
    }
    KeyCode kc = XKeysymToKeycode(bg__dpy, sym);
    if (kc == 0) return 0;
    char keys[32];
    XQueryKeymap(bg__dpy, keys);
    return (keys[kc >> 3] >> (kc & 7)) & 1;
}

int bg_set_mode(const char *mode) { (void)mode; return 0; }
const char *bg_get_mode(void)     { return "x11"; }

/* =========================================================================
 * macOS IMPLEMENTATION  (ObjC runtime + CoreGraphics, pure C)
 *
 * bg_init() is called from main() which IS the OS main thread.
 * All AppKit/NSWindow setup happens there. bg_poll_events() spins NSRunLoop
 * for one iteration per frame -- the correct way to drive AppKit without
 * blocking. No pthread needed.
 * ========================================================================= */
#elif defined(__APPLE__)

#include <objc/objc.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <CoreGraphics/CoreGraphics.h>

#ifndef BOOL
#  define BOOL signed char
#endif
#ifndef YES
#  define YES ((BOOL)1)
#endif
#ifndef NO
#  define NO  ((BOOL)0)
#endif
#ifndef NSInteger
   typedef long          NSInteger;
   typedef unsigned long NSUInteger;
#endif

#define BG_MSG_VOID(o,s)        ((void(*)(id,SEL))objc_msgSend)((id)(o),(s))
#define BG_MSG_ID(o,s)          ((id(*)(id,SEL))objc_msgSend)((id)(o),(s))
#define BG_MSG_VOID_ID(o,s,a)   ((void(*)(id,SEL,id))objc_msgSend)((id)(o),(s),(id)(a))
#define BG_MSG_VOID_BOOL(o,s,a) ((void(*)(id,SEL,BOOL))objc_msgSend)((id)(o),(s),(BOOL)(a))
#define BG_MSG_VOID_INT(o,s,a)  ((void(*)(id,SEL,NSInteger))objc_msgSend)((id)(o),(s),(NSInteger)(a))
#define BG_MSG_BOOL(o,s)        ((BOOL(*)(id,SEL))objc_msgSend)((id)(o),(s))
#define BG_MSG_INT(o,s)         ((NSInteger(*)(id,SEL))objc_msgSend)((id)(o),(s))
#define BG_MSG_UINT(o,s)        ((NSUInteger(*)(id,SEL))objc_msgSend)((id)(o),(s))
#define BG_MSG_ID_STR(o,s,c)    ((id(*)(id,SEL,const char*))objc_msgSend)((id)(o),(s),(c))
#define BG_MSG_CSTR(o,s)        ((const char*(*)(id,SEL))objc_msgSend)((id)(o),(s))
#define BG_MSG_CGCTX(o,s)       ((CGContextRef(*)(id,SEL))objc_msgSend)((id)(o),(s))

static id              bg__app    = nil;
static id              bg__window = nil;
static id              bg__view   = nil;
static id              bg__pool   = nil;
static CGColorSpaceRef bg__colorspace = NULL;

static SEL bg__sel_alloc, bg__sel_init, bg__sel_drain;
static SEL bg__sel_sharedApp, bg__sel_setActPolicy, bg__sel_finishLaunching;
static SEL bg__sel_initContentRect, bg__sel_setTitle, bg__sel_initFrame;
static SEL bg__sel_setContentView, bg__sel_makeKey, bg__sel_activate;
static SEL bg__sel_setDelegate, bg__sel_setMouseMoved;
static SEL bg__sel_nextEvent, bg__sel_sendEvent, bg__sel_updateWindows;
static SEL bg__sel_type, bg__sel_locationInWindow;
static SEL bg__sel_modFlags, bg__sel_keyCode, bg__sel_chars, bg__sel_charsIgn;
static SEL bg__sel_utf8, bg__sel_isVisible, bg__sel_close;
static SEL bg__sel_setNeedsDisplay, bg__sel_display;
static SEL bg__sel_currentCtx, bg__sel_cgCtx;
static SEL bg__sel_distantPast, bg__sel_stringUTF8, bg__sel_runMode;

static Class bg__cls_NSApp, bg__cls_NSWindow, bg__cls_NSString;
static Class bg__cls_NSDate, bg__cls_NSGfxCtx, bg__cls_NSPool;
static Class bg__cls_NSRunLoop, bg__cls_NSObject;
static Class bg__cls_BITGFXView = NULL;

static void bg__cache(void) {
    bg__sel_alloc          = sel_registerName("alloc");
    bg__sel_init           = sel_registerName("init");
    bg__sel_drain          = sel_registerName("drain");
    bg__sel_sharedApp      = sel_registerName("sharedApplication");
    bg__sel_setActPolicy   = sel_registerName("setActivationPolicy:");
    bg__sel_finishLaunching= sel_registerName("finishLaunching");
    bg__sel_initContentRect= sel_registerName("initWithContentRect:styleMask:backing:defer:");
    bg__sel_setTitle       = sel_registerName("setTitle:");
    bg__sel_initFrame      = sel_registerName("initWithFrame:");
    bg__sel_setContentView = sel_registerName("setContentView:");
    bg__sel_makeKey        = sel_registerName("makeKeyAndOrderFront:");
    bg__sel_activate       = sel_registerName("activateIgnoringOtherApps:");
    bg__sel_setDelegate    = sel_registerName("setDelegate:");
    bg__sel_setMouseMoved  = sel_registerName("setAcceptsMouseMovedEvents:");
    bg__sel_nextEvent      = sel_registerName("nextEventMatchingMask:untilDate:inMode:dequeue:");
    bg__sel_sendEvent      = sel_registerName("sendEvent:");
    bg__sel_updateWindows  = sel_registerName("updateWindows");
    bg__sel_type           = sel_registerName("type");
    bg__sel_locationInWindow = sel_registerName("locationInWindow");
    bg__sel_modFlags       = sel_registerName("modifierFlags");
    bg__sel_keyCode        = sel_registerName("keyCode");
    bg__sel_chars          = sel_registerName("characters");
    bg__sel_charsIgn       = sel_registerName("charactersIgnoringModifiers");
    bg__sel_utf8           = sel_registerName("UTF8String");
    bg__sel_isVisible      = sel_registerName("isVisible");
    bg__sel_close          = sel_registerName("close");
    bg__sel_setNeedsDisplay= sel_registerName("setNeedsDisplay:");
    bg__sel_display        = sel_registerName("display");
    bg__sel_currentCtx     = sel_registerName("currentContext");
    bg__sel_cgCtx          = sel_registerName("CGContext");
    bg__sel_distantPast    = sel_registerName("distantPast");
    bg__sel_stringUTF8     = sel_registerName("stringWithUTF8String:");
    bg__sel_runMode        = sel_registerName("runMode:beforeDate:");

    bg__cls_NSApp    = objc_getClass("NSApplication");
    bg__cls_NSWindow = objc_getClass("NSWindow");
    bg__cls_NSString = objc_getClass("NSString");
    bg__cls_NSDate   = objc_getClass("NSDate");
    bg__cls_NSGfxCtx = objc_getClass("NSGraphicsContext");
    bg__cls_NSPool   = objc_getClass("NSAutoreleasePool");
    bg__cls_NSRunLoop= objc_getClass("NSRunLoop");
    bg__cls_NSObject = objc_getClass("NSObject");
}

static void bg__drawRect(id self, SEL _cmd, CGRect rect) {
    (void)self; (void)_cmd; (void)rect;
    id gc = BG_MSG_ID((id)bg__cls_NSGfxCtx, bg__sel_currentCtx);
    if (!gc) return;
    CGContextRef ctx = BG_MSG_CGCTX(gc, bg__sel_cgCtx);
    if (!ctx) return;

    size_t row_bytes = (size_t)bg__width * 4;
    CGDataProviderRef prov = CGDataProviderCreateWithData(
        NULL, bg__pixels, row_bytes * (size_t)bg__height, NULL);
    if (!prov) return;
    CGImageRef img = CGImageCreate(
        (size_t)bg__width, (size_t)bg__height, 8, 32, row_bytes,
        bg__colorspace,
        kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Little,
        prov, NULL, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(prov);
    if (!img) return;
    /* CGContextDrawImage maps the image's row 0 to the bottom-left of the
       dest rect (CG lower-left origin). Our buffer has row 0 at the top.
       Drawing into a rect with origin.y = height and height = -height makes
       CG map row 0 of the image to the top of the view instead. We do NOT
       touch the CTM — AppKit may have already applied transforms and adding
       another flip would double-invert the image. */
    CGContextDrawImage(ctx,
        CGRectMake(0, (CGFloat)bg__height,
                   (CGFloat)bg__width, -(CGFloat)bg__height),
        img);
    CGImageRelease(img);
}

static void bg__register_view(void) {
    if (objc_getClass("BITGFXView")) { bg__cls_BITGFXView = (Class)objc_getClass("BITGFXView"); return; }
    bg__cls_BITGFXView = objc_allocateClassPair((Class)objc_getClass("NSView"), "BITGFXView", 0);
    Method m = class_getInstanceMethod((Class)objc_getClass("NSView"), sel_registerName("drawRect:"));
    class_addMethod(bg__cls_BITGFXView, sel_registerName("drawRect:"), (IMP)bg__drawRect, method_getTypeEncoding(m));
    objc_registerClassPair(bg__cls_BITGFXView);
}

static void bg__winWillClose(id self, SEL _cmd, id n) {
    (void)self; (void)_cmd; (void)n;
    bg__should_close = 1;
}

static NSUInteger bg__appShouldTerminate(id self, SEL _cmd, id sender) {
    (void)self; (void)_cmd; (void)sender;
    bg__should_close = 1;
    return 0;
}

static void bg__register_delegates(void) {
    if (!objc_getClass("BITGFXWinDelegate")) {
        Class wc = objc_allocateClassPair(bg__cls_NSObject, "BITGFXWinDelegate", 0);
        class_addMethod(wc, sel_registerName("windowWillClose:"), (IMP)bg__winWillClose, "v@:@");
        objc_registerClassPair(wc);
    }
    if (!objc_getClass("BITGFXAppDelegate")) {
        Class ac = objc_allocateClassPair(bg__cls_NSObject, "BITGFXAppDelegate", 0);
        class_addMethod(ac, sel_registerName("applicationShouldTerminate:"),
                        (IMP)bg__appShouldTerminate, "L@:@");
        objc_registerClassPair(ac);
    }
}

static void bg__mouse_from_event(id ev) {
    typedef CGPoint (*PointFn)(id, SEL);
    CGPoint p = ((PointFn)objc_msgSend)(ev, bg__sel_locationInWindow);
    bg__mouse_x = bg__clamp((int)p.x,                  0, bg__width  - 1);
    bg__mouse_y = bg__clamp(bg__height - 1 - (int)p.y, 0, bg__height - 1);
}

int bg_init(int width, int height, const char *title) {
    bg__width  = width;
    bg__height = height;
    bg__pixels = (uint32_t*)calloc((size_t)(width * height), sizeof(uint32_t));
    if (!bg__pixels) return 0;

    bg__colorspace = CGColorSpaceCreateDeviceRGB();
    bg__cache();

    bg__pool = BG_MSG_ID((id)bg__cls_NSPool, bg__sel_alloc);
    bg__pool = BG_MSG_ID(bg__pool, bg__sel_init);

    bg__app = BG_MSG_ID((id)bg__cls_NSApp, bg__sel_sharedApp);
    BG_MSG_VOID_INT(bg__app, bg__sel_setActPolicy, (NSInteger)0);

    bg__register_view();
    bg__register_delegates();

    id appDel = BG_MSG_ID(BG_MSG_ID((id)objc_getClass("BITGFXAppDelegate"), bg__sel_alloc), bg__sel_init);
    BG_MSG_VOID_ID(bg__app, bg__sel_setDelegate, appDel);

    BG_MSG_VOID(bg__app, bg__sel_finishLaunching);

    NSUInteger style = (1<<0)|(1<<1)|(1<<2)|(1<<3);
    CGRect frame = CGRectMake(200, 200, (CGFloat)width, (CGFloat)height);
    id win = BG_MSG_ID((id)bg__cls_NSWindow, bg__sel_alloc);
    win = ((id(*)(id,SEL,CGRect,NSUInteger,NSUInteger,BOOL))objc_msgSend)(
              win, bg__sel_initContentRect, frame, style, (NSUInteger)2, (BOOL)0);
    bg__window = win;

    id nsTitle = BG_MSG_ID_STR((id)bg__cls_NSString, bg__sel_stringUTF8, title);
    BG_MSG_VOID_ID(bg__window, bg__sel_setTitle, nsTitle);

    CGRect cr = CGRectMake(0, 0, (CGFloat)width, (CGFloat)height);
    id view = BG_MSG_ID((id)bg__cls_BITGFXView, bg__sel_alloc);
    view = ((id(*)(id,SEL,CGRect))objc_msgSend)(view, bg__sel_initFrame, cr);
    bg__view = view;

    BG_MSG_VOID_ID(bg__window, bg__sel_setContentView, bg__view);

    id winDel = BG_MSG_ID(BG_MSG_ID((id)objc_getClass("BITGFXWinDelegate"), bg__sel_alloc), bg__sel_init);
    BG_MSG_VOID_ID(bg__window, bg__sel_setDelegate, winDel);
    BG_MSG_VOID_BOOL(bg__window, bg__sel_setMouseMoved, (BOOL)1);
    BG_MSG_VOID_ID(bg__window, bg__sel_makeKey, nil);
    BG_MSG_VOID_BOOL(bg__app, bg__sel_activate, (BOOL)1);

    return 1;
}

void bg_poll_events(void) {
    bg__mouse_click = 0;

    BG_MSG_VOID(bg__pool, bg__sel_drain);
    bg__pool = BG_MSG_ID((id)bg__cls_NSPool, bg__sel_alloc);
    bg__pool = BG_MSG_ID(bg__pool, bg__sel_init);

    /* Spin NSRunLoop once so AppKit can process internal sources */
    id rl   = BG_MSG_ID((id)bg__cls_NSRunLoop, sel_registerName("currentRunLoop"));
    id mode = BG_MSG_ID_STR((id)bg__cls_NSString, bg__sel_stringUTF8, "NSDefaultRunLoopMode");
    id past = BG_MSG_ID((id)bg__cls_NSDate, bg__sel_distantPast);
    ((BOOL(*)(id,SEL,id,id))objc_msgSend)(rl, bg__sel_runMode, mode, past);

    /* Drain all pending NSEvents */
    for (;;) {
        id ev = ((id(*)(id,SEL,NSUInteger,id,id,BOOL))objc_msgSend)(
                    bg__app, bg__sel_nextEvent,
                    (NSUInteger)~0UL, past, mode, (BOOL)1);
        if (!ev) break;

        NSInteger type = BG_MSG_INT(ev, bg__sel_type);
        switch (type) {
            case 1: bg__mouse_buttons |= (1<<0); bg__mouse_click = 1; bg__mouse_from_event(ev); break;
            case 2: bg__mouse_buttons &= ~(1<<0); bg__mouse_from_event(ev); break;
            case 3: bg__mouse_buttons |= (1<<1); bg__mouse_from_event(ev); break;
            case 4: bg__mouse_buttons &= ~(1<<1); bg__mouse_from_event(ev); break;
            case 5: case 6: case 7: bg__mouse_from_event(ev); break;
            case 10: { /* NSEventTypeKeyDown */
                NSUInteger mods = BG_MSG_UINT(ev, bg__sel_modFlags);
                if (mods & (1u<<20)) {
                    id ci = BG_MSG_ID(ev, bg__sel_charsIgn);
                    const char *cw = BG_MSG_CSTR(ci, bg__sel_utf8);
                    if (cw && cw[0] == 'w') { bg__should_close = 1; break; }
                }
                if (!(mods & ((1u<<20)|(1u<<18)))) {
                    NSUInteger kc = BG_MSG_UINT(ev, bg__sel_keyCode);
                    uint32_t k = BG_KEY_NONE;
                    switch (kc) {
                        case  51: k = BG_KEY_BACKSPACE; break;
                        case  36: case 76: k = BG_KEY_ENTER; break;
                        case  53: k = BG_KEY_ESCAPE;  break;
                        case  48: k = BG_KEY_TAB;     break;
                        case 123: k = BG_KEY_LEFT;    break;
                        case 124: k = BG_KEY_RIGHT;   break;
                        case 126: k = BG_KEY_UP;      break;
                        case 125: k = BG_KEY_DOWN;    break;
                        case 117: k = BG_KEY_DELETE;  break;
                        case 115: k = BG_KEY_HOME;    break;
                        case 119: k = BG_KEY_END;     break;
                        default: {
                            id ch = BG_MSG_ID(ev, bg__sel_chars);
                            const char *cs = BG_MSG_CSTR(ch, bg__sel_utf8);
                            if (cs && (unsigned char)cs[0] >= 32 && (unsigned char)cs[0] <= 126)
                                k = (uint32_t)(unsigned char)cs[0];
                        }
                    }
                    if (k) bg__key_push(k);
                }
                break;
            }
            default: break;
        }
        BG_MSG_VOID_ID(bg__app, bg__sel_sendEvent, ev);
        if (!bg__should_close && bg__window && !BG_MSG_BOOL(bg__window, bg__sel_isVisible))
            bg__should_close = 1;
    }
    BG_MSG_VOID(bg__app, bg__sel_updateWindows);
}

void bg_swap_buffers(void) {
    BG_MSG_VOID_BOOL(bg__view, bg__sel_setNeedsDisplay, (BOOL)1);
    BG_MSG_VOID(bg__view, bg__sel_display);
}

void bg_terminate(void) {
    if (bg__window) { BG_MSG_VOID(bg__window, bg__sel_close); bg__window = nil; }
    if (bg__colorspace) { CGColorSpaceRelease(bg__colorspace); bg__colorspace = NULL; }
    if (bg__pool) { BG_MSG_VOID(bg__pool, bg__sel_drain); bg__pool = nil; }
    bg__view = nil; bg__app = nil;
    free(bg__pixels); bg__pixels = NULL;
    bg__focused_tb = NULL;
}

int bg_is_key_down(int keycode) {
    (void)keycode;
    return 0;
}

int bg_set_mode(const char *mode) { (void)mode; return 0; }
const char *bg_get_mode(void)     { return "cocoa"; }

#else
#  error "bitgfx.h: Unsupported platform. Supported: Linux (X11), macOS, Android (Termux), or BITGFX_TERMINAL."
#endif /* platform */

/* =========================================================================
 * SHARED DRAWING IMPLEMENTATIONS
 * ========================================================================= */

int bg_get_width(void)  { return bg__width; }
int bg_get_height(void) { return bg__height; }

int bg_should_close(void) { return bg__should_close; }

void bg_get_mouse_pos(int *x, int *y) {
    if (x) *x = bg__mouse_x;
    if (y) *y = bg__mouse_y;
}

int bg_is_mouse_down(int button) {
    if (button < 0 || button > 2) return 0;
    return (bg__mouse_buttons >> button) & 1;
}

/* ---- bg_next_key ---- */
uint32_t bg_next_key(void) {
    if (bg__key_head == bg__key_tail) return BG_KEY_NONE;
    uint32_t k = bg__key_queue[bg__key_head];
    bg__key_head = (bg__key_head + 1) % BG__KEY_QUEUE_SIZE;
    return k;
}

/* ---- bg_draw_textbox ---- */
int bg_draw_textbox(int x, int y, int w, int h, BgTextbox *tb) {
    int entered = 0;

    /* --- Focus: click inside gains focus, click outside loses it --- */
    int mx, my;
    bg_get_mouse_pos(&mx, &my);
    int inside = (mx >= x && mx < x + w && my >= y && my < y + h);

    /* Detect left mouse press this frame via a one-shot edge (compare
       previous frame state is not tracked, so we just test the instant
       the button is held and the cursor is inside -- good enough for
       immediate mode at typical frame rates).                          */
    int clicked = bg__mouse_click;

    if (clicked) {
        if (inside) {
            bg__focused_tb = tb;
            tb->focused = 1;
        } else {
            if (bg__focused_tb == tb) bg__focused_tb = NULL;
            tb->focused = 0;
        }
    } else {
        if (tb->focused) {
            if (bg__focused_tb == NULL) {
                bg__focused_tb = tb;
            } else if (bg__focused_tb != tb) {
                tb->focused = 0;
            }
        } else if (bg__focused_tb == tb) {
            bg__focused_tb = NULL;
        }
    }

    /* --- Process key events when focused --- */
    if (tb->focused && bg__focused_tb == tb) {
        uint32_t k;
        while ((k = bg_next_key()) != BG_KEY_NONE) {
            if (k == BG_KEY_ESCAPE) {
                tb->focused = 0;
                if (bg__focused_tb == tb) bg__focused_tb = NULL;
            } else if (k == BG_KEY_ENTER) {
                entered = 1;
                /* keep focus so caller can decide */
            } else if (k == BG_KEY_BACKSPACE) {
                if (tb->len > 0) {
                    tb->len--;
                    tb->buf[tb->len] = '\0';
                }
            } else if (k >= 32 && k <= 126) {
                if (tb->len < BG_TEXTBOX_MAX) {
                    tb->buf[tb->len++] = (char)k;
                    tb->buf[tb->len]   = '\0';
                }
            }
        }
        tb->cursor_timer++;
    } else {
        tb->cursor_timer = 0;
    }

    /* --- Draw box background --- */
    uint8_t bg_r, bg_g, bg_b;
    if (tb->focused) {
        bg_r = 18; bg_g = 18; bg_b = 30;
    } else {
        bg_r = 28; bg_g = 28; bg_b = 38;
    }
    bg_fill_rect(x, y, w, h, bg_r, bg_g, bg_b);

    /* --- Border (brighter when focused) --- */
    uint8_t bdr_r, bdr_g, bdr_b;
    if (tb->focused) {
        bdr_r = 100; bdr_g = 140; bdr_b = 255;
    } else {
        bdr_r = 80;  bdr_g =  80; bdr_b = 110;
    }
    bg_draw_rect(x, y, w, h, bdr_r, bdr_g, bdr_b);

    /* --- Text content (clipped to box with 4px inner padding) --- */
    int pad   = 4;
    int max_chars = (w - pad * 2 - 10 /* cursor width */) / 9;
    if (max_chars < 1) max_chars = 1;

    /* Show a suffix of the buffer so the newest characters are visible */
    const char *display = tb->buf;
    int dlen = tb->len;
    if (dlen > max_chars) {
        display = tb->buf + (dlen - max_chars);
        dlen    = max_chars;
    }

    int ty = y + (h - 8) / 2;
    bg_draw_text(x + pad, ty, display, 220, 220, 240);

    /* --- Blinking cursor (30-frame period) --- */
    if (tb->focused && (tb->cursor_timer % 30) < 15) {
        int cx = x + pad + dlen * 9;
        /* Make sure cursor stays inside box */
        if (cx < x + w - pad - 2) {
            bg_draw_line(cx, ty, cx, ty + 7, 180, 200, 255);
        }
    }

    return entered;
}

/* ---- bg_clear ---- */
void bg_clear(uint8_t r, uint8_t g, uint8_t b) {
    size_t n = (size_t)bg__width * (size_t)bg__height;
    uint32_t color;
#if defined(__APPLE__) && !defined(BITGFX_TERMINAL)
    color = (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
#else
    color = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
#endif
    for (size_t i = 0; i < n; i++) bg__pixels[i] = color;
}

/* ---- bg_set_pixel ---- */
void bg_set_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    bg__put_pixel_raw(x, y, r, g, b);
}

/* ---- bg_draw_line (Bresenham) ---- */
void bg_draw_line(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy, e2;
    for (;;) {
        bg__put_pixel_raw(x0, y0, r, g, b);
        if (x0 == x1 && y0 == y1) break;
        e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

/* ---- bg_fill_rect ---- */
void bg_fill_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    int x1 = bg__clamp(x,     0, bg__width);
    int y1 = bg__clamp(y,     0, bg__height);
    int x2 = bg__clamp(x + w, 0, bg__width);
    int y2 = bg__clamp(y + h, 0, bg__height);
    for (int py = y1; py < y2; py++)
        for (int px = x1; px < x2; px++)
            bg__put_pixel_raw(px, py, r, g, b);
}

/* ---- bg_draw_rect (outline) ---- */
void bg_draw_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    bg_draw_line(x,         y,         x + w - 1, y,         r, g, b);
    bg_draw_line(x,         y + h - 1, x + w - 1, y + h - 1, r, g, b);
    bg_draw_line(x,         y,         x,          y + h - 1, r, g, b);
    bg_draw_line(x + w - 1, y,         x + w - 1, y + h - 1, r, g, b);
}

/* ---- bg_draw_text ---- */
void bg_draw_text(int x, int y, const char *text, uint8_t r, uint8_t g, uint8_t b) {
    if (!text) return;
    int cx = x;
    for (const char *p = text; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '\n') { cx = x; y += 9; continue; }
        if (c < 32 || c > 126) c = '?';
        const uint8_t *glyph = bg_font8x8[c - 32];
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                if (glyph[row] & (1 << col))
                    bg__put_text_pixel_raw(cx + col, y + row, r, g, b);
            }
        }
        cx += 9; /* 8px glyph + 1px spacing */
    }
}

/* ---- bg_draw_button ---- */
int bg_draw_button(int x, int y, int w, int h, const char *label) {
    /* Hit test */
    int mx, my;
    bg_get_mouse_pos(&mx, &my);
    int hovered = (mx >= x && mx < x + w && my >= y && my < y + h);
    int pressed = hovered && bg_is_mouse_down(0);
    int clicked = hovered && bg__mouse_click;

    /* Draw background */
    uint8_t bg_r, bg_g, bg_b;
    if (pressed) {
        bg_r = 60;  bg_g = 60;  bg_b = 80;
    } else if (hovered) {
        bg_r = 80;  bg_g = 80;  bg_b = 120;
    } else {
        bg_r = 50;  bg_g = 50;  bg_b = 90;
    }
    bg_fill_rect(x, y, w, h, bg_r, bg_g, bg_b);

    /* Draw border */
    uint8_t br = pressed ? 120 : 160;
    uint8_t bg_border_g = pressed ? 120 : 160;
    uint8_t bb = pressed ? 180 : 220;
    bg_draw_rect(x, y, w, h, br, bg_border_g, bb);

    /* Center label */
    if (label) {
        int tw = (int)strlen(label) * 9;
        int tx = x + (w - tw) / 2;
        int ty = y + (h - 8) / 2;
        uint8_t tr = pressed ? 180 : 230;
        uint8_t tg = pressed ? 180 : 230;
        uint8_t tb = pressed ? 220 : 255;
        bg_draw_text(tx, ty, label, tr, tg, tb);
    }

    return clicked;
}

#endif /* BITGFX_IMPLEMENTATION */
#endif /* BITGFX_H */ 