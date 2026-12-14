// main.dol 0x80045260-0x80046844: TFHSubstNodeMaterialStandard, the
// substance of a standard material: texture slots blended in TEV stages
// over the lit material color, then an environment map and a specular
// light (from the nearby point lights), with animatable texture and color
// state.
#include "game/main/TFHSubstNodeReady.h"

extern "C" {
void GXSetNumChans(u8 n);
void GXSetChanCtrl(u32 chan, u8 enable, u32 ambSrc, u32 matSrc, u32 lightMask, u32 diffFn, u32 attnFn);
void GXSetChanMatColor(u32 chan, TFHColor color);
void GXSetChanAmbColor(u32 chan, TFHColor color);
void GXSetTevColor(u32 reg, TFHColor color);
void GXSetTevOrder(u32 stage, u32 coord, u32 map, u32 color);
void GXSetTevColorOp(u32 stage, u32 op, u32 bias, u32 scale, u8 clamp, u32 out);
void GXSetTevAlphaOp(u32 stage, u32 op, u32 bias, u32 scale, u8 clamp, u32 out);
void GXSetTevColorIn(u32 stage, u32 a, u32 b, u32 c, u32 d);
void GXSetTevAlphaIn(u32 stage, u32 a, u32 b, u32 c, u32 d);
}

// The renderer (unk_80036870).
struct TFHDrawMtx {
    /* 0x00 */ Mtx mModel;
    /* 0x30 */ Mtx m30;
    /* 0x60 */ Mtx mNormal;
};
struct TFHDrawEntry {
    /* 0x0 */ TFHDrawMtx* m0;
    /* 0x4 */ TFHSubstNodeTransform* mTransform;
    /* 0x8 */ TFHSubstNodeObjectPolygon* mMesh;
    /* 0xC */ u32 mC;
};
extern "C" {
void fn_80037C14(TFHSubstNode* node, int arg);
u32 fn_8003880C(u8 mask);
u32 fn_800388C8(u8 mask, Vec* pos, f32 range);
Color* fn_80038784(u8 mask);
extern const int lbl_800F4E50[]; // TEV mode of each texture blend mode
extern TFHDrawEntry lbl_8046AAC0[];
extern u32 lbl_804D81FC;
extern u32 lbl_804D8200;
}
extern TFHSubstNodeMaterial* gTFHMaterial;

static TFHColor sSpecularAmbient = {0, 0, 0, 0};

static inline const TFHColor& GXColorOf(const Color& c) {
    return *(const TFHColor*)&c;
}

TFHSubstNodeMaterialStandard::TFHSubstNodeMaterialStandard(TFHNodeMaterialStandard* node, u32* heap,
                                                           TFHModelSubstance* owner)
    : TFHSubstNodeMaterial(node, heap, owner), mBlock(0), mSlots(0), mLayerA(0), mTexB(0), mLayerC(0) {
    mType = mNode->mType;
    mDiffuse = GetNode()->mDiffuse;
    u32 offA;
    u32 offB;
    u32 offC;
    u32 size = GetNode()->mSlotCount * sizeof(TFHExTexture);
    if (GetNode()->mLayerA != 0) {
        offA = size;
        size += sizeof(TFHExTexture);
    }
    if (GetNode()->mTexB != 0) {
        offB = size;
        size += sizeof(TFHTexBinding);
    }
    if (GetNode()->mLayerC != 0) {
        offC = size;
        size += sizeof(TFHExTexture);
    }
    if (size != 0) {
        mBlock = (u8*)heap[0];
        heap[0] += (size + 3) & ~3;
        if (GetNode()->mSlotCount != 0) {
            mSlots = (TFHExTexture*)mBlock;
            for (u32 i = 0; i < GetNode()->mSlotCount; i++) {
                mSlots[i].mTex = 0;
                mSlots[i].mImage = GetNode()->mSlots[i].mTex.m4;
                mSlots[i].mUV.mTiling = GetNode()->mSlots[i].mXform.mTiling;
                mSlots[i].mUV.mOffset = GetNode()->mSlots[i].mXform.mOffset;
                mSlots[i].mUV.mRotation = GetNode()->mSlots[i].mXform.mRotation;
            }
        }
        if (GetNode()->mLayerA != 0) {
            mLayerA = (TFHExTexture*)(mBlock + offA);
            mLayerA->mTex = 0;
            mLayerA->mImage = GetNode()->mLayerA->mTex.m4;
            mLayerA->mUV.mTiling = GetNode()->mLayerA->mXform.mTiling;
            mLayerA->mUV.mOffset = GetNode()->mLayerA->mXform.mOffset;
            mLayerA->mUV.mRotation = GetNode()->mLayerA->mXform.mRotation;
        }
        if (GetNode()->mTexB != 0) {
            mTexB = (TFHTexBinding*)(mBlock + offB);
            mTexB->mTex = 0;
            mTexB->mImage = GetNode()->mTexB->m4;
        }
        if (GetNode()->mLayerC != 0) {
            mLayerC = (TFHExTexture*)(mBlock + offC);
            mLayerC->mTex = 0;
            mLayerC->mImage = GetNode()->mLayerC->mTex.m4;
            mLayerC->mUV.mTiling = GetNode()->mLayerC->mXform.mTiling;
            mLayerC->mUV.mOffset = GetNode()->mLayerC->mXform.mOffset;
            mLayerC->mUV.mRotation = GetNode()->mLayerC->mXform.mRotation;
        }
    }
    SetReady();
}

