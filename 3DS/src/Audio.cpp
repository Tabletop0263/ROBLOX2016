// Audio.cpp — Nintendo 3DS audio backend using libctru ndsp.
// One stereo PCM16 channel fed from two alternating wave buffers.

#include "Audio.h"

#include <3ds.h>
#include <cstring>

namespace Audio
{

static const int   kMaxFrames  = 2048;     // frames per wave buffer
static const float kSampleRate = 44100.0f;

static ndspWaveBuf waveBufs[2];
static int16_t    *audioBuffer[2] = {nullptr, nullptr};
static int         curBuf = 0;
static bool        initialized = false;

bool init()
{
    if (initialized) return true;

    // Fails if the DSP firmware (sdmc:/3ds/dspfirm.cdc) was never dumped.
    if (R_FAILED(ndspInit()))
        return false;

    ndspSetOutputMode(NDSP_OUTPUT_STEREO);

    ndspChnReset(0);
    ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, kSampleRate);
    ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);

    float mix[12] = {0};
    mix[0] = 1.0f;   // front left
    mix[1] = 1.0f;   // front right
    ndspChnSetMix(0, mix);

    memset(waveBufs, 0, sizeof(waveBufs));
    for (int i = 0; i < 2; i++)
    {
        // ndsp needs linear (physically contiguous) memory
        audioBuffer[i] = (int16_t *)linearAlloc(kMaxFrames * 2 * sizeof(int16_t));
        if (!audioBuffer[i])
        {
            for (int j = 0; j < i; j++) { linearFree(audioBuffer[j]); audioBuffer[j] = nullptr; }
            ndspExit();
            return false;
        }
        waveBufs[i].status = NDSP_WBUF_DONE;   // free for use
    }

    curBuf = 0;
    initialized = true;
    return true;
}

void shutdown()
{
    if (!initialized) return;

    ndspChnWaveBufClear(0);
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
    if (!initialized || numFrames <= 0) return;

    ndspWaveBuf &wb = waveBufs[curBuf];

    // Both buffers still queued/playing: drop this block instead of
    // overwriting memory the DSP is reading.
    if (wb.status == NDSP_WBUF_QUEUED || wb.status == NDSP_WBUF_PLAYING)
        return;

    if (numFrames > kMaxFrames) numFrames = kMaxFrames;
    size_t bytes = (size_t)numFrames * 2 * sizeof(int16_t);

    if (samples) memcpy(audioBuffer[curBuf], samples, bytes);
    else         memset(audioBuffer[curBuf], 0, bytes);
    DSP_FlushDataCache(audioBuffer[curBuf], bytes);

    wb.data_pcm16 = audioBuffer[curBuf];
    wb.nsamples   = numFrames;
    wb.looping    = false;

    ndspChnWaveBufAdd(0, &wb);
    curBuf ^= 1;
}

} // namespace Audio
