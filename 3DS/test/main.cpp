// 3DS/test/main.cpp — Nintendo 3DS test runner entry point.
//
// Minimal test runner that:
//   1. Initializes 3DS system services (gfx, hid, apt, fs, sdmc, ndsp).
//   2. Calls run_tests() to execute the port verification suite.
//   3. Renders results to both screens and waits for START to exit.
//
// Build with: cmake -DCMAKE_TOOLCHAIN_FILE=../toolchain/3ds.cmake -D_3DS=ON ..

#include <3ds.h>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "Platform.h"
#include "Audio.h"
#include "Input.h"
#include "Network.h"

#include "../../Base/rbx/Nintendo3DS/SystemUtil.h"
#include "../../App/util/Nintendo3DS/FileSystem.h"
#include "../../App/util/Nintendo3DS/MemoryStats.h"

// Forward declaration: run_tests() is implemented per-test-module.
// Each test module registers itself via a simple array of (name, func) pairs.
int run_tests();

// Simple test registry ------------------------------------------------------
struct TestEntry
{
    const char *name;
    int (*func)();
};

static TestEntry g_tests[32];
static int g_test_count = 0;

static void register_test(const char *name, int (*func)())
{
    if (g_test_count < 32)
    {
        g_tests[g_test_count].name = name;
        g_tests[g_test_count].func = func;
        g_test_count++;
    }
}

// Test macros ---------------------------------------------------------------
#define TEST(name)                                             \
    static int test_##name();                                  \
    static struct TestRegistrar_##name                         \
    {                                                          \
        TestRegistrar_##name()                                 \
        {                                                      \
            register_test(#name, &test_##name);                \
        }                                                      \
    } g_registrar_##name;                                      \
    static int test_##name()

// Example stub tests (will be expanded as porting progresses) ----------
TEST(SystemInfoSmokeTest)
{
    printf("  CPU: %s @ %llu MHz\n", RBX::SystemUtil::getCPUMake().c_str(),
           (unsigned long long)RBX::SystemUtil::getCPUSpeed());
    printf("  Cores: %llu logical / %llu physical\n",
           (unsigned long long)RBX::SystemUtil::getCPULogicalCount(),
           (unsigned long long)RBX::SystemUtil::getCPUPhysicalCount());
    printf("  RAM: %llu MB total, %llu MB available\n",
           (unsigned long long)RBX::SystemUtil::getMBSysRAM(),
           (unsigned long long)RBX::SystemUtil::getMBSysAvailableRAM());
    printf("  GPU: %s\n", RBX::SystemUtil::getGPUMake().c_str());
    printf("  Max Res: %s\n", RBX::SystemUtil::getMaxRes().c_str());
    printf("  OS: %s %s (%s)\n", RBX::SystemUtil::osPlatform().c_str(),
           RBX::SystemUtil::osVer().c_str(), RBX::SystemUtil::deviceName().c_str());
    return 0; // pass
}

TEST(FileSystemSmokeTest)
{
    std::string appData = RBX::FileSystem::getUserDirectory(true,
        RBX::FileSystem::DirAppData, "tests");
    std::string cache = RBX::FileSystem::getCacheDirectory(true, "tests");
    printf("  AppData dir: %s\n", appData.c_str());
    printf("  Cache dir:   %s\n", cache.c_str());
    printf("  Path exists: %d\n", RBX::FileSystem::pathExists(appData.c_str()) ? 1 : 0);
    return 0; // pass
}

TEST(MemoryStatsSmokeTest)
{
    printf("  Total RAM:   %llu MB\n",
           (unsigned long long)RBX::MemoryStats::getTotalSystemRAMMB());
    printf("  Available:   %llu MB\n",
           (unsigned long long)RBX::MemoryStats::getAvailableSystemRAMMB());
    return 0; // pass
}

// run_tests() ---------------------------------------------------------------
int run_tests()
{
    int passed = 0;
    int failed = 0;

    printf("\n========================================\n");
    printf("  ROBLOX2016 3DS Test Runner\n");
    printf("========================================\n\n");

    for (int i = 0; i < g_test_count; i++)
    {
        printf("[%d/%d] %s ... ", i + 1, g_test_count, g_tests[i].name);
        int result = g_tests[i].func();
        if (result == 0)
        {
            printf("PASS\n");
            passed++;
        }
        else
        {
            printf("FAIL (code %d)\n", result);
            failed++;
        }
    }

    printf("\n========================================\n");
    printf("  Results: %d passed, %d failed\n", passed, failed);
    printf("========================================\n\n");

    return failed == 0 ? 0 : 1;
}

// main ----------------------------------------------------------------------
int main(int argc, char **argv)
{
    // Initialize platform services
    if (!Platform::init())
        return 1;

    // Without a console, printf() output never reaches the screen.
    consoleInit(GFX_TOP, nullptr);

    // Audio needs sdmc:/3ds/dspfirm.cdc; a failure must not abort the tests.
    if (!Audio::init())   printf("Audio unavailable (no DSP firmware?)\n");
    Input::init();
    if (!Network::init()) printf("Network unavailable\n");

    printf("ROBLOX2016 for Nintendo 3DS — Test Runner\n");
    printf("Build: %s %s\n", __DATE__, __TIME__);
    printf("\n");

    // Run the test suite
    int result = run_tests();

    printf("\nPress START to exit.\n");

    // Main loop: keep running until user presses START
    while (aptMainLoop())
    {
        gspWaitForVBlank();
        hidScanInput();

        u32 kDown = hidKeysDown();
        if (kDown & KEY_START)
        {
            break;
        }

        // Render a simple status to the bottom screen
        gfxSwapBuffers();
    }

    // Shutdown
    Network::shutdown();
    Input::shutdown();
    Audio::shutdown();
    Platform::shutdown();

    return result;
}
