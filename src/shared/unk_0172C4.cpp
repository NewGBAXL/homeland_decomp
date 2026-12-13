// The camera that follows the local player (client and alone): its model,
// the eye from the target, distance, pitch and roll, tweens of each, a
// shake, following a creature and scripted views. Placeholder names.
// NONMATCHING: draft.
#include "game/CCreature.h"
#include "game/Camera.h"
#include "game/main/TFHSubstNode.h"
#include "game/common.h"
#ifdef MODULE_ALONE
#include "alone/unk_0172C4.h"
#endif
#ifdef MODULE_SERVER
#include "server/unk_0172C4.h"
#endif

// Unreferenced in this unit; kept as in the original (see HostRodata.h).
static const u32 sCameraUnk[8] = {0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000, 0x14000, 0xC000};
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};

extern "C" {
double sin(double x);
double cos(double x);
ModelSkeleton* fn_80036FB8(u32 id, void* buffer, int size, int align); // loads a model (main.dol)
int fn_80037130(ModelSkeleton* model);
void fn_800370C8(ModelSkeleton* model); // frees a model
f32 fn_8001AA98(void* random, f32 lo, f32 hi); // a random number (main.dol)
Vec2* fn_80008738(Vec2* out, const Vec3* in); // (x, z) (main.dol)
f32 fn_8000874C(const Vec2* a, const Vec2* b);
int GetInputMode__19CControllablePlayerFv(CCreature* player);
extern void* gTFHCamera;   // the camera node in use (main.dol)
extern Vec3 lbl_801703DC; // the eye (main.dol)
extern u8 lbl_801ACAA4[]; // the random state (main.dol)
extern s8 lbl_804D6DFE;   // zooming allowed (placeholder)

void fn_3_17424(CameraFollow* f);
void fn_3_1758C(CameraFollow* f);
void fn_3_17664(CameraFollow* f, ModelSkeleton* model);
void fn_3_176C0(CameraFollow* f);
void fn_3_178B4(CameraFollow* f, f32 fov);
void fn_3_17B30(CameraFollow* f, const Vec3* at);
u8 fn_3_18478(CameraFollow* f);
u8 fn_3_186E4(CameraFollow* f);
u8 fn_3_187EC(CameraFollow* f);
u8 fn_3_188F4(CameraFollow* f);
}
extern CCreature* gLocalPlayer;

// A point (plain data: its zero initializer is a constant block).
struct CamPoint {
    f32 x, y, z;
};

// A model's node by index (checked).
static inline void* Bone(ModelSkeleton* m, u32 i) {
    if (i >= m->mCount) {
        while (true) {
        }
    }
    return m->mBones[i];
}

static inline void* RootOf(ModelSkeleton* m) {
    return m->mBones ? m->mBones[0] : 0;
}

#define NODE(p, T, off) (*(T*)((u8*)(p) + (off)))

CameraFollow::CameraFollow() {
    mModel = 0;
    mOverride = 0;
    mShaking = 0;
    mMoveFrames = 0;
    mDistTween.mFrames = 0;
    mPitchTween.mFrames = 0;
    mRollTween.mTween.mFrames = 0;
    mRollTween.mSpinning = 0;
    mZoomed = 0;
}

CameraFollow::~CameraFollow() {
    fn_3_17424(this);
}

// Loads the camera model and resets the view.
#ifndef MODULE_SERVER
extern "C" void fn_3_17340(CameraFollow* f) {
    if (!f->mModel) {
        f->mModel = fn_80036FB8(0x70000007, 0, 0, 4);
        if (!f->mModel) {
            while (true) {
            }
        }
        if (f->mModel) {
            gTFHCamera = Bone(f->mModel, 4);
            fn_80037130(f->mModel);
        }
    }
    f->mOverride = 0;
    f->mFollowed = 0;
    f->mRoll = 0.0f;
    f->mShaking = 0;
    f->mShake = 0.125f;
    f->mHeight = 2.5f;
    f->mMoveFrames = 0;
    f->mDistTween.mFrames = 0;
    f->mPitchTween.mFrames = 0;
    f->mRollTween.mTween.mFrames = 0;
    f->mRollTween.mSpinning = 0;
    f->mZoomed = 0;
    f->mZoomDistance = 100.0f;
}
#endif

