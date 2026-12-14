// main.dol 0x8004ADE4-0x8004B0CC: TFHSubstPrimitive, the instance of one
// primitive (display list) of a polygon mesh. Its destructor, and so its
// vtable, are in TFHSubstNodeObjectPolygon.cpp.
#include "game/main/TFHSubstNode.h"

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
void DCStoreRangeNoSync(void* addr, u32 size);
void GXCallDisplayList(void* list, u32 size);
}

TFHSubstPrimitive::TFHSubstPrimitive(TFHPrimitive* prim, u32* heap) : mPrim(prim), mDList(0) {
    if (mPrim->mCopyDList) {
        mDList = (void*)heap[1];
        heap[1] += (mPrim->mDListSize + 0x1F) & ~0x1F;
        memcpy(mDList, mPrim->mDList, mPrim->mDListSize);
        DCStoreRangeNoSync(mDList, mPrim->mDListSize);
    }
}

bool TFHSubstPrimitive::IsInPass(int pass, TFHSubstNodeObjectPolygon* mesh) {
    if (mesh->mOwner->m15) {
        if (pass == 2) {
            return true;
        }
    } else {
        TFHSubstNodeMaterial* material = mesh->mMaterials[mPrim->mMaterial];
        if (material != 0 && pass == material->GetPass()) {
            return true;
        }
    }
    return false;
}

void TFHSubstPrimitive::Draw(TFHSubstNodeObjectPolygon* mesh) {
    TFHSubstNodeMaterial* material = mesh->mMaterials[mPrim->mMaterial];
    if (material != 0) {
        material->Apply();
    }
    if (mPrim->mMtxCount != 0) {
        u32 slot = 0;
        for (u32 i = 0; i < mPrim->mMtxCount; i++, slot += 3) {
            mesh->LoadGroupMtx(slot, mPrim->mMtxIds[i]);
        }
    }
    if (mDList != 0) {
        GXCallDisplayList(mDList, mPrim->mDListSize);
    } else {
        GXCallDisplayList(mPrim->mDList, mPrim->mDListSize);
    }
}

void TFHSubstPrimitive::CalcSize(u32* size, TFHPrimitive* prim) {
    if (prim->mCopyDList) {
        size[1] += (prim->mDListSize + 0x1F) & ~0x1F;
    }
}
