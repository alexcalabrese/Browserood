// Updates on Windows. WinSparkle (https://winsparkle.org) looks for a new version, asks, downloads it
// and checks its signature, all in windows and threads of its own. tools/bundle-windows.ps1 puts its
// DLL beside the program; without it there are no updates. Then this file replaces the program's
// files. Windows lets a program that runs be renamed, so there's no need for an installer.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "updates.h"

void browserood_restart(void); // native/win.c

#define FEED UPDATE_PAGE "/latest/download/appcast-windows.xml"
// What the old files are called until the next start. Not a name that anyone else would use.
#define OLD L".browserood-old"
#define FRESH L"browserood-update"
#define PATH_CHARS 1024
#define MAX_FILES 32

static _Atomic uint32_t g_state = UPDATES_NONE;
static char g_version[32];
static wchar_t g_dir[PATH_CHARS];
static void(__cdecl *g_check)(void);
static void(__cdecl *g_cleanup)(void);

// `g_dir`, a name and an ending as one path. False when it's too long.
static bool path_in(wchar_t out[PATH_CHARS], const wchar_t *sub, const wchar_t *name, const wchar_t *end) {
    return swprintf(out, PATH_CHARS, L"%ls\\%ls%ls%ls%ls", g_dir, sub, sub[0] ? L"\\" : L"", name, end) > 0;
}

static bool there(const wchar_t *path) { return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES; }

// Calls `each` for the plain files in `sub` that match `pattern`, while it returns true.
static bool each_file(const wchar_t *sub, const wchar_t *pattern, bool (*each)(const wchar_t *name)) {
    wchar_t all[PATH_CHARS];
    if (!path_in(all, sub, pattern, L"")) return false;
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(all, &f);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do {
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) ok = each(f.cFileName);
    } while (ok && FindNextFileW(h, &f));
    FindClose(h);
    return ok;
}

static bool delete_fresh(const wchar_t *name) {
    wchar_t path[PATH_CHARS];
    if (path_in(path, FRESH, name, L"")) DeleteFileW(path);
    return true;
}

static bool delete_old(const wchar_t *name) {
    wchar_t path[PATH_CHARS];
    if (path_in(path, L"", name, L"")) DeleteFileW(path);
    return true;
}

static void remove_fresh(void) {
    wchar_t folder[PATH_CHARS];
    each_file(FRESH, L"*", delete_fresh);
    if (path_in(folder, L"", FRESH, L"")) RemoveDirectoryW(folder);
}

// -- Replacing the files ----------------------------------------------------------------------

// Unpacks the archive with the tar that Windows has, without the folder everything in it is in.
static bool unpack(const wchar_t *archive) {
    wchar_t system[MAX_PATH], tar[MAX_PATH + 16], fresh[PATH_CHARS], line[PATH_CHARS * 3];
    UINT n = GetSystemDirectoryW(system, ARRAYSIZE(system));
    if (n == 0 || n >= ARRAYSIZE(system) || !path_in(fresh, L"", FRESH, L"")) return false;
    swprintf(tar, ARRAYSIZE(tar), L"%ls\\tar.exe", system);
    // A file name can't have quotes, and neither path ends with a backslash.
    if (swprintf(line, ARRAYSIZE(line), L"tar.exe -xf \"%ls\" --strip-components=1 -C \"%ls\"", archive, fresh) < 0) return false;
    remove_fresh();
    if (!CreateDirectoryW(fresh, NULL)) return false;
    STARTUPINFOW si = { .cb = sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(tar, line, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, g_dir, &si, &pi)) return false;
    DWORD code = 1;
    WaitForSingleObject(pi.hProcess, 60000);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code == 0;
}

// The feed itself isn't signed, only the archive. So someone in between could offer an old archive as
// a new version, and what counts is the version inside.
static bool is_later(void) {
    wchar_t path[PATH_CHARS];
    char text[32] = { 0 };
    FILE *f;
    if (!path_in(path, FRESH, L"version.txt", L"") || !(f = _wfopen(path, L"rb"))) return false;
    size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    return n > 0 && is_newer(text, g_version);
}

static wchar_t g_moved[MAX_FILES][MAX_PATH];
static size_t g_moved_count;

static bool move_in(const wchar_t *name) {
    wchar_t fresh[PATH_CHARS], here[PATH_CHARS], old[PATH_CHARS];
    if (g_moved_count == MAX_FILES || !path_in(fresh, FRESH, name, L"") || !path_in(here, L"", name, L"") || !path_in(old, L"", name, OLD)) return false;
    if (there(here) && !MoveFileExW(here, old, MOVEFILE_REPLACE_EXISTING)) return false;
    lstrcpynW(g_moved[g_moved_count++], name, MAX_PATH);
    return MoveFileExW(fresh, here, 0);
}

