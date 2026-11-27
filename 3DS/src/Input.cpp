// Input.cpp — Nintendo 3DS input backend using libctru HID.
// Handles buttons, circle pad, accelerometer, and touch.

#include "Input.h"

namespace Input
{

static u32 prevKeys = 0;
static u32 curKeys = 0;

bool init()
{
    hidInit();
    prevKeys = 0;
    curKeys = 0;
    return true;
}

void shutdown()
{
    hidExit();
}

void scan()
{
    prevKeys = curKeys;
    curKeys = hidKeysHeld();
}

bool keyHeld(u32 key)
{
    return (curKeys & key) != 0;
}

bool keyPressed(u32 key)
{
    return (curKeys & key) != 0 && (prevKeys & key) == 0;
}

bool keyReleased(u32 key)
{
    return (curKeys & key) == 0 && (prevKeys & key) != 0;
}

void circlePad(float &dx, float &dy)
{
    // The circle pad is already centred on 0 and reaches about +/-156
    // (the old "- 128" shifted the neutral position to -1.0).
    circlePosition pos;
    hidCircleRead(&pos);
    dx = pos.dx / 156.0f;
    dy = pos.dy / 156.0f;
    if (dx >  1.0f) dx =  1.0f;
    if (dx < -1.0f) dx = -1.0f;
    if (dy >  1.0f) dy =  1.0f;
    if (dy < -1.0f) dy = -1.0f;
}

bool touch(touchPosition &pos)
{
    // hidTouchRead() keeps returning the last position after release, so ask
    // the key state whether the screen is actually being touched.
    if (!(hidKeysHeld() & KEY_TOUCH)) return false;
    hidTouchRead(&pos);
    return true;
}

} // namespace Input
