// ============================================================================
// uirender.cpp — Software 2D renderer for Nintendo 3DS libctru framebuffers.
//
// Draws into tightly-packed RGB565 backbuffers (top 400x240, bottom 320x240)
// and copies to the real framebuffer at end of frame. Zero per-frame
// allocation. Bottom screen is only redrawn when dirty.
// ============================================================================

#include "uirender.h"

#include <3ds.h>
#include <cstring>
#include <cmath>

// ---------------------------------------------------------------------------
// Framebuffer strides (libctru framebuffer row pitch in pixels).
// Top:  400 wide, 800 stride (3D dual-eye buffer).
// Bottom: 320 wide, 512 stride.
// stride >= width guaranteed, so visible region is always correct.
// ============================================================================

static const int FB_STRIDE_TOP   = 800;
static const int FB_STRIDE_BOTTOM = 512;

static const int TOP_W   = 400;
static const int TOP_H   = 240;
static const int BOT_W   = 320;
static const int BOT_H   = 240;

// ---------------------------------------------------------------------------
// Backbuffers (static, zero per-frame allocation).
// ============================================================================

static uint16_t g_back_top[TOP_W * TOP_H];
static uint16_t g_back_bot[BOT_W * BOT_H];

static ur_target_t g_target = UR_TARGET_TOP;
static bool g_dirty_top = false;
static bool g_dirty_bot = false;

// ---------------------------------------------------------------------------
// Bitmap font: 5x7 glyphs, 8 bytes per glyph (5 bits used per byte).
// Cell advance = 6px (5px glyph + 1px spacing). Scale multiplies.
// Only ASCII 32..126 defined; missing glyphs draw as '?'.
// ============================================================================

