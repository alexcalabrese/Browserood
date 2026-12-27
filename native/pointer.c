// The mouse pointer's place on screen, which Blood's ui doesn't report.
#include <stddef.h>
#include <stdint.h>

#ifdef __APPLE__
#include <ApplicationServices/ApplicationServices.h>

// Writes the pointer's x and y in points from the primary display's bottom left, as ui's panel
// origin counts them. Returns 1, or 0 when it's unknown.
uint32_t browserood_pointer(float *xy, size_t n) {
    if (!xy || n < 2) return 0;
    CGEventRef e = CGEventCreate(NULL);
    if (!e) return 0;
    CGPoint p = CGEventGetLocation(e);
    CFRelease(e);
    xy[0] = (float)p.x;
    xy[1] = (float)(CGDisplayBounds(CGMainDisplayID()).size.height - p.y);
    return 1;
}
#else
// Not written yet for Windows and Linux: the system places the window.
uint32_t browserood_pointer(float *xy, size_t n) {
    (void)xy;
    (void)n;
    return 0;
}
#endif
