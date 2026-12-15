#ifndef GAME_PHENOMENON_H
#define GAME_PHENOMENON_H

#include "types.h"
#include "game/SCreature.h"
#include "game/PhenomenonResults.h" // the result layouts, shared with the client

f32 NormalizeAngle(f32 angle);

// What a phenomenon reports about its target (filled by Apply). The layout
// past mFlags depends on the phenomenon. Placeholder names.
struct PhenomenonResult {
    /* 0x0 */ int mType; // the phenomenon's GetId
    /* 0x4 */ u16 mCreatureId;
    /* 0x6 */ u8 mFlags; // 1: no effect; 4: set by ApplyQuiet (placeholders)
    /* 0x7 */ u8 mDamageResult;
    /* 0x8 */ union {
        int mValue;
        u8 mSuccess;
        u16 mItem;
        s8 mBytes[4];
        f32 mX;
        s16 mHalf8;
    };
    /* 0xC */ union {
        int mValueC;
        u8 mByteC;
        f32 mY;
        f32 mSpotX; // PhenomenonCreateGolemAce: where the golem appeared
    };
    /* 0x10 */ union {
        u8 mFailed; // placeholder
        int mDamage; // PhenomenonDamage
        f32 mSpotY;  // PhenomenonCreateGolemAce
    };
    /* 0x14 */ u8 mCondition;   // PhenomenonDamage: the condition caused (0x21: none)
    /* 0x15 */ u8 mDamageFlags; // PhenomenonDamage: 1 immune, 2 hit, 4 critical, 8 guarded, 0x10 killed
    /* 0x16 */ u8 unk16[6];

    void Write(class MsgWriter* writer); // fn_2_D62C (placeholder)
};

// Something that happens to a creature on the host (Phenomenon*.cpp): a
// heal, damage, a stat change... Allocated from a cell pool of 0x3C-byte
// cells (Phenomenon.cpp). Data is declared before the virtuals so the vtable
// pointer lands at +0xC. Clone is const (the copy loads are scheduled ahead
// of the stores). Placeholder names.
class Phenomenon {
public:
    Phenomenon(s16 power, u8 kind) : mPower(power), mKind(kind) {}
    Phenomenon(SCreature* target, SCreature* source, s16 power, u8 kind)
        : mTarget(target), mSource(source), mPower(power), mKind(kind) {}

    static void InitPool();    // creates the cell pool
    static void ReleasePool(); // releases it
    static void* operator new(u32 size);
    static void operator delete(void* p);

    /* 0x0 */ SCreature* mTarget;
    /* 0x4 */ SCreature* mSource;
    /* 0x8 */ s16 mPower;
    /* 0xA */ u8 mKind;
    /* 0xC */ // vtable

    virtual int GetId() = 0;                        // slot 0x08
    virtual Phenomenon* Clone() const = 0;          // slot 0x0C
    virtual void Apply(PhenomenonResult* out);      // slot 0x10
    virtual u8 V14() { return 0; }                  // slot 0x14; inline (weak copy in SCreature)
    virtual void ApplyAgain(PhenomenonResult* out); // slot 0x18
    virtual void ApplyQuiet(PhenomenonResult* out); // slot 0x1C
    virtual int GetAmount(u8 clamp) const { return 0; }   // slot 0x20; inline (weak copy in SCreature)
};

#define PHENOMENON_DECLARE()               \
    virtual int GetId();                   \
    virtual Phenomenon* Clone() const;     \
    virtual void Apply(PhenomenonResult* out)

// Defines GetId and Clone after Apply (their order in every unit).
#define PHENOMENON_DEFINE(T, id)           \
    int T::GetId() {                       \
        return id;                         \
    }                                      \
    Phenomenon* T::Clone() const {         \
        return new T(*this);               \
    }

// The same, Clone first.
#define PHENOMENON_DEFINE_CG(T, id)        \
    Phenomenon* T::Clone() const {         \
        return new T(*this);               \
    }                                      \
    int T::GetId() {                       \
        return id;                         \
    }