// Each entry: 8 bytes, row 0..7, bits 4..0 are the 5 pixels (LSB = leftmost).
static const uint8_t g_font[95][8] = {
    //  32 space
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    //  33 !
    {0x02,0x02,0x02,0x02,0x02,0x00,0x02,0x00},
    //  34 "
    {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00,0x00},
    //  35 #
    {0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A,0x00},
    //  36 $
    {0x0E,0x11,0x1E,0x01,0x1E,0x11,0x0E,0x00},
    //  37 %
    {0x17,0x11,0x0A,0x04,0x08,0x11,0x19,0x00},
    //  38 &
    {0x0E,0x11,0x13,0x0D,0x09,0x09,0x0E,0x00},
    //  39 '
    {0x02,0x02,0x00,0x00,0x00,0x00,0x00,0x00},
    //  40 (
    {0x04,0x08,0x10,0x10,0x10,0x08,0x04,0x00},
    //  41 )
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08,0x00},
    //  42 *
    {0x00,0x0A,0x04,0x1F,0x04,0x0A,0x00,0x00},
    //  43 +
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00,0x00},
    //  44 ,
    {0x00,0x00,0x00,0x00,0x00,0x02,0x02,0x04},
    //  45 -
    {0x00,0x00,0x00,0x04,0x04,0x00,0x00,0x00},
    //  46 .
    {0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00},
    //  47 /
    {0x10,0x08,0x08,0x04,0x02,0x02,0x01,0x00},
    //  48 0
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E,0x00},
    //  49 1
    {0x02,0x06,0x02,0x02,0x02,0x02,0x02,0x00},
    //  50 2
    {0x0E,0x11,0x01,0x01,0x0E,0x10,0x1F,0x00},
    //  51 3
    {0x0E,0x11,0x01,0x0E,0x01,0x11,0x0E,0x00},
    //  52 4
    {0x01,0x03,0x05,0x09,0x1F,0x01,0x01,0x00},
    //  53 5
    {0x1F,0x10,0x10,0x1E,0x01,0x11,0x0E,0x00},
    //  54 6
    {0x0E,0x11,0x10,0x1E,0x11,0x11,0x0E,0x00},
    //  55 7
    {0x1F,0x01,0x02,0x02,0x04,0x04,0x04,0x00},
    //  56 8
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E,0x00},
    //  57 9
    {0x0E,0x11,0x11,0x0E,0x01,0x01,0x0E,0x00},
    //  58 :
    {0x00,0x02,0x02,0x00,0x02,0x02,0x00,0x00},
    //  59 ;
    {0x00,0x02,0x02,0x00,0x02,0x02,0x02,0x04},
    //  60 <
    {0x04,0x08,0x10,0x10,0x08,0x04,0x00,0x00},
    //  61 =
    {0x00,0x00,0x04,0x04,0x04,0x00,0x00,0x00},
    //  62 >
    {0x08,0x04,0x02,0x02,0x04,0x08,0x00,0x00},
    //  63 ?
    {0x0E,0x11,0x01,0x02,0x04,0x00,0x04,0x00},
    //  64 @
    {0x0E,0x11,0x17,0x15,0x15,0x13,0x0E,0x00},
    //  65 A
    {0x04,0x0A,0x11,0x11,0x1F,0x11,0x11,0x00},
    //  66 B
    {0x1E,0x11,0x11,0x0E,0x11,0x11,0x1E,0x00},
    //  67 C
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E,0x00},
    //  68 D
    {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E,0x00},
    //  69 E
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F,0x00},
    //  70 F
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10,0x00},
    //  71 G
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0E,0x00},
    //  72 H
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11,0x00},
    //  73 I
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x1F,0x00},
    //  74 J
    {0x1F,0x01,0x01,0x01,0x11,0x11,0x0E,0x00},
    //  75 K
    {0x11,0x0A,0x04,0x08,0x04,0x0A,0x11,0x00},
    //  76 L
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F,0x00},
    //  77 M
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11,0x00},
    //  78 N
    {0x11,0x13,0x15,0x19,0x11,0x11,0x11,0x00},
    //  79 O
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E,0x00},
    //  80 P
    {0x1E,0x11,0x11,0x0E,0x10,0x10,0x10,0x00},
    //  81 Q
    {0x0E,0x11,0x11,0x11,0x15,0x0A,0x0E,0x00},
    //  82 R
    {0x1E,0x11,0x11,0x0E,0x0C,0x12,0x11,0x00},
    //  83 S
    {0x0E,0x11,0x10,0x0E,0x01,0x11,0x0E,0x00},
    //  84 T
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04,0x00},
    //  85 U
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E,0x00},
    //  86 V
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04,0x00},
    //  87 W
    {0x11,0x11,0x11,0x15,0x15,0x1B,0x11,0x00},
    //  88 X
    {0x11,0x0A,0x04,0x0A,0x11,0x11,0x11,0x00},
    //  89 Y
    {0x11,0x0A,0x04,0x04,0x04,0x04,0x04,0x00},
    //  90 Z
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F,0x00},
    //  91 [
    {0x1F,0x10,0x10,0x10,0x10,0x10,0x1F,0x00},
    //  92 backslash
    {0x01,0x02,0x04,0x08,0x10,0x00,0x00,0x00},
    //  93 ]
    {0x1F,0x01,0x01,0x01,0x01,0x01,0x1F,0x00},
    //  94 ^
    {0x04,0x0A,0x11,0x00,0x00,0x00,0x00,0x00},
    //  95 _
    {0x00,0x00,0x00,0x00,0x00,0x1F,0x1F,0x00},
    //  96 `
    {0x02,0x01,0x00,0x00,0x00,0x00,0x00,0x00},
    //  97 a
    {0x00,0x00,0x0E,0x11,0x1F,0x11,0x11,0x00},
    //  98 b
    {0x10,0x10,0x16,0x19,0x11,0x11,0x11,0x00},
    //  99 c
    {0x00,0x00,0x0E,0x11,0x10,0x11,0x0E,0x00},
    // 100 d
    {0x01,0x01,0x0E,0x11,0x11,0x11,0x0E,0x00},
    // 101 e
    {0x00,0x00,0x0E,0x11,0x1F,0x10,0x0E,0x00},
    // 102 f
    {0x06,0x09,0x09,0x1E,0x08,0x08,0x08,0x00},
    // 103 g
    {0x00,0x00,0x0E,0x11,0x11,0x0F,0x01,0x0E},
    // 104 h
    {0x10,0x10,0x16,0x19,0x11,0x11,0x11,0x00},
    // 105 i
    {0x04,0x00,0x0E,0x04,0x04,0x04,0x0E,0x00},
    // 106 j
    {0x01,0x00,0x1F,0x01,0x01,0x11,0x0E,0x00},
    // 107 k
    {0x10,0x10,0x0A,0x04,0x08,0x0A,0x11,0x00},
    // 108 l
    {0x1E,0x04,0x04,0x04,0x04,0x04,0x04,0x00},
    // 109 m
    {0x00,0x00,0x16,0x19,0x11,0x11,0x11,0x00},
    // 110 n
    {0x00,0x00,0x16,0x19,0x11,0x11,0x11,0x00},
    // 111 o
    {0x00,0x00,0x0E,0x11,0x11,0x11,0x0E,0x00},
    // 112 p
    {0x00,0x00,0x0E,0x11,0x0F,0x10,0x10,0x00},
    // 113 q
    {0x00,0x00,0x0E,0x11,0x0F,0x01,0x01,0x00},
    // 114 r
    {0x00,0x00,0x16,0x19,0x10,0x10,0x10,0x00},
    // 115 s
    {0x00,0x00,0x0E,0x10,0x0E,0x01,0x1F,0x00},
    // 116 t
    {0x00,0x00,0x08,0x1C,0x08,0x08,0x08,0x00},
    // 117 u
    {0x00,0x00,0x11,0x11,0x11,0x11,0x0E,0x00},
    // 118 v
    {0x00,0x00,0x11,0x11,0x11,0x0A,0x04,0x00},
    // 119 w
    {0x00,0x00,0x11,0x15,0x15,0x1B,0x11,0x00},
    // 120 x
    {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11,0x00},
    // 121 y
    {0x00,0x00,0x11,0x11,0x0F,0x01,0x01,0x0E},
    // 122 z
    {0x00,0x00,0x1F,0x02,0x04,0x08,0x1F,0x00},
    // 123 {
    {0x04,0x08,0x10,0x10,0x10,0x08,0x04,0x00},
    // 124 |
    {0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x00},
    // 125 }
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08,0x00},
    // 126 ~
    {0x00,0x00,0x0A,0x15,0x00,0x00,0x00,0x00},
};

