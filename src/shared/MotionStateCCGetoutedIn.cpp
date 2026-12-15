// A creature is put back in (alone and client): it spirals down from above
// over 60 frames, with a sound/effect at its position.
#include "game/StateCC.h"
#include "game/StateCCP.h"

void CreatureEffect(CCreature* c, int anim, u8 priority, int mode, bool hold, int arg, int speed); // CCreature.cpp
extern "C" void fn_8002A3F8(int id, const Vec3& pos, int a, int b, int c); // play a positioned effect

// Unreferenced in this unit; kept as in the original.
static const u32 sGetoutedInUnk[6] = {0xEBEBEBE6, 0x10101010, 0, 0, 6, 0};

class MotionStateCCGetoutedIn : public MotionStateCCreature {
public:
    MotionStateCCGetoutedIn(int motion);
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual void Exit(CCreature* owner);
    virtual int GetId();

    /* 0x4 */ s16 mFrame;
    /* 0x8 */ int mMotion; // 0xFF = none
};

MotionStateCCGetoutedIn::MotionStateCCGetoutedIn(int motion) {
    mMotion = motion;
}

void MotionStateCCGetoutedIn::Enter(CCreature* owner) {
    mFrame = 0;
    owner->mTurnFree = 0;
    if (mMotion != 0xFF && (s16)owner->mDelayedHp != 0) {
        CCondition* conditions = &owner->mShownCondition;
        if (conditions->Id(conditions->Find(4)) != 4) {
            CreatureEffect(owner, mMotion, 2, 0, 0, 0, 1);
        }
    }
    owner->mFlags21 &= ~0x10;
    owner->mFlags22 &= ~4;
    if (owner->mType == 0x4011 || owner->mType == 0x4012) {
        ((CControllablePlayer*)owner)->mWarping = 1;
    }
    fn_8002A3F8(0x126, owner->GetPosition(), 0x55, 0, 1);
}

void MotionStateCCGetoutedIn::Update(CCreature* owner) {
    if (mFrame >= 60) {
        owner->ToIdleMotion();
        return;
    }
    f32 left = 60 - mFrame;
    f32 angle = 0.5235988f * left + owner->mFacing;
    while (angle < 0.0f) {
        angle += 6.2831855f;
    }
    while (angle > 6.2831855f) {
        angle -= 6.2831855f;
    }
    owner->mModel->SetAngle(angle);
    owner->mHeight = 0.5f * left;
    mFrame++;
}

void MotionStateCCGetoutedIn::Exit(CCreature* owner) {
    if (mMotion != 0xFF) {
        owner->StopMotionEffect();
    }
    owner->mHeight = 0.0f;
    owner->mTurnFree = 1;
    if (owner->mType == 0x4011 || owner->mType == 0x4012) {
        ((CControllablePlayer*)owner)->mWarping = 0;
    }
}

int MotionStateCCGetoutedIn::GetId() {
    return 0xC;
}
