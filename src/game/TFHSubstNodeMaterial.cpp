// main.dol 0x800446DC-0x80045260: the non-virtual part of
// TFHSubstNodeMaterial, the base of the material substances: the
// constructor, the draw pass, and the GX setup shared by the standard and
// extended materials (blend mode, material color stage, environment map,
// texture coordinate generation and TEV stage helpers).
#include "game/main/TFHSubstNode.h"

extern "C" {
void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z);
void PSMTXScale(Mtx m, f32 x, f32 y, f32 z);
void PSMTXRotRad(Mtx m, char axis, f32 rad);
void GXLoadTexMtxImm(const Mtx m, u32 id, u32 type);
void GXSetTexCoordGen2(u32 dst, u32 func, u32 src, u32 mtx, u8 normalize, u32 ptMtx);
void GXSetTevColor(u32 reg, TFHColor color);
void GXSetTevOrder(u32 stage, u32 coord, u32 map, u32 color);
void GXSetTevColorOp(u32 stage, u32 op, u32 bias, u32 scale, u8 clamp, u32 out);
void GXSetTevAlphaOp(u32 stage, u32 op, u32 bias, u32 scale, u8 clamp, u32 out);
void GXSetTevColorIn(u32 stage, u32 a, u32 b, u32 c, u32 d);
void GXSetTevAlphaIn(u32 stage, u32 a, u32 b, u32 c, u32 d);
void GXSetNumTexGens(u8 n);
void GXSetNumTevStages(u8 n);
}

// The renderer's state (unk_80036870).
struct TFHDrawEntry {
    /* 0x0 */ void* m0;
    /* 0x4 */ TFHSubstNodeTransform* mTransform;
    /* 0x8 */ TFHSubstNodeObjectPolygon* mMesh;
    /* 0xC */ u32 mC;
};
extern "C" {
void fn_800389A0(int mode, int arg, u8 force); // sets the blend mode
extern const f32 lbl_800F4DE0[3][4];           // identity
extern TFHDrawEntry lbl_8046AAC0[];            // the draw list
extern u32 lbl_804D81FC;                       // its length
extern u32 lbl_804D8200;                       // the entry being drawn
}
extern TFHSubstNodeMaterial* gTFHMaterial;
extern GXTexObj gTFHEnvTexObj;
extern Mtx gTFHEnvTexMtx;

TFHSubstNodeMaterial::TFHSubstNodeMaterial(TFHNodeMaterial* node, u32* heap, TFHModelSubstance* owner)
    : TFHSubstNodeModel(owner), mNode(node), m18(0), mPass(4), mEnvMap(0), m21(0) {
    mColorMode = 0;
    mColor.r = mColor.g = mColor.b = mColor.a = 0xFF;
}

int TFHSubstNodeMaterial::GetPass() {
    if (mPass == 4) {
        if ((mColorMode != 0 || mColor.a == 0xFF) && (mNode->mBlendMode == 0 || mNode->mBlendMode == 4)) {
            mPass = 0;
        } else {
            mPass = 1;
        }
    }
    return mPass;
}

