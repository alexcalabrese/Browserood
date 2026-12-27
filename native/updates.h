// What the updaters of the three systems share. Each implements what src/system.blood declares in
// `Updates`.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "update_key.h"

// Where the releases are. Tests build with another one.
#ifndef UPDATE_PAGE
#define UPDATE_PAGE "https://github.com/alexcalabrese/Browserood/releases"
#endif

// Numbered as in `Update` in src/system.blood.
enum {
    UPDATES_NONE = 0,
    UPDATES_ON = 1,
    UPDATES_FOUND = 2,
    UPDATES_LOOKING = 3,
    UPDATES_CURRENT = 4,
    UPDATES_INSTALLING = 5,
    UPDATES_FAILED = 6,
};

void browserood_updates_start(const uint8_t *version, size_t n);
uint32_t browserood_updates(void);
void browserood_update(void);
void browserood_updates_reset(void);

// Reads a version such as 1.20.3 from `*s`, which ends at anything else. Returns 0 when it isn't one.
static inline int read_version(const char *s, uint32_t out[3]) {
    for (int i = 0; i < 3; i++) {
        if (*s < '0' || *s > '9') return 0;
        for (out[i] = 0; *s >= '0' && *s <= '9'; s++) {
            if (out[i] > 100000) return 0;
            out[i] = out[i] * 10 + (uint32_t)(*s - '0');
        }
        if (i < 2 && *s++ != '.') return 0;
    }
    return *s == 0 || *s == ' ' || *s == '\r' || *s == '\n';
}

// Whether the version `a` is later than `b`. Something that isn't a version never is.
static inline int is_newer(const char *a, const char *b) {
    uint32_t x[3], y[3];
    if (!read_version(a, x) || !read_version(b, y)) return 0;
    for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] > y[i];
    return 0;
}
