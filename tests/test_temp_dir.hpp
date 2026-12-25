#pragma once

#include <windows.h>
#include <stdio.h>

// Resolve a path before changing the working directory.
inline bool dxemuTestGetFullPath(const char* path, char* fullPath, DWORD fullPathSize)
{
    DWORD length = GetFullPathNameA(path, fullPathSize, fullPath, NULL);
    return (length != 0) && (length < fullPathSize);
}

// Switch to a directory under the system temp folder so ddraw.dll writes its
// runtime files there instead of the source tree.
inline bool dxemuTestUseTempDirectory(const char* name)
{
    char base[MAX_PATH];
    DWORD baseLength = GetTempPathA(MAX_PATH, base);
    if ((baseLength == 0) || (baseLength >= MAX_PATH))
        return false;

    char path[MAX_PATH];
    int written = snprintf(path, sizeof(path), "%s%s", base, name);
    if ((written <= 0) || (written >= (int)sizeof(path)))
        return false;

    if ((CreateDirectoryA(path, NULL) == 0) && (GetLastError() != ERROR_ALREADY_EXISTS))
        return false;

    return SetCurrentDirectoryA(path) != 0;
}
