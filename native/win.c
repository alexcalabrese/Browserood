// What Browserood needs from Windows that Blood's ui doesn't offer: one running copy that takes links
// from the others, the tray icon, the default browser, the installed browsers and the pointer's
// place. Everything runs on the main thread, inside ui's message pump. src/system.blood declares the
// same functions.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "updates.h"

enum { COMMAND_NONE = 0, COMMAND_RESTORE = 1, COMMAND_QUIT = 2, COMMAND_PREFERENCES = 3 };
enum { COMMAND_UPDATE = 100 };
enum { WM_TRAY = WM_APP + 40, WM_RESTART };
// Marks our WM_COPYDATA messages.
#define LINK_MARK 0x42524F57u
// Links waiting to be shown; more than this and the oldest go.
#define MAX_URLS 16
// Longer than any link browsers accept from the command line.
#define MAX_URL_BYTES 65536u

static const wchar_t AGENT[] = L"BrowseroodAgent";
static const wchar_t PROG_ID[] = L"BrowseroodURL";
static const wchar_t CLASS_KEY[] = L"Software\\Classes\\BrowseroodURL";
static const wchar_t CLIENTS[] = L"Software\\Clients\\StartMenuInternet";
static const wchar_t CLIENT_KEY[] = L"Software\\Clients\\StartMenuInternet\\Browserood";

static struct { uint8_t *bytes; size_t len; } g_urls[MAX_URLS];
static size_t g_url_count;
static uint32_t g_command = COMMAND_NONE;
static HWND g_agent;
static UINT g_taskbar_created;
static HICON g_icon;
static HANDLE g_only;
static bool g_restart;

// -- Text -------------------------------------------------------------------------------------

// UTF-8 as a new NUL-terminated wide string, or NULL. Free it with free().
static wchar_t *widen(const uint8_t *s, size_t n) {
    if (n > INT_MAX / 2) return NULL;
    int len = n ? MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, NULL, 0) : 0;
    wchar_t *w = calloc((size_t)len + 1, sizeof *w);
    if (w && len) MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, w, len);
    return w;
}

// Appends `w` as UTF-8 at `*at`, writing only what fits in `n`, and moves `*at` by the full length.
static void put_text(uint8_t *out, size_t n, size_t *at, const wchar_t *w) {
    int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL) - 1;
    if (len <= 0) return;
    char *s = malloc((size_t)len + 1);
    if (!s) return;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s, len + 1, NULL, NULL);
    if (out && *at + (size_t)len <= n) memcpy(out + *at, s, (size_t)len);
    *at += (size_t)len;
    free(s);
}

// -- Links ------------------------------------------------------------------------------------

static void push_url(const uint8_t *bytes, size_t len) {
    uint8_t *copy = malloc(len);
    if (!copy) return;
    memcpy(copy, bytes, len);
    if (g_url_count == MAX_URLS) {
        free(g_urls[0].bytes);
        memmove(g_urls, g_urls + 1, sizeof g_urls[0] * (MAX_URLS - 1));
        g_url_count--;
    }
    g_urls[g_url_count].bytes = copy;
    g_urls[g_url_count].len = len;
    g_url_count++;
}

// The length of the oldest waiting link, or 0 when there is none. Copies it to `out` and drops it
// only if it fits.
uint64_t browserood_next_url(uint8_t *out, size_t n) {
    if (!g_url_count) return 0;
    size_t len = g_urls[0].len;
    if (out && len <= n) {
        memcpy(out, g_urls[0].bytes, len);
        free(g_urls[0].bytes);
        g_url_count--;
        memmove(g_urls, g_urls + 1, sizeof g_urls[0] * g_url_count);
    }
    return len;
}

uint32_t browserood_next_command(void) {
    uint32_t c = g_command;
    g_command = COMMAND_NONE;
    return c;
}