class PhenomenonHealHpComplete : public Phenomenon {
public:
    // Inline (SToolItem).
    PhenomenonHealHpComplete(s16 power) : Phenomenon(0x5A, 0x21) {
        mPower = power;
        mNoHarm = 0;
    }
    PHENOMENON_DECLARE();
    /* 0x10 */ s8 mNoHarm; // heal even creatures that healing hurts (placeholder)
};

class PhenomenonHealHpPowComplete : public Phenomenon {
public:
    // Inline (SToolItem).
    PhenomenonHealHpPowComplete(s16 power) : Phenomenon(0x5A, 0x21) { mPower = power; }
    PHENOMENON_DECLARE();
};

class PhenomenonHealPowComplete : public Phenomenon {
public:
    // Inline (SToolItem).
    PhenomenonHealPowComplete() : Phenomenon(0x5A, 0x21) {}
    PHENOMENON_DECLARE();
};

class PhenomenonRevival : public Phenomenon {
public:
    // Inline (STechniqueFeatExploitToRevival).
    PhenomenonRevival(s16 power, s8 chance) : Phenomenon(0x5A, 0x21) {
        mPower = power;
        mChance = chance;
    }
    PHENOMENON_DECLARE();
    /* 0x10 */ s8 mChance; // percent
};

class PhenomenonRevivalAbsolute : public Phenomenon {
public:
    // Inline (STechniqueFeatExploitToRevival).
    PhenomenonRevivalAbsolute(s16 power) : Phenomenon(0x5A, 0x21) { mPower = power; }
    PHENOMENON_DECLARE();
};

// Does nothing (defined with STechniqueFeatCancel, in the PhenomenonDummy
// unit). Placeholder names.
class PhenomenonDummy : public Phenomenon {
public:
    PhenomenonDummy() : Phenomenon(0x5A, 0x21) {}
    virtual int GetId();
    virtual Phenomenon* Clone() const;
};

// A plain result: a kind and a value (defined with
// STechniqueFeatSearchTreasure, in the PhenomenonGeneric unit). Placeholder
// names.
class PhenomenonGeneric : public Phenomenon {
public:
    PhenomenonGeneric(int kind, int value) : Phenomenon(0x5A, 0x21) {
        mKind10 = kind;
        mValue = value;
    }
    PHENOMENON_DECLARE();
    /* 0x10 */ int mKind10;
    /* 0x14 */ int mValue;
};

// Dashes the target in a direction (PhenomenonPlasmaDash.cpp). Placeholder
// names.
class PhenomenonPlasmaDash : public Phenomenon {
public:
    PhenomenonPlasmaDash(const f32& angle, f32 distance); // fn_2_D752C
    PHENOMENON_DECLARE();
    /* 0x10 */ f32 mAngle;
    /* 0x14 */ f32 mDistance;
};

// Makes a copy of the target (PhenomenonDoppelganger.cpp). Placeholder names.
class PhenomenonDoppelganger : public Phenomenon {
public:
    PhenomenonDoppelganger(s16 kind, s16 power); // fn_2_D9360
    PHENOMENON_DECLARE();
    /* 0x10 */ s16 mKind10;
    /* 0x12 */ s16 mPower12;
};

class PhenomenonRevealForce : public Phenomenon {
public:
    PhenomenonRevealForce();
    PHENOMENON_DECLARE();
};

// A parameter (STR, AGI or INT) and how much it changed.
struct ParamResult {
    s8 mValue;
    s8 mDelta; // -0x80 for no change (Sub)
};

// Temporarily raises a parameter (13-15: STR, AGI, INT) of the target.
class PhenomenonTemporaryAddParam : public Phenomenon {
public:
    PhenomenonTemporaryAddParam(int amount, int time, int param);
    virtual int GetId();
    virtual void Apply(PhenomenonResult* out);
    virtual int GetAmount(u8 clamp) const;                       // up to 0x7F with clamp
    virtual ParamResult* ResultData(PhenomenonResult* out) = 0; // slot 0x24

    /* 0x10 */ int mAmount;
    /* 0x14 */ int mTime;
    /* 0x18 */ int mParam;
};

