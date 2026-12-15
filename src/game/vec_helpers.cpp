// main.dol 0x80008E84-0x800091C0: small vector helpers on the ground plane
// (x, z) and in 3D. The REL sources call fn_80008E84, fn_80008F34 and
// fn_80008F8C by address.
#include "fake_tgmath.h"

extern "C" {
double atan2(double y, double x);
double sin(double x);
double cos(double x);
void fn_80008E84(Vec3* out, const Vec2* in);
f32 fn_80008F34(const Vec3* from, const Vec3* to);
void fn_80008F8C(Vec3* pos, const f32* angle, f32 distance);
}

static inline f32 SinF(double x) {
    return (f32)sin(x);
}

static inline f32 CosF(double x) {
    return (f32)cos(x);
}

// (x, 0, y) from a Vec2.
extern "C" void fn_80008E84(Vec3* out, const Vec2* in) {
    out->x = in->x;
    out->z = in->y;
    out->y = 0.0f;
}

// The distance between two points on the ground plane.
f32 GroundDistance(const Vec3* a, const Vec3* b) {
    f32 dx = a->x - b->x;
    f32 dz = a->z - b->z;
    return sqrtf(dx * dx + dz * dz);
}

// The facing angle (0 to 2pi) from one point to another.
extern "C" f32 fn_80008F34(const Vec3* from, const Vec3* to) {
    f32 angle = 1.5707964f - (f32)atan2(to->z - from->z, to->x - from->x);
    if (angle < 0.0f) {
        angle = 6.2831855f + angle;
    }
    return angle;
}

// Moves a point distance along an angle.
extern "C" void fn_80008F8C(Vec3* pos, const f32* angle, f32 distance) {
    f32 s = SinF(*angle);
    pos->x = pos->x + distance * s;
    f32 c = CosF(*angle);
    pos->z = pos->z + distance * c;
}

static inline double Length(const Vec3* v) {
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

void Normalize(Vec3* v) {
    f32 len = Length(v);
    v->x /= len;
    v->y /= len;
    v->z /= len;
}

f32 Dot(const Vec3* a, const Vec3* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}
