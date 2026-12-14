/* matrix.c: affine transform and product (0x00409020-0x00409210, one object).
 *
 * The bottom row is taken to be (0, 0, 0, 1): neither function reads or writes it.
 */
#include "endorfun.h"

/* 0x00409020: out = m * (p, 1), no divide. p may be out. */
void m3_transform(const Matrix *m, const Vec3 *p, Vec3 *out)
{
    float x = p->x, y = p->y, z = p->z;

    out->x = m->m[0][2] * z + m->m[0][1] * y + m->m[0][0] * x + m->m[0][3];
    out->y = m->m[1][2] * z + m->m[1][1] * y + m->m[1][0] * x + m->m[1][3];
    out->z = m->m[2][1] * y + m->m[2][2] * z + m->m[2][0] * x + m->m[2][3];
}

/* 0x00409080: out = a * b, both affine; out may be either of them */
void m3_multiply(const Matrix *a, const Matrix *b, Matrix *out)
{
    Matrix t = *b;
    int i;

    for (i = 0; i < 3; i++) {
        float a0 = a->m[i][0], a1 = a->m[i][1], a2 = a->m[i][2];
        out->m[i][0] = a1 * t.m[1][0] + a2 * t.m[2][0] + a0 * t.m[0][0];
        out->m[i][1] = a2 * t.m[2][1] + a1 * t.m[1][1] + a0 * t.m[0][1];
        out->m[i][2] = a2 * t.m[2][2] + a0 * t.m[0][2] + a1 * t.m[1][2];
        out->m[i][3] = a1 * t.m[1][3] + a2 * t.m[2][3] + a0 * t.m[0][3] + a->m[i][3];
    }
}
