# bitgfx.h

A single-file, header-only 2D graphics library written in pure C. Create windows, draw pixels, handle mouse and keyboard input, and build immediate-mode UI widgets — with no external dependencies beyond the platform's own system libraries.

Supports **Linux** (via X11), **macOS** (via the Objective-C runtime and CoreGraphics), and **Android / Termux** or ANSI terminals (via `__ANDROID__` or `-DBITGFX_TERMINAL`). No `.m` files, no `[]` syntax — the macOS backend is written entirely in C using `objc_msgSend`, and the terminal backend uses pure POSIX termios, ANSI/Unicode sub-pixel renderers, and native terminal graphics protocols with zero external runtime dependencies.

---

## Features

- Single header, no build system required
- Immediate-mode pixel buffer — every frame you draw directly into a `uint32_t` array
- Bresenham line drawing, filled and outlined rectangles
- Hardcoded 8×8 bitmap font covering all printable ASCII (32–126)
- Eight terminal renderer modes (`3x4`, `quadrant`, `block`, `octant`, `gfx` (`kitty` / `iterm2` / `sixel`), `halfblock`, `braille`, `ascii`) with runtime switching (`bg_set_mode` / `bg_get_mode`)
- Auto-sizing (`bg_init(0, 0, ...)`) via `TIOCGWINSZ` / `CSI 14 t` and live `SIGWINCH` pinch-to-zoom resize
- Dirty-cell diffing (`uint64_t` signatures), SGR RGB run-length caching, and DEC synchronized output (`?2026h`/`?2026l`)
- Pixel-accurate mouse & touch input via SGR-Pixels Mode `1016` (`DECRQM`), with SGR Mode `1006` fallback
- Key event queue with special key constants (`BG_KEY_ENTER`, `BG_KEY_BACKSPACE`, arrow keys, `BG_KEY_HOME`, `BG_KEY_END`, etc.)
- `bg_draw_button` — rising-edge click detection with hover and pressed states
- `bg_draw_textbox` — multi-box focus arbitration, blinking cursor, and horizontal text scroll

---

## Quick Start

Copy `bitgfx.h` into your project. In **exactly one** `.c` file define the implementation macro before including the header:

```c
#define BITGFX_IMPLEMENTATION
#include "bitgfx.h"
```

In all other files just include normally:

```c
#include "bitgfx.h"
```

### Minimal example

```c
#define BITGFX_IMPLEMENTATION
#include "bitgfx.h"

int main(void) {
    bg_init(800, 600, "Hello bitgfx");

    while (!bg_should_close()) {
        bg_poll_events();
        bg_clear(20, 20, 30);

        bg_draw_text(10, 10, "Hello, World!", 255, 255, 255);
        bg_draw_line(0, 0, 800, 600, 255, 100, 50);
        bg_fill_rect(100, 100, 200, 80, 50, 120, 200);

        bg_swap_buffers();
    }

    bg_terminate();
    return 0;
}
```

---

## Building

### Linux

```bash
gcc -o myapp main.c -lX11
```

### macOS

```bash
clang -o myapp main.c -framework Cocoa -framework CoreGraphics -lobjc
```

### Android / Termux & ANSI Terminals

To use the highest-density `3x4` Private Use Area renderer on Termux, generate and install the custom monospace font (`U+E000`–`U+EFFF`):

```bash
clang tools/gen_font_3x4.c -O2 -o gen_font_3x4
./gen_font_3x4 ~/.termux/font.ttf
termux-reload-settings
```

Compile and run the interactive demo (passing `0, 0` to `bg_init` auto-sizes the framebuffer via `TIOCGWINSZ` and adapts live to `SIGWINCH` resizes):

```bash
clang examples/termux_demo.c -O2 -o termux_demo
./termux_demo
```

On Linux or macOS, force the terminal backend with `-DBITGFX_TERMINAL`:

```bash
clang -DBITGFX_TERMINAL examples/termux_demo.c -O2 -o termux_demo
```

In `termux_demo`, press **`M`** (or click the **Mode** button) to cycle through all supported render modes on the fly, or press **`Q`** / **`Esc`** to quit.

#### Terminal Renderer Modes (`BITGFX_MODE`)

By default, the terminal backend auto-selects `3x4` on Termux when `~/.termux/font.ttf` exists locally, and falls back to `quadrant` (`2 × 2` Unicode block elements) over SSH or when the custom font is absent. You can select a mode via `BITGFX_MODE` or switch at runtime with `bg_set_mode()`:

