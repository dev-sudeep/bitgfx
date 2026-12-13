/*
 * gen_font_3x4.c - Standalone pure-C TrueType (.ttf) generator for bitgfx
 *
 * Generates a monospace SFNT/TrueType font containing:
 *   - .notdef (glyph 0)
 *   - Printable ASCII U+0020..U+007E vectorized from bitgfx's bg_font8x8
 *   - 4,096 3x4 sub-pixel tiles at Unicode PUA U+E000..U+EFFF
 *
 * Usage:
 *   cc tools/gen_font_3x4.c -O2 -o gen_font_3x4
 *   ./gen_font_3x4 [output.ttf] [--width W] [--height H]
 *
 * Default output: bitgfx_3x4.ttf (cell 600x1200, 1:2 aspect ratio)
 * On Termux:      ./gen_font_3x4 ~/.termux/font.ttf && termux-reload-settings
 *
 * LICENSE: MIT
 */

#define BITGFX_TERMINAL
#define BITGFX_IMPLEMENTATION
#include "../bitgfx.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* =========================================================================
 * Dynamic byte buffer + big-endian writers
 * ========================================================================= */
typedef struct {
    uint8_t *data;
    size_t   len;
    size_t   cap;
} Buf;

static void buf_init(Buf *b, size_t initial_cap) {
    b->data = (uint8_t *)malloc(initial_cap ? initial_cap : 256);
    b->len  = 0;
    b->cap  = b->data ? (initial_cap ? initial_cap : 256) : 0;
}

static void buf_free(Buf *b) {
    free(b->data);
    b->data = NULL;
    b->len  = 0;
    b->cap  = 0;
}

static void buf_reserve(Buf *b, size_t extra) {
    if (b->len + extra <= b->cap) return;
    size_t ncap = b->cap ? b->cap : 256;
    while (ncap < b->len + extra) ncap *= 2;
    uint8_t *nd = (uint8_t *)realloc(b->data, ncap);
    if (!nd) {
        fprintf(stderr, "gen_font_3x4: out of memory\n");
        exit(1);
    }
    b->data = nd;
    b->cap  = ncap;
}

static void put_u8(Buf *b, uint8_t v) {
    buf_reserve(b, 1);
    b->data[b->len++] = v;
}

static void put_u16(Buf *b, uint16_t v) {
    buf_reserve(b, 2);
    b->data[b->len++] = (uint8_t)(v >> 8);
    b->data[b->len++] = (uint8_t)(v & 0xFFu);
}

static void put_i16(Buf *b, int16_t v) {
    put_u16(b, (uint16_t)v);
}

static void put_u32(Buf *b, uint32_t v) {
    buf_reserve(b, 4);
    b->data[b->len++] = (uint8_t)(v >> 24);
    b->data[b->len++] = (uint8_t)((v >> 16) & 0xFFu);
    b->data[b->len++] = (uint8_t)((v >> 8) & 0xFFu);
    b->data[b->len++] = (uint8_t)(v & 0xFFu);
}

static void put_bytes(Buf *b, const void *src, size_t n) {
    buf_reserve(b, n);
    memcpy(b->data + b->len, src, n);
    b->len += n;
}

static void pad4(Buf *b) {
    while (b->len & 3u) put_u8(b, 0);
}

/* =========================================================================
 * Glyph geometry builder
 * ========================================================================= */
#define MAX_RECTS 64

typedef struct {
    int16_t x0, y0, x1, y1; /* x0 < x1, y0 < y1 */
    int     ccw;            /* 0 = clockwise (outer), 1 = counter-clockwise (hole) */
} RectContour;

typedef struct {
    int16_t  xMin, yMin, xMax, yMax;
    uint16_t num_contours;
    uint16_t num_points;
} GlyphMetrics;