// ---------------------------------------------------------------------------
// Helpers
// ============================================================================

static inline uint16_t *backbuf(void)
{
    return (g_target == UR_TARGET_TOP) ? g_back_top : g_back_bot;
}

static inline int back_w(void)
{
    return (g_target == UR_TARGET_TOP) ? TOP_W : BOT_W;
}

static inline int back_h(void)
{
    return (g_target == UR_TARGET_TOP) ? TOP_H : BOT_H;
}

static inline int fb_stride(void)
{
    return (g_target == UR_TARGET_TOP) ? FB_STRIDE_TOP : FB_STRIDE_BOTTOM;
}

static inline void set_pixel(int x, int y, uint16_t color)
{
    int w = back_w(), h = back_h();
    if (x < 0 || x >= w || y < 0 || y >= h) return;
    backbuf()[y * w + x] = color;
}

static inline uint16_t get_pixel(int x, int y)
{
    int w = back_w(), h = back_h();
    if (x < 0 || x >= w || y < 0 || y >= h) return 0;
    return backbuf()[y * w + x];
}

// ---------------------------------------------------------------------------
// ur_begin / ur_end
// ============================================================================

void ur_begin(ur_target_t target)
{
    g_target = target;
    int w = back_w(), h = back_h();
    uint16_t *buf = backbuf();

    // Clear to a default background. Callers override as needed.
    uint16_t bg = (target == UR_TARGET_TOP) ? UR_COLOR_BLACK : UR_COLOR_NAVY;
    for (int i = 0; i < w * h; i++) buf[i] = bg;

    g_dirty_top = (target == UR_TARGET_TOP);
    g_dirty_bot = (target == UR_TARGET_BOTTOM);
}

