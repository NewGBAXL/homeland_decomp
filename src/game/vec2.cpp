// main.dol 0x80008738-0x80008E84: 2D vector helpers (Vec2 on the ground
// plane): distance, facing angle, moving along an angle, normalizing,
// segment intersection and point-to-segment distance. The REL sources call
// most of these by address, so they keep their address names.
#include "fake_tgmath.h"

f32 NormalizeAngle(f32 a);

extern "C" {
double atan2(double y, double x);
double sin(double x);
double cos(double x);
Vec2* fn_80008738(Vec2* out, const Vec3* in);
f32 fn_8000874C(const Vec2* a, const Vec2* b);
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
void fn_8000884C(Vec2* pos, f32 angle, f32 distance);
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance);
f32 fn_80008950(const Vec2* v);
void fn_800089D4(Vec2* v);
int fn_80008A24(const Vec2* a, const Vec2* b, const Vec2* c, const Vec2* d, Vec2* out);
f32 fn_80008CAC(const Vec2* p, const Vec2* a, const Vec2* b);
}

static inline f32 SinF(double x) {
    return (f32)sin(x);
}

static inline f32 CosF(double x) {
    return (f32)cos(x);
}

static inline f32 Min(f32 a, f32 b) {
    return a < b ? a : b;
}

static inline f32 Max(f32 a, f32 b) {
    return a > b ? a : b;
}

static inline Vec2 Sub(const Vec2& a, const Vec2& b) {
    return Vec2(a.x - b.x, a.y - b.y);
}

static inline f32 Dot(const Vec2& a, const Vec2& b) {
    return a.x * b.x + a.y * b.y;
}

// (x, z) of a Vec3.
extern "C" Vec2* fn_80008738(Vec2* out, const Vec3* in) {
    out->x = in->x;
    out->y = in->z;
    return out;
}

extern "C" f32 fn_8000874C(const Vec2* a, const Vec2* b) {
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    return sqrtf(dx * dx + dy * dy);
}

// The facing angle from one point to another.
extern "C" void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to) {
    f32 a = 1.5707964f - (f32)atan2(to->y - from->y, to->x - from->x);
    if (a < 0.0f) {
        a = 6.2831855f + a;
    }
    *angle = NormalizeAngle(a);
}

extern "C" void fn_8000884C(Vec2* pos, f32 angle, f32 distance) {
    f32 s = SinF(angle);
    pos->x = pos->x + distance * s;
    f32 c = CosF(angle);
    pos->y = pos->y + distance * c;
}

extern "C" void fn_800088D0(Vec2* pos, const f32* angle, f32 distance) {
    f32 s = SinF(*angle);
    pos->x = pos->x + distance * s;
    f32 c = CosF(*angle);
    pos->y = pos->y + distance * c;
}

extern "C" f32 fn_80008950(const Vec2* v) {
    return sqrtf(v->x * v->x + v->y * v->y);
}

extern "C" void fn_800089D4(Vec2* v) {
    f32 len = fn_80008950(v);
    if (len > 0.0001f) {
        v->x /= len;
        v->y /= len;
    }
}

// Where the segments a-b and c-d cross (1), or 0.
extern "C" int fn_80008A24(const Vec2* a, const Vec2* b, const Vec2* c, const Vec2* d, Vec2* out) {
    if (Max(a->x, b->x) < Min(c->x, d->x) || Min(a->x, b->x) > Max(c->x, d->x) ||
        Max(a->y, b->y) < Min(c->y, d->y) || Min(a->y, b->y) > Max(c->y, d->y)) {
        return 0;
    }
    Vec2 d1(b->x - a->x, b->y - a->y);
    Vec2 d2(d->x - c->x, d->y - c->y);
    if (fn_80008950(&d1) < 0.001 || fn_80008950(&d2) < 0.001) {
        return 0;
    }
    fn_800089D4(&d1);
    fn_800089D4(&d2);
    f32 cross = d1.y * d2.x - d1.x * d2.y;
    f32 abx = b->x - a->x;
    f32 aby = b->y - a->y;
    f32 cdx = d->x - c->x;
    f32 cdy = d->y - c->y;
    f32 acx = c->x - a->x;
    f32 acy = c->y - a->y;
    f32 denom = aby * cdx - abx * cdy;
    double ac = __fabs(cross);
    if ((f32)ac < 0.001) {
        return 0;
    }
    f32 t = (cdx * acy - cdy * acx) / denom;
    f32 u = (abx * acy - aby * acx) / denom;
    if (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f) {
        out->x = c->x + u * cdx;
        out->y = c->y + u * cdy;
        return 1;
    }
    return 0;
}

// The distance from p to the segment a-b, or -1 if p is beyond its ends.
extern "C" f32 fn_80008CAC(const Vec2* p, const Vec2* a, const Vec2* b) {
    Vec2 ap = Sub(*p, *a);
    Vec2 ab = Sub(*b, *a);
    if (Dot(ap, ab) < 0.0f) {
        return -1.0f;
    }
    if (Dot(Sub(*p, *b), Sub(*a, *b)) < 0.0f) {
        return -1.0f;
    }
    f32 dist = Dot(ap, Vec2(-ab.y, ab.x)) / fn_80008950(&ab);
    if (dist < 0.0f) {
        dist = -dist;
    }
    return dist;
}
