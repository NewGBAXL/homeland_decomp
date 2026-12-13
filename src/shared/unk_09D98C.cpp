// The local player's bind view (client unk_09D98C, alone unk_033C8C;
// CMyPlayer+0x72C): a short scripted camera when a creature binds the
// player. It saves the follow camera, frames the eye and target with fixed
// distance and pitch, shows a marker model at the target, darkens the
// screen in two gradient bands, and lets the camera go again when its
// frames are up. Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/unk_09D98C.h"
#endif

// The shared headers' leading .rodata blocks (game/HostRodata.h), in the
// client units' order; nothing references them.
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};

#include "game/common.h"
#define fabs(x) __fabs(x) // (the intrinsic, as libc/math.h)
#include "game/CCreature.h"
#include "game/Camera.h"

struct SceneModel;

extern "C" {
SceneModel* fn_80036FB8(u32 id, int a, int b, int heap); // creates a model
void fn_800370C8(SceneModel* model);                      // frees a model
void fn_80037130(SceneModel* model);
void fn_8003A9F4(SceneModel* model, int a);
void fn_8002FF78();
void fn_8002F36C();
void GXSetBlendMode(int type, int src, int dst, int op);
void GXBegin(int type, int fmt, u16 count);
void fn_3_178B4(CameraFollow* follow, f32 fov);
void fn_3_17074(CameraField* field, f32 height);
void fn_3_183B0(CameraFollow* follow);
void fn_3_82088();
u8 fn_3_13FC4(CameraField* field, const Vec2* pos, s16* cells);
extern s8 lbl_3_bss_5B78C;
extern CCreature* gLocalPlayer;
}

// The GX write-gather pipe (dolphin/gx/GXVert.h pulls in the C library).
union PPCWGPipe {
    s16 s16;
    u32 u32;
};
volatile PPCWGPipe GXWGFifo : 0xCC008000;

// A walk over the objects near the camera (unk_00BF88).
struct ObjectRange {
    ObjectRange(Camera* camera);
    void Next();

    /* 0x0 */ CCreature** mBegin;
    /* 0x4 */ CCreature** mEnd;
    /* 0x8 */ CCreature** mCur;
};

// A model's animation (TFHSubstNodeAnimation; placeholder fields).
struct TFHSubstNodeAnimation {
    void WrapTime();
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ f32 mTime;
    /* 0x14 */ f32 mSpeed;
    /* 0x18 */ u8 mPlaying;
};

struct BindGroup {
    /* 0x0 */ u8 unk0[4];
    /* 0x4 */ TFHSubstNodeAnimation* mAnim;
};

struct BindNode {
    /* 0x000 */ u8 unk0[0x20];
    /* 0x020 */ f32 mPos[3];
    /* 0x02C */ f32 mRot[3];
    /* 0x038 */ f32 mScale[3];
    /* 0x044 */ u8 unk44[0x110 - 0x44];
    /* 0x110 */ u8 mShown;
};

struct BindModel {
    /* 0x0 */ u8 unk0[8];
    /* 0x8 */ BindNode** mNode;
};

extern "C" {
BindGroup* fn_80037250(u32 id, int a, int b, int heap);
void fn_80037360(BindGroup* group);
void fn_800373BC(BindGroup* group);
int fn_800322AC(BindGroup* group, BindModel* model);
}

struct BindView {
    /* 0x00 */ u8 mEnabled;
    /* 0x01 */ u8 mActive;
    /* 0x04 */ u32 mFrame;
    /* 0x08 */ u32 mDuration;
    /* 0x0C */ u32 mLength;
    /* 0x10 */ f32 mEye[3];
    /* 0x1C */ f32 mAt[3];
    /* 0x28 */ f32 mYaw;
    /* 0x2C */ CCreature* mBound;
    /* 0x30 */ CCreature* mBinder;
    /* 0x34 */ CCreature* mSource;
    /* 0x38 */ BindModel* mModel;
    /* 0x3C */ BindGroup* mGroup;
    /* 0x40 */ int mCell;
    /* 0x44 */ u32 mTop;    // the bands' colours
    /* 0x48 */ u32 mMiddle;
    /* 0x4C */ u32 mBottom;

    bool Running() const {
        u8 on = 0;
        if (mActive && mFrame >= 4) {
            on = 1;
        }
        return on;
    }
};

static inline BindNode* NodeOf(BindModel* m) {
    return m->mNode ? *m->mNode : 0;
}

static inline CameraFollow* Follow() {
    return &gCamera.mFollow;
}

