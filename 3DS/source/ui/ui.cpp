// ============================================================================
// ui.cpp — Nintendo 3DS Roblox 2016 UI framework implementation.
//
// Single self-contained module. Reads client state via the UI_SET_* setters,
// renders the active screen each frame, and exposes touch/button input for
// the future client to consume.
// ============================================================================

#include "ui.h"

#include "uirender.h"
#include "uitheme.h"

#include <3ds.h>
#include <cstring>
#include <cstdio>
#include <cmath>

// ---------------------------------------------------------------------------
// Old / New 3DS detection
// ============================================================================

static bool g_is_new3ds = false;

// ---------------------------------------------------------------------------
// Persistent client state (set by the future client via UI_SET_* functions)
// ============================================================================

static int   g_health = 100;
static long long g_currency = 1000000;
static int   g_fps = 60;
static char  g_status[128] = "Walk into an elevator to start";
static char  g_toast[128] = "";
static int   g_toast_ttl = 0;   // frames remaining

// Chat lines (ring buffer, fade out)
#define MAX_CHAT 8
static char g_chat_speaker[MAX_CHAT][32];
static char g_chat_text[MAX_CHAT][64];
static int  g_chat_alpha[MAX_CHAT];   // 0..255
static int  g_chat_count = 0;
static int  g_chat_head = 0;

// Leaderboard
#define MAX_LEADERBOARD 16
static char g_lb_names[MAX_LEADERBOARD][32];
static int  g_lb_wins[MAX_LEADERBOARD];
static bool g_lb_verified[MAX_LEADERBOARD];
static int  g_lb_stars[MAX_LEADERBOARD];
static int  g_lb_count = 0;

// Hotbar
static int g_hotbar_selected = 0;   // 0-based slot, -1 = none

// ---------------------------------------------------------------------------
// Screen / overlay state
// ============================================================================

typedef enum
{
    SCREEN_HUD,          // in-game HUD (top + bottom touch)
    SCREEN_PAUSE,        // escape / pause menu overlay
    SCREEN_AVATAR,       // avatar editor
    SCREEN_CLASSIC,      // classic 2010-era alternate HUD
    SCREEN_MAINMENU,     // main menu / game list
    SCREEN_LOADING,      // "Joining server..." spinner
} uiscreen_t;

static uiscreen_t g_screen = SCREEN_HUD;
static bool g_classic_hud = false;

// ---------------------------------------------------------------------------
// Animation / tween state
// ============================================================================

static float g_overlay_alpha = 0.0f;   // 0..1 for menu open/close tween
static bool  g_overlay_opening = false;
static bool  g_overlay_closing = false;

// Frame timing
static u64 g_frame_start = 0;
static int g_frame_ms = 0;

// ---------------------------------------------------------------------------
// Button repeat / debounce helpers
// ============================================================================

static u32 g_prev_keys = 0;

static inline bool key_just_pressed(u32 key)
{
    u32 cur = hidKeysHeld();
    bool pressed = (cur & key) && !(g_prev_keys & key);
    return pressed;
}

// ---------------------------------------------------------------------------
// Screen rect helpers
// ============================================================================