extern "C" void fn_3_17424(CameraFollow* f) {
    if (f->mModel) {
        fn_3_17664(f, 0);
        fn_800370C8(f->mModel);
        f->mModel = 0;
    }
    f->mShaking = 0;
}

// A frame: the tweens, then the eye from a model's camera or our own.
#ifndef MODULE_SERVER
extern "C" void fn_3_17478(CameraFollow* f) {
    fn_3_1758C(f);
    if (f->mOverride) {
        ModelSkeleton* m = f->mOverride;
        TFHSubstNodeTransform* target = (TFHSubstNodeTransform*)Bone(m, 2);
        TFHSubstNodeTransform* eye = (TFHSubstNodeTransform*)Bone(m, 1);
        void* const camera = Bone(m, 3);
        f32 b[3][4];
        f32 a[3][4];
        eye->CalcWorldMatrix(a);
        f32 x = a[0][3];
        f32 y = a[1][3];
        f32 z = a[2][3];
        target->CalcWorldMatrix(b);
        Vec3 d;
        d.y = y - b[1][3];
        d.z = z - b[2][3];
        d.x = x - b[0][3];
        f32 length = PSVECMag((const Vec*)&d);
        lbl_801703DC.x = x;
        lbl_801703DC.y = y;
        lbl_801703DC.z = z;
        NODE(camera, f32, 0x18) = length;
    } else {
        fn_3_176C0(f);
    }
}
#endif

#ifndef MODULE_SERVER
extern "C" void fn_3_1758C(CameraFollow* f) {
    u8 moved = fn_3_18478(f);
    u8 pitched = fn_3_186E4(f);
    u8 distanced = fn_3_187EC(f);
    u8 rolled = fn_3_188F4(f);
    if (moved || (f->mCur.mHeld && (distanced || rolled || pitched))) {
        fn_3_17B30(f, &f->mCur.mTarget);
    }
}
#endif

// Uses a model's camera (one whose camera node is of kind 2).
extern "C" void fn_3_1761C(CameraFollow* f, ModelSkeleton* model) {
    if (!model) {
        return;
    }
    void* camera = Bone(model, 3);
    if (!camera || NODE(camera, u8, 5) != 2) {
        return;
    }
    f->mOverride = model;
    gTFHCamera = camera;
}

extern "C" void fn_3_17664(CameraFollow* f, ModelSkeleton* model) {
    if (!f->mOverride || !f->mModel) {
        return;
    }
    if (!f->mOverride || model != f->mOverride) {
        return;
    }
    gTFHCamera = Bone(f->mModel, 4);
    f->mOverride = 0;
}

// Places the camera model: the eye (following or shaken) and the target.
#ifndef MODULE_SERVER
// Aims at the followed point, raised by the height.
static inline void FollowAim(CameraFollow* f) {
    Vec3 at(f->mFollowPos.x, f->mFollowPos.y + f->mHeight, f->mFollowPos.z);
    fn_3_17B30(f, &at);
}

extern "C" void fn_3_176C0(CameraFollow* f) {
    if (!f->mModel) {
        return;
    }
    if (f->mCur.mMode != 2 && !f->mCur.mHeld) {
        FollowAim(f);
    }
    f32 sx;
    f32 sy;
    f32 sz;
    if (f->mShaking) {
        f32 s = f->mShake;
        sx = fn_8001AA98(lbl_801ACAA4, -s, s);
        sy = fn_8001AA98(lbl_801ACAA4, -s, s);
        sz = fn_8001AA98(lbl_801ACAA4, -s, s);
    } else {
        sz = 0.0f;
        sy = sz;
        sx = sz;
    }
    f32 dist = f->mCur.mDistance;
    NODE(Bone(f->mModel, 4), f32, 0x18) = dist;
    CamPoint target = {0.0f, 0.0f, 0.0f};
    target.x = f->mCur.mTarget.x + sx;
    target.y = f->mCur.mTarget.y + sy;
    target.z = f->mCur.mTarget.z + sz;
    void* camera = Bone(f->mModel, 4);
    NODE(camera, f32, 0x20) = target.x;
    NODE(camera, f32, 0x24) = target.y;
    NODE(camera, f32, 0x28) = target.z;
    NODE(camera, u8, 0x2C) = 1;
    Vec3 focus(f->mCur.mFocus.x, f->mCur.mFocus.y, f->mCur.mFocus.z);
    void* root = RootOf(f->mModel);
    NODE(root, f32, 0x20) = focus.x;
    NODE(root, f32, 0x24) = focus.y;
    NODE(root, f32, 0x28) = focus.z;
    lbl_801703DC.x = target.x;
    lbl_801703DC.y = target.y;
    lbl_801703DC.z = target.z;
}
#endif