| `BITGFX_MODE` (aliases) | Sub-pixels / cell | Output encoding | Notes |
|---|---|---|---|
| `3x4` (`pua`) | `3 × 4` | Custom PUA glyphs `U+E000`–`U+EFFF` | Highest character-cell density on Termux; requires `~/.termux/font.ttf` |
| `quadrant` (`quad`, `2x2`) | `2 × 2` | Block Elements `▀▄▌▐▖▗▘▝▚▞▛▜▙▟` (`U+2580`–`U+259F`) | Default fallback; gapless 2×2 blocks |
| `block` (`blocks`, `4x8`) | `4 × 8` (`8 × 24` match) | `U+2580`–`U+259F` (no shades), `U+25E2`–`U+25E5`, `U+25F8`–`U+25FA`, `U+25FF`, `U+1FB00`–`U+1FB8B`, `U+1FB9A`–`U+1FB9B`, `U+1FBA0`–`U+1FBAE`, `U+1CD00`–`U+1CDE5`, `U+1CE51`–`U+1CEAF` | Matches 519 Unicode block, eighth, quadrant, triangle, sextant, diagonal wedge, separated sextant, sixteenth, and octant shapes via `8×24` bitmasks (no shades `░▒▓` or spaces) |
| `octant` (`octants`) | `2 × 4` | Unicode 16.0 Block Octants (`U+1CD00`–`U+1CDE5`) + 26 legacy block/quarter glyphs | Gapless 2×4 block cells using standard Unicode 16.0 octants |
| `gfx` (`graphics`, `protocol`) | `8 × 16` *(auto-matched in Sixel)* | Kitty APC (`a=T,f=24`), iTerm2 `OSC 1337` PNG, or DEC Sixel (`DCS 0;1;0q`) | Probes terminal capabilities (`XTSMGRAPHICS`, `XTVERSION`, `DA1`, Kitty APC) and activates only when verified supported; auto-selects `Kitty > iTerm2 > Sixel` |
| `kitty` / `iterm2` (`iterm`) / `sixel` | `8 × 16` *(auto-matched in Sixel)* | Specific terminal graphics protocol | Forces a single native graphics protocol after verifying terminal support; refuses (`bg_set_mode` returns `0`) or falls back safely if unsupported |
| `halfblock` (`half`, `1x2`) | `1 × 2` | `▀` (`U+2580`) | Exact 24-bit per-pixel RGB color (no 2-color per-cell quantization) |
| `braille` (`2x4`) | `2 × 4` | Unicode Braille (`U+2800`–`U+28FF`) | 2×4 dots; keeps text drawn via `bg_draw_text` strictly as foreground Braille dots rather than solid blocks |
| `ascii` | `2 × 4` | Printable 7-bit ASCII (`0x20`–`0x7E`) | Pure 1-byte ASCII shape matching; requires no Unicode font support |

#### Terminal Environment Variables

- **`BITGFX_MODE`**: Initial terminal render mode (see table above). When set to `gfx`, `kitty`, `iterm2`, or `sixel` on an unsupported terminal, `bg_init()` safely falls back to `3x4` (if `~/.termux/font.ttf` exists on Android) or `quadrant`.
- **`BITGFX_GFX_DEBUG=1`**: Logs raw escaped terminal probe responses, capability bits (`caps=0x...`), and SGR-Pixels `1016` verification status to `stderr` for troubleshooting terminal/multiplexer quirks.

---

## API Reference

### Lifecycle

```c
int         bg_init(int width, int height, const char *title);
void        bg_terminate(void);
int         bg_get_width(void);
int         bg_get_height(void);
int         bg_set_mode(const char *mode);
const char *bg_get_mode(void);
```

`bg_init` opens the window (or enters the alternate screen buffer on Termux/`-DBITGFX_TERMINAL`) and allocates the pixel buffer. Passing `0, 0` on Termux/`-DBITGFX_TERMINAL` auto-sizes the framebuffer to `(cols * cell_w) × ((ws_row - 1) * cell_h)` (keeping one bottom row free to prevent terminal scrolling) and dynamically resizes on `SIGWINCH` or `bg_set_mode()`. Returns `1` on success, `0` on failure.

`bg_get_width` and `bg_get_height` return the current framebuffer dimensions in pixels.

`bg_set_mode` switches the active terminal renderer at runtime (accepting any mode or alias from `BITGFX_MODE`) and resizes/invalidates buffers cleanly; returns `1` on success, or `0` if the mode name is unknown or a requested graphics protocol (`gfx`, `kitty`, `iterm2`, `sixel`) is not supported by the terminal. `bg_get_mode` returns the active mode name (including `"kitty"`, `"iterm2"`, or `"sixel"` when in graphics mode, `"x11"` on Linux, and `"cocoa"` on macOS). Call `bg_terminate` to release all resources and restore terminal state.

