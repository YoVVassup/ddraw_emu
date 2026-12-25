#include <windows.h>
#include <stdio.h>

#include "test_temp_dir.hpp"

int main(int argc, char** argv)
{
    const char* path = (argc > 1) ? argv[1] : "ddraw.dll";

    char fullPath[MAX_PATH];
    if (!dxemuTestGetFullPath(path, fullPath, sizeof(fullPath)))
    {
        printf("GetFullPathName failed\n");
        return 1;
    }

    if (!dxemuTestUseTempDirectory("dxemu_load_test"))
    {
        printf("Cannot switch to temporary directory\n");
        return 1;
    }

    printf("LoadLibrary(\"%s\")...\n", path);
    fflush(stdout);

    HMODULE module = LoadLibraryA(fullPath);

    if (module == NULL)
    {
        printf("LoadLibrary returned NULL (error %lu)\n", GetLastError());
        fflush(stdout);
        return 1;
    }

    printf("LoadLibrary returned 0x%p\n", (void*)module);
    fflush(stdout);

    FreeLibrary(module);
    printf("FreeLibrary returned\n");
    fflush(stdout);
    return 0;
}
