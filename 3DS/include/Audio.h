#pragma once

#include <3ds.h>

namespace Audio
{

/// Initialize the 3DS audio subsystem (ndsp).
bool init();

/// Shut down the audio subsystem.
void shutdown();

/// Mix a stereo PCM buffer into the 3DS audio output.
/// @param samples  interleaved int16 stereo samples
/// @param numFrames number of stereo frames
void mix(const int16_t *samples, int numFrames);

} // namespace Audio
