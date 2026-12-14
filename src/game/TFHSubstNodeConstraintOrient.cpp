// main.dol 0x80043B1C-0x80043FC8: TFHSubstNodeConstraintOrient, the instance
// of an orient constraint: it gives the constrained matrix the target's
// rotation (both stripped of translation and scale).
#define CLS TFHSubstNodeConstraintOrient
#define NODE TFHNodeConstraintOrient
#include "game/TFHSubstNodeConstraint.inc"

void TFHSubstNodeConstraintOrient::Vfunc30(MtxPtr mtx, u8 world) const {
    Mtx targetMtx;
    Mtx rot;
    Mtx inv;
    TFHSubstNodeTransform* target = mTarget;
    if (target == 0) {
        while (true) {}
    }
    if (world) {
        target->CalcWorldMatrix(targetMtx);
    } else {
        PSMTXCopy(target->mMtx, targetMtx);
    }
    PSMTXCopy(targetMtx, rot);
    rot[0][3] = 0.0f;
    rot[1][3] = 0.0f;
    rot[2][3] = 0.0f;
    NormalizeRows(rot);
    PSMTXCopy(mtx, inv);
    inv[0][3] = 0.0f;
    inv[1][3] = 0.0f;
    inv[2][3] = 0.0f;
    PSMTXInverse(inv, inv);
    NormalizeRows(inv);
    PSMTXConcat(inv, rot, rot);
    PSMTXConcat(mtx, rot, mtx);
}
