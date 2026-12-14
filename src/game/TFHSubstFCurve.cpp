// main.dol 0x80042738-0x800429F4: TFHSubstFCurve, one f-curve of a playing
// animation: the curve, the object its reference resolves to, and the
// curve's playback state carved from the instance heap.
#include "game/main/TFHSubstNode.h"

TFHSubstFCurve::TFHSubstFCurve(TFHFCurve* curve, u32* heap) : mCurve(curve), mTarget(0), mState(0) {
    u32 size = (mCurve->GetStateSize() + 3) & ~3;
    if (size != 0) {
        mState = (TFHFCurveState*)*heap;
        *heap += size;
        mCurve->InitState(mState);
    }
}

TFHSubstFCurve::~TFHSubstFCurve() {}

int TFHSubstFCurve::Bind(TFHModelSubstance* model, u32 id) {
    TFHSubstNode* target = mCurve->mRef.Resolve(model, id);
    if (target != 0) {
        mTarget = target;
        return 0;
    }
    return -1;
}

int TFHSubstFCurve::CollectUnbound(u32* count, u32* ids, u32 max) {
    if (mTarget == 0) {
        u32 id = mCurve->mRef.mId;
        if (id != 0xFFFFFFFF) {
            u32 n = *count;
            for (u32 i = 0; i < n; i++, ids++) {
                if (id == *ids) {
                    return 0;
                }
            }
            if (n >= max) {
                return -1;
            }
            *ids = id;
            (*count)++;
        }
    }
    return 0;
}

void TFHSubstFCurve::CalcSize(u32* size, TFHFCurve* curve) {
    u32 stateSize = curve->GetStateSize();
    *size += (stateSize + 3) & ~3;
}
