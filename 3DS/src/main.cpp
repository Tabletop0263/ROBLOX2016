// main.cpp — Nintendo 3DS entry point.
// Replaces JNIMain.cpp/NativeShell from the Android port.
// Entry point: service init -> ROBLOX main loop -> service shutdown.

#include <3ds.h>
#include <cstdio>
#include <cstdlib>

#include "Platform.h"
#include "Audio.h"
#include "Input.h"
#include "Network.h"

extern "C" int rbloxMain(int argc, char **argv);

int main(int argc, char **argv)
{
    // Initialize 3DS system services
    if (!Platform::init())
    {
        return 1;
    }

    Audio::init();
    Input::init();
    Network::init();

    printf("ROBLOX2016 for Nintendo 3DS\n");
    printf("Initializing services...\n");

    // Run the ROBLOX client main loop (to be ported from App/)
    int result = rbloxMain(argc, argv);

    // Shutdown
    Network::shutdown();
    Input::shutdown();
    Audio::shutdown();
    Platform::shutdown();

    return result;
}