void ur_end(ur_target_t target)
{
    (void)target;
    uint16_t *fb = (uint16_t *)((g_target == UR_TARGET_TOP)
        ? gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr)
        : gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, nullptr, nullptr));
    if (!fb) return;

    int w = back_w(), h = back_h();
    int stride = fb_stride();
    uint16_t *src = backbuf();

    // Copy visible region row-by-row (handles stride != width).
    for (int y = 0; y < h; y++)
    {
        memcpy(&fb[y * stride], &src[y * w], (size_t)w * sizeof(uint16_t));
    }

    if (g_target == UR_TARGET_TOP) g_dirty_top = false;
    else                            g_dirty_bot = false;
}

// ---------------------------------------------------------------------------
// Primitives
// ============================================================================

void ur_fill_rect(int x, int y, int w, int h, uint16_t color)
{
    if (w <= 0 || h <= 0) return;
    int bw = back_w(), bh = back_h();
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w; if (x1 > bw) x1 = bw;
    int y1 = y + h; if (y1 > bh) y1 = bh;
    if (x0 >= x1 || y0 >= y1) return;
    uint16_t *buf = backbuf();
    for (int yy = y0; yy < y1; yy++)
    {
        uint16_t *row = &buf[yy * bw + x0];
        for (int xx = x0; xx < x1; xx++) row[xx] = color;
    }
}

void ur_fill_roundrect(int x, int y, int w, int h, int r, uint16_t color)
{
    if (w <= 0 || h <= 0) return;
    if (r <= 0 || r * 2 > w || r * 2 > h)
    {
        ur_fill_rect(x, y, w, h, color);
        return;
    }
    // Middle band
    ur_fill_rect(x + r, y, w - 2 * r, h, color);
    // Side bands
    ur_fill_rect(x, y + r, r, h - 2 * r, color);
    ur_fill_rect(x + w - r, y + r, r, h - 2 * r, color);

    // Four corners using midpoint circle (solid, no alpha falloff for speed)
    auto fill_quad = [&](int cx, int cy, int xsign, int ysign)
    {
        int rr = r;
        int ox = rr, oy = 0;
        int err = 0;
        while (ox >= oy)
        {
            // horizontal scanline at cy + ysign*oy, from cx + xsign*ox inward
            int xa = cx + xsign * ox;
            int ya = cy + ysign * oy;
            int xb = cx + xsign * (rr - ox); // inner boundary
            // draw line between xa and xb at ya
            int xstart = (xsign > 0) ? xb : xa;
            int xend   = (xsign > 0) ? xa : xb;
            for (int xx = xstart; xx <= xend; xx++) set_pixel(xx, ya, color);
            // also the symmetric row at cy + ysign*ox
            int ya2 = cy + ysign * ox;
            int xstart2 = (xsign > 0) ? xb : xa;
            int xend2   = (xsign > 0) ? xa : xb;
            for (int xx = xstart2; xx <= xend2; xx++) set_pixel(xx, ya2, color);

            oy++;
            if (err <= 0) err += 2 * oy + 1;
            if (err > 0)
            {
                ox--;
                err -= 2 * ox + 1;
            }
        }
    };

    fill_quad(x + r,       y + r,        -1, -1); // top-left
    fill_quad(x + w - r - 1, y + r,       1, -1); // top-right
    fill_quad(x + r,       y + h - r - 1, -1,  1); // bottom-left
    fill_quad(x + w - r - 1, y + h - r - 1,  1,  1); // bottom-right
}

void ur_draw_line(int x0, int y0, int x1, int y1, uint16_t color)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = (dx > dy ? dx : -dy) / 2;
    int x = x0, y = y0;
    while (true)
    {
        set_pixel(x, y, color);
        if (x == x1 && y == y1) break;
        int e2 = err;
        if (e2 > -dx) { err -= dy; x += sx; }
        if (e2 <  dy) { err += dx; y += sy; }
    }
}

