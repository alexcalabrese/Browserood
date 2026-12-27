// What Browserood needs from Linux that Blood's ui doesn't offer: one running copy that takes links
// from the others, starting browsers, and the pointer's place on X11. Finding browsers and becoming
// the default one is done with files, in src/linux.blood. Everything runs on the main thread.
// src/system.blood declares the same functions.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#if __has_include(<xcb/xcb.h>)
#include <xcb/xcb.h>
#define HAS_XCB 1
#else
#define HAS_XCB 0
#endif

// Longer than any link browsers accept.
#define MAX_URL_BYTES 65536u
// How long one message may take to arrive, so a silent program can't hold the app up.
#define MESSAGE_MS 200

static int g_listener = -1;
static uint32_t g_command;
static uint8_t *g_url;
static size_t g_url_len;

// -- One running copy -------------------------------------------------------------------------

// The path of `name` in the user's own runtime folder, which no other user can open.
static int runtime_path(char *out, size_t n, const char *name) {
    const char *dir = getenv("XDG_RUNTIME_DIR");
    struct stat st;
    if (!dir || dir[0] != '/' || stat(dir, &st) != 0 || st.st_uid != getuid() || (st.st_mode & 077) != 0) return 0;
    int len = snprintf(out, n, "%s/%s", dir, name);
    return len > 0 && (size_t)len < n;
}

static int send_all(int fd, const uint8_t *bytes, size_t n) {
    while (n) {
        ssize_t w = send(fd, bytes, n, MSG_NOSIGNAL);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) return 0;
        bytes += w;
        n -= (size_t)w;
    }
    return 1;
}

