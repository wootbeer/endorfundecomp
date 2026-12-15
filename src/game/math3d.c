/* math3d.c: 4 x 4 matrices and 3-vectors (0x004087c0-0x00408e00, one object).
 *
 * Matrices are row major, m[row][col], and act on column vectors: the translation is the
 * last column. Everything is float; the x87 code keeps intermediate results in its 80-bit
 * registers.
 */
#include "endorfun.h"
MATCH_PAD(file_math3d, 1)

/* 0x004087c0: empty */
void m3_nothing(void)
{
}

/* 0x004087d0: out = m * (p, 1), divided by w when w is not 1 (0 counts as 1e-7) */
void m3_transform_h(const Matrix *m, const Vec3 *p, Vec3 *out)
{
    float x = p->x, y = p->y, z = p->z;
    float w;

    out->x = m->m[0][1] * y + m->m[0][2] * z + m->m[0][0] * x + m->m[0][3];
    out->y = m->m[1][0] * x + m->m[1][1] * y + m->m[1][2] * z + m->m[1][3];
    out->z = m->m[2][1] * y + m->m[2][0] * x + m->m[2][2] * z + m->m[2][3];
    w = x * m->m[3][0] + m->m[3][1] * y + m->m[3][2] * z + m->m[3][3];
    if (w != 1.0f) {
        double k;
        if ((double)w == 0.0)
            w = 1e-7f;
        k = 1.0 / w;
        out->x = (float)(out->x * k);
        out->y = (float)(out->y * k);
        out->z = (float)(k * out->z);
    }
}

/* 0x004088a0 */
void m3_copy(Matrix *dst, const Matrix *src)
{
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            dst->m[i][j] = src->m[i][j];
}

/* 0x004088d0 */
void m3_zero(Matrix *m)
{
    int i;

    for (i = 0; i < 4; i++) {
        m->m[i][0] = 0;
        m->m[i][1] = 0;
        m->m[i][2] = 0;
        m->m[i][3] = 0;
    }
}

/* 0x004088f0 */
void m3_rotation_x(Matrix *m, float a)
{
    m3_zero(m);
    m->m[0][0] = 1.0f;
    m->m[1][1] = m->m[2][2] = (float)cos(a);
    m->m[2][1] = (float)sin(a);
    m->m[1][2] = -m->m[2][1];
    m->m[3][3] = 1.0f;
}

/* 0x00408930 */
void m3_rotation_y(Matrix *m, float a)
{
    m3_zero(m);
    m->m[0][0] = m->m[2][2] = (float)cos(a);
    m->m[0][2] = (float)sin(a);
    m->m[2][0] = -m->m[0][2];
    m->m[3][3] = 1.0f;
    m->m[1][1] = 1.0f;
}

/* 0x00408970 */
void m3_rotation_z(Matrix *m, float a)
{
    m3_zero(m);
    m->m[0][0] = m->m[1][1] = (float)cos(a);
    m->m[1][0] = (float)sin(a);
    m->m[0][1] = -m->m[1][0];
    m->m[3][3] = 1.0f;
    m->m[2][2] = 1.0f;
}

/* 0x004089b0 */
void m3_translation(Matrix *m, const Vec3 *v)
{
    int i;

    m3_zero(m);
    for (i = 0; i < 4; i++)
        m->m[i][i] = 1.0f;
    m->m[0][3] = v->x;
    m->m[1][3] = v->y;
    m->m[2][3] = v->z;
}

/* 0x004089f0 */
void m3_scaling(Matrix *m, float sx, float sy, float sz)
{
    m3_zero(m);
    m->m[0][0] = sx;
    m->m[1][1] = sy;
    m->m[3][3] = 1.0f;
    m->m[2][2] = sz;
}

/* 0x00408a20: set the rotation part of an x rotation from its cosine and sine */
void m3_set_rotation_x(Matrix *m, float c, float s)
{
    m->m[2][2] = c;
    m->m[1][2] = -s;
    m->m[1][1] = c;
    m->m[2][1] = s;
}

/* 0x00408a40 */
void m3_set_rotation_y(Matrix *m, float c, float s)
{
    m->m[2][2] = c;
    m->m[2][0] = -s;
    m->m[0][0] = c;
    m->m[0][2] = s;
}

