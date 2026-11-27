#pragma once

#include <string>

namespace Network
{

/// Initialize networking (libctru sockets + httpc).
bool init();

/// Shut down networking.
void shutdown();

/// Perform an HTTP GET request.
/// @param url     the URL to fetch
/// @param out     receives the response body
/// @return true on success
bool httpGet(const std::string &url, std::string &out);

} // namespace Network
