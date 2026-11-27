// Audio.cpp — Nintendo 3DS audio backend using libctru ndsp.
// Provides stereo PCM mixing for the ROBLOX sound system.

#include "Audio.h"

#include <3ds.h>

namespace Audio
{

static ndspWaveBuf waveBufs[2];
static int16_t *audioBuffer[2] = {nullptr, nullptr};
static int curBuf = 0;
static bool initialized = false;

bool init()
{
    ndspInit();
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);

    // Set up two double-buffered wave buffers
    for (int i = 0; i < 2; i++)
    {
        audioBuffer[i] = (int16_t *)linearAlloc(4096 * sizeof(int16_t));
        ndspChnWaveBufAdd(i, &waveBufs[i]);
    }

    initialized = true;
    return true;
}

void shutdown()
{
    if (!initialized) return;

    for (int i = 0; i < 2; i++)
    {
        if (audioBuffer[i])
        {
            linearFree(audioBuffer[i]);
            audioBuffer[i] = nullptr;
        }
    }

    ndspExit();
    initialized = false;
}

void mix(const int16_t *samples, int numFrames)
{
    if (!initialized) return;

    int bytes = numFrames * 2 * sizeof(int16_t); // stereo int16
    if (bytes > 4096 * sizeof(int16_t))
    {
        bytes = 4096 * sizeof(int16_t);
    }

    // Copy into the current buffer
    for (int i = 0; i < bytes / sizeof(int16_t); i++)
    {
        audioBuffer[curBuf][i] = samples ? samples[i] : 0;
    }

    // Set up wave buffer
    waveBufs[curBuf].data_npcm = audioBuffer[curBuf];
    waveBufs[curBuf].nsamples = numFrames;
    waveBufs[curBuf].looping = false;
    waveBufs[curBuf].status = NDSP_BUF_STATUS_DONE;

    ndspChnWaveBufAdd(0, &waveBufs[curBuf]);
    ndspChnWaveBufAdd(1, &waveBufs[curBuf]);

    curBuf ^= 1; // toggle double buffer
}

} // namespace Audio
