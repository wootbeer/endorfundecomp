/* view3d.c: the camera and the perspective projection (0x00407ff0-0x00408630, one object).
 *
 * The view transform lives in view_matrix: a look-at matrix (translate the eye to the origin,
 * turn about x then y so the line of sight is the z axis, then about z so "up" is up), to
 * which the board view's own rotations are added by view_rotate. Points are then projected
 * with a pin-hole camera of focal length view_focal, the screen centre at (view_cx, view_cy).
 */
#include "endorfun.h"

/* 0x0042cf20 */ Vec3 view_neg_eye;          /* -eye */
/* 0x0042cf30 */ Matrix view_rot_z;
/* 0x0042cf70 */ float view_cx;
/* 0x0042cf74 */ float view_cy;
/* 0x0042cf80 */ Matrix view_rot_x;
/* 0x0042cfc0 */ float view_angle_y;
/* 0x0042cfd0 */ Vec3 view_scale;            /* (1, 1, 1) */
/* 0x0042cfe0 */ Matrix view_translate;
/* 0x0042d020 */ Matrix view_matrix;         /* the whole transform, world to view */
/* 0x0042d060 */ Matrix view_rot_y;
/* 0x0042d0a0 */ float view_focal;
/* 0x0042d0b0 */ Vec3 view_dir;              /* line of sight, normalised */
/* 0x0042d0bc */ float view_angle_x;
/* 0x0042d0c0 */ Matrix view_scale_matrix;
/* 0x0042d100 */ float view_angle_z;

/* 0x00434848 */ Vec3 view_default_up = { 0.0f, 0.0f, -1.0f };
/* 0x00434858 */ Vec3 view_default_eye = { 0.0f, 0.0f, 0.0f };
/* 0x00434878 */ Vec3 view_default_dir = { 0.0f, 0.0f, 1.0f };

/* 0x00407ff0: add the board view's own rotations to the view transform */
void view_rotate(float rx, float ry, float rz)
{
    Vec3 v;
    Matrix t, b, rx_m, a, ry_m, rz_m;

    m3_rotation_x(&rx_m, rx);
    m3_rotation_y(&ry_m, ry);
    m3_rotation_z(&rz_m, rz);
    /* The translations to and from the eye are built and never used. */
    v.x = -view_neg_eye.x;
    v.y = -view_neg_eye.y;
    v.z = -view_neg_eye.z;
    m3_translation(&t, &v);
    m3_multiply(&view_matrix, &rz_m, &a);
    m3_multiply(&a, &ry_m, &b);
    m3_multiply(&b, &rx_m, &view_matrix);
    v.x = view_neg_eye.x;
    v.y = view_neg_eye.y;
    v.z = view_neg_eye.z;
    m3_translation(&t, &v);
}

/* 0x00408100: set up the camera. target is a point when target_is_point, else a direction;
 * up is a point (transformed like one), NULL for (0, 0, -1). fov in radians; a negative fov
 * is minus the focal length itself. */
void view_look_at(const Vec3 *eye, const Vec3 *target, int target_is_point, const Vec3 *up,
                  float fov, int width, int height)
{
    Vec3 d, b, c;
    Matrix m;
    double f = fov;

    if (fov < 0.0f) /* compared as an unsigned dword: -0.0 counts as positive */
        view_focal = -fov;
    else
        view_focal = (float)(width / (tan(f * 0.5) * 2.0));
    if (up == NULL)
        up = &view_default_up;
    if (eye == NULL) {
        view_neg_eye = view_default_eye;
        /* BUG: eye stays NULL and is read below. Never called so. */
    }
    if (target == NULL) {
        target_is_point = 0;
        view_dir = view_default_dir;
    }
    view_cx = (float)(width / 2);
    view_cy = (float)(height / 2);
    view_neg_eye.x = -eye->x;
    view_neg_eye.y = -eye->y;
    view_neg_eye.z = -eye->z;
    m3_translation(&view_translate, &view_neg_eye);
    if (target_is_point) {
        v3_sub(eye, target, &view_neg_eye); /* clobbers -eye with the direction */
        view_dir = view_neg_eye;
    } else {
        view_dir = *target;
    }
    v3_normalise(&view_dir);

    /* turn about x until the direction is in the xz plane */
    d = view_dir;
    d.x = 0;
    b.x = 0;
    b.y = 0;
    b.z = 1.0f;
    v3_normalise(&d);
    view_angle_x = (float)acos(v3_dot(&d, &b));
    if (d.y < 0.0f)
        view_angle_x = -view_angle_x;
    m3_rotation_x(&view_rot_x, view_angle_x);
    m3_transform_h(&view_rot_x, &view_dir, &d);

    /* then about y until it is the z axis */
    d.y = 0;
    v3_normalise(&d);
    view_angle_y = (float)acos(v3_dot(&d, &b));
    if (d.x > 0.0f)
        view_angle_y = -view_angle_y;
    m3_rotation_y(&view_rot_y, view_angle_y);

    /* then about z until up projects straight up */
    m3_transform_h(&view_translate, up, &d);
    m3_transform_h(&view_rot_x, &d, &b);
    m3_transform_h(&view_rot_y, &b, &d);
    v3_project(&d, &b, view_focal);
    b.z = 0;
    c.x = 0;
    c.y = 0;
    c.z = 0;
    m3_transform_h(&view_translate, &c, &d);
    m3_transform_h(&view_rot_x, &d, &c);
    m3_transform_h(&view_rot_y, &c, &d);
    v3_project(&d, &c, view_focal);
    c.z = 0;
    v3_sub(&c, &b, &d);
    v3_normalise(&d);
    b.x = 0;
    b.y = 1.0f;
    b.z = 0;
    view_angle_z = (float)acos(v3_dot(&b, &d));
    if (d.x < 0.0f)
        view_angle_z = -view_angle_z;

    view_scale.x = view_scale.y = view_scale.z = 1.0f;
    m3_scaling(&view_scale_matrix, 1.0f, 1.0f, 1.0f);
    m3_rotation_z(&view_rot_z, view_angle_z);
    m3_multiply(&view_scale_matrix, &view_rot_z, &m);
    m3_multiply(&m, &view_rot_y, &view_matrix);
    m3_multiply(&view_matrix, &view_rot_x, &m);
    m3_multiply(&m, &view_translate, &view_matrix);
}

/* 0x00408560: transform a world point and project it, as floats */
int view_project_f(const Vec3 *p, float *out)
{
    Vec3 v;
    float k;

    m3_transform(&view_matrix, p, &v);
    if (v.z == 0.0f)
        v.z = 1e-7f;
    k = view_focal / v.z;
    out[0] = v.x * k + view_cx;
    out[1] = v.y * k + view_cy;
    return 1;
}

/* 0x004085c0: project a view-space point to integer screen coordinates (rows bottom up) */
int view_project(const Vec3 *v, POINT3_I *out)
{
    float k;

    if (v->z == 0.0f)
        k = 999999.9f;
    else
        k = view_focal / v->z;
    out->x = (int)(v->x * k + view_cx);
    out->y = (int)(v->y * k + view_cy);
    out->z = v->z;
    return 1;
}
