// Updates on Linux. A thread of its own looks for a new version, checks who made it, and puts its
// files in place of the old ones. The preferences ask the user first and show how it goes.
//
// Only for the download from GitHub, in a folder the user can write to. A copy from a package belongs
// to the package manager. libcurl and OpenSSL come from the system, and without them there are no
// updates.
#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "updates.h"

uint32_t browserood_spawn(const uint8_t *args, size_t n); // native/linux.c

#define DAY_S (24 * 60 * 60)
// Not in the way of the first link.
#define FIRST_LOOK_S 10
#define MAX_FEED_BYTES 4096u
#define MAX_ARCHIVE_BYTES (100u * 1024 * 1024)
#define PATH_BYTES 4096

static _Atomic uint32_t g_state = UPDATES_NONE;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_asked = PTHREAD_COND_INITIALIZER;
static bool g_wanted;

// The rest belongs to the thread.
static char g_version[32];
static char g_dir[PATH_BYTES - 256];
static struct { char version[32], sha256[65]; } g_found;

// -- The system's libraries -------------------------------------------------------------------

// Numbers from curl/curl.h and openssl/evp.h, which never change.
enum { CURL_NOSIGNAL = 99, CURL_FAILONERROR = 45, CURL_FOLLOWLOCATION = 52, CURL_MAXREDIRS = 68, CURL_CONNECTTIMEOUT = 78,
       CURL_LOW_SPEED_LIMIT = 19, CURL_LOW_SPEED_TIME = 20, CURL_PROTOCOLS = 181, CURL_REDIR_PROTOCOLS = 182,
       CURL_WRITEDATA = 10001, CURL_URL = 10002, CURL_USERAGENT = 10018, CURL_WRITEFUNCTION = 20011 };
enum { CURL_HTTPS_ONLY = 2, ED25519 = 1087 };
#ifndef UPDATE_PROTOCOLS
#define UPDATE_PROTOCOLS CURL_HTTPS_ONLY
#endif

static struct {
    void *(*init)(void);
    int (*setopt)(void *, int, ...);
    int (*perform)(void *);
    void (*cleanup)(void *);
} curl;
static struct {
    int (*decode)(unsigned char *, const unsigned char *, int);
    void *(*new_key)(int, void *, const unsigned char *, size_t);
    void (*free_key)(void *);
    void *(*new_ctx)(void);
    void (*free_ctx)(void *);
    int (*verify_init)(void *, void **, const void *, void *, void *);
    int (*verify)(void *, const unsigned char *, size_t, const unsigned char *, size_t);
    const void *(*sha256)(void);
    int (*digest)(const void *, size_t, unsigned char *, unsigned *, const void *, void *);
} ssl;

static bool load_libraries(void) {
    void *c = dlopen("libcurl.so.4", RTLD_NOW | RTLD_LOCAL);
    if (!c) c = dlopen("libcurl-gnutls.so.4", RTLD_NOW | RTLD_LOCAL);
    void *s = dlopen("libcrypto.so.3", RTLD_NOW | RTLD_LOCAL);
    if (!s) s = dlopen("libcrypto.so.1.1", RTLD_NOW | RTLD_LOCAL);
    if (!c || !s) return false;
    return (curl.init = dlsym(c, "curl_easy_init")) && (curl.setopt = dlsym(c, "curl_easy_setopt"))
        && (curl.perform = dlsym(c, "curl_easy_perform")) && (curl.cleanup = dlsym(c, "curl_easy_cleanup"))
        && (ssl.decode = dlsym(s, "EVP_DecodeBlock")) && (ssl.new_key = dlsym(s, "EVP_PKEY_new_raw_public_key"))
        && (ssl.free_key = dlsym(s, "EVP_PKEY_free")) && (ssl.new_ctx = dlsym(s, "EVP_MD_CTX_new"))
        && (ssl.free_ctx = dlsym(s, "EVP_MD_CTX_free")) && (ssl.verify_init = dlsym(s, "EVP_DigestVerifyInit"))
        && (ssl.verify = dlsym(s, "EVP_DigestVerify")) && (ssl.sha256 = dlsym(s, "EVP_sha256"))
        && (ssl.digest = dlsym(s, "EVP_Digest"));
}

