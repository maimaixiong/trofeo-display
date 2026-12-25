#include "dashboard.h"
#include "display.h"
#include "profile.h"
#include "cjk_font.h"

/* Precomputed BT.601 packed VYUY words: byte0=V, byte1=Y, byte2=U, byte3=Y (LE u32). */
#define VYUY_WORD(y, u, v) \
    ((uint32_t)(v) | ((uint32_t)(y) << 8) | ((uint32_t)(u) << 16) | ((uint32_t)(y) << 24))

/* Dark slate dashboard palette (identical constants in host/trofeo/dashboard_ref.py). */
#define COL_BG         VYUY_WORD(26u, 136u, 121u)  /* #141B27 */
#define COL_CARD       VYUY_WORD(44u, 141u, 118u)  /* #202D44 */
#define COL_BORDER     VYUY_WORD(66u, 144u, 116u)  /* #354866 */
#define COL_TRACK      VYUY_WORD(56u, 140u, 118u)  /* #2B3B55 */
#define COL_TEXT       VYUY_WORD(223u, 138u, 121u) /* #D4E2F5 */
#define COL_MUTED      VYUY_WORD(142u, 138u, 122u) /* #8293AB */

/* Gauge layout palette (darker cards, bright accent arcs). */
#define G_BG           VYUY_WORD(10u, 132u, 125u)
#define G_CARD         VYUY_WORD(18u, 136u, 123u)
#define G_BORDER       VYUY_WORD(57u, 144u, 117u)
#define G_FACE         VYUY_WORD(19u, 138u, 122u)
#define G_TRACK        VYUY_WORD(42u, 143u, 118u)
#define G_TEXT         VYUY_WORD(239u, 135u, 123u)
#define G_MUTED        VYUY_WORD(160u, 146u, 116u)
#define G_RED          VYUY_WORD(118u, 100u, 226u)
#define G_NEEDLE       VYUY_WORD(246u, 133u, 125u)
#define G_PILL         VYUY_WORD(7u, 132u, 126u)

/* Status lamps: muted, ok (green), warn (amber), crit (red). */
static const uint32_t g_status_colors[4] = {
    VYUY_WORD(110u, 134u, 124u), /* 0: muted */
    VYUY_WORD(168u, 108u, 76u),  /* 1: ok green */
    VYUY_WORD(189u, 62u, 165u),  /* 2: warn amber */
    VYUY_WORD(118u, 104u, 212u), /* 3: crit red */
};

/* Card accents: cyan, emerald, amber, coral, sky, violet. */
static const uint32_t g_accent_colors[6] = {
    VYUY_WORD(185u, 136u, 85u),  /* 0: cyan */
    VYUY_WORD(176u, 112u, 84u),  /* 1: emerald */
    VYUY_WORD(192u, 68u, 158u),  /* 2: amber */
    VYUY_WORD(138u, 104u, 192u), /* 3: coral */
    VYUY_WORD(156u, 166u, 96u),  /* 4: sky */
    VYUY_WORD(132u, 168u, 156u), /* 5: violet */
};

/* Gauge accents: cyan, emerald, amber, coral, sky, violet. */
static const uint32_t g_gauge_accents[6] = {
    VYUY_WORD(156u, 184u, 57u),
    VYUY_WORD(169u, 116u, 60u),
    VYUY_WORD(183u, 58u, 180u),
    VYUY_WORD(147u, 81u, 205u),
    VYUY_WORD(185u, 167u, 89u),
    VYUY_WORD(150u, 187u, 142u),
};

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
} card_box_t;

static const card_box_t g_layout_4card[DASH_MAX_CARDS] = {
    { 16u, 18u, 460u, 426u },
    { 492u, 18u, 460u, 426u },
    { 968u, 18u, 460u, 426u },
    { 1444u, 18u, 460u, 426u },
};

static const card_box_t g_layout_2wide2[DASH_MAX_CARDS] = {
    { 16u, 18u, 620u, 426u },
    { 652u, 18u, 620u, 426u },
    { 1288u, 18u, 296u, 426u },
    { 1600u, 18u, 296u, 426u },
};

static const card_box_t g_layout_gauge[DASH_MAX_CARDS] = {
    { 16u, 18u, 340u, 426u },
    { 372u, 18u, 580u, 426u },
    { 968u, 18u, 580u, 426u },
    { 1564u, 18u, 340u, 426u },
};

typedef struct {
    uint16_t min_value;
    uint16_t max_value;
    uint16_t major[5];
    uint8_t major_count;
    uint8_t minor_count;
    uint16_t red_lo;
    uint16_t red_hi;
    uint8_t has_red;
} gauge_cfg_t;

