// Angle helpers (radians). main.dol 0x800082B4-0x80008738.
// Function names are descriptive guesses; no symbols are available.
#include "game/common.h"

extern "C" double floor(double);
extern "C" double sin(double);
extern "C" double cos(double);

#define TWO_PI 6.2831855f
#define PI 3.1415927f

struct Angle {
    f32 value;
    Angle() {}
    Angle(f32 v) : value(v) {}
    bool Clamp(f32 lo, f32 hi);
    Angle& operator+=(f32 d);
    Angle& operator-=(f32 d);
    f32 Distance(const Angle& other) const;
    f32 Direction(const Angle& other) const;
    Vec2 ToVec2() const;
};

f32 NormalizeAngle(f32 a);

// Angular step between the 16 directions. Referenced from alone/server RELs.
extern const f32 DIR_ANGLE_STEP = PI / 8;

// The largest float, set by mode_loop.cpp's game init (sbss after this
// unit's header statics, so it was defined here).
f32 lbl_804D6F08;

// 16-way direction -> angle. (Index -1 means "no direction".)
static const f32 sDirAngles[16] = {
    0.0f * PI / 8, 1.0f * PI / 8, 2.0f * PI / 8, 3.0f * PI / 8,
    4.0f * PI / 8, 5.0f * PI / 8, 6.0f * PI / 8, 7.0f * PI / 8,
    8.0f * PI / 8, 9.0f * PI / 8, 10.0f * PI / 8, 11.0f * PI / 8,
    12.0f * PI / 8, 13.0f * PI / 8, 14.0f * PI / 8, 15.0f * PI / 8,
};

// The original TU had a function here that the linker dead-stripped; its only
// trace is the 2*pi literal it placed ahead of 0.0f in .sdata2. The body is a
// placeholder that reproduces that constant order. It must stay unreferenced.
f32 UnknownStrippedAngleFunc(f32 a) {
    return a * TWO_PI;
}

f32 GetDirAngle(s8 dir) {
    if (dir > 15) {
        while (true) {}
    }
    if (dir == -1) {
        return 0.0f;
    }
    return sDirAngles[dir];
}

// Wrap into [0, 2pi).
f32 NormalizeAngle(f32 a) {
    a -= TWO_PI * (f32)floor(a / TWO_PI);
    while (a < 0.0f) a += TWO_PI;
    while (a >= TWO_PI) a -= TWO_PI;
    return a;
}

bool IsAngleNear(f32 a, f32 b, f32 tol) {
    f32 d = NormalizeAngle(a - b);
    return d <= tol || d >= TWO_PI - tol;
}

// If outside [lo, hi] (which may wrap past 2pi), snap to the nearer bound.
bool Angle::Clamp(f32 lo, f32 hi) {
    if (lo <= hi) {
        if (value >= lo && value <= hi) return false;
    } else {
        if (value >= lo || value <= hi) return false;
    }
    Angle cur(NormalizeAngle(value));
    Angle l;
    Angle h(NormalizeAngle(hi));
    l.value = NormalizeAngle(lo);
    f32 toHi = cur.Distance(h);
    if (cur.Distance(l) <= toHi) {
        value = lo;
    } else {
        value = hi;
    }
    return true;
}

Angle& Angle::operator+=(f32 d) {
    value = NormalizeAngle(value + d);
    return *this;
}

Angle& Angle::operator-=(f32 d) {
    value = NormalizeAngle(value - d);
    return *this;
}

// Shortest unsigned distance, in [0, pi].
f32 Angle::Distance(const Angle& other) const {
    f32 d = NormalizeAngle(other.value - value);
    if (d > PI) d = TWO_PI - d;
    return d;
}

// -1 or +1: which way to turn toward `other`.
f32 Angle::Direction(const Angle& other) const {
    f32 d = NormalizeAngle(other.value - value);
    return d >= 3.1414182f ? -1.0f : 1.0f;
}

Vec2 AngleToVec2(f32 angle) {
    f32 s = sin(angle);
    f32 c = cos(angle);
    return Vec2(s, c);
}

Vec2 Angle::ToVec2() const {
    return AngleToVec2(value);
}
