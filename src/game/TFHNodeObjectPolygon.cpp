// main.dol 0x8003FC80-0x80040ECC: TFHNodeObjectPolygon, a polygon mesh
// node (type 4): vertex arrays in the second heap (flushed from the data
// cache), morph targets, groups and primitives carved from the load heap,
// the distinct vertex descriptors of its primitives, and the factory of its
// TFHSubstNodeObjectPolygon.
#include "game/main/TFHSubstNode.h"

extern "C" {
void DCStoreRangeNoSync(void* addr, u32 size);
void PPCSync(void);
void* memset(void* dst, int c, unsigned long n);
void* memcpy(void* dst, const void* src, unsigned long n);
int memcmp(const void* a, const void* b, unsigned long n);
}

TFHNodeObjectPolygon::TFHNodeObjectPolygon()
    : mRefsA(0), mRefsB(0), mPositions(0), mNormals(0), mTexCoords(0), mColors(0), mGroups(0),
      mVtxDescs(0), mVtxDescCount(0), mMorphs(0), mRefCountA(0), mRefCountB(0), mMorphCount(0),
      mGroupCount(0), mPrimCount(0), mPrims(0) {
    mType = 4;
}

TFHNodeObjectPolygon::~TFHNodeObjectPolygon() {
    for (u32 i = 0; i < mRefCountA; i++) {
        mRefsA[i].~TFHReference();
    }
    for (u32 i = 0; i < mRefCountB; i++) {
        mRefsB[i].~TFHReference();
    }
    for (u32 i = 0; i < mPrimCount; i++) {
        mPrims[i].~TFHPrimitive();
    }
}