#define PHENOMENON_PARAM_CLASS(T, Base)                       \
    class T : public Base {                                   \
    public:                                                   \
        T(int amount, int time);                              \
        virtual int GetId();                                  \
        virtual Phenomenon* Clone() const;                    \
        virtual ParamResult* ResultData(PhenomenonResult* out); \
    }

PHENOMENON_PARAM_CLASS(PhenomenonTemporaryAddStr, PhenomenonTemporaryAddParam);
PHENOMENON_PARAM_CLASS(PhenomenonTemporaryAddAgi, PhenomenonTemporaryAddParam);
PHENOMENON_PARAM_CLASS(PhenomenonTemporaryAddInt, PhenomenonTemporaryAddParam);

// Temporarily lowers a parameter of the target.
class PhenomenonTemporarySubParam : public Phenomenon {
public:
    PhenomenonTemporarySubParam(int amount, int time, int param);
    virtual void Apply(PhenomenonResult* out);
    virtual int GetId();
    virtual int GetAmount(u8 clamp) const;
    virtual ParamResult* ResultData(PhenomenonResult* out) = 0; // slot 0x24

    /* 0x10 */ int mAmount;
    /* 0x14 */ int mTime;
    /* 0x18 */ int mParam;
};

PHENOMENON_PARAM_CLASS(PhenomenonTemporarySubStr, PhenomenonTemporarySubParam);
PHENOMENON_PARAM_CLASS(PhenomenonTemporarySubAgi, PhenomenonTemporarySubParam);
PHENOMENON_PARAM_CLASS(PhenomenonTemporarySubInt, PhenomenonTemporarySubParam);

// Defines a parameter phenomenon's constructor, GetId, Clone and ResultData.
#define PHENOMENON_PARAM_DEFINE(T, Base, param, id)            \
    T::T(int amount, int time) : Base(amount, time, param) {} \
    PHENOMENON_DEFINE(T, id)                                  \
    ParamResult* T::ResultData(PhenomenonResult* out) {       \
        return (ParamResult*)&out->mValue;                    \
    }

// Passes a float through an inline. Some callers of PhenomenonInterp
// (PhenomenonSealLetters, MindRate) need it around x: the temporary makes x
// get the original's float register.
inline f32 PhenomenonInterpArg(f32 v) {
    return v;
}

// Piecewise-linear lookup in a 4-point table (xs ascending), clamped at
// both ends.
inline f32 PhenomenonInterp(const f32* xs, const f32* ys, f32 x) {
    int i;
    for (i = 0; i < 4; i++) {
        if (x <= xs[i]) {
            break;
        }
    }
    if (i == 0) {
        return ys[i];
    }
    if (i == 4) {
        return ys[3];
    }
    f32 y1 = ys[i];
    f32 x1 = xs[i];
    f32 y0 = ys[i - 1];
    f32 x0 = xs[i - 1];
    return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
}

// Seals the target's letters (spells), resisted by INT.
class PhenomenonSealLetters : public Phenomenon {
public:
    PhenomenonSealLetters(u16 letters, int resist, s16 kind);
    PHENOMENON_DECLARE();
    /* 0x10 */ u16 mLetters;
    /* 0x12 */ s16 mKind;
    /* 0x14 */ int mResist;
};

// Kills the target outright, resisted by INT (mResist 100000: certain,
// except for a few creature kinds).
class PhenomenonDeath : public Phenomenon {
public:
    PhenomenonDeath(int resist, s16 power);
    PHENOMENON_DECLARE();
    /* 0x10 */ int mResist;
};

// A weighted choice of up to three values (PhenomenonCondition.cpp).
// Placeholder names.
struct AttackInfo {
    AttackInfo() { mWeights[0] = mWeights[1] = mWeights[2] = 0; }
    AttackInfo(s16 v0, s8 w0) {
        mValues[0] = v0;
        mWeights[0] = w0;
        mWeights[1] = mWeights[2] = 0;
    }
    AttackInfo(s16 v0, s8 w0, s16 v1, s8 w1, s16 v2, s8 w2); // asserts w0 != 0
    s16 Choose(); // picks a value by weight

    /* 0x0 */ s16 mValues[3];
    /* 0x6 */ s8 mWeights[3];
};

