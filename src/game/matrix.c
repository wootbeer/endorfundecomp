/* matrix.c: affine transform and product (0x00409020-0x00409210, one object).
 *
 * The bottom row is taken to be (0, 0, 0, 1): neither function reads or writes it.
 */
#include "endorfun.h"

/* 0x00409020: out = m * (p, 1), no divide. p may be out. */
void m3_transform(const Matrix *m, const Vec3 *p, Vec3 *out)
{
    float x = p->x, z = p->z, y = p->y;

    out->x = m->m[0][1] * y + m->m[0][2] * z + m->m[0][0] * x + m->m[0][3];
    out->y = m->m[1][2] * z + m->m[1][1] * y + m->m[1][0] * x + m->m[1][3];
    out->z = m->m[2][2] * z + m->m[2][1] * y + m->m[2][0] * x + m->m[2][3];
}

/* 0x00409080: out = a * b, both affine */
void m3_multiply(const Matrix *a, const Matrix *b, Matrix *out)
{
    /* b is read first, so out may be b (not a); the EXE has no loop */
    float b00 = b->m[0][0], b20 = b->m[2][0], b01 = b->m[0][1], b21 = b->m[2][1],
          b02 = b->m[0][2], b22 = b->m[2][2], b03 = b->m[0][3], b23 = b->m[2][3],
          b13 = b->m[1][3], b12 = b->m[1][2], b11 = b->m[1][1], b10 = b->m[1][0];

    out->m[0][0] = a->m[0][1] * b10 + a->m[0][2] * b20 + a->m[0][0] * b00;
    out->m[0][1] = a->m[0][2] * b21 + a->m[0][1] * b11 + a->m[0][0] * b01;
    out->m[0][2] = a->m[0][2] * b22 + a->m[0][0] * b02 + a->m[0][1] * b12;
    out->m[0][3] = a->m[0][1] * b13 + a->m[0][2] * b23 + a->m[0][0] * b03 + a->m[0][3];
    out->m[1][0] = a->m[1][1] * b10 + a->m[1][2] * b20 + a->m[1][0] * b00;
    out->m[1][1] = a->m[1][2] * b21 + a->m[1][1] * b11 + a->m[1][0] * b01;
    out->m[1][2] = a->m[1][2] * b22 + a->m[1][0] * b02 + a->m[1][1] * b12;
    out->m[1][3] = a->m[1][1] * b13 + a->m[1][2] * b23 + a->m[1][0] * b03 + a->m[1][3];
    out->m[2][0] = a->m[2][1] * b10 + a->m[2][2] * b20 + a->m[2][0] * b00;
    out->m[2][1] = a->m[2][2] * b21 + a->m[2][1] * b11 + a->m[2][0] * b01;
    out->m[2][2] = a->m[2][2] * b22 + a->m[2][0] * b02 + a->m[2][1] * b12;
    out->m[2][3] = a->m[2][1] * b13 + a->m[2][2] * b23 + a->m[2][0] * b03 + a->m[2][3];
}