extern "C" void fn_3_178B4(CameraFollow* f, f32 fov) {
    f->mCur.mFov = fov;
    if (!f->mModel) {
        return;
    }
    f32 radians = 6.2831855f * f->mCur.mFov / 360.0f;
    NODE(Bone(f->mModel, 4), f32, 0x1C) = radians;
}

static inline void Save(CameraFollow* f) {
    f->mSaved.mMode = f->mCur.mMode;
    f->mSaved.mFov = f->mCur.mFov;
    f->mSaved.mDistance = f->mCur.mDistance;
    f->mSaved.mPitch = f->mCur.mPitch;
    f->mSaved.mFocus.x = f->mCur.mFocus.x;
    f->mSaved.mFocus.y = f->mCur.mFocus.y;
    f->mSaved.mFocus.z = f->mCur.mFocus.z;
    f->mSaved.mTarget.x = f->mCur.mTarget.x;
    f->mSaved.mTarget.y = f->mCur.mTarget.y;
    f->mSaved.mTarget.z = f->mCur.mTarget.z;
    f->mSaved.mHeld = f->mCur.mHeld;
}

// A pitch straight up or down is kept just short of it.
static inline void SetSafePitch(f32& out, f32 pitch) {
    if (90.0f != (f32)__fabs(pitch)) {
        out = pitch;
    } else {
        out = pitch < 0.0f ? -89.9f : 89.9f;
    }
}

// A scripted view (or the default one) that the camera keeps.
extern "C" void fn_3_17900(CameraFollow* f, u8 mode, const Vec3* view) {
    f32 fov;
    f32 distance;
    f32 pitch;
    switch (mode) {
    case 1:
        fov = view->x;
        distance = view->y;
        pitch = view->z;
        break;
    default:
        fov = 10.0f;
        distance = 160.0f;
        pitch = -40.0f;
        break;
    }
    f->mCur.mMode = 1;
    f->mCur.mHeld = 0;
    fn_3_178B4(f, fov);
    f->mCur.mDistance = distance;
    if (90.0f != (f32)__fabs(pitch)) {
        f->mCur.mPitch = pitch;
    } else {
        f->mCur.mPitch = pitch < 0.0f ? -89.9f : 89.9f;
    }
    Save(f);
}

// Back to the saved view, every tween stopped.
#ifndef MODULE_SERVER
void CameraFollow::Release() {
    mCur.mMode = mSaved.mMode;
    mCur.mFov = mSaved.mFov;
    mCur.mDistance = mSaved.mDistance;
    mCur.mPitch = mSaved.mPitch;
    mCur.mFocus.x = mSaved.mFocus.x;
    mCur.mFocus.y = mSaved.mFocus.y;
    mCur.mFocus.z = mSaved.mFocus.z;
    mCur.mTarget.x = mSaved.mTarget.x;
    mCur.mTarget.y = mSaved.mTarget.y;
    mCur.mTarget.z = mSaved.mTarget.z;
    mCur.mHeld = mSaved.mHeld;
    fn_3_178B4(this, mCur.mFov);
    SetSafePitch(mCur.mPitch, mCur.mPitch);
    mShaking = 0;
    mRoll = 0.0f;
    mFollowed = 0;
    mMoveFrames = 0;
    mDistTween.mFrames = 0;
    mPitchTween.mFrames = 0;
    mRollTween.mTween.mFrames = 0;
    mRollTween.mSpinning = 0;
    mZoomed = 0;
}
#endif

static inline f32 Radians(f32 degrees) {
    return 6.2831855f * degrees / 360.0f;
}

