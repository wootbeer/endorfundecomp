/* exe.h: the player's ENDORF95.EXE, read by the port at start-up (exe.c) */
#ifndef EXE_H
#define EXE_H

#include <stddef.h>
#include <stdint.h>

typedef struct ExeDataEntry {
    uint32_t addr;          /* in ENDORF95.EXE */
    void *var;              /* the game's variable */
    size_t size;
} ExeDataEntry;

extern const ExeDataEntry exe_data_table[]; /* gen_exe_data.c */

/* Load and check the program (SHA-1); 0 on success, else a message in err */
int exe_open(const char *path, char *err, size_t errlen);
/* Fill the game's EXE_DATA tables */
void exe_data_load(void);
/* Bytes at a virtual address (n bytes inside one section; zeros past its raw data). NULL
 * when outside. */
const uint8_t *exe_ptr(uint32_t va, uint32_t n);
/* A resource: type and name are numbers (< 0x10000) or strings */
const void *exe_resource(const char *type, const char *name, uint32_t *size);
/* A string table entry, as Windows-1252; the length, 0 when there is none */
int exe_string(unsigned id, char *buf, int n);
/* For gen_pending.c: says once that a function not decompiled yet was called */
int pending_call(uint32_t addr);

#endif