void TFHNodeObjectPolygon::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    u8 b;
    stream->Read(&b, 1);
    m34 = b;
    stream->Read(&mRefCountA, 1);
    stream->Read(&mRefCountB, 1);
    stream->Read(&mMorphCount, 1);
    stream->Read(&mPosCount, 2);
    stream->Read(&mNrmCount, 2);
    stream->Read(&mTexCoordCount, 2);
    stream->Read(&mColorCount, 2);
    stream->Read(&mGroupCount, 2);
    stream->Read(&mPrimCount, 2);
    stream->Read(&m54, 1);
    stream->Read(&mRadius, 4);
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
    if (mPosCount != 0) {
        mPositions = (TFHVec3*)heap[1];
        heap[1] += (mPosCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        stream->Read(mPositions, mPosCount * sizeof(TFHVec3));
        DCStoreRangeNoSync(mPositions, mPosCount * sizeof(TFHVec3));
    }
    if (mNrmCount != 0) {
        mNormals = (TFHVec3*)heap[1];
        heap[1] += (mNrmCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        stream->Read(mNormals, mNrmCount * sizeof(TFHVec3));
        DCStoreRangeNoSync(mNormals, mNrmCount * sizeof(TFHVec3));
    }
    if (mTexCoordCount != 0) {
        mTexCoords = (Vec2*)heap[1];
        heap[1] += (mTexCoordCount * sizeof(Vec2) + 0x1F) & ~0x1F;
        stream->Read(mTexCoords, mTexCoordCount * sizeof(Vec2));
        DCStoreRangeNoSync(mTexCoords, mTexCoordCount * sizeof(Vec2));
    }
    if (mColorCount != 0) {
        mColors = (TFHColor*)heap[1];
        heap[1] += (mColorCount * sizeof(TFHColor) + 0x1F) & ~0x1F;
        stream->Read(mColors, mColorCount * sizeof(TFHColor));
        DCStoreRangeNoSync(mColors, mColorCount * sizeof(TFHColor));
    }
    PPCSync();
    if (mMorphCount != 0) {
        mMorphs = (TFHMorph*)*heap;
        memset(mMorphs, 0, mMorphCount * sizeof(TFHMorph));
        *heap += (mMorphCount * sizeof(TFHMorph) + 3) & ~3;
        for (u32 i = 0; i < mMorphCount; i++) {
            stream->Read(&mMorphs[i].mWeight, 4);
            mMorphs[i].mPositions = (TFHVec3*)*heap;
            *heap += (mPosCount * sizeof(TFHVec3) + 3) & ~3;
            if (mNrmCount != 0) {
                mMorphs[i].mNormals = (TFHVec3*)*heap;
                *heap += (mNrmCount * sizeof(TFHVec3) + 3) & ~3;
            }
        }
        for (u32 i = 0; i < mMorphCount; i++) {
            stream->Read(mMorphs[i].mPositions, mPosCount * sizeof(TFHVec3));
            if (mNrmCount != 0) {
                stream->Read(mMorphs[i].mNormals, mNrmCount * sizeof(TFHVec3));
            }
        }
        if (m54 == 0) {
            while (true) {}
        }
    }
    if (mGroupCount != 0) {
        mGroups = (TFHPolyGroup*)*heap;
        *heap += (mGroupCount * sizeof(TFHPolyGroup) + 3) & ~3;
        for (u32 i = 0; i < mGroupCount; i++) {
            stream->Read(&mGroups[i].mCount, 1);
            mGroups[i].mEntries = (TFHPolyGroupEntry*)*heap;
            *heap += (mGroups[i].mCount * sizeof(TFHPolyGroupEntry) + 3) & ~3;
        }
        for (u32 i = 0; i < mGroupCount; i++) {
            TFHPolyGroupEntry* entry = mGroups[i].mEntries;
            for (u8 j = 0; j < mGroups[i].mCount; j++, entry++) {
                stream->Read(&entry->mJoint, 1);
                stream->Read(&entry->mWeight, 4);
            }
        }
    }
    if (mPrimCount != 0) {
        mPrims = (TFHPrimitive*)*heap;
        *heap += mPrimCount * sizeof(TFHPrimitive);
        for (u32 i = 0; i < mPrimCount; i++) {
            new (&mPrims[i]) TFHPrimitive;
            mPrims[i].Load(stream, heap);
        }
    }
    if (0.0f == mRadius) {
        mRadius = CalcRadius();
    }
    mVtxDescs = (TFHVtxDescEntry*)*heap;
    *heap += (mPrimCount * sizeof(TFHVtxDescEntry) + 3) & ~3;
    mVtxDescCount = 0;
    memset(mVtxDescs, 0, mPrimCount * sizeof(TFHVtxDescEntry));
    for (u32 i = 0; i < mPrimCount; i++) {
        GXVtxDescList list[13];
        u32 size = mPrims[i].GetVtxDesc(list, sizeof(list), this);
        u32 j;
        for (j = 0; j < mVtxDescCount; j++) {
            if (size == mVtxDescs[j].mSize && memcmp(mVtxDescs[j].mList, list, size) == 0) {
                break;
            }
        }
        if (j >= mVtxDescCount) {
            if (mVtxDescCount >= mPrimCount) {
                while (true) {}
            }
            memcpy(mVtxDescs[mVtxDescCount].mList, list, size);
            mPrims[i].mVtxDescIndex = mVtxDescCount;
            mVtxDescCount++;
        }
    }
    u32 i;
    mMaxColors = mMaxTexCoords = mMaxNormals = i = 0;
    for (; i < mPrimCount; i++) {
        u8 v = mPrims[i].mHasNormals;
        if (mMaxNormals < v) {
            mMaxNormals = v;
        }
        v = mPrims[i].mTexCoordCount;
        if (mMaxTexCoords < v) {
            mMaxTexCoords = v;
        }
        v = mPrims[i].mColorCount;
        if (mMaxColors < v) {
            mMaxColors = v;
        }
    }
    if (mPositions == 0) {
        while (true) {}
    }
    if (mMaxNormals > 1) {
        while (true) {}
    }
    if (mMaxTexCoords > 8) {
        while (true) {}
    }
    if (mMaxColors > 2) {
        while (true) {}
    }
    if (!((mMaxNormals != 0) ^ (mNormals == 0))) {
        while (true) {}
    }
    if (!((mMaxTexCoords != 0) ^ (mTexCoords == 0))) {
        while (true) {}
    }
    if (!((mMaxColors != 0) ^ (mColors == 0))) {
        while (true) {}
    }
}

f32 TFHNodeObjectPolygon::CalcRadius() {
    f32 radius = 0.0f;
    for (u32 i = 0; i < mPosCount; i++) {
        f32 len = PSVECMag((Vec*)&mPositions[i]);
        if (radius < len) {
            radius = len;
        }
    }
    return radius;
}

void TFHNodeObjectPolygon::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeObjectPolygon);
    TFHSubstNodeObjectPolygon::CalcSize(heap, this);
}