// Looks at a point: the eye from the distance, the pitch and the roll.
#ifndef MODULE_SERVER
extern "C" void fn_3_17B30(CameraFollow* f, const Vec3* at) {
    f->mCur.mTarget = *at;
    if (!(f->mCur.mDistance > 0.0f)) {
        while (true) {
        }
    }
    f32 up = f->mCur.mDistance * (f32)sin(Radians(-f->mCur.mPitch));
    f32 flat = f->mCur.mDistance * (f32)cos(Radians(-f->mCur.mPitch));
    f32 roll = Radians(-f->mRoll);
    f32 x = flat * (f32)sin(roll);
    f32 z = flat * (f32)cos(roll);
    f->mCur.mFocus.x = f->mCur.mTarget.x + x;
    f->mCur.mFocus.y = f->mCur.mTarget.y + up;
    f->mCur.mFocus.z = f->mCur.mTarget.z + z;
}
#endif

void CameraFollow::Hold() {
    mCur.mMode = 2;
    mCur.mHeld = 1;
}

// A fixed view: the eye and the target.
extern "C" void fn_3_17C84(CameraFollow* f, f32 fov, const Vec3* eye, const Vec3* target) {
    f->Hold();
    fn_3_178B4(f, fov);
    f->mCur.mFocus = *eye;
    f->mCur.mTarget = *target;
    Save(f);
}

// Whether a point is farther than a distance from the target.
#ifndef MODULE_SERVER
u8 CameraFollow::ShakeAt(const Vec2* pos, f32 radius) {
    Vec2 at;
    fn_80008738(&at, &mCur.mTarget);
    return fn_8000874C(&at, pos) > radius;
}
#endif

// Starts a tween of the target (frames 0: at once).
static inline void StartMove(CameraFollow* f, const Vec3* pos, int frames, int ease) {
    f->mMoveFrom = f->mCur.mTarget;
    f32 step = 1.0f / frames;
    f->mMoveTo = *pos;
    Vec3 d;
    Vec3* pd = &d;
    pd->x = f->mMoveTo.x - f->mMoveFrom.x;
    pd->y = f->mMoveTo.y - f->mMoveFrom.y;
    pd->z = f->mMoveTo.z - f->mMoveFrom.z;
    f->mMoveStep.x = d.x * step;
    f->mMoveStep.y = d.y * step;
    f->mMoveStep.z = d.z * step;
    f->mMoveEase = ease;
}

#ifndef MODULE_SERVER
void CameraFollow::MoveTo(const Vec3* pos, int frames, int ease) {
    if (frames < 0) {
        while (true) {
        }
    }
    mMoveFrames = frames;
    mMoveTotal = frames;
    if (frames == 0) {
        mCur.mTarget = *pos;
        fn_3_17B30(this, &mCur.mTarget);
    } else {
        StartMove(this, pos, frames, ease);
    }
    mCur.mHeld = 1;
    mFollowed = 0;
}
#endif

#ifndef MODULE_SERVER
void CameraFollow::Follow(CCreature* creature, const Vec3* focus, int frames, int ease) {
    if (frames < 0) {
        while (true) {
        }
    }
    mFollowed = creature;
    mMoveFrames = frames;
    mMoveTotal = frames;
    if (frames == 0) {
        mCur.mTarget = *focus;
        mFollowPos = *focus;
        mFollowPos.y -= mHeight;
        mCur.mHeld = 0;
    } else {
        StartMove(this, focus, frames, ease);
        mCur.mHeld = 1;
    }
}
#endif

#ifndef MODULE_SERVER
void CameraFollow::Track(CCreature* creature, int frames, int ease) {
    f32 z = creature->mPos.y;
    f32 h = mHeight;
    const Vec3& pos = creature->mModel->Position();
    Vec3 at(creature->mPos.x, pos.y + h, z);
    Follow(creature, &at, frames, ease);
}
#endif