// Gives `url` to the copy that is already running, or asks it for its preferences when there is no
// link. Returns 1 when that worked and this copy should exit, 0 when this is the only copy.
uint32_t browserood_hand_over(const uint8_t *url, size_t n) {
    // Held until the process ends.
    g_only = CreateMutexW(NULL, FALSE, L"Local\\BrowseroodRunning");
    if (!g_only || GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    // The other copy may still be starting.
    HWND agent = NULL;
    for (int i = 0; i < 100 && !(agent = FindWindowW(AGENT, NULL)); i++) Sleep(50);
    if (!agent) return 1;
    // Only the copy the user just started may bring a window to the front, so pass that on.
    DWORD pid = 0;
    GetWindowThreadProcessId(agent, &pid);
    AllowSetForegroundWindow(pid);
    COPYDATASTRUCT data = { LINK_MARK, n <= MAX_URL_BYTES ? (DWORD)n : 0, (void *)url };
    DWORD_PTR ignored = 0;
    SendMessageTimeoutW(agent, WM_COPYDATA, 0, (LPARAM)&data, SMTO_ABORTIFHUNG, 5000, &ignored);
    return 1;
}

// -- Tray icon --------------------------------------------------------------------------------

extern const unsigned char browserood_ico[];
extern const size_t browserood_ico_size;

static HICON load_icon(int side) {
    // An .ico file: a header of 6 bytes, then 16 for each picture, from small to large.
    uint16_t count;
    memcpy(&count, browserood_ico + 4, sizeof count);
    const unsigned char *entry = browserood_ico + 6;
    // A width of 0 means 256. Take the first picture that is large enough.
    for (uint16_t i = 1; i < count && entry[0] && entry[0] < side; i++) entry += 16;
    uint32_t size, start;
    memcpy(&size, entry + 8, sizeof size);
    memcpy(&start, entry + 12, sizeof start);
    if (start > browserood_ico_size || size > browserood_ico_size - start) return NULL;
    return CreateIconFromResourceEx((BYTE *)browserood_ico + start, size, TRUE, 0x00030000, side, side, LR_DEFAULTCOLOR);
}

// The app's icon in the size that `metric` names. It comes from the program's own data and not from
// a resource: Blood adds one with the manifest, and the linker takes only one.
static HICON own_icon(int metric) {
    static HICON tray_icon, window_icon;
    HICON *icon = metric == SM_CXSMICON ? &tray_icon : &window_icon;
    if (!*icon) *icon = load_icon(GetSystemMetrics(metric));
    return *icon;
}

static void show_icon(void) {
    NOTIFYICONDATAW d = { .cbSize = sizeof d, .hWnd = g_agent, .uID = 1, .uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP };
    d.uCallbackMessage = WM_TRAY;
    d.hIcon = g_icon;
    lstrcpynW(d.szTip, L"Browserood", ARRAYSIZE(d.szTip));
    Shell_NotifyIconW(NIM_ADD, &d);
}

static void remove_icon(void) {
    NOTIFYICONDATAW d = { .cbSize = sizeof d, .hWnd = g_agent, .uID = 1 };
    if (g_agent) Shell_NotifyIconW(NIM_DELETE, &d);
}

// Ends the app and starts it again, for an update. Any thread may call this.
void browserood_restart(void) { PostMessageW(g_agent, WM_RESTART, 0, 0); }

// Runs when the app ends.
static void start_again(void) {
    wchar_t exe[1024];
    DWORD n = GetModuleFileNameW(NULL, exe, ARRAYSIZE(exe));
    if (!g_restart || n == 0 || n >= ARRAYSIZE(exe)) return;
    // Otherwise the new copy would think that this one is still there to take links.
    if (g_only) CloseHandle(g_only);
    STARTUPINFOW si = { .cb = sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}

static void show_menu(void) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    AppendMenuW(menu, MF_STRING, COMMAND_RESTORE, L"Restore recently closed URL");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, COMMAND_PREFERENCES, L"Preferences...");
    if (browserood_updates() != UPDATES_NONE) {
        AppendMenuW(menu, MF_STRING, COMMAND_UPDATE, browserood_updates() == UPDATES_FOUND ? L"Update Browserood..." : L"Check for Updates...");
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, COMMAND_QUIT, L"Quit");
    POINT p = { 0, 0 };
    GetCursorPos(&p);
    // Without these two calls the menu stays open when the user clicks elsewhere.
    SetForegroundWindow(g_agent);
    UINT picked = (UINT)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, p.x, p.y, 0, g_agent, NULL);
    PostMessageW(g_agent, WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (picked == COMMAND_UPDATE) browserood_update();
    else if (picked) g_command = picked;
}