static void write_simple_glyph(Buf *glyf, const RectContour *rects, int nrects, GlyphMetrics *gm) {
    if (nrects <= 0) {
        gm->xMin = 0; gm->yMin = 0; gm->xMax = 0; gm->yMax = 0;
        gm->num_contours = 0;
        gm->num_points   = 0;
        return;
    }

    int16_t xMin = rects[0].x0, yMin = rects[0].y0;
    int16_t xMax = rects[0].x1, yMax = rects[0].y1;
    for (int i = 1; i < nrects; i++) {
        if (rects[i].x0 < xMin) xMin = rects[i].x0;
        if (rects[i].y0 < yMin) yMin = rects[i].y0;
        if (rects[i].x1 > xMax) xMax = rects[i].x1;
        if (rects[i].y1 > yMax) yMax = rects[i].y1;
    }

    uint16_t npts = (uint16_t)(nrects * 4);
    gm->xMin = xMin; gm->yMin = yMin; gm->xMax = xMax; gm->yMax = yMax;
    gm->num_contours = (uint16_t)nrects;
    gm->num_points   = npts;

    put_i16(glyf, (int16_t)nrects);
    put_i16(glyf, xMin);
    put_i16(glyf, yMin);
    put_i16(glyf, xMax);
    put_i16(glyf, yMax);

    for (int i = 0; i < nrects; i++) {
        put_u16(glyf, (uint16_t)(i * 4 + 3));
    }
    put_u16(glyf, 0); /* instructionLength */

    /* All points are on-curve (0x01) with explicit 16-bit deltas */
    for (uint16_t i = 0; i < npts; i++) {
        put_u8(glyf, 0x01);
    }

    int16_t xs[MAX_RECTS * 4];
    int16_t ys[MAX_RECTS * 4];
    for (int i = 0; i < nrects; i++) {
        int base = i * 4;
        if (!rects[i].ccw) {
            /* Clockwise in Y-up TrueType coords: BL -> TL -> TR -> BR */
            xs[base + 0] = rects[i].x0; ys[base + 0] = rects[i].y0;
            xs[base + 1] = rects[i].x0; ys[base + 1] = rects[i].y1;
            xs[base + 2] = rects[i].x1; ys[base + 2] = rects[i].y1;
            xs[base + 3] = rects[i].x1; ys[base + 3] = rects[i].y0;
        } else {
            /* Counter-clockwise hole: BL -> BR -> TR -> TL */
            xs[base + 0] = rects[i].x0; ys[base + 0] = rects[i].y0;
            xs[base + 1] = rects[i].x1; ys[base + 1] = rects[i].y0;
            xs[base + 2] = rects[i].x1; ys[base + 2] = rects[i].y1;
            xs[base + 3] = rects[i].x0; ys[base + 3] = rects[i].y1;
        }
    }

    int16_t prev_x = 0;
    for (uint16_t i = 0; i < npts; i++) {
        put_i16(glyf, (int16_t)(xs[i] - prev_x));
        prev_x = xs[i];
    }

    int16_t prev_y = 0;
    for (uint16_t i = 0; i < npts; i++) {
        put_i16(glyf, (int16_t)(ys[i] - prev_y));
        prev_y = ys[i];
    }

    pad4(glyf);
}

static int build_bitmap_rects(
    const uint8_t *rows, int nrows, int ncols,
    int16_t x_origin, int16_t y_top, int16_t px_w, int16_t px_h,
    RectContour *out_rects) {
    int n = 0;
    int r = 0;
    while (r < nrows) {
        uint8_t row_bits = rows[r];
        if (row_bits == 0) {
            r++;
            continue;
        }
        int r_end = r + 1;
        while (r_end < nrows && rows[r_end] == row_bits) {
            r_end++;
        }

        int16_t y1 = (int16_t)(y_top - r * px_h);
        int16_t y0 = (int16_t)(y_top - r_end * px_h);

        int c = 0;
        while (c < ncols) {
            if (((row_bits >> c) & 1u) == 0) {
                c++;
                continue;
            }
            int c_end = c + 1;
            while (c_end < ncols && ((row_bits >> c_end) & 1u)) {
                c_end++;
            }
            if (n < MAX_RECTS) {
                out_rects[n].x0  = (int16_t)(x_origin + c * px_w);
                out_rects[n].x1  = (int16_t)(x_origin + c_end * px_w);
                out_rects[n].y0  = y0;
                out_rects[n].y1  = y1;
                out_rects[n].ccw = 0;
                n++;
            }
            c = c_end;
        }
        r = r_end;
    }
    return n;
}

/* =========================================================================
 * SFNT Table Checksum & Assembly
 * ========================================================================= */
