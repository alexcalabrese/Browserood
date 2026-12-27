// Linux stand-ins for native/mac.m and native/win.c, until that system is done. The app then shows the
// picker once for the link on its command line, where the system puts the window, and exits.
#include <stddef.h>
#include <stdint.h>

void browserood_start(void) {}
uint32_t browserood_resident(void) { return 0; }
uint32_t browserood_pointer(float *xy, size_t n) { (void)xy; (void)n; return 0; }
uint64_t browserood_next_url(uint8_t *out, size_t n) { (void)out; (void)n; return 0; }
uint32_t browserood_next_command(void) { return 0; }
int32_t browserood_front_app(void) { return 0; }
uint32_t browserood_is_default(void) { return 0; }
void browserood_make_default(void) {}
