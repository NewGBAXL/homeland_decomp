// main.dol 0x80043850-0x80043B1C: TFHSubstNodeConstraintChild, the
// instance of a child-of constraint: it binds to the transform substance
// its node references and hands out that transform's matrix.
#define CLS TFHSubstNodeConstraintChild
#define NODE TFHNodeConstraintChild
#include "game/TFHSubstNodeConstraint.inc"

void TFHSubstNodeConstraintChild::Vfunc30(MtxPtr mtx, u8 world) const {
    TFHSubstNodeTransform* target = mTarget;
    if (target == 0) {
        while (true) {}
    }
    if (world) {
        target->CalcWorldMatrix(mtx);
    } else {
        PSMTXCopy(target->mMtx, mtx);
    }
}
