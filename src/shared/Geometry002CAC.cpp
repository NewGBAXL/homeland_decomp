// Ground-plane geometry helpers (alone unk_002CAC, server unk_002594,
// client unk_002808): circle intersection, a random point in a triangle,
// the plane through three points and the height on it, and a
// point-in-triangle test on the x/z plane. Names are placeholders.
#include "types.h"
#include "game/common.h"
#include "game/Random.h"

extern "C" {
double __frsqrte(double);
f32 fn_80008950(const Vec2* v); // length (main.dol)
f32 fn_8001AA98(Random* r, f32 lo, f32 hi); // lo..hi (main.dol)
f32 fn_8001ABE4(Random* r);                  // 0..1 (main.dol)
}

// sqrtf with the Newton constants as literals (pooled with this unit's
// other constants, unlike the MSL inline's static locals).
static inline f32 SqrtF(f32 x) {
    volatile f32 y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

struct Plane {
    Vec3 mNormal;
    f32 mD;
};

// The intersections of the circle (c1, r1) with (c2, r2): 0 or 2 points.
// The client's link stripped this (nothing calls it there); its constants
// are still in the client's .rodata.
int CircleIntersect(Vec2* p1, Vec2* p2, const Vec2* c1, const Vec2* c2, f32 r1, f32 r2) {
    Vec2 d;
    d.y = c2->y - c1->y;
    d.x = c2->x - c1->x;
    f32 dist = fn_80008950(&d);
    if (!((f32)__fabs(r1 - r2) < dist && dist <= r1 + r2)) {
        return 0;
    }
    f32 dx = d.x;
    f32 dy = d.y;
    f32 dx2 = dx * dx;
    f32 dy2 = dy * dy;
    f32 s = dx2 + dy2;
    f32 k = r2 * r2 - r1 * r1 - dx2 - dy2;
    f32 disc = dy2 * (k * k) - s * (k * k - 4.0f * dx2 * r1 * r1);
    if (disc < 0.0f) {
        return 0;
    }
    f32 y1 = (-k * dy + SqrtF(disc)) / (2.0f * s);
    f32 y2 = (-k * dy - SqrtF(disc)) / (2.0f * s);
    f32 x1 = (-k / 2.0f - dy * y1) / dx;
    f32 x2 = (-k / 2.0f - dy * y2) / dx;
    p1->x = x1 + c1->x;
    p1->y = y1 + c1->y;
    p2->x = x2 + c1->x;
    p2->y = y2 + c1->y;
    return 2;
}

// A random point in the triangle (a, b, c).
void RandomPointInTriangle(Vec2* out, const Vec2* a, const Vec2* b, const Vec2* c) {
    const Vec2* p0 = a;
    const Vec2* p1 = b;
    const Vec2* p2 = c;
    const Vec2* t;
    if (p0->x > p1->x) {
        p0 = b;
        p1 = a;
    }
    if (p0->x > p2->x) {
        t = p0;
        p0 = p2;
        p2 = t;
    }
    if (p1->x > p2->x) {
        t = p1;
        p1 = p2;
        p2 = t;
    }
    f32 x;
    f32 lo;
    f32 hi;
    if (fn_8001AA98(&lbl_801ACAA4, p0->x, p2->x) < p1->x) {
        x = (p1->x - p0->x) * fn_8001ABE4(&lbl_801ACAA4);
        lo = p0->y + x * (p2->y - p0->y) / (p2->x - p0->x);
        hi = p0->y + x * (p1->y - p0->y) / (p1->x - p0->x);
        x += p0->x;
    } else {
        f32 d = (p2->x - p1->x) * fn_8001ABE4(&lbl_801ACAA4);
        x = p2->x - d;
        lo = p2->y - d * (p2->y - p0->y) / (p2->x - p0->x);
        hi = p2->y - d * (p2->y - p1->y) / (p2->x - p1->x);
    }
    if (lo > hi) {
        f32 tmp = lo;
        lo = hi;
        hi = tmp;
    }
    out->x = x;
    out->y = fn_8001AA98(&lbl_801ACAA4, lo, hi);
}

void MakePlane(Plane* out, const Vec3* a, const Vec3* b, const Vec3* c);

// The height (y) at pos.x/pos.z on the plane through a, b and c.
f32 PlaneHeight(const Vec3* pos, const Vec3* a, const Vec3* b, const Vec3* c) {
    Plane plane;
    MakePlane(&plane, a, b, c);
    return (-plane.mNormal.x * pos->x - plane.mNormal.z * pos->z - plane.mD) / plane.mNormal.y;
}

void MakePlane(Plane* out, const Vec3* a, const Vec3* b, const Vec3* c) {
    f32 nx = a->y * (b->z - c->z) + b->y * (c->z - a->z) + c->y * (a->z - b->z);
    f32 ny = a->z * (b->x - c->x) + b->z * (c->x - a->x) + c->z * (a->x - b->x);
    f32 nz = a->x * (b->y - c->y) + b->x * (c->y - a->y) + c->x * (a->y - b->y);
    f32 len = SqrtF(nx * nx + ny * ny + nz * nz);
    out->mNormal.x = nx / len;
    out->mNormal.y = ny / len;
    out->mNormal.z = nz / len;
    out->mD = -(out->mNormal.x * a->x + out->mNormal.y * a->y + out->mNormal.z * a->z);
}

f32 SideProduct(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* d);

// Whether p is inside the triangle (a, b, c) on the x/z plane.
bool InTriangleXZ(const Vec3* p, const Vec3* a, const Vec3* b, const Vec3* c) {
    if (a->x < p->x && b->x < p->x && c->x < p->x) {
        return 0;
    }
    if (a->x > p->x && b->x > p->x && c->x > p->x) {
        return 0;
    }
    if (a->z < p->z && b->z < p->z && c->z < p->z) {
        return 0;
    }
    if (a->z > p->z && b->z > p->z && c->z > p->z) {
        return 0;
    }
    if (SideProduct(a, b, p, c) < 0.0f) {
        return 0;
    }
    if (SideProduct(a, c, p, b) < 0.0f) {
        return 0;
    }
    return !(SideProduct(b, c, p, a) < 0.0f);
}

// Positive when c and d are on the same side of the line a-b (x/z).
f32 SideProduct(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* d) {
    f32 az = a->z;
    f32 ax = a->x;
    f32 ez = az - b->z;
    f32 ex = ax - b->x;
    return (ex * (c->z - az) + ez * (ax - c->x)) * (ex * (d->z - az) + ez * (ax - d->x));
}