extern "C" {
void fn_3_9DE0C(BindView* v, CCreature* source);
void fn_3_9DED4(BindView* v);

// A frame.
void fn_3_9D98C(BindView* v) {
    if (v->mActive) {
        v->mFrame++;
        if (v->mFrame == 4) {
            CameraFollow* f = Follow();
            f->mSaved.mFocus.x = f->mCur.mFocus.x;
            f->mSaved.mFocus.y = f->mCur.mFocus.y;
            f->mSaved.mFocus.z = f->mCur.mFocus.z;
            f->mSaved.mTarget.x = f->mCur.mTarget.x;
            f->mSaved.mTarget.y = f->mCur.mTarget.y;
            f->mSaved.mTarget.z = f->mCur.mTarget.z;
            if (f->mCur.mMode != 3) {
                f32 x = v->mEye[0];
                f32 y = v->mEye[1];
                f32 z = v->mEye[2];
                f->mFollowPos.x = x;
                f->mFollowPos.y = y;
                f->mFollowPos.z = z;
            }
            fn_3_178B4(f, 10.0f);
            f->SetDistance(90.0f, 0, 0);
            f->SetPitch(-4.0f, 0, 0);
            f->mCur.mMode = 1;
            f->mRoll = 360.0f * v->mYaw / 6.2831855f;
            while (f->mRoll < 0.0f) {
                f->mRoll += 360.0f;
            }
            while (f->mRoll > 360.0f) {
                f->mRoll -= 360.0f;
            }
            f->mRollTween.mSpinning = 0;
            fn_3_17074(gCamera.GetField(), 360.0f * v->mYaw / 6.2831855f);
            fn_3_9DED4(v);
        }
        if (v->mFrame >= 4 && v->mFrame == v->mLength - 5) {
            v->mGroup->mAnim->mSpeed = 1.0f;
            NodeOf(v->mModel)->mShown = 1;
        }
        if (v->Running()) {
            if (v->mFrame >= v->mDuration) {
                fn_3_9DE0C(v, v->mSource);
                return;
            }
            CameraFollow* f = Follow();
            if (f->mCur.mMode != 3) {
                f32 x = v->mEye[0];
                f32 y = v->mEye[1];
                f32 z = v->mEye[2];
                f->mFollowPos.x = x;
                f->mFollowPos.y = y;
                f->mFollowPos.z = z;
            }
        }
    }
}

// Starts it for a binding creature.
void fn_3_9DBD4(BindView* v, CCreature* source, const f32* eye, const f32* at, s16 frames, s16 length, u32 top,
                u32 middle, f32 yaw, u32 bottom) {
    if (v->mEnabled && !lbl_3_bss_5B78C) {
        v->mSource = source;
        u8 clamp = 0;
        v->mEye[0] = eye[0];
        v->mEye[1] = eye[1];
        v->mEye[2] = eye[2];
        v->mYaw = yaw;
        v->mAt[0] = at[0];
        v->mAt[1] = at[1];
        v->mAt[2] = at[2];
        if (frames >= 0x5A || frames <= 4) {
            clamp = 1;
        }
        int n = 0x5A;
        if (!clamp) {
            n = frames;
        }
        v->mDuration = n;
        v->mLength = length <= 0 ? 0 : length;
        v->mTop = top;
        v->mMiddle = middle;
        v->mBottom = bottom;
        if (v->Running()) {
            fn_800370C8((SceneModel*)v->mModel);
            fn_80037360(v->mGroup);
            v->mModel = 0;
            v->mGroup = 0;
            v->mFrame = 3;
        } else {
            v->mActive = 1;
            v->mFrame = 0;
        }
        CCreature* s = v->mSource;
        Vec2 pos = s->mPos;
        v->mCell = fn_3_13FC4(gCamera.GetField(), &pos, s->mCells);
        v->mBound = gLocalPlayer;
        v->mBinder = 0;
        ObjectRange range = ObjectRange(&gCamera);
        for (; range.mCur < range.mEnd; range.Next()) {
            CCreature* c = *range.mCur;
            if (c->mType != 0x4011 && c->V64(gLocalPlayer) && gLocalPlayer->VA0() == 1) {
                v->mBinder = c;
                return;
            }
        }
    }
}

// Ends it (for that source).
void fn_3_9DE0C(BindView* v, CCreature* source) {
    if (source == v->mSource) {
        v->mActive = 0;
        fn_800370C8((SceneModel*)v->mModel);
        fn_80037360(v->mGroup);
        v->mModel = 0;
        v->mGroup = 0;
        u8 zoomed = Follow()->mZoomed;
        Follow()->Release();
        if (gLocalPlayer->VA0() && zoomed) {
            fn_3_183B0(Follow());
        }
        fn_3_82088();
        fn_3_17074(gCamera.GetField(), 0.0f);
    }
}

// The marker model at the target, and the pitch for the two heights.
void fn_3_9DED4(BindView* v) {
    CCreature* binder = v->mBinder;
    u32 ids[2] = {0x603, 0x604};
    if (binder) {
        f32 ground = binder->GroundY();
        f32 d = v->mBound->GroundY() - ground;
        f32 pitch = -4.0f;
        f32 ad = (f32)fabs(d);
        v->mAt[1] += d / 2.5f;
        if (ad > 1.0f) {
            pitch -= 6.0f * ad;
        }
        CameraFollow* f = Follow();
        if (90.0f != (f32)fabs(pitch)) {
            f->mCur.mPitch = pitch;
        } else {
            f->mCur.mPitch = pitch < 0.0f ? -89.9f : 89.9f;
        }
    }
    v->mModel = (BindModel*)fn_80036FB8(ids[0], 0, 0, 4);
    fn_80037130((SceneModel*)v->mModel);
    Vec3 at(v->mAt[0], v->mAt[1], v->mAt[2]);
    BindNode* n = NodeOf(v->mModel);
    n->mPos[0] = at.x;
    n->mPos[1] = at.y;
    n->mPos[2] = at.z;
    n = NodeOf(v->mModel);
    n->mRot[0] = 0.0f;
    n->mRot[1] = 0.0f;
    n->mRot[2] = 0.0f;
    {
        f32 r = n->mRot[0];
        while (r < 0.0f) {
            r += 6.2831855f;
        }
        while (r > 6.2831855f) {
            r -= 6.2831855f;
        }
        n->mRot[0] = r;
    }
    {
        f32 r = n->mRot[1];
        while (r < 0.0f) {
            r += 6.2831855f;
        }
        while (r > 6.2831855f) {
            r -= 6.2831855f;
        }
        n->mRot[1] = r;
    }
    {
        f32 r = n->mRot[2];
        while (r < 0.0f) {
            r += 6.2831855f;
        }
        while (r > 6.2831855f) {
            r -= 6.2831855f;
        }
        n->mRot[2] = r;
    }
    n = NodeOf(v->mModel);
    n->mScale[0] = 1.0f;
    n->mScale[1] = 1.0f;
    n->mScale[2] = 1.0f;
    fn_8003A9F4((SceneModel*)v->mModel, 0);
    v->mGroup = fn_80037250(ids[1], 0, 0, 4);
    fn_800373BC(v->mGroup);
    fn_800322AC(v->mGroup, v->mModel);
    v->mGroup->mAnim->mPlaying = 0;
    TFHSubstNodeAnimation* anim = v->mGroup->mAnim;
    anim->mTime = 5.0f - (f32)(v->mLength - 4);
    anim->WrapTime();
    if (v->mFrame >= v->mLength - 5) {
        v->mGroup->mAnim->mSpeed = 1.0f;
        NodeOf(v->mModel)->mShown = 1;
    } else {
        v->mGroup->mAnim->mSpeed = 0.0f;
        NodeOf(v->mModel)->mShown = 0;
    }
}

extern s16 lbl_3_bss_5F6C2; // the bands' boundary (set once)
extern s8 lbl_3_bss_5F6C4;

// Darkens the screen in two gradient bands.
void fn_3_9E208(BindView* v) {
    if (v->Running()) {
        fn_8002FF78();
        fn_8002F36C();
        if (!lbl_3_bss_5F6C4) {
            lbl_3_bss_5F6C2 = 400;
            lbl_3_bss_5F6C4 = 1;
        }
        u32 top = v->mTop;
        u32 middle = v->mMiddle;
        u32 bottom = v->mBottom;
        GXSetBlendMode(0, 4, 5, 0);
        GXBegin(0x80, 0, 8);
        GXWGFifo.s16 = 0;
        GXWGFifo.s16 = 0;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = top;
        GXWGFifo.s16 = 640;
        GXWGFifo.s16 = 0;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = top;
        GXWGFifo.s16 = 640;
        GXWGFifo.s16 = lbl_3_bss_5F6C2;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = middle;
        GXWGFifo.s16 = 0;
        GXWGFifo.s16 = lbl_3_bss_5F6C2;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = middle;
        GXWGFifo.s16 = 0;
        GXWGFifo.s16 = lbl_3_bss_5F6C2;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = middle;
        GXWGFifo.s16 = 640;
        GXWGFifo.s16 = lbl_3_bss_5F6C2;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = middle;
        GXWGFifo.s16 = 640;
        GXWGFifo.s16 = 480;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = bottom;
        GXWGFifo.s16 = 0;
        GXWGFifo.s16 = 480;
        GXWGFifo.s16 = 0;
        GXWGFifo.u32 = bottom;
        fn_8002F36C();
        GXSetBlendMode(1, 4, 5, 0);
    }
}

// Cancels it.
void fn_3_9E374(BindView* v) {
    v->mActive = 0;
    if (v->mModel) {
        fn_800370C8((SceneModel*)v->mModel);
    }
    if (v->mGroup) {
        fn_80037360(v->mGroup);
    }
    v->mModel = 0;
    v->mGroup = 0;
    Follow()->Release();
    fn_3_82088();
    fn_3_17074(gCamera.GetField(), 0.0f);
}

// Whether a creature shows during it (only the two in it do).
u8 fn_3_9E3FC(BindView* v, CCreature* c) {
    if (v->Running() && c != v->mBound && c != v->mBinder) {
        return 0;
    }
    return 1;
}
}

s16 lbl_3_bss_5F6C2;
s8 lbl_3_bss_5F6C4;