struct bytes { uint8_t *at; size_t len, max; };

static size_t take(const void *from, size_t one, size_t n, void *to) {
    struct bytes *b = to;
    if (n > b->max - b->len) return 0;
    uint8_t *more = realloc(b->at, b->len + n + 1);
    if (!more) return 0;
    b->at = more;
    memcpy(b->at + b->len, from, n);
    b->len += n;
    b->at[b->len] = 0;
    return n * one;
}

// Downloads at most `max` bytes, followed by a NUL. Free `at` whatever it returns.
static bool download(const char *url, size_t max, struct bytes *out) {
    *out = (struct bytes){ .max = max };
    void *h = curl.init();
    if (!h) return false;
    char agent[64];
    snprintf(agent, sizeof agent, "Browserood/%s", g_version);
    curl.setopt(h, CURL_NOSIGNAL, 1L);
    curl.setopt(h, CURL_FAILONERROR, 1L);
    curl.setopt(h, CURL_FOLLOWLOCATION, 1L);
    curl.setopt(h, CURL_MAXREDIRS, 5L);
    curl.setopt(h, CURL_CONNECTTIMEOUT, 30L);
    curl.setopt(h, CURL_LOW_SPEED_LIMIT, 100L);
    curl.setopt(h, CURL_LOW_SPEED_TIME, 30L);
    curl.setopt(h, CURL_USERAGENT, agent);
    curl.setopt(h, CURL_WRITEFUNCTION, take);
    curl.setopt(h, CURL_WRITEDATA, out);
    // Without these it might go on over plain http, so it stops if they fail.
    bool ok = curl.setopt(h, CURL_PROTOCOLS, (long)UPDATE_PROTOCOLS) == 0 && curl.setopt(h, CURL_REDIR_PROTOCOLS, (long)UPDATE_PROTOCOLS) == 0
        && curl.setopt(h, CURL_URL, url) == 0 && curl.perform(h) == 0 && out->at;
    curl.cleanup(h);
    return ok;
}

// Decodes exactly `want` bytes of base64 from the `n` characters at `text`.
static bool decode(const char *text, size_t n, uint8_t *out, size_t want) {
    uint8_t raw[96];
    if (n != (want + 2) / 3 * 4 || n / 4 * 3 > sizeof raw) return false;
    if (ssl.decode(raw, (const unsigned char *)text, (int)n) < (int)want) return false;
    memcpy(out, raw, want);
    return true;
}

// Whether the owner's key made `sig` for these bytes.
static bool is_signed(const uint8_t sig[64], const char *bytes, size_t n) {
    uint8_t key[32];
    if (!decode(UPDATE_KEY, strlen(UPDATE_KEY), key, sizeof key)) return false;
    void *k = ssl.new_key(ED25519, NULL, key, sizeof key), *ctx = ssl.new_ctx();
    bool ok = k && ctx && ssl.verify_init(ctx, NULL, NULL, NULL, k) == 1 && ssl.verify(ctx, sig, 64, (const uint8_t *)bytes, n) == 1;
    if (ctx) ssl.free_ctx(ctx);
    if (k) ssl.free_key(k);
    return ok;
}

// -- Looking ----------------------------------------------------------------------------------

// Reads the feed: a line with the signature of all that follows, then a line that says what this is
// for, the version, and the archive's SHA-256. tools/appcast.sh writes it.
static bool read_feed(const char *text, size_t n) {
    const char *body = memchr(text, '\n', n);
    uint8_t sig[64];
    if (!body || !decode(text, (size_t)(body - text), sig, sizeof sig)) return false;
    body++;
    char version[32], sha256[65];
    int end = 0;
    if (!is_signed(sig, body, n - (size_t)(body - text))) return false;
    if (sscanf(body, "browserood linux-x64 %31[0-9.] %64[0-9a-f]\n%n", version, sha256, &end) != 2 || end == 0 || strlen(sha256) != 64) return false;
    uint32_t v[3];
    if (!read_version(version, v)) return false;
    strcpy(g_found.version, version);
    strcpy(g_found.sha256, sha256);
    return true;
}

