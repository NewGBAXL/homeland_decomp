// main.dol 0x800415E8-0x80041C4C: TFHNodeTransform, a scene-graph transform
// node (type 0): position, rotation and scale, a parent reference and two
// reference arrays carved from the load heap; and the factory of its
// TFHSubstNodeTransform.
#include "game/main/TFHSubstNode.h"

TFHNodeTransform::TFHNodeTransform()
    : mRefCountA(0), mRefCountB(0), mRefsA(0), mRefsB(0), mBillboard(0) {
    mType = 0;
}

TFHNodeTransform::~TFHNodeTransform() {
    for (u32 i = 0; i < mRefCountA; i++) {
        mRefsA[i].~TFHReference();
    }
    for (u32 i = 0; i < mRefCountB; i++) {
        mRefsB[i].~TFHReference();
    }
}

void TFHNodeTransform::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    stream->Read(&mPos, sizeof(TFHVec3));
    stream->Read(&mRot, sizeof(TFHVec3));
    stream->Read(&mScale, sizeof(TFHVec3));
    mObject.Load(stream, heap);
    stream->Read(&mRefCountA, 4);
    stream->Read(&mRefCountB, 4);
    stream->Read(&mLayer, 4);
    stream->Read(&mBillboard, 4);
    if (mRefCountA != 0) {
        mRefsA = (TFHReference*)*heap;
        *heap += mRefCountA * sizeof(TFHReference);
        for (u32 i = 0; i < mRefCountA; i++) {
            new (&mRefsA[i]) TFHReference;
            mRefsA[i].Load(stream, heap);
        }
    }
    if (mRefCountB != 0) {
        mRefsB = (TFHReference*)*heap;
        *heap += mRefCountB * sizeof(TFHReference);
        for (u32 i = 0; i < mRefCountB; i++) {
            new (&mRefsB[i]) TFHReference;
            mRefsB[i].Load(stream, heap);
        }
    }
}

void TFHNodeTransform::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeTransform);
    TFHSubstNodeTransform::CalcSize(heap, this);
}

void* TFHNodeTransform::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeTransform* inst = new (heap) TFHSubstNodeTransform(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeTransform();
        inst = 0;
    }
    return inst;
}

void TFHNodeTransform::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    stream->Seek(3 * sizeof(TFHVec3), 0);
    TFHReference::CalcSize(size, stream);
    u32 countA;
    stream->Read(&countA, 4);
    u32 countB;
    stream->Read(&countB, 4);
    stream->Seek(8, 0);
    if (countA != 0) {
        *size += (countA * sizeof(TFHReference) + 3) & ~3;
        for (u32 i = 0; i < countA; i++) {
            TFHReference::CalcSize(size, stream);
        }
    }
    if (countB != 0) {
        *size += (countB * sizeof(TFHReference) + 3) & ~3;
        for (u32 i = 0; i < countB; i++) {
            TFHReference::CalcSize(size, stream);
        }
    }
}
