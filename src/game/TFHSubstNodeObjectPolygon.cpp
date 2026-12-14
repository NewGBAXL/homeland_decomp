// main.dol 0x80048174-0x80049388: TFHSubstNodeObjectPolygon, the substance
// of a polygon mesh: binds its materials and joints, morphs its vertex
// arrays, builds the skinning matrices and draws its primitives.
#include "game/main/TFHSubstNodeReady.h"
#include "game/main/TFHSubstNodeUpdated.h"

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void* memcpy(void* dst, const void* src, unsigned long n);
void DCStoreRange(void* addr, u32 size);
void DCStoreRangeNoSync(void* addr, u32 size);
void PSMTXInvXpose(const Mtx src, Mtx xpose);
void GXSetCullMode(u32 mode);
void GXSetVtxAttrFmt(u32 fmt, u32 attr, u32 cnt, u32 type, u8 frac);
void GXSetArray(u32 attr, void* base, u8 stride);
void GXClearVtxDesc(void);
void GXSetVtxDescv(const GXVtxDescList* list);
void GXLoadPosMtxIndx(u16 index, u32 id);
void GXLoadNrmMtxImm(const Mtx m, u32 id);
}

// The renderer's draw list (unk_80036870).
extern "C" int fn_8003870C(TFHSubstNodeTransform* transform, TFHSubstNodeObjectPolygon* mesh);
extern "C" void fn_80037C14(TFHSubstNode* node, int arg);

