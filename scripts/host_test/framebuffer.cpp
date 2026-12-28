// The framebuffer, with a guard on each side: on the board the palette comes
// straight after it, so a row too many would change the colours for good.
#include <stdint.h>
struct Guarded { uint8_t pixels[128 * 64]; uint8_t after[512]; };
#ifdef __APPLE__
Guarded guarded __asm("_gfx_fb");
#else
Guarded guarded __asm("gfx_fb");
#endif
bool framebufferKept() { for (uint8_t b : guarded.after) if (b != 0xA5) return false; return true; }
void framebufferGuard() { for (uint8_t &b : guarded.after) b = 0xA5; }