/* 0x00408a60 */
void m3_set_rotation_z(Matrix *m, float c, float s)
{
    m->m[1][1] = c;
    m->m[0][1] = -s;
    m->m[0][0] = c;
    m->m[1][0] = s;
}

/* 0x00408a80 */
void m3_set_translation(Matrix *m, const Vec3 *v)
{
    m->m[0][3] = v->x;
    m->m[1][3] = v->y;
    m->m[2][3] = v->z;
}

/* 0x00408aa0: out = a + b */
void v3_add(const Vec3 *a, const Vec3 *b, Vec3 *out)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = a->z + b->z;
}

/* 0x00408ad0: out = a * s */
void v3_scale(const Vec3 *a, float s, Vec3 *out)
{
    out->x = a->x * s;
    out->y = a->y * s;
    out->z = a->z * s;
}

/* 0x00408b00: out = b - a */
void v3_sub(const Vec3 *a, const Vec3 *b, Vec3 *out)
{
    out->x = b->x - a->x;
    out->y = b->y - a->y;
    out->z = b->z - a->z;
}

MATCH_PAD(v3_dot, 6)
/* 0x00408b30 */
float v3_dot(const Vec3 *a, const Vec3 *b)
{
    return b->z * a->z + b->y * a->y + b->x * a->x;
}

/* 0x00408b50: out = a x b */
void v3_cross(const Vec3 *a, const Vec3 *b, Vec3 *out)
{
    out->x = a->y * b->z - b->y * a->z;
    out->y = -(b->z * a->x - b->x * a->z);
    out->z = b->y * a->x - b->x * a->y;
}

/* 0x00408b90 */
float v3_length(const Vec3 *v)
{
    float s = v->x * v->x + v->y * v->y + v->z * v->z;

    if (s == 0.0f)
        return 0.0f;
    return (float)sqrt(s);
}

MATCH_PAD(v3_set_length, 6)
/* 0x00408bd0: scale v to the given length (a zero vector is left alone) */
void v3_set_length(Vec3 *v, float len)
{
    float x = v->x, y = v->y, z = v->z;
    float s = x * x + z * z + y * y;

    if (s != 0.0f) {
        double k = sqrt(s) / len;
        v->x = (float)(x / k);
        v->y = (float)(y / k);
        v->z = (float)(z / k);
    }
}

MATCH_PAD(v3_normalise, 1)
/* 0x00408c40 */
void v3_normalise(Vec3 *v)
{
    float x = v->x, y = v->y, z = v->z;
    float s = z * z + y * y + x * x;

    if (s != 0.0f) {
        double len = sqrt(s);
        v->x = (float)(x / len);
        v->y = (float)(y / len);
        v->z = (float)(z / len);
    }
}

/* 0x00408cb0: perspective-divide a view-space point by z / focal (out.z is not written) */
void v3_project(const Vec3 *v, Vec3 *out, float focal)
{
    float z = v->z / focal;

    if ((double)z != 0.0) {
        out->x = v->x / z;
        out->y = v->y / z;
    }
}

/* 0x00408cf0: cartesian to spherical: out = (r, polar angle, azimuth) */
void v3_to_spherical(const Vec3 *v, Vec3 *out)
{
    Vec3 p = *v;
    float rxy2, r, rxy;

    /* BUG: z * x where x * x was meant; both radii are wrong off the y axis. */
    rxy2 = p.y * p.y + p.z * p.x;
    r = (float)sqrt(p.z * p.z + rxy2);
    if ((double)r == 0.0)
        r = 1e-7f;
    rxy = (float)sqrt(rxy2);
    if ((double)rxy == 0.0)
        rxy = 1e-7f;
    out->x = r;
    out->y = (float)acos(p.z / r);
    if (p.y > 0.0f)
        out->z = (float)acos(p.x / rxy);
    else
        out->z = -(float)acos(p.x / rxy);
}

/* 0x00408db0: spherical (r, polar angle, azimuth) to cartesian */
void v3_from_spherical(const Vec3 *s, Vec3 *out)
{
    Vec3 p = *s;
    double rs = sin(p.y) * p.x;

    out->x = (float)(cos(p.z) * rs);
    out->y = (float)(sin(p.z) * rs);
    out->z = (float)(cos(p.y) * p.x);
}
