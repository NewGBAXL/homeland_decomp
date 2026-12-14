// main.dol 0x800476E8-0x80047BB0: TFHSubstNodeObjectCamera, the substance
// of a camera node: builds the renderer's projection and view matrices.
#include "game/main/TFHSubstNodeReady.h"

typedef f32 Mtx44[4][4];

extern "C" {
void C_MTXPerspective(Mtx44 m, f32 fovY, f32 aspect, f32 n, f32 f);
void C_MTXOrtho(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f);
void C_MTXLookAt(Mtx m, const Vec* camPos, const Vec* camUp, const Vec* target);
double tan(double x);
void* memcpy(void* dst, const void* src, unsigned long n);
}

// The video mode (GXRenderModeObj) the game runs in.
struct RenderMode {
    /* 0x0 */ u32 mTvMode;
    /* 0x4 */ u16 mFbWidth;
    /* 0x6 */ u16 mEfbHeight;
    /* 0x8 */ u8 _08[0x3C - 0x8];
};
extern "C" RenderMode lbl_801ACACC;

// The renderer's camera state (unk_80036870).
extern TFHSubstNodeObjectCamera* gTFHCamera;
extern int gTFHProjection;
extern Mtx44 gTFHProjMtx;
extern Mtx gTFHViewMtx;

static inline void TFHSetCamera(Mtx44 proj, int projection, Mtx view) {
    memcpy(gTFHProjMtx, proj, sizeof(Mtx44));
    gTFHProjection = projection;
    PSMTXCopy(view, gTFHViewMtx);
}

TFHSubstNodeObjectCamera::TFHSubstNodeObjectCamera(TFHNodeObjectCamera* node, u32* heap, TFHModelSubstance* owner)
    : TFHSubstNodeObject(owner), mNode(node), mTransform(0), mProjection(0), mDistance(node->mNear),
      mFov(node->mFov), mHasTarget(0) {
    mType = mNode->mType;
    SetReady();
}

TFHSubstNodeObjectCamera::~TFHSubstNodeObjectCamera() {
    if (gTFHCamera == this) {
        gTFHCamera = 0;
    }
}

void TFHSubstNodeObjectCamera::Apply() {
    if (mTransform == 0) {
        while (true) {}
    }
    TFHSubstNodeTransform* transform = mTransform;
    Vec pos = {0.0f, 0.0f, 0.0f};
    pos.x = transform->mMtx[0][3];
    pos.y = transform->mMtx[1][3];
    pos.z = transform->mMtx[2][3];
    Vec up = {0.0f, 0.0f, 0.0f};
    up.x = transform->mMtx[0][1];
    up.y = transform->mMtx[1][1];
    up.z = transform->mMtx[2][1];
    Vec target;
    if (mHasTarget) {
        target.x = mTarget.x;
        target.y = mTarget.y;
        target.z = mTarget.z;
    } else {
        target.x = pos.x - transform->mMtx[0][2];
        target.y = pos.y - transform->mMtx[1][2];
        target.z = pos.z - transform->mMtx[2][2];
    }
    f32 aspect = 0.8958333f * ((f32)lbl_801ACACC.mFbWidth / (f32)lbl_801ACACC.mEfbHeight);
    Mtx44 proj;
    Mtx view;
    switch (mProjection) {
    case 1: {
        f32 h = mDistance * (f32)tan(mFov / 2);
        f32 w = h * aspect;
        C_MTXOrtho(proj, h, -h, -w, w, mNode->mNear, mNode->mFar);
        break;
    }
    case 0:
    default:
        C_MTXPerspective(proj, 57.29578f * mFov, aspect, mNode->mNear, mNode->mFar);
        break;
    }
    C_MTXLookAt(view, &pos, &up, &target);
    TFHSetCamera(proj, mProjection, view);
}

void TFHSubstNodeObjectCamera::GetDirection(Vec* out, u8 world) {
    Mtx mtx;
    if (world) {
        mTransform->CalcWorldMatrix(mtx);
    } else {
        PSMTXCopy(mTransform->mMtx, mtx);
    }
    if (mHasTarget) {
        f32 x = mTarget.x;
        f32 y = mTarget.y;
        f32 z = mTarget.z;
        out->x = x - mtx[0][3];
        out->y = y - mtx[1][3];
        out->z = z - mtx[2][3];
    } else {
        out->x = -mtx[0][2];
        out->y = -mtx[1][2];
        out->z = -mtx[2][2];
    }
    PSVECNormalize(out, out);
}

u32 TFHSubstNodeObjectCamera::GetId() {
    return mNode->mId;
}

void TFHSubstNodeObjectCamera::SetTransform(TFHSubstNodeTransform* transform) {
    mTransform = transform;
}

void TFHSubstNodeObjectCamera::ClearTransform() {
    mTransform = 0;
}

void TFHSubstNodeObjectCamera::Update() {}
