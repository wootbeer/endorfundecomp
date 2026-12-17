/* memory.c: the graphics library's allocator (0x0041b850-0x0041b8e0, one object).
 *
 * From the Cinematronics library shared with 3D Pinball. Each block has a 4-byte header whose
 * first byte marks a "big" block (0xffdc bytes or more, for the 16-bit build). Both kinds use
 * malloc.
 */
#include "endorfun.h"

/* 0x0041b850 */
void *mem_alloc(unsigned size)
{
    char *p;

    if (size < 0xffdc) {
        p = (char *)malloc(size + 4);
        p[0] = 0; /* not checked for NULL */
        return p + 4;
    }
    p = (char *)malloc(size + 4);
    p[0] = 1;
    return p + 4;
}

/* 0x0041b890 */
void mem_free(void *block)
{
    char *p = (char *)block - 4;

    if (p[0] == 0)
        free(p);
    else
        free(p);
}

/* 0x0041b8b0: the header's flag is not updated */
void *mem_realloc(void *block, unsigned size)
{
    char *p = (char *)block - 4;

    if (p[0] == 0)
        return (char *)realloc(p, size) + 4;
    return (char *)realloc(p, size) + 4;
}