static inline bool pt_in_rect(int px, int py, int x, int y, int w, int h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

// ---------------------------------------------------------------------------
// Button / touch target registration (for hit testing)
// ============================================================================

#define MAX_TOUCH_TARGETS 64
static struct
{
    int x, y, w, h;
    int id;          // user-defined button id
    bool active;     // highlighted this frame
} g_targets[MAX_TOUCH_TARGETS];
static int g_target_count = 0;

static void touch_begin(void)
{
    g_target_count = 0;
}

static void touch_register(int x, int y, int w, int h, int id)
{
    if (g_target_count >= MAX_TOUCH_TARGETS) return;
    g_targets[g_target_count].x = x;
    g_targets[g_target_count].y = y;
    g_targets[g_target_count].w = w;
    g_targets[g_target_count].h = h;
    g_targets[g_target_count].id = id;
    g_targets[g_target_count].active = false;
    g_target_count++;
}

/// Return the id of the touch target under (px,py), or -1.
static int touch_hit(int px, int py)
{
    for (int i = 0; i < g_target_count; i++)
    {
        if (pt_in_rect(px, py, g_targets[i].x, g_targets[i].y,
                       g_targets[i].w, g_targets[i].h))
        {
            g_targets[i].active = true;
            return g_targets[i].id;
        }
    }
    return -1;
}

// ============================================================================
// Initialization / lifecycle
// ============================================================================

bool ui_init(void)
{
    g_is_new3ds = aptIsNew3DS() != 0;

    uitheme_init_sprites();

    // Default fake state so the UI is navigable without any client.
    g_health = 100;
    g_currency = 1000000;
    g_fps = 60;
    std::strncpy(g_status, "Walk into an elevator to start", sizeof(g_status) - 1);
    g_status[sizeof(g_status) - 1] = 0;

    g_prev_keys = hidKeysHeld();
    g_screen = SCREEN_HUD;
    g_overlay_alpha = 0.0f;

    return true;
}

void ui_shutdown(void)
{
    uitheme_shutdown_sprites();
}

void ui_begin_frame(void)
{
    g_frame_start = svcGetSystemTick();
    touch_begin();
    ur_begin(UR_TARGET_TOP);
}

void ui_end_frame(void)
{
    // Present top screen (already done in ur_end for the current target).
    // We draw top then bottom in the screen implementations, calling
    // ur_end per target inside each screen draw function.

    // Update FPS estimate
    u64 now = svcGetSystemTick();
    u64 elapsed = now - g_frame_start;
    // ticks are ~268ms per second on ARM11? Use libctru: 1 second = SYSTEM_TICKS_PER_SEC
    g_frame_ms = (int)((elapsed * 1000) / (u64)SYSTEM_TICKS_PER_SEC);
    if (g_frame_ms == 0) g_frame_ms = 1;
    g_fps = 1000 / g_frame_ms;

    g_prev_keys = hidKeysHeld();
}

void ui_update(void)
{
    hidScanInput();

    // Animate overlay alpha
    float step = 0.15f;
    if (g_overlay_opening)
    {
        g_overlay_alpha += step;
        if (g_overlay_alpha >= 1.0f) { g_overlay_alpha = 1.0f; g_overlay_opening = false; }
    }
    else if (g_overlay_closing)
    {
        g_overlay_alpha -= step;
        if (g_overlay_alpha <= 0.0f) { g_overlay_alpha = 0.0f; g_overlay_closing = false; }
    }

    // Decay toast TTL
    if (g_toast_ttl > 0) g_toast_ttl--;

    // Fade chat lines
    for (int i = 0; i < MAX_CHAT; i++)
    {
        if (g_chat_alpha[i] > 0)
        {
            g_chat_alpha[i] -= 12; // fade step per frame
            if (g_chat_alpha[i] < 0) g_chat_alpha[i] = 0;
        }
    }
}

bool ui_is_overlay_open(void)
{
    return g_screen == SCREEN_PAUSE || g_screen == SCREEN_AVATAR ||
           g_screen == SCREEN_MAINMENU || g_screen == SCREEN_LOADING;
}

bool ui_is_pause_open(void)      { return g_screen == SCREEN_PAUSE; }
bool ui_is_avatar_open(void)     { return g_screen == SCREEN_AVATAR; }
bool ui_is_main_menu_open(void)  { return g_screen == SCREEN_MAINMENU; }

void ui_open_pause_menu(void)
{
    if (g_screen == SCREEN_PAUSE) return;
    g_screen = SCREEN_PAUSE;
    g_overlay_opening = true;
    g_overlay_closing = false;
    g_overlay_alpha = 0.0f;
}

void ui_close_pause_menu(void)
{
    if (g_screen != SCREEN_PAUSE) return;
    g_overlay_closing = true;
    g_overlay_opening = false;
    // actual switch happens when alpha hits 0 (handled in draw/next frame)
    if (g_overlay_alpha <= 0.0f) g_screen = SCREEN_HUD;
}

void ui_open_avatar_editor(void)
{
    g_screen = SCREEN_AVATAR;
    g_overlay_opening = true;
    g_overlay_closing = false;
    g_overlay_alpha = 0.0f;
}

void ui_close_avatar_editor(void)
{
    if (g_screen != SCREEN_AVATAR) return;
    g_overlay_closing = true;
    g_overlay_opening = false;
    if (g_overlay_alpha <= 0.0f) g_screen = SCREEN_HUD;
}

void ui_open_main_menu(void)
{
    g_screen = SCREEN_MAINMENU;
    g_overlay_opening = true;
    g_overlay_closing = false;
    g_overlay_alpha = 0.0f;
}

void ui_close_main_menu(void)
{
    if (g_screen != SCREEN_MAINMENU) return;
    g_overlay_closing = true;
    g_overlay_opening = false;
    if (g_overlay_alpha <= 0.0f) g_screen = SCREEN_HUD;
}

void ui_toggle_classic_hud(void)
{
    g_classic_hud = !g_classic_hud;
    g_screen = g_classic_hud ? SCREEN_CLASSIC : SCREEN_HUD;
}

bool ui_is_classic_hud(void) { return g_classic_hud; }

// ---------------------------------------------------------------------------
// Client state setters
// ============================================================================

void ui_set_health(int health)
{
    if (health < 0) health = 0;
    if (health > 100) health = 100;
    g_health = health;
}

void ui_set_currency(long long amount)
{
    g_currency = amount;
}

void ui_set_fps(int fps)
{
    g_fps = fps;
}

void ui_add_chat_message(const char *speaker, const char *message)
{
    if (!message) return;
    int slot = g_chat_head;
    g_chat_head = (g_chat_head + 1) % MAX_CHAT;
    if (g_chat_count < MAX_CHAT) g_chat_count++;

    if (speaker)
        std::snprintf(g_chat_speaker[slot], sizeof(g_chat_speaker[slot]), "%s", speaker);
    else
        g_chat_speaker[slot][0] = 0;
    std::snprintf(g_chat_text[slot], sizeof(g_chat_text[slot]), "%s", message);
    g_chat_alpha[slot] = 255;
}

void ui_set_status_message(const char *message)
{
    if (!message) return;
    std::snprintf(g_status, sizeof(g_status), "%s", message);
}

void ui_set_leaderboard(const char * const *names,
                        const int *wins,
                        const bool *verified,
                        const int *stars,
                        int count)
{
    if (count > MAX_LEADERBOARD) count = MAX_LEADERBOARD;
    g_lb_count = count;
    for (int i = 0; i < count; i++)
    {
        std::snprintf(g_lb_names[i], sizeof(g_lb_names[i]), "%s",
                      names ? names[i] : "Player");
        g_lb_wins[i] = wins ? wins[i] : 0;
        g_lb_verified[i] = verified ? verified[i] : false;
        g_lb_stars[i] = stars ? stars[i] : 0;
    }
}

void ui_set_hotbar_selected(int slot)
{
    g_hotbar_selected = slot;
}

void ui_show_toast(const char *text)
{
    if (!text) return;
    std::snprintf(g_toast, sizeof(g_toast), "%s", text);
    g_toast_ttl = 120; // ~2 seconds at 60fps
}

// ---------------------------------------------------------------------------
// Input query
// ============================================================================

void ui_get_move_stick(float *dx, float *dy)
{
    circlePosition pos;
    hidCircleRead(&pos);
    float mx = pos.dx / 156.0f;
    float my = pos.dy / 156.0f;
    if (mx > 1.0f) mx = 1.0f; if (mx < -1.0f) mx = -1.0f;
    if (my > 1.0f) my = 1.0f; if (my < -1.0f) my = -1.0f;
    if (dx) *dx = mx;
    if (dy) *dy = my;
}

bool ui_jump_pressed(void)     { return key_just_pressed(KEY_A); }
bool ui_start_pressed(void)    { return key_just_pressed(KEY_START); }
bool ui_l_pressed(void)        { return key_just_pressed(KEY_L); }
bool ui_r_pressed(void)        { return key_just_pressed(KEY_R); }

bool ui_is_new3ds(void) { return g_is_new3ds; }

// ---------------------------------------------------------------------------
// Low-level pixel helpers (operate on current backbuffer)
// Forward-declared so screen drawing functions can use them.
// Definitions appear at the end of this file.
// ============================================================================

static inline void set_pixel_impl(int x, int y, uint16_t color);
static inline void draw_line_atlas_impl(int x0, int y0, int x1, int y1, uint16_t c);
static inline void draw_circle_impl(int cx, int cy, int r, uint16_t c);
static int touch_hit_impl(int x, int y, int w, int h, int id);

// ============================================================================
// Screen drawing helpers
// ============================================================================

// Outline text: draw darker offset copy then main text.
static void draw_outlined_text(int x, int y, const char *text,
                               uint16_t color, uint16_t outline, uint8_t scale)
{
    ur_draw_text(x + 1, y + 1, text, outline, scale);
    ur_draw_text(x, y, text, color, scale);
}

// Health bar (top right)
static void draw_health_bar(int x, int y, int w, int h, int health)
{
    // background
    ur_fill_rect(x, y, w, h, ur_rgb565(40, 40, 50));
    // fill
    int fill = (w * health) / 100;
    if (fill > 0) ur_fill_rect(x, y, fill, h, UITHEME_GREEN);
    // border
    ur_draw_line(x, y, x + w - 1, y, UITHEME_TEXT_DIM);
    ur_draw_line(x, y + h - 1, x + w - 1, y + h - 1, UITHEME_TEXT_DIM);
    ur_draw_line(x, y, x, y + h - 1, UITHEME_TEXT_DIM);
    ur_draw_line(x + w - 1, y, x + w - 1, y + h - 1, UITHEME_TEXT_DIM);
}

// Top row buttons (menu / chat / emote)
static void draw_top_buttons(int x, int y, int size, bool highlighted)
{
    uint16_t bg = highlighted ? ur_rgb565(60, 70, 90) : UITHEME_PANEL;
    ur_fill_roundrect(x, y, size, size, 6, bg);
    ur_draw_line(x, y, x + size - 1, y, UITHEME_PANEL_BORDER);
    ur_draw_line(x, y, x, y + size - 1, UITHEME_PANEL_BORDER);

    int tw, th;
    const uint16_t *tex = uitheme_sprite_data(SPR_MENU_LOGO, &tw, &th);
    int spr = size / 2;
    ur_draw_sprite(x + (size - spr) / 2, y + (size - spr) / 2,
                   spr, spr, tex, tw, th, 0, 0);
}

static void draw_chat_button(int x, int y, int size)
{
    ur_fill_roundrect(x, y, size, size, 6, UITHEME_PANEL);
    int tw, th;
    const uint16_t *tex = uitheme_sprite_data(SPR_CHAT, &tw, &th);
    int spr = size / 2;
    ur_draw_sprite(x + (size - spr) / 2, y + (size - spr) / 2,
                   spr, spr, tex, tw, th, 0, 0);
}

static void draw_emote_button(int x, int y, int size)
{
    ur_fill_roundrect(x, y, size, size, 6, UITHEME_PANEL);
    int tw, th;
    const uint16_t *tex = uitheme_sprite_data(SPR_EMOTE, &tw, &th);
    int spr = size / 2;
    ur_draw_sprite(x + (size - spr) / 2, y + (size - spr) / 2,
                   spr, spr, tex, tw, th, 0, 0);
}

// ---------------------------------------------------------------------------
// (1) In-game HUD
// ============================================================================

static void draw_hud_top(void)
{
    ur_begin(UR_TARGET_TOP);
    // background already cleared to black by ur_begin

    int w = ur_screen_width();   // 400
    int h = ur_screen_height();  // 240

    int btn = g_is_new3ds ? 44 : UITHEME_BTN_SIZE;
    int gap = 8;
    int x = UITHEME_PAD;
    int y = UITHEME_PAD;

    // Top-left: menu logo, chat, emote buttons
    touch_register(x, y, btn, btn, 100); // menu
    draw_top_buttons(x, y, btn, false);
    x += btn + gap;
    touch_register(x, y, btn, btn, 101); // chat
    draw_chat_button(x, y, btn);
    x += btn + gap;
    touch_register(x, y, btn, btn, 102); // emote
    draw_emote_button(x, y, btn);

    // Top-right: health bar
    int hb_w = g_is_new3ds ? 120 : 100;
    int hb_h = 14;
    int hb_x = w - hb_w - UITHEME_PAD;
    int hb_y = UITHEME_PAD + 6;
    draw_health_bar(hb_x, hb_y, hb_w, hb_h, g_health);

    // Centered status message (top middle) with dark outline
    draw_outlined_text(w / 2 - ur_text_width(g_status, 1) / 2, 30,
                       g_status, UITHEME_TEXT, UITHEME_OUTLINE, 1);

    // Leaderboard panel under health bar (right side)
    int lb_x = hb_x;
    int lb_y = hb_y + hb_h + 10;
    int lb_w = hb_w;
    int lb_row_h = 16;
    ur_fill_roundrect(lb_x, lb_y, lb_w, 6 + g_lb_count * lb_row_h, 8, UITHEME_PANEL);
    ur_draw_line(lb_x, lb_y, lb_x + lb_w - 1, lb_y, UITHEME_PANEL_BORDER);
    ur_draw_line(lb_x, lb_y + 6 + g_lb_count * lb_row_h - 1,
                 lb_x + lb_w - 1, lb_y + 6 + g_lb_count * lb_row_h - 1, UITHEME_PANEL_BORDER);
    // header
    ur_draw_text(lb_x + 8, lb_y + 2, "People", UITHEME_TEXT_DIM, 1);
    ur_draw_text(lb_x + lb_w - 40, lb_y + 2, "Wins", UITHEME_TEXT_DIM, 1);
    for (int i = 0; i < g_lb_count; i++)
    {
        int ry = lb_y + 6 + i * lb_row_h;
        int sx = lb_x + 8;
        // verified badge
        if (g_lb_verified[i])
        {
            int tw, th;
            const uint16_t *tex = uitheme_sprite_data(SPR_STAR, &tw, &th);
            ur_draw_sprite(sx, ry - 1, 10, 10, tex, tw, th, 0, 0);
            sx += 14;
        }
        else if (g_lb_stars[i] > 0)
        {
            int tw, th;
            const uint16_t *tex = uitheme_sprite_data(SPR_STAR, &tw, &th);
            ur_draw_sprite(sx, ry - 1, 10, 10, tex, tw, th, 0, 0);
            sx += 14;
        }
        ur_draw_text(sx, ry, g_lb_names[i], UITHEME_TEXT, 1);
        char wins[16];
        std::snprintf(wins, sizeof(wins), "%d", g_lb_wins[i]);
        ur_draw_text(lb_x + lb_w - 30 - ur_text_width(wins, 1), ry, wins,
                     UITHEME_TEXT_DIM, 1);
    }

    // Fading chat lines on left side
    int cy = h - 40;
    for (int i = 0; i < g_chat_count; i++)
    {
        int slot = (g_chat_head + i) % MAX_CHAT;
        int a = g_chat_alpha[slot];
        if (a <= 0) continue;
        // compute color with alpha
        uint16_t speaker_col = ur_blend_alpha(UITHEME_BLUE, UITHEME_BLUE, (uint8_t)a);
        uint16_t text_col = ur_blend_alpha(UITHEME_TEXT, UITHEME_TEXT, (uint8_t)a);
        int cxpos = UITHEME_PAD;
        if (g_chat_speaker[slot][0])
        {
            ur_draw_text(cxpos, cy, g_chat_speaker[slot], speaker_col, 1);
            cxpos += ur_text_width(g_chat_speaker[slot], 1) + 4;
            ur_draw_text(cxpos, cy, ": ", text_col, 1);
            cxpos += ur_text_width(": ", 1);
        }
        ur_draw_text(cxpos, cy, g_chat_text[slot], text_col, 1);
        cy -= 14;
    }

    // Toast messages on left (above chat)
    if (g_toast_ttl > 0 && g_toast[0])
    {
        uint16_t tcol = ur_blend_alpha(UITHEME_GOLD, UITHEME_GOLD, 255);
        ur_draw_text(UITHEME_PAD, h - 70, g_toast, tcol, 1);
    }

    ur_end(UR_TARGET_TOP);
}

static void draw_hud_bottom(void)
{
    ur_begin(UR_TARGET_BOTTOM);
    // navy background + dot grid
    int w = ur_screen_width();   // 320
    int h = ur_screen_height();  // 240

    // dot grid
    for (int gy = 8; gy < h; gy += 20)
        for (int gx = 8; gx < w; gx += 20)
            set_pixel_impl(gx, gy, ur_rgb565(30, 40, 60));

    // hint text
    ur_draw_text(w / 2 - ur_text_width("Drag to look", 1) / 2, 40,
                 "Drag to look", UITHEME_TEXT_DIM, 1);
    ur_draw_text(w / 2 - ur_text_width("L / R turn - D-Pad zoom", 1) / 2, 54,
                 "L / R turn - D-Pad zoom", UITHEME_TEXT_GRAY, 1);

    int btn = g_is_new3ds ? 44 : 40;
    int gap = 8;
    int x = UITHEME_PAD;
    int y = UITHEME_PAD + 70;

    // Top row left: menu/chat/emote
    touch_register(x, y, btn, btn, 200);
    draw_top_buttons(x, y, btn, false);
    x += btn + gap;
    touch_register(x, y, btn, btn, 201);
    draw_chat_button(x, y, btn);
    x += btn + gap;
    touch_register(x, y, btn, btn, 202);
    draw_emote_button(x, y, btn);

    // Top row right: player-list, more (with badge)
    int pr = w - btn - UITHEME_PAD;
    touch_register(pr, y, btn, btn, 203); // player list
    draw_chat_button(pr, y, btn); // reuse player icon look
    int mr = pr - btn - gap;
    touch_register(mr, y, btn, btn, 204); // more
    draw_top_buttons(mr, y, btn, false);
    // notification badge (red/green count)
    int badge = 3; // fake count
    if (badge > 0)
    {
        char btxt[4];
        std::snprintf(btxt, sizeof(btxt), "%d", badge);
        int bw = ur_text_width(btxt, 1) + 6;
        int bx = mr + btn - bw;
        int by = y + 4;
        ur_fill_roundrect(bx, by, bw, 10, 5, UITHEME_RED);
        ur_draw_text(bx + 3, by + 2, btxt, UITHEME_TEXT, 1);
    }

    // Under that on right: camera-lock, screenshot, record pill
    int cy = y + btn + 12;
    int cw = 36, ch = 36;
    int cxpos = w - cw - UITHEME_PAD;
    touch_register(cxpos, cy, cw, ch, 205); // camera lock
    ur_fill_roundrect(cxpos, cy, cw, ch, 8, UITHEME_PANEL);
    {
        int tw, th;
        const uint16_t *tex = uitheme_sprite_data(SPR_CROSSHAIR, &tw, &th);
        ur_draw_sprite(cxpos + (cw - 16) / 2, cy + (ch - 16) / 2, 16, 16,
                       tex, tw, th, 0, 0);
    }
    cxpos -= cw + gap;
    touch_register(cxpos, cy, cw, ch, 206); // screenshot
    ur_fill_roundrect(cxpos, cy, cw, ch, 8, UITHEME_PANEL);
    {
        int tw, th;
        const uint16_t *tex = uitheme_sprite_data(SPR_CAMERA, &tw, &th);
        ur_draw_sprite(cxpos + (cw - 16) / 2, cy + (ch - 16) / 2, 16, 16,
                       tex, tw, th, 0, 0);
    }
    cxpos -= cw + gap;
    // record pill (red) with elapsed time
    int rw = 70, rh = 30;
    int rxpos = cxpos - rw - gap;
    touch_register(rxpos, cy, rw, rh, 207); // record
    ur_fill_roundrect(rxpos, cy, rw, rh, rh / 2, UITHEME_RED);
    {
        int tw, th;
        const uint16_t *tex = uitheme_sprite_data(SPR_RECORD, &tw, &th);
        ur_draw_sprite(rxpos + 6, cy + (rh - 12) / 2, 12, 12, tex, tw, th, 0, 0);
    }
    char timetxt[16];
    std::snprintf(timetxt, sizeof(timetxt), "0:01");
    ur_draw_text(rxpos + 24, cy + (rh - 8) / 2, timetxt, UITHEME_TEXT, 1);

    // Bottom-right: large circular jump button + blue action button
    int jr = g_is_new3ds ? UITHEME_JUMP_R : 36;
    int jx = w - jr - UITHEME_PAD;
    int jy = h - jr - UITHEME_PAD;
    touch_register(jx, jy, jr * 2, jr * 2, 208); // jump
    // translucent circle (filled approx)
    for (int dy = -jr; dy <= jr; dy++)
        for (int dx = -jr; dx <= jr; dx++)
            if (dx*dx + dy*dy <= jr*jr)
                set_pixel_impl(jx + jr + dx, jy + jr + dy, UITHEME_TRANSLUCENT);
    ur_draw_line(jx + jr, jy, jx + jr, jy + jr * 2, UITHEME_TEXT_DIM); // crosshair hint
    // up arrow
    {
        int ax = jx + jr, ay = jy + jr - 10;
        draw_line_atlas_impl(ax, ay - 8, ax, ay + 8, UITHEME_TEXT);
        draw_line_atlas_impl(ax - 6, ay + 2, ax, ay + 8, UITHEME_TEXT);
        draw_line_atlas_impl(ax + 6, ay + 2, ax, ay + 8, UITHEME_TEXT);
    }
    ur_draw_text(jx + jr - ur_text_width("Jump", 1) / 2, jy + jr + 10,
                 "Jump", UITHEME_TEXT, 1);

    // Blue action button next to jump (Songs)
    int ab = 44;
    int ax2 = jx - ab - gap;
    int ay2 = h - ab - UITHEME_PAD;
    touch_register(ax2, ay2, ab, ab, 209); // action
    ur_fill_roundrect(ax2, ay2, ab, ab, 10, UITHEME_BLUE);
    {
        int tw, th;
        const uint16_t *tex = uitheme_sprite_data(SPR_SUITCASE, &tw, &th);
        ur_draw_sprite(ax2 + (ab - 16) / 2, ay2 + (ab - 16) / 2, 16, 16,
                       tex, tw, th, 0, 0);
    }

    // Bottom-left: currency pill + FPS
    int tw, th;
    const uint16_t *coin_tex = uitheme_sprite_data(SPR_COIN, &tw, &th);
    int cw2 = 110, ch2 = 30;
    int cx2 = UITHEME_PAD;
    int cy2 = h - ch2 - UITHEME_PAD;
    touch_register(cx2, cy2, cw2, ch2, 210); // currency pill
    ur_fill_roundrect(cx2, cy2, cw2, ch2, ch2 / 2, UITHEME_PANEL);
    ur_draw_sprite(cx2 + 8, cy2 + (ch2 - 14) / 2, 14, 14, coin_tex, tw, th, 0, 0);
    char curtxt[32];
    std::snprintf(curtxt, sizeof(curtxt), "%lld", g_currency);
    ur_draw_text(cx2 + 30, cy2 + 8, curtxt, UITHEME_TEXT, 1);

    char fps_txt[16];
    std::snprintf(fps_txt, sizeof(fps_txt), "FPS %d", g_fps);
    int fw = ur_text_width(fps_txt, 1);
    ur_draw_text(cx2 + cw2 - fw - 6, cy2 + 10, fps_txt, UITHEME_TEXT_GRAY, 1);

    ur_end(UR_TARGET_BOTTOM);
}

// ---------------------------------------------------------------------------
// Pause menu (3)
// ============================================================================

static void draw_pause_menu(void)
{
    // Draw dimmed HUD behind
    draw_hud_top();
    draw_hud_bottom();

    int w = 400, h = 240;
    int mw = 260, mh = 170;
    int mx = (w - mw) / 2;
    int my = (h - mh) / 2;

    // overlay dim
    ur_fill_rect(0, 0, w, h, ur_rgb565(0, 0, 0));
    // Note: ur_begin already cleared; the dim is drawn on top in the top pass.
    // For simplicity we redraw panel only on top screen; bottom stays HUD.

    // Re-draw top with dim + panel
    ur_begin(UR_TARGET_TOP);
    ur_fill_rect(0, 0, w, h, ur_rgb565(0, 0, 0));
    ur_fill_roundrect(mx, my, mw, mh, 12, UITHEME_PANEL);
    ur_draw_line(mx, my, mx + mw - 1, my, UITHEME_PANEL_BORDER);
    ur_draw_line(mx, my + mh - 1, mx + mw - 1, my + mh - 1, UITHEME_PANEL_BORDER);
    ur_draw_line(mx, my, mx, my + mh - 1, UITHEME_PANEL_BORDER);
    ur_draw_line(mx + mw - 1, my, mx + mw - 1, my + mh - 1, UITHEME_PANEL_BORDER);

    ur_draw_text(mx + 24, my + 16, "PAUSED", UITHEME_TEXT, 2);

    const char *items[] = { "Resume", "Reset Character", "Settings", "Leave Game" };
    int item_h = 40;
    int item_y = my + 60;
    for (int i = 0; i < 4; i++)
    {
        int iy = item_y + i * item_h;
        bool hover = touch_hit_impl(mx + 40, iy, mw - 80, item_h, 300 + i) == (300 + i);
        (void)hover;
        ur_fill_roundrect(mx + 40, iy, mw - 80, item_h - 8, 8,
                          hover ? ur_rgb565(50, 60, 80) : UITHEME_TRANSLUCENT);
        ur_draw_text(mx + 60, iy + 10, items[i], UITHEME_TEXT, 1);
    }

    ur_end(UR_TARGET_TOP);
}

// ---------------------------------------------------------------------------
// Avatar editor (4)
// ============================================================================

static void draw_avatar_editor(void)
{
    // Top screen: character preview in a simple room
    ur_begin(UR_TARGET_TOP);
    int w = 400, h = 240;
    ur_fill_rect(0, 0, w, h, ur_rgb565(30, 40, 60)); // room bg

    // shelves
    ur_fill_rect(0, 160, 400, 8, ur_rgb565(80, 70, 50));
    ur_fill_rect(0, 40, 8, 120, ur_rgb565(80, 70, 50));
    ur_fill_rect(392, 40, 8, 120, ur_rgb565(80, 70, 50));

    // character preview square (black preview square on left per spec)
    int pw = 100, ph = 140;
    int px = 40, py = 40;
    ur_fill_rect(px, py, pw, ph, ur_rgb565(20, 20, 24)); // black preview
    ur_draw_line(px, py, px + pw - 1, py, UITHEME_TEXT_DIM);
    ur_draw_line(px, py + ph - 1, px + pw - 1, py + ph - 1, UITHEME_TEXT_DIM);
    ur_draw_line(px, py, px, py + ph - 1, UITHEME_TEXT_DIM);
    ur_draw_line(px + pw - 1, py, px + pw - 1, py + ph - 1, UITHEME_TEXT_DIM);
    // simple stick figure inside
    ur_draw_line(px + pw/2, py + 20, px + pw/2, py + 80, UITHEME_TEXT);     // body
    draw_circle_impl(px + pw/2, py + 30, 14, UITHEME_TEXT);                   // head
    ur_draw_line(px + pw/2, py + 40, px + pw/2 - 30, py + 60, UITHEME_TEXT); // arm L
    ur_draw_line(px + pw/2, py + 40, px + pw/2 + 30, py + 60, UITHEME_TEXT); // arm R
    ur_draw_line(px + pw/2, py + 80, px + pw/2 - 30, py + 120, UITHEME_TEXT); // leg L
    ur_draw_line(px + pw/2, py + 80, px + pw/2 + 30, py + 120, UITHEME_TEXT); // leg R

    ur_draw_text(px, py + ph + 8, "Avatar Preview", UITHEME_TEXT_DIM, 1);
    ur_end(UR_TARGET_TOP);

    // Bottom screen: tabs + item grid
    ur_begin(UR_TARGET_BOTTOM);
    w = 320; h = 240;
    ur_fill_rect(0, 0, w, h, ur_rgb565(10, 14, 26)); // dark blue starry bg

    // starry texture hint (few dots)
    for (int i = 0; i < 30; i++)
    {
        int sx = (i * 37) % w;
        int sy = (i * 73) % h;
        set_pixel_impl(sx, sy, UITHEME_TEXT_DIM);
    }

    // tabs: BACK, HATS, COLORS, CLOTHES
    const char *tabs[] = { "BACK", "HATS", "COLORS", "CLOTHES" };
    int tab_w = 60, tab_h = 30;
    int tab_x = UITHEME_PAD;
    int tab_y = UITHEME_PAD;
    for (int i = 0; i < 4; i++)
    {
        bool sel = (i == 0); // BACK selected by default
        touch_register(tab_x, tab_y, tab_w, tab_h, 400 + i);
        ur_fill_roundrect(tab_x, tab_y, tab_w, tab_h, 8,
                          sel ? UITHEME_BLUE : UITHEME_PANEL);
        ur_draw_text(tab_x + tab_w/2 - ur_text_width(tabs[i], 1)/2,
                     tab_y + 8, tabs[i], sel ? UITHEME_TEXT : UITHEME_TEXT_DIM, 1);
        tab_x += tab_w + 8;
    }

    // scrollable grid of item tiles (under tabs)
    int grid_y = tab_y + tab_h + 10;
    int tile = 44, gap = 6;
    int cols = (w - 2 * UITHEME_PAD) / (tile + gap);
    if (cols < 1) cols = 1;
    int gx = UITHEME_PAD;
    int gy = grid_y;
    for (int i = 0; i < 8; i++)
    {
        touch_register(gx, gy, tile, tile, 500 + i);
        bool sel = (i == 0);
        ur_fill_roundrect(gx, gy, tile, tile, 6,
                          sel ? UITHEME_GREEN : UITHEME_PANEL);
        if (i == 0)
        {
            // "none" tile with red prohibition symbol
            int tw, th;
            const uint16_t *tex = uitheme_sprite_data(SPR_NONE, &tw, &th);
            ur_draw_sprite(gx + (tile - 20) / 2, gy + (tile - 20) / 2, 20, 20,
                           tex, tw, th, 0, 0);
        }
        else
        {
            // placeholder icon thumbnail
            ur_fill_rect(gx + 12, gy + 12, 20, 20, UITHEME_TEXT_DIM);
        }
        gx += tile + gap;
        if (gx + tile > w - UITHEME_PAD) { gx = UITHEME_PAD; gy += tile + gap; }
    }

    ur_draw_text(UITHEME_PAD, h - 30, "Saved to sdmc:/3ds/roblox2016/avatar.cfg",
                 UITHEME_TEXT_GRAY, 1);
    ur_end(UR_TARGET_BOTTOM);
}

// ---------------------------------------------------------------------------
// (5) Classic alternate HUD + (6) Main menu / game list
// ============================================================================

static void draw_classic_hud(void)
{
    // Plain dark gray textured bottom screen + Leave arrow + backpack + collapse + help + zoom
    ur_begin(UR_TARGET_TOP);
    ur_fill_rect(0, 0, 400, 240, ur_rgb565(40, 40, 45));
    ur_draw_text(160, 100, "CLASSIC HUD (2010 style)", UITHEME_TEXT, 1);
    ur_end(UR_TARGET_TOP);

    ur_begin(UR_TARGET_BOTTOM);
    ur_fill_rect(0, 0, 320, 240, ur_rgb565(60, 60, 70));
    // Leave arrow button bottom-left
    ur_fill_roundrect(10, 190, 60, 30, 8, UITHEME_RED);
    ur_draw_text(28, 200, "Leave", UITHEME_TEXT, 1);
    // backpack tool button left
    ur_fill_roundrect(10, 140, 44, 44, 8, UITHEME_PANEL);
    // collapse << top-right
    ur_fill_roundrect(260, 10, 30, 24, 6, UITHEME_PANEL);
    ur_draw_text(266, 16, "<<", UITHEME_TEXT, 1);
    // help ?
    ur_fill_roundrect(260, 40, 30, 24, 6, UITHEME_PANEL);
    ur_draw_text(268, 46, "?", UITHEME_TEXT, 1);
    // zoom +/- stacked bottom-right
    ur_fill_roundrect(270, 160, 24, 20, 4, UITHEME_PANEL);
    ur_draw_text(276, 166, "+", UITHEME_TEXT, 1);
    ur_fill_roundrect(270, 185, 24, 20, 4, UITHEME_PANEL);
    ur_draw_text(276, 191, "-", UITHEME_TEXT, 1);
    ur_end(UR_TARGET_BOTTOM);
}

static void draw_main_menu(void)
{
    ur_begin(UR_TARGET_TOP);
    ur_fill_rect(0, 0, 400, 240, UITHEME_BG_TOP);
    // logo
    int tw, th;
    const uint16_t *logo = uitheme_sprite_data(SPR_MENU_LOGO, &tw, &th);
    ur_draw_sprite(400/2 - 40, 40, 80, 80, logo, tw, th, 0, 0);
    ur_draw_text(400/2 - ur_text_width("ROBLOX 2016", 2)/2, 130,
                 "ROBLOX 2016", UITHEME_TEXT, 2);
    ur_end(UR_TARGET_TOP);

    ur_begin(UR_TARGET_BOTTOM);
    ur_fill_rect(0, 0, 320, 240, UITHEME_BG_BOTTOM);
    const char *items[] = { "Play", "Avatar", "Settings" };
    int iy = 60;
    for (int i = 0; i < 3; i++)
    {
        touch_register(80, iy, 160, 40, 600 + i);
        ur_fill_roundrect(80, iy, 160, 40, 10, UITHEME_PANEL);
        ur_draw_text(160 - ur_text_width(items[i], 1)/2, iy + 12, items[i],
                     UITHEME_TEXT, 1);
        iy += 52;
    }
    ur_end(UR_TARGET_BOTTOM);
}

static void draw_loading(void)
{
    ur_begin(UR_TARGET_TOP);
    ur_fill_rect(0, 0, 400, 240, UITHEME_BG_TOP);
    ur_draw_text(200 - ur_text_width("Joining server...", 1)/2, 100,
                 "Joining server...", UITHEME_TEXT, 1);
    // spinner
    static int spin = 0;
    spin = (spin + 1) % 60;
    int cx = 200, cy = 130, r = 14;
    for (int i = 0; i < 8; i++)
    {
        float ang = (i / 8.0f) * 6.283f + (spin / 60.0f) * 6.283f;
        int sx = cx + (int)(r * 0.6f * std::cosf(ang));
        int sy = cy + (int)(r * 0.6f * std::sinf(ang));
        set_pixel_impl(sx, sy, UITHEME_BLUE);
    }
    ur_end(UR_TARGET_TOP);
    ur_begin(UR_TARGET_BOTTOM);
    ur_fill_rect(0, 0, 320, 240, UITHEME_BG_BOTTOM);
    ur_end(UR_TARGET_BOTTOM);
}

// ---------------------------------------------------------------------------
// Low-level pixel helpers (operate on current backbuffer)
// Defined here because g_target (set by ur_begin) selects the active screen.
// ============================================================================

static inline void set_pixel_impl(int x, int y, uint16_t color)
{
    ur_set_pixel(x, y, color);
}

static inline void draw_line_atlas_impl(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = (dx > dy ? dx : -dy) / 2;
    int x = x0, y = y0;
    while (true)
    {
        set_pixel_impl(x, y, c);
        if (x == x1 && y == y1) break;
        int e2 = err;
        if (e2 > -dx) { err -= dy; x += sx; }
        if (e2 <  dy) { err += dx; y += sy; }
    }
}

static inline void draw_circle_impl(int cx, int cy, int r, uint16_t c)
{
    int x = r, y = 0;
    int err = 0;
    while (x >= y)
    {
        set_pixel_impl(cx + x, cy + y, c);
        set_pixel_impl(cx + y, cy + x, c);
        set_pixel_impl(cx - y, cy + x, c);
        set_pixel_impl(cx - x, cy + y, c);
        set_pixel_impl(cx - x, cy - y, c);
        set_pixel_impl(cx - y, cy - x, c);
        set_pixel_impl(cx + y, cy - x, c);
        set_pixel_impl(cx + x, cy - y, c);
        y++;
        err += 1 + 2 * y;
        if (2 * (err - x) + 1 > 0)
        {
            x--;
            err += 1 - 2 * x;
        }
    }
}

// Touch hit impl that doesn't mutate active state (used inside pause menu hover)
static int touch_hit_impl(int x, int y, int w, int h, int id)
{
    // use current touch position read via hid
    touchPosition p;
    hidTouchRead(&p);
    bool active = (hidKeysHeld() & KEY_TOUCH) != 0;
    if (!active) return -1;
    if (pt_in_rect(p.px, p.py, x, y, w, h)) return id;
    return -1;
}

// ---------------------------------------------------------------------------
// Main frame dispatch
// ============================================================================

// ui_begin_frame is called by the client, then ui_draw_frame, then ui_end_frame.
// We split: client calls ui_begin_frame, draws via ui_draw_frame (below), then
// ui_end_frame. But our public API has ui_begin_frame/end_frame only. To keep
// it simple, ui_draw_frame is called between them by the client.

void ui_draw_frame(void)
{
    hidScanInput();
    touchPosition tp;
    bool touching = (hidKeysHeld() & KEY_TOUCH) != 0;
    if (touching) hidTouchRead(&tp);

    switch (g_screen)
    {
        case SCREEN_HUD:
        case SCREEN_CLASSIC:
            if (g_classic_hud) draw_classic_hud();
            else { draw_hud_top(); draw_hud_bottom(); }
            break;
        case SCREEN_PAUSE:
            draw_pause_menu();
            break;
        case SCREEN_AVATAR:
            draw_avatar_editor();
            break;
        case SCREEN_MAINMENU:
            draw_main_menu();
            break;
        case SCREEN_LOADING:
            draw_loading();
            break;
    }

    // Start button toggles pause (when in HUD)
    if (key_just_pressed(KEY_START) && g_screen == SCREEN_HUD)
        ui_open_pause_menu();
}