static LRESULT CALLBACK agent_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COPYDATA) {
        // Any program can send this. The link is checked like every other one before it's used.
        const COPYDATASTRUCT *d = (const COPYDATASTRUCT *)lp;
        if (!d || d->dwData != LINK_MARK) return FALSE;
        if (d->cbData > 0 && d->cbData <= MAX_URL_BYTES && d->lpData) push_url(d->lpData, d->cbData);
        else g_command = COMMAND_PREFERENCES;
        return TRUE;
    }
    if (msg == WM_TRAY) {
        if (LOWORD(lp) == WM_LBUTTONUP || LOWORD(lp) == WM_RBUTTONUP) show_menu();
        return 0;
    }
    if (msg == WM_RESTART) {
        g_restart = true;
        g_command = COMMAND_QUIT;
        return 0;
    }
    // Explorer restarted, and forgot the icon.
    if (g_taskbar_created && msg == g_taskbar_created) {
        show_icon();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// Stays in the background, waiting for links.
uint32_t browserood_resident(void) { return 1; }

static bool registered(void);
static void register_browser(void);
static bool login_value(void);
static void write_login_value(void);

// Starts taking links and shows the tray icon. The first call, before ui opens its window, does
// nothing: a window made that early would keep ui from setting up sharp drawing on dense displays.
// Links sent meanwhile wait in browserood_hand_over.
void browserood_start(void) {
    static bool called;
    if (!called) { called = true; return; }
    if (g_agent) return;
    HINSTANCE self = GetModuleHandleW(NULL);
    WNDCLASSW wc = { .lpfnWndProc = agent_proc, .hInstance = self, .lpszClassName = AGENT };
    if (!RegisterClassW(&wc)) return;
    g_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    g_icon = own_icon(SM_CXSMICON);
    // Never shown. Not a message-only window, because those don't hear that Explorer restarted.
    g_agent = CreateWindowExW(WS_EX_TOOLWINDOW, AGENT, L"Browserood", WS_POPUP, 0, 0, 0, 0, NULL, NULL, self, NULL);
    if (!g_agent) return;
    show_icon();
    atexit(start_again);
    atexit(remove_icon);
    // The program may have moved since it was registered.
    if (registered()) register_browser();
    if (login_value()) write_login_value();
}

// -- Default browser --------------------------------------------------------------------------

static void set_value(const wchar_t *key, const wchar_t *name, const wchar_t *value) {
    RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, value, (DWORD)((wcslen(value) + 1) * sizeof(wchar_t)));
}

static bool registered(void) {
    return RegGetValueW(HKEY_CURRENT_USER, CLASS_KEY, NULL, RRF_RT_REG_SZ, NULL, NULL, NULL) == ERROR_SUCCESS;
}