---

### Event Loop

```c
void bg_poll_events(void);
int  bg_should_close(void);
```

Call `bg_poll_events` once per frame to process window and input events. `bg_should_close` returns `1` when the user has closed the window.

---

### Rendering

```c
void bg_swap_buffers(void);
void bg_clear(uint8_t r, uint8_t g, uint8_t b);
```

`bg_clear` fills the entire pixel buffer with the given RGB colour. `bg_swap_buffers` pushes the buffer to the screen — call this once at the end of each frame.

---

### Drawing

```c
void bg_set_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b);
void bg_draw_line(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b);
void bg_fill_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b);
void bg_draw_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b);
```

All coordinates are in screen pixels with the origin at the top-left. Out-of-bounds pixels are silently clipped. `bg_draw_line` uses Bresenham's algorithm. `bg_draw_rect` draws an outline; `bg_fill_rect` draws a solid rectangle.

---

### Text

```c
void bg_draw_text(int x, int y, const char *text, uint8_t r, uint8_t g, uint8_t b);
```

Renders a null-terminated string using the built-in 8×8 bitmap font. Each character occupies 9 pixels horizontally (8px glyph + 1px gap). Newlines (`\n`) are supported. Unknown characters are rendered as `?`.

The font data is exposed as a public array for direct use:

```c
extern const uint8_t bg_font8x8[95][8]; // indexed by (char - 32)
```

---

### Mouse Input

```c
void bg_get_mouse_pos(int *x, int *y);
int  bg_is_mouse_down(int button);
```

`bg_get_mouse_pos` writes the current cursor position into the provided pointers (either may be `NULL`). `bg_is_mouse_down` returns `1` while the button is held. Button indices: `0` = left, `1` = right, `2` = middle.

In terminal mode, `bitgfx.h` probes **SGR-Pixels Mouse Mode (`1016`)** via `DECRQM` (`\x1b[?1016$p`). When supported, clicks and drags map with pixel precision across both Sixel/graphics frames and sub-cell character modes; otherwise it falls back cleanly to SGR cell coordinates (`1006`), projecting Sixel clicks through the terminal's reported pixel dimensions (`TIOCGWINSZ` / `CSI 14 t`).

---

### Keyboard Input

```c
uint32_t bg_next_key(void);
int      bg_is_key_down(int keycode);
```

`bg_next_key` dequeues one key event per call from an internal 64-slot ring buffer, returning `BG_KEY_NONE` (0) when empty. Printable ASCII characters are returned as their character value (32–126). Special keys use the constants below.

`bg_is_key_down` polls the current physical state of a key by keycode (platform-specific; uses X11 KeySyms on Linux).

#### Key constants

| Constant | Value |
|---|---|
| `BG_KEY_NONE` | `0` |
| `BG_KEY_BACKSPACE` | `8` |
| `BG_KEY_TAB` | `9` |
| `BG_KEY_ENTER` | `13` |
| `BG_KEY_ESCAPE` | `27` |
| `BG_KEY_LEFT` | `0x10001` |
| `BG_KEY_RIGHT` | `0x10002` |
| `BG_KEY_UP` | `0x10003` |
| `BG_KEY_DOWN` | `0x10004` |
| `BG_KEY_DELETE` | `0x10005` |
| `BG_KEY_HOME` | `0x10006` |
| `BG_KEY_END` | `0x10007` |

---

### UI Widgets

#### Button

```c
int bg_draw_button(int x, int y, int w, int h, const char *label);
```

Draws a button with a centred label. Returns `1` on the frame the left mouse button transitions from up to down inside the button area (rising-edge click), while showing pressed styling while held. Handles hover highlight automatically.

```c
if (bg_draw_button(100, 200, 120, 30, "Click Me")) {
    // do something
}
```

#### Text Input Box

```c
#define BG_TEXTBOX_MAX 255

typedef struct {
    char     buf[BG_TEXTBOX_MAX + 1];
    int      len;
    int      focused;
    uint32_t cursor_timer;
} BgTextbox;

int bg_draw_textbox(int x, int y, int w, int h, BgTextbox *tb);
```

An immediate-mode text input box. The caller owns and zero-initialises the `BgTextbox` struct (e.g. `static BgTextbox tb;`). The box gains focus on click and loses it on Escape or clicking elsewhere. While focused, typed characters are appended to `tb.buf` and Backspace removes the last character. Long text scrolls to keep the cursor visible. Returns `1` on the frame Enter is pressed while the box is focused.

