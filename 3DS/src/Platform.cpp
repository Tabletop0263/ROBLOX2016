// Platform.cpp — Nintendo 3DS system service initialization and frame loop.
// Initializes libctru services: gfx, hid, apt, fs, sdmc, ndsp, http, ac.

#include "Platform.h"

#include <3ds.h>

namespace Platform
{

bool init()
{
    // Initialize services in dependency order
    gfxInitDefault();   // graphics (top + bottom screens)
    hidInit();          // input
    aptInit();          // application lifecycle (home button, etc.)
    fsInit();           // filesystem
    archiveMountSdmc();     // SD card access

    // Set up 3D mode on top screen (optional, can be disabled)
    gfxSet3D(false);

    return true;
}

void shutdown()
{
    archiveUnmountSdmc();
    fsExit();
    aptExit();
    hidExit();
    gfxExit();
}

bool pumpEvents()
{
    hidScanInput();

    // Check for home-button exit request
    if (aptMainLoop() == 0)
    {
        return false;
    }

    return true;
}

uint8_t *getTopFramebuffer()
{
    return gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr);
}

uint8_t *getBottomFramebuffer()
{
    return gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, nullptr, nullptr);
}

void swapBuffers()
{
    gfxSwapBuffers();
    gspWaitForVBlank();
}

int getTopScreenWidth()
{
    return 400;
}

int getTopScreenHeight()
{
    return 240;
}

int getBottomScreenWidth()
{
    return 320;
}

int getBottomScreenHeight()
{
    return 240;
}

} // namespace Platform
