// main.dol 0x80043FC8-0x800442F8: TFHSubstNodeConstraintPoint, the instance
// of a point constraint: it moves the constrained matrix to the target's
// position.
#define CLS TFHSubstNodeConstraintPoint
#define NODE TFHNodeConstraintPoint
#include "game/TFHSubstNodeConstraint.inc"

extern "C" {
void PSMTXMultVec(const Mtx m, const Vec* src, Vec* dst);
void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z);
}

void TFHSubstNodeConstraintPoint::Vfunc30(MtxPtr mtx, u8 world) const {
    Mtx targetMtx;
    Mtx inv;
    Mtx trans;
    Vec pos;
    TFHSubstNodeTransform* target = mTarget;
    if (target == 0) {
        while (true) {}
    }
    if (world) {
        target->CalcWorldMatrix(targetMtx);
    } else {
        PSMTXCopy(target->mMtx, targetMtx);
    }
    pos.x = targetMtx[0][3];
    pos.y = targetMtx[1][3];
    pos.z = targetMtx[2][3];
    PSMTXInverse(mtx, inv);
    PSMTXMultVec(inv, &pos, &pos);
    PSMTXTrans(trans, pos.x, pos.y, pos.z);
    PSMTXConcat(mtx, trans, mtx);
}