/* Widget order for layout 3: coolant, RPM, speed, battery. */
static const gauge_cfg_t g_gauge_cfg[DASH_MAX_CARDS] = {
    { 40u, 130u, { 40u, 60u, 80u, 100u, 120u }, 5u, 18u, 110u, 130u, 1u },
    { 0u, 8000u, { 0u, 2000u, 4000u, 6000u, 8000u }, 5u, 16u, 6500u, 8000u, 1u },
    { 0u, 180u, { 0u, 45u, 90u, 135u, 180u }, 5u, 12u, 0u, 0u, 0u },
    { 10u, 16u, { 10u, 12u, 14u, 16u }, 4u, 12u, 10u, 12u, 1u },
};

static const char *const g_gauge_units[DASH_MAX_CARDS] = { "C", "RPM", "KM/H", "V" };

typedef struct {
    char title[16];
    char value[24];
    uint16_t progress_pm;
    uint8_t status;
    uint8_t accent;
    uint16_t samples[DASH_CHART_SAMPLES];
    uint8_t sample_head;
    uint8_t sample_count;
} dash_card_t;

static uint32_t g_layout = DASH_LAYOUT_NONE;
static uint8_t g_dirty[DISP_FB_COUNT];
static dash_card_t g_cards[DASH_MAX_CARDS];

/* Compact 5x7 uppercase/numeric/symbol bitmap font (identical in dashboard_ref.py). */
static const char g_glyph_chars[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.%/:+-_ ";

static const uint8_t g_glyph_rows[][7] = {
    {14, 17, 19, 21, 25, 17, 14}, /* 0 */
    {4, 12, 4, 4, 4, 4, 14},      /* 1 */
    {14, 17, 1, 2, 4, 8, 31},     /* 2 */
    {30, 1, 1, 14, 1, 1, 30},     /* 3 */
    {2, 6, 10, 18, 31, 2, 2},     /* 4 */
    {31, 16, 16, 30, 1, 1, 30},   /* 5 */
    {14, 16, 16, 30, 17, 17, 14}, /* 6 */
    {31, 1, 2, 4, 8, 8, 8},       /* 7 */
    {14, 17, 17, 14, 17, 17, 14}, /* 8 */
    {14, 17, 17, 15, 1, 1, 14},   /* 9 */
    {14, 17, 17, 31, 17, 17, 17}, /* A */
    {30, 17, 17, 30, 17, 17, 30}, /* B */
    {14, 17, 16, 16, 16, 17, 14}, /* C */
    {30, 17, 17, 17, 17, 17, 30}, /* D */
    {31, 16, 16, 30, 16, 16, 31}, /* E */
    {31, 16, 16, 30, 16, 16, 16}, /* F */
    {14, 17, 16, 23, 17, 17, 15}, /* G */
    {17, 17, 17, 31, 17, 17, 17}, /* H */
    {14, 4, 4, 4, 4, 4, 14},      /* I */
    {7, 2, 2, 2, 2, 18, 12},      /* J */
    {17, 18, 20, 24, 20, 18, 17}, /* K */
    {16, 16, 16, 16, 16, 16, 31}, /* L */
    {17, 27, 21, 21, 17, 17, 17}, /* M */
    {17, 25, 21, 19, 17, 17, 17}, /* N */
    {14, 17, 17, 17, 17, 17, 14}, /* O */
    {30, 17, 17, 30, 16, 16, 16}, /* P */
    {14, 17, 17, 17, 21, 18, 13}, /* Q */
    {30, 17, 17, 30, 20, 18, 17}, /* R */
    {15, 16, 16, 14, 1, 1, 30},   /* S */
    {31, 4, 4, 4, 4, 4, 4},       /* T */
    {17, 17, 17, 17, 17, 17, 14}, /* U */
    {17, 17, 17, 17, 17, 10, 4},  /* V */
    {17, 17, 17, 21, 21, 27, 17}, /* W */
    {17, 17, 10, 4, 10, 17, 17},  /* X */
    {17, 17, 10, 4, 4, 4, 4},     /* Y */
    {31, 1, 2, 4, 8, 16, 31},     /* Z */
    {0, 0, 0, 0, 0, 12, 12},      /* . */
    {25, 25, 2, 4, 8, 19, 19},    /* % */
    {1, 2, 2, 4, 8, 8, 16},       /* / */
    {0, 12, 12, 0, 12, 12, 0},    /* : */
    {0, 4, 4, 31, 4, 4, 0},       /* + */
    {0, 0, 0, 31, 0, 0, 0},       /* - */
    {0, 0, 0, 0, 0, 0, 31},       /* _ */
    {0, 0, 0, 0, 0, 0, 0},        /* space */
};

static void copy_cstr(char *dst, const char *src, uint32_t max_len) {
    uint32_t i = 0u;
    for (; i + 1u < max_len && src[i] != '\0'; ++i) {
        dst[i] = src[i];
    }
    for (; i < max_len; ++i) {
        dst[i] = '\0';
    }
}

/* Fill an upright landscape rectangle into VYUY framebuffer.
 * top and height are rounded to even pixels so every write is an aligned 32-bit VYUY pair.
 */
static void vyuy_fill_rect(uint32_t *fb_words, uint32_t lx, uint32_t ly,
                           uint32_t lw, uint32_t lh, uint32_t vyuy_word) {
    if (lx >= DISP_VISIBLE_WIDTH || ly >= DISP_VISIBLE_HEIGHT || !lw || !lh) {
        return;
    }
    if (lw > DISP_VISIBLE_WIDTH - lx) {
        lw = DISP_VISIBLE_WIDTH - lx;
    }
    uint32_t y0 = ly & ~1u;
    uint32_t y1 = (ly + lh + 1u) & ~1u;
    if (y1 > DISP_VISIBLE_HEIGHT) {
        y1 = DISP_VISIBLE_HEIGHT;
    }
    if (y0 >= y1) {
        return;
    }
    uint32_t col_start = y0 >> 1;
    uint32_t col_count = (y1 - y0) >> 1;
    uint32_t stride_words = DISP_FB_WIDTH >> 1; /* 272 words/row */
    uint32_t row_start = DISP_VISIBLE_WIDTH - lx - lw;
    uint32_t row_end = DISP_VISIBLE_WIDTH - lx;
    for (uint32_t r = row_start; r < row_end; ++r) {
        uint32_t *dst = fb_words + r * stride_words + col_start;
        for (uint32_t c = 0u; c < col_count; ++c) {
            dst[c] = vyuy_word;
        }
        if ((r & 31u) == 0u) {
            (void)profile_now();
        }
    }
}

static void vyuy_fill_screen(uint32_t *fb_words, uint32_t vyuy_word) {
    uint32_t total_words = DISP_FB_BYTES >> 2;
    for (uint32_t i = 0u; i < total_words; ++i) {
        fb_words[i] = vyuy_word;
        if ((i & 0x3fffu) == 0u) {
            (void)profile_now();
        }
    }
}

static int find_glyph(char ch) {
    if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - 'a' + 'A');
    }
    for (int i = 0; g_glyph_chars[i] != '\0'; ++i) {
        if (g_glyph_chars[i] == ch) {
            return i;
        }
    }
    return -1;
}