#ifndef MODULE_SERVER
void CameraFollow::SetDistance(f32 distance, int frames, int ease) {
    if (frames < 0) {
        while (true) {
        }
    }
    if (!(distance > 0.0f)) {
        while (true) {
        }
    }
    mDistTween.mFrames = frames;
    mDistTween.mTotal = frames;
    if (frames == 0) {
        mCur.mDistance = distance;
    } else {
        f32 step = 1.0f / frames;
        mDistTween.mTarget = distance;
        mDistTween.mStep = step * (mDistTween.mTarget - mCur.mDistance);
        mDistTween.mEase = ease;
    }
}
#endif

#ifndef MODULE_SERVER
void CameraFollow::SetPitch(f32 pitch, int frames, int ease) {
    if (frames < 0) {
        while (true) {
        }
    }
    mPitchTween.mFrames = frames;
    mPitchTween.mTotal = frames;
    if (frames == 0) {
        mCur.mPitch = pitch;
    } else {
        f32 step = 1.0f / frames;
        mPitchTween.mTarget = pitch;
        mPitchTween.mStep = step * (mPitchTween.mTarget - mCur.mPitch);
        mPitchTween.mEase = ease;
    }
}
#endif

#ifndef MODULE_SERVER
void CameraFollow::SetRoll(f32 roll, int frames, int ease) {
    if (frames < 0) {
        while (true) {
        }
    }
    mRollTween.mSpinning = 0;
    if (roll == mRoll) {
        frames = 0;
    }
    mRollTween.mTween.mFrames = frames;
    mRollTween.mTween.mTotal = frames;
    if (frames == 0) {
        mRoll = roll;
        while (mRoll < 0.0f) {
            mRoll += 360.0f;
        }
        while (mRoll > 360.0f) {
            mRoll -= 360.0f;
        }
    } else {
        f32 from = mRoll;
        if (0.0f == roll) {
            while (from < 0.0f) {
                from += 360.0f;
            }
            while (from > 360.0f) {
                from -= 360.0f;
            }
            if (from > 180.0f) {
                roll = 360.0f;
            }
        }
        f32 step = 1.0f / frames;
        mRollTween.mTween.mTarget = roll;
        mRollTween.mTween.mStep = step * (mRollTween.mTween.mTarget - from);
        mRollTween.mTween.mEase = ease;
    }
}
#endif

// Keeps rolling at a speed.
#ifndef MODULE_SERVER
extern "C" void fn_3_182C0(CameraFollow* f, f32 speed) {
    f->mRollTween.mSpinning = 1;
    f->mRollTween.mTween.mFrames = 0;
    f->mRollTween.mTween.mTotal = 0;
    f->mRollTween.mTween.mStep = speed;
}
#endif

// Zooms out for something of a size (when zooming is allowed).
#ifndef MODULE_SERVER
#ifndef MAX
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#endif

extern "C" void fn_3_182DC(CameraFollow* f, f32 size) {
    if (lbl_804D6DFE) {
        f->mZoomed = 1;
        f->mZoomDistance = MAX(20.0f * (size - 0.5f), 100.0f);
        if (f->mSaved.mDistance < f->mZoomDistance) {
            f->mZoomDistance = f->mSaved.mDistance;
        }
        f->SetDistance(f->mZoomDistance, 6, -1);
    }
}
#endif

#ifndef MODULE_SERVER
void CameraFollow::ResetDistance() {
    mZoomed = 0;
    SetDistance(mSaved.mDistance, 0x10, -1);
    mZoomDistance = 100.0f;
}
#endif

#ifndef MODULE_SERVER
extern "C" void fn_3_183B0(CameraFollow* f) {
    if (lbl_804D6DFE) {
        f->mZoomed = 1;
        f->SetDistance(f->mZoomDistance, 0, 0);
    }
}
#endif

#ifndef MODULE_SERVER
void CameraFollow::Reset() {
    Track(gLocalPlayer, 8, -1);
    SetDistance(mSaved.mDistance, 8, -1);
    SetPitch(mSaved.mPitch, 8, -1);
    SetRoll(0.0f, 8, -1);
}
#endif

// How much of a tween's step this frame takes (eased in, out or even).
static inline f32 Ease(const s16& left, const s16& total, const int& ease) {
    f32 k = 1.0f;
    if (total > 1 && ease != 0) {
        f32 span = ease > 0 ? 2.0f : 2.0f;
        f32 half = span / 2.0f;
        f32 step = span / (total - 1);
        if (ease > 0) {
            k = step * (total - left);
        } else {
            k = left * step;
        }
        k -= half;
        k += 1.0f;
    }
    return k;
}

