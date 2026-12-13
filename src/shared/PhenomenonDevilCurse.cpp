// Curses the target: raises its curse gauge (the charge at V88) by a chance
// from the source's and the target's best of mind and agility; a target
// whose gauge is already set is cured instead. Placeholder names.
#include "game/HostRodata.h"
#include "game/Phenomenon.h"
#include "game/HostMsg.h"
#include "game/StateS.h"
#include "game/Random.h"

extern "C" f32 fn_8001AB40(Random* r, f32 range);
extern "C" double pow(double x, double y);
extern "C" double floor(double x);
extern "C" double ceil(double x);

// The charge a creature's V88 returns (unk_00BD10.cpp; placeholders).
u8 HostBD10(u8* charge);              // set
u16 HostBD40(void* charge);           // the value
void HostBD48(int charge, u16 value); // adds, up to 100
u16 HostBD80(void* charge);           // the value
void HostBD88(void* charge, u16 add); // adds, up to 10000

int BestOfMindAgility(SCreature* c);
static inline f32 PowF(f32 x, f32 y) {
    return pow(x, y);
}
static inline f32 FloorF(f32 x) {
    return floor(x);
}
static inline f32 CeilF(f32 x) {
    return ceil(x);
}

PhenomenonDevilCurse::PhenomenonDevilCurse() : Phenomenon(0x5A, 0x21) {}

void PhenomenonDevilCurse::Apply(PhenomenonResult* out) {
    if (mTarget->V88() == 0) {
        Phenomenon::Apply(out);
        out->mFlags |= 1;
    } else if (HostBD10((u8*)mTarget->V88())) {
        Cure(out);
    } else {
        Curse(out);
    }
}

void PhenomenonDevilCurse::Curse(PhenomenonResult* out) {
    Phenomenon::Apply(out);
#ifdef MODULE_SERVER
    u16 total;
    u16 id;
    int chance;
    u16 before;
#else
    int chance;
    u16 before;
    u16 total;
    u16 id;
#endif
    if (mSource) {
        f32 spread = fn_8001AB40(&lbl_801ACAA4, 2.0f);
        f32 p = pow((f32)BestOfMindAgility(mSource) / (f32)BestOfMindAgility(mTarget), 0.8f);
        f32 v = 23.0f * p + spread;
        int n = v >= 0.0f ? FloorF(0.5f + v) : CeilF(v - 0.5f);
        n = n < 100 ? n : 100;
        chance = n > 0 ? n : 0;
    } else {
        chance = 100;
    }
    before = HostBD40(mTarget->V88());
    if (before == 100) {
        if (ToAccountPlayer(mTarget)->mBusy >= 0 || ToAccountPlayer(mTarget)->mBusy == -2) {
            out->mFlags |= 1;
        }
        return;
    }
    HostBD48((int)mTarget->V88(), chance);
    out->mHalf8 = chance;
    *(u16*)&out->mBytes[2] = HostBD40(mTarget->V88());
    if (*(u16*)&out->mBytes[2] == 100) {
        if (mTarget->mType != 0x8011) {
            HANG();
        }
        ToAccountPlayer(mTarget)->SetBusy(mSource, 30);
    }
    if (mSource) {
        if (!(mSource->mType & 0x10)) {
            HANG();
        }
        HostBD88(mSource->V88(), HostBD40(mTarget->V88()) - before);
        HostSendEscaped(WorldKeyB(mSource));
        total = HostBD80(mSource->V88());
        id = mSource->mId & 0xFFFF;
        if (BeginHostMsg(0x21B)) {
            HostWriteU16(id);
            HostWriteU16(total);
            EndHostMsg();
        }
    }
}

void PhenomenonDevilCurse::Cure(PhenomenonResult* out) {
    s16 power = VariantB(0x86, mTarget->unk2);
    PhenomenonHealHp* heal = new PhenomenonHealHp(100, power);
    heal->mNoHarm = 1;
    mTarget->Receive(heal, out, mSource);
    delete heal;
}

// The mind through an inline (it keeps the creature and the mind apart).
static inline int MindOf(SCreature* c) {
    return c->Base()->GetMind();
}

int BestOfMindAgility(SCreature* c) {
    int best = MindOf(c);
    int agility = c->Base()->GetAgility();
    if ((u8)agility > (u8)best) {
        best = agility;
    }
    return (u8)best;
}

PHENOMENON_DEFINE(PhenomenonDevilCurse, 0x37)
