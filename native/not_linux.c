// Stand-ins for the parts of native/linux.c that only Linux has. src/system.blood declares them.
#include <stddef.h>
#include <stdint.h>

uint32_t browserood_hand_over_to(uint32_t command, const uint8_t *url, size_t n) { (void)command; (void)url; (void)n; return 0; }
int32_t browserood_wake_fd(void) { return -1; }
uint32_t browserood_spawn(const uint8_t *args, size_t n) { (void)args; (void)n; return 0; }
void browserood_frameless(const uint8_t *title, size_t n) { (void)title; (void)n; }
void browserood_activate(const uint8_t *title, size_t n) { (void)title; (void)n; }
