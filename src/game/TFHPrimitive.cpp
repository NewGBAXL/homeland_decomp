// main.dol 0x80042090-0x80042580: TFHPrimitive, one display list of a
// polygon mesh: its vertex attribute counts, the matrix indices it uses
// and the display list itself (in the second heap, flushed from the data
// cache), and the GX vertex descriptor it needs.
#include "game/main/TFHNode.h"

extern "C" void DCStoreRange(void* addr, u32 size);

TFHPrimitive::~TFHPrimitive() {}

void TFHPrimitive::Load(DataStream* stream, u32* heap) {
    stream->Read(&mMaterial, 1);
    stream->Read(&mHasNormals, 1);
    stream->Read(&mTexCoordCount, 1);
    stream->Read(&mColorCount, 1);
    stream->Read(&mMtxCount, 1);
    stream->Read(&mDListSize, 4);
    stream->Read(&mCopyDList, 1);
    if (mMtxCount != 0) {
        mMtxIds = (u16*)heap[0];
        heap[0] += (mMtxCount * 2 + 3) & ~3;
        for (u8 i = 0; i < mMtxCount; i++) {
            stream->Read(&mMtxIds[i], 2);
        }
    }
    mDList = (void*)heap[1];
    heap[1] += mDListSize;
    stream->Read(mDList, mDListSize);
    DCStoreRange(mDList, mDListSize);
}

u32 TFHPrimitive::GetVtxDesc(GXVtxDescList* list, u32 size, TFHNodeObjectPolygon* mesh) {
    GXVtxDescList* desc = list;
    GXAttrType type = GX_INDEX16;
    if (mesh->mPosCount < 0x100) {
        type = GX_INDEX8;
    }
    desc->attr = GX_VA_POS;
    desc->type = type;
    desc++;
    if (mHasNormals) {
        type = GX_INDEX16;
        if (mesh->mNrmCount < 0x100) {
            type = GX_INDEX8;
        }
        desc->attr = GX_VA_NRM;
        desc->type = type;
        desc++;
    }
    type = GX_INDEX16;
    if (mesh->mTexCoordCount < 0x100) {
        type = GX_INDEX8;
    }
    for (u8 i = 0; i < mTexCoordCount; i++) {
        desc->attr = (GXAttr)(GX_VA_TEX0 + i);
        desc->type = type;
        desc++;
    }
    type = GX_INDEX16;
    if (mesh->mColorCount < 0x100) {
        type = GX_INDEX8;
    }
    for (u8 i = 0; i < mColorCount; i++) {
        desc->attr = (GXAttr)(GX_VA_CLR0 + i);
        desc->type = type;
        desc++;
    }
    if (mMtxCount) {
        desc->attr = GX_VA_PNMTXIDX;
        desc->type = GX_DIRECT;
        desc++;
    }
    desc->attr = GX_VA_NULL;
    desc->type = GX_NONE;
    desc++;
    u32 used = (u32)desc - (u32)list;
    if (used > size) {
        while (true) {}
    }
    return used;
}

void TFHPrimitive::CalcSize(u32* size, DataStream* stream) {
    u32 dlSize;
    u8 mtxCount;
    stream->Seek(4, 0);
    stream->Read(&mtxCount, 1);
    stream->Read(&dlSize, 4);
    stream->Seek(1, 0);
    if (mtxCount != 0) {
        size[0] += (mtxCount * 2 + 3) & ~3;
        stream->Seek(mtxCount * 2, 0);
    }
    if (dlSize & 0x1F) {
        while (true) {}
    }
    size[1] += dlSize;
    stream->Seek(dlSize, 0);
}
