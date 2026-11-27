#pragma once

#include <3ds.h>

namespace Input
{

/// Initialize the input subsystem (HID).
bool init();

/// Shut down the input subsystem.
void shutdown();

/// Scan for new input. Call once per frame.
void scan();

/// Check if a key is currently held down.
bool keyHeld(u32 key);

/// Check if a key was just pressed this frame.
bool keyPressed(u32 key);

/// Check if a key was just released this frame.
bool keyReleased(u32 key);

/// Read the circle pad position. Returns values in range [-1.0, 1.0].
void circlePad(float &dx, float &dy);

/// Read touch position. Returns true if touch is active.
bool touch(touchPosition &pos);

} // namespace Input