TFHSubstNodeMaterialStandard::~TFHSubstNodeMaterialStandard() {}

TFHUVXform* TFHSubstNodeMaterialStandard::GetUV(int index) {
    if (!(index >= 0 && index <= 10)) {
        while (true) {}
    }
    switch (index) {
    case 8:
        return &mLayerA->mUV;
    case 9:
        break;
    case 10:
        return &mLayerC->mUV;
    }
    if (!((u32)index < GetNode()->mSlotCount)) {
        while (true) {}
    }
    return &mSlots[index].mUV;
}

const TFHUVXform* TFHSubstNodeMaterialStandard::GetUV(int index) const {
    if (!(index >= 0 && index <= 10)) {
        while (true) {}
    }
    switch (index) {
    case 8:
        return &mLayerA->mUV;
    case 9:
        break;
    case 10:
        return &mLayerC->mUV;
    }
    if (!((u32)index < GetNode()->mSlotCount)) {
        while (true) {}
    }
    return &mSlots[index].mUV;
}

void TFHSubstNodeMaterialStandard::SetTextureIndex(int index, u32 value) {
    if (!(index >= 0 && index <= 10)) {
        while (true) {}
    }
    TFHSubstNodeTexture* tex;
    u32* image;
    switch (index) {
    case 8:
        tex = mLayerA->mTex;
        image = &mLayerA->mImage;
        break;
    case 9:
        tex = mTexB->mTex;
        image = &mTexB->mImage;
        break;
    case 10:
        tex = mLayerC->mTex;
        image = &mLayerC->mImage;
        break;
    default: {
        u8 i = index;
        if (!(i < GetNode()->mSlotCount)) {
            while (true) {}
        }
        tex = mSlots[i].mTex;
        image = &mSlots[i].mImage;
        break;
    }
    }
    if (tex != 0 && value > tex->mNode->mImageCount) {
        value = tex->mNode->mImageCount;
    }
    *image = value;
}

void TFHSubstNodeMaterialStandard::Vfunc2C(u32 value) {
    if (GetNode()->mSlotCount >= 1) {
        SetTextureIndex(0, value);
    }
}

void TFHSubstNodeMaterialStandard::Vfunc30(u32 value) {
    if (mLayerA != 0) {
        if (mLayerA->mTex == 0) {
            while (true) {}
        }
        SetTextureIndex(8, value);
    }
    if (mTexB != 0) {
        if (mTexB->mTex == 0) {
            while (true) {}
        }
        SetTextureIndex(9, value);
    }
    if (mLayerC != 0) {
        if (mLayerC->mTex == 0) {
            while (true) {}
        }
        SetTextureIndex(10, value);
    }
    for (u8 i = 0; i < GetNode()->mSlotCount; i++) {
        if (mSlots[i].mTex == 0) {
            while (true) {}
        }
        SetTextureIndex(i, value);
    }
}

