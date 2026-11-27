#pragma once

#include <string>

namespace RBX
{
namespace FileSystem
{

enum FileSystemDir
{
    DirAppData,
    DirExe,
    DirPicture,
    DirVideo,
    DirSaveData,
    DirSdmc
};

/// Get a user-appropriate directory path for the given type.
/// @param create  if true, create the directory if it does not exist
/// @param dir     which special folder to resolve
/// @param subDirectory optional subdirectory to append
std::string getUserDirectory(bool create, FileSystemDir dir, const char *subDirectory = nullptr);

/// Get the cache directory path.
std::string getCacheDirectory(bool create, const char *subDirectory = nullptr);

/// Check if a path exists.
bool pathExists(const char *path);

} // namespace FileSystem
} // namespace RBX
