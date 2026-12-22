/* The av start program for Windows, cataclysm-dda.exe beside the game: what
 * the start script asciiverse/cataclysm-dda does on Linux and macOS. It runs
 * cataclysm.exe from its own folder with --basepath (the data beside it),
 * passes its own arguments on, and returns the game's exit status. The game
 * keeps saves, options and memorials in %LOCALAPPDATA%\cataclysm-dda itself.
 * Like the script, it drops the game's parsed-data cache (data\cache) when
 * the game is a different build from the one that made it, since av keeps
 * files a new release does not ship. TERM is cleared for the game: the
 * curses library then draws through the Windows console instead of looking
 * for a terminal description it does not ship.
 *
 *   cc -O2 -s -municode -o cataclysm-dda.exe asciiverse/launcher.c
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

/* append one argument to cmd, quoted the way CommandLineToArgvW reads it */
static void append_arg(wchar_t *cmd, size_t size, const wchar_t *arg)
{
    size_t n = wcslen(cmd);
    if (n)
        cmd[n++] = L' ';
    cmd[n++] = L'"';
    for (const wchar_t *p = arg;; p++) {
        size_t slashes = 0;
        while (*p == L'\\') {
            slashes++;
            p++;
        }
        if (*p == L'\0') {
            for (size_t i = 0; i < slashes * 2 && n < size - 2; i++)
                cmd[n++] = L'\\';
            break;
        }
        if (*p == L'"') {
            for (size_t i = 0; i < slashes * 2 + 1 && n < size - 2; i++)
                cmd[n++] = L'\\';
        } else {
            for (size_t i = 0; i < slashes && n < size - 2; i++)
                cmd[n++] = L'\\';
        }
        if (n < size - 2)
            cmd[n++] = *p;
    }
    cmd[n++] = L'"';
    cmd[n] = L'\0';
}

/* delete a folder and everything in it */
static void remove_tree(const wchar_t *dir)
{
    wchar_t pattern[MAX_PATH * 2], path[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    swprintf(pattern, MAX_PATH * 2, L"%ls\\*", dir);
    HANDLE h = FindFirstFileW(pattern, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
                continue;
            swprintf(path, MAX_PATH * 2, L"%ls\\%ls", dir, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                remove_tree(path);
            else {
                SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(path);
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir);
}

/* the game's build, as the size and time of its program file */
static void build_stamp(const wchar_t *game, char *out, size_t size)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    out[0] = 0;
    if (GetFileAttributesExW(game, GetFileExInfoStandard, &a))
        snprintf(out, size, "%lu %lu %lu %lu", a.nFileSizeHigh, a.nFileSizeLow,
                 a.ftLastWriteTime.dwHighDateTime, a.ftLastWriteTime.dwLowDateTime);
}

int wmain(int argc, wchar_t **argv)
{
    static wchar_t here[MAX_PATH], game[MAX_PATH], cache[MAX_PATH], stampfile[MAX_PATH];
    static wchar_t cmd[32768];
    char build[128], old[128];

    DWORD len = GetModuleFileNameW(NULL, here, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
        return 1;
    wchar_t *slash = wcsrchr(here, L'\\');
    if (slash)
        slash[1] = L'\0';
    swprintf(game, MAX_PATH, L"%lscataclysm.exe", here);
    swprintf(cache, MAX_PATH, L"%lsdata\\cache", here);
    swprintf(stampfile, MAX_PATH, L"%ls\\.asciiverse-build", cache);

    build_stamp(game, build, sizeof build);
    old[0] = 0;
    FILE *f = _wfopen(stampfile, L"rb");
    if (f) {
        size_t n = fread(old, 1, sizeof old - 1, f);
        old[n] = 0;
        fclose(f);
    }
    DWORD attr = GetFileAttributesW(cache);
    if (attr != INVALID_FILE_ATTRIBUTES && strcmp(old, build) != 0)
        remove_tree(cache);
    if (GetFileAttributesW(cache) == INVALID_FILE_ATTRIBUTES && CreateDirectoryW(cache, NULL)) {
        f = _wfopen(stampfile, L"wb");
        if (f) {
            fputs(build, f);
            fclose(f);
        }
    }

    cmd[0] = L'\0';
    append_arg(cmd, 32768, game);
    append_arg(cmd, 32768, L"--basepath");
    append_arg(cmd, 32768, here);
    for (int i = 1; i < argc; i++)
        append_arg(cmd, 32768, argv[i]);

    SetEnvironmentVariableW(L"TERM", NULL);
    SetCurrentDirectoryW(here);

    STARTUPINFOW si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(game, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        fwprintf(stderr, L"cataclysm-dda: cannot start %ls (error %lu)\n",
                 game, GetLastError());
        return 1;
    }
    /* Ctrl+C belongs to the game; the start program just waits for it */
    SetConsoleCtrlHandler(NULL, TRUE);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)code;
}
