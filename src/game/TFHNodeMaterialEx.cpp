// main.dol 0x8003E6B8-0x8003F148: TFHNodeMaterialEx, an extended material
// node: three record arrays (the first with a word table each, the last
// with a texture reference each) carved from the load heap; and the factory
// of its TFHSubstNodeMaterialEx. The unit also holds the first (kept)
// copies of the TFHSubstNodeMaterial vtable, GetId and destructor.
#include "game/main/TFHSubstNode.h"

void TFHNodeMaterialEx::Load(DataStream* stream, u32* heap) {
    TFHNodeMaterial::Load(stream, heap);
    stream->Read(&mCountA, 4);
    stream->Read(&mCountB, 4);
    stream->Read(&mTexCount, 4);
    stream->Read(&mTevColor0, 4);
    stream->Read(&mTevColor1, 4);
    mA = (TFHMatExA*)*heap;
    *heap += (mCountA * sizeof(TFHMatExA) + 3) & ~3;
    for (u32 i = 0; i < mCountA; i++) {
        TFHMatExA* a = &mA[i];
        stream->Read(&a->mLighting, 4);
        stream->Read(&a->mMatColor, 4);
        stream->Read(&a->mAmbCount, 4);
        stream->Read(&a->mSceneAmbient, 1);
        stream->Read(&a->mMatSrc, 4);
        stream->Read(&a->mAmbSrc, 4);
        stream->Read(&a->mRange, 4);
        a->mAmbColors = (Color*)*heap;
        *heap += (a->mAmbCount * 4 + 3) & ~3;
        for (u32 j = 0; j < a->mAmbCount; j++) {
            stream->Read(&a->mAmbColors[j], 4);
        }
    }
    mB = (TFHMatExB*)*heap;
    *heap += (mCountB * sizeof(TFHMatExB) + 3) & ~3;
    for (u32 i = 0; i < mCountB; i++) {
        TFHMatExB* b = &mB[i];
        stream->Read(&b->m00, 4);
        stream->Read(&b->m04, 4);
        stream->Read(&b->m08, 4);
        stream->Read(&b->m0C, 4);
        stream->Read(&b->m10, 4);
        stream->Read(&b->m14, 4);
        stream->Read(&b->m18, 4);
        stream->Read(&b->m1C, 1);
        stream->Read(&b->m20, 4);
        stream->Read(&b->m24, 4);
        stream->Read(&b->m28, 4);
        stream->Read(&b->m2C, 4);
        stream->Read(&b->m30, 4);
        stream->Read(&b->m34, 4);
        stream->Read(&b->m38, 4);
        stream->Read(&b->m3C, 4);
        stream->Read(&b->m40, 1);
        stream->Read(&b->m44, 4);
        stream->Read(&b->m48, 4);
        stream->Read(&b->m4C, 4);
    }
    mTexs = (TFHMatExTex*)*heap;
    *heap += (mTexCount * sizeof(TFHMatExTex) + 3) & ~3;
    for (u32 i = 0; i < mTexCount; i++) {
        TFHMatExTex* tex = &mTexs[i];
        tex->mRef = new (heap) TFHReference;
        tex->mRef->Load(stream, heap);
        stream->Read(&tex->mImage, 4);
        stream->Read(&tex->mTexGen, 4);
        stream->Read(&tex->mTiling, 8);
        stream->Read(&tex->mOffset, 8);
        stream->Read(&tex->mRotation, 4);
    }
    if (mCountA == 0 && mTexCount == 0) {
        while (true) {}
    }
}

void TFHNodeMaterialEx::CalcSize(u32* size, DataStream* stream) {
    TFHNodeMaterial::CalcSize(size, stream);
    u32 countA;
    stream->Read(&countA, 4);
    u32 countB;
    stream->Read(&countB, 4);
    u32 texCount;
    stream->Read(&texCount, 4);
    stream->Seek(8, 0);
    *size += (countA * sizeof(TFHMatExA) + 3) & ~3;
    for (u32 i = 0; i < countA; i++) {
        stream->Seek(8, 0);
        u32 wordCount;
        stream->Read(&wordCount, 4);
        stream->Seek(0xD, 0);
        *size += (wordCount * 4 + 3) & ~3;
        stream->Seek(wordCount * 4, 0);
    }
    *size += (countB * sizeof(TFHMatExB) + 3) & ~3;
    stream->Seek(countB * 0x4A, 0);
    *size += (texCount * sizeof(TFHMatExTex) + 3) & ~3;
    for (u32 i = 0; i < texCount; i++) {
        *size += sizeof(TFHReference);
        TFHReference::CalcSize(size, stream);
        stream->Seek(0x1C, 0);
    }
}

void TFHNodeMaterialEx::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeMaterialEx);
    TFHSubstNodeMaterialEx::CalcSize(heap, this);
}

void* TFHNodeMaterialEx::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeMaterialEx* inst = new (heap) TFHSubstNodeMaterialEx(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeMaterialEx();
        inst = 0;
    }
    return inst;
}
