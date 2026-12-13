// The "blast" spells (alone and client): targets are hit 4 frames apart,
// in list order.
#include "game/StateCC.h"

class MotionStateCCSpellBlast : public MotionStateCCTechnique {
public:
    virtual void Enter(CCreature* owner);
    virtual int GetId();
    virtual int GetHitFrame(CCreature* owner, CCreature* target);
};

void MotionStateCCSpellBlast::Enter(CCreature* owner) {
    Prepare(owner);
    ApplyTargetsAtHitFrame(owner);
}

// A target with the bounds check against the count read before the loop.
static inline ActionTarget& TargetAt(ActionTargetArray& a, int i, int count) {
    if (i >= count) {
        HANG();
    }
    return a.mItems[i];
}

int MotionStateCCSpellBlast::GetHitFrame(CCreature* owner, CCreature* target) {
    int count;
    int frame;
    switch (mTechnique) {
    case 0xC1:
        frame = 0x36;
        break;
    case 0xC2:
        frame = 0x36;
        break;
    case 0xC3:
        frame = 0x36;
        break;
    case 0xF4:
        frame = 0x36;
        break;
    }
    count = mTargets.mCount;
    for (u32 i = 0; i < count; i++) {
        if (FindCreature(TargetAt(mTargets, i, count).GetId()) == target) {
            return frame;
        }
        frame += 4;
    }
    return 0;
}

int MotionStateCCSpellBlast::GetId() {
    return 0x55;
}
