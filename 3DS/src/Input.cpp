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
    circlePosition pos;
    hidCircleRead(&pos);
    dx = (pos.dx - 128) / 128.0f;
    dy = (pos.dy - 128) / 128.0f;
}

bool touch(touchPosition &pos)
{
    hidTouchRead(&pos);
    return pos.px > 0 || pos.py > 0;
}

} // namespace Input