```c
static BgTextbox name_input;

// In your frame loop:
if (bg_draw_textbox(10, 50, 300, 24, &name_input)) {
    printf("Submitted: %s\n", name_input.buf);
}
```

---

## Full Example

```c
#define BITGFX_IMPLEMENTATION
#include "bitgfx.h"

int main(void) {
    bg_init(800, 600, "bitgfx demo");

    static BgTextbox tb;
    char last_input[BG_TEXTBOX_MAX + 1] = {0};
    int  counter = 0;

    while (!bg_should_close()) {
        bg_poll_events();
        bg_clear(20, 20, 30);

        // Handle key events
        uint32_t k;
        while ((k = bg_next_key()) != BG_KEY_NONE) {
            if (k == BG_KEY_ESCAPE) break;
        }

        // Draw some primitives
        bg_fill_rect(50, 50, 200, 100, 60, 80, 140);
        bg_draw_rect(50, 50, 200, 100, 160, 180, 255);
        bg_draw_line(0, 300, 800, 300, 80, 80, 100);

        // Text
        char info[64];
        int mx, my;
        bg_get_mouse_pos(&mx, &my);
        snprintf(info, sizeof(info), "Mouse: %d, %d", mx, my);
        bg_draw_text(10, 10, info, 200, 200, 200);

        // Button
        if (bg_draw_button(300, 200, 140, 32, "Count")) {
            counter++;
        }
        char cnt[32];
        snprintf(cnt, sizeof(cnt), "Count: %d", counter);
        bg_draw_text(300, 240, cnt, 255, 200, 100);

        // Text input
        bg_draw_text(10, 560, "Name:", 160, 160, 200);
        if (bg_draw_textbox(60, 556, 280, 22, &tb)) {
            snprintf(last_input, sizeof(last_input), "%s", tb.buf);
        }
        if (last_input[0]) {
            char greeting[BG_TEXTBOX_MAX + 16];
            snprintf(greeting, sizeof(greeting), "Hello, %s!", last_input);
            bg_draw_text(360, 560, greeting, 100, 220, 140);
        }

        bg_swap_buffers();
    }

    bg_terminate();
    return 0;
}
```

---

## Design Notes

**Pixel buffer layout.** The internal buffer is a flat `uint32_t` array, row-major, with the origin at the top-left. On Linux the format is `0x00RRGGBB`; on macOS it is `BGRX` (to match the `kCGBitmapByteOrder32Little` format expected by CoreGraphics). All drawing functions handle this transparently.

**macOS backend.** The macOS implementation uses no Objective-C source files and no `[]` message syntax. All Cocoa calls go through `objc_msgSend` cast to the appropriate function pointer type. A custom `NSView` subclass (`BITGFXView`) is registered at runtime via `objc_allocateClassPair`, and its `drawRect:` method calls `CGImageCreate` + `CGContextDrawImage` to blit the pixel buffer.

**Immediate-mode UI.** Widgets like `bg_draw_button` and `bg_draw_textbox` carry minimal internal coordination. `bg_draw_button` does a live hit-test each frame. Each `BgTextbox` instance is owned and zero-initialised by the caller, while `bitgfx.h` tracks the currently focused `BgTextbox *` so multiple textboxes on screen do not steal or drain each other's key events.

**Terminal rendering & graphics protocols.** Character-grid terminal modes pack each cell into a canonical 64-bit signature (`bg__prev_cells`) to skip unchanged cells, emit cursor jumps only across non-contiguous gaps, run-length cache 24-bit SGR colors, and bracket updates with DEC Mode 2026 (`\x1b[?2026h` / `\x1b[?2026l`). Graphics protocol mode verifies support before enabling, writes chunked `f=24` RGB APC payloads for Kitty, zero-dependency zlib-stored uncompressed PNGs for iTerm2 `OSC 1337`, and exact `<=256`-color or `6×6×6` Bayer-dithered RLE streams with `DECSDM` (`\x1b[?80h`) and viewport fitting for Sixel.

**Click-edge detection.** `bg__mouse_click` is set to `1` inside the `ButtonPress` event handler and cleared to `0` at the start of the next `bg_poll_events` call. This means any number of textboxes or widgets drawn in the same frame all see the same authoritative click event, avoiding the common bug where only the first widget drawn per frame responds to a click.

**Key queue.** A 64-slot ring buffer stores key events as they arrive. `bg_next_key` pops one event per call, making it easy to drain the queue in a loop without missing keystrokes on fast-typing frames. The queue silently drops events when full.

---

## License

MIT