// Gives the target a condition (poison, sleep...) drawn from an AttackInfo.
// Placeholder names.
class PhenomenonCondition : public Phenomenon {
public:
    PhenomenonCondition(int kind, int a, int b, const AttackInfo& info);
    PhenomenonCondition(int kind, int a, const AttackInfo& info);
    PhenomenonCondition(int kind, int a);
    PHENOMENON_DECLARE();
    virtual int GetAmount(u8 clamp) const;
    f32 Chance(int resist) const; // how likely it takes (0-1)
    bool Roll();                  // whether a cure of 0xB/0xC works
    u8 ClearAll();                // 0x1C: every condition
    u8 ClearTemporary();          // 0x1D: the ones that aren't permanent
    void ClearFirst();            // 0x1E: the first three slots
    /* 0x10 */ int mKind10;
    /* 0x14 */ int mB;
    /* 0x18 */ AttackInfo mInfo;
    /* 0x24 */ int mA;
};

// Damage of a kind (0-3: ?, physical, magic, fixed) and an element (0-4:
// none, then the four resist rates), with an optional critical hit, an
// instant-death roll and a condition. Placeholder names.
class PhenomenonDamage : public Phenomenon {
public:
    PhenomenonDamage(int type, int element, int amount, s16 power);
    PHENOMENON_DECLARE();
    virtual void ApplyAgain(PhenomenonResult* out);
    void SetCritical(u8 chance);
    void SetCondition(int kind, const AttackInfo& info, int a, int b);
    void ScaleCondition(int damage);
    int CalcDamage(int mode, u8 critical); // mode 2: the real roll

    // PhenomenonResult::mDamageFlags
    static const u8 kImmune = 1;
    static const u8 kHit = 2;
    static const u8 kCritical = 4;
    static const u8 kGuarded = 8;
    static const u8 kKilled = 0x10;

    /* 0x10 */ int mType;
    /* 0x14 */ int mElement;
    /* 0x18 */ int mAmount;
    /* 0x1C */ u8 mCritical; // percent
    /* 0x1D */ u8 mDamageFlags; // 1: ignore guard, 2: cannot miss, 4: random vs. sentinels
    /* 0x20 */ int mDeathResist;
    /* 0x24 */ int mCondKind; // 0x21: none
    /* 0x28 */ AttackInfo mCondInfo;
    /* 0x34 */ int mCondB;
    /* 0x38 */ int mCondA;
};

// The element damages (element 0-4); Apply is PhenomenonDamage's, and
// GetAmount is the damage without the random spread, up to the target's
// max HP.
#define PHENOMENON_DAMAGE_BODY()             \
    PHENOMENON_DECLARE();                    \
    virtual int GetAmount(u8 clamp) const

class PhenomenonDamageNormal : public PhenomenonDamage {
public:
    PhenomenonDamageNormal(int type, int amount, s16 power);
    PHENOMENON_DAMAGE_BODY();
};

class PhenomenonFire : public PhenomenonDamage {
public:
    PhenomenonFire(int type, int amount, s16 power);
    PHENOMENON_DAMAGE_BODY();
};

class PhenomenonWind : public PhenomenonDamage {
public:
    PhenomenonWind(int type, int amount, s16 power, u8 withCondition, int condB, const AttackInfo& info);
    PHENOMENON_DAMAGE_BODY();
};

class PhenomenonLightning : public PhenomenonDamage {
public:
    PhenomenonLightning(int type, int amount, s16 power, int condB, const AttackInfo& info);
    PHENOMENON_DAMAGE_BODY();
};

class PhenomenonCold : public PhenomenonDamage {
public:
    PhenomenonCold(int type, int amount, s16 power, int condB, const AttackInfo& info);
    PHENOMENON_DAMAGE_BODY();
};

// Defines Apply, GetAmount, GetId and Clone of an element damage.
#define PHENOMENON_DAMAGE_DEFINE(T, id)                        \
    void T::Apply(PhenomenonResult* out) {                     \
        PhenomenonDamage::Apply(out);                          \
    }                                                          \
    int T::GetAmount(u8 clamp) const {                               \
        int amount = ((T*)this)->CalcDamage(clamp ? 1 : 0, 0); \
        int max = (s16)mTarget->Base()->GetMaxHp();            \
        return amount < max ? amount : max;                    \
    }                                                          \
    PHENOMENON_DEFINE(T, id)