// Lists this program among the user's browsers. Only for this user, so it needs no administrator.
static void register_browser(void) {
    wchar_t exe[1024], link[1100], bare[1100], icon[1100];
    DWORD n = GetModuleFileNameW(NULL, exe, ARRAYSIZE(exe));
    if (n == 0 || n >= ARRAYSIZE(exe)) return;
    wnsprintfW(link, ARRAYSIZE(link), L"\"%s\" \"%%1\"", exe);
    wnsprintfW(bare, ARRAYSIZE(bare), L"\"%s\"", exe);
    wnsprintfW(icon, ARRAYSIZE(icon), L"%s,0", exe);

    set_value(CLASS_KEY, NULL, L"Browserood link");
    set_value(CLASS_KEY, L"URL Protocol", L"");
    set_value(L"Software\\Classes\\BrowseroodURL\\DefaultIcon", NULL, icon);
    set_value(L"Software\\Classes\\BrowseroodURL\\shell\\open\\command", NULL, link);

    set_value(CLIENT_KEY, NULL, L"Browserood");
    set_value(L"Software\\Clients\\StartMenuInternet\\Browserood\\DefaultIcon", NULL, icon);
    set_value(L"Software\\Clients\\StartMenuInternet\\Browserood\\shell\\open\\command", NULL, bare);
    static const wchar_t CAPS[] = L"Software\\Clients\\StartMenuInternet\\Browserood\\Capabilities";
    static const wchar_t LINKS[] = L"Software\\Clients\\StartMenuInternet\\Browserood\\Capabilities\\URLAssociations";
    set_value(CAPS, L"ApplicationName", L"Browserood");
    set_value(CAPS, L"ApplicationDescription", L"Choose a browser for each link");
    set_value(CAPS, L"ApplicationIcon", icon);
    set_value(LINKS, L"http", PROG_ID);
    set_value(LINKS, L"https", PROG_ID);
    set_value(L"Software\\RegisteredApplications", L"Browserood", CAPS);
}

// 1 when this app is the default browser.
uint32_t browserood_is_default(void) {
    wchar_t id[128];
    DWORD n = ARRAYSIZE(id);
    return SUCCEEDED(AssocQueryStringW(ASSOCF_IS_PROTOCOL, ASSOCSTR_PROGID, L"https", NULL, id, &n)) && wcscmp(id, PROG_ID) == 0;
}

// Registers this app and opens the page in Settings where the user can choose it. Windows doesn't
// let an app make itself the default.
void browserood_make_default(void) {
    register_browser();
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST | SHCNF_FLUSHNOWAIT, NULL, NULL);
    if (browserood_is_default()) return;
    ShellExecuteW(NULL, L"open", L"ms-settings:defaultapps?registeredAppUser=Browserood", NULL, NULL, SW_SHOWNORMAL);
}

// -- Start at login ---------------------------------------------------------------------------

static const wchar_t RUN_KEY[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
// Where Task Manager and Settings note which of those are turned off.
static const wchar_t APPROVED_KEY[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";

static bool login_value(void) {
    return RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, L"Browserood", RRF_RT_REG_SZ, NULL, NULL, NULL) == ERROR_SUCCESS;
}

static void write_login_value(void) {
    wchar_t exe[1024], run[1100];
    DWORD n = GetModuleFileNameW(NULL, exe, ARRAYSIZE(exe));
    if (n == 0 || n >= ARRAYSIZE(exe)) return;
    wnsprintfW(run, ARRAYSIZE(run), L"\"%s\" --hidden", exe);
    set_value(RUN_KEY, L"Browserood", run);
}

// 1 when Windows starts this app at login.
uint32_t browserood_starts_at_login(void) {
    if (!login_value()) return 0;
    BYTE note[64];
    DWORD n = sizeof note;
    // An odd first byte means turned off.
    if (RegGetValueW(HKEY_CURRENT_USER, APPROVED_KEY, L"Browserood", RRF_RT_REG_BINARY, NULL, note, &n) != ERROR_SUCCESS || n == 0) return 1;
    return (note[0] & 1) == 0;
}

void browserood_start_at_login(uint32_t on) {
    RegDeleteKeyValueW(HKEY_CURRENT_USER, APPROVED_KEY, L"Browserood");
    if (on) write_login_value();
    else RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, L"Browserood");
}

// -- Other browsers ---------------------------------------------------------------------------

static bool read_text(HKEY root, const wchar_t *key, wchar_t *out, DWORD chars) {
    DWORD bytes = chars * sizeof(wchar_t);
    return RegGetValueW(root, key, NULL, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, NULL, out, &bytes) == ERROR_SUCCESS && out[0];
}

