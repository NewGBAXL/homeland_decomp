// main.dol 0x800442F8-0x800446DC: TFHSubstNodeConstraintScale, the instance
// of a scale constraint: it scales the constrained matrix by the lengths of
// the target matrix's axes.
#define CLS TFHSubstNodeConstraintScale
#define NODE TFHNodeConstraintScale
#include "game/TFHSubstNodeConstraint.inc"

extern "C" void PSMTXScale(Mtx m, f32 x, f32 y, f32 z);

static Vec sAxisZ;
static Vec sAxisY;
static Vec sAxisX;

static inline void GetScale(Mtx scale, Mtx m) {
    Vec ax = sAxisX;
    Vec ay = sAxisY;
    Vec az = sAxisZ;
    ax.x = m[0][0];
    ax.y = m[1][0];
    ax.z = m[2][0];
    ay.x = m[0][1];
    ay.y = m[1][1];
    ay.z = m[2][1];
    az.x = m[0][2];
    az.y = m[1][2];
    az.z = m[2][2];
    f32 y;
    f32 x = PSVECMag(&ax);
    y = PSVECMag(&ay);
    PSMTXScale(scale, x, y, PSVECMag(&az));
}

void TFHSubstNodeConstraintScale::Vfunc30(MtxPtr mtx, u8 world) const {
    Mtx targetMtx;
    Mtx scale;
    TFHSubstNodeTransform* target = mTarget;
    if (target == 0) {
        while (true) {}
    }
    if (world) {
        target->CalcWorldMatrix(targetMtx);
    } else {
        PSMTXCopy(target->mMtx, targetMtx);
    }
    GetScale(scale, targetMtx);
    PSMTXConcat(mtx, scale, mtx);
}