// Uses up an item (the backpack's imbibe feat). Placeholder names.
class PhenomenonImbibeItem : public Phenomenon {
public:
    PhenomenonImbibeItem(u16 item) : Phenomenon(0x5A, 0x21) { mItem = item; }
    PHENOMENON_DECLARE();
    /* 0x10 */ u16 mItem;
};

class PhenomenonDevilVeil : public Phenomenon {
public:
    PhenomenonDevilVeil(s16 time, s8 on);
    PHENOMENON_DECLARE();
    /* 0x10 */ s16 mTime;
    /* 0x12 */ s8 mOn;
};

// Moves the target to its zone's warp point.
// Splits the target (PhenomenonDivide.cpp; placeholder names).
class PhenomenonDivide : public Phenomenon {
public:
    PhenomenonDivide(s16 time);
    PHENOMENON_DECLARE();
    /* 0x10 */ s16 mTime;
};

// Changes the target into another model (PhenomenonTransform.cpp;
// placeholder names).
class PhenomenonTransform : public Phenomenon {
public:
    PhenomenonTransform(u8 kind, SCreature* source, SCreature* target, u16 model);
    // Apply is declared first: it is the key function, so this vtable comes
    // out before FriendKindFilterObj's (the slot order is the base's).
    virtual void Apply(PhenomenonResult* out);
    virtual int GetId();
    virtual Phenomenon* Clone() const;
    /* 0x10 */ u8 unk10;
    /* 0x12 */ u16 mModel;
    /* 0x14 */ u8 mKind14; // the technique id
};

// Duplicates an item in the target's bag for twice its price
// (PhenomenonDuplicateItem.cpp). Placeholder names.
class PhenomenonDuplicateItem : public Phenomenon {
public:
    // Inline (STechniqueFeatDuplicateItem).
    PhenomenonDuplicateItem(int item) : Phenomenon(0x5A, 0x21) { mItem = item; }
    PHENOMENON_DECLARE();
    /* 0x10 */ u16 mItem;
};

// Turns a disguised creature back into its own form
// (PhenomenonRevertDisguise.cpp; the model is unused, as in
// PhenomenonTransform). Placeholder names.
class PhenomenonRevertDisguise : public Phenomenon {
public:
    PhenomenonRevertDisguise(u8 form, SCreature* source, SCreature* target, u16 model);
    PHENOMENON_DECLARE();
    /* 0x10 */ u8 mForm;
};

// Creates a capsule golem in front of the source (PhenomenonCreateGolemAce.cpp;
// placeholder names). Result mSuccess: 0 created (at mSpotX/mSpotY), 2 no
// spot, 3 spawn failed.
class PhenomenonCreateGolemAce : public Phenomenon {
public:
    PhenomenonCreateGolemAce();
    PHENOMENON_DECLARE();
};

// Moves an account player elsewhere (PhenomenonTeleTransport.cpp;
// placeholder names).
class PhenomenonTeleTransport : public Phenomenon {
public:
    PhenomenonTeleTransport(int a, int b, SAccountPlayer* player);
    PHENOMENON_DECLARE();
    void Send(PhenomenonResult* out);
    /* 0x10 */ int mA;
    /* 0x14 */ int mB;
    /* 0x18 */ SAccountPlayer* mPlayer;
};

// Curses the target (PhenomenonDevilCurse.cpp; placeholder names).
class PhenomenonDevilCurse : public Phenomenon {
public:
    PhenomenonDevilCurse();
    PHENOMENON_DECLARE();
    void Curse(PhenomenonResult* out); // raises the target's curse gauge
    void Cure(PhenomenonResult* out);  // heals a cursed target
};

class PhenomenonWarp : public Phenomenon {
public:
    PhenomenonWarp();
    PHENOMENON_DECLARE();
};

