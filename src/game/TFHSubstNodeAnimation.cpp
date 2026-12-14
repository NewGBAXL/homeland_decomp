// main.dol 0x800429F4-0x80043010: TFHSubstNodeAnimation, the playback of a
// TFHNodeAnimation. It binds one TFHSubstFCurve per curve of the node and
// advances a clock that stops or loops at the node's end time.
#include "game/main/TFHSubstNodeReady.h"

extern "C" double fmod(double, double);

TFHSubstNodeAnimation::TFHSubstNodeAnimation(TFHNodeAnimation* node, u32* heap)
    : mNode(node), mCurves(0), mTime(0.0f), mSpeed(1.0f), mLoop(false) {
    mType = mNode->mType;
    if (mNode->mCurveCount != 0) {
        mCurves = (TFHSubstFCurve**)*heap;
        *heap += (mNode->mCurveCount * sizeof(TFHSubstFCurve*) + 3) & ~3;
        for (u32 i = 0; i < mNode->mCurveCount; i++) {
            mCurves[i] = new (heap) TFHSubstFCurve(mNode->mCurves[i], heap);
            if (mCurves[i]->mCurve == 0) {
                mCurves[i]->~TFHSubstFCurve();
                mCurves[i] = 0;
            }
            if (mCurves[i] == 0) {
                return;
            }
        }
    }
    SetReady();
}

TFHSubstNodeAnimation::~TFHSubstNodeAnimation() {
    if (mCurves != 0) {
        for (u32 i = 0; i < mNode->mCurveCount; i++) {
            if (mCurves[i] != 0) {
                mCurves[i]->~TFHSubstFCurve();
            }
        }
    }
}

void TFHSubstNodeAnimation::WrapTime() {
    if (mTime >= mNode->mEndTime) {
        if (mLoop) {
            if (mNode->mEndTime > 0.0f) {
                mTime = fmod(mTime, mNode->mEndTime);
            } else {
                mTime = mNode->mEndTime;
            }
        } else {
            mTime = mNode->mEndTime;
        }
    } else if (mTime < 0.0f) {
        if (mLoop) {
            if (mNode->mEndTime > 0.0f) {
                mTime = mNode->mEndTime + (f32)fmod(mTime, mNode->mEndTime);
            } else {
                mTime = mNode->mEndTime;
            }
        } else {
            mTime = 0.0f;
        }
    }
}

int TFHSubstNodeAnimation::Bind(TFHModelSubstance* model, u32 id) {
    int result = -1;
    for (u32 i = 0; i < mNode->mCurveCount; i++) {
        if (mCurves[i]->Bind(model, id) >= 0) {
            result = 0;
        }
    }
    return result;
}

int TFHSubstNodeAnimation::CollectUnbound(u32* count, u32* ids, u32 max) {
    for (u32 i = 0; i < mNode->mCurveCount; i++) {
        if (mCurves[i]->CollectUnbound(count, ids, max) < 0) {
            return -1;
        }
    }
    return 0;
}

void TFHSubstNodeAnimation::Update() {
    for (u32 i = 0; i < mNode->mCurveCount; i++) {
        mCurves[i]->Apply(mTime);
    }
    mTime += mSpeed;
    WrapTime();
}

void TFHSubstNodeAnimation::CalcSize(u32* size, TFHNodeAnimation* node) {
    if (node->mCurveCount != 0) {
        *size += (node->mCurveCount * sizeof(TFHSubstFCurve*) + 3) & ~3;
        for (u32 i = 0; i < node->mCurveCount; i++) {
            *size += sizeof(TFHSubstFCurve);
            TFHSubstFCurve::CalcSize(size, node->mCurves[i]);
        }
    }
}

u32 TFHSubstNodeAnimation::GetId() {
    return mNode->mId;
}
