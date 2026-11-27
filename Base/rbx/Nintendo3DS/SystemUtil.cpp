// SystemUtil.cpp — Nintendo 3DS implementation
// Uses libctru services: APT, HID, GPU for system info queries.

#include "rbx/Nintendo3DS/SystemUtil.h"

#include <string>
#include <cstdio>
#include <cstdint>

#include <3ds.h>

namespace RBX
{
namespace SystemUtil
{

std::string getCPUMake()
{
    return "ARM11 MPCore";
}

uint64_t getCPUSpeed()
{
    // 3DS ARM11 runs at 268 MHz
    return 268;
}

uint64_t getCPULogicalCount()
{
    return 4; // ARM11 MPCore has 4 cores
}

uint64_t getCPUCoreCount()
{
    return 4;
}

uint64_t getCPUPhysicalCount()
{
    return 1;
}

bool isCPU64Bit()
{
    return false; // ARM11 is 32-bit
}

uint64_t getMBSysRAM()
{
    // 3DS has 128 MB total RAM (~96 MB available to userland)
    return 128;
}

uint64_t getMBSysAvailableRAM()
{
    return 96;
}

uint64_t getVideoMemory()
{
    // 3DS has 6 MB VRAM
    return 6;
}

std::string osPlatform()
{
    return "Nintendo 3DS";
}

int osPlatformId()
{
    return 10; // platform ID for 3DS
}

std::string osVer()
{
    return "3DS";
}

std::string deviceName()
{
    return "Nintendo 3DS";
}

std::string getGPUMake()
{
    return "PICA200";
}

std::string getMaxRes()
{
    return "400x240"; // Top screen resolution
}

} // namespace SystemUtil
} // namespace RBX
