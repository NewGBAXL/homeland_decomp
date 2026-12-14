// The "remote attack" feat (alone and client): a shot from the attack
// motion's end to the single target, which is hit on arrival.
// NONMATCHING: Enter (97.7%): the length + travel addition comes out with
// the operands (and the extsh register) the other way round.
#include "game/StateCC.h"
#include "game/Effect.h"

int MotionLength(int motion, int kind); // fn_3_5B094 (placeholder)

static const EffectSpec sRemoteAttackSpec = {0x663, 0, -1, 1.0f, 0, 2, 1, 0, 1, 0};

class MotionStateCCFeatRemoteAttack : public MotionStateCCTechnique {
public:
    MotionStateCCFeatRemoteAttack(int technique, const ActionTargetList* targets);
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual int GetId();
    s16 HitFrame(CCreature* owner, CCreature* target);
};

MotionStateCCFeatRemoteAttack::MotionStateCCFeatRemoteAttack(int technique, const ActionTargetList* targets)
    : MotionStateCCTechnique(technique, targets) {
    mMotion = 0x1C;
}

// NONMATCHING: Enter (98.9%): the original narrows the frame to s16 at the
// call, after the other arguments (as if ActionTarget::Apply took an s16).
// Declaring Apply(CCreature*, s16, ...) makes this and CCreature fn_2_420EC
// exact but breaks ~25 matching callers that pass ints; a (s16) cast or an
// inline taking s16 narrows before the argument moves instead.
// Also tried: Apply(s16) with every caller's `int frame` local made s16 (8 up,
// 48 down). ThrowItem Enter (98.1%) has the same miss.
#pragma push
#pragma optimization_level 2
void MotionStateCCFeatRemoteAttack::Enter(CCreature* owner) {
    if (mTargets.mCount != 1) {
        HANG();
    }
    CCreature* target = FindCreature(mTargets[0].GetId());
    mMode = 2;
    Prepare(owner);
    EffectSpec spec = sRemoteAttackSpec;
    spec.unk4 = MotionLength(1, owner->unk2);
    spec.mVariant = 0;
    EffectPtr<EffectCCrShotRemoteAttack> shot;
    shot.Set(new (4) EffectCCrShotRemoteAttack(&spec, owner, target, 0));
    int kind = owner->unk2;
    int travel = EffectCCrShotRemoteAttack::TravelFrames(owner, target);
    s16 len = MotionLength(1, kind);
    int frame = len + travel;
    mTargets[0].Apply(owner, frame, &mParam);
}
#pragma pop

void MotionStateCCFeatRemoteAttack::Update(CCreature* owner) {
    CCreature* target = FindCreature(mTargets[0].GetId());
    s16 frame = mPlayer.CurFrame();
    if (frame == (s16)HitFrame(owner, target)) {
        mTargets[0].Trigger(owner);
    }
    MotionStateCCMES::Update(owner);
}

s16 MotionStateCCFeatRemoteAttack::HitFrame(CCreature* owner, CCreature* target) {
    int travel = EffectCCrShotRemoteAttack::TravelFrames(owner, target);
    s16 now = mPlayer.GetFrame();
    return now + travel;
}

int MotionStateCCFeatRemoteAttack::GetId() {
    return 0x35;
}