static void list_clients(HKEY root, uint8_t *out, size_t n, size_t *at) {
    HKEY clients;
    if (RegOpenKeyExW(root, CLIENTS, 0, KEY_READ, &clients) != ERROR_SUCCESS) return;
    wchar_t id[256];
    for (DWORD i = 0;; i++) {
        DWORD len = ARRAYSIZE(id);
        LSTATUS r = RegEnumKeyExW(clients, i, id, &len, NULL, NULL, NULL, NULL);
        if (r == ERROR_MORE_DATA) continue;
        if (r != ERROR_SUCCESS) break;
        if (wcscmp(id, L"Browserood") == 0) continue;
        wchar_t key[320], name[256], command[2048];
        if (!read_text(clients, id, name, ARRAYSIZE(name))) lstrcpynW(name, id, ARRAYSIZE(name));
        wnsprintfW(key, ARRAYSIZE(key), L"%s\\shell\\open\\command", id);
        if (!read_text(clients, key, command, ARRAYSIZE(command))) continue;
        put_text(out, n, at, name);
        put_text(out, n, at, L"\t");
        put_text(out, n, at, command);
        put_text(out, n, at, L"\n");
    }
    RegCloseKey(clients);
}

// The browsers registered on this computer, one per line: name, tab, command. Returns the length
// needed; `out` is complete only if that fits.
uint64_t browserood_clients(uint8_t *out, size_t n) {
    size_t at = 0;
    list_clients(HKEY_CURRENT_USER, out, n, &at);
    list_clients(HKEY_LOCAL_MACHINE, out, n, &at);
    return at;
}

// Starts the program `exe` with the command line `line`, without a shell. Returns 1 when it started.
uint32_t browserood_launch(const uint8_t *exe, size_t exe_n, const uint8_t *line, size_t line_n) {
    wchar_t *we = widen(exe, exe_n), *wl = widen(line, line_n);
    STARTUPINFOW si = { .cb = sizeof si };
    PROCESS_INFORMATION pi = { 0 };
    BOOL ok = we && wl && CreateProcessW(we, wl, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
    if (ok) {
        // So the browser may come to the front.
        AllowSetForegroundWindow(pi.dwProcessId);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    free(we);
    free(wl);
    return ok ? 1 : 0;
}

// Draws the icon of the program `exe` into `rgba`, `side` by `side` pixels. Returns 1 when it has one.
uint32_t browserood_icon(const uint8_t *exe, size_t exe_n, uint32_t side, uint8_t *rgba, size_t n) {
    size_t pixels = (size_t)side * side;
    if (side == 0 || side > 256 || n < pixels * 4) return 0;
    wchar_t *path = widen(exe, exe_n);
    HICON icon = NULL;
    HRESULT got = path ? SHDefExtractIconW(path, 0, 0, &icon, NULL, side) : E_FAIL;
    free(path);
    if (got != S_OK || !icon) return 0;

    // Drawn on black and on white: the difference is the transparency, whatever kind of icon it is.
    BITMAPINFO bi = { .bmiHeader = { .biSize = sizeof bi.bmiHeader, .biWidth = (LONG)side, .biHeight = -(LONG)side, .biPlanes = 1, .biBitCount = 32, .biCompression = BI_RGB } };
    uint32_t ok = 0;
    uint8_t *shot[2] = { NULL, NULL };
    HBITMAP bmp[2] = { NULL, NULL };
    HDC dc = CreateCompatibleDC(NULL);
    for (int i = 0; dc && i < 2; i++) {
        bmp[i] = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&shot[i], NULL, 0);
        if (!bmp[i]) break;
        HGDIOBJ old = SelectObject(dc, bmp[i]);
        RECT all = { 0, 0, (LONG)side, (LONG)side };
        FillRect(dc, &all, (HBRUSH)GetStockObject(i ? WHITE_BRUSH : BLACK_BRUSH));
        ok = DrawIconEx(dc, 0, 0, icon, (int)side, (int)side, 0, NULL, DI_NORMAL) ? 1 : 0;
        GdiFlush();
        SelectObject(dc, old);
    }
    if (ok && bmp[0] && bmp[1]) {
        for (size_t i = 0; i < pixels; i++) {
            const uint8_t *b = shot[0] + i * 4, *w = shot[1] + i * 4;
            int a = 255 - (w[1] - b[1]);
            a = a < 0 ? 0 : a > 255 ? 255 : a;
            for (int c = 0; c < 3; c++) {
                int v = a ? (b[2 - c] * 255 + a / 2) / a : 0;
                rgba[i * 4 + (size_t)c] = (uint8_t)(v > 255 ? 255 : v);
            }
            rgba[i * 4 + 3] = (uint8_t)a;
        }
    } else {
        ok = 0;
    }
    for (int i = 0; i < 2; i++) if (bmp[i]) DeleteObject(bmp[i]);
    if (dc) DeleteDC(dc);
    DestroyIcon(icon);
    return ok;
}

// -- Looks -------------------------------------------------------------------------------------

typedef struct { const wchar_t *title; HWND found; } Wanted;

static BOOL CALLBACK is_wanted(HWND w, LPARAM p) {
    Wanted *want = (Wanted *)p;
    wchar_t title[64];
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid != GetCurrentProcessId() || GetWindowTextW(w, title, ARRAYSIZE(title)) == 0 || wcscmp(title, want->title) != 0) return TRUE;
    want->found = w;
    return FALSE;
}

