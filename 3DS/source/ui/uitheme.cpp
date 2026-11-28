// ============================================================================
// uitheme.cpp — Procedural sprite sheet generation for Nintendo 3DS UI.
//
// Sprites are drawn into a fixed power-of-two RGB565 atlas at init time. No
// external assets, no t3x loader needed. Old 3DS memory footprint < 4 KB.
// ============================================================================

#include "uitheme.h"

#include "uirender.h"
#include <cstring>
#include <cmath>

// ---------------------------------------------------------------------------
// Sprite atlas (single power-of-two texture). 64x64 is enough for all sprites.
// ============================================================================

#define ATLAS_W 64
#define ATLAS_H 64

static uint16_t g_atlas[ATLAS_W * ATLAS_H];

// Layout: each sprite gets a 16x16 cell within the 64x64 atlas.
//   col = id % 4, row = id / 4  ->  cell origin (col*16, row*16)
static const int CELL = 16;

static inline void atlas_clear(void)
{
    std::memset(g_atlas, 0, sizeof(g_atlas));
}

static inline void atlas_put(int cx, int cy, int x, int y, uint16_t color)
{
    int px = cx * CELL + x;
    int py = cy * CELL + y;
    if (px < 0 || px >= ATLAS_W || py < 0 || py >= ATLAS_H) return;
    g_atlas[py * ATLAS_W + px] = color;
}

// ---------------------------------------------------------------------------
// Primitive drawing into atlas (5x7-style but at 16x16 cell scale)
// ============================================================================

static void fill_rect_atlas(int cx, int cy, int x, int y, int w, int h, uint16_t c)
{
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++)
            atlas_put(cx, cy, xx, yy, c);
}

static void fill_roundrect_atlas(int cx, int cy, int x, int y, int w, int h, int r, uint16_t c)
{
    // simple rounded rect via center-distance threshold
    int cx0 = x + w/2, cy0 = y + h/2;
    int rx = w/2 - r, ry = h/2 - r;
    for (int yy = y; yy < y + h; yy++)
    {
        for (int xx = x; xx < x + w; xx++)
        {
            // inside corner zones use circle test, else fill
            bool corner = false;
            if (xx < cx0 - rx && yy < cy0 - ry) corner = true;      // TL
            if (xx > cx0 + rx && yy < cy0 - ry) corner = true;      // TR
            if (xx < cx0 - rx && yy > cy0 + ry) corner = true;      // BL
            if (xx > cx0 + rx && yy > cy0 + ry) corner = true;      // BR
            if (corner)
            {
                int dx = xx - cx0, dy = yy - cy0;
                float d = std::sqrtf((float)(dx*dx)/(float)(w*w/4) +
                                     (float)(dy*dy)/(float)(h*h/4));
                if (d > 1.0f) continue;
            }
            atlas_put(cx, cy, xx, yy, c);
        }
    }
}

static void draw_line_atlas(int cx, int cy, int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = (dx > dy ? dx : -dy) / 2;
    int x = x0, y = y0;
    while (true)
    {
        atlas_put(cx, cy, x, y, c);
        if (x == x1 && y == y1) break;
        int e2 = err;
        if (e2 > -dx) { err -= dy; x += sx; }
        if (e2 <  dy) { err += dx; y += sy; }
    }
}

// ---------------------------------------------------------------------------
// Individual sprite generators
// ============================================================================

// Roblox menu logo: tilted square + two slashes
static void sprite_menu_logo(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    // square outline (rotated look via a diamond-ish box)
    fill_rect_atlas(cx, cy, 3, 3, 10, 10, c);
    fill_rect_atlas(cx, cy, 4, 4, 8, 2, UITHEME_BG_BOTTOM); // inner cut
    fill_rect_atlas(cx, cy, 4, 10, 8, 2, UITHEME_BG_BOTTOM);
    fill_rect_atlas(cx, cy, 4, 4, 2, 8, UITHEME_BG_BOTTOM);
    fill_rect_atlas(cx, cy, 10, 4, 2, 8, UITHEME_BG_BOTTOM);
    // two slashes
    draw_line_atlas(cx, cy, 6, 2, 9, 5, c);
    draw_line_atlas(cx, cy, 9, 2, 6, 5, c);
    draw_line_atlas(cx, cy, 7, 11, 10, 14, c);
    draw_line_atlas(cx, cy, 10, 11, 7, 14, c);
}

// Speech bubble (chat)
static void sprite_chat(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    fill_roundrect_atlas(cx, cy, 2, 3, 12, 8, 3, c);
    // tail
    atlas_put(cx, cy, 5, 11, c);
    atlas_put(cx, cy, 6, 11, c);
    atlas_put(cx, cy, 5, 12, c);
}

// Smiley face (emote)
static void sprite_emote(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    // head circle
    fill_roundrect_atlas(cx, cy, 2, 2, 12, 12, 6, c);
    // eyes
    atlas_put(cx, cy, 5, 6, c);
    atlas_put(cx, cy, 6, 6, c);
    atlas_put(cx, cy, 9, 6, c);
    atlas_put(cx, cy, 10, 6, c);
    // smile
    atlas_put(cx, cy, 6, 9, c);
    atlas_put(cx, cy, 7, 10, c);
    atlas_put(cx, cy, 8, 10, c);
    atlas_put(cx, cy, 9, 9, c);
}

// Player list icon (head + shoulders)
static void sprite_player(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    fill_roundrect_atlas(cx, cy, 5, 2, 6, 6, 3, c);   // head
    fill_rect_atlas(cx, cy, 2, 8, 12, 4, c);          // shoulders
}

// Three dots (more)
static void sprite_more(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    for (int i = 0; i < 3; i++)
    {
        atlas_put(cx, cy, 7 + i*4, 8, c);
        atlas_put(cx, cy, 7 + i*4, 9, c);
    }
}

