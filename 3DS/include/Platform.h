#pragma once

#include <3ds.h>

namespace Platform
{

/// Initialize all 3DS system services in the correct order.
bool init();

/// Shut down all 3DS system services.
void shutdown();

/// Run one frame of the platform event loop. Returns false when the app should exit.
bool pumpEvents();

/// Get the top screen framebuffer pointer (for software rendering).
uint8_t *getTopFramebuffer();

/// Get the bottom screen framebuffer pointer.
uint8_t *getBottomFramebuffer();

/// Swap buffers and wait for VBlank.
void swapBuffers();

/// Get screen dimensions.
int getTopScreenWidth();
int getTopScreenHeight();
int getBottomScreenWidth();
int getBottomScreenHeight();

} // namespace Platform