// Gives this app's window `title` round corners and a dark or light title bar. A version of
// Windows that lacks one of these keeps its own look.
void browserood_dress(const uint8_t *title, size_t n, uint32_t is_dark) {
    // DWMWA_USE_IMMERSIVE_DARK_MODE, and DWMWA_WINDOW_CORNER_PREFERENCE with DWMWCP_ROUND. Older
    // SDKs lack the names.
    enum { DARK = 20, CORNERS = 33, ROUND = 2 };
    wchar_t *wide = widen(title, n);
    Wanted want = { .title = wide };
    if (wide) EnumWindows(is_wanted, (LPARAM)&want);
    free(wide);
    if (!want.found) return;
    BOOL dark = is_dark != 0;
    DWORD corners = ROUND;
    DwmSetWindowAttribute(want.found, DARK, &dark, sizeof dark);
    DwmSetWindowAttribute(want.found, CORNERS, &corners, sizeof corners);
    SendMessageW(want.found, WM_SETICON, ICON_BIG, (LPARAM)own_icon(SM_CXICON));
    SendMessageW(want.found, WM_SETICON, ICON_SMALL, (LPARAM)own_icon(SM_CXSMICON));
}

// 1 when Windows is set to dark colours for apps. Versions without the setting are light.
uint32_t browserood_is_dark(void) {
    DWORD light = 1, n = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &n);
    return light == 0;
}

// -- Pointer and focus ------------------------------------------------------------------------

// Writes the pointer's place the way ui counts it: from the top left, with each display starting at
// its real corner and measured in points from there. Returns 2, which means y goes down.
uint32_t browserood_pointer(float *xy, size_t n) {
    POINT p;
    if (!xy || n < 2 || !GetCursorPos(&p)) return 0;
    HMONITOR mon = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { .cbSize = sizeof mi };
    UINT dx = 96, dy = 96;
    if (!GetMonitorInfoW(mon, &mi)) return 0;
    if (FAILED(GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dx, &dy)) || dx == 0) dx = 96;
    float scale = (float)dx / 96.0f;
    xy[0] = (float)mi.rcMonitor.left + (float)(p.x - mi.rcMonitor.left) / scale;
    xy[1] = (float)mi.rcMonitor.top + (float)(p.y - mi.rcMonitor.top) / scale;
    return 2;
}

// Windows itself gives the focus back to the app that was in front when a window hides.
int32_t browserood_front_app(void) { return 0; }
