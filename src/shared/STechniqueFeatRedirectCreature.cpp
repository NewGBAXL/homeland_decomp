// A technique (feat or spell) on the host. Placeholder names.
#include "game/STechnique.h"
#include "game/StateCC.h"

// Unreferenced (a file static common to many units).
static const u32 sUnused[4] = {0, 0, 6, 0};

// Makes the target walk to a spot behind the owner.
STECHNIQUE_CLASS(STechniqueFeatRedirectCreature);

static u8 FindRedirectSpot(SCreature* owner, SCreature* target, Vec2* out);

STechniqueFeatRedirectCreature::STechniqueFeatRedirectCreature(int id, int kind, u16 target)
    : STechnique(id, kind, target) {}

void STechniqueFeatRedirectCreature::Execute(SCreature* owner, s16* time) {
    Broadcast(owner);
    *time = VariantB(0x72, owner->unk2);
}

static void OnRedirectEnd(SCreature* creature);

void STechniqueFeatRedirectCreature::ApplyTo(SCreature* owner, SCreature* target, TechniqueMsg* msg) {
    PhenomenonRedirectCreature* phenomenon;
    owner->OnTechniqueTarget(target);
    PhenomenonResult result;
    result.mFlags = 0;
    result.mDamageResult = 0;
    Vec2 spot;
    if (FindRedirectSpot(owner, target, &spot)) {
        phenomenon = new PhenomenonRedirectCreature(spot);
    } else {
        phenomenon = new PhenomenonRedirectCreature();
    }
    if (phenomenon) {
        owner->Receive(phenomenon, &result, owner);
        if (result.mCondition == 0) {
            s16 time = VariantB(0x72, owner->unk2);
            owner->SetNoWarp(time, OnRedirectEnd);
            owner->OnEscaped();
            owner->StartMove(new (owner) MoveAlgorithmTowardCreature(owner, target, 100000.0f, 0.5f));
        }
        msg->Add(&result);
        delete phenomenon;
    }
}

static void OnRedirectEnd(SCreature* creature) {}

// Whether there is a spot to redirect the target to (the script builtins).
u8 CanRedirect(SCreature* owner, SCreature* target) {
    Vec2 spot;
    return FindRedirectSpot(owner, target, &spot) != 0;
}

// FindSpot's search state (as in Creature_2.cpp).
struct SpotState {
    /* 0x00 */ Vec2 mPos;
    /* 0x08 */ u8 mOutside;
    /* 0x0C */ u32 mRing;
    /* 0x10 */ u32 mStep;
    /* 0x14 */ s8 mRestart;
    /* 0x15 */ s8 mOtherSide;
};

static u8 FindRedirectSpot(SCreature* owner, SCreature* target, Vec2* out) {
    SpotSearch search;
    SpotState st;
    f32 angle;
    search.mZone = owner->mZone;
    search.mPos = owner->mPos;
    search.mDistance = 30.0f * owner->Base()->WalkSpeed(0);
    AngleBetween(&angle, owner->Base(), target->Base());
    search.mAngle = angle;
    search.mSpread = 7.5 * owner->Base()->WalkSpeed(0);
    search.mStep = 0.017453292f;
    search.mTries = 3;
    search.m20 = 1;
    search.m24 = 0;
    search.m28 = 0xFFFF;
    search.m2A = -1;
    st.mRestart = 1;
    if (FindSpot(owner, &search, &st.mPos)) {
        *out = st.mPos;
        return 1;
    }
    return 0;
}
