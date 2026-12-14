// main.dol 0x80047CBC-0x80048174: TFHSubstNodeObjectLightPoint, the
// substance of a point (or spot) light. GetId is its key function, so this
// unit holds its RTTI and vtable; the kept copy of its (weak) destructor is
// in TFHNodeObjectLightPoint.cpp.
#include "game/main/TFHSubstNodeReady.h"

extern "C" {
void PSMTXMultVec(const Mtx m, const Vec* src, Vec* dst);
void PSMTXMultVecSR(const Mtx m, const Vec* src, Vec* dst);
void GXInitLightColor(GXLightObj* obj, TFHColor color);
}

// The renderer's light list and view matrix (unk_80036870).
extern "C" int fn_80038748(TFHSubstNodeTransform* transform, TFHSubstNodeObjectLight* light);
extern Mtx gTFHViewMtx;

TFHSubstNodeObjectLightPoint::TFHSubstNodeObjectLightPoint(TFHNodeObjectLightPoint* node, u32* heap,
                                                           TFHModelSubstance* owner)
    : TFHSubstNodeObjectLight(owner, node->mColor, 3), mNode(node), mCutoff(node->mCutoff) {
    mType = mNode->mType;
    SetReady();
}

int TFHSubstNodeObjectLightPoint::Submit(TFHSubstNodeTransform* transform) {
    fn_80038748(transform, this);
    return 0;
}

void TFHSubstNodeObjectLightPoint::InitLightObj(GXLightObj* obj, TFHSubstNodeTransform* transform) {
    MtxPtr view = gTFHViewMtx;
    GXInitLightColor(obj, mColor);
    Vec pos = {0.0f, 0.0f, 0.0f};
    pos.x = transform->mMtx[0][3];
    pos.y = transform->mMtx[1][3];
    pos.z = transform->mMtx[2][3];
    PSMTXMultVec(gTFHViewMtx, &pos, &pos);
    GXInitLightPos(obj, pos.x, pos.y, pos.z);
    if (mNode->mSpotFunc != 0) {
        Vec dir = {0.0f, 0.0f, 0.0f};
        dir.x = -transform->mMtx[0][2];
        dir.y = -transform->mMtx[1][2];
        dir.z = -transform->mMtx[2][2];
        PSMTXMultVecSR(view, &dir, &dir);
        PSVECNormalize(&dir, &dir);
        GXInitLightDir(obj, dir.x, dir.y, dir.z);
        GXInitLightSpot(obj, 57.29578f * mCutoff, mNode->mSpotFunc);
    } else {
        GXInitLightSpot(obj, 57.29578f * mCutoff, 0);
    }
    if (mNode->mDistFunc != 0) {
        GXInitLightDistAttn(obj, mNode->mRefDistance, mNode->mRefBrightness, mNode->mDistFunc);
    } else {
        GXInitLightDistAttn(obj, 0.0f, 1.0f, 0);
    }
}

int TFHSubstNodeObjectLightPoint::LoadSpecular(TFHSubstNodeTransform* transform, f32 shininess, u32 light,
                                               const Vec* eye) {
    GXLightObj obj;
    GXInitLightColor(&obj, mColor);
    Vec pos = {0.0f, 0.0f, 0.0f};
    pos.x = transform->mMtx[0][3];
    pos.y = transform->mMtx[1][3];
    pos.z = transform->mMtx[2][3];
    Mtx view;
    PSMTXCopy(gTFHViewMtx, view);
    PSMTXMultVec(view, &pos, &pos);
    Vec dir = {0.0f, 0.0f, 0.0f};
    dir.x = eye->x - pos.x;
    dir.y = eye->y - pos.y;
    dir.z = eye->z - pos.z;
    PSVECNormalize(&dir, &dir);
    GXInitSpecularDir(&obj, dir.x, dir.y, dir.z);
    GXInitLightShininess(&obj, shininess);
    GXLoadLightObjImm(&obj, light);
    return 0;
}

u32 TFHSubstNodeObjectLightPoint::GetId() {
    return mNode->mId;
}

void TFHSubstNodeObjectLightPoint::Update() {}
