// The "slash around" feat (alone and client): hits every target, two
// frames apart from the end of motion 0x6A; shows the feat's name unless
// the caster is a kind that does it silently.
#include "game/StateCC.h"

int MotionLength(int motion, int kind); // fn_3_5B094 (placeholder)
extern "C" const char* const gMsgSlashAround; // placeholder name

class MotionStateCCFeatSlashAround : public MotionStateCCTechnique {
public:
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual void Exit(CCreature* owner);
    virtual int GetId();
    virtual int GetHitFrame(CCreature* owner, CCreature* target);
};

void MotionStateCCFeatSlashAround::Update(CCreature* owner) {
    const char* message = gMsgSlashAround;
    switch (owner->Kind()) {
    case 0x6A:
    case 0x6B:
    case 0x6C:
    case 0x6D:
    case 0x6E:
    case 0x6F:
    case 0xC4:
        message = 0;
        break;
    }
    if ((s16)mPlayer.CurFrame() == 0 && message) {
        FloatText* text = &owner->mFloatText;
        text->ShowParamColored(message, gFloatTextColor);
    }
    MotionStateCCMES::Update(owner);
}

void MotionStateCCFeatSlashAround::Enter(CCreature* owner) {
    Prepare(owner);
    ApplyTargetsAtHitFrame(owner);
    if (owner->mType & 0x10) {
        owner->mModel->EffectOn();
    }
}

void MotionStateCCFeatSlashAround::Exit(CCreature* owner) {
    MotionStateCCMES::Exit(owner);
    if (owner->mType & 0x10) {
        owner->mModel->EffectOff();
    }
}

// A target with the bounds check against the count read before the loop.
static inline ActionTarget& TargetAt(ActionTargetArray& a, int i, int count) {
    if (i >= count) {
        HANG();
    }
    return a.mItems[i];
}

int MotionStateCCFeatSlashAround::GetHitFrame(CCreature* owner, CCreature* target) {
    int count;
    int frame = MotionLength(0x6A, owner->unk2);
    count = mTargets.mCount;
    for (u32 i = 0; i < count; i++) {
        if (FindCreature(TargetAt(mTargets, i, count).GetId()) == target) {
            return frame;
        }
        frame += 2;
    }
    return 0;
}

int MotionStateCCFeatSlashAround::GetId() {
    return 0x4E;
}