static void notify(void) {
    static char told[32];
    if (strcmp(told, g_found.version) == 0) return;
    strcpy(told, g_found.version);
    char args[256];
    int n = snprintf(args, sizeof args, "notify-send%c--app-name=Browserood%c--icon=browserood%cBrowserood %s is available%cOpen its preferences to install it.%c",
                     0, 0, 0, g_found.version, 0, 0);
    // Without notify-send the preferences still say it.
    if (n > 0 && (size_t)n < sizeof args) browserood_spawn((const uint8_t *)args, (size_t)n);
}

static void look(bool asked) {
    g_state = UPDATES_LOOKING;
    struct bytes feed;
    bool ok = download(UPDATE_PAGE "/latest/download/update-linux.txt", MAX_FEED_BYTES, &feed) && read_feed((const char *)feed.at, feed.len);
    free(feed.at);
    if (ok && is_newer(g_found.version, g_version)) {
        g_state = UPDATES_FOUND;
        if (!asked) notify();
        return;
    }
    // A look that nobody asked for fails quietly: the computer may just be offline.
    g_state = !asked ? UPDATES_ON : ok ? UPDATES_CURRENT : UPDATES_FAILED;
}

// -- Installing -------------------------------------------------------------------------------

static bool is_archive(const struct bytes *b) {
    unsigned char raw[64];
    unsigned len = 0;
    char hex[65];
    if (ssl.digest(b->at, b->len, raw, &len, ssl.sha256(), NULL) != 1 || len != 32) return false;
    for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", raw[i]);
    return strcmp(hex, g_found.sha256) == 0;
}

// Unpacks the archive on tar's standard input, without the folder everything in it is in.
static bool unpack(const struct bytes *b, const char *to) {
    int in[2];
    if (pipe2(in, O_CLOEXEC) != 0) return false;
    // If tar stops early, write() should fail and not end this app.
    sigset_t pipe_signal, before;
    sigemptyset(&pipe_signal);
    sigaddset(&pipe_signal, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &pipe_signal, &before);
    pid_t child = fork();
    if (child == 0) {
        dup2(in[0], 0);
        pthread_sigmask(SIG_SETMASK, &before, NULL);
        execlp("tar", "tar", "-xzf", "-", "--strip-components=1", "--no-same-owner", "-C", to, (char *)NULL);
        _exit(127);
    }
    close(in[0]);
    size_t done = 0;
    while (child > 0 && done < b->len) {
        ssize_t w = write(in[1], b->at + done, b->len - done);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) break;
        done += (size_t)w;
    }
    close(in[1]);
    int status = -1;
    if (child > 0) while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
    sigtimedwait(&pipe_signal, NULL, &(struct timespec){ 0 });
    pthread_sigmask(SIG_SETMASK, &before, NULL);
    return done == b->len && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int remove_one(const char *path, const struct stat *st, int kind, struct FTW *at) {
    (void)st; (void)kind; (void)at;
    return remove(path);
}

static void remove_folder(const char *path) { nftw(path, remove_one, 8, FTW_DEPTH | FTW_PHYS); }

// Moves everything under `from` to the same place under `to`. Each file is there at any time, old or
// new, and the running program keeps the old one. The program itself goes last, so if this stops
// halfway the old version is still what starts.
static bool move_all(const char *from, const char *to, bool top) {
    DIR *d = opendir(from);
    if (!d) return false;
    bool ok = true;
    char a[PATH_BYTES], b[PATH_BYTES];
    for (struct dirent *e; ok && (e = readdir(d));) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0 || (top && strcmp(e->d_name, "browserood") == 0)) continue;
        struct stat st;
        ok = snprintf(a, sizeof a, "%s/%s", from, e->d_name) < (int)sizeof a && snprintf(b, sizeof b, "%s/%s", to, e->d_name) < (int)sizeof b
            && lstat(a, &st) == 0;
        if (ok && S_ISDIR(st.st_mode)) ok = (mkdir(b, 0755) == 0 || errno == EEXIST) && move_all(a, b, false);
        else if (ok) ok = rename(a, b) == 0;
    }
    closedir(d);
    if (!ok || !top) return ok;
    return snprintf(a, sizeof a, "%s/browserood", from) < (int)sizeof a && snprintf(b, sizeof b, "%s/browserood", to) < (int)sizeof b && rename(a, b) == 0;
}

