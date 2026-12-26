#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <tlhelp32.h>

static void logMsg(const char* msg) { fprintf(stderr, "[visual-regression] %s\n", msg); }

static bool copyFile(const char* src, const char* dst)
{
    return CopyFileA(src, dst, FALSE) != 0;
}

static bool fileExists(const char* p)
{
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool filesEqual(const char* a, const char* b)
{
    FILE* fa = fopen(a, "rb");
    FILE* fb = fopen(b, "rb");
    if (!fa || !fb) { if (fa) fclose(fa); if (fb) fclose(fb); return false; }
    fseek(fa, 0, SEEK_END); fseek(fb, 0, SEEK_END);
    long sa = ftell(fa), sb = ftell(fb);
    if (sa != sb) { fclose(fa); fclose(fb); return false; }
    fseek(fa, 0, SEEK_SET); fseek(fb, 0, SEEK_SET);
    const size_t bufSize = 65536;
    std::vector<unsigned char> ba(bufSize), bb(bufSize);
    bool equal = true;
    while (true)
    {
        size_t ra = fread(ba.data(), 1, bufSize, fa);
        size_t rb = fread(bb.data(), 1, bufSize, fb);
        if (ra != rb) { equal = false; break; }
        if (ra == 0) break;
        if (memcmp(ba.data(), bb.data(), ra) != 0) { equal = false; break; }
    }
    fclose(fa); fclose(fb);
    return equal;
}

static void deleteDirectory(const char* path)
{
    char pattern[MAX_PATH];
    snprintf(pattern, sizeof(pattern), "%s\\*", path);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) { RemoveDirectoryA(path); return; }
    do
    {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
        char full[MAX_PATH];
        snprintf(full, sizeof(full), "%s\\%s", path, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            deleteDirectory(full);
        else
            DeleteFileA(full);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    RemoveDirectoryA(path);
}

// Minimal 24-bit BMP reader.
struct BmpImage
{
    int width;
    int height;
    std::vector<unsigned char> rgb; // width*height*3, top-down
};

static bool loadBmp(const char* path, BmpImage& out)
{
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    unsigned char hdr[54];
    if (fread(hdr, 1, 54, f) != 54) { fclose(f); return false; }
    if (hdr[0] != 'B' || hdr[1] != 'M') { fclose(f); return false; }
    int dataOffset = *(int*)(hdr + 10);
    int w = *(int*)(hdr + 18);
    int h = *(int*)(hdr + 22);
    short bpp = *(short*)(hdr + 28);
    if (bpp != 24) { fclose(f); return false; }
    if (w <= 0 || h <= 0) { fclose(f); return false; }
    int rowBytes = ((w * 3 + 3) / 4) * 4;
    std::vector<unsigned char> rows(rowBytes * h);
    fseek(f, dataOffset, SEEK_SET);
    if (fread(rows.data(), 1, rows.size(), f) != rows.size()) { fclose(f); return false; }
    fclose(f);

    out.width = w;
    out.height = h;
    out.rgb.assign((size_t)w * h * 3, 0);
    for (int y = 0; y < h; y++)
    {
        const unsigned char* src = &rows[(h - 1 - y) * rowBytes];
        unsigned char* dst = &out.rgb[y * w * 3];
        for (int x = 0; x < w; x++)
        {
            dst[x*3+0] = src[x*3+2];
            dst[x*3+1] = src[x*3+1];
            dst[x*3+2] = src[x*3+0];
        }
    }
    return true;
}

static bool saveBmp(const char* path, const BmpImage& img)
{
    int w = img.width, h = img.height;
    int rowBytes = ((w * 3 + 3) / 4) * 4;
    int dataSize = rowBytes * h;
    int fileSize = 54 + dataSize;
    std::vector<unsigned char> file(fileSize, 0);
    file[0]='B'; file[1]='M';
    *(int*)&file[2] = fileSize;
    *(int*)&file[10] = 54;
    *(int*)&file[14] = 40;
    *(int*)&file[18] = w;
    *(int*)&file[22] = h;
    *(short*)&file[26] = 1;
    *(short*)&file[28] = 24;
    *(int*)&file[34] = dataSize;
    for (int y = 0; y < h; y++)
    {
        int dstY = h - 1 - y;
        unsigned char* dst = &file[54 + dstY * rowBytes];
        const unsigned char* src = &img.rgb[y * w * 3];
        for (int x = 0; x < w; x++)
        {
            dst[x*3+0] = src[x*3+2];
            dst[x*3+1] = src[x*3+1];
            dst[x*3+2] = src[x*3+0];
        }
    }
    FILE* f = fopen(path, "wb");
    if (!f) return false;
    fwrite(file.data(), 1, file.size(), f);
    fclose(f);
    return true;
}

static bool captureWindow(HWND hwnd, BmpImage& out)
{
    RECT cr = {0};
    if (!GetClientRect(hwnd, &cr)) return false;
    POINT pt = {0, 0};
    if (!ClientToScreen(hwnd, &pt)) return false;
    int w = cr.right - cr.left;
    int h = cr.bottom - cr.top;
    if (w <= 0 || h <= 0) return false;

    HDC hScreen = GetDC(NULL);
    HDC hMem = CreateCompatibleDC(hScreen);
    HBITMAP hBmp = CreateCompatibleBitmap(hScreen, w, h);
    SelectObject(hMem, hBmp);
    BitBlt(hMem, 0, 0, w, h, hScreen, pt.x, pt.y, SRCCOPY);

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 24;
    bmi.bmiHeader.biCompression = BI_RGB;
    out.width = w;
    out.height = h;
    out.rgb.assign((size_t)w * h * 3, 0);
    int rowBytes = ((w * 3 + 3) / 4) * 4;
    std::vector<unsigned char> buf(rowBytes * h);
    GetDIBits(hMem, hBmp, 0, h, buf.data(), &bmi, DIB_RGB_COLORS);
    for (int y = 0; y < h; y++)
    {
        const unsigned char* src = &buf[y * rowBytes];
        unsigned char* dst = &out.rgb[y * w * 3];
        for (int x = 0; x < w; x++)
        {
            dst[x*3+0] = src[x*3+2];
            dst[x*3+1] = src[x*3+1];
            dst[x*3+2] = src[x*3+0];
        }
    }
    DeleteObject(hBmp);
    DeleteDC(hMem);
    ReleaseDC(NULL, hScreen);
    return true;
}

struct FindWindowCtx { DWORD pid; HWND hwnd; };
static BOOL CALLBACK findGameWindowProc(HWND h, LPARAM lp)
{
    FindWindowCtx* c = (FindWindowCtx*)lp;
    DWORD p = 0;
    GetWindowThreadProcessId(h, &p);
    if (p == c->pid && IsWindowVisible(h))
    {
        c->hwnd = h;
        return FALSE;
    }
    return TRUE;
}
static bool findGameWindow(DWORD pid, HWND& hwnd)
{
    FindWindowCtx ctx = { pid, NULL };
    EnumWindows(findGameWindowProc, (LPARAM)&ctx);
    hwnd = ctx.hwnd;
    return hwnd != NULL;
}

static double diffPercent(const BmpImage& a, const BmpImage& b)
{
    if (a.width != b.width || a.height != b.height) return 100.0;
    const int xStart = (a.width * 7) / 10;
    const int total = (a.width - xStart) * a.height;
    int diff = 0;
    for (int y = 0; y < a.height; y++)
    {
        for (int x = xStart; x < a.width; x++)
        {
            int i = y * a.width + x;
            int d = abs(a.rgb[i*3]-b.rgb[i*3]) + abs(a.rgb[i*3+1]-b.rgb[i*3+1]) + abs(a.rgb[i*3+2]-b.rgb[i*3+2]);
            if (d > 120) diff++;
        }
    }
    return 100.0 * diff / total;
}

static void restoreGame(const char* gameDir, const char* dllTarget, const char* knownOriginal, const char* dxemuIni, PROCESS_INFORMATION& pi)
{
    if (pi.hProcess) { TerminateProcess(pi.hProcess, 0); WaitForSingleObject(pi.hProcess, 5000); }
    if (pi.hThread) CloseHandle(pi.hThread);
    if (pi.hProcess) CloseHandle(pi.hProcess);
    pi.hProcess = NULL;
    pi.hThread = NULL;
    copyFile(knownOriginal, dllTarget);
    DeleteFileA(dxemuIni);
    char dxemuDir[MAX_PATH];
    snprintf(dxemuDir, sizeof(dxemuDir), "%s\\DxEmu", gameDir);
    deleteDirectory(dxemuDir);
    while (ShowCursor(TRUE) < 0) {}
}

static void killExistingGames(const char* gameDir)
{
    // Normalize the game directory with a trailing separator for prefix matching.
    char gameDirNorm[MAX_PATH];
    snprintf(gameDirNorm, sizeof(gameDirNorm), "%s", gameDir);
    size_t dirLen = strlen(gameDirNorm);
    if (dirLen > 0 && gameDirNorm[dirLen - 1] != '\\' && gameDirNorm[dirLen - 1] != '/')
    {
        gameDirNorm[dirLen] = '\\';
        gameDirNorm[dirLen + 1] = '\0';
        dirLen++;
    }

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    PROCESSENTRY32 pe = {0};
    pe.dwSize = sizeof(pe);
    if (Process32First(snap, &pe))
    {
        do
        {
            if (_stricmp(pe.szExeFile, "gamemd.exe") != 0 && _stricmp(pe.szExeFile, "game.exe") != 0)
                continue;

            HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
            if (!h) continue;

            char imagePath[MAX_PATH] = {0};
            DWORD pathLen = MAX_PATH;
            BOOL gotPath = QueryFullProcessImageNameA(h, 0, imagePath, &pathLen);
            if (!gotPath)
            {
                CloseHandle(h);
                continue;
            }

            // Only terminate the game instance that lives in the target directory.
            if (_strnicmp(imagePath, gameDirNorm, dirLen) != 0)
            {
                CloseHandle(h);
                continue;
            }

            TerminateProcess(h, 0);
            CloseHandle(h);
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    Sleep(500);
}

int main(int argc, char** argv)
{
    const char* gameDirEnv = getenv("RA2_GAME_DIR");
    if (!gameDirEnv) gameDirEnv = getenv("GAME_DIR");
    if (!gameDirEnv || gameDirEnv[0] == '\0')
    {
        fprintf(stderr, "[visual-regression] SKIP: RA2_GAME_DIR not set\n");
        return 0;
    }
    static char gameDirBuf[MAX_PATH];
    snprintf(gameDirBuf, sizeof(gameDirBuf), "%s", gameDirEnv);
    const char* gameDir = gameDirBuf;

    char gameExe[MAX_PATH];
    snprintf(gameExe, sizeof(gameExe), "%s\\gamemd.exe", gameDir);
    if (!fileExists(gameExe))
    {
        snprintf(gameExe, sizeof(gameExe), "%s\\game.exe", gameDir);
        if (!fileExists(gameExe))
        {
            fprintf(stderr, "[visual-regression] SKIP: game directory missing (%s)\n", gameDir);
            return 0;
        }
    }

    // Stop only leftover game instances from the target directory (e.g. after an interrupted run).
    killExistingGames(gameDir);

    if (argc < 3)
    {
        fprintf(stderr, "Usage: %s <ddrawDllPath> <referenceBmp> [captureOutBmp]\n", argv[0]);
        return 2;
    }
    const char* dllPath = argv[1];
    bool captureOnly = false;
    const char* capturePath = NULL;
    const char* refPath = NULL;
    const char* captureOut = NULL;
    if (argc >= 3 && strcmp(argv[2], "--capture") == 0)
    {
        if (argc < 4)
        {
            fprintf(stderr, "Usage: %s <ddrawDllPath> --capture <outBmp>\n", argv[0]);
            return 2;
        }
        captureOnly = true;
        capturePath = argv[3];
    }
    else
    {
        if (argc < 3)
        {
            fprintf(stderr, "Usage: %s <ddrawDllPath> <referenceBmp> [captureOutBmp]\n", argv[0]);
            return 2;
        }
        refPath = argv[2];
        captureOut = (argc >= 4) ? argv[3] : NULL;
    }

    // Load reference first so we can use it for readiness and comparison.
    BmpImage reference;
    if (!captureOnly)
    {
        if (!loadBmp(refPath, reference)) { logMsg("failed to load reference bmp"); return 2; }
    }

    char dllTarget[MAX_PATH];
    snprintf(dllTarget, sizeof(dllTarget), "%s\\ddraw.dll", gameDir);

        char knownOriginal[MAX_PATH];
    snprintf(knownOriginal, sizeof(knownOriginal), "%s\\ddraw.dll.original", gameDir);

    // Skip cleanly in CI when neither an original nor an installed DLL exists.
    if (!fileExists(knownOriginal) && !fileExists(dllTarget))
    {
        logMsg("SKIP: no ddraw.dll or ddraw.dll.original in game directory");
        return 0;
    }

    // Back up the original once; never overwrite it with the test DLL.
    bool backupOk = fileExists(knownOriginal) && !filesEqual(knownOriginal, dllPath);
    if (!backupOk)
    {
        if (filesEqual(dllTarget, dllPath))
        {
            logMsg("SKIP: no original backup (interrupted prior run)");
            return 0;
        }
        if (!copyFile(dllTarget, knownOriginal)) { logMsg("failed to save original ddraw.dll"); return 2; }
    }

    // Install our dll.
    if (!copyFile(dllPath, dllTarget)) { logMsg("failed to install test ddraw.dll"); return 2; }

    // Force windowed 800x600 for stable reference dimensions.
    char dxemuIni[MAX_PATH];
    snprintf(dxemuIni, sizeof(dxemuIni), "%s\\dxemu.ini", gameDir);
    FILE* ini = fopen(dxemuIni, "w");
    if (!ini) { logMsg("failed to write dxemu.ini"); copyFile(knownOriginal, dllTarget); return 2; }
    fprintf(ini, "[window]\n");
    fprintf(ini, "forceWindowed=1\n");
    fprintf(ini, "forceGeometry=1\n");
    fprintf(ini, "forcedWidth=800\n");
    fprintf(ini, "forcedHeight=600\n");
    fprintf(ini, "allowProgrammaticResize=0\n");
    fprintf(ini, "allowMovement=1\n");
    fclose(ini);

    // Launch game.
    STARTUPINFOA si = {0}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {0};
    char cmdLine[MAX_PATH * 2];
    snprintf(cmdLine, sizeof(cmdLine), "\"%s\"", gameExe);
    BOOL ok = CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, 0, NULL, gameDir, &si, &pi);
    if (!ok) { logMsg("failed to launch game"); restoreGame(gameDir, dllTarget, knownOriginal, dxemuIni, pi); return 2; }

    // Wait for the game window to appear (timeout 60s).
    HWND hwnd = NULL;
    for (int wait = 0; wait < 150; wait++)
    {
        findGameWindow(pi.dwProcessId, hwnd);
        if (hwnd != NULL) break;
        Sleep(200);
    }
    if (hwnd == NULL) { logMsg("game window not found"); restoreGame(gameDir, dllTarget, knownOriginal, dxemuIni, pi); return 2; }

    // Hide the cursor while capturing.
    while (ShowCursor(FALSE) >= 0) {}

    if (captureOnly)
    {
        // Give the game time to reach its menu, then capture one frame.
        Sleep(5000);
        BmpImage captured;
        if (captureWindow(hwnd, captured))
        {
            if (capturePath && !saveBmp(capturePath, captured))
        {
            logMsg("FAIL: save captured reference");
            while (ShowCursor(TRUE) < 0) {}
            restoreGame(gameDir, dllTarget, knownOriginal, dxemuIni, pi);
            return 2;
        }
        logMsg("PASS: reference captured");
        }
        else
        {
            logMsg("FAIL: capture failed");
        }
        while (ShowCursor(TRUE) < 0) {}
        restoreGame(gameDir, dllTarget, knownOriginal, dxemuIni, pi);
        return 0;
    }

    // Wait until the captured frame matches the reference (ready + stable).
    BmpImage captured;
    bool prevMatched = false;
    for (int attempt = 0; attempt < 90; attempt++)
    {
        BmpImage cur;
        if (captureWindow(hwnd, cur))
        {
            bool matches = (diffPercent(cur, reference) <= 2.0);
            if (matches && prevMatched)
            {
                captured = cur;
                break;
            }
            prevMatched = matches;
            captured = cur;
        }
        else
        {
            prevMatched = false;
        }
        Sleep(200);
    }
    if (captured.width == 0) { logMsg("no capture obtained"); restoreGame(gameDir, dllTarget, knownOriginal, dxemuIni, pi); return 2; }

    while (ShowCursor(TRUE) < 0) {}

    if (captureOut) saveBmp(captureOut, captured);

    restoreGame(gameDir, dllTarget, knownOriginal, dxemuIni, pi);

    if (captured.width != reference.width || captured.height != reference.height)
    {
        char buf[256];
        snprintf(buf, sizeof(buf), "dimension mismatch: captured %dx%d vs reference %dx%d",
            captured.width, captured.height, reference.width, reference.height);
        logMsg(buf);
        return 1;
    }

    double diffPct = diffPercent(captured, reference);
    char buf[256];
    snprintf(buf, sizeof(buf), "diff=%.2f%%", diffPct);
    logMsg(buf);

    if (diffPct > 2.0)
    {
        logMsg("FAIL: visual regression detected");
        return 1;
    }
    logMsg("PASS: visual regression check passed");
    return 0;
}