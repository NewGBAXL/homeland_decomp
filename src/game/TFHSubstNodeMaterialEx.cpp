// main.dol 0x80046844-0x8004761C: TFHSubstNodeMaterialEx, the substance of
// an extended material: lighting channels, textures and TEV stages set up
// directly from the node's GX records, with animatable texture and color
// state.
#include "game/main/TFHSubstNodeReady.h"

extern "C" {
void GXSetNumChans(u8 n);
void GXSetChanCtrl(u32 chan, u8 enable, u32 ambSrc, u32 matSrc, u32 lightMask, u32 diffFn, u32 attnFn);
void GXSetChanMatColor(u32 chan, Color color);
void GXSetChanAmbColor(u32 chan, Color color);
void GXInitLightColor(GXLightObj* obj, TFHColor color);
void GXSetTexCoordGen2(u32 dst, u32 func, u32 src, u32 mtx, u8 normalize, u32 ptMtx);
void GXSetTevColor(u32 reg, Color color);
void GXSetTevOrder(u32 stage, u32 coord, u32 map, u32 color);
void GXSetTevColorOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 out);
void GXSetTevAlphaOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 out);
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
u32 fn_8003880C(u8 mask);                      // the lights in mask
u32 fn_800388C8(u8 mask, Vec* pos, f32 range); // ... near pos
Color* fn_80038784(u8 mask);                   // the ambient color
extern TFHDrawEntry lbl_8046AAC0[];
extern u32 lbl_804D81FC;
extern u32 lbl_804D8200;
}
extern TFHSubstNodeMaterial* gTFHMaterial;

TFHSubstNodeMaterialEx::TFHSubstNodeMaterialEx(TFHNodeMaterialEx* node, u32* heap, TFHModelSubstance* owner)
    : TFHSubstNodeMaterial(node, heap, owner), mMatColors(0), mTextures(0) {
    mType = mNode->mType;
    mMatColors = (Color*)heap[0];
    heap[0] += (GetNode()->mCountA * sizeof(Color) + 3) & ~3;
    for (u32 i = 0; i < GetNode()->mCountA; i++) {
        mMatColors[i] = GetNode()->mA[i].mMatColor;
    }
    mTextures = (TFHExTexture*)heap[0];
    heap[0] += (GetNode()->mTexCount * sizeof(TFHExTexture) + 3) & ~3;
    for (u32 i = 0; i < GetNode()->mTexCount; i++) {
        mTextures[i].mTex = 0;
        mTextures[i].mImage = GetNode()->mTexs[i].mImage;
        mTextures[i].mUV.mTiling = GetNode()->mTexs[i].mTiling;
        mTextures[i].mUV.mOffset = GetNode()->mTexs[i].mOffset;
        mTextures[i].mUV.mRotation = GetNode()->mTexs[i].mRotation;
    }
    mTevColor0 = GetNode()->mTevColor0;
    mTevColor1 = GetNode()->mTevColor1;
    SetReady();
}

void TFHSubstNodeMaterialEx::CalcSize(u32* size, TFHNodeMaterialEx* node) {
    size[0] += (node->mCountA * sizeof(Color) + 3) & ~3;
    size[0] += (node->mTexCount * sizeof(TFHExTexture) + 3) & ~3;
}

void TFHSubstNodeMaterialEx::Vfunc14(TFHModelSubstance* model) {
    for (u32 i = 0; i < GetNode()->mTexCount; i++) {
        if (GetNode()->mTexs[i].mRef->IsLocal()) {
            mTextures[i].mTex = (TFHSubstNodeTexture*)model->GetNode(GetNode()->mTexs[i].mRef->mIndex);
        }
    }
}

static inline bool LinkMatches(const TFHReference* ref, u32 id, const TFHSubstLink* link) {
    return ref->mId == id && (link->mIndex == 0xFFFFFFFF || ref->mIndex == link->mIndex);
}

void TFHSubstNodeMaterialEx::Vfunc18(TFHSubstLink* link) {
    u32 id = link->mId;
    for (u32 i = 0; i < GetNode()->mTexCount; i++) {
        TFHReference* ref = GetNode()->mTexs[i].mRef;
        TFHExTexture* tex = &mTextures[i];
        if (LinkMatches(ref, id, link)) {
            tex->mTex = (TFHSubstNodeTexture*)link->mTarget;
        }
    }
}

void TFHSubstNodeMaterialEx::Vfunc1C(TFHModelSubstance* model, u32 id) {
    for (u32 i = 0; i < GetNode()->mTexCount; i++) {
        TFHSubstNode* target = GetNode()->mTexs[i].mRef->Resolve(model, id);
        if (target != 0) {
            mTextures[i].mTex = (TFHSubstNodeTexture*)target;
        }
    }
}

