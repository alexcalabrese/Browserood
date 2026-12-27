// Stand-ins for the parts of native/win.c that only Windows has. src/system.blood declares them.
#include <stddef.h>
#include <stdint.h>

uint32_t browserood_hand_over(const uint8_t *url, size_t n) { (void)url; (void)n; return 0; }
uint64_t browserood_clients(uint8_t *out, size_t n) { (void)out; (void)n; return 0; }
uint32_t browserood_launch(const uint8_t *exe, size_t exe_n, const uint8_t *line, size_t line_n) {
    (void)exe; (void)exe_n; (void)line; (void)line_n;
    return 0;
}
uint32_t browserood_icon(const uint8_t *exe, size_t exe_n, uint32_t side, uint8_t *rgba, size_t n) {
    (void)exe; (void)exe_n; (void)side; (void)rgba; (void)n;
    return 0;
}
void browserood_dress(const uint8_t *title, size_t n, uint32_t dark) { (void)title; (void)n; (void)dark; }
