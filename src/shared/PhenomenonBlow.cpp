// A blow that knocks the target away from the source (or, with a negative
// distance, pulls it closer); the four-way creatures (0x257-0x259) are
// pushed along the nearest axis. Once moved, the target takes a normal or a
// wind attack that grows with the distance. Placeholder names.
#include "game/Phenomenon.h"
#include "game/STechnique.h"
#include "game/Angle.h"

#define HANG() while (true) {}

static const u32 sBlowUnk[4] = {0, 0, 6, 0};

extern "C" void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to); // the angle from one point to another
extern "C" void fn_800088D0(Vec2* pos, const f32* angle, f32 distance);    // moves along an angle
u8 CanWalkTo(SCreature* c, SZone* zone, Vec2* to, int a);                  // alone 0x200B4 (Creature_2.cpp; placeholder)

// Whether the creature can't be moved (placeholder).
static inline bool Busy(SCreature* c) { return c->V74() || c->V78(); }

static inline bool Fixed(SCreature* c) { return c->unk2 == 0x10E || c->unk2 == 0x10F; }

static inline bool Immune(const PhenomenonBlow* b, SCreature* c) { return c->mParams.mSlots[0xE] == 0x18 && b->mType == 0; }

PhenomenonBlow::PhenomenonBlow(int id, f32 distance, int attack, int type, int kind) : Phenomenon(0x5A, 0x21) {
    mId = id;
    mDistance = distance;
    mAttack = attack;
    mType = type;
    mKind = kind;
    if (mType == 1) {
        HANG();
    }
}

void PhenomenonBlow::Apply(PhenomenonResult* out) {
    Phenomenon::Apply(out);
    KnockResult* result = (KnockResult*)out;
    result->mId = mId;
    result->mMoves = 1;
    SCreature* target;
    s8 skip = 0;
    if (mTarget->mNoWarp > 0) {
        skip = 1;
    }
    result->mFlags = 0;
    result->mDamage = 0;
    result->m18 = 0;
    result->mCondition = 0x21;
    target = mTarget;
    if (Immune(this, target)) {
        result->mFlags = 4;
        return;
    }
    if (0.0f == mDistance || Fixed(target)) {
        skip = 1;
    }
    if (skip) {
        return;
    }
    Vec2 pos = target->mPos;
    f32 dir;
    f32 angle;
    fn_800087E0(&angle, &mSource->mPos, &pos);
    *(Angle*)&dir = *(Angle*)&angle; // copied as an Angle (kept in memory)
    if ((int)mTarget->unk2 == 0x257 || (int)mTarget->unk2 == 0x258 || (int)mTarget->unk2 == 0x259) {
        dir = NormalizeAngle(6.2831855f * ((s16)(0.63661975f * (0.7853982f + dir)) / 4.0f));
    }
    int steps = mDistance / 1.5f;
    if (steps < 0) {
        dir = NormalizeAngle(3.1415927f + dir);
        steps = -steps;
    } else {
        f32 facing = NormalizeAngle(3.1415927f + dir);
        if (!(mTarget->mFlags23 & 0x10)) {
            mTarget->mFacing = facing;
        }
    }
    if ((int)mTarget->unk2 == 0x259) {
        result->mMoves = 0;
        steps = 0;
    }
    int i;
    for (i = 0; i < steps; i++) {
        fn_800088D0(&pos, &dir, 1.5f);
        if (!CanWalkTo(mTarget, mTarget->mZone, &pos, 0)) {
            break;
        }
        mTarget->mPos = pos;
    }
    if (i > 0) {
        result->mFlags |= BlowResult::kMoved;
    }
    result->mPos = mTarget->mPos;
    result->mSteps = i;
    if ((result->mFlags & 1) && mAttack >= 0) {
        switch (mKind) {
        case 0: {
            PhenomenonDamageNormal damage(mType, mAttack, i + 0x28);
            PhenomenonResult r;
            r.mFlags = 0;
            r.mDamageResult = 0;
            mTarget->Receive(&damage, &r, mSource);
            result->mDamage = r.mDamage;
            result->mCondition = r.mCondition;
            result->mDamageResult = r.mDamageResult;
            result->mFlags |= BlowResult::kHit;
            break;
        }
        case 2: {
            AttackInfo info(0x12C, 1);
            PhenomenonWind damage(mType, mAttack, i + 0x28, 1, (u8)mSource->Base()->GetAgility(), info);
            PhenomenonResult r;
            r.mFlags = 0;
            r.mDamageResult = 0;
            mTarget->Receive(&damage, &r, mSource);
            result->mDamage = r.mDamage;
            result->mCondition = r.mCondition;
            result->mDamageResult = r.mDamageResult;
            result->mFlags |= BlowResult::kHit;
            break;
        }
        case 1:
        default:
            HANG();
        }
    }
    result->mHp = mTarget->mHp;
    if (result->mFlags & 1) {
        if (Busy(mTarget)) {
            mTarget->Halt(1, 0);
        }
    }
}

// The damage the blow would do (an inline on a const blow: its loads are
// scheduled early).
static inline int NormalAmount(const PhenomenonBlow* blow, u8 clamp) {
    PhenomenonDamageNormal damage(blow->mType, blow->mAttack, 0);
    SCreature* target = blow->mTarget;
    SCreature* source = blow->mSource;
    damage.mTarget = target;
    damage.mSource = source;
    return damage.GetAmount(clamp);
}

static inline int WindAmount(const PhenomenonBlow* blow, u8 clamp) {
    AttackInfo info(0x12C, 1);
    PhenomenonWind damage(blow->mType, blow->mAttack, 0, 1, (u8)blow->mSource->Base()->GetAgility(), info);
    SCreature* target = blow->mTarget;
    SCreature* source = blow->mSource;
    damage.mTarget = target;
    damage.mSource = source;
    return damage.GetAmount(clamp);
}

static inline int BlowDamage(const PhenomenonBlow* blow, u8 clamp) {
    if (blow->mAttack > 0) {
        switch (blow->mKind) {
        case 0:
            return NormalAmount(blow, clamp);
        case 2:
            return WindAmount(blow, clamp);
        case 1:
        default:
            HANG();
        }
    }
    return 0;
}

int PhenomenonBlow::GetAmount(u8 clamp) const {
    return BlowDamage(this, clamp);
}

PHENOMENON_DEFINE_CG(PhenomenonBlow, 0x27)