class PhenomenonField : public Phenomenon {
public:
    PhenomenonField(u8 field, s8 arg1, s8 arg2) : Phenomenon(0x5A, 0x21) {
        mField = field;
        mArg1 = arg1;
        mArg2 = arg2;
    }
    PHENOMENON_DECLARE();
    /* 0x10 */ u8 mField;
    /* 0x11 */ s8 mArg1;
    /* 0x12 */ s8 mArg2;
};

// A zone jump-out tool's jump (PhenomenonZoneJumpOut.cpp; used by
// SToolZoneJumpOut). Placeholder names.
class PhenomenonZoneJumpOut : public Phenomenon {
public:
    PhenomenonZoneJumpOut(int kind, struct SToolZoneJumpOut* item, int arg);
    PHENOMENON_DECLARE();
    // Sets out->mSuccess: 0 when the jump can be made (placeholder).
    void Check(PhenomenonResult* out);
    // A free spot next to creature (placeholder).
    u8 FindJumpSpot(SCreature* creature, Vec2* out);
    /* 0x10 */ int mJumpKind; // 0-6
    /* 0x14 */ struct SToolZoneJumpOut* mItem;
    /* 0x18 */ int mArg;
};

// Calls a creature of the zone to the caller.
class PhenomenonCallEnemy : public Phenomenon {
public:
    PhenomenonCallEnemy(SCreature* caller, u16 id, s8 near);
    PHENOMENON_DECLARE();
    /* 0x10 */ SCreature* mCaller;
    /* 0x14 */ u16 mCalledId;
    /* 0x16 */ s8 mNear;
};

class PhenomenonThroughWall : public Phenomenon {
public:
    PhenomenonThroughWall(Vec2* to);
    PHENOMENON_DECLARE();
    /* 0x10 */ Vec2 mTo; // __float_min when there is nowhere to go
};

// Copies one of the target's parameters (0 STR, 1 AGI, 2 INT) to the source.
class PhenomenonCopyStatus : public Phenomenon {
public:
    PhenomenonCopyStatus(int param);
    PHENOMENON_DECLARE();
    /* 0x10 */ int mParam;
};

class PhenomenonSummonSubPlayer : public Phenomenon {
public:
    PhenomenonSummonSubPlayer(int item);
    PHENOMENON_DECLARE();
    /* 0x10 */ int mItem; // 0x84-0x89
};

class PhenomenonHealHp : public Phenomenon {
public:
    PhenomenonHealHp(s16 amount, s16 power);
    PHENOMENON_DECLARE();
    /* 0x10 */ s16 mAmount;
    /* 0x12 */ s8 mNoHarm;
};

class PhenomenonHealPow : public Phenomenon {
public:
    PhenomenonHealPow(int amount);
    PHENOMENON_DECLARE();
    virtual u8 V14();
    /* 0x10 */ s16 mAmount;
    /* 0x12 */ s8 unk12;
};

// Drains power, unless the target's INT reaches mResist.
class PhenomenonDamagePow : public Phenomenon {
public:
    PhenomenonDamagePow(int amount, int resist);
    PHENOMENON_DECLARE();
    /* 0x10 */ int mAmount;
    /* 0x14 */ int mResist;
};

// Swaps the HP of the source and the target.
class PhenomenonExchangeLife : public Phenomenon {
public:
    PhenomenonExchangeLife();
    PHENOMENON_DECLARE();
};

// Pushes the target back to mTo, facing away from it.
class PhenomenonRetreat : public Phenomenon {
public:
    PhenomenonRetreat(const Vec2& to);
    PhenomenonRetreat();
    PHENOMENON_DECLARE();
    /* 0x10 */ Vec2 mTo;
    /* 0x18 */ u8 mValid;
};

class PhenomenonRedirectCreature : public Phenomenon {
public:
    PhenomenonRedirectCreature(const Vec2& to);
    PhenomenonRedirectCreature();
    PHENOMENON_DECLARE();
    /* 0x10 */ Vec2 mTo;
    /* 0x18 */ u8 mValid;
};

