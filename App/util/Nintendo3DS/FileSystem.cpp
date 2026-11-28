// FileSystem.cpp — Nintendo 3DS implementation
// Uses libctru filesystem services (fsdev, FSUSER, SDMC, ROMFS).

#include "FileSystem.h"

#include <string>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>

#include <3ds.h>

namespace RBX
{
namespace FileSystem
{

std::string getUserDirectory(bool create, FileSystemDir dir, const char *subDirectory)
{
    std::string path;

    switch (dir)
    {
    case DirAppData:
        path = "sdmc:/rblox/appData";
        break;
    case DirExe:
        path = "sdmc:/rblox";
        break;
    case DirPicture:
        path = "sdmc:/rblox/picture";
        break;
    case DirVideo:
        path = "sdmc:/rblox/video";
        break;
    case DirSaveData:
        path = "sdmc:/rblox/save";
        break;
    case DirSdmc:
        path = "sdmc:/rblox";
        break;
    }

    if (subDirectory)
    {
        path += "/";
        path += subDirectory;
    }

    if (create)
    {
        // Attempt to create the directory (libctru FSUSER)
        // Note: fsdev paths use "sdmc:" prefix; mkdir works on the underlying FS
        std::string mkdirPath = path;
        // Strip "sdmc:" prefix for mkdir
        if (mkdirPath.rfind("sdmc:/", 0) == 0)
        {
            mkdirPath = mkdirPath.substr(5);
        }
        ::mkdir(mkdirPath.c_str(), 0755);
    }

    return path;
}

std::string getCacheDirectory(bool create, const char *subDirectory)
{
    std::string path = "sdmc:/rblox/cache";
    if (subDirectory)
    {
        path += "/";
        path += subDirectory;
    }
    return path;
}

bool pathExists(const char *path)
{
    FILE *f = std::fopen(path, "r");
    if (f)
    {
        std::fclose(f);
        return true;
    }
    return false;
}

} // namespace FileSystem
} // namespace RBX
