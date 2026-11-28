#pragma once

// ============================================================================
// uitheme.h — UI theme, colors, and procedural sprite sheet.
//
// No external t3x/png files required: all sprites are generated at init time
// into a static power-of-two RGB565 sprite sheet. This keeps Old 3DS memory
// tiny (the sheet is < 4 KB) and loads instantly. If real artist sprites are
// added later, swap in a t3x loader that fills the same sprite structs.
//
// Sprite indices:
//   SPR_MENU_LOGO    - Roblox menu logo (tilted square + slashes)
//   SPR_CHAT         - speech bubble
//   SPR_EMOTE        - face / smiley
//   SPR_PLAYER       - player list icon
//   SPR_MORE         - three dots
//   SPR_CROSSHAIR    - camera lock
//   SPR_CAMERA       - screenshot
//   SPR_RECORD       - record pill
//   SPR_JUMP         - up arrow (jump)
//   SPR_SUITCASE     - Songs / game action
//   SPR_COIN         - gold coin
//   SPR_NONE         - red prohibition (avatar editor "none")
//   STAR_ICON        - verified/star badge
// ============================================================================

#include <cstdint>

#include "uirender.h"   // ur_rgb565

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Theme colors (RGB565)
// ============================================================================

// Base palette
#define UITHEME_BG_TOP        ur_rgb565(12, 16, 24)     // very dark blue-black
#define UITHEME_BG_BOTTOM     ur_rgb565(6, 10, 22)      // navy
#define UITHEME_PANEL         ur_rgb565(24, 28, 40)     // translucent dark rounded bg
#define UITHEME_PANEL_BORDER  ur_rgb565(60, 70, 90)
#define UITHEME_TEXT          ur_rgb565(230, 230, 235)  // near-white
#define UITHEME_TEXT_DIM      ur_rgb565(150, 155, 170)  // dim gray
#define UITHEME_TEXT_GRAY     ur_rgb565(110, 115, 130)  // smaller gray (FPS)
#define UITHEME_GREEN         ur_rgb565(40, 200, 60)    // health bar / selected
#define UITHEME_RED           ur_rgb565(220, 50, 50)    // record / leave
#define UITHEME_BLUE          ur_rgb565(40, 140, 255)   // hotbar selected border
#define UITHEME_GOLD          ur_rgb565(240, 190, 40)   // coin
#define UITHEME_WHITE         ur_rgb565(255, 255, 255)
#define UITHEME_BLACK         ur_rgb565(0, 0, 0)
#define UITHEME_TRANSLUCENT   ur_rgb565(16, 20, 30)     // panel fill
#define UITHEME_OUTLINE       ur_rgb565(40, 50, 70)     // text outline

// UI metrics
#define UITHEME_PAD           8     // generic padding
#define UITHEME_ROUND         10    // default roundrect corner radius
#define UITHEME_BTN_SIZE      40    // top button size
#define UITHEME_SLOT_SIZE     36    // hotbar slot size
#define UITHEME_JUMP_R        42    // jump button radius

// ---------------------------------------------------------------------------
// Sprite sheet
// ============================================================================

typedef enum
{
    SPR_MENU_LOGO,
    SPR_CHAT,
    SPR_EMOTE,
    SPR_PLAYER,
    SPR_MORE,
    SPR_CROSSHAIR,
    SPR_CAMERA,
    SPR_RECORD,
    SPR_JUMP,
    SPR_SUITCASE,
    SPR_COIN,
    SPR_NONE,
    SPR_STAR,
    SPR_MAX,
} uitheme_sprite_t;

/// Get a sprite by index. Returns pointer to RGB565 data (power-of-two dims).
const uint16_t *uitheme_sprite_data(uitheme_sprite_t id, int *tw, int *th);

/// Initialize the sprite sheet (generates procedural sprites). Call once in ui_init.
void uitheme_init_sprites(void);

/// Shut down sprite sheet.
void uitheme_shutdown_sprites(void);

// ---------------------------------------------------------------------------
// Theme helpers
// ============================================================================

static inline uint16_t uit_color(int id)
{
    switch (id)
    {
        case 0: return UITHEME_BG_TOP;
        case 1: return UITHEME_BG_BOTTOM;
        case 2: return UITHEME_PANEL;
        case 3: return UITHEME_PANEL_BORDER;
        case 4: return UITHEME_TEXT;
        case 5: return UITHEME_TEXT_DIM;
        case 6: return UITHEME_TEXT_GRAY;
        case 7: return UITHEME_GREEN;
        case 8: return UITHEME_RED;
        case 9: return UITHEME_BLUE;
        case 10: return UITHEME_GOLD;
        case 11: return UITHEME_WHITE;
        case 12: return UITHEME_BLACK;
        case 13: return UITHEME_TRANSLUCENT;
        case 14: return UITHEME_OUTLINE;
        default: return UITHEME_TEXT;
    }
}

#ifdef __cplusplus
} // extern "C"
#endif