void TFHSubstNodeMaterialStandard::GetTextureTiling(int index, Vec2& out) {
    if (index < 0 || index > 10) {
        return;
    }
    const TFHUVXform* uv = ((const TFHSubstNodeMaterialStandard*)this)->GetUV(index);
    out.x = uv->mTiling.x;
    out.y = uv->mTiling.y;
}

void TFHSubstNodeMaterialStandard::SetTextureTiling(int index, const Vec2& value) {
    if (index < 0 || index > 10) {
        return;
    }
    GetUV(index)->mTiling = value;
}

void TFHSubstNodeMaterialStandard::GetTextureOffset(int index, Vec2& out) {
    if (index < 0 || index > 10) {
        return;
    }
    const TFHUVXform* uv = ((const TFHSubstNodeMaterialStandard*)this)->GetUV(index);
    out.x = uv->mOffset.x;
    out.y = uv->mOffset.y;
}

void TFHSubstNodeMaterialStandard::SetTextureOffset(int index, const Vec2& value) {
    if (index < 0 || index > 10) {
        return;
    }
    GetUV(index)->mOffset = value;
}

void TFHSubstNodeMaterialStandard::SetTextureRotation(int index, f32 value) {
    if (index < 0 || index > 10) {
        return;
    }
    GetUV(index)->mRotation = value;
}

void TFHSubstNodeMaterialStandard::SetColorA(int index, u8 value) {
    GetColor(index)->a = value;
}

void TFHSubstNodeMaterialStandard::SetColorR(int index, u8 value) {
    GetColor(index)->r = value;
}

void TFHSubstNodeMaterialStandard::SetColorG(int index, u8 value) {
    GetColor(index)->g = value;
}

void TFHSubstNodeMaterialStandard::SetColorB(int index, u8 value) {
    GetColor(index)->b = value;
}

Color* TFHSubstNodeMaterialStandard::GetColor(int index) {
    if (!(index >= 0 && index <= 0)) {
        while (true) {}
    }
    switch (index) {
    case 0:
        return &mDiffuse;
    }
    return 0;
}

bool TFHSubstNodeMaterialStandard::IsDrawable() {
    if (gTFHMaterial == this && !mEnvMap) {
        if (!GetNode()->mHasTexB || mTexB->mTex == 0) {
            return false;
        }
    }
    return true;
}

