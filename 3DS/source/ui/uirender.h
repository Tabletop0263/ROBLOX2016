#pragma once

// ============================================================================
// uirender.h — Software 2D renderer for Nintendo 3DS libctru framebuffers.
//
// Targets RGB565 framebuffers directly (top 400x240, bottom 320x240).
// Zero per-frame allocation: all geometry is pushed into fixed command
// buffers and flushed at end of frame. Designed to cost only a few ms per
// frame on Old 3DS.
// ============================================================================

#include <3ds.h>
#include <cstdint>
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Pixel format: RGB565 (16-bit) matching libctru framebuffers.
// ---------------------------------------------------------------------------

static inline uint16_t ur_rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

static inline uint16_t ur_rgba565(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    // Premultiplied alpha blend against black for solid fill; alpha only used
    // by the blend helpers below. For opaque fills alpha is ignored.
    return ur_rgb565(r, g, b);
}

#define UR_COLOR_BLACK   ur_rgb565(0, 0, 0)
#define UR_COLOR_WHITE   ur_rgb565(31, 63, 31)
#define UR_COLOR_DARK    ur_rgb565(8, 8, 12)     // translucent dark base
#define UR_COLOR_NAVY    ur_rgb565(6, 10, 22)    // bottom screen bg
#define UR_COLOR_GREEN   ur_rgb565(16, 224, 32)  // health bar
#define UR_COLOR_RED     ur_rgb565(224, 32, 32)  // record button
#define UR_COLOR_BLUE    ur_rgb565(32, 128, 255) // hotbar selected border / action btn
#define UR_COLOR_GOLD    ur_rgb565(240, 192, 32) // coin
#define UR_COLOR_GRAY    ur_rgb565(128, 128, 128)
#define UR_COLOR_LIGHT   ur_rgb565(200, 200, 210)
#define UR_COLOR_TRANSLUCENT_DARK ur_rgb565(24, 28, 40)

// ---------------------------------------------------------------------------
// Command buffer limits (fixed, no allocation).
// ---------------------------------------------------------------------------

#define UR_MAX_RECTS        512
#define UR_MAX_ROUNDRECTS   128
#define UR_MAX_LINES        256
#define UR_MAX_TEXT_CHARS   1024
#define UR_MAX_SPRITES      256

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

typedef struct
{
    int x, y, w, h;
    uint16_t color;
} ur_rect_t;

typedef struct
{
    int x, y, w, h, r;
    uint16_t color;
} ur_roundrect_t;

typedef struct
{
    int x0, y0, x1, y1;
    uint16_t color;
} ur_line_t;

typedef struct
{
    int x, y;
    uint32_t codepoint;   // glyph codepoint
    uint16_t color;
    uint8_t scale;        // 1 = 8px, 2 = 16px, etc.
} ur_char_t;

typedef struct
{
    int x, y, w, h;
    const uint16_t *tex;  // RGB565 sprite data (power-of-two dims)
    int tw, th;           // texture dims (power of two)
    uint8_t flip_x, flip_y;
} ur_sprite_t;

// ---------------------------------------------------------------------------
// Render target: which screen we're currently drawing to.
// ---------------------------------------------------------------------------

typedef enum
{
    UR_TARGET_TOP,
    UR_TARGET_BOTTOM,
} ur_target_t;

// ---------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------

/// Begin drawing to a screen. Clears the command buffers for this screen.
void ur_begin(ur_target_t target);

/// End drawing to a screen: flush all queued commands to the framebuffer.
void ur_end(ur_target_t target);

/// Fill a solid rectangle.
void ur_fill_rect(int x, int y, int w, int h, uint16_t color);

/// Fill a rounded rectangle (r = corner radius in px).
void ur_fill_roundrect(int x, int y, int w, int h, int r, uint16_t color);

/// Draw a 1px line.
void ur_draw_line(int x0, int y0, int x1, int y1, uint16_t color);

/// Draw a single bitmap-font character. Returns the advance width in pixels.
int ur_draw_char(int x, int y, uint32_t codepoint, uint16_t color, uint8_t scale);

/// Draw a NUL-terminated string. Returns the advance width in pixels.
int ur_draw_text(int x, int y, const char *text, uint16_t color, uint8_t scale);

/// Measure text width in pixels without drawing.
int ur_text_width(const char *text, uint8_t scale);

/// Draw a sprite from an RGB565 power-of-two texture.
void ur_draw_sprite(int x, int y, int w, int h,
                    const uint16_t *tex, int tw, int th,
                    uint8_t flip_x, uint8_t flip_y);

/// Get screen dimensions for the current target.
int ur_screen_width(void);
int ur_screen_height(void);

/// Get a pointer to the current target's framebuffer (RGB565, little-endian).
uint16_t *ur_framebuffer(void);

/// Blend a source color over a destination with alpha (0-255). Used by roundrect
/// edges for smooth anti-aliasing.
uint16_t ur_blend_alpha(uint16_t dst, uint16_t src, uint8_t alpha);

/// Set a single pixel in the current target backbuffer.
void ur_set_pixel(int x, int y, uint16_t color);

#ifdef __cplusplus
} // extern "C"
#endif