void* TFHNodeObjectPolygon::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeObjectPolygon* inst = new (heap) TFHSubstNodeObjectPolygon(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeObjectPolygon();
        inst = 0;
    }
    return inst;
}

void TFHNodeObjectPolygon::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    u16 posCount;
    u16 nrmCount;
    u16 texCoordCount;
    u16 colorCount;
    u16 groupCount;
    u16 primCount;
    u8 refCountA;
    u8 refCountB;
    u8 morphCount;
    stream->Seek(1, 0);
    stream->Read(&refCountA, 1);
    stream->Read(&refCountB, 1);
    stream->Read(&morphCount, 1);
    stream->Read(&posCount, 2);
    stream->Read(&nrmCount, 2);
    stream->Read(&texCoordCount, 2);
    stream->Read(&colorCount, 2);
    stream->Read(&groupCount, 2);
    stream->Read(&primCount, 2);
    stream->Seek(5, 0);
    if (refCountA != 0) {
        size[0] += (refCountA * sizeof(TFHReference) + 3) & ~3;
        for (u32 i = 0; i < refCountA; i++) {
            TFHReference::CalcSize(size, stream);
        }
    }
    if (refCountB != 0) {
        size[0] += (refCountB * sizeof(TFHReference) + 3) & ~3;
        for (u32 i = 0; i < refCountB; i++) {
            TFHReference::CalcSize(size, stream);
        }
    }
    if (posCount != 0) {
        size[1] += (posCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        stream->Seek(posCount * sizeof(TFHVec3), 0);
    }
    if (nrmCount != 0) {
        size[1] += (nrmCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        stream->Seek(nrmCount * sizeof(TFHVec3), 0);
    }
    if (texCoordCount != 0) {
        size[1] += (texCoordCount * sizeof(Vec2) + 0x1F) & ~0x1F;
        stream->Seek(texCoordCount * sizeof(Vec2), 0);
    }
    if (colorCount != 0) {
        size[1] += (colorCount * sizeof(TFHColor) + 0x1F) & ~0x1F;
        stream->Seek(colorCount * sizeof(TFHColor), 0);
    }
    if (morphCount != 0) {
        size[0] += (morphCount * sizeof(TFHMorph) + 3) & ~3;
        stream->Seek(morphCount * 4, 0);
        for (u32 i = 0; i < morphCount; i++) {
            size[0] += (posCount * sizeof(TFHVec3) + 3) & ~3;
            size[0] += (nrmCount * sizeof(TFHVec3) + 3) & ~3;
            stream->Seek((posCount + nrmCount) * sizeof(TFHVec3), 0);
        }
    }
    if (groupCount != 0) {
        size[0] += (groupCount * sizeof(TFHPolyGroup) + 3) & ~3;
        u32 skip = 0;
        for (u32 i = 0; i < groupCount; i++) {
            u8 count;
            stream->Read(&count, 1);
            size[0] += (count * sizeof(TFHPolyGroupEntry) + 3) & ~3;
            skip += count * 5;
        }
        stream->Seek(skip, 0);
    }
    if (primCount != 0) {
        size[0] += (primCount * sizeof(TFHPrimitive) + 3) & ~3;
        for (u32 i = 0; i < primCount; i++) {
            TFHPrimitive::CalcSize(size, stream);
        }
    }
    size[0] += (primCount * sizeof(TFHVtxDescEntry) + 3) & ~3;
}