void TFHSubstNodeMaterialStandard::SetupTev(TFHTevState* state) {
    u8 lights;
    u32 stage = 0;
    u32 texgen = 0;
    u32 prev = 2;
    GXSetTevColor(1, GXColorOf(GetNode()->mTevColor));
    u32 matSrc;
    if (GetNode()->mVertexColor) {
        matSrc = 1;
    } else {
        matSrc = 0;
        GXSetChanMatColor(4, GXColorOf(mDiffuse));
    }
    lights = mOwner->mLightMask;
    Color* amb;
    if (m18 < GetNode()->mAmbCount) {
        amb = &GetNode()->mAmbColors[m18];
    } else {
        amb = GetNode()->mAmbColors;
    }
    Color* scene = fn_80038784(lights);
    Color ambient;
    ambient.r = scene->r * amb->r / 255;
    ambient.g = scene->g * amb->g / 255;
    ambient.b = scene->b * amb->b / 255;
    ambient.a = scene->a * amb->a / 255;
    GXSetNumChans(1);
    u32 mask = 0;
    if (GetNode()->mLit) {
        mask = fn_8003880C(lights);
    }
    if (GetNode()->mLit) {
        GXSetChanAmbColor(4, GXColorOf(ambient));
        GXSetChanCtrl(4, 1, 0, matSrc, mask, 2, 1);
    } else {
        GXSetChanCtrl(4, 0, 0, matSrc, 0, 2, 2);
    }
    for (u32 i = 0; i < GetNode()->mSlotCount; i++) {
        TFHExTexture* slot = &mSlots[i];
        if (slot->mTex != 0) {
            slot->mTex->Load(texgen, slot->mImage, m18);
            SetUVTexGen(texgen, GetNode()->mSlots[i].mXform.mTexCoord, &mSlots[i].mUV);
            GXSetTevOrder(stage, texgen, texgen, 0xFF);
            SetTevStage(stage, lbl_800F4E50[GetNode()->mSlots[i].mBlend], prev, 8, 0);
            prev = 0;
            texgen++;
            stage++;
        }
    }
    GXSetTevOrder(stage, 0xFF, 0xFF, 4);
    SetTevStage(stage, 0, prev, 10, 0);
    stage++;
    if (GetNode()->mHasTexB && mTexB->mTex != 0) {
        mTexB->mTex->Load(texgen, mTexB->mImage, m18);
        if (!(lbl_804D8200 < lbl_804D81FC)) {
            while (true) {}
        }
        SetEnvTexGen(texgen, lbl_8046AAC0[lbl_804D8200].m0->mNormal);
        static const TFHColor sEnvBase = {0xFF, 0xFF, 0xFF, 0x00};
        TFHColor env = sEnvBase;
        env.a = GetNode()->mHasTexB;
        GXSetTevColor(2, env);
        GXSetTevOrder(stage, texgen, texgen, 0xFF);
        GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
        GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
        GXSetTevColorIn(stage, 15, 8, 5, 0);
        GXSetTevAlphaIn(stage, 7, 7, 7, 0);
        texgen++;
        stage++;
    }
    if (GetNode()->mSpecular.r != 0 || GetNode()->mSpecular.g != 0 || GetNode()->mSpecular.b != 0 ||
        (mLayerA != 0 && mLayerA->mTex != 0)) {
        if (!(lbl_804D8200 < lbl_804D81FC)) {
            while (true) {}
        }
        MtxPtr m = lbl_8046AAC0[lbl_804D8200].m0->mModel;
        Vec pos;
        pos.x = m[0][3];
        pos.y = m[1][3];
        pos.z = m[2][3];
        u32 specMask = fn_800388C8(lights, &pos, GetNode()->mSpecRange);
        if (specMask != 0) {
            GXSetNumChans(2);
            GXSetChanAmbColor(5, sSpecularAmbient);
            GXSetChanCtrl(5, 1, 0, 0, specMask, 0, 0);
            if (mLayerA != 0 && mLayerA->mTex != 0) {
                static const TFHColor sWhite = {0xFF, 0xFF, 0xFF, 0xFF};
                GXSetChanMatColor(5, sWhite);
                mLayerA->mTex->Load(texgen, mLayerA->mImage, m18);
                SetUVTexGen(texgen, GetNode()->mLayerA->mXform.mTexCoord, &mLayerA->mUV);
                GXSetTevOrder(stage, texgen, texgen, 5);
                GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
                GXSetTevColorIn(stage, 15, 10, 8, 0);
                GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
                GXSetTevAlphaIn(stage, 7, 5, 4, 0);
                texgen++;
                stage++;
            } else {
                GXSetChanMatColor(5, GXColorOf(GetNode()->mSpecular));
                GXSetTevOrder(stage, 0xFF, 0xFF, 5);
                GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
                GXSetTevColorIn(stage, 15, 10, 12, 0);
                GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
                GXSetTevAlphaIn(stage, 7, 5, 6, 0);
                stage++;
            }
        }
    }
    state->mTexGen = texgen;
    state->mStage = stage;
}

void TFHSubstNodeMaterialStandard::Vfunc14(TFHModelSubstance* model) {
    for (u32 i = 0; i < GetNode()->mSlotCount; i++) {
        if (GetNode()->mSlots[i].mTex.mRef->IsLocal()) {
            mSlots[i].mTex = (TFHSubstNodeTexture*)model->GetNode(GetNode()->mSlots[i].mTex.mRef->mIndex);
        }
    }
    if (mLayerA != 0) {
        TFHReference* ref = GetNode()->mLayerA->mTex.mRef;
        if (ref->IsLocal()) {
            mLayerA->mTex = (TFHSubstNodeTexture*)model->GetNode(ref->mIndex);
        }
    }
    if (mTexB != 0) {
        TFHReference* ref = GetNode()->mTexB->mRef;
        if (ref->IsLocal()) {
            mTexB->mTex = (TFHSubstNodeTexture*)model->GetNode(ref->mIndex);
        }
    }
    if (mLayerC != 0) {
        TFHReference* ref = GetNode()->mLayerC->mTex.mRef;
        if (ref->IsLocal()) {
            mLayerC->mTex = (TFHSubstNodeTexture*)model->GetNode(ref->mIndex);
        }
    }
}

