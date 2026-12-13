// A spell or technique fails (alone and client): plays the motion and, on
// the message frame, shows why it failed above the caster.
#include "game/StateCC.h"

extern "C" const char* const gMsgMissCast4; // placeholder names
extern "C" const char* const gMsgMissCast5;

class MotionStateCCMissCast : public MotionStateCCMES {
public:
    MotionStateCCMissCast(int motion, int technique, int reason);
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual int GetId();
    virtual void ShowMessage(CCreature* owner);

    /* 0x98 */ int mTechnique;
    /* 0x9C */ u8 mReason;
};

MotionStateCCMissCast::MotionStateCCMissCast(int motion, int technique, int reason) : MotionStateCCMES(motion) {
    mTechnique = technique;
    mReason = reason;
}

void MotionStateCCMissCast::Enter(CCreature* owner) {
    MotionStateCCMES::Enter(owner);
}

void MotionStateCCMissCast::Update(CCreature* owner) {
    s16 frame = mPlayer.CurFrame();
    if (frame == (s16)mPlayer.GetFrame()) {
        ShowMessage(owner);
    }
    MotionStateCCMES::Update(owner);
}

void MotionStateCCMissCast::ShowMessage(CCreature* owner) {
    if (mReason == 4) {
        FloatText* text = &owner->mFloatText;
        text->ShowColored(gMsgMissCast4, gFloatTextColor);
    } else if (mReason == 5) {
        FloatText* text = &owner->mFloatText;
        text->ShowColored(gMsgMissCast5, gFloatTextColor);
    } else {
        HANG();
    }
}

int MotionStateCCMissCast::GetId() {
    return 0x65;
}