static void vyuy_draw_text(uint32_t *fb_words, uint32_t lx, uint32_t ly,
                           uint32_t scale, uint32_t max_w, uint32_t color, const char *text) {
    uint32_t cursor = lx;
    uint32_t limit = lx + max_w;
    for (uint32_t i = 0u; text[i] != '\0'; ++i) {
        if (cursor + 5u * scale > limit) {
            break;
        }
        int g = find_glyph(text[i]);
        if (g >= 0) {
            for (uint32_t row = 0u; row < 7u; ++row) {
                uint8_t bits = g_glyph_rows[g][row];
                if (!bits) {
                    continue;
                }
                for (uint32_t col = 0u; col < 5u; ++col) {
                    if (bits & (16u >> col)) {
                        vyuy_fill_rect(fb_words, cursor + col * scale, ly + row * scale,
                                       scale, scale, color);
                    }
                }
            }
        }
        cursor += 6u * scale;
    }
}

/* ------------------------------------------------------------------------- */
/* Pointer-gauge layout helpers                                              */
/* ------------------------------------------------------------------------- */

static const int16_t k_sin90[91] = {
    0, 17, 35, 52, 70, 87, 105, 122, 139, 156, 174, 191, 208, 225, 242, 259,
    276, 292, 309, 326, 342, 358, 375, 391, 407, 423, 438, 454, 469, 485, 500,
    515, 530, 545, 559, 574, 588, 602, 616, 629, 643, 656, 669, 682, 695, 707,
    719, 731, 743, 755, 766, 777, 788, 799, 809, 819, 829, 839, 848, 857, 866,
    875, 883, 891, 899, 906, 914, 921, 927, 934, 940, 946, 951, 956, 961, 966,
    970, 974, 978, 982, 985, 988, 990, 993, 995, 996, 998, 999, 999, 1000, 1000
};

static int32_t sine_deg(int32_t deg) {
    deg %= 360;
    if (deg < 0) {
        deg += 360;
    }
    if (deg <= 90) {
        return k_sin90[deg];
    }
    if (deg <= 180) {
        return k_sin90[180 - deg];
    }
    if (deg <= 270) {
        return -k_sin90[deg - 180];
    }
    return -k_sin90[360 - deg];
}

static int32_t cosine_deg(int32_t deg) {
    return sine_deg(deg + 90);
}

static uint32_t isqrt32(uint32_t n) {
    uint32_t x = n;
    uint32_t y = (x + 1u) >> 1;
    while (y < x) {
        x = y;
        y = (x + n / x) >> 1;
    }
    return x;
}

