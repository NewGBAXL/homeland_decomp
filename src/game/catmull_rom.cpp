// main.dol 0x800091C0-0x80009558: a point on a Catmull-Rom spline through
// four control points. Names are guesses. Draft: the temporaries land in
// the right stack slots but the FPU scheduling differs.

struct SplineVec {
    f32 x, y, z;

    SplineVec() {}
    SplineVec(f32 x, f32 y, f32 z) : x(x), y(y), z(z) {}

    SplineVec operator+(const SplineVec& o) const {
        return SplineVec(x + o.x, y + o.y, z + o.z);
    }
    SplineVec operator-(const SplineVec& o) const {
        return SplineVec(x - o.x, y - o.y, z - o.z);
    }
    SplineVec operator*(f32 s) const {
        return SplineVec(x * s, y * s, z * s);
    }
};

extern "C" void fn_800091C0(const SplineVec& p0, const SplineVec& p1, const SplineVec& p2, const SplineVec& p3,
                            SplineVec* out, f32 t) {
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    SplineVec m2 = (p2 - p1 + p3 - p2) * 0.5f;
    SplineVec m1 = (p1 - p0 + p2 - p1) * 0.5f;
    f32 h01 = -2.0f * t3 + 3.0f * t2;
    f32 h11 = t3 - t2;
    f32 h10 = t + (t3 - 2.0f * t2);
    f32 h00 = 1.0f + (2.0f * t3 - 3.0f * t2);
    *out = p1 * h00 + m1 * h10 + m2 * h11 + p2 * h01;
}
