/* Process-local Vulkan layer bootstrap for UFC 3 sacredfire-game.exe. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <wchar.h>
#include <string.h>
#include <stdint.h>

static HMODULE system_winmm;

static int read_ini_digit(const wchar_t *bin, const char *key, size_t key_len, char max_digit) {
    wchar_t ini[MAX_PATH];
    wsprintfW(ini, L"%ls\\ufc3-quit-menu.ini", bin);
    HANDLE file = CreateFileW(ini, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        wsprintfW(ini, L"%ls\\ufc4-quit-menu.ini", bin);
        file = CreateFileW(ini, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    }
    if (file == INVALID_HANDLE_VALUE) return -1;
    int found = -1;
    char data[16384];
    DWORD size = 0;
    if (ReadFile(file, data, sizeof(data), &size, NULL) && size < sizeof(data)) {
        for (DWORD i = 0; i + key_len < size; i++) {
            if ((i == 0 || data[i - 1] == '\n') && !memcmp(data + i, key, key_len) &&
                data[i + key_len] >= '0' && data[i + key_len] <= max_digit &&
                (i + key_len + 1 == size || data[i + key_len + 1] == '\r' || data[i + key_len + 1] == '\n'))
                found = data[i + key_len] - '0';
        }
    }
    CloseHandle(file);
    return found;
}

static int sync_sacredfire_movies(int enabled) {
    wchar_t path[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", path, MAX_PATH);
    if (!n || n >= MAX_PATH - 34) return -1;
    lstrcatW(path, L"\\UFC3Native\\sacredfire.ini");
    HANDLE file = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return -1;
    char data[16384];
    DWORD size = 0, at = 0, found = 0;
    int result = -1;
    if (ReadFile(file, data, sizeof(data), &size, NULL) && size < sizeof(data)) {
        const char key[] = "skip_movies=";
        for (DWORD i = 0; i + sizeof(key) <= size; i++) {
            if ((i == 0 || data[i - 1] == '\n') && !memcmp(data + i, key, sizeof(key) - 1) &&
                (data[i + sizeof(key) - 1] == '0' || data[i + sizeof(key) - 1] == '1') &&
                (i + sizeof(key) == size || data[i + sizeof(key)] == '\r' || data[i + sizeof(key)] == '\n')) {
                at = i + sizeof(key) - 1;
                found++;
            }
        }
        if (found == 1) {
            if (data[at] == '0' + enabled) result = 0;
            else {
                DWORD written = 0;
                char digit = (char)('0' + enabled);
                if (SetFilePointer(file, (LONG)at, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
                    WriteFile(file, &digit, 1, &written, NULL) && written == 1 && FlushFileBuffers(file))
                    result = 1;
            }
        }
    }
    CloseHandle(file);
    return result;
}

static int u3_env_has(const wchar_t *list, const wchar_t *value) {
    size_t length = wcslen(value);
    for (const wchar_t *start = list; *start;) {
        const wchar_t *end = wcschr(start, L';');
        size_t count = end ? (size_t)(end - start) : wcslen(start);
        if (count == length && !_wcsnicmp(start, value, length)) return 1;
        if (!end) break;
        start = end + 1;
    }
    return 0;
}

static int u3_path_merge(wchar_t *value, size_t capacity, const wchar_t *list) {
    for (const wchar_t *start = list; *start;) {
        const wchar_t *end = wcschr(start, L';');
        size_t count = end ? (size_t)(end - start) : wcslen(start);
        if (count) {
            wchar_t part[16000];
            if (count >= 16000) return 0;
            wmemcpy(part, start, count);
            part[count] = 0;
            if (!u3_env_has(value, part)) {
                size_t used = wcslen(value);
                if (used + count + 2 > capacity) return 0;
                value[used++] = L';';
                wmemcpy(value + used, part, count + 1);
            }
        }
        if (!end) break;
        start = end + 1;
    }
    return 1;
}

static __declspec(noinline) void enable_layer(HMODULE self) {
    wchar_t exe[MAX_PATH], path[MAX_PATH], existing[16000], value[16384];
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH) || !wcsstr(exe, L"sacredfire-game.exe")) return;
    if (!GetModuleFileNameW(self, path, MAX_PATH)) return;
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash) return;
    *slash = 0;
    wchar_t required[MAX_PATH];
    wsprintfW(required, L"%ls\\ufc3_actions_layer.json", path);
    if (GetFileAttributesW(required) == INVALID_FILE_ATTRIBUTES) return;
    lstrcpyW(value, path);
    DWORD n = GetEnvironmentVariableW(L"VK_LAYER_PATH", existing, 16000);
    int complete = n < 16000 && u3_path_merge(value, 16384, n ? existing : L"");
    n = GetEnvironmentVariableW(L"VK_ADD_LAYER_PATH", existing, 16000);
    complete = complete && n < 16000 && u3_path_merge(value, 16384, n ? existing : L"");
    if (complete) SetEnvironmentVariableW(L"VK_LAYER_PATH", value);
    if (n < 16000 && (!n || !u3_env_has(existing, path))) {
        lstrcpyW(value, path);
        if (n) { lstrcatW(value, L";"); lstrcatW(value, existing); }
        SetEnvironmentVariableW(L"VK_ADD_LAYER_PATH", value);
    }
    n = GetEnvironmentVariableW(L"VK_ADD_IMPLICIT_LAYER_PATH", existing, 16000);
    if (n < 16000 && (!n || !u3_env_has(existing, path))) {
        lstrcpyW(value, path);
        if (n) { lstrcatW(value, L";"); lstrcatW(value, existing); }
        SetEnvironmentVariableW(L"VK_ADD_IMPLICIT_LAYER_PATH", value);
    }
    n = GetEnvironmentVariableW(L"VK_INSTANCE_LAYERS", existing, 16000);
    if (n < 16000 && (!n || !u3_env_has(existing, L"VK_LAYER_UFC3_actions"))) {
        lstrcpyW(value, L"VK_LAYER_UFC3_actions");
        if (n) { lstrcatW(value, L";"); lstrcatW(value, existing); }
        SetEnvironmentVariableW(L"VK_INSTANCE_LAYERS", value);
    }
    int preference = read_ini_digit(path, "SkipStartupSplashes=", 20, '1');
    if (preference >= 0) {
        SetEnvironmentVariableW(L"BB_SKIP_MOVIES", preference ? L"1" : NULL);
        sync_sacredfire_movies(preference);
    }
    int readback = read_ini_digit(path, "AvatarReadback=", 15, '2');
    if (readback > 0) SetEnvironmentVariableW(L"BB_READBACK_LINEAR", L"1");
}

MMRESULT WINAPI ProxyTimeBeginPeriod(UINT period) {
    if (!system_winmm) {
        wchar_t path[MAX_PATH];
        GetSystemDirectoryW(path, MAX_PATH);
        lstrcatW(path, L"\\winmm.dll");
        system_winmm = LoadLibraryW(path);
    }
    typedef MMRESULT (WINAPI *Fn)(UINT);
    Fn original = system_winmm ? (Fn)GetProcAddress(system_winmm, "timeBeginPeriod") : NULL;
    return original ? original(period) : TIMERR_NOCANDO;
}

MMRESULT WINAPI ProxyTimeEndPeriod(UINT period) {
    if (!system_winmm) {
        wchar_t path[MAX_PATH];
        GetSystemDirectoryW(path, MAX_PATH);
        lstrcatW(path, L"\\winmm.dll");
        system_winmm = LoadLibraryW(path);
    }
    typedef MMRESULT (WINAPI *Fn)(UINT);
    Fn original = system_winmm ? (Fn)GetProcAddress(system_winmm, "timeEndPeriod") : NULL;
    return original ? original(period) : TIMERR_NOCANDO;
}

BOOL WINAPI DllMain(HMODULE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        enable_layer(self);
    }
    return TRUE;
}