// ---------------------------------------------------------------------------
// Text / bitmap font
// ============================================================================

static uint16_t font_color = UR_COLOR_WHITE;

int ur_draw_char(int x, int y, uint32_t codepoint, uint16_t color, uint8_t scale)
{
    if (scale == 0) scale = 1;
    int idx = -1;
    if (codepoint >= 32 && codepoint <= 126)
        idx = codepoint - 32;
    if (idx < 0) idx = 126 - 32; // '?'

    const uint8_t *glyph = g_font[idx];
    for (int row = 0; row < 8; row++)
    {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 5; col++)
        {
            if (bits & (1u << col))
            {
                int sx = x + col * scale;
                int sy = y + row * scale;
                for (int dy = 0; dy < scale; dy++)
                {
                    for (int dx = 0; dx < scale; dx++)
                        set_pixel(sx + dx, sy + dy, color);
                }
            }
        }
    }
    return 6 * scale; // advance width
}

int ur_draw_text(int x, int y, const char *text, uint16_t color, uint8_t scale)
{
    int cx = x;
    while (*text)
    {
        uint32_t cp = (uint8_t)(*text);
        cx += ur_draw_char(cx, y, cp, color, scale);
        text++;
    }
    return cx - x;
}

int ur_text_width(const char *text, uint8_t scale)
{
    if (scale == 0) scale = 1;
    return (int)strlen(text) * 6 * scale;
}

// ---------------------------------------------------------------------------
// Sprite
// ============================================================================

void ur_draw_sprite(int x, int y, int w, int h,
                    const uint16_t *tex, int tw, int th,
                    uint8_t flip_x, uint8_t flip_y)
{
    if (!tex || w <= 0 || h <= 0 || tw <= 0 || th <= 0) return;
    int bw = back_w(), bh = back_h();
    // Nearest-neighbor scale the source texture into the destination rect so
    // any draw size works from a small (e.g. 16x16) cell without OOB reads.
    for (int yy = 0; yy < h; yy++)
    {
        int sy = (yy * th) / h;
        int ty = flip_y ? (th - 1 - sy) : sy;
        if (ty < 0 || ty >= th) continue;
        for (int xx = 0; xx < w; xx++)
        {
            int sx = (xx * tw) / w;
            int tx = flip_x ? (tw - 1 - sx) : sx;
            if (tx < 0 || tx >= tw) continue;
            int px = x + xx, py = y + yy;
            if (px < 0 || px >= bw || py < 0 || py >= bh) continue;
            uint16_t c = tex[ty * tw + tx];
            // Treat 0x0000 as transparent (black is rare in UI sprites)
            if (c != 0) backbuf()[py * bw + px] = c;
        }
    }
}

// ---------------------------------------------------------------------------
// Query
// ============================================================================

int ur_screen_width(void)  { return back_w(); }
int ur_screen_height(void) { return back_h(); }

uint16_t *ur_framebuffer(void) { return backbuf(); }

uint16_t ur_blend_alpha(uint16_t dst, uint16_t src, uint8_t alpha)
{
    if (alpha == 0) return dst;
    if (alpha == 255) return src;
    // RGB565 blend: extract channels
    int ds = (dst >> 11) & 31, dg = (dst >> 5) & 63, db = dst & 31;
    int ss = (src >> 11) & 31, sg = (src >> 5) & 63, sb = src & 31;
    int r = (ds * (255 - alpha) + ss * alpha) / 255;
    int g = (dg * (255 - alpha) + sg * alpha) / 255;
    int b = (db * (255 - alpha) + sb * alpha) / 255;
    return ur_rgb565((uint8_t)r, (uint8_t)g, (uint8_t)b);
}

void ur_set_pixel(int x, int y, uint16_t color)
{
    set_pixel(x, y, color);
}
