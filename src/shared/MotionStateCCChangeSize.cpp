// A creature grows or shrinks (alone and client): the model's scale moves
// linearly from one size to another over a number of frames (0 = at once).
#include "game/StateCC.h"

class MotionStateCCChangeSize : public MotionStateCCreature {
public:
    MotionStateCCChangeSize(int frames, f32 from, f32 to);
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual void Exit(CCreature* owner);
    virtual int GetId();

    /* 0x4 */ f32 mFrom;
    /* 0x8 */ f32 mTo;
    /* 0xC */ s16 mFrames;
    /* 0xE */ s16 mFrame;
};

MotionStateCCChangeSize::MotionStateCCChangeSize(int frames, f32 from, f32 to) {
    mFrames = frames;
    mTo = to;
    mFrame = 0;
    mFrom = from;
}

void MotionStateCCChangeSize::Enter(CCreature* owner) {
    mFrame = 0;
    if (mFrames == 0) {
        owner->mModel->SetScale(mTo);
    } else {
        owner->mModel->SetScale(mFrom);
    }
}

void MotionStateCCChangeSize::Update(CCreature* owner) {
    mFrame++;
    f32 step = (mTo - mFrom) / mFrames;
    owner->mModel->SetScale(mFrom + step * mFrame);
    if (mFrame == mFrames) {
        owner->ToIdleMotion();
    }
}

void MotionStateCCChangeSize::Exit(CCreature* owner) {
    owner->mModel->SetScale(mTo);
}

int MotionStateCCChangeSize::GetId() {
    return 6;
}
