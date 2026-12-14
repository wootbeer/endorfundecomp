/* strings.c: string resources (0x0040e300, one object). */
#include "endorfun.h"

/* 0x0042b850 */ char string_buffers[2][256];

/* 0x0040e300: load string id into buffer slot (0 or 1). A bigger slot is not loaded, but its
 * (out of range) buffer is still returned. */
char *load_string(UINT id, WORD slot)
{
    if (slot <= 1)
        LoadString(main_hinstance, id, string_buffers[slot], 255);
    return string_buffers[slot];
}
