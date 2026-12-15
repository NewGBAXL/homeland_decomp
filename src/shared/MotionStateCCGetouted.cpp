// A creature is put out (alone and client): it spins and spirals outward
// from where it stood, rising, for 60 frames; for the local player the
// camera stops following meanwhile.
#include "game/StateCC.h"
#include "game/Camera.h"

extern "C" double sin(double);
extern "C" double cos(double);
// As in the SDK's math.h.
static inline f32 dolsinf(f32 v) { return (f32)sin((f32)v); }
static inline f32 dolcosf(f32 v) { return (f32)cos((f32)v); }
void CreatureEffect(CCreature* c, int anim, u8 priority, int mode, bool hold, int arg, int speed); // CCreature.cpp
extern "C" void fn_8002A3F8(int id, const Vec3& pos, int a, int b, int c); // play a positioned effect

// Unreferenced in this unit; kept as in the original.
static const u32 sGetoutedUnk[2] = {0xEBEBEBE6, 0x10101010};

class MotionStateCCGetouted : public MotionStateCCreature {
public:
    MotionStateCCGetouted(int motion);
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual void Exit(CCreature* owner);
    virtual int GetId();

    /* 0x04 */ s16 mFrame;
    /* 0x08 */ f32 mAngle;
    /* 0x0C */ int mMotion; // 0xFF = none
    /* 0x10 */ f32 mRadius;
    /* 0x14 */ f32 mCenterX;
    /* 0x18 */ f32 mCenterY;
    /* 0x1C */ s8 mHeldCamera;
};

MotionStateCCGetouted::MotionStateCCGetouted(int motion) {
    mMotion = motion;
}

void MotionStateCCGetouted::Enter(CCreature* owner) {
    owner->mTurnFree = 0;
    mFrame = 0;
    if (mMotion != 0xFF && (s16)owner->mDelayedHp != 0) {
        CCondition* conditions = &owner->mShownCondition;
        if (conditions->Id(conditions->Find(4)) != 4) {
            CreatureEffect(owner, mMotion, 2, 0, 0, 0, 1);
        }
    }
    mAngle = owner->mFacing;
    mRadius = 0.0f;
    mCenterX = owner->mPos.x;
    mCenterY = owner->mPos.y;
    if (owner->mType == 0x4011) {
        gCamera.mFollow.Hold();
        mHeldCamera = 1;
    }
    fn_8002A3F8(0x125, owner->GetPosition(), 0x5F, 0, 1);
}

void MotionStateCCGetouted::Update(CCreature* owner) {
    if (mFrame >= 60) {
        owner->ToIdleMotion();
        return;
    }
    owner->mModel->SetAngle(mAngle);
    mRadius = 0.1f * mFrame;
    f32 x = mCenterX + mRadius * dolcosf(1.5707964f + mAngle);
    f32 y = mCenterY - mRadius * dolsinf(1.5707964f + mAngle);
    owner->mPos.x = x;
    owner->mPos.y = y;
    mAngle -= 0.5235988f;
    f32 angle = mAngle;
    while (angle < 0.0f) {
        angle += 6.2831855f;
    }
    while (angle > 6.2831855f) {
        angle -= 6.2831855f;
    }
    mAngle = angle;
    owner->mHeight = 0.5f + owner->mHeight;
    mFrame++;
}

void MotionStateCCGetouted::Exit(CCreature* owner) {
    owner->mFlags21 |= 0x10;
    owner->mFlags22 |= 4;
    if (mMotion != 0xFF) {
        owner->StopMotionEffect();
    }
    owner->mTurnFree = 1;
    owner->mPos.x = mCenterX;
    owner->mPos.y = mCenterY;
    if (mHeldCamera) {
        gCamera.mFollow.Release();
    }
}

int MotionStateCCGetouted::GetId() {
    return 0xB;
}
