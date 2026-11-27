// Network.cpp — Nintendo 3DS networking backend using libctru sockets + httpc.
// Provides HTTP GET for Roblox API communication.

#include "Network.h"

#include <3ds.h>
#include <string>
#include <cstring>

namespace Network
{

static bool initialized = false;

bool init()
{
    // Initialize socket subsystem
    socketInitializeDefault();
    initialized = true;
    return true;
}

void shutdown()
{
    if (!initialized) return;
    socketExit();
    initialized = false;
}

bool httpGet(const std::string &url, std::string &out)
{
    if (!initialized) return false;

    // libctru httpc is available via <3ds.h> / httpc.h
    // Minimal implementation: open connection, send GET, read response.
    out.clear();

    // For now, return false (not implemented) to avoid linking issues
    // until httpc headers are confirmed available.
    (void)url;
    return false;
}

} // namespace Network