void TFHSubstNodeMaterial::Apply() {
    if (IsDrawable()) {
        gTFHMaterial = this;
        if (mColorMode == 0 && mColor.a != 0xFF && (mNode->mBlendMode == 0 || mNode->mBlendMode == 4)) {
            fn_800389A0(1, 1, 0);
        } else {
            fn_800389A0(mNode->mBlendMode, 1, 0);
        }
        TFHTevState state;
        SetupTev(&state);
        switch (mColorMode) {
        case 0:
            if (mColor.r != 0xFF || mColor.g != 0xFF || mColor.b != 0xFF || mColor.a != 0xFF) {
                GXSetTevColor(3, mColor);
                GXSetTevOrder(state.mStage, 0xFF, 0xFF, 0xFF);
                SetTevStage(state.mStage, 0, 0, 6, 0);
                state.mStage++;
            }
            break;
        case 1:
            if (mColor.a != 0) {
                GXSetTevColor(3, mColor);
                GXSetTevOrder(state.mStage, 0xFF, 0xFF, 0xFF);
                SetTevStage(state.mStage, 1, 0, 6, 0);
                state.mStage++;
            }
            break;
        }
        if (mEnvMap && state.mTexGen < 8 && state.mStage < 8) {
            GXLoadTexObj(&gTFHEnvTexObj, state.mTexGen);
            Mtx env;
            PSMTXCopy(gTFHEnvTexMtx, env);
            Mtx world;
            if (!(lbl_804D8200 < lbl_804D81FC)) {
                while (true) {}
            }
            PSMTXCopy(lbl_8046AAC0[lbl_804D8200].mTransform->mMtx, world);
            PSMTXConcat(env, world, env);
            GXLoadTexMtxImm(env, 30 + state.mTexGen * 3, 0);
            GXSetTexCoordGen2(state.mTexGen, 0, 0, 30 + state.mTexGen * 3, 0, 125);
            GXSetTevOrder(state.mStage, state.mTexGen, state.mTexGen, 0xFF);
            GXSetTevColorOp(state.mStage, 0, 0, 0, 1, 0);
            GXSetTevAlphaOp(state.mStage, 0, 0, 0, 1, 0);
            GXSetTevColorIn(state.mStage, 15, 0, 8, 15);
            GXSetTevAlphaIn(state.mStage, 7, 7, 7, 0);
            state.mTexGen++;
            state.mStage++;
        }
        if (!(state.mTexGen < 8)) {
            while (true) {}
        }
        if (!(state.mStage < 8)) {
            while (true) {}
        }
        GXSetNumTexGens(state.mTexGen);
        GXSetNumTevStages(state.mStage);
    }
}

static inline void TFHLoadTexGenMtx(MtxPtr m, u32 texgen, u32 src, u32 mtx) {
    GXLoadTexMtxImm(m, mtx, 1);
    GXSetTexCoordGen2(texgen, 1, src, mtx, 0, 125);
}

void TFHSubstNodeMaterial::SetUVTexGen(u32 texgen, u32 texcoord, const TFHUVXform* xf) {
    Mtx t;
    Mtx m;
    bool set = false;
    PSMTXCopy(lbl_800F4DE0, m);
    if (0.0f != xf->mRotation) {
        PSMTXTrans(t, 0.5f, 0.5f, 0.0f);
        PSMTXConcat(m, t, m);
        PSMTXRotRad(t, 'z', xf->mRotation);
        PSMTXConcat(m, t, m);
        PSMTXTrans(t, -0.5f, -0.5f, 0.0f);
        PSMTXConcat(m, t, m);
        set = true;
    }
    if (0.0f != xf->mOffset.x || 0.0f != xf->mOffset.y) {
        PSMTXTrans(t, xf->mOffset.x, xf->mOffset.y, 0.0f);
        PSMTXConcat(m, t, m);
        set = true;
    }
    if (1.0f != xf->mTiling.x || 1.0f != xf->mTiling.y) {
        PSMTXScale(t, xf->mTiling.x, xf->mTiling.y, 1.0f);
        PSMTXConcat(m, t, m);
        set = true;
    }
    if (set) {
        TFHLoadTexGenMtx(m, texgen, 4 + texcoord, 30 + texgen * 3);
    } else {
        GXSetTexCoordGen2(texgen, 1, 4 + texcoord, 57, 0, 125);
    }
}

