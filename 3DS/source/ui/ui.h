#pragma once

// ============================================================================
// ui.h — Nintendo 3DS Roblox 2016 UI framework public API.
//
// This module is intentionally self-contained: it draws directly into the
// libctru framebuffers (RGB565) using a tiny software 2D renderer. No
// external portlibs (citro2d/citro3d) are required, so the build works on any
// devkitPro installation. If/when citro2d is added later, this header stays
// stable and only the backend implementation changes.
//
// All drawing is immediate-mode-ish per frame:
//   ui_begin_frame()   -> ui_draw_*() calls -> ui_end_frame()
// Everything is pre-allocated; zero per-frame malloc. Bottom screen redraws
// only when something changes.
//
// The future client calls the UI_SET_* functions to push state, then lets the
// UI module render everything each frame.
// ============================================================================

#include <3ds.h>
#include <cstddef>
#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Initialization / lifecycle
// ---------------------------------------------------------------------------

/// One-time initialization. Call once after Platform::init() and gfxInitDefault().
/// Returns false on failure.
bool ui_init(void);

/// Shut down UI module and release resources.
void ui_shutdown(void);

/// Begin a frame. Clears both screen command buffers, resets dirty flags.
/// Call once per frame before any drawing.
void ui_begin_frame(void);

/// End a frame: flush pending draws, present top+bottom screens, swap buffers,
/// wait for VBlank. Call once per frame after all ui_draw_*/UI_SET_* calls.
void ui_end_frame(void);

/// Draw the current screen (top + bottom). Call between begin_frame() and end_frame().
void ui_draw_frame(void);

/// Pump input (hidScanInput) and update UI animation/hover state. Call once
/// per frame, typically at the start of the frame before drawing.
void ui_update(void);

/// Return true if a UI screen (pause menu, avatar editor, main menu) is
/// currently overlaying the game and should swallow game input.
bool ui_is_overlay_open(void);

/// Return true if the pause menu is open.
bool ui_is_pause_open(void);

/// Return true if the avatar editor is open.
bool ui_is_avatar_open(void);

/// Return true if the main menu / game list is open.
bool ui_is_main_menu_open(void);

/// Open the escape/pause menu.
void ui_open_pause_menu(void);

/// Close the escape/pause menu.
void ui_close_pause_menu(void);

/// Open the avatar editor.
void ui_open_avatar_editor(void);

/// Close the avatar editor.
void ui_close_avatar_editor(void);

/// Open the main menu / game list.
void ui_open_main_menu(void);

/// Close the main menu / game list.
void ui_close_main_menu(void);

/// Toggle between HUD and classic HUD (settings).
void ui_toggle_classic_hud(void);

/// Return true if classic (2010-era) HUD is active.
bool ui_is_classic_hud(void);

// ---------------------------------------------------------------------------
// Client-facing state setters (the "clean interface the client hooks into")
// ---------------------------------------------------------------------------

/// Set local player health (0..100). HUD health bar reflects this.
void ui_set_health(int health);

/// Set local player currency (coins/robux). Shown on bottom pill + classic HUD.
void ui_set_currency(long long amount);

/// Set FPS value. Shown as small gray text on HUD bottom + classic HUD.
void ui_set_fps(int fps);

/// Add a chat line. Fades out over a few seconds on the left side of the top screen.
/// `speaker` may be NULL for system messages.
void ui_add_chat_message(const char *speaker, const char *message);

/// Set the top-screen centered status / message line (e.g. "Walk into an elevator to start").
void ui_set_status_message(const char *message);

/// Set leaderboard entries. `names` is an array of `count` player names.
/// `wins` parallel array of win counts. `verified` parallel array (may be NULL).
/// `stars` parallel array of star counts (may be NULL).
void ui_set_leaderboard(const char * const *names,
                        const int *wins,
                        const bool *verified,
                        const int *stars,
                        int count);

/// Set hotbar selected slot index (0-based). -1 = none selected.
void ui_set_hotbar_selected(int slot);

/// Show a short toast on the left side (e.g. "Recording started").
void ui_show_toast(const char *text);

// ---------------------------------------------------------------------------
// Touch / input query (client may read these for its own game logic)
// ---------------------------------------------------------------------------

/// Read circle pad movement vector [-1,1]. dx = left/right, dy = up/down.
void ui_get_move_stick(float *dx, float *dy);

/// Return true if jump (A button) was pressed this frame.
bool ui_jump_pressed(void);

/// Return true if Start was pressed this frame (opens/closes pause menu).
bool ui_start_pressed(void);

/// Return true if L shoulder was pressed this frame (camera rotate left).
bool ui_l_pressed(void);

/// Return true if R shoulder was pressed this frame (camera rotate right).
bool ui_r_pressed(void);

// ---------------------------------------------------------------------------
// Old / New 3DS detection
// ---------------------------------------------------------------------------

/// Return true if running on a New 3DS (more CPU/RAM, enables higher-detail UI).
bool ui_is_new3ds(void);

#ifdef __cplusplus
} // extern "C"
#endif

// ============================================================================
// C++ convenience wrapper (optional, same functions in namespace ui)
// ============================================================================

#ifdef __cplusplus

namespace ui {

inline bool init()                      { return ::ui_init(); }
inline void shutdown()                  { ::ui_shutdown(); }
inline void begin_frame()               { ::ui_begin_frame(); }
inline void end_frame()                 { ::ui_end_frame(); }
inline void draw_frame()                { ::ui_draw_frame(); }
inline void update()                    { ::ui_update(); }
inline bool is_overlay_open()           { return ::ui_is_overlay_open(); }
inline bool is_pause_open()             { return ::ui_is_pause_open(); }
inline bool is_avatar_open()            { return ::ui_is_avatar_open(); }
inline bool is_main_menu_open()         { return ::ui_is_main_menu_open(); }
inline void open_pause_menu()           { ::ui_open_pause_menu(); }
inline void close_pause_menu()          { ::ui_close_pause_menu(); }
inline void open_avatar_editor()        { ::ui_open_avatar_editor(); }
inline void close_avatar_editor()       { ::ui_close_avatar_editor(); }
inline void open_main_menu()            { ::ui_open_main_menu(); }
inline void close_main_menu()           { ::ui_close_main_menu(); }
inline void toggle_classic_hud()        { ::ui_toggle_classic_hud(); }
inline bool is_classic_hud()            { return ::ui_is_classic_hud(); }

inline void set_health(int h)           { ::ui_set_health(h); }
inline void set_currency(long long a)   { ::ui_set_currency(a); }
inline void set_fps(int f)              { ::ui_set_fps(f); }
inline void add_chat_message(const char *s, const char *m) { ::ui_add_chat_message(s, m); }
inline void set_status_message(const char *m) { ::ui_set_status_message(m); }
inline void set_leaderboard(const char * const *names, const int *wins,
                            const bool *verified, const int *stars, int count)
                                        { ::ui_set_leaderboard(names, wins, verified, stars, count); }
inline void set_hotbar_selected(int s)  { ::ui_set_hotbar_selected(s); }
inline void show_toast(const char *t)   { ::ui_show_toast(t); }

inline void get_move_stick(float *dx, float *dy) { ::ui_get_move_stick(dx, dy); }
inline bool jump_pressed()              { return ::ui_jump_pressed(); }
inline bool start_pressed()             { return ::ui_start_pressed(); }
inline bool l_pressed()                 { return ::ui_l_pressed(); }
inline bool r_pressed()                 { return ::ui_r_pressed(); }
inline bool is_new3ds()                 { return ::ui_is_new3ds(); }

} // namespace ui

#endif