// Puts the target at mTo, facing mFacing.
class PhenomenonMoveLocDir : public Phenomenon {
public:
    PhenomenonMoveLocDir(const Vec2& to, const f32& facing);
    PhenomenonMoveLocDir();
    PHENOMENON_DECLARE();
    /* 0x10 */ Vec2 mTo;
    /* 0x18 */ f32 mFacing;
    /* 0x1C */ u8 mValid;
};

class PhenomenonTransfer : public Phenomenon {
public:
    PhenomenonTransfer(const Vec2& to, const f32& facing);
    PhenomenonTransfer();
    PHENOMENON_DECLARE();
    /* 0x10 */ Vec2 mTo;
    /* 0x18 */ f32 mFacing;
    /* 0x1C */ u8 mValid;
};

// Experience (and money) given to a player.
class PhenomenonAddExp : public Phenomenon {
public:
    PhenomenonAddExp(int exp);
    PHENOMENON_DECLARE();
    virtual u8 V14();
    /* 0x10 */ int mExp;
    /* 0x14 */ s8 unk14;
};

class PhenomenonAddExpMoney : public PhenomenonAddExp {
public:
    PhenomenonAddExpMoney(int exp, int money);
    PHENOMENON_DECLARE();
    virtual u8 V14();
    /* 0x18 */ int mMoney;
};

// Drains HP from the target to the source; the chance rises with the
// source's INT over the target's. Placeholder names.
class PhenomenonAbsorbLife : public Phenomenon {
public:
    PhenomenonAbsorbLife(int amount);
    virtual void Apply(PhenomenonResult* out);
    int CalcAmount(int mode); // mode >= 1: with the target's resist rate
    virtual void ApplyQuiet(PhenomenonResult* out);
    virtual int GetAmount(u8 clamp) const;
    virtual Phenomenon* Clone() const;
    virtual int GetId();
    /* 0x10 */ int mAmount;
};

// Drains power from the target to the source. Placeholder names.
class PhenomenonAbsorbPow : public Phenomenon {
public:
    PhenomenonAbsorbPow(int amount);
    virtual void Apply(PhenomenonResult* out);
    virtual void ApplyQuiet(PhenomenonResult* out);
    virtual int GetAmount(u8 clamp) const; // the chance in percent
    virtual Phenomenon* Clone() const;
    virtual int GetId();
    /* 0x10 */ int mAmount;
};

class PhenomenonDemilitarize : public Phenomenon {
public:
    PhenomenonDemilitarize();
    PHENOMENON_DECLARE();
};

class PhenomenonStealItem : public Phenomenon {
public:
    PhenomenonStealItem(int chance);
    PHENOMENON_DECLARE();
    /* 0x10 */ int mChance;
};

class PhenomenonStealMoney : public Phenomenon {
public:
    PhenomenonStealMoney(int chance);
    PHENOMENON_DECLARE();
    /* 0x10 */ int mChance;
};

// The source's INT over the target's, through a table (PhenomenonDamage.cpp).
f32 MindRate(SCreature* source, SCreature* target);

// A blow that knocks the target away (PhenomenonBlow.cpp, alone 0xD4CB8;
// placeholder names).
class PhenomenonBlow : public Phenomenon {
public:
    PhenomenonBlow(int id, f32 distance, int attack, int type, int kind);
    PHENOMENON_DECLARE();
    virtual int GetAmount(u8 clamp) const;

    /* 0x10 */ int mId;       // reported back (the technique)
    /* 0x14 */ f32 mDistance; // < 0: pulls the target closer
    /* 0x18 */ int mAttack;   // < 0: no damage
    /* 0x1C */ int mType;     // the damage type (1 is not allowed)
    /* 0x20 */ int mKind;     // 0: a normal attack, 2: wind
};

// A punch that knocks the target back along the line from the source.
class PhenomenonStrokeBlow : public Phenomenon {
public:
    PhenomenonStrokeBlow(int attack, s16 power, f32 distance);
    PHENOMENON_DECLARE();
    virtual int GetAmount(u8 clamp) const;

    /* 0x10 */ int mAttack;
    /* 0x14 */ u8 mCritical;
    /* 0x18 */ f32 mDistance; // how far it knocks the target back
};

#endif
