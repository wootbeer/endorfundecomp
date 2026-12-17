/* exe.c: reads the player's ENDORF95.EXE: checks it, then gives the port its initialised data
 * and resources. Nothing from it is in the repository. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "exe.h"

#define EXE_SHA1 "24262a44ea1ab6dca1808834865c2341eee74fdc"

typedef struct {
    uint32_t va, vsize, raw, rawsize;
} Section;

static uint8_t *image;
static size_t image_size;
static uint32_t image_base;
static Section sections[16];
static int nsections;
static uint32_t rsrc_va;

/* --- SHA-1 --------------------------------------------------------------------------------- */

#define ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

static void sha1(const uint8_t *data, size_t len, uint8_t out[20])
{
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    size_t total = (len + 9 + 63) / 64 * 64, off;
    uint8_t *buf = (uint8_t *)calloc(1, total);
    uint64_t bits = (uint64_t)len * 8;
    int i, k;

    if (!buf) {
        memset(out, 0, 20);
        return;
    }
    memcpy(buf, data, len);
    buf[len] = 0x80;
    for (k = 0; k < 8; k++)
        buf[total - 1 - k] = (uint8_t)(bits >> (8 * k));
    for (off = 0; off < total; off += 64) {
        const uint8_t *block = buf + off;
        uint32_t w[80], a, b, c, d, e, t, f, kk;

        for (k = 0; k < 16; k++)
            w[k] = (uint32_t)block[4 * k] << 24 | (uint32_t)block[4 * k + 1] << 16 |
                   (uint32_t)block[4 * k + 2] << 8 | block[4 * k + 3];
        for (; k < 80; k++)
            w[k] = ROL(w[k - 3] ^ w[k - 8] ^ w[k - 14] ^ w[k - 16], 1);
        a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (k = 0; k < 80; k++) {
            if (k < 20)
                f = (b & c) | (~b & d), kk = 0x5A827999;
            else if (k < 40)
                f = b ^ c ^ d, kk = 0x6ED9EBA1;
            else if (k < 60)
                f = (b & c) | (b & d) | (c & d), kk = 0x8F1BBCDC;
            else
                f = b ^ c ^ d, kk = 0xCA62C1D6;
            t = ROL(a, 5) + f + e + kk + w[k];
            e = d, d = c, c = ROL(b, 30), b = a, a = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    }
    free(buf);
    for (i = 0; i < 5; i++)
        for (k = 0; k < 4; k++)
            out[4 * i + k] = (uint8_t)(h[i] >> (24 - 8 * k));
}

/* --- PE ------------------------------------------------------------------------------------ */

static uint32_t u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

int exe_open(const char *path, char *err, size_t errlen)
{
    FILE *f = fopen(path, "rb");
    uint8_t digest[20];
    char hex[41];
    uint32_t pe, opt;
    int i;

    if (!f) {
        snprintf(err, errlen, "%s not found", path);
        return 1;
    }
    fseek(f, 0, SEEK_END);
    image_size = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    image = (uint8_t *)malloc(image_size);
    if (!image || fread(image, 1, image_size, f) != image_size) {
        fclose(f);
        free(image);
        image = NULL;
        snprintf(err, errlen, "can't read %s", path);
        return 1;
    }
    fclose(f);
    sha1(image, image_size, digest);
    for (i = 0; i < 20; i++)
        sprintf(hex + 2 * i, "%02x", digest[i]);
    if (strcmp(hex, EXE_SHA1) != 0) {
        free(image);
        image = NULL;
        snprintf(err, errlen, "%s is not the ENDORF95.EXE this port knows (SHA-1 %s)", path, hex);
        return 1;
    }
    pe = u32(image + 0x3c);
    nsections = u16(image + pe + 6);
    opt = pe + 24;
    image_base = u32(image + opt + 28);
    rsrc_va = u32(image + opt + 96 + 2 * 8);
    for (i = 0; i < nsections && i < 16; i++) {
        const uint8_t *s = image + opt + u16(image + pe + 20) + 40 * i;
        sections[i].vsize = u32(s + 8);
        sections[i].va = u32(s + 12) + image_base;
        sections[i].rawsize = u32(s + 16);
        sections[i].raw = u32(s + 20);
    }
    rsrc_va += image_base;
    return 0;
}

const uint8_t *exe_ptr(uint32_t va, uint32_t n)
{
    static uint8_t zeros[65536];
    int i;

    for (i = 0; i < nsections; i++) {
        Section *s = &sections[i];
        uint32_t size = s->vsize > s->rawsize ? s->vsize : s->rawsize;
        if (va >= s->va && va + n <= s->va + size) {
            if (va + n <= s->va + s->rawsize)
                return image + s->raw + (va - s->va);
            if (va >= s->va + s->rawsize && n <= sizeof zeros)
                return zeros;
            return NULL;
        }
    }
    return NULL;
}

void exe_data_load(void)
{
    const ExeDataEntry *e;

    for (e = exe_data_table; e->var; e++) {
        const uint8_t *p = exe_ptr(e->addr, (uint32_t)e->size);
        if (p)
            memcpy(e->var, p, e->size);
        else
            fprintf(stderr, "exe: no data at 0x%08x\n", e->addr);
    }
}

/* --- resources ----------------------------------------------------------------------------- */

static int name_matches(uint32_t entry_name, const char *name)
{
    if ((uintptr_t)name < 0x10000)
        return !(entry_name & 0x80000000) && entry_name == (uint32_t)(uintptr_t)name;
    if (entry_name & 0x80000000) {
        const uint8_t *s = exe_ptr(rsrc_va + (entry_name & 0x7fffffff), 2);
        int n, i;

        if (!s)
            return 0;
        n = u16(s);
        if ((int)strlen(name) != n)
            return 0;
        for (i = 0; i < n; i++) {
            int c = u16(s + 2 + 2 * i), d = (unsigned char)name[i];
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if (d >= 'a' && d <= 'z')
                d -= 32;
            if (c != d)
                return 0;
        }
        return 1;
    }
    return 0;
}

/* the entry of a directory at offset off that matches name (any, when name is NULL) */
static uint32_t find_entry(uint32_t off, const char *name, int any)
{
    const uint8_t *d = exe_ptr(rsrc_va + off, 16);
    int n, i;

    if (!d)
        return 0;
    n = u16(d + 12) + u16(d + 14);
    for (i = 0; i < n; i++) {
        const uint8_t *e = exe_ptr(rsrc_va + off + 16 + 8 * i, 8);
        if (!e)
            return 0;
        if (any || name_matches(u32(e), name))
            return u32(e + 4);
    }
    return 0;
}

const void *exe_resource(const char *type, const char *name, uint32_t *size)
{
    uint32_t t, nm, lang;
    const uint8_t *de;

    if (!image || !rsrc_va)
        return NULL;
    t = find_entry(0, type, 0);
    if (!(t & 0x80000000))
        return NULL;
    nm = find_entry(t & 0x7fffffff, name, 0);
    if (!(nm & 0x80000000))
        return NULL;
    lang = find_entry(nm & 0x7fffffff, NULL, 1);
    if (lang & 0x80000000)
        return NULL;
    de = exe_ptr(rsrc_va + lang, 16);
    if (!de)
        return NULL;
    if (size)
        *size = u32(de + 4);
    return exe_ptr(u32(de) + image_base, u32(de + 4));
}

int exe_string(unsigned id, char *buf, int n)
{
    uint32_t size;
    const uint8_t *p = (const uint8_t *)exe_resource((const char *)(uintptr_t)6,
                                                     (const char *)(uintptr_t)(id / 16 + 1), &size);
    unsigned i;
    int len, k;

    if (n > 0)
        buf[0] = 0;
    if (!p)
        return 0;
    for (i = 0; i < id % 16; i++)
        p += 2 + 2 * u16(p);
    len = u16(p);
    for (k = 0; k < len && k < n - 1; k++) {
        unsigned c = u16(p + 2 + 2 * k);
        buf[k] = (char)(c < 256 ? c : '?');
    }
    if (n > 0)
        buf[k] = 0;
    return k;
}

int pending_call(uint32_t addr)
{
    static uint32_t said[256];
    static int nsaid;
    int i;

    for (i = 0; i < nsaid; i++)
        if (said[i] == addr)
            return 0;
    if (nsaid < 256)
        said[nsaid++] = addr;
    fprintf(stderr, "pending: sub_%06x is not decompiled yet\n", addr);
    return 0;
}