void TFHSubstNodeMaterial::SetEnvTexGen(u32 texgen, MtxPtr mtx) {
    Mtx m;
    PSMTXCopy(mtx, m);
    Vec x = {0.0f, 0.0f, 0.0f};
    x.x = m[0][0];
    x.y = m[1][0];
    x.z = m[2][0];
    Vec y = {0.0f, 0.0f, 0.0f};
    y.x = m[0][1];
    y.y = m[1][1];
    y.z = m[2][1];
    Vec z = {0.0f, 0.0f, 0.0f};
    z.x = m[0][2];
    z.y = m[1][2];
    z.z = m[2][2];
    f32 len = PSVECMag(&x);
    if (len) {
        f32 inv = 1.0f / len;
        m[0][0] *= inv;
        m[1][0] *= inv;
        m[2][0] *= inv;
    }
    len = PSVECMag(&y);
    if (len) {
        f32 inv = 1.0f / len;
        m[0][1] *= inv;
        m[1][1] *= inv;
        m[2][1] *= inv;
    }
    len = PSVECMag(&z);
    if (len) {
        f32 inv = 1.0f / len;
        m[0][2] *= inv;
        m[1][2] *= inv;
        m[2][2] *= inv;
    }
    Mtx t;
    Mtx r;
    PSMTXScale(t, -0.5f, -0.5f, 0.0f);
    PSMTXConcat(t, m, r);
    PSMTXTrans(t, 0.5f, 0.5f, 1.0f);
    PSMTXConcat(t, r, t);
    u32 id = 30 + texgen * 3;
    GXLoadTexMtxImm(t, id, 0);
    GXSetTexCoordGen2(texgen, 0, 1, id, 0, 125);
}

void TFHSubstNodeMaterial::SetTevStage(int stage, int mode, u32 a, u32 b, u32 out) {
    if (a == 0 && stage == 0) {
        a = 10;
    }
    u32 aAlpha;
    switch (a) {
    case 2:
        aAlpha = 1;
        break;
    case 4:
        aAlpha = 2;
        break;
    case 6:
        aAlpha = 3;
        break;
    case 8:
        aAlpha = 4;
        break;
    case 0:
        aAlpha = 0;
        break;
    case 10:
        aAlpha = 5;
        break;
    case 12:
        aAlpha = 6;
        break;
    case 15:
        aAlpha = 7;
        break;
    default:
        while (true) {}
    }
    u32 bColorAlpha;
    u32 bAlpha;
    switch (b) {
    case 2:
        bColorAlpha = 3;
        bAlpha = 1;
        break;
    case 4:
        bColorAlpha = 5;
        bAlpha = 2;
        break;
    case 6:
        bColorAlpha = 7;
        bAlpha = 3;
        break;
    case 8:
        bColorAlpha = 9;
        bAlpha = 4;
        break;
    case 10:
        bColorAlpha = 11;
        bAlpha = 5;
        break;
    case 12:
        bColorAlpha = 12;
        bAlpha = 6;
        break;
    case 15:
        bColorAlpha = 15;
        bAlpha = 7;
        break;
    default:
        while (true) {}
    }
    switch (mode) {
    case 1:
        GXSetTevColorOp(stage, 0, 0, 0, 1, out);
        GXSetTevAlphaOp(stage, 0, 0, 0, 1, out);
        GXSetTevColorIn(stage, a, b, bColorAlpha, 15);
        GXSetTevAlphaIn(stage, 7, 7, 7, aAlpha);
        break;
    case 0:
        GXSetTevColorOp(stage, 0, 0, 0, 1, out);
        GXSetTevAlphaOp(stage, 0, 0, 0, 1, out);
        GXSetTevColorIn(stage, 15, a, b, 15);
        GXSetTevAlphaIn(stage, 7, aAlpha, bAlpha, 7);
        break;
    case 3:
        GXSetTevColorOp(stage, 0, 0, 0, 1, out);
        GXSetTevAlphaOp(stage, 0, 0, 0, 1, out);
        GXSetTevColorIn(stage, 15, 15, 15, b);
        GXSetTevAlphaIn(stage, 7, 7, 7, bAlpha);
        break;
    case 4:
        GXSetTevColorOp(stage, 0, 0, 0, 1, out);
        GXSetTevAlphaOp(stage, 0, 0, 0, 1, out);
        GXSetTevColorIn(stage, 15, 15, 15, a);
        GXSetTevAlphaIn(stage, 7, 7, 7, aAlpha);
        break;
    default:
        while (true) {}
    }
}