void TFHSubstNodeMaterialEx::Update() {}

void TFHSubstNodeMaterialEx::Vfunc24() {
    for (int i = GetNode()->mTexCount - 1; i >= 0; i--) {
        if (mTextures[i].mTex != 0) {
            fn_80037C14(mTextures[i].mTex, 0);
        }
    }
}

void TFHSubstNodeMaterialEx::SetTextureIndex(int index, u32 value) {
    if (index < 11 || index > 14) {
        return;
    }
    TFHExTexture* tex = GetTexture(index);
    if (tex->mTex != 0 && value > tex->mTex->mNode->mImageCount) {
        value = tex->mTex->mNode->mImageCount;
    }
    tex->mImage = value;
}

void TFHSubstNodeMaterialEx::Vfunc2C(u32 value) {
    if (GetNode()->mTexCount >= 1) {
        SetTextureIndex(11, value);
    }
}

void TFHSubstNodeMaterialEx::Vfunc30(u32 value) {
    for (u8 i = 0; i < GetNode()->mTexCount; i++) {
        SetTextureIndex(i, value);
    }
}

void TFHSubstNodeMaterialEx::GetTextureTiling(int index, Vec2& out) {
    if (index < 11 || index > 14) {
        return;
    }
    TFHExTexture* tex = GetTexture(index);
    out.x = tex->mUV.mTiling.x;
    out.y = tex->mUV.mTiling.y;
}

void TFHSubstNodeMaterialEx::SetTextureTiling(int index, const Vec2& value) {
    if (index < 11 || index > 14) {
        return;
    }
    GetTexture(index)->mUV.mTiling = value;
}

void TFHSubstNodeMaterialEx::GetTextureOffset(int index, Vec2& out) {
    if (index < 11 || index > 14) {
        return;
    }
    TFHExTexture* tex = GetTexture(index);
    out.x = tex->mUV.mOffset.x;
    out.y = tex->mUV.mOffset.y;
}

void TFHSubstNodeMaterialEx::SetTextureOffset(int index, const Vec2& value) {
    if (index < 11 || index > 14) {
        return;
    }
    GetTexture(index)->mUV.mOffset = value;
}

void TFHSubstNodeMaterialEx::SetTextureRotation(int index, f32 value) {
    if (index < 11 || index > 14) {
        return;
    }
    GetTexture(index)->mUV.mRotation = value;
}

TFHExTexture* TFHSubstNodeMaterialEx::GetTexture(int index) {
    if (!(index >= 11 && index <= 14)) {
        while (true) {}
    }
    u32 i = index - 11;
    if (!(i < GetNode()->mTexCount)) {
        while (true) {}
    }
    return &mTextures[i];
}

void TFHSubstNodeMaterialEx::SetColorA(int index, u8 value) {
    GetColor(index)->a = value;
}

void TFHSubstNodeMaterialEx::SetColorR(int index, u8 value) {
    GetColor(index)->r = value;
}

void TFHSubstNodeMaterialEx::SetColorG(int index, u8 value) {
    GetColor(index)->g = value;
}

void TFHSubstNodeMaterialEx::SetColorB(int index, u8 value) {
    GetColor(index)->b = value;
}

Color* TFHSubstNodeMaterialEx::GetColor(int index) {
    if (!(index >= 1 && index <= 4)) {
        while (true) {}
    }
    switch (index) {
    case 1:
        return &mTevColor0;
    case 2:
        return &mTevColor1;
    case 3:
        if (!(GetNode()->mCountA >= 1)) {
            while (true) {}
        }
        return &mMatColors[0];
    case 4:
        if (!(GetNode()->mCountA >= 2)) {
            while (true) {}
        }
        return &mMatColors[1];
    }
    return 0;
}

bool TFHSubstNodeMaterialEx::IsDrawable() {
    if (gTFHMaterial == this && !mEnvMap) {
        TFHNodeMaterialEx* node = GetNode();
        u32 count = node->mTexCount;
        u32 i;
        for (i = 0; i < count; i++) {
            if (node->mTexs[i].mTexGen == 4) {
                break;
            }
        }
        if (!(i < count)) {
            return false;
        }
    }
    return true;
}

static const u32 sChannels[] = {4, 5};
static const TFHColor sWhite = {0xFF, 0xFF, 0xFF, 0xFF};
static const Vec sOrigin = {0.0f, 0.0f, 0.0f};