static inline bool LinkMatches(const TFHReference* ref, u32 id, const TFHSubstLink* link) {
    return ref->mId == id && (link->mIndex == 0xFFFFFFFF || ref->mIndex == link->mIndex);
}

void TFHSubstNodeMaterialStandard::Vfunc18(TFHSubstLink* link) {
    u32 id = link->mId;
    for (u32 i = 0; i < GetNode()->mSlotCount; i++) {
        TFHReference* ref = GetNode()->mSlots[i].mTex.mRef;
        TFHExTexture* slot = &mSlots[i];
        if (LinkMatches(ref, id, link)) {
            slot->mTex = (TFHSubstNodeTexture*)link->mTarget;
        }
    }
    if (mLayerA != 0) {
        if (TFHLinkMatches(*GetNode()->mLayerA->mTex.mRef, link)) {
            mLayerA->mTex = (TFHSubstNodeTexture*)link->mTarget;
        }
    }
    if (mTexB != 0) {
        if (TFHLinkMatches(*GetNode()->mTexB->mRef, link)) {
            mTexB->mTex = (TFHSubstNodeTexture*)link->mTarget;
        }
    }
    if (mLayerC != 0) {
        if (TFHLinkMatches(*GetNode()->mLayerC->mTex.mRef, link)) {
            mLayerC->mTex = (TFHSubstNodeTexture*)link->mTarget;
        }
    }
}

void TFHSubstNodeMaterialStandard::Vfunc1C(TFHModelSubstance* model, u32 id) {
    for (u32 i = 0; i < GetNode()->mSlotCount; i++) {
        TFHSubstNode* target = GetNode()->mSlots[i].mTex.mRef->Resolve(model, id);
        if (target != 0) {
            mSlots[i].mTex = (TFHSubstNodeTexture*)target;
        }
    }
    if (mLayerA != 0) {
        TFHSubstNode* target = GetNode()->mLayerA->mTex.mRef->Resolve(model, id);
        if (target != 0) {
            mLayerA->mTex = (TFHSubstNodeTexture*)target;
        }
    }
    if (mTexB != 0) {
        TFHSubstNode* target = GetNode()->mTexB->mRef->Resolve(model, id);
        if (target != 0) {
            mTexB->mTex = (TFHSubstNodeTexture*)target;
        }
    }
    if (mLayerC != 0) {
        TFHSubstNode* target = GetNode()->mLayerC->mTex.mRef->Resolve(model, id);
        if (target != 0) {
            mLayerC->mTex = (TFHSubstNodeTexture*)target;
        }
    }
}

void TFHSubstNodeMaterialStandard::Update() {}

void TFHSubstNodeMaterialStandard::Vfunc24() {
    if (mLayerC != 0 && mLayerC->mTex != 0) {
        fn_80037C14(mLayerC->mTex, 0);
    }
    if (mTexB != 0 && mTexB->mTex != 0) {
        fn_80037C14(mTexB->mTex, 0);
    }
    if (mLayerA != 0 && mLayerA->mTex != 0) {
        fn_80037C14(mLayerA->mTex, 0);
    }
    for (int i = GetNode()->mSlotCount - 1; i >= 0; i--) {
        if (mSlots[i].mTex != 0) {
            fn_80037C14(mSlots[i].mTex, 0);
        }
    }
}

void TFHSubstNodeMaterialStandard::CalcSize(u32* size, TFHNodeMaterialStandard* node) {
    u32 n = node->mSlotCount * sizeof(TFHExTexture);
    if (node->mLayerA != 0) {
        n += sizeof(TFHExTexture);
    }
    if (node->mTexB != 0) {
        n += sizeof(TFHTexBinding);
    }
    if (node->mLayerC != 0) {
        n += sizeof(TFHExTexture);
    }
    if (n != 0) {
        size[0] += (n + 3) & ~3;
    }
}