static bool replace_with(const struct bytes *archive) {
    char fresh[PATH_BYTES], program[PATH_BYTES + 16];
    snprintf(fresh, sizeof fresh, "%s/.update-XXXXXX", g_dir);
    if (!mkdtemp(fresh)) return false;
    snprintf(program, sizeof program, "%s/browserood", fresh);
    struct stat st;
    bool ok = unpack(archive, fresh) && stat(program, &st) == 0 && S_ISREG(st.st_mode) && (st.st_mode & S_IXUSR) && move_all(fresh, g_dir, true);
    remove_folder(fresh);
    return ok;
}

static void install(void) {
    g_state = UPDATES_INSTALLING;
    char url[512], program[PATH_BYTES];
    snprintf(url, sizeof url, UPDATE_PAGE "/download/v%s/Browserood-Linux.tar.gz", g_found.version);
    struct bytes archive;
    bool ok = download(url, MAX_ARCHIVE_BYTES, &archive) && is_archive(&archive) && replace_with(&archive);
    free(archive.at);
    if (!ok) {
        g_state = UPDATES_FAILED;
        return;
    }
    // Becomes the new version. The lock that marks the running copy closes with this one. Started
    // without a link, the app shows its preferences, which is where the user was.
    snprintf(program, sizeof program, "%s/browserood", g_dir);
    // The new program would keep this thread's blocked signals, and pass them on to the browsers.
    sigset_t none, before;
    sigemptyset(&none);
    pthread_sigmask(SIG_SETMASK, &none, &before);
    execl(program, "browserood", (char *)NULL);
    pthread_sigmask(SIG_SETMASK, &before, NULL);
    g_state = UPDATES_FAILED;
}

// -- The thread -------------------------------------------------------------------------------

static void *run(void *unused) {
    (void)unused;
    // Blood's threads take the signals.
    sigset_t all;
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, NULL);
    struct timespec next;
    clock_gettime(CLOCK_REALTIME, &next);
    next.tv_sec += FIRST_LOOK_S;
    while (true) {
        pthread_mutex_lock(&g_lock);
        while (!g_wanted && pthread_cond_timedwait(&g_asked, &g_lock, &next) != ETIMEDOUT) {}
        bool asked = g_wanted;
        g_wanted = false;
        pthread_mutex_unlock(&g_lock);
        if (asked && g_state == UPDATES_FOUND) install();
        else look(asked);
        clock_gettime(CLOCK_REALTIME, &next);
        next.tv_sec += DAY_S;
    }
    return NULL;
}

// Whether this copy came from the download and may replace itself. version.txt is only there.
static bool is_ours(void) {
    ssize_t n = readlink("/proc/self/exe", g_dir, sizeof g_dir - 1);
    if (n <= 0 || (size_t)n >= sizeof g_dir - 1) return false;
    g_dir[n] = 0;
    char *slash = strrchr(g_dir, '/');
    if (!slash || slash == g_dir || strcmp(slash, "/browserood") != 0) return false;
    *slash = 0;
    char mark[PATH_BYTES];
    snprintf(mark, sizeof mark, "%s/version.txt", g_dir);
    return access(mark, F_OK) == 0 && access(g_dir, W_OK) == 0;
}

void browserood_updates_start(const uint8_t *version, size_t n) {
    if (g_state != UPDATES_NONE || !UPDATE_KEY[0] || n >= sizeof g_version) return;
    memcpy(g_version, version, n);
    if (!is_ours() || !load_libraries()) return;
    pthread_t thread;
    if (pthread_create(&thread, NULL, run, NULL) != 0) return;
    pthread_detach(thread);
    g_state = UPDATES_ON;
}

uint32_t browserood_updates(void) { return g_state; }

void browserood_update(void) {
    if (g_state == UPDATES_NONE || g_state == UPDATES_LOOKING || g_state == UPDATES_INSTALLING) return;
    pthread_mutex_lock(&g_lock);
    g_wanted = true;
    pthread_cond_signal(&g_asked);
    pthread_mutex_unlock(&g_lock);
}

// Nothing here is remembered.
void browserood_updates_reset(void) {}