// The texture coordinates a stage samples with: none without a texture.
static inline u32 TexCoordOf(const TFHMatExB* stage) {
    u32 coord = 0xFF;
    if (stage->m4C != 0xFF) {
        coord = stage->m4C;
    }
    return coord;
}

void TFHSubstNodeMaterialEx::SetupTev(TFHTevState* state) {
    u8 lights = mOwner->mLightMask;
    GXSetNumChans(GetNode()->mCountA);
    for (u32 i = 0; i < GetNode()->mCountA; i++) {
        Color* matColors = mMatColors;
        TFHMatExA* chan = &GetNode()->mA[i];
        switch (chan->mLighting) {
        case 0:
            GXSetChanCtrl(sChannels[i], 1, chan->mAmbSrc, chan->mMatSrc, fn_8003880C(lights), 2, 1);
            break;
        case 1: {
            if (!(lbl_804D8200 < lbl_804D81FC)) {
                while (true) {}
            }
            MtxPtr m = lbl_8046AAC0[lbl_804D8200].m0->mModel;
            Vec pos;
            pos.x = m[0][3];
            pos.y = m[1][3];
            pos.z = m[2][3];
            GXSetChanCtrl(sChannels[i], 1, chan->mAmbSrc, chan->mMatSrc, fn_800388C8(lights, &pos, chan->mRange), 0,
                          0);
            break;
        }
        case 2: {
            GXLightObj light;
            GXInitLightColor(&light, sWhite);
            GXInitLightPos(&light, sOrigin.x, sOrigin.y, sOrigin.z);
            GXInitLightSpot(&light, 0.0f, 0);
            GXInitLightDistAttn(&light, 0.0f, 1.0f, 0);
            GXLoadLightObjImm(&light, 0x80);
            GXSetChanCtrl(sChannels[i], 1, chan->mAmbSrc, chan->mMatSrc, 0x80, 2, 2);
            break;
        }
        case 3:
            GXSetChanCtrl(sChannels[i], 0, 0, chan->mMatSrc, 0, 2, 2);
            break;
        }
        GXSetChanMatColor(sChannels[i], matColors[i]);
        Color* amb;
        if (m18 < chan->mAmbCount) {
            amb = &chan->mAmbColors[m18];
        } else {
            amb = chan->mAmbColors;
        }
        Color color;
        if (chan->mSceneAmbient) {
            Color* scene = fn_80038784(lights);
            color.r = scene->r * amb->r / 255;
            color.g = scene->g * amb->g / 255;
            color.b = scene->b * amb->b / 255;
            color.a = scene->a * amb->a / 255;
        } else {
            color = *amb;
        }
        GXSetChanAmbColor(sChannels[i], color);
    }
    for (u32 i = 0; i < GetNode()->mTexCount; i++) {
        TFHMatExTex* src = &GetNode()->mTexs[i];
        TFHExTexture* tex = &mTextures[i];
        if (tex->mTex != 0) {
            tex->mTex->Load(i, tex->mImage, m18);
            switch (src->mTexGen) {
            case 0:
            case 1:
            case 2:
            case 3:
                SetUVTexGen(i, src->mTexGen, &tex->mUV);
                break;
            case 4:
                if (!(lbl_804D8200 < lbl_804D81FC)) {
                    while (true) {}
                }
                SetEnvTexGen(i, lbl_8046AAC0[lbl_804D8200].m0->mNormal);
                break;
            case 5:
            case 6:
                u32 color = 20;
                if (src->mTexGen == 5) {
                    color = 19;
                }
                GXSetTexCoordGen2(i, 10, color, 60, 0, 125);
                break;
            }
        }
    }
    GXSetTevColor(1, mTevColor0);
    GXSetTevColor(2, mTevColor1);
    for (u32 i = 0; i < GetNode()->mCountB; i++) {
        TFHMatExB* stage = &GetNode()->mB[i];
        GXSetTevOrder(i, TexCoordOf(stage), stage->m4C, stage->m48);
        GXSetTevColorOp(i, stage->m10, stage->m14, stage->m18, stage->m1C ? 1 : 0, stage->m20);
        GXSetTevColorIn(i, stage->m00, stage->m04, stage->m08, stage->m0C);
        GXSetTevAlphaOp(i, stage->m34, stage->m38, stage->m3C, stage->m40 ? 1 : 0, stage->m44);
        GXSetTevAlphaIn(i, stage->m24, stage->m28, stage->m2C, stage->m30);
    }
    state->mTexGen = GetNode()->mTexCount;
    state->mStage = GetNode()->mCountB;
}