static void move_back(void) {
    while (g_moved_count) {
        const wchar_t *name = g_moved[--g_moved_count];
        wchar_t here[PATH_CHARS], old[PATH_CHARS];
        if (path_in(here, L"", name, L"") && path_in(old, L"", name, OLD) && there(old)) MoveFileExW(old, here, MOVEFILE_REPLACE_EXISTING);
    }
}

// WinSparkle calls this with the archive once its signature is right. 1 means it's installed, -1 that
// it failed, and then WinSparkle tells the user.
static int __cdecl install(const wchar_t *archive) {
    wchar_t program[PATH_CHARS];
    bool ok = unpack(archive) && is_later() && path_in(program, FRESH, L"Browserood.exe", L"") && there(program);
    if (ok) {
        g_moved_count = 0;
        ok = each_file(FRESH, L"*", move_in);
        if (!ok) move_back();
    }
    remove_fresh();
    return ok ? 1 : -1;
}

// -- WinSparkle -------------------------------------------------------------------------------

static void __cdecl found(void) { g_state = UPDATES_FOUND; }
static void __cdecl not_found(void) { g_state = UPDATES_ON; }
static int __cdecl may_end(void) { return 1; }
static void end(void) { if (g_cleanup) g_cleanup(); }

static bool can_write(void) {
    wchar_t path[PATH_CHARS];
    if (!path_in(path, L"", FRESH, L".test")) return false;
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

void browserood_updates_start(const uint8_t *version, size_t n) {
    if (g_state != UPDATES_NONE || n >= sizeof g_version) return;
    memcpy(g_version, version, n);
    DWORD len = GetModuleFileNameW(NULL, g_dir, ARRAYSIZE(g_dir));
    if (len == 0 || len >= ARRAYSIZE(g_dir) - 64 || !PathRemoveFileSpecW(g_dir)) return;
    each_file(L"", L"*" OLD, delete_old);
    if (!UPDATE_KEY[0]) return;
    wchar_t dll[PATH_CHARS], wide[32];
    if (!path_in(dll, L"", L"WinSparkle.dll", L"") || !there(dll) || !can_write()) return;
    // By its full path, and what it needs only from Windows itself.
    HMODULE lib = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!lib) return;
#define FIND(type, name) type name = (type)(void *)GetProcAddress(lib, "win_sparkle_" #name); if (!name) return
    typedef void(__cdecl *plain)(void);
    typedef void(__cdecl *with_text)(const char *);
    typedef void(__cdecl *with_plain)(plain);
    typedef void(__cdecl *with_number)(int);
    typedef int(__cdecl *with_key)(const char *);
    typedef void(__cdecl *with_details)(const wchar_t *, const wchar_t *, const wchar_t *);
    typedef void(__cdecl *with_question)(int(__cdecl *)(void));
    typedef void(__cdecl *with_installer)(int(__cdecl *)(const wchar_t *));
    FIND(plain, init);
    FIND(plain, cleanup);
    FIND(plain, check_update_with_ui);
    FIND(with_text, set_appcast_url);
    FIND(with_text, set_lang);
    FIND(with_text, set_registry_path);
    FIND(with_key, set_eddsa_public_key);
    FIND(with_details, set_app_details);
    FIND(with_number, set_automatic_check_for_updates);
    FIND(with_plain, set_did_find_update_callback);
    FIND(with_plain, set_did_not_find_update_callback);
    FIND(with_plain, set_update_skipped_callback);
    FIND(with_plain, set_shutdown_request_callback);
    FIND(with_question, set_can_shutdown_callback);
    FIND(with_installer, set_user_run_installer_callback);
#undef FIND
    // Without a key WinSparkle would take anything.
    if (set_eddsa_public_key(UPDATE_KEY) != 1) return;
    swprintf(wide, ARRAYSIZE(wide), L"%hs", g_version);
    set_app_details(L"Browserood", L"Browserood", wide);
    set_registry_path("Software\\Browserood\\Updates");
    set_appcast_url(FEED);
    set_lang("en");
    set_automatic_check_for_updates(1);
    set_did_find_update_callback(found);
    set_did_not_find_update_callback(not_found);
    // Skipped, so there's nothing left to offer.
    set_update_skipped_callback(not_found);
    set_can_shutdown_callback(may_end);
    set_shutdown_request_callback(browserood_restart);
    set_user_run_installer_callback(install);
    g_check = check_update_with_ui;
    g_cleanup = cleanup;
    g_state = UPDATES_ON;
    atexit(end);
    init();
}

uint32_t browserood_updates(void) { return g_state; }

void browserood_update(void) { if (g_check) g_check(); }

// Forgets a skipped version.
void browserood_updates_reset(void) {
    RegDeleteKeyValueW(HKEY_CURRENT_USER, L"Software\\Browserood\\Updates", L"SkipThisVersion");
}