TFHSubstNodeObjectPolygon::TFHSubstNodeObjectPolygon(TFHNodeObjectPolygon* node, u32* heap, TFHModelSubstance* owner)
    : TFHSubstNodeObject(owner), mNode(node), mMaterials(0), mJoints(0), mPrims(0), mMorphWeights(0), mPositions(0),
      mNormals(0), mGroupMtx(0) {
    mType = mNode->mType;
    if (mNode->mRefCountA != 0) {
        mMaterials = (TFHSubstNodeMaterial**)heap[0];
        heap[0] += (mNode->mRefCountA * 4 + 3) & ~3;
        memset(mMaterials, 0, mNode->mRefCountA * 4);
    }
    if (mNode->mRefCountB != 0) {
        mJoints = (TFHSubstNodeTransformJoint**)heap[0];
        heap[0] += (mNode->mRefCountB * 4 + 3) & ~3;
        memset(mJoints, 0, mNode->mRefCountB * 4);
    }
    if (mNode->mMorphCount != 0) {
        mMorphWeights = (f32*)heap[0];
        heap[0] += (mNode->mMorphCount * 4 + 3) & ~3;
        for (u32 i = 0; i < mNode->mMorphCount; i++) {
            mMorphWeights[i] = mNode->mMorphs[i].mWeight;
        }
    }
    if (mNode->m54) {
        mPositions = (TFHVec3*)heap[1];
        heap[1] += (mNode->mPosCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        if (mNode->mNrmCount != 0) {
            mNormals = (TFHVec3*)heap[1];
            heap[1] += (mNode->mNrmCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        }
        if (mMorphWeights == 0) {
            memcpy(mPositions, mNode->mPositions, mNode->mPosCount * sizeof(TFHVec3));
            DCStoreRangeNoSync(mPositions, mNode->mPosCount * sizeof(TFHVec3));
            if (mNode->mNrmCount != 0) {
                memcpy(mNormals, mNode->mNormals, mNode->mNrmCount * sizeof(TFHVec3));
                DCStoreRangeNoSync(mNormals, mNode->mNrmCount * sizeof(TFHVec3));
            }
        }
    }
    if (mNode->mGroupCount != 0) {
        mGroupMtx = (Mtx*)heap[1];
        heap[1] += (mNode->mGroupCount * (2 * sizeof(Mtx)) + 0x1F) & ~0x1F;
    }
    if (mNode->mPrimCount != 0) {
        mPrims = (TFHSubstPrimitive**)heap[0];
        heap[0] += (mNode->mPrimCount * 4 + 3) & ~3;
        for (u32 i = 0; i < mNode->mPrimCount; i++) {
            mPrims[i] = new (heap) TFHSubstPrimitive(&mNode->mPrims[i], heap);
            if (mPrims[i]->mPrim == 0) {
                mPrims[i]->~TFHSubstPrimitive();
                mPrims[i] = 0;
            }
            if (mPrims[i] == 0) {
                return;
            }
        }
    }
    SetReady();
}

TFHSubstPrimitive::~TFHSubstPrimitive() {}

TFHSubstNodeObjectPolygon::~TFHSubstNodeObjectPolygon() {
    if (mPrims != 0) {
        for (u32 i = 0; i < mNode->mPrimCount; i++) {
            if (mPrims[i] != 0) {
                mPrims[i]->~TFHSubstPrimitive();
            }
        }
    }
}

bool TFHSubstNodeObjectPolygon::IsInPass(int pass) {
    if (mOwner->m15) {
        if (pass == 2) {
            return true;
        }
    } else {
        for (u32 i = 0; i < mNode->mRefCountA; i++) {
            if (pass == mMaterials[i]->GetPass()) {
                return true;
            }
        }
    }
    return false;
}

void TFHSubstNodeObjectPolygon::Draw(int pass) {
    GXSetCullMode(mNode->m34);
    TFHVec3* positions = mPositions != 0 ? mPositions : mNode->mPositions;
    TFHVec3* normals = mNormals != 0 ? mNormals : mNode->mNormals;
    GXSetVtxAttrFmt(0, GX_VA_POS, 1, 4, 0);
    GXSetArray(GX_VA_POS, positions, sizeof(TFHVec3));
    if (mNode->mMaxNormals) {
        GXSetVtxAttrFmt(0, GX_VA_NRM, 0, 4, 0);
        GXSetArray(GX_VA_NRM, normals, sizeof(TFHVec3));
    }
    for (u8 i = 0; i < mNode->mMaxTexCoords; i++) {
        GXSetVtxAttrFmt(0, GX_VA_TEX0 + i, 1, 4, 0);
        GXSetArray(GX_VA_TEX0 + i, mNode->mTexCoords, sizeof(Vec2));
    }
    for (u8 i = 0; i < mNode->mMaxColors; i++) {
        GXSetVtxAttrFmt(0, GX_VA_CLR0 + i, 1, 5, 0);
        GXSetArray(GX_VA_CLR0 + i, mNode->mColors, sizeof(TFHColor));
    }
    if (mNode->mGroupCount != 0) {
        for (u32 i = 0; i < mNode->mGroupCount; i++) {
            Mtx* mtx = &mGroupMtx[i * 2];
            TFHPolyGroup* group = &mNode->mGroups[i];
            register MtxPtr pos = mtx[0];
            MtxPtr nrm = mtx[1];
            TFHPolyGroupEntry* entry = group->mEntries;
            if (group->mCount > 1) {
                memset(pos, 0, sizeof(Mtx));
                for (u32 j = 0; j < group->mCount; j++, entry++) {
                    Mtx m;
                    PSMTXCopy(mJoints[entry->mJoint]->GetSkinMatrix(), m);
                    register f32 weight = entry->mWeight;
                    // pos += m * weight (m is at 8(r1)).
                    asm {
                        psq_l f0, 0x8(r1), 0, 0
                        ps_muls0 f2, f0, weight
                        psq_l f0, 0x10(r1), 0, 0
                        psq_st f2, 0x8(r1), 0, 0
                        ps_muls0 f2, f0, weight
                        psq_l f0, 0x18(r1), 0, 0
                        psq_st f2, 0x10(r1), 0, 0
                        ps_muls0 f2, f0, weight
                        psq_l f0, 0x20(r1), 0, 0
                        psq_st f2, 0x18(r1), 0, 0
                        ps_muls0 f2, f0, weight
                        psq_l f0, 0x28(r1), 0, 0
                        psq_st f2, 0x20(r1), 0, 0
                        ps_muls0 f2, f0, weight
                        psq_l f0, 0x30(r1), 0, 0
                        psq_st f2, 0x28(r1), 0, 0
                        ps_muls0 f2, f0, weight
                        psq_l f0, 0x8(r1), 0, 0
                        psq_st f2, 0x30(r1), 0, 0
                        psq_l f1, 0x0(pos), 0, 0
                        ps_add f2, f0, f1
                        psq_st f2, 0x0(pos), 0, 0
                        psq_l f0, 0x10(r1), 0, 0
                        psq_l f1, 0x8(pos), 0, 0
                        ps_add f2, f0, f1
                        psq_st f2, 0x8(pos), 0, 0
                        psq_l f0, 0x18(r1), 0, 0
                        psq_l f1, 0x10(pos), 0, 0
                        ps_add f2, f0, f1
                        psq_st f2, 0x10(pos), 0, 0
                        psq_l f0, 0x20(r1), 0, 0
                        psq_l f1, 0x18(pos), 0, 0
                        ps_add f2, f0, f1
                        psq_st f2, 0x18(pos), 0, 0
                        psq_l f0, 0x28(r1), 0, 0
                        psq_l f1, 0x20(pos), 0, 0
                        ps_add f2, f0, f1
                        psq_st f2, 0x20(pos), 0, 0
                        psq_l f0, 0x30(r1), 0, 0
                        psq_l f1, 0x28(pos), 0, 0
                        ps_add f2, f0, f1
                        psq_st f2, 0x28(pos), 0, 0
                    }
                }
            } else {
                PSMTXCopy(mJoints[entry->mJoint]->GetSkinMatrix(), pos);
            }
            PSMTXInvXpose(pos, nrm);
        }
        DCStoreRange(mGroupMtx, mNode->mGroupCount * (2 * sizeof(Mtx)));
        GXSetArray(GX_POS_MTX_ARRAY, mGroupMtx, 2 * sizeof(Mtx));
    }
    u8 desc = 0xFF;
    for (u32 i = 0; i < mNode->mPrimCount; i++) {
        if (mPrims[i]->IsInPass(pass, this)) {
            u8 index = mPrims[i]->mPrim->mVtxDescIndex;
            if (desc != index) {
                desc = index;
                GXClearVtxDesc();
                GXSetVtxDescv(mNode->mVtxDescs[index].mList);
            }
            mPrims[i]->Draw(this);
        }
    }
}

void TFHSubstNodeObjectPolygon::LoadGroupMtx(u32 slot, u16 group) {
    if (!(group < mNode->mGroupCount)) {
        while (true) {}
    }
    GXLoadPosMtxIndx(group, slot);
    GXLoadNrmMtxImm(mGroupMtx[group * 2 + 1], slot);
}

void TFHSubstNodeObjectPolygon::Update() {
    if (mMorphWeights != 0) {
        if (mPositions != 0) {
            memcpy(mPositions, mNode->mPositions, mNode->mPosCount * sizeof(TFHVec3));
            for (u32 i = 0; i < mNode->mMorphCount; i++) {
                f32 weight = mMorphWeights[i];
                if (0.0f != weight) {
                    u32 j;
                    TFHVec3* dst = mPositions;
                    TFHVec3* src = mNode->mMorphs[i].mPositions;
                    for (j = 0; j < mNode->mPosCount; j++, src++, dst++) {
                        dst->x += src->x * weight;
                        dst->y += src->y * weight;
                        dst->z += src->z * weight;
                    }
                }
            }
            DCStoreRangeNoSync(mPositions, mNode->mPosCount * sizeof(TFHVec3));
        }
        if (mNormals != 0) {
            memcpy(mNormals, mNode->mNormals, mNode->mNrmCount * sizeof(TFHVec3));
            for (u32 i = 0; i < mNode->mMorphCount; i++) {
                f32 weight = mMorphWeights[i];
                if (0.0f != weight) {
                    u32 j;
                    TFHVec3* dst = mNormals;
                    TFHVec3* src = mNode->mMorphs[i].mNormals;
                    for (j = 0; j < mNode->mNrmCount; j++, dst++, src++) {
                        dst->x += src->x * weight;
                        dst->y += src->y * weight;
                        dst->z += src->z * weight;
                        PSVECNormalize((Vec*)dst, (Vec*)dst);
                    }
                }
            }
            DCStoreRangeNoSync(mNormals, mNode->mNrmCount * sizeof(TFHVec3));
        }
    }
    SetUpdated();
}

void TFHSubstNodeObjectPolygon::Vfunc14(TFHModelSubstance* model) {
    for (u32 i = 0; i < mNode->mRefCountA; i++) {
        if (mNode->mRefsA[i].IsLocal()) {
            mMaterials[i] = (TFHSubstNodeMaterial*)model->GetNode(mNode->mRefsA[i].mIndex);
        }
    }
    for (u32 i = 0; i < mNode->mRefCountB; i++) {
        if (mNode->mRefsB[i].IsLocal()) {
            mJoints[i] = (TFHSubstNodeTransformJoint*)model->GetNode(mNode->mRefsB[i].mIndex);
        }
    }
}


void TFHSubstNodeObjectPolygon::Vfunc18(TFHSubstLink* link) {
    if (mMaterials != 0) {
        TFHBindLinks(mMaterials, mNode->mRefsA, mNode->mRefCountA, link->mId, link->mIndex, link->mTarget);
    }
    if (mJoints != 0) {
        TFHBindLinks(mJoints, mNode->mRefsB, mNode->mRefCountB, link->mId, link->mIndex, link->mTarget);
    }
}

void TFHSubstNodeObjectPolygon::Vfunc1C(TFHModelSubstance* model, u32 id) {
    if (mMaterials != 0) {
        TFHResolveRefs(mMaterials, mNode->mRefsA, mNode->mRefCountA, model, id);
    }
    if (mJoints != 0) {
        TFHResolveRefs(mJoints, mNode->mRefsB, mNode->mRefCountB, model, id);
    }
}

int TFHSubstNodeObjectPolygon::Submit(TFHSubstNodeTransform* transform) {
    return fn_8003870C(transform, this) < 0 ? -1 : 0;
}

void TFHSubstNodeObjectPolygon::Vfunc24() {
    for (int i = mNode->mRefCountA - 1; i >= 0; i--) {
        if (mMaterials[i] != 0) {
            fn_80037C14(mMaterials[i], 0);
        }
    }
}

void TFHSubstNodeObjectPolygon::CalcSize(u32* size, TFHNodeObjectPolygon* node) {
    if (node->mRefCountA != 0) {
        size[0] += (node->mRefCountA * 4 + 3) & ~3;
    }
    if (node->mRefCountB != 0) {
        size[0] += (node->mRefCountB * 4 + 3) & ~3;
    }
    if (node->mMorphCount != 0) {
        size[0] += (node->mMorphCount * 4 + 3) & ~3;
    }
    if (node->m54) {
        size[1] += (node->mPosCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        if (node->mNrmCount != 0) {
            size[1] += (node->mNrmCount * sizeof(TFHVec3) + 0x1F) & ~0x1F;
        }
    }
    if (node->mGroupCount != 0) {
        size[1] += (node->mGroupCount * (2 * sizeof(Mtx)) + 0x1F) & ~0x1F;
    }
    if (node->mPrimCount != 0) {
        size[0] += (node->mPrimCount * 4 + 3) & ~3;
        for (u32 i = 0; i < node->mPrimCount; i++) {
            size[0] += sizeof(TFHSubstPrimitive);
            TFHSubstPrimitive::CalcSize(size, &node->mPrims[i]);
        }
    }
}

u32 TFHSubstNodeObjectPolygon::GetId() {
    return mNode->mId;
}
