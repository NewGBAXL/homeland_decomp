// main.dol 0x8003DC40-0x8003E6B8: TFHNodeMaterialStandard, a material node
// with a word table and up to mSlotCount texture slots plus three optional
// texture layers, all carved from the load heap; and the factory of its
// TFHSubstNodeMaterialStandard.
#include "game/main/TFHSubstNode.h"

static void LoadTexRef(DataStream* stream, u32* heap, TFHReference** ref, u32* value);
static void LoadTexXform(DataStream* stream, u32* heap, TFHTexXform* xform);
static void SkipTexRef(u32* size, DataStream* stream);
static void SkipTexXform(u32* size, DataStream* stream);

TFHNodeMaterialStandard::TFHNodeMaterialStandard()
    : mAmbColors(0), mBlock(0), mSlots(0), mLayerA(0), mTexB(0), mLayerC(0) {}

TFHNodeMaterialStandard::~TFHNodeMaterialStandard() {
    if (mBlock != 0) {
        if (mSlots != 0) {
            for (u32 i = 0; i < mSlotCount; i++) {
                mSlots[i].mTex.mRef->~TFHReference();
            }
        }
        if (mLayerA != 0) {
            mLayerA->mTex.mRef->~TFHReference();
        }
        if (mTexB != 0) {
            mTexB->mRef->~TFHReference();
        }
        if (mLayerC != 0) {
            mLayerC->mTex.mRef->~TFHReference();
        }
    }
}

void TFHNodeMaterialStandard::Load(DataStream* stream, u32* heap) {
    TFHNodeMaterial::Load(stream, heap);
    stream->Read(&mTevColor, 4);
    stream->Read(&mDiffuse, 4);
    stream->Read(&mSpecular, 4);
    stream->Read(&mSpecRange, 4);
    stream->Read(&mHasTexB, 1);
    stream->Read(&mAmbCount, 4);
    stream->Read(&mSlotCount, 1);
    stream->Read(&mHasLayerA, 1);
    stream->Read(&mHasLayerC, 1);
    stream->Read(&mLit, 1);
    stream->Read(&mVertexColor, 1);
    mAmbColors = (Color*)*heap;
    *heap += (mAmbCount * 4 + 3) & ~3;
    stream->Read(mAmbColors, mAmbCount * 4);
    u32 offA;
    u32 offB;
    u32 offC;
    u32 size = mSlotCount * sizeof(TFHTexSlot);
    if (mHasLayerA) {
        offA = size;
        size += sizeof(TFHTexLayer);
    }
    if (mHasTexB) {
        offB = size;
        size += sizeof(TFHTexRef);
    }
    if (mHasLayerC) {
        offC = size;
        size += sizeof(TFHTexLayer);
    }
    if (size != 0) {
        mBlock = (u8*)*heap;
        *heap += (size + 3) & ~3;
        if (mSlotCount != 0) {
            mSlots = (TFHTexSlot*)mBlock;
            for (u8 i = 0; i < mSlotCount; i++) {
                LoadTexRef(stream, heap, &mSlots[i].mTex.mRef, &mSlots[i].mTex.m4);
                stream->Read(&mSlots[i].mBlend, 4);
                LoadTexXform(stream, heap, &mSlots[i].mXform);
            }
        }
        if (mHasLayerA) {
            mLayerA = (TFHTexLayer*)(mBlock + offA);
            LoadTexRef(stream, heap, &mLayerA->mTex.mRef, &mLayerA->mTex.m4);
            LoadTexXform(stream, heap, &mLayerA->mXform);
        }
        if (mHasTexB) {
            mTexB = (TFHTexRef*)(mBlock + offB);
            LoadTexRef(stream, heap, &mTexB->mRef, &mTexB->m4);
        }
        if (mHasLayerC) {
            mLayerC = (TFHTexLayer*)(mBlock + offC);
            LoadTexRef(stream, heap, &mLayerC->mTex.mRef, &mLayerC->mTex.m4);
            LoadTexXform(stream, heap, &mLayerC->mXform);
        }
    }
}

void TFHNodeMaterialStandard::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeMaterialStandard);
    TFHSubstNodeMaterialStandard::CalcSize(heap, this);
}

void* TFHNodeMaterialStandard::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeMaterialStandard* inst = new (heap) TFHSubstNodeMaterialStandard(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeMaterialStandard();
        inst = 0;
    }
    return inst;
}

void TFHNodeMaterialStandard::CalcSize(u32* size, DataStream* stream) {
    TFHNodeMaterial::CalcSize(size, stream);
    stream->Seek(0x10, 0);
    u8 hasTexB;
    stream->Read(&hasTexB, 1);
    u32 wordCount;
    stream->Read(&wordCount, 4);
    u8 slotCount;
    stream->Read(&slotCount, 1);
    s8 hasLayerA;
    stream->Read(&hasLayerA, 1);
    s8 hasLayerC;
    stream->Read(&hasLayerC, 1);
    stream->Seek(2, 0);
    u32 wordBytes = wordCount * 4;
    *size += (wordBytes + 3) & ~3;
    stream->Seek(wordBytes, 0);
    u32 blockSize = slotCount * sizeof(TFHTexSlot);
    if (hasLayerA) {
        blockSize += sizeof(TFHTexLayer);
    }
    if (hasTexB) {
        blockSize += sizeof(TFHTexRef);
    }
    if (hasLayerC) {
        blockSize += sizeof(TFHTexLayer);
    }
    if (blockSize != 0) {
        *size += (blockSize + 3) & ~3;
        for (u8 i = 0; i < slotCount; i++) {
            SkipTexRef(size, stream);
            stream->Seek(4, 0);
            SkipTexXform(size, stream);
        }
        if (hasLayerA) {
            SkipTexRef(size, stream);
            SkipTexXform(size, stream);
        }
        if (hasTexB) {
            SkipTexRef(size, stream);
        }
        if (hasLayerC) {
            SkipTexRef(size, stream);
            SkipTexXform(size, stream);
        }
    }
}

static void LoadTexRef(DataStream* stream, u32* heap, TFHReference** ref, u32* value) {
    *ref = new (heap) TFHReference;
    (*ref)->Load(stream, heap);
    stream->Read(value, 4);
}

static void LoadTexXform(DataStream* stream, u32* heap, TFHTexXform* xform) {
    stream->Read(&xform->mTexCoord, 1);
    stream->Read(&xform->mTiling, 8);
    stream->Read(&xform->mOffset, 8);
    stream->Read(&xform->mRotation, 4);
}

static void SkipTexRef(u32* size, DataStream* stream) {
    *size += sizeof(TFHReference);
    TFHReference::CalcSize(size, stream);
    stream->Seek(4, 0);
}

static void SkipTexXform(u32* size, DataStream* stream) {
    stream->Seek(0x15, 0);
}
