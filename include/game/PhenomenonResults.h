#ifndef GAME_PHENOMENONRESULTS_H
#define GAME_PHENOMENONRESULTS_H

#include "types.h"
#include "game/common.h"

// What a phenomenon reports about its target, by kind. The host fills a
// PhenomenonResult (Phenomenon.h) and sends it to the clients, which read it
// back as an ActionTarget (StateCC.h, CAbio_2.cpp): the same 8-byte header
// (kind = the phenomenon's GetId, the creature's ID, flags) and then the data
// below. Offsets count from the start of the result, header included. Both
// sides view the result through these structs. Placeholder names.

// PhenomenonAddExp (0x13) and PhenomenonAddExpMoney (0x14).
struct AddExpResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ int mExp;
    /* 0x0C */ int mTotalExp;
    /* 0x10 */ s16 mHp;
    /* 0x12 */ s16 mPower;
    /* 0x14 */ int mMoney; // AddExpMoney only
    /* 0x18 */ int mTotalMoney;
};

// PhenomenonExchangeLife (0xB): the target's and the source's HP swapped.
struct ExchangeLifeResult {
    /* 0x0 */ u8 unk0[8];
    /* 0x8 */ u16 mSourceId;
    /* 0xA */ s16 mSourceHp;
    /* 0xC */ s16 mTargetHp;
    /* 0xE */ s16 mOldSourceHp;
    /* 0x10 */ s16 mOldTargetHp;
};

// PhenomenonAbsorbLife (0xA) and PhenomenonAbsorbPow (0xC): drained from the
// target, gained by the source.
struct AbsorbResult {
    /* 0x00 */ u8 unk0[7];
    /* 0x07 */ u8 mDamageResult;
    /* 0x08 */ int mAmount;
    /* 0x0C */ u16 mSourceId;
    /* 0x0E */ s16 mTargetValue;
    /* 0x10 */ s16 mSourceValue;
    /* 0x12 */ s8 mSuccess; // the client tests it as a signed byte
};

// Where a moved creature ended up (PhenomenonTransfer 0x29, PhenomenonRetreat
// 0x2A, PhenomenonRedirectCreature, PhenomenonMoveLocDir).
struct MoveResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ Vec2 mPos;
    /* 0x10 */ f32 mFacing;
    /* 0x14 */ u8 mFailed;
    /* 0x15 */ u8 mReason; // Transfer (placeholder)
};

// PhenomenonBlow (0x27): knocked back, hurt, or neither.
struct KnockResult {
    /* 0x00 */ u8 unk0[7];
    /* 0x07 */ u8 mDamageResult;
    /* 0x08 */ Vec2 mPos;      // where the target ended up
    /* 0x10 */ s16 mDamage;
    /* 0x12 */ s16 mHp;
    /* 0x14 */ s16 mSteps;     // how far it was moved
    /* 0x16 */ u8 mId;
    /* 0x17 */ u8 mCondition;  // 0x21: none
    /* 0x18 */ u8 m18;
    /* 0x19 */ u8 mFlags;      // BlowResult::kMoved, kHit; 4: immune
    /* 0x1A */ s8 mMoves;      // 0 for the creatures that stay put (signed: the client tests it so)
};

// PhenomenonStrokeBlow (0x28; also filled by PhenomenonBlow's helpers).
struct BlowResult {
    /* 0x00 */ u8 unk0[7];
    /* 0x07 */ u8 mDamageResult;
    /* 0x08 */ Vec2 mPos;       // where the target ended up
    /* 0x10 */ s16 mDamage;
    /* 0x12 */ s16 mHp;
    /* 0x14 */ s16 mSteps;      // how far it was knocked back
    /* 0x16 */ u8 mDamageFlags; // PhenomenonDamage::k*
    /* 0x17 */ u8 mFlags;       // kMoved, kHit
    /* 0x18 */ u8 mCondition;

    // mFlags (weak .rodata bytes, kept in PhenomenonBlow's unit).
    static const u8 kMoved = 1;
    static const u8 kHit = 2;
};

// PhenomenonDoppelganger (0x38): where the target stood, the direction the
// copies were placed in and their IDs (0xFFFF: none).
struct DoppelgangerResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ Vec2 mPos;
    /* 0x10 */ f32 mDir;
    /* 0x14 */ u16 mCopies[3];
};

// The kinds below are filled through PhenomenonResult's generic fields on the
// host (mValue at 0x8, mValueC at 0xC, mBytes, mFailed...); these views give
// each kind's fields their meaning, typed as the client reads them.

// PhenomenonStealMoney (0xD).
struct StealMoneyResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ int mAmount;
    /* 0x0C */ int mTotalMoney; // the target's money afterwards
    /* 0x10 */ u8 mFailed;
};

// PhenomenonStealItem (0xE).
struct StealItemResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u16 mItem;
    /* 0x0A */ u8 mResult; // 0: stolen; 1, 2: failed
};

// PhenomenonDemilitarize (0xF): an equipped item knocked off.
struct DemilitarizeResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u8 mSlot; // the equipment slot (ItemSubtype)
    /* 0x09 */ u8 mFailed;
};

// PhenomenonHealHp (0x10; negative: hurt), PhenomenonHealPow (0x15) and
// PhenomenonDamagePow (0x17): the amount and the new HP or power.
struct HealResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ int mAmount;
    /* 0x0C */ int mTotal;
};

// PhenomenonHealHpComplete (0x11) and PhenomenonHealPowComplete (0x16): the
// new HP or power. PhenomenonHealHpPowComplete (0x12) adds the new power.
struct HealCompleteResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ int mTotal;
    /* 0x0C */ int mPower; // 0x12 only
};

// The kinds that only report whether they worked: PhenomenonRevival (0x19),
// PhenomenonRevealForce (0x23), PhenomenonDevilVeil (0x3E, whether it is now
// on).
struct SuccessResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ s8 mSuccess;
};

// PhenomenonSealLetters (0x25): the letters sealed (0: none).
struct SealLettersResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u16 mSealed;
};

// PhenomenonImbibeItem (0x2E).
struct ImbibeItemResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u16 mItem;
};

// PhenomenonTransform (0x30).
struct TransformResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ s16 mModel;
    /* 0x0A */ u8 mKind;
    /* 0x0B */ s8 mFailed;
};

// PhenomenonPlasmaDash (0x34): where the dash ended and the facing there.
struct PlasmaDashResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ s8 mSuccess;
    /* 0x0C */ f32 mFacing;
    /* 0x10 */ Vec2 mPos;
};

// PhenomenonCreateGolemAce (0x36): 0 when the golem appeared (at mSpot),
// otherwise why not.
struct GolemAceResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u8 mResult;
    /* 0x0C */ f32 mSpotX;
    /* 0x10 */ f32 mSpotY;
};

// PhenomenonDevilCurse (0x37): the chance shown and the curse level (100:
// complete).
struct DevilCurseResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u16 mChance;
    /* 0x0A */ u16 mCurse;
};

// PhenomenonTeleTransport (0x3A): 0-4, which message to show.
struct TeleTransportResult {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ u8 mResult;
};

#endif