// The same, read from a tween.
static inline f32 Ease(const CameraTween& t) {
    return Ease(t.mFrames, t.mTotal, t.mEase);
}

// The target's tween (dropped when the followed creature moves away).
#ifndef MODULE_SERVER
extern "C" u8 fn_3_18478(CameraFollow* f) {
    u8 moved = 0;
    if (f->mMoveFrames > 0) {
        CCreature* c = f->mFollowed;
        moved = 1;
        if (c) {
            f32 x, y, z;
            z = c->mModel->Position().z;
            f32 h = f->mHeight;
            y = c->mModel->Position().y + h;
            x = c->mModel->Position().x;
            bool away = 0;
            if (x != f->mMoveTo.x || y != f->mMoveTo.y || z != f->mMoveTo.z) {
                away = 1;
            }
            if (away) {
                f->mMoveFrames = 0;
                f->mCur.mHeld = 0;
                if (c == gLocalPlayer && GetInputMode__19CControllablePlayerFv(gLocalPlayer) != 7) {
                    f->mFollowed = 0;
                }
                return 0;
            }
        }
        if (--f->mMoveFrames == 0) {
            f->mCur.mTarget.x = f->mMoveTo.x;
            f->mCur.mTarget.y = f->mMoveTo.y;
            f->mCur.mTarget.z = f->mMoveTo.z;
            if (f->mFollowed) {
                f->mCur.mHeld = 0;
            }
            if (f->mFollowed == gLocalPlayer) {
                f->mFollowed = 0;
            }
        } else {
            f32 k = Ease(f->mMoveFrames, f->mMoveTotal, f->mMoveEase);
            f32 dx = f->mMoveStep.x * k;
            f32 dz = f->mMoveStep.z * k;
            f32 dy = f->mMoveStep.y * k;
            f->mCur.mTarget.x = f->mCur.mTarget.x + dx;
            f->mCur.mTarget.y = f->mCur.mTarget.y + dy;
            f->mCur.mTarget.z = f->mCur.mTarget.z + dz;
        }
    }
    return moved;
}
#endif

#ifndef MODULE_SERVER
extern "C" u8 fn_3_186E4(CameraFollow* f) {
    u8 changed = 0;
    if (f->mPitchTween.mFrames > 0) {
        changed = 1;
        if (--f->mPitchTween.mFrames == 0) {
            f->mCur.mPitch = f->mPitchTween.mTarget;
        } else {
            f->mCur.mPitch = f->mCur.mPitch + f->mPitchTween.mStep * Ease(f->mPitchTween);
        }
    }
    return changed;
}
#endif

#ifndef MODULE_SERVER
extern "C" u8 fn_3_187EC(CameraFollow* f) {
    u8 changed = 0;
    if (f->mDistTween.mFrames > 0) {
        changed = 1;
        if (--f->mDistTween.mFrames == 0) {
            f->mCur.mDistance = f->mDistTween.mTarget;
        } else {
            f->mCur.mDistance = f->mCur.mDistance + f->mDistTween.mStep * Ease(f->mDistTween);
        }
    }
    return changed;
}
#endif

#ifndef MODULE_SERVER
extern "C" u8 fn_3_188F4(CameraFollow* f) {
    u8 changed = 0;
    if (f->mRollTween.mSpinning) {
        changed = 1;
        f->mRoll = f->mRoll + f->mRollTween.mTween.mStep;
        while (f->mRoll < 0.0f) {
            f->mRoll += 360.0f;
        }
        while (f->mRoll > 360.0f) {
            f->mRoll -= 360.0f;
        }
    } else if (f->mRollTween.mTween.mFrames > 0) {
        changed = 1;
        if (--f->mRollTween.mTween.mFrames == 0) {
            f->mRoll = f->mRollTween.mTween.mTarget;
        } else {
            f->mRoll = f->mRoll + f->mRollTween.mTween.mStep * Ease(f->mRollTween.mTween);
        }
    }
    return changed;
}
#endif
