// Network.cpp — Nintendo 3DS networking backend using libctru sockets + httpc.
// Provides HTTP GET for Roblox API communication.

#include "Network.h"

#include <3ds.h>
#include <malloc.h>
#include <cstdlib>
#include <cstring>
#include <string>

namespace Network
{

static const u32    kSocBufferSize = 0x40000;      // 256 KB, 0x1000-aligned
static const size_t kMaxBody       = 2 * 1024 * 1024;
static const u32    kChunk         = 16 * 1024;

static bool  g_soc_ok   = false;
static bool  g_httpc_ok = false;
static u32  *g_soc_buf  = nullptr;

bool init()
{
    if (g_soc_ok) return true;

    // (socketInitializeDefault() is Nintendo Switch API; the 3DS uses socInit.)
    g_soc_buf = (u32 *)memalign(0x1000, kSocBufferSize);
    if (!g_soc_buf) return false;

    if (R_FAILED(socInit(g_soc_buf, kSocBufferSize)))
    {
        free(g_soc_buf);
        g_soc_buf = nullptr;
        return false;
    }
    g_soc_ok = true;

    g_httpc_ok = R_SUCCEEDED(httpcInit(0));
    return true;      // sockets alone are still useful if httpc is missing
}

void shutdown()
{
    if (g_httpc_ok) { httpcExit(); g_httpc_ok = false; }
    if (g_soc_ok)   { socExit();   g_soc_ok   = false; }
    free(g_soc_buf);
    g_soc_buf = nullptr;
}

bool httpGet(const std::string &url, std::string &out)
{
    out.clear();
    if (!g_httpc_ok) return false;

    httpcContext ctx;
    if (R_FAILED(httpcOpenContext(&ctx, HTTPC_METHOD_GET, url.c_str(), 1)))
        return false;

    httpcSetSSLOpt(&ctx, SSLCOPT_DisableVerify);   // no CA store on the 3DS
    httpcAddRequestHeaderField(&ctx, "User-Agent", "ROBLOX2016-3DS");

    if (R_FAILED(httpcBeginRequest(&ctx)))
    {
        httpcCloseContext(&ctx);
        return false;
    }

    u32 status = 0;
    httpcGetResponseStatusCode(&ctx, &status);

    bool ok = (status >= 200 && status < 300);
    if (ok)
    {
        std::string body;
        u8 *buf = (u8 *)malloc(kChunk);
        Result rc = HTTPC_RESULTCODE_DOWNLOADPENDING;
        while (buf && rc == (Result)HTTPC_RESULTCODE_DOWNLOADPENDING)
        {
            u32 got = 0;
            rc = httpcDownloadData(&ctx, buf, kChunk, &got);
            body.append((const char *)buf, got);
            if (body.size() > kMaxBody) { ok = false; break; }
        }
        if (!buf || (R_FAILED(rc) && rc != (Result)HTTPC_RESULTCODE_DOWNLOADPENDING))
            ok = false;
        free(buf);
        if (ok) out.swap(body);
    }

    // Closing a context with unread data hangs, so cancel first.
    httpcCancelConnection(&ctx);
    httpcCloseContext(&ctx);
    return ok;
}

} // namespace Network