// Crosshair (camera lock)
static void sprite_crosshair(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    draw_line_atlas(cx, cy, 7, 3, 7, 13, c);
    draw_line_atlas(cx, cy, 3, 7, 13, 7, c);
    fill_rect_atlas(cx, cy, 6, 6, 4, 4, UITHEME_BG_BOTTOM); // center hole
}

// Camera (screenshot)
static void sprite_camera(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    fill_rect_atlas(cx, cy, 3, 4, 10, 6, c);          // body
    fill_rect_atlas(cx, cy, 4, 5, 8, 4, UITHEME_BG_BOTTOM); // lens cut
    atlas_put(cx, cy, 7, 11, c);                      // button
    atlas_put(cx, cy, 8, 11, c);
}

// Record pill (red)
static void sprite_record(int cx, int cy)
{
    uint16_t c = UITHEME_RED;
    fill_roundrect_atlas(cx, cy, 3, 6, 10, 4, 2, c);
    // dot
    atlas_put(cx, cy, 7, 8, c);
    atlas_put(cx, cy, 8, 8, c);
}

// Jump up arrow
static void sprite_jump(int cx, int cy)
{
    uint16_t c = UITHEME_TEXT;
    draw_line_atlas(cx, cy, 7, 11, 7, 5, c);
    draw_line_atlas(cx, cy, 7, 5, 5, 7, c);
    draw_line_atlas(cx, cy, 7, 5, 9, 7, c);
}

// Suitcase (Songs / game action)
static void sprite_suitcase(int cx, int cy)
{
    uint16_t c = UITHEME_BLUE;
    fill_rect_atlas(cx, cy, 3, 4, 10, 8, c);
    fill_rect_atlas(cx, cy, 4, 5, 8, 2, UITHEME_BG_BOTTOM); // handle cut
    fill_rect_atlas(cx, cy, 6, 12, 4, 2, c);                 // latch
}

// Gold coin
static void sprite_coin(int cx, int cy)
{
    uint16_t c = UITHEME_GOLD;
    fill_roundrect_atlas(cx, cy, 3, 3, 10, 10, 5, c);
    // dollar symbol hint
    atlas_put(cx, cy, 6, 6, c);
    atlas_put(cx, cy, 7, 6, c);
    atlas_put(cx, cy, 6, 8, c);
    atlas_put(cx, cy, 7, 8, c);
}

// None / prohibition (red circle + slash)
static void sprite_none(int cx, int cy)
{
    uint16_t c = UITHEME_RED;
    fill_roundrect_atlas(cx, cy, 3, 3, 10, 10, 5, c);
    draw_line_atlas(cx, cy, 3, 3, 12, 12, UITHEME_BG_BOTTOM);
}

// Star badge (verified)
static void sprite_star(int cx, int cy)
{
    uint16_t c = UITHEME_GOLD;
    // simple 5-point star outline
    int pts[10][2] = {
        {8,3},{9,5},{11,5},{9,7},{10,9},{8,8},{6,9},{7,7},{5,5},{7,5}
    };
    for (int i = 0; i < 9; i++)
        draw_line_atlas(cx, cy, pts[i][0], pts[i][1], pts[i+1][0], pts[i+1][1], c);
    draw_line_atlas(cx, cy, pts[9][0], pts[9][1], pts[0][0], pts[0][1], c);
}

// ---------------------------------------------------------------------------
// Sprite cell placement table
// ============================================================================

typedef void (*sprite_fn)(int, int);

static const sprite_fn g_sprite_gens[SPR_MAX] = {
    sprite_menu_logo,  // SPR_MENU_LOGO    cell (0,0)
    sprite_chat,       // SPR_CHAT         cell (1,0)
    sprite_emote,      // SPR_EMOTE        cell (2,0)
    sprite_player,     // SPR_PLAYER       cell (3,0)
    sprite_more,       // SPR_MORE         cell (0,1)
    sprite_crosshair,  // SPR_CROSSHAIR    cell (1,1)
    sprite_camera,     // SPR_CAMERA       cell (2,1)
    sprite_record,     // SPR_RECORD       cell (3,1)
    sprite_jump,       // SPR_JUMP         cell (0,2)
    sprite_suitcase,   // SPR_SUITCASE     cell (1,2)
    sprite_coin,       // SPR_COIN         cell (2,2)
    sprite_none,       // SPR_NONE         cell (3,2)
    sprite_star,       // SPR_STAR         cell (0,3)
};

// ---------------------------------------------------------------------------
// Public API
// ============================================================================

void uitheme_init_sprites(void)
{
    atlas_clear();
    for (int id = 0; id < SPR_MAX; id++)
    {
        int cx = id % 4;
        int cy = id / 4;
        g_sprite_gens[id](cx, cy);
    }
}

void uitheme_shutdown_sprites(void)
{
    std::memset(g_atlas, 0, sizeof(g_atlas));
}

const uint16_t *uitheme_sprite_data(uitheme_sprite_t id, int *tw, int *th)
{
    if (id < 0 || id >= SPR_MAX)
    {
        if (tw) *tw = 0;
        if (th) *th = 0;
        return nullptr;
    }
    // Each sprite lives in its own CELL x CELL sub-rect of the power-of-two
    // atlas. Return a pointer to that cell's origin, with cell dims, so
    // callers draw only the intended sprite (not the whole 64x64 sheet).
    int cx = id % 4;
    int cy = id / 4;
    const uint16_t *cell = &g_atlas[cy * CELL * ATLAS_W + cx * CELL];
    if (tw) *tw = CELL;
    if (th) *th = CELL;
    return cell;
}