// Becomes the running copy and starts listening, unless there is one. Returns 0 when there is.
static int become_first(const char *lock, const struct sockaddr_un *at) {
    // Held until the process ends, however it ends.
    int only = open(lock, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (only < 0) return 1;
    if (flock(only, LOCK_EX | LOCK_NB) != 0) {
        close(only);
        return 0;
    }
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    // Left over from a copy that ended without cleaning up.
    unlink(at->sun_path);
    if (fd < 0 || bind(fd, (const struct sockaddr *)at, sizeof *at) != 0 || listen(fd, 16) != 0) {
        if (fd >= 0) close(fd);
        close(only);
        return 1;
    }
    g_listener = fd;
    return 1;
}

// Sends one message: the command as one byte, then the link. Returns 0 when the other copy ended
// before it took the message.
static int deliver(const struct sockaddr_un *at, uint32_t command, const uint8_t *url, size_t n) {
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return 0;
    // A copy that hangs keeps the message; this one doesn't wait for it forever.
    struct timeval limit = { .tv_sec = 5 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
    uint8_t head = (uint8_t)command, taken;
    int ok = 0;
    if (connect(fd, (const struct sockaddr *)at, sizeof *at) == 0 && send_all(fd, &head, 1)
        && (n > MAX_URL_BYTES || send_all(fd, url, n)) && shutdown(fd, SHUT_WR) == 0) {
        ssize_t r;
        while ((r = recv(fd, &taken, 1, 0)) < 0 && errno == EINTR) {}
        ok = r == 1 || (r < 0 && errno == EAGAIN);
    }
    close(fd);
    return ok;
}

// Gives `command` and `url` to the copy that is already running. Returns 1 when there is one, so
// this copy should exit. Otherwise this copy becomes the running one.
uint32_t browserood_hand_over_to(uint32_t command, const uint8_t *url, size_t n) {
    struct sockaddr_un at = { .sun_family = AF_UNIX };
    char lock[sizeof at.sun_path];
    if (!runtime_path(lock, sizeof lock, "browserood.lock") || !runtime_path(at.sun_path, sizeof at.sun_path, "browserood.sock")) return 0;
    // The other copy may be starting, or ending: then this one takes its place.
    for (int i = 0; i < 100; i++) {
        if (become_first(lock, &at)) return 0;
        if (deliver(&at, command, url, n)) return 1;
        nanosleep(&(struct timespec){ .tv_nsec = 50000000 }, NULL);
    }
    return 1;
}

// Readable when another copy has something to say. -1 when this copy doesn't listen.
int32_t browserood_wake_fd(void) { return g_listener; }

// Stays in the background when other copies can reach it.
uint32_t browserood_resident(void) { return g_listener >= 0; }

static int64_t now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

// Takes one waiting message, if there is one and nothing taken earlier still waits.
static void take_message(void) {
    if (g_listener < 0 || g_url || g_command) return;
    int fd = accept4(g_listener, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
    if (fd < 0) return;
    uint8_t *buf = malloc(MAX_URL_BYTES + 2);
    size_t n = 0;
    int whole = 0;
    int64_t end = now_ms() + MESSAGE_MS;
    while (buf && n < MAX_URL_BYTES + 2) {
        ssize_t r = recv(fd, buf + n, MAX_URL_BYTES + 2 - n, 0);
        if (r > 0) { n += (size_t)r; continue; }
        if (r == 0) { whole = 1; break; }
        if (errno == EINTR) continue;
        int64_t left = end - now_ms();
        if (errno != EAGAIN || left <= 0) break;
        poll(&(struct pollfd){ .fd = fd, .events = POLLIN }, 1, (int)left);
    }
    // Tells the sender that it can go.
    if (whole && n > 0) (void)!send(fd, "", 1, MSG_NOSIGNAL);
    close(fd);
    if (whole && n > 1) {
        g_url_len = n - 1;
        memmove(buf, buf + 1, g_url_len);
        g_url = buf;
        return;
    }
    if (whole && n == 1) g_command = buf[0];
    free(buf);
}

// The length of the oldest waiting link, or 0 when there is none. Copies it to `out` and drops it
// only if it fits.
uint64_t browserood_next_url(uint8_t *out, size_t n) {
    take_message();
    if (!g_url) return 0;
    size_t len = g_url_len;
    if (out && len <= n) {
        memcpy(out, g_url, len);
        free(g_url);
        g_url = NULL;
    }
    return len;
}

uint32_t browserood_next_command(void) {
    take_message();
    uint32_t c = g_command;
    g_command = 0;
    return c;
}

// -- Other programs ---------------------------------------------------------------------------

// Starts a program without a shell, on its own, so it outlives this app. `args` holds its name and
// arguments, each ending with a NUL. Returns 1 when it started.
uint32_t browserood_spawn(const uint8_t *args, size_t n) {
    if (n == 0 || args[n - 1] != 0) return 0;
    size_t count = 0;
    for (size_t i = 0; i < n; i++) count += args[i] == 0;
    char **argv = calloc(count + 1, sizeof *argv);
    int report[2];
    if (!argv || pipe2(report, O_CLOEXEC) != 0) { free(argv); return 0; }
    const char *at = (const char *)args;
    for (size_t i = 0; i < count; i++) { argv[i] = (char *)at; at += strlen(at) + 1; }

    pid_t child = fork();
    if (child == 0) {
        // A second fork, so the browser isn't our child and never waits for us to collect it.
        setsid();
        pid_t grandchild = fork();
        if (grandchild == 0) {
            int null = open("/dev/null", O_RDWR);
            if (null >= 0) { dup2(null, 0); dup2(null, 1); dup2(null, 2); if (null > 2) close(null); }
            signal(SIGPIPE, SIG_DFL);
            execvp(argv[0], argv);
        }
        if (grandchild <= 0) (void)!write(report[1], "x", 1);
        _exit(0);
    }
    close(report[1]);
    char failed = 0;
    ssize_t r = child > 0 ? 0 : -1;
    if (child > 0) {
        while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {}
        // Ends without a byte once the program has started.
        while ((r = read(report[0], &failed, 1)) < 0 && errno == EINTR) {}
    }
    close(report[0]);
    free(argv);
    return r == 0;
}

// -- X11 --------------------------------------------------------------------------------------

#if HAS_XCB
// This file's own connection, or NULL on Wayland.
static xcb_connection_t *x11(xcb_window_t *root) {
    static xcb_connection_t *x;
    const char *wayland = getenv("WAYLAND_DISPLAY");
    if (wayland && wayland[0]) return NULL;
    if (!x) x = xcb_connect(NULL, NULL);
    if (xcb_connection_has_error(x)) return NULL;
    *root = xcb_setup_roots_iterator(xcb_get_setup(x)).data->root;
    return x;
}

static xcb_atom_t atom(xcb_connection_t *x, const char *name) {
    xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(x, xcb_intern_atom(x, 0, (uint16_t)strlen(name), name), NULL);
    xcb_atom_t a = r ? r->atom : XCB_ATOM_NONE;
    free(r);
    return a;
}

// Whether the property `name` of `w` is exactly `want`.
static int has(xcb_connection_t *x, xcb_window_t w, xcb_atom_t name, const void *want, int n) {
    xcb_get_property_reply_t *p = xcb_get_property_reply(x, xcb_get_property(x, 0, w, name, XCB_ATOM_ANY, 0, 64), NULL);
    int same = p && xcb_get_property_value_length(p) == n && memcmp(xcb_get_property_value(p), want, (size_t)n) == 0;
    free(p);
    return same;
}
// This app's window `title` among the children of `parent`, or 0. A window manager may put a frame
// around it, so it looks a few levels down.
static xcb_window_t find(xcb_connection_t *x, xcb_window_t parent, xcb_atom_t pid_name, const uint8_t *title, size_t n, int depth) {
    xcb_query_tree_reply_t *tree = xcb_query_tree_reply(x, xcb_query_tree(x, parent), NULL);
    if (!tree) return 0;
    uint32_t pid = (uint32_t)getpid();
    const xcb_window_t *w = xcb_query_tree_children(tree);
    xcb_window_t found = 0;
    for (int i = 0; i < xcb_query_tree_children_length(tree) && !found; i++) {
        if (has(x, w[i], XCB_ATOM_WM_NAME, title, (int)n) && has(x, w[i], pid_name, &pid, sizeof pid)) found = w[i];
        else if (depth > 1) found = find(x, w[i], pid_name, title, n, depth - 1);
    }
    free(tree);
    return found;
}

// Waits until the server has done what was asked of it.
static void settle(xcb_connection_t *x) { free(xcb_get_input_focus_reply(x, xcb_get_input_focus(x), NULL)); }
#endif

// Asks the window manager to show this app's hidden window `title` without a frame, above the
// others and outside the taskbar. A window manager forgets some of it each time the window hides.
void browserood_frameless(const uint8_t *title, size_t n) {
#if HAS_XCB
    xcb_window_t root;
    xcb_connection_t *x = x11(&root);
    if (!x) return;
    xcb_window_t w = find(x, root, atom(x, "_NET_WM_PID"), title, n, 1);
    if (!w) return;
    // Motif's hints: only the "decorations" field counts, and it is 0.
    uint32_t hints[5] = { 2, 0, 0, 0, 0 };
    xcb_atom_t motif = atom(x, "_MOTIF_WM_HINTS");
    xcb_change_property(x, XCB_PROP_MODE_REPLACE, w, motif, motif, 32, 5, hints);
    xcb_atom_t states[4] = { atom(x, "_NET_WM_STATE_ABOVE"), atom(x, "_NET_WM_STATE_STICKY"),
                             atom(x, "_NET_WM_STATE_SKIP_TASKBAR"), atom(x, "_NET_WM_STATE_SKIP_PAGER") };
    xcb_change_property(x, XCB_PROP_MODE_REPLACE, w, atom(x, "_NET_WM_STATE"), XCB_ATOM_ATOM, 32, 4, states);
    settle(x);
#else
    (void)title; (void)n;
#endif
}

// Raises this app's window `title` and gives it the keyboard. Window managers don't always do that
// for a window that opens by itself, but the user has just asked for this one.
void browserood_activate(const uint8_t *title, size_t n) {
#if HAS_XCB
    xcb_window_t root;
    xcb_connection_t *x = x11(&root);
    if (!x) return;
    xcb_window_t w = find(x, root, atom(x, "_NET_WM_PID"), title, n, 3);
    if (!w) return;
    xcb_client_message_event_t ask = { .response_type = XCB_CLIENT_MESSAGE, .format = 32, .window = w,
                                       .type = atom(x, "_NET_ACTIVE_WINDOW") };
    // 2 says that the user asked for it.
    ask.data.data32[0] = 2;
    xcb_send_event(x, 0, root, XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY, (const char *)&ask);
    settle(x);
#else
    (void)title; (void)n;
#endif
}

// Writes the pointer's place on an X11 screen, in pixels from the top left. Returns 3, which means
// just that, or 0 where it can't be known: Wayland doesn't tell.
uint32_t browserood_pointer(float *xy, size_t n) {
#if HAS_XCB
    xcb_window_t root;
    xcb_connection_t *x = x11(&root);
    if (!x || !xy || n < 2) return 0;
    xcb_query_pointer_reply_t *p = xcb_query_pointer_reply(x, xcb_query_pointer(x, root), NULL);
    if (!p) return 0;
    xy[0] = p->root_x;
    xy[1] = p->root_y;
    free(p);
    return 3;
#else
    (void)xy; (void)n;
    return 0;
#endif
}

// The window manager gives the focus back when a window hides.
int32_t browserood_front_app(void) { return 0; }

// Done with files on Linux: see src/linux.blood.
void browserood_start(void) {}
uint32_t browserood_is_default(void) { return 0; }
void browserood_make_default(void) {}
uint32_t browserood_starts_at_login(void) { return 0; }
void browserood_start_at_login(uint32_t on) { (void)on; }
uint32_t browserood_is_dark(void) { return 0; }