static uint32_t calc_checksum(const uint8_t *data, size_t len) {
    uint32_t sum = 0;
    for (size_t i = 0; i < len; i += 4) {
        uint32_t w = 0;
        for (size_t j = 0; j < 4; j++) {
            w = (w << 8) | ((i + j < len) ? (uint32_t)data[i + j] : 0u);
        }
        sum += w;
    }
    return sum;
}

typedef struct {
    char tag[4];
    Buf  buf;
    uint32_t offset;
    uint32_t length;
    uint32_t checksum;
} Table;

static void write_be32_at(uint8_t *dst, uint32_t v) {
    dst[0] = (uint8_t)(v >> 24);
    dst[1] = (uint8_t)((v >> 16) & 0xFFu);
    dst[2] = (uint8_t)((v >> 8) & 0xFFu);
    dst[3] = (uint8_t)(v & 0xFFu);
}

static void usage(const char *prog) {
    fprintf(stderr,
            "Usage: %s [output.ttf] [--width W] [--height H]\n"
            "  W must be a positive multiple of 3 (default: 600)\n"
            "  H must be a positive multiple of 4 (default: 1200)\n",
            prog);
}

int main(int argc, char **argv) {
    const char *out_path = "bitgfx_3x4.ttf";
    int cell_w = 600;
    int cell_h = 1200;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
            cell_w = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
            cell_h = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else if (argv[i][0] != '-') {
            out_path = argv[i];
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    if (cell_w < 30 || (cell_w % 3) != 0 || cell_h < 40 || (cell_h % 4) != 0 || cell_h > 16384) {
        fprintf(stderr, "Error: width (%d) must be >=30 and divisible by 3; "
                        "height (%d) must be 40..16384 and divisible by 4.\n",
                cell_w, cell_h);
        return 1;
    }

    const int16_t adv_w     = (int16_t)cell_w;
    const int16_t units_em  = (int16_t)cell_h;
    const int16_t ascender  = (int16_t)(cell_h - (cell_h / 5));
    const int16_t descender = (int16_t)(ascender - cell_h);
    const int16_t col_w     = (int16_t)(cell_w / 3);
    const int16_t row_h     = (int16_t)(cell_h / 4);

    enum { NUM_GLYPHS = 1 + 95 + 4096 }; /* .notdef + ASCII 32..126 + PUA E000..EFFF */

    GlyphMetrics *metrics = (GlyphMetrics *)calloc(NUM_GLYPHS, sizeof(GlyphMetrics));
    uint32_t     *loca_off = (uint32_t *)calloc(NUM_GLYPHS + 1, sizeof(uint32_t));
    if (!metrics || !loca_off) {
        fprintf(stderr, "gen_font_3x4: allocation failed\n");
        return 1;
    }

    /* Alphabetically sorted SFNT tables */
    enum {
        T_OS2 = 0, T_CMAP, T_GLYF, T_HEAD, T_HHEA,
        T_HMTX, T_LOCA, T_MAXP, T_NAME, T_POST,
        NUM_TABLES
    };
    const char *tags[NUM_TABLES] = {
        "OS/2", "cmap", "glyf", "head", "hhea",
        "hmtx", "loca", "maxp", "name", "post"
    };
    Table tables[NUM_TABLES];
    for (int t = 0; t < NUM_TABLES; t++) {
        memcpy(tables[t].tag, tags[t], 4);
        buf_init(&tables[t].buf, t == T_GLYF ? 262144 : 1024);
    }

    /* ---------------------------------------------------------------------
     * 1. Build glyf + track metrics
     * --------------------------------------------------------------------- */
    Buf *glyf = &tables[T_GLYF].buf;
    int16_t font_xMin = 32767, font_yMin = 32767;
    int16_t font_xMax = -32768, font_yMax = -32768;
    int16_t min_lsb = 32767, min_rsb = 32767, max_extent = -32768;
    uint16_t max_points = 0, max_contours = 0;

    /* Glyph 0: .notdef (hollow rectangle) */
    {
        int16_t bx0 = (int16_t)(cell_w / 10);
        int16_t bx1 = (int16_t)(cell_w - bx0);
        int16_t by0 = 0;
        int16_t by1 = (int16_t)((ascender * 4) / 5);
        int16_t thk = (int16_t)(cell_w / 12);
        if (thk < 10) thk = 10;
        RectContour rc[2] = {
            { bx0, by0, bx1, by1, 0 },
            { (int16_t)(bx0 + thk), (int16_t)(by0 + thk),
              (int16_t)(bx1 - thk), (int16_t)(by1 - thk), 1 }
        };
        loca_off[0] = (uint32_t)glyf->len;
        write_simple_glyph(glyf, rc, 2, &metrics[0]);
    }

    /* Glyphs 1..95: Printable ASCII 0x20..0x7E from bg_font8x8 */
    {
        int16_t px_w = (int16_t)((cell_w * 5) / 48);
        if (px_w < 1) px_w = 1;
        int16_t x_org = (int16_t)((cell_w - 8 * px_w) / 2);
        int16_t px_h  = (int16_t)((cell_h * 3) / 32);
        if (px_h < 1) px_h = 1;
        int16_t y_top = (int16_t)(7 * px_h);
        if (y_top > ascender) y_top = ascender;

        for (int g = 0; g < 95; g++) {
            int gid = 1 + g;
            RectContour rects[MAX_RECTS];
            int nr = build_bitmap_rects(bg_font8x8[g], 8, 8, x_org, y_top, px_w, px_h, rects);
            loca_off[gid] = (uint32_t)glyf->len;
            write_simple_glyph(glyf, rects, nr, &metrics[gid]);
        }
    }

    /* Glyphs 96..4191: PUA U+E000..U+EFFF 3x4 sub-pixels */
    for (uint32_t mask = 0; mask < 4096; mask++) {
        int gid = 96 + (int)mask;
        uint8_t rows[4] = {
            (uint8_t)((mask >> 0) & 0x7u),
            (uint8_t)((mask >> 3) & 0x7u),
            (uint8_t)((mask >> 6) & 0x7u),
            (uint8_t)((mask >> 9) & 0x7u)
        };
        RectContour rects[MAX_RECTS];
        int nr = build_bitmap_rects(rows, 4, 3, 0, ascender, col_w, row_h, rects);
        loca_off[gid] = (uint32_t)glyf->len;
        write_simple_glyph(glyf, rects, nr, &metrics[gid]);
    }
    loca_off[NUM_GLYPHS] = (uint32_t)glyf->len;

    for (int gid = 0; gid < NUM_GLYPHS; gid++) {
        GlyphMetrics *gm = &metrics[gid];
        if (gm->num_points > max_points)     max_points   = gm->num_points;
        if (gm->num_contours > max_contours) max_contours = gm->num_contours;
        if (gm->num_contours > 0) {
            if (gm->xMin < font_xMin) font_xMin = gm->xMin;
            if (gm->yMin < font_yMin) font_yMin = gm->yMin;
            if (gm->xMax > font_xMax) font_xMax = gm->xMax;
            if (gm->yMax > font_yMax) font_yMax = gm->yMax;
            if (gm->xMin < min_lsb)   min_lsb   = gm->xMin;
            int16_t rsb = (int16_t)(adv_w - gm->xMax);
            if (rsb < min_rsb)        min_rsb   = rsb;
            if (gm->xMax > max_extent) max_extent = gm->xMax;
        }
    }
    if (font_xMin > font_xMax) { font_xMin = font_yMin = font_xMax = font_yMax = 0; }
    if (min_lsb == 32767) min_lsb = 0;
    if (min_rsb == 32767) min_rsb = 0;
    if (max_extent == -32768) max_extent = 0;

    /* ---------------------------------------------------------------------
     * 2. loca (32-bit offsets)
     * --------------------------------------------------------------------- */
    for (int i = 0; i <= NUM_GLYPHS; i++) {
        put_u32(&tables[T_LOCA].buf, loca_off[i]);
    }

    /* ---------------------------------------------------------------------
     * 3. hmtx
     * --------------------------------------------------------------------- */
    for (int gid = 0; gid < NUM_GLYPHS; gid++) {
        put_u16(&tables[T_HMTX].buf, (uint16_t)adv_w);
        put_i16(&tables[T_HMTX].buf, metrics[gid].num_contours > 0 ? metrics[gid].xMin : 0);
    }

    /* ---------------------------------------------------------------------
     * 4. head (checkSumAdjustment=0 initially)
     * --------------------------------------------------------------------- */
    {
        Buf *b = &tables[T_HEAD].buf;
        put_u16(b, 1); put_u16(b, 0);          /* major/minorVersion */
        put_u32(b, 0x00010000u);               /* fontRevision 1.0 */
        put_u32(b, 0);                         /* checkSumAdjustment (patched later) */
        put_u32(b, 0x5F0F3CF5u);               /* magicNumber */
        put_u16(b, 0x000Bu);                   /* flags: baseline y=0, lsb x=0, int ppem */
        put_u16(b, (uint16_t)units_em);        /* unitsPerEm */
        put_u32(b, 0); put_u32(b, 0);          /* created */
        put_u32(b, 0); put_u32(b, 0);          /* modified */
        put_i16(b, font_xMin);
        put_i16(b, font_yMin);
        put_i16(b, font_xMax);
        put_i16(b, font_yMax);
        put_u16(b, 0);                         /* macStyle */
        put_u16(b, 8);                         /* lowestRecPPEM */
        put_i16(b, 2);                         /* fontDirectionHint */
        put_i16(b, 1);                         /* indexToLocFormat = 1 (long 32-bit) */
        put_i16(b, 0);                         /* glyphDataFormat */
    }

    /* ---------------------------------------------------------------------
     * 5. hhea
     * --------------------------------------------------------------------- */
    {
        Buf *b = &tables[T_HHEA].buf;
        put_u16(b, 1); put_u16(b, 0);          /* major/minorVersion */
        put_i16(b, ascender);
        put_i16(b, descender);
        put_i16(b, 0);                         /* lineGap */
        put_u16(b, (uint16_t)adv_w);           /* advanceWidthMax */
        put_i16(b, min_lsb);
        put_i16(b, min_rsb);
        put_i16(b, max_extent);
        put_i16(b, 1);                         /* caretSlopeRise */
        put_i16(b, 0);                         /* caretSlopeRun */
        put_i16(b, 0);                         /* caretOffset */
        put_i16(b, 0); put_i16(b, 0); put_i16(b, 0); put_i16(b, 0); /* reserved */
        put_i16(b, 0);                         /* metricDataFormat */
        put_u16(b, (uint16_t)NUM_GLYPHS);      /* numberOfHMetrics */
    }

    /* ---------------------------------------------------------------------
     * 6. maxp (v1.0)
     * --------------------------------------------------------------------- */
    {
        Buf *b = &tables[T_MAXP].buf;
        put_u32(b, 0x00010000u);               /* version 1.0 */
        put_u16(b, (uint16_t)NUM_GLYPHS);
        put_u16(b, max_points);
        put_u16(b, max_contours);
        put_u16(b, 0); put_u16(b, 0);          /* composite points/contours */
        put_u16(b, 1);                         /* maxZones */
        put_u16(b, 0); put_u16(b, 0); put_u16(b, 0); /* twilight/storage/fdefs */
        put_u16(b, 0); put_u16(b, 0); put_u16(b, 0); /* idefs/stack/instructions */
        put_u16(b, 0); put_u16(b, 0);          /* componentElements/depth */
    }

    /* ---------------------------------------------------------------------
     * 7. OS/2 (v4)
     * --------------------------------------------------------------------- */
    {
        Buf *b = &tables[T_OS2].buf;
        put_u16(b, 4);                         /* version */
        put_i16(b, adv_w);                     /* xAvgCharWidth */
        put_u16(b, 400);                       /* usWeightClass (Normal) */
        put_u16(b, 5);                         /* usWidthClass (Medium) */
        put_u16(b, 0);                         /* fsType */
        put_i16(b, (int16_t)(units_em / 2));   /* ySubscriptXSize */
        put_i16(b, (int16_t)(units_em / 2));   /* ySubscriptYSize */
        put_i16(b, 0);                         /* ySubscriptXOffset */
        put_i16(b, (int16_t)(units_em / 10));  /* ySubscriptYOffset */
        put_i16(b, (int16_t)(units_em / 2));   /* ySuperscriptXSize */
        put_i16(b, (int16_t)(units_em / 2));   /* ySuperscriptYSize */
        put_i16(b, 0);                         /* ySuperscriptXOffset */
        put_i16(b, (int16_t)(units_em / 3));   /* ySuperscriptYOffset */
        put_i16(b, (int16_t)(units_em / 20));  /* yStrikeoutSize */
        put_i16(b, (int16_t)(units_em / 4));   /* yStrikeoutPosition */
        put_i16(b, 0);                         /* sFamilyClass */
        {
            const uint8_t panose[10] = {2, 11, 5, 9, 0, 0, 0, 0, 0, 0}; /* monospace */
            put_bytes(b, panose, 10);
        }
        put_u32(b, 0x00000001u);               /* ulUnicodeRange1: Basic Latin */
        put_u32(b, 0x10000000u);               /* ulUnicodeRange2: bit 60 PUA */
        put_u32(b, 0);
        put_u32(b, 0);
        put_bytes(b, "BGFX", 4);               /* achVendID */
        put_u16(b, 0x00C0u);                   /* fsSelection: REGULAR | USE_TYPO_METRICS */
        put_u16(b, 0x0020u);                   /* usFirstCharIndex */
        put_u16(b, 0xEFFFu);                   /* usLastCharIndex */
        put_i16(b, ascender);                  /* sTypoAscender */
        put_i16(b, descender);                 /* sTypoDescender */
        put_i16(b, 0);                         /* sTypoLineGap */
        put_u16(b, (uint16_t)ascender);        /* usWinAscent */
        put_u16(b, (uint16_t)(-descender));    /* usWinDescent */
        put_u32(b, 0x00000001u);               /* ulCodePageRange1: Latin 1 */
        put_u32(b, 0);                         /* ulCodePageRange2 */
        put_i16(b, (int16_t)((ascender * 5) / 8)); /* sxHeight */
        put_i16(b, (int16_t)((ascender * 7) / 8)); /* sCapHeight */
        put_u16(b, 0);                         /* usDefaultChar */
        put_u16(b, 0x0020u);                   /* usBreakChar */
        put_u16(b, 0);                         /* usMaxContext */
    }

    /* ---------------------------------------------------------------------
     * 8. cmap (Format 4 shared by Platform 0/3 and Platform 3/1)
     * --------------------------------------------------------------------- */
    {
        Buf *b = &tables[T_CMAP].buf;
        put_u16(b, 0);   /* version */
        put_u16(b, 2);   /* numTables */

        /* Encoding records */
        put_u16(b, 0); put_u16(b, 3); put_u32(b, 20); /* Unicode BMP */
        put_u16(b, 3); put_u16(b, 1); put_u32(b, 20); /* Windows Unicode BMP */

        /* Format 4 subtable: 3 segments (0020-007E, E000-EFFF, FFFF-FFFF) */
        const uint16_t seg_count = 3;
        put_u16(b, 4);                         /* format */
        put_u16(b, (uint16_t)(16 + 8 * seg_count)); /* length = 40 */
        put_u16(b, 0);                         /* language */
        put_u16(b, (uint16_t)(seg_count * 2)); /* segCountX2 = 6 */
        put_u16(b, 4);                         /* searchRange */
        put_u16(b, 1);                         /* entrySelector */
        put_u16(b, 2);                         /* rangeShift */

        /* endCode */
        put_u16(b, 0x007Eu);
        put_u16(b, 0xEFFFu);
        put_u16(b, 0xFFFFu);
        put_u16(b, 0); /* reservedPad */

        /* startCode */
        put_u16(b, 0x0020u);
        put_u16(b, 0xE000u);
        put_u16(b, 0xFFFFu);

        /* idDelta */
        put_u16(b, (uint16_t)(1 - 0x0020));
        put_u16(b, (uint16_t)(96 - 0xE000));
        put_u16(b, 1);

        /* idRangeOffset */
        put_u16(b, 0);
        put_u16(b, 0);
        put_u16(b, 0);
    }

    /* ---------------------------------------------------------------------
     * 9. name
     * --------------------------------------------------------------------- */
    {
        static const struct { uint16_t id; const char *str; } names[6] = {
            { 1, "bitgfx 3x4" },
            { 2, "Regular" },
            { 3, "bitgfx 3x4 Regular 1.0" },
            { 4, "bitgfx 3x4 Regular" },
            { 5, "Version 1.0" },
            { 6, "bitgfx3x4-Regular" }
        };
        Buf *b = &tables[T_NAME].buf;
        put_u16(b, 0); /* format */
        put_u16(b, 6); /* count */
        put_u16(b, 6 + 6 * 12); /* stringOffset */

        uint16_t str_off = 0;
        for (int i = 0; i < 6; i++) {
            uint16_t slen = (uint16_t)(strlen(names[i].str) * 2);
            put_u16(b, 3);      /* platformID: Windows */
            put_u16(b, 1);      /* encodingID: Unicode BMP */
            put_u16(b, 0x0409); /* languageID: en-US */
            put_u16(b, names[i].id);
            put_u16(b, slen);
            put_u16(b, str_off);
            str_off = (uint16_t)(str_off + slen);
        }
        for (int i = 0; i < 6; i++) {
            for (const char *p = names[i].str; *p; p++) {
                put_u8(b, 0);
                put_u8(b, (uint8_t)*p);
            }
        }
    }

    /* ---------------------------------------------------------------------
     * 10. post (v3.0, monospace flag)
     * --------------------------------------------------------------------- */
    {
        Buf *b = &tables[T_POST].buf;
        put_u32(b, 0x00030000u); /* format 3.0 */
        put_u32(b, 0);           /* italicAngle */
        put_i16(b, (int16_t)(-units_em / 12)); /* underlinePosition */
        put_i16(b, (int16_t)(units_em / 24));  /* underlineThickness */
        put_u32(b, 1);           /* isFixedPitch = 1 */
        put_u32(b, 0); put_u32(b, 0);
        put_u32(b, 0); put_u32(b, 0);
    }

    /* ---------------------------------------------------------------------
     * Assemble SFNT container & compute checksums
     * --------------------------------------------------------------------- */
    uint32_t data_offset = 12u + NUM_TABLES * 16u;
    uint32_t head_offset = 0;
    for (int t = 0; t < NUM_TABLES; t++) {
        uint32_t unpadded_len = (uint32_t)tables[t].buf.len;
        pad4(&tables[t].buf);
        tables[t].offset   = data_offset;
        tables[t].length   = unpadded_len;
        tables[t].checksum = calc_checksum(tables[t].buf.data, unpadded_len);
        if (t == T_HEAD) head_offset = data_offset;
        data_offset += (uint32_t)tables[t].buf.len;
    }

    Buf out;
    buf_init(&out, data_offset + 16);

    /* Offset Table: numTables = 10 -> maxPow2 = 8, searchRange = 128, entrySelector = 3, rangeShift = 32 */
    put_u32(&out, 0x00010000u);
    put_u16(&out, NUM_TABLES);
    put_u16(&out, 128);
    put_u16(&out, 3);
    put_u16(&out, 32);

    /* Table directory */
    for (int t = 0; t < NUM_TABLES; t++) {
        put_bytes(&out, tables[t].tag, 4);
        put_u32(&out, tables[t].checksum);
        put_u32(&out, tables[t].offset);
        put_u32(&out, tables[t].length);
    }

    for (int t = 0; t < NUM_TABLES; t++) {
        put_bytes(&out, tables[t].buf.data, tables[t].buf.len);
    }

    /* Patch head.checkSumAdjustment = 0xB1B0AFBA - whole_font_checksum */
    uint32_t whole_sum = calc_checksum(out.data, out.len);
    uint32_t adj = 0xB1B0AFBAu - whole_sum;
    write_be32_at(out.data + head_offset + 8u, adj);

    FILE *fp = fopen(out_path, "wb");
    if (!fp) {
        perror(out_path);
        return 1;
    }
    if (fwrite(out.data, 1, out.len, fp) != out.len) {
        fprintf(stderr, "Error writing %s\n", out_path);
        fclose(fp);
        return 1;
    }
    fclose(fp);

    printf("Generated %s (%zu bytes, %d glyphs, cell %dx%d, asc=%d, desc=%d)\n",
           out_path, out.len, NUM_GLYPHS, cell_w, cell_h, ascender, descender);

    buf_free(&out);
    for (int t = 0; t < NUM_TABLES; t++) buf_free(&tables[t].buf);
    free(metrics);
    free(loca_off);
    return 0;
}