static uint32_t ascii_text_width(const char *text, uint32_t scale) {
    uint32_t n = 0u;
    while (text[n] != '\0') {
        ++n;
    }
    return n ? (n * 6u - 1u) * scale : 0u;
}

static void u16_to_text(uint16_t value, char *out) {
    char tmp[6];
    uint32_t n = 0u;
    if (value == 0u) {
        out[0] = '0';
        out[1] = '\0';
        return;
    }
    while (value != 0u && n < sizeof(tmp)) {
        tmp[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    }
    uint32_t i = 0u;
    while (n > 0u && i < 5u) {
        out[i++] = tmp[--n];
    }
    out[i] = '\0';
}

static const cjk_glyph_t *find_cjk(const cjk_glyph_t *table, uint32_t count,
                                   uint32_t codepoint) {
    for (uint32_t i = 0u; i < count; ++i) {
        if (table[i].codepoint == codepoint) {
            return &table[i];
        }
    }
    return 0;
}

static uint32_t utf8_next(const char **cursor) {
    const unsigned char *s = (const unsigned char *)*cursor;
    if (s[0] == 0u) {
        return 0u;
    }
    if (s[0] < 0x80u) {
        *cursor += 1;
        return s[0];
    }
    if ((s[0] & 0xE0u) == 0xC0u && s[1] != 0u) {
        *cursor += 2;
        return ((uint32_t)(s[0] & 0x1Fu) << 6) | (uint32_t)(s[1] & 0x3Fu);
    }
    if ((s[0] & 0xF0u) == 0xE0u && s[1] != 0u && s[2] != 0u) {
        *cursor += 3;
        return ((uint32_t)(s[0] & 0x0Fu) << 12) |
               ((uint32_t)(s[1] & 0x3Fu) << 6) | (uint32_t)(s[2] & 0x3Fu);
    }
    if ((s[0] & 0xF8u) == 0xF0u && s[1] != 0u && s[2] != 0u && s[3] != 0u) {
        *cursor += 4;
        return ((uint32_t)(s[0] & 0x07u) << 18) |
               ((uint32_t)(s[1] & 0x3Fu) << 12) |
               ((uint32_t)(s[2] & 0x3Fu) << 6) | (uint32_t)(s[3] & 0x3Fu);
    }
    *cursor += 1;
    return 0xFFFDu;
}

static void vyuy_draw_cjk(uint32_t *fb_words, uint32_t lx, uint32_t ly,
                          uint32_t color, const char *text,
                          const cjk_glyph_t *table, uint32_t count, uint32_t cell) {
    const char *cursor = text;
    uint32_t pen_x = lx;
    while (*cursor != '\0') {
        uint32_t cp = utf8_next(&cursor);
        if (cp == 0u) {
            break;
        }
        const cjk_glyph_t *g = find_cjk(table, count, cp);
        if (g != 0) {
            for (uint32_t row = 0u; row < cell; row += 2u) {
                uint32_t bits = g->rows[row];
                if (row + 1u < cell) {
                    bits |= g->rows[row + 1u];
                }
                uint32_t x = 0u;
                while (x < cell) {
                    if (bits & (1u << (cell - 1u - x))) {
                        uint32_t start = x;
                        while (x < cell && (bits & (1u << (cell - 1u - x)))) {
                            ++x;
                        }
                        vyuy_fill_rect(fb_words, pen_x + start, ly + row,
                                       x - start, 2u, color);
                    } else {
                        ++x;
                    }
                }
            }
        }
        pen_x += cell + 2u;
    }
}

static void vyuy_fill_circle(uint32_t *fb_words, int32_t cx, int32_t cy,
                             int32_t r, uint32_t color) {
    if (r <= 0) {
        return;
    }
    for (int32_t dy = -r; dy <= r; dy += 2) {
        int32_t rem = r * r - dy * dy;
        if (rem < 0) {
            continue;
        }
        int32_t h = (int32_t)isqrt32((uint32_t)rem);
        if (h <= 0) {
            continue;
        }
        int32_t x = cx - h;
        int32_t y = cy + dy;
        if (x < 0 || y < 0) {
            continue;
        }
        vyuy_fill_rect(fb_words, (uint32_t)x, (uint32_t)y,
                       (uint32_t)(2 * h), 2u, color);
    }
}

static int32_t int_abs(int32_t v) {
    return v < 0 ? -v : v;
}

static void vyuy_draw_line(uint32_t *fb_words, int32_t x0, int32_t y0,
                           int32_t x1, int32_t y1, uint32_t thickness,
                           uint32_t color) {
    int32_t dx = int_abs(x1 - x0);
    int32_t sx = x0 < x1 ? 1 : -1;
    int32_t dy = -int_abs(y1 - y0);
    int32_t sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy;
    while (1) {
        int32_t x = x0 - (int32_t)(thickness >> 1);
        if (x < 0) {
            x = 0;
        }
        int32_t y = y0;
        if (y < 0) {
            y = 0;
        }
        vyuy_fill_rect(fb_words, (uint32_t)x, (uint32_t)y, thickness, 2u, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int32_t e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

static void vyuy_draw_arc(uint32_t *fb_words, int32_t cx, int32_t cy, int32_t r,
                          int32_t start_deg, int32_t end_deg, uint32_t thickness,
                          uint32_t color) {
    if (end_deg < start_deg) {
        return;
    }
    for (int32_t deg = start_deg; deg <= end_deg; ++deg) {
        int32_t x = cx + (r * cosine_deg(deg)) / 1000;
        int32_t y = cy + (r * sine_deg(deg)) / 1000;
        x -= (int32_t)(thickness >> 1);
        y -= 1;
        if (x < 0 || y < 0) {
            continue;
        }
        vyuy_fill_rect(fb_words, (uint32_t)x, (uint32_t)y, thickness, 2u, color);
    }
}

static int32_t gauge_angle(const gauge_cfg_t *cfg, uint32_t value) {
    uint32_t span = (uint32_t)cfg->max_value - cfg->min_value;
    if (span == 0u) {
        return 150;
    }
    if (value < cfg->min_value) {
        value = cfg->min_value;
    }
    if (value > cfg->max_value) {
        value = cfg->max_value;
    }
    return 150 + (int32_t)((240u * (value - cfg->min_value)) / span);
}

typedef struct {
    int32_t cx;
    int32_t cy;
    int32_t r;
    uint32_t large;
} gauge_geom_t;

static void gauge_geometry(const card_box_t *box, uint32_t index, gauge_geom_t *g) {
    g->large = (index == 1u || index == 2u) ? 1u : 0u;
    g->r = g->large ? 143 : 103;
    g->cy = (int32_t)box->y + (g->large ? 226 : 220);
    g->cx = (int32_t)box->x + (int32_t)(box->w >> 1);
}

static const char k_status_ok[] = "\xE6\xAD\xA3\xE5\xB8\xB8";   /* 正常 */
static const char k_status_warn[] = "\xE8\xAD\xA6\xE5\x91\x8A"; /* 警告 */

static void gauge_draw_card(uint32_t *fb_words, const card_box_t *box,
                           const dash_card_t *card, uint32_t index) {
    const gauge_cfg_t *cfg = &g_gauge_cfg[index];
    uint32_t accent = g_gauge_accents[card->accent % 6u];
    uint32_t lamp = g_status_colors[card->status & 3u];
    int32_t bx = (int32_t)box->x;
    int32_t by = (int32_t)box->y;
    int32_t bw = (int32_t)box->w;
    uint32_t warning = card->status >= 2u ? 1u : 0u;

    /* Card body, top accent and warning rim. */
    vyuy_fill_rect(fb_words, box->x, box->y, box->w, box->h, G_BORDER);
    vyuy_fill_rect(fb_words, box->x + 2u, box->y + 2u, box->w - 4u, box->h - 4u, G_CARD);
    vyuy_fill_rect(fb_words, box->x + 2u, box->y + 2u, box->w - 4u, 4u, accent);
    if (warning) {
        vyuy_fill_rect(fb_words, box->x + 4u, box->y + 4u, box->w - 8u, 3u, lamp);
        vyuy_fill_rect(fb_words, box->x + 4u, box->y + box->h - 7u,
                       box->w - 8u, 3u, lamp);
        vyuy_fill_rect(fb_words, box->x + 4u, box->y + 4u, 3u, box->h - 8u, lamp);
        vyuy_fill_rect(fb_words, box->x + box->w - 7u, box->y + 4u,
                       3u, box->h - 8u, lamp);
    }

    /* Chinese title and unit. */
    vyuy_draw_cjk(fb_words, box->x + 20u, box->y + 14u, G_TEXT, card->title,
                 k_cjk_title, sizeof(k_cjk_title) / sizeof(k_cjk_title[0]),
                 CJK_TITLE_CELL);
    vyuy_draw_text(fb_words, box->x + 24u, box->y + 52u, 2u, 80u,
                   accent, g_gauge_units[index]);

    /* Status lamp + Chinese status text. */
    uint32_t status_x = box->w - 62u;
    int32_t lamp_cx = bx + bw - 88;
    int32_t lamp_cy = by + 36;
    vyuy_fill_circle(fb_words, lamp_cx, lamp_cy, 7, lamp);
    if (card->status != 0u) {
        vyuy_draw_cjk(fb_words, (uint32_t)(bx + (int32_t)status_x), box->y + 26u,
                     warning ? lamp : G_TEXT,
                     warning ? k_status_warn : k_status_ok,
                     k_cjk_status, sizeof(k_cjk_status) / sizeof(k_cjk_status[0]),
                     CJK_STATUS_CELL);
    }

    gauge_geom_t g;
    gauge_geometry(box, index, &g);
    int32_t cx = g.cx;
    int32_t cy = g.cy;
    int32_t r = g.r;

    /* Gauge face, track and redline. */
    vyuy_fill_circle(fb_words, cx, cy, r + 4, G_BORDER);
    vyuy_fill_circle(fb_words, cx, cy, r, G_FACE);
    int32_t track_r = (r * 112) / 137;
    vyuy_draw_arc(fb_words, cx, cy, track_r, 150, 390, 3u, G_TRACK);

    uint32_t progress = card->progress_pm > 1000u ? 1000u : card->progress_pm;
    int32_t active_end = 150 + (int32_t)((240u * progress) / 1000u);
    uint32_t active_color = warning ? lamp : accent;
    if (progress > 0u) {
        vyuy_draw_arc(fb_words, cx, cy, track_r, 150, active_end, 4u, active_color);
    }
    if (cfg->has_red) {
        int32_t red_start = gauge_angle(cfg, cfg->red_lo);
        int32_t red_end = gauge_angle(cfg, cfg->red_hi);
        vyuy_draw_arc(fb_words, cx, cy, track_r, red_start, red_end, 4u, G_RED);
    }

    /* Minor and major ticks. */
    int32_t tick_inner = (r * 105) / 137;
    int32_t tick_outer = (r * 111) / 137;
    for (uint32_t i = 0u; i <= cfg->minor_count; ++i) {
        int32_t deg = 150 + (int32_t)((240u * i) / cfg->minor_count);
        int32_t x0 = cx + (tick_inner * cosine_deg(deg)) / 1000;
        int32_t y0 = cy + (tick_inner * sine_deg(deg)) / 1000;
        int32_t x1 = cx + (tick_outer * cosine_deg(deg)) / 1000;
        int32_t y1 = cy + (tick_outer * sine_deg(deg)) / 1000;
        vyuy_draw_line(fb_words, x0, y0, x1, y1, 2u, G_MUTED);
    }
    int32_t major_inner = (r * 100) / 137;
    for (uint32_t i = 0u; i < cfg->major_count; ++i) {
        int32_t deg = gauge_angle(cfg, cfg->major[i]);
        int32_t x0 = cx + (major_inner * cosine_deg(deg)) / 1000;
        int32_t y0 = cy + (major_inner * sine_deg(deg)) / 1000;
        int32_t x1 = cx + (tick_outer * cosine_deg(deg)) / 1000;
        int32_t y1 = cy + (tick_outer * sine_deg(deg)) / 1000;
        vyuy_draw_line(fb_words, x0, y0, x1, y1, 3u, G_TEXT);
    }

    /* Numeric labels around the scale. */
    uint32_t label_scale = 2u;
    int32_t label_r = (r * 79) / 137;
    for (uint32_t i = 0u; i < cfg->major_count; ++i) {
        char label[6];
        u16_to_text(cfg->major[i], label);
        int32_t deg = gauge_angle(cfg, cfg->major[i]);
        int32_t tx = cx + (label_r * cosine_deg(deg)) / 1000;
        int32_t ty = cy + (label_r * sine_deg(deg)) / 1000;
        uint32_t tw = ascii_text_width(label, label_scale);
        ty -= (int32_t)((7u * label_scale) >> 1);
        vyuy_draw_text(fb_words, (uint32_t)(tx - (int32_t)(tw >> 1)),
                       (uint32_t)(ty < 0 ? 0 : ty), label_scale, tw, G_TEXT, label);
    }

    /* Needle and hub. */
    int32_t needle_deg = 150 + (int32_t)((240u * progress) / 1000u);
    int32_t tip = (r * 99) / 137;
    int32_t tail = (r * 18) / 137;
    int32_t cd = cosine_deg(needle_deg);
    int32_t sd = sine_deg(needle_deg);
    int32_t x0 = cx - (tail * cd) / 1000;
    int32_t y0 = cy - (tail * sd) / 1000;
    int32_t x1 = cx + (tip * cd) / 1000;
    int32_t y1 = cy + (tip * sd) / 1000;
    vyuy_draw_line(fb_words, x0, y0, x1, y1, g.large ? 5u : 3u, active_color);
    int32_t hub_r = g.large ? 16 : 11;
    vyuy_fill_circle(fb_words, cx, cy, hub_r + 2, G_BORDER);
    vyuy_fill_circle(fb_words, cx, cy, hub_r, active_color);
    vyuy_fill_circle(fb_words, cx, cy, g.large ? 5 : 3, G_NEEDLE);

    /* Digital value in a small outlined pill. */
    uint32_t pill_w = g.large ? 210u : 190u;
    uint32_t pill_h = g.large ? 42u : 40u;
    uint32_t pill_y = box->y + (g.large ? 379u : 376u);
    uint32_t pill_x = box->x + (box->w - pill_w) / 2u;
    vyuy_fill_rect(fb_words, pill_x - 2u, pill_y - 2u, pill_w + 4u, pill_h + 4u, accent);
    vyuy_fill_rect(fb_words, pill_x, pill_y, pill_w, pill_h, G_PILL);
    uint32_t val_scale = g.large ? 5u : 4u;
    uint32_t val_w = ascii_text_width(card->value, val_scale);
    uint32_t val_x = pill_x + (pill_w - val_w) / 2u;
    uint32_t val_y = pill_y + (pill_h - 7u * val_scale) / 2u;
    vyuy_draw_text(fb_words, val_x, val_y, val_scale, pill_w, active_color, card->value);
}

static void draw_card(uint32_t *fb_words, const card_box_t *box, const dash_card_t *card) {
    uint32_t accent = g_accent_colors[card->accent % 6u];
    uint32_t lamp = g_status_colors[card->status & 3u];

    /* Outer border + card body */
    vyuy_fill_rect(fb_words, box->x, box->y, box->w, box->h, COL_BORDER);
    vyuy_fill_rect(fb_words, box->x + 2u, box->y + 2u, box->w - 4u, box->h - 4u, COL_CARD);
    /* Top accent bar */
    vyuy_fill_rect(fb_words, box->x + 2u, box->y + 2u, box->w - 4u, 6u, accent);

    /* Status lamp (top-right) */
    uint32_t lamp_x = box->x + box->w - 44u;
    uint32_t lamp_y = box->y + 24u;
    vyuy_fill_rect(fb_words, lamp_x, lamp_y, 20u, 20u, lamp);

    /* Title text (scale 4 -> 20x28 px per glyph) */
    vyuy_draw_text(fb_words, box->x + 24u, box->y + 24u, 4u, box->w - 80u, COL_TEXT, card->title);

    /* Large value + unit text (scale 6 -> 30x42 px per glyph; scale 4 on narrow cards) */
    uint32_t val_scale = box->w >= 360u ? 6u : 4u;
    vyuy_draw_text(fb_words, box->x + 24u, box->y + 84u, val_scale, box->w - 48u, accent, card->value);

    /* Horizontal progress bar (y + 160, height 22) */
    uint32_t bar_x = box->x + 24u;
    uint32_t bar_y = box->y + 160u;
    uint32_t bar_w = box->w - 48u;
    uint32_t bar_h = 22u;
    vyuy_fill_rect(fb_words, bar_x, bar_y, bar_w, bar_h, COL_TRACK);
    uint32_t pm = card->progress_pm > 1000u ? 1000u : card->progress_pm;
    uint32_t fill_w = (bar_w * pm) / 1000u;
    if (fill_w > 0u) {
        vyuy_fill_rect(fb_words, bar_x, bar_y, fill_w, bar_h, accent);
    }

    /* Sparkline chart region (y + 204, height 196) */
    uint32_t cx = box->x + 24u;
    uint32_t cy = box->y + 204u;
    uint32_t cw = box->w - 48u;
    uint32_t ch = 196u;
    vyuy_fill_rect(fb_words, cx, cy, cw, ch, COL_BG);
    /* Midline guide */
    vyuy_fill_rect(fb_words, cx, cy + (ch >> 1), cw, 2u, COL_TRACK);

    uint32_t count = card->sample_count;
    if (count > 0u) {
        uint32_t oldest = (card->sample_head + DASH_CHART_SAMPLES - count) % DASH_CHART_SAMPLES;
        uint32_t step_num = cw;
        uint32_t prev_y = 0u;
        for (uint32_t i = 0u; i < count; ++i) {
            uint32_t s = card->samples[(oldest + i) % DASH_CHART_SAMPLES];
            if (s > 1000u) {
                s = 1000u;
            }
            uint32_t px = cx + (i * step_num) / DASH_CHART_SAMPLES;
            uint32_t next_px = cx + ((i + 1u) * step_num) / DASH_CHART_SAMPLES;
            uint32_t seg_w = next_px > px ? (next_px - px) : 2u;
            uint32_t py = cy + ch - 8u - ((ch - 16u) * s) / 1000u;
            py &= ~1u;
            if (i == 0u) {
                vyuy_fill_rect(fb_words, px, py, seg_w, 4u, accent);
            } else {
                uint32_t y_lo = py < prev_y ? py : prev_y;
                uint32_t y_hi = py > prev_y ? py : prev_y;
                uint32_t vert_h = (y_hi - y_lo) + 4u;
                vyuy_fill_rect(fb_words, px, y_lo, 4u, vert_h, accent);
                if (seg_w > 4u) {
                    vyuy_fill_rect(fb_words, px + 4u, py, seg_w - 4u, 4u, accent);
                }
            }
            prev_y = py;
        }
    }
}

void dashboard_init(void) {
    static const char *defaults[DASH_MAX_CARDS] = { "CPU", "MEMORY", "NETWORK", "TEMP" };
    g_layout = DASH_LAYOUT_NONE;
    for (uint32_t b = 0u; b < DISP_FB_COUNT; ++b) {
        g_dirty[b] = 0xFFu;
    }
    for (uint32_t i = 0u; i < DASH_MAX_CARDS; ++i) {
        copy_cstr(g_cards[i].title, defaults[i], sizeof(g_cards[i].title));
        copy_cstr(g_cards[i].value, "--", sizeof(g_cards[i].value));
        g_cards[i].progress_pm = 0u;
        g_cards[i].status = 1u;
        g_cards[i].accent = (uint8_t)i;
        g_cards[i].sample_head = 0u;
        g_cards[i].sample_count = 0u;
    }
}

void dashboard_invalidate_all_buffers(void) {
    for (uint32_t b = 0u; b < DISP_FB_COUNT; ++b) {
        g_dirty[b] = 0xFFu;
    }
}

void dashboard_invalidate_buffer(uint32_t fb_idx) {
    g_dirty[fb_idx % DISP_FB_COUNT] = 0xFFu;
}

uint32_t dashboard_active_layout(void) {
    return g_layout;
}

int dashboard_select_layout(uint32_t layout_id) {
    if (layout_id > DASH_LAYOUT_GAUGE) {
        return -1;
    }
    g_layout = layout_id;
    dashboard_invalidate_all_buffers();
    return 0;
}

int dashboard_apply_items(const tdof_widget_item_t *items, uint32_t count) {
    if (!items || count == 0u || count > DASH_MAX_BATCH_ITEMS) {
        return -1;
    }
    for (uint32_t i = 0u; i < count; ++i) {
        if (items[i].widget_id >= DASH_MAX_CARDS) {
            return -1;
        }
    }
    uint8_t touched = 0u;
    for (uint32_t i = 0u; i < count; ++i) {
        const tdof_widget_item_t *it = &items[i];
        dash_card_t *card = &g_cards[it->widget_id];
        uint8_t m = it->update_mask;
        if (m & DASH_UPD_TITLE) {
            copy_cstr(card->title, it->title, sizeof(card->title));
        }
        if (m & DASH_UPD_VALUE) {
            copy_cstr(card->value, it->value, sizeof(card->value));
        }
        if (m & DASH_UPD_PROGRESS) {
            card->progress_pm = it->progress_pm > 1000u ? 1000u : it->progress_pm;
        }
        if (m & DASH_UPD_SAMPLE) {
            card->samples[card->sample_head] = it->chart_sample > 1000u ? 1000u : it->chart_sample;
            card->sample_head = (uint8_t)((card->sample_head + 1u) % DASH_CHART_SAMPLES);
            if (card->sample_count < DASH_CHART_SAMPLES) {
                card->sample_count++;
            }
        }
        if (m & DASH_UPD_STATUS) {
            card->status = it->status & 3u;
        }
        if (m & DASH_UPD_ACCENT) {
            card->accent = (uint8_t)(it->accent % 6u);
        }
        if (m) {
            touched |= (uint8_t)(1u << it->widget_id);
        }
    }
    if (touched) {
        for (uint32_t b = 0u; b < DISP_FB_COUNT; ++b) {
            g_dirty[b] |= touched;
        }
    }
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < DASH_MAX_CARDS; ++i) {
        if (touched & (1u << i)) {
            n++;
        }
    }
    return (int)n;
}

uint32_t dashboard_render_buffer(uint32_t fb_idx, uint32_t fb_addr) {
    fb_idx %= DISP_FB_COUNT;
    uint32_t *fb_words = (uint32_t *)(uintptr_t)fb_addr;
    const card_box_t *boxes = g_layout_4card;
    if (g_layout == DASH_LAYOUT_2WIDE2) {
        boxes = g_layout_2wide2;
    } else if (g_layout == DASH_LAYOUT_GAUGE) {
        boxes = g_layout_gauge;
    }
    uint8_t mask = g_dirty[fb_idx];
    if (mask & 0x80u) {
        vyuy_fill_screen(fb_words, g_layout == DASH_LAYOUT_GAUGE ? G_BG : COL_BG);
        mask = 0x0Fu;
    }
    uint32_t drawn = 0u;
    for (uint32_t i = 0u; i < DASH_MAX_CARDS; ++i) {
        if (mask & (1u << i)) {
            if (g_layout == DASH_LAYOUT_GAUGE) {
                gauge_draw_card(fb_words, &boxes[i], &g_cards[i], i);
            } else {
                draw_card(fb_words, &boxes[i], &g_cards[i]);
            }
            drawn++;
        }
    }
    g_dirty[fb_idx] = 0u;
    return drawn;
}
