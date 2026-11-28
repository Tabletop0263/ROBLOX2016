// main.cpp — Nintendo 3DS entry point.
// Replaces JNIMain.cpp/NativeShell from the Android port.
// Entry point: service init -> UI demo loop (until rbloxMain is ported) ->
// service shutdown.
//
// The UI module (source/ui/) is self-contained and draws directly into the
// libctru framebuffers. The future client calls ui::set_*() each frame to
// push state, then ui::begin_frame()/ui::draw_frame()/ui::end_frame().

#include <3ds.h>
#include <cstdio>
#include <cstdlib>

#include "Platform.h"
#include "Audio.h"
#include "Input.h"
#include "Network.h"

#include "ui.h"   // UI framework API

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

    // Initialize the UI framework (placeholder / demo client state).
    if (!ui::init())
    {
        return 1;
    }

    // Seed some fake state so the UI is navigable without a real client.
    ui::set_health(85);
    ui::set_currency(1000000);
    ui::set_fps(60);
    ui::set_status_message("Walk into an elevator to start");
    ui::add_chat_message("sorryxd", "yayy");
    ui::add_chat_message("System", "Recording started");
    ui::show_toast("Welcome to ROBLOX 2016");

    const char *lb_names[3] = {"Alpha", "Beta", "Gamma"};
    int lb_wins[3] = {42, 31, 17};
    bool lb_verified[3] = {true, false, true};
    int lb_stars[3] = {5, 0, 2};
    ui::set_leaderboard(lb_names, lb_wins, lb_verified, lb_stars, 3);
    ui::set_hotbar_selected(0);

    printf("ROBLOX2016 for Nintendo 3DS\n");
    printf("UI framework loaded. Press START to toggle pause.\n");

    // Demo loop: runs the UI until Start exits. The future client replaces
    // this with rbloxMain(argc, argv) and calls ui::* between frames.
    while (aptMainLoop())
    {
        ui::begin_frame();
        ui::draw_frame();
        ui::end_frame();

        if (ui::start_pressed())
        {
            if (ui::is_pause_open()) ui::close_pause_menu();
            else                     ui::open_pause_menu();
        }
    }

    // Shutdown
    ui::shutdown();
    Network::shutdown();
    Input::shutdown();
    Audio::shutdown();
    Platform::shutdown();

    return 0;
}
