// Applying an action's targets on the client (alone and client; the
// splitter's unit name): each kind of target has a handler, run when the
// host's action reaches the frame. Placeholder names.
// NONMATCHING: all 57 functions written (client .text 99.3%, 44 exact); the data and
// the constants (placeholders, defined elsewhere for now) are not laid out.
// Tried without success (2026-12-17):
// - fn_3_10078 (92%), fn_3_10944: an inline that fills the whole record, with
//   the text passed by reference or by value; every place for the frame in it.
// - fn_3_10944: testing flags & 4 twice instead of `end` leaves only the order
//   of the first block's stores, but scores lower (95.7).
// - fn_3_DC14, fn_3_DEDC, Apply: every order of the record's first stores.
// - fn_3_EE84: exact if fn_3_1F99C takes an s16 frame, but five functions
//   here that are exact need the int.
// - fn_3_F50C: a result view with mValues[3] and mArgs[3] gives the original's
//   instructions with other registers (93.7); no declaration order fixes them.
// - fn_3_108B0, PhenomenonResult::Write: no other optimizer pragma does better.
// Alone builds it as alone/CAbio (src/alone/CAbio.cpp includes this file):
// the same 57 functions after one host one, PhenomenonResult::Write.
#ifdef MODULE_ALONE
#include "alone/CAbio_2.h"
#endif
#include "game/StateCC.h"
#include "game/Effect.h"
#include "game/main/mpsStream.h"
#include "game/StateCCP.h"
#include "game/common.h"
#include "game/PhenomenonResults.h"

// The conditions each kind adds, with their effects.
struct ConditionKind {
    int mKind;
    int mCondition;
    int mEffect;
};
static const ConditionKind sConditionKinds[6] = {
    {0x1B, 0xD, 0xC5}, {0x1F, 0xD, 0xC6}, {0x1C, 0xE, 0xC9},
    {0x20, 0xE, 0xCA}, {0x1D, 0xF, 0xC7}, {0x21, 0xF, 0xC8},
};

#ifdef MODULE_ALONE
// What a phenomenon reports (Phenomenon.h; declared here to keep the host's
// headers out of this file). Alone only: the host writes it into its reply.
class MsgWriter;
struct PhenomenonResult {
    /* 0x0 */ int mType;
    /* 0x4 */ u16 mCreatureId;
    /* 0x6 */ u8 mFlags;
    /* 0x7 */ u8 mDamageResult;
    /* 0x8 */ u8 mData[0x14];
    void Write(MsgWriter* writer);
};
extern u8 lbl_2_data_8EC8[]; // each result type's data size (placeholder)

#pragma push
#pragma peephole off
void PhenomenonResult::Write(MsgWriter* writer) {
    u8* start = ((mpsStream*)writer)->mCur;
    mpsStream* s = (mpsStream*)writer;
    s->WriteU8(mType);
    s->WriteS16(mCreatureId);
    s->WriteU8(mFlags);
    s->WriteU8(mDamageResult);
    s->WriteData(mData, lbl_2_data_8EC8[mType]);
    if ((u32)(s->mCur - start) > 0x19) {
        while (true) {
        }
    }
}
#pragma pop
#endif

extern "C" {
void fn_800187B8(mpsStream* s, void* out, u32 size); // reads bytes (main.dol)
int sprintf(char* buf, const char* format, ...);
void fn_3_10944(u8 effect, CCreature* target, int frame); // (placeholder)
void fn_3_DB18(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_DEDC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_DFF8(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E240(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E33C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E438(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E578(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E640(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E724(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E848(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E920(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_E9DC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_EA78(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_EBF4(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_ED38(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_EDD4(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_EE84(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F038(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F0EC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F19C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F26C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F308(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_10454(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F3D8(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F50C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F680(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F6E8(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F7AC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F7B0(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_F998(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FBFC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FCBC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FD40(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FD98(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FE58(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FE80(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FF14(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FF18(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_FFA0(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_10078(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_10154(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_1029C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_102A0(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_103CC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
void fn_3_10228(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param);
}
extern const char* const gMsgBoomerangMissed;
extern const int lbl_3_rodata_268DC; // (placeholder)
void PlaySoundAt(int sound, const Vec3& pos, int volume, int a);

// Each kind's data size.
static u8 sDataSizes[0x40] = {
    0x01, 0x01, 0x10, 0x10, 0x10, 0x10, 0x10, 0x01, 0x08, 0x08, 0x0C, 0x0A, 0x0C, 0x0C, 0x04, 0x02,
    0x08, 0x04, 0x08, 0x0C, 0x14, 0x08, 0x04, 0x08, 0x0C, 0x01, 0x01, 0x02, 0x02, 0x02, 0x06, 0x02,
    0x02, 0x02, 0x06, 0x01, 0x03, 0x02, 0x02, 0x14, 0x14, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x02, 0x02,
    0x06, 0x05, 0x02, 0x01, 0x10, 0x01, 0x0C, 0x04, 0x14, 0x02, 0x01, 0x01, 0x0C, 0x0C, 0x01, 0x08,
};

void ActionTarget::Read(mpsStream* stream) {
    u8 kind;
    stream->ReadU8(&kind);
    mKind = kind;
    stream->ReadU16(&mId);
    stream->ReadU8(&mFlags);
    stream->ReadU8(&unk7);
    fn_800187B8(stream, &mMove, sDataSizes[mKind]);
}

#pragma push
#pragma optimization_level 2
void ActionTarget::Apply(CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(mId);
    if (mFlags & 4) {
        return;
    }
    if (mFlags & 2) {
        EffectParam e;
        e.mId = 0x63;
        e.unk4 = frame;
        e.unkC = 0;
        e.unk8 = 0xAE;
        e.unk10 = 0;
        e.unk14 = 0x21;
        e.unk18 = 0;
        e.unkC = (int)"";
        e.unk8 = 0xAF;
        target->StartEffect(&e);
    }
    if (mFlags & 1) {
        EffectParam e;
        e.mId = 0x64;
        e.unk4 = frame;
        e.unk8 = lbl_3_rodata_268DC;
        target->StartEffect(&e);
        return;
    }
    switch (mKind) {
    case 0x1:
        fn_3_DB18(this, actor, frame, param);
        break;
    case 0x2:
        fn_3_DEDC(this, actor, frame, param);
        break;
    case 0x5:
        fn_3_DFF8(this, actor, frame, param);
        break;
    case 0x4:
        fn_3_E240(this, actor, frame, param);
        break;
    case 0x6:
        fn_3_E33C(this, actor, frame, param);
        break;
    case 0x3:
        fn_3_E438(this, actor, frame, param);
        break;
    case 0x8:
    case 0x9:
        fn_3_E578(this, actor, frame, param);
        break;
    case 0xa:
        fn_3_E640(this, actor, frame, param);
        break;
    case 0xb:
        fn_3_E724(this, actor, frame, param);
        break;
    case 0xc:
        fn_3_E848(this, actor, frame, param);
        break;
    case 0xd:
        fn_3_E920(this, actor, frame, param);
        break;
    case 0xe:
        fn_3_E9DC(this, actor, frame, param);
        break;
    case 0xf:
        fn_3_EA78(this, actor, frame, param);
        break;
    case 0x10:
        fn_3_EBF4(this, actor, frame, param);
        break;
    case 0x11:
        fn_3_ED38(this, actor, frame, param);
        break;
    case 0x12:
        fn_3_EDD4(this, actor, frame, param);
        break;
    case 0x13:
        fn_3_EE84(this, actor, frame, param);
        break;
    case 0x14:
        fn_3_F038(this, actor, frame, param);
        break;
    case 0x19:
    case 0x1a:
        fn_3_F0EC(this, actor, frame, param);
        break;
    case 0x15:
        fn_3_F19C(this, actor, frame, param);
        break;
    case 0x16:
        fn_3_F26C(this, actor, frame, param);
        break;
    case 0x17:
        fn_3_F308(this, actor, frame, param);
        break;
    case 0x24:
        fn_3_10454(this, actor, frame, param);
        break;
    case 0x1b:
    case 0x1c:
    case 0x1d:
    case 0x1f:
    case 0x20:
    case 0x21:
        fn_3_F3D8(this, actor, frame, param);
        break;
    case 0x1e:
    case 0x22:
        fn_3_F50C(this, actor, frame, param);
        break;
    case 0x23:
        fn_3_F680(this, actor, frame, param);
        break;
    case 0x25:
        fn_3_F6E8(this, actor, frame, param);
        break;
    case 0x26:
        fn_3_F7AC(this, actor, frame, param);
        break;
    case 0x27:
        fn_3_F7B0(this, actor, frame, param);
        break;
    case 0x28:
        fn_3_F998(this, actor, frame, param);
        break;
    case 0x29:
        fn_3_FBFC(this, actor, frame, param);
        break;
    case 0x2a:
        fn_3_FCBC(this, actor, frame, param);
        break;
    case 0x2e:
        fn_3_FD40(this, actor, frame, param);
        break;
    case 0x30:
        fn_3_FD98(this, actor, frame, param);
        break;
    case 0x31:
        fn_3_FE58(this, actor, frame, param);
        break;
    case 0x32:
        fn_3_FE80(this, actor, frame, param);
        break;
    case 0x33:
        fn_3_FF14(this, actor, frame, param);
        break;
    case 0x34:
        fn_3_FF18(this, actor, frame, param);
        break;
    case 0x36:
        fn_3_FFA0(this, actor, frame, param);
        break;
    case 0x37:
        fn_3_10078(this, actor, frame, param);
        break;
    case 0x3a:
        fn_3_10154(this, actor, frame, param);
        break;
    case 0x3c:
        fn_3_1029C(this, actor, frame, param);
        break;
    case 0x3d:
        fn_3_102A0(this, actor, frame, param);
        break;
    case 0x3e:
        fn_3_103CC(this, actor, frame, param);
        break;
    case 0x3f:
        fn_3_10228(this, actor, frame, param);
        break;
    default: {
        char text[0x100];
        sprintf(text, "execute\x82\xaa\x91\xce\x89\x9e\x82\xb5\x82\xc8\x82\xa2Phenomenon\x82\xc5\x82\xb7\x81\x42_type:%d", mKind);
        while (true) {
        }
    }
    }
    fn_3_10944(unk7, target, frame);
}
#pragma pop

u8 ActionTarget::IsHit() {
    if ((unkA.unkD & 4) || (unkA.unkD & 0x10)) {
        return 1;
    }
    return 0;
}

// A boomerang that missed: says so and plays its sound.
void ActionTarget::Trigger(CCreature* actor) {
    if (unkA.unkD & 4) {
        FloatText* ft = &actor->mFloatText;
        ft->ShowDefault(gMsgBoomerangMissed);
        PlaySoundAt(0x66, actor->GetPosition(), 100, 0);
    }
}

extern "C" {
void fn_3_1F928(CCreature* c, s16 a, int frame);                          // (CCreature.cpp)
void fn_3_24114(CCreature* c, CCreature* actor, int shown, s16 amount, int frame, int a); // takes the damage
void fn_3_20310(CCreature* c, int element, int frame);                     // the element's effect
}

// The damage figure's effect (kind 0x61), shown value and element filled in
// by the caller.
// What EffectParam(0x63, 0x21) sets, on an existing record.
static inline void InitCondition(EffectParam& e) {
    e.mId = 0x63;
    e.unk8 = 0xAE;
    e.unkC = 0;
    e.unk10 = 0;
    e.unk14 = 0x21;
    e.unk18 = 0;
}

// The same two, with the frame set right after the kind.
static inline void InitCondition(EffectParam& e, int frame) {
    e.mId = 0x63;
    e.unk4 = frame;
    e.unk8 = 0xAE;
    e.unkC = 0;
    e.unk10 = 0;
    e.unk14 = 0x21;
    e.unk18 = 0;
}

static inline void InitDamage(EffectParam& e, int frame) {
    e.mId = 0x61;
    e.unk4 = frame;
    e.unk8 = 0x9E;
    e.unkC = 0;
    e.unk10 = 0x21;
}

static inline void InitDamage(EffectParam& e) {
    e.mId = 0x61;
    e.unk8 = 0x9E;
    e.unkC = 0;
    e.unk10 = 0x21;
}

// The damage taken: the creature takes it, and its element shows.
static inline void TakeDamage(ActionTarget* t, CCreature* target, CCreature* actor, int frame) {
    fn_3_24114(target, actor, t->unkA.unk8, (s16)t->unkA.unk4, frame, 1);
    if (t->unkA.unkC != 0x21) {
        fn_3_20310(target, t->unkA.unkC, frame);
    }
}

// Kind 1: a creature knocked down (the 0x33 technique also shows its effect).
static inline void StartBound(CCreature* target, int frame) {
    EffectParam e;
    e.unk4 = frame;
    InitCondition(e);
    e.unk8 = 0xD8;
    target->StartEffect(&e);
    fn_3_1F928(target, 0, (s16)(frame + 20));
}

static inline void StartUnbound(CCreature* target, int frame) {
    EffectParam e;
    e.unk4 = frame;
    e.mId = 0x64;
    e.unk8 = lbl_3_rodata_268DC;
    target->StartEffect(&e);
}

// The down flag is a signed byte at 0x8 (TD comes later in this file).
extern "C" void fn_3_DB18(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    if (param->a == 2 && param->b == 0x33) {
        if (*(s8*)((u8*)t + 8)) {
            StartBound(target, frame);
        } else {
            StartUnbound(target, frame);
        }
    } else if (*(s8*)((u8*)t + 8)) {
        fn_3_1F928(target, 0, frame);
    }
}

// Turns the target to face the actor, unless it is locked.
static inline void FaceActor(CCreature* target, CCreature* actor) {
    const Vec2* to = &actor->mPos;
    u8 moved = 0;
    if (target->mPos.x != to->x || target->mPos.y != to->y) {
        moved = 1;
    }
    if (moved) {
        f32 angle;
        fn_800087E0(&angle, &target->mPos, to);
        if (!(((u8*)target)[0x23] & 0x10)) {
            target->mFacing = angle;
        }
    }
}

// The damage shown for a hit (or a miss, a dodge or a guard).
extern "C" void fn_3_DC14(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    u8 flags = t->unkA.unkD;
    int shown = t->unkA.unk8;
    u32 missed = (flags >> 4) & 1;
    if (missed) {
        shown = -1;
    }
    if (flags & 1) {
        shown = -2;
    }
    EffectParam e;
    if (missed) {
        InitDamage(e);
        e.unk8 = 0xAB;
        e.unkC = shown;
        e.unk10 = t->unkA.unkC;
        e.unk4 = frame;
    } else if (t->mFlags & 2) {
        InitDamage(e);
        e.unk8 = 0x9F;
        e.unkC = shown;
        e.unk10 = t->unkA.unkC;
    } else if (flags & 2) {
        InitDamage(e);
        e.unkC = shown;
        e.unk10 = t->unkA.unkC;
        if (t->unkA.unkD & 8) {
            if (actor) {
                FaceActor(target, actor);
            }
            e.unk8 = 0xAC;
        } else {
            switch (t->mKind) {
            case 2:
                e.unk8 = 0x9E;
                break;
            case 3:
                e.unk8 = 0xA7;
                break;
            case 6:
                e.unk8 = 0xA5;
                break;
            case 4:
                e.unk8 = 0xA6;
                break;
            case 5:
                e.unk8 = 0xA4;
                break;
            }
        }
    } else {
        if ((flags & 8) && actor) {
            FaceActor(target, actor);
        }
        e.mId = 0x62;
        f32 angle;
        AngleBetween(&angle, target, actor);
        e.unk4 = frame;
        *(f32*)&e.unk8 = angle;
    }
    e.unk4 = frame;
    target->StartEffect(&e);
    TakeDamage(t, target, actor, frame);
}

// Kind 2: a plain hit.
extern "C" void fn_3_DEDC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    if (t->unkA.unk0 == 1) {
        fn_3_DC14(t, actor, frame, param);
        return;
    }
    int shown = t->unkA.unk8;
    u32 hidden = t->unkA.unkD & 1;
    if (hidden) {
        shown = -2;
    }
    u8 show = 1;
    if (hidden && param->a == 5) {
        show = 0;
    }
    if (show) {
        EffectParam e;
        InitDamage(e);
        e.unk8 = 0x9E; // set again (the original stores it twice)
        e.unkC = shown;
        e.unk10 = t->unkA.unkC;
        e.unk4 = frame;
        target->StartEffect(&e);
    }
    TakeDamage(t, target, actor, frame);
}

// Kind 5: a technique's hit, shown by the technique.
extern "C" void fn_3_DFF8(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    if (t->unkA.unk0 == 1) {
        fn_3_DC14(t, actor, frame, param);
        return;
    }
    int shown = t->unkA.unk8;
    if (t->unkA.unkD & 1) {
        shown = -2;
    }
    int type = 0;
    switch (param->a) {
    case 1:
    case 3:
        switch (param->b) {
        case 0xBA:
        case 0xBD:
        case 0xBE:
        case 0xF2:
        case 0xF3:
            type = 1;
            break;
        case 0xBB:
            type = 2;
            break;
        case 0x97:
        case 0xBC:
            type = 3;
            break;
        case 0x83:
            type = 4;
            break;
        }
        break;
    }
    CCreature* target = FindCreature(t->mId);
    EffectParam e;
    if (type == 4) {
        e.unk4 = frame;
        e.mId = 0x69;
        e.unk8 = 0x9E;
        e.unkC = 0;
        e.unk10 = 0x21;
        e.unkC = shown;
        e.unk10 = t->unkA.unkC;
        e.unk8 = 0xA0;
        *(f32*)((u8*)&e + 0x14) = 2.0f;
        *(f32*)((u8*)&e + 0x18) = 0.2f;
        *(s16*)((u8*)&e + 0x1C) = 30;
    } else {
        e.unk4 = frame;
        InitDamage(e);
        e.unkC = shown;
        e.unk10 = t->unkA.unkC;
        switch (type) {
        case 0:
            e.unk8 = 0xA4;
            break;
        case 1:
            e.unk8 = 0xA1;
            break;
        case 2:
            e.unk8 = 0xA2;
            break;
        case 3:
            e.unk8 = 0xA3;
            break;
        case 5:
            e.unk8 = 0xAC;
            break;
        }
    }
    target->StartEffect(&e);
    TakeDamage(t, target, actor, frame);
}

// A field of the target's data, by offset from the target (placeholder for
// the union members not yet named).
#define TD(t, T, off) (*(T*)((u8*)(t) + (off)))

extern const int lbl_3_rodata_2691C; // (placeholder)

// Kinds 4 and 6: hits shown as 0xA6 and 0xA5.
static inline void ShowHit(ActionTarget* t, CCreature* target, CCreature* actor, int frame, int kind) {
    int shown = t->unkA.unk8;
    if (t->unkA.unkD & 1) {
        shown = -2;
    }
    EffectParam e;
    InitDamage(e, frame);
    e.unk8 = kind;
    e.unkC = shown;
    e.unk10 = t->unkA.unkC;
    target->StartEffect(&e);
    TakeDamage(t, target, actor, frame);
}

extern "C" void fn_3_E240(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    if (t->unkA.unk0 == 1) {
        fn_3_DC14(t, actor, frame, param);
        return;
    }
    ShowHit(t, target, actor, frame, 0xA6);
}

extern "C" void fn_3_E33C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    if (t->unkA.unk0 == 1) {
        fn_3_DC14(t, actor, frame, param);
        return;
    }
    ShowHit(t, target, actor, frame, 0xA5);
}

// Kind 3: a hit (0xA8 for techniques 0xB5-0xB9).
extern "C" void fn_3_E438(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    if (t->unkA.unk0 == 1) {
        fn_3_DC14(t, actor, frame, param);
        return;
    }
    int shown = t->unkA.unk8;
    if (t->unkA.unkD & 1) {
        shown = -2;
    }
    EffectParam e;
    InitDamage(e, frame);
    e.unkC = shown;
    e.unk10 = t->unkA.unkC;
    e.unk8 = 0xA7;
    switch (param->a) {
    case 1:
    case 3:
        switch (param->b) {
        case 0xB5:
        case 0xB6:
        case 0xB7:
        case 0xB8:
        case 0xB9:
            e.unk8 = 0xA8;
            break;
        }
        break;
    }
    target->StartEffect(&e);
    TakeDamage(t, target, actor, frame);
}

// Kinds 8 and 9: a creature drained (0xC4).
extern "C" void fn_3_E578(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    EffectParam e(0x63, 0x21);
    if (TD(t, s8, 0xE)) {
        e.unkC = lbl_3_rodata_2691C;
        e.unk10 = TD(t, int, 0x8);
        fn_3_24114(target, actor, TD(t, int, 0x8), TD(t, s16, 0xC), frame, 1);
    } else {
        e.unkC = lbl_3_rodata_268DC;
    }
    e.unk4 = frame;
    e.unk8 = 0xC4;
    target->StartEffect(&e);
}

// Kind 0xA: a creature drained by another, which gains.
extern "C" void fn_3_E640(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    AbsorbResult& r = *(AbsorbResult*)t;
    EffectParam e(0x63, 0x21);
    if (r.mSuccess) {
        e.unk8 = 0xC4;
        e.unkC = lbl_3_rodata_2691C;
        e.unk10 = r.mAmount;
        fn_3_24114(target, actor, r.mAmount, r.mTargetValue, frame, 1);
        fn_3_1F928(FindCreature(r.mSourceId), r.mSourceValue, frame);
    } else {
        e.unk8 = 0xDF;
        e.unkC = lbl_3_rodata_268DC;
    }
    e.unk4 = frame;
    target->StartEffect(&e);
}

// Up, down or level.
static inline void SetCompareKind(EffectParam& e, const s16& a, const s16& b) {
    if (a > b) {
        e.unk8 = 0xD5;
    } else if (a < b) {
        e.unk8 = 0xD6;
    } else {
        e.unk8 = 0xD7;
    }
}

// Kind 0xB: two creatures' values swapped.
extern "C" void fn_3_E724(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    ExchangeLifeResult& r = *(ExchangeLifeResult*)t;
    EffectParam e(0x63, 0x21);
    SetCompareKind(e, r.mTargetHp, r.mOldTargetHp);
    e.unk4 = frame;
    e.unkC = (int)"\x83\x89\x83\x43\x83\x74\x82\xaa \x82\xa2\x82\xea\x82\xa9\x82\xed\x82\xc1\x82\xbd\x81\x49";
    target->StartEffect(&e);
    fn_3_1F928(target, r.mTargetHp, frame);
    target = FindCreature(r.mSourceId);
    SetCompareKind(e, r.mSourceHp, r.mOldSourceHp);
    target->StartEffect(&e);
    fn_3_1F928(target, r.mSourceHp, frame);
}

extern const int lbl_3_rodata_26920; // (placeholder)
extern const int lbl_3_rodata_26948;
extern const int lbl_3_rodata_2694C;
extern const int lbl_3_rodata_26950;
extern const int lbl_3_rodata_26C7C;
extern const int lbl_3_rodata_26C80;
extern "C" {
void fn_3_85F64(CCreature* c, s16 value); // (placeholder)
}

// Kind 0xC: two creatures' stats exchanged.
extern "C" void fn_3_E848(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    AbsorbResult& r = *(AbsorbResult*)t;
    CCreature* other = FindCreature(r.mSourceId);
    EffectParam e(0x63, 0x21);
    if (r.mSuccess) {
        e.unkC = lbl_3_rodata_26920;
        e.unk10 = r.mAmount;
        fn_3_85F64(target, r.mTargetValue);
        fn_3_85F64(other, r.mSourceValue);
        e.unk8 = 0xC0;
    } else {
        e.unkC = lbl_3_rodata_268DC;
    }
    e.unk4 = frame;
    target->StartEffect(&e);
}

extern "C" {
void fn_3_2C568(CMyPlayer* p, int amount, int delay); // sets the money (CMyPlayer_2.cpp)
void fn_3_2CF58(CMyPlayer* p, Item* item, int frames); // takes an item off (CMyPlayer_2.cpp)
CNetPlayer* fn_3_33654(CCreature* c);                  // as a remote player (CNetPlayer.cpp)
void fn_3_33318(CNetPlayer* p, int item, int frames);  // takes an item off (CNetPlayer.cpp)
}
CMyPlayer* ToMyPlayer(CControllablePlayer* player);


// Kind 0xD: money taken (0xB8; the local player's is set) or not (0xB9).
extern "C" void fn_3_E920(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    StealMoneyResult& r = *(StealMoneyResult*)t;
    EffectParam e(0x63, 0x21);
    e.unkC = (int)"";
    if (r.mFailed == 0) {
        if (target->mType == 0x4011) {
            fn_3_2C568((CMyPlayer*)target, r.mTotalMoney, frame);
        }
        e.unk8 = 0xB8;
    } else {
        e.unk8 = 0xB9;
    }
    e.unk4 = frame;
    target->StartEffect(&e);
}

// Kind 0xE: 0xBA or 0xBB.
extern "C" void fn_3_E9DC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    StealItemResult& r = *(StealItemResult*)t;
    EffectParam e(0x63, 0x21);
    e.unkC = (int)"";
    if (r.mResult == 0) {
        e.unk8 = 0xBA;
    } else {
        e.unk8 = 0xBB;
    }
    e.unk4 = frame;
    target->StartEffect(&e);
}

// Kind 0xF: an equipped item knocked off (0xBC) or not (0xBD).
extern "C" void fn_3_EA78(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    DemilitarizeResult& r = *(DemilitarizeResult*)t;
    EffectParam e(0x63, 0x21);
    if (r.mFailed == 0) {
        switch (r.mSlot) {
        case 0:
            e.unkC = lbl_3_rodata_26948;
            break;
        case 1:
            e.unkC = lbl_3_rodata_2694C;
            break;
        case 2:
            e.unkC = lbl_3_rodata_26950;
            break;
        }
        if (target->mType == 0x4011) {
            CMyPlayer* me = ToMyPlayer((CControllablePlayer*)target);
            Item* item = me->GetEquipped(r.mSlot);
            fn_3_2CF58(me, item, frame);
        } else if (target->mType == 0x4013) {
            CNetPlayer* other = fn_3_33654(target);
            fn_3_33318(other, ((u16*)((CCreature*)other)->GetWeapon())[r.mSlot], frame);
        } else {
            while (true) {
            }
        }
        e.unk8 = 0xBC;
    } else {
        e.unkC = (int)"";
        e.unk8 = 0xBD;
    }
    e.unk4 = frame;
    target->StartEffect(&e);
}

// A remote player's equipment (at +0x418).
CreatureWeapon* CNetPlayer::GetWeapon() {
    return (CreatureWeapon*)mEquips;
}

// Kind 0x10: healed (0xC1; 0xC2 for the 0x33 technique), or hurt when negative.
extern "C" void fn_3_EBF4(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    HealResult& r = *(HealResult*)t;
    int value = r.mAmount;
    EffectParam e;
    if (value >= 0) {
        InitCondition(e);
        e.unk4 = frame;
        e.unk8 = 0xC1;
        if (param->a == 1 && param->b == 0x33) {
            e.unk8 = 0xC2;
        }
        e.unkC = lbl_3_rodata_26C7C;
        e.unk10 = r.mAmount;
        target->StartEffect(&e);
        fn_3_1F928(target, (s16)r.mTotal, frame);
    } else {
        InitDamage(e);
        e.unk8 = 0xAA;
        e.unkC = -value;
        e.unk4 = frame;
        target->StartEffect(&e);
        fn_3_24114(target, actor, -r.mAmount, (s16)r.mTotal, frame, 1);
    }
}

// Kind 0x11: HP fully restored (0xC3).
extern "C" void fn_3_ED38(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    HealCompleteResult& r = *(HealCompleteResult*)t;
    EffectParam e(0x63, 0x21);
    e.unk4 = frame;
    e.unk8 = 0xC3;
    e.unkC = lbl_3_rodata_26C80;
    target->StartEffect(&e);
    fn_3_1F928(target, (s16)r.mTotal, frame);
}

extern const int lbl_3_rodata_26918; // (placeholders)
extern const int lbl_3_rodata_26C84;
extern const int lbl_3_rodata_26C88;
extern const int lbl_3_rodata_26C8C;
extern const int lbl_3_rodata_26C94;
extern const int lbl_3_rodata_26C98;
extern const int lbl_3_rodata_26C9C;
extern "C" {
void fn_3_1F99C(CCreature* c, s16 value, int frame); // (CCreature.cpp)
void fn_3_1F9F8(CCreature* c, int value, int frame); // (CCreature.cpp)
}

// Kind 0x12: HP and power restored.
extern "C" void fn_3_EDD4(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    HealCompleteResult& r = *(HealCompleteResult*)t;
    EffectParam e(0x63, 0x21);
    e.unk4 = frame;
    e.unk8 = 0xC3;
    e.unkC = lbl_3_rodata_26C84;
    target->StartEffect(&e);
    fn_3_1F928(target, (s16)r.mTotal, frame);
    fn_3_1F99C(target, (s16)r.mPower, frame);
}

// Kind 0x13: experience gained or lost.
extern "C" void fn_3_EE84(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    AddExpResult& r = *(AddExpResult*)t;
    EffectParam e(0x63, 0x21);
    e.unk4 = frame;
    int value = r.mExp;
    if (value > 0) {
        if (param->a == 1 && param->b == 0x11) {
            e.unk8 = 0xB6;
            e.unkC = lbl_3_rodata_26C94;
            e.unk10 = value;
        } else {
            e.unk8 = 0xB5;
            e.unkC = lbl_3_rodata_26C94;
            e.unk10 = r.mExp;
        }
    } else if (value < 0) {
        if (param->a == 1 && param->b == 0x11) {
            e.unk8 = 0xDF;
            e.unkC = lbl_3_rodata_26C98;
            e.unk10 = -value;
        } else if (param->a == 2 && param->b == 0x33) {
            e.unk8 = 0xDF;
            e.unkC = lbl_3_rodata_26C9C;
            e.unk10 = -r.mExp;
        } else {
            e.unk8 = 0xDF;
            e.unkC = lbl_3_rodata_26C98;
            e.unk10 = -r.mExp;
        }
    } else {
        return;
    }
    target->StartEffect(&e);
    fn_3_1F9F8(target, r.mTotalExp, frame);
    int later = (s16)frame + 3;
    fn_3_1F928(target, r.mHp, (s16)later);
    fn_3_1F99C(target, r.mPower, later);
}

// Kind 0x14: experience and money gained, with the new totals.
extern "C" void fn_3_F038(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    AddExpResult& r = *(AddExpResult*)t;
    EffectParam e;
    e.mId = 0x66;
    e.unk4 = frame;
    e.unk8 = r.mExp;
    e.unkC = r.mMoney;
    target->StartEffect(&e);
    fn_3_1F9F8(target, r.mTotalExp, frame);
    if (target->mType == 0x4011) {
        fn_3_2C568((CMyPlayer*)target, r.mTotalMoney, frame);
    }
    fn_3_1F928(target, r.mHp, (s16)(frame + 3));
    fn_3_1F99C(target, r.mPower, frame);
}

// Kinds 0x19 and 0x1A: 0x6B, or 0xDF when it failed.
extern "C" void fn_3_F0EC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    SuccessResult& r = *(SuccessResult*)t;
    EffectParam e;
    if (t->mKind == 0x1A || r.mSuccess) {
        e.unk4 = frame;
        e.mId = 0x6B;
    } else {
        e.Set(0x63, 0x21);
        e.unkC = lbl_3_rodata_26918;
        e.unk8 = 0xDF;
        e.unk4 = frame;
    }
    target->StartEffect(&e);
}

// Kind 0x15: power gained (0xBE; 0xBF for the 0x33 technique).
extern "C" void fn_3_F19C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    HealResult& r = *(HealResult*)t;
    EffectParam e(0x63, 0x21);
    e.unk4 = frame;
    e.unk8 = 0xBE;
    if (param->a == 1 && param->b == 0x33) {
        e.unk8 = 0xBF;
    }
    e.unkC = lbl_3_rodata_26C88;
    e.unk10 = r.mAmount;
    target->StartEffect(&e);
    fn_3_1F99C(target, (s16)r.mTotal, frame);
}

// Kind 0x16: power set.
extern "C" void fn_3_F26C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    HealCompleteResult& r = *(HealCompleteResult*)t;
    EffectParam e(0x63, 0x21);
    e.unk4 = frame;
    e.unk8 = 0xBE;
    e.unkC = lbl_3_rodata_26C80;
    target->StartEffect(&e);
    fn_3_1F99C(target, (s16)r.mTotal, frame);
}

// Kind 0x17: power drained (0xC0; 0xDF for the 0x10 technique).
extern "C" void fn_3_F308(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    HealResult& r = *(HealResult*)t;
    EffectParam e(0x63, 0x21);
    e.unk4 = frame;
    e.unk8 = 0xC0;
    if (param->a == 1 && param->b == 0x10) {
        e.unk8 = 0xDF;
    }
    e.unkC = lbl_3_rodata_26C8C;
    e.unk10 = r.mAmount;
    target->StartEffect(&e);
    fn_3_1F99C(target, (s16)r.mTotal, frame);
}

extern const int lbl_3_rodata_26B3C; // (placeholder)
extern "C" {
// The condition a kind adds, its effect, and its info (two bytes: the
// condition's value and the effect's argument). Later in this unit.
void fn_3_10AB8(ActionTarget* t, int kind, int* condition, int* effect, const u8** info);
}
f32 NormalizeAngle(f32 angle);

// A condition's value, for conditions 0xD-0xF.
static inline void SetConditionValue(CCondition* r, int condition, u8 value) {
    if (condition < 0xD || condition > 0xF) {
        while (true) {
        }
    }
    u8* p = (u8*)r + 0x15;
    p[condition] = value;
}

// Kinds 0x1B-0x1D and 0x1F-0x21: a condition added.
extern "C" void fn_3_F3D8(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    int condition;
    int effect;
    const u8* info;
    fn_3_10AB8(t, t->mKind, &condition, &effect, &info);
    EffectParam e(0x63, 0x21);
    e.unk4 = frame;
    if (actor == target && param->a == 1 && (param->b == 0xD || param->b == 0xE || param->b == 0xF)) {
        e.unk8 = 0xDF;
    } else {
        e.unk8 = effect;
    }
    e.unk14 = condition;
    e.unk18 = (s8)info[1];
    e.unkC = 0;
    target->StartEffect(&e);
    CCondition* r = &target->mCondition;
    r->Add(condition);
    SetConditionValue(r, condition, info[0]);
}

// Kinds 0x1E and 0x22: three conditions added, a frame apart.
extern "C" void fn_3_F50C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    int kindsA[3] = {0x1B, 0x1C, 0x1D};
    int kindsB[3] = {0x1F, 0x20, 0x21};
    s16 first = frame;
    CCondition* r = &target->mCondition;
    int kind;
    for (int i = 0; i < 3; i++) {
        switch (t->mKind) {
        case 0x1E:
            kind = kindsA[i];
            break;
        case 0x22:
            kind = kindsB[i];
            break;
        }
        int condition;
        int effect;
        fn_3_10AB8(t, kind, &condition, &effect, 0);
        EffectParam e(0x63, 0x21);
        e.unk4 = first + i;
        e.unk8 = effect;
        e.unk14 = condition;
        e.unk18 = TD(t, s8, 0xB + i);
        target->StartEffect(&e);
        r->Add(condition);
        SetConditionValue(r, condition, TD(t, u8, 0x8 + i));
    }
}

// Kind 0x23: 0xD2 (must have succeeded).
extern "C" void fn_3_F680(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    SuccessResult& r = *(SuccessResult*)t;
    CCreature* target = FindCreature(t->mId);
    if (!r.mSuccess) {
        while (true) {
        }
    }
    EffectParam e;
    e.mId = 0x68;
    e.unk4 = frame;
    e.unk8 = 0xD2;
    target->StartEffect(&e);
}

// Kind 0x25: letters sealed (or none).
extern "C" void fn_3_F6E8(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    SealLettersResult& r = *(SealLettersResult*)t;
    CCreature* target = FindCreature(t->mId);
    EffectParam e;
    if (r.mSealed == 0) {
        e.mId = 0x64;
        e.unk8 = lbl_3_rodata_268DC;
    } else {
        InitCondition(e);
        e.unk8 = 0xAE;
        e.unkC = 0;
        e.unk14 = 9;
        fn_3_20310(target, 9, frame);
        target->mCondition.Seal(r.mSealed);
    }
    e.unk4 = frame;
    target->StartEffect(&e);
}

extern "C" void fn_3_F7AC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {}

// A knockback's effect (kind 0x1D): where the creature is thrown to and the
// damage it takes. Placeholder names.
struct KnockEffect {
    /* 0x00 */ int mId;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ u8 mMoved;
    /* 0x0C */ f32 mX;
    /* 0x10 */ f32 mY;
    /* 0x14 */ f32 mAngle;
    /* 0x18 */ s16 m18;
    /* 0x1A */ u8 mHurt;
    /* 0x1C */ s16 mDamage;
    /* 0x1E */ u8 mElement;
    /* 0x20 */ s16 mFrame;
};

// Kind 0x27: knocked back (and hurt), dodged, or nothing.
#pragma push
#pragma opt_common_subs off
extern "C" void fn_3_F7B0(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    KnockResult& r = *(KnockResult*)t;
    u8 flags = r.mFlags;
    EffectParam e;
    if (flags & 4) {
        e.unk4 = frame;
        InitDamage(e);
        e.unk8 = 0x9E;
        e.unkC = -2;
        e.unk4 = frame;
        target->StartEffect(&e);
        return;
    }
    u8 moved = flags & 1;
    u8 hurt = (flags >> 1) & 1;
    if (moved || hurt) {
        KnockEffect& k = *(KnockEffect*)&e;
        k.unk4 = 0;
        k.mId = 0x1D;
        k.mFrame = frame;
        k.mMoved = moved;
        if (moved) {
            k.m18 = r.mSteps;
            k.mX = r.mPos.x;
            k.mY = r.mPos.y;
            u8 motion = r.mId;
            if (motion == 0x1E || (u8)(motion - 0xAB) <= 1 || motion == 0xAD) {
                k.mAngle = target->mFacing;
            } else {
                f32 angle;
                fn_800087E0(&angle, &target->mPos, &r.mPos);
                k.mAngle = NormalizeAngle(3.1415927f + angle);
            }
        }
        k.mHurt = hurt;
        if (hurt) {
            k.mDamage = r.mDamage;
            k.mElement = r.mCondition;
        }
        target->StartEffect(&e);
    } else if (r.mMoves) {
        e.mId = 0x64;
        e.unk4 = frame;
        if (r.mSteps == 0) {
            e.unk8 = lbl_3_rodata_268DC;
        } else {
            e.unk8 = lbl_3_rodata_26B3C;
        }
        target->StartEffect(&e);
    }
    if (hurt) {
        fn_3_24114(target, actor, r.mDamage, r.mHp, frame, 1);
        if (r.mCondition != 0x21) {
            fn_3_20310(target, r.mCondition, frame);
        }
    }
}
#pragma pop

extern const int lbl_3_rodata_26DDC; // (placeholder)

// Kind 0x28: a blow that knocks back (and hurts), dodged, or only shown.
#pragma push
#pragma opt_common_subs off
extern "C" void fn_3_F998(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    BlowResult& r = *(BlowResult*)t;
    u8 flags = r.mDamageFlags;
    EffectParam e; // one block for every kind of effect
    if (flags & 1) {
        e.unk4 = frame;
        InitDamage(e);
        e.unk8 = 0x9E;
        e.unkC = -2;
        e.unk4 = frame;
        target->StartEffect(&e);
        return;
    }
    u8 result = r.mFlags;
    u8 moved = result & 1;
    u8 hurt = (result >> 1) & 1;
    if (flags & 2) {
        if ((flags & 8) && actor) {
            FaceActor(target, actor);
        }
        KnockEffect& k = (KnockEffect&)e;
        k.unk4 = 0;
        k.mId = 0x1D;
        k.mFrame = frame;
        k.mMoved = moved;
        if (moved) {
            k.m18 = r.mSteps;
            k.mX = r.mPos.x;
            k.mY = r.mPos.y;
            f32 angle;
            fn_800087E0(&angle, &target->mPos, &r.mPos);
            k.mAngle = NormalizeAngle(3.1415927f + angle);
        }
        k.mHurt = hurt;
        if (hurt) {
            k.mDamage = r.mDamage;
            k.mElement = r.mCondition;
        }
        target->StartEffect(&e);
    } else {
        if ((flags & 8) && actor) {
            FaceActor(target, actor);
        }
        e.mId = 0x62;
        f32 angle;
        AngleBetween(&angle, target, actor);
        e.unk4 = frame;
        *(f32*)&e.unk8 = angle;
        target->StartEffect(&e);
    }
    if (hurt) {
        fn_3_24114(target, actor, r.mDamage, r.mHp, frame, 1);
        if (r.mCondition != 0x21) {
            fn_3_20310(target, r.mCondition, frame);
        }
    }
}
#pragma pop

// A move to a point's effect (kinds 0x1E, 0x1F). Placeholder names.
struct MoveEffect {
    /* 0x00 */ int mId;
    /* 0x04 */ s16 unk4;
    /* 0x08 */ f32 mPos[3];
    /* 0x14 */ s16 mFrame;
};

// Kind 0x29: moved to a point, or blocked (1, 2).
extern "C" void fn_3_FBFC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    MoveResult& r = *(MoveResult*)t;
    u32 result = r.mReason;
    EffectParam e;
    if (result == 0) {
        ((MoveEffect*)&e)->unk4 = 0;
        ((MoveEffect*)&e)->mId = 0x1E;
        ((MoveEffect*)&e)->mPos[0] = r.mPos.x;
        ((MoveEffect*)&e)->mPos[1] = r.mPos.y;
        ((MoveEffect*)&e)->mPos[2] = r.mFacing;
        ((MoveEffect*)&e)->mFrame = frame;
    } else {
        e.unk4 = frame;
        e.mId = 0x64;
        switch (result) {
        default:
            while (true) {
            }
        case 1:
            e.unk8 = lbl_3_rodata_268DC;
            break;
        case 2:
            e.unk8 = lbl_3_rodata_26B3C;
            break;
        }
    }
    target->StartEffect(&e);
}

// Kind 0x2A: moved to a point (0x1F), unless blocked.
extern "C" void fn_3_FCBC(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* target = FindCreature(t->mId);
    MoveResult& r = *(MoveResult*)t;
    EffectParam e;
    MoveEffect& m = *(MoveEffect*)&e;
    if (r.mFailed == 0) {
        m.unk4 = 0;
        m.mId = 0x1F;
        m.mPos[0] = r.mPos.x;
        m.mPos[1] = r.mPos.y;
        m.mPos[2] = r.mFacing;
        m.mFrame = frame;
    } else if (r.mFailed != 0) {
        return;
    }
    target->StartEffect(&e);
}

// Kind 0x2E: an item taken in (0x67 with the item).
extern "C" void fn_3_FD40(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    ImbibeItemResult& r = *(ImbibeItemResult*)t;
    CCreature* target = FindCreature(t->mId);
    EffectParam e;
    e.mId = 0x67;
    *(u16*)&e.unk8 = r.mItem;
    e.unk4 = frame;
    target->StartEffect(&e);
}

// Kind 0x30: failed (0x64), or the actor gains a condition by item.
extern "C" void fn_3_FD98(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    TransformResult& r = *(TransformResult*)t;
    if (r.mFailed) {
        CCreature* target = FindCreature(t->mId);
        EffectParam e;
        e.unk4 = frame;
        e.mId = 0x64;
        e.unk8 = lbl_3_rodata_26DDC;
        target->StartEffect(&e);
        return;
    }
    switch (r.mKind) {
    case 0x39:
    case 0x3A:
    case 0x3B:
        actor->mCondition.Add(0x10);
        break;
    case 0x3C:
    case 0x3E:
        actor->mCondition.Add(0x12);
        break;
    case 0x37:
    case 0x38:
    case 0x3D:
        actor->mCondition.Add(0x11);
        break;
    }
}

// Kind 0x31: the actor loses condition 0xB.
extern "C" void fn_3_FE58(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    actor->mCondition.Remove(0xB);
}

extern const int lbl_3_rodata_26C70; // (placeholders)
extern const int lbl_3_rodata_26C74;
extern const int lbl_3_rodata_26C78;
extern const int lbl_3_rodata_26CB8;
extern const char* const lbl_3_rodata_26BBC;
extern const char* const lbl_3_rodata_26BC0;

// A flag and a value (unk_00C2A0).
struct FlagAndValue {
    u8 IsSet();
    void SetChecked(u16 value);
    u16 Get();
    void Set(u16 value);

    /* 0x0 */ s8 mFlag;
    /* 0x2 */ u16 mValue;
};

// Kind 0x32: the actor's element changes.
#pragma push
#pragma optimization_level 1
extern "C" void fn_3_FE80(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    if ((int)((u8*)actor->GetStatus())[0xC] != 0x21) {
        actor->mCondition.Drop(((u8*)actor->GetStatus())[0xC]);
    }
    fn_3_20310(actor, t->mField.mKind, frame);
}
#pragma pop

SCreatureStatus* CCreature::GetStatus() {
    return (SCreatureStatus*)&mCondition;
}

extern "C" void fn_3_FF14(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {}

// Kind 0x34: 0xCF at a point.
extern "C" void fn_3_FF18(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    PlasmaDashResult& r = *(PlasmaDashResult*)t;
    CCreature* target = FindCreature(t->mId);
    if (!target) {
        while (true) {
        }
    }
    if (r.mSuccess) {
        EffectParam e;
        e.mId = 0x21;
        e.unk8 = 0xCF;
        *(f32*)&e.unkC = r.mFacing;
        *(f32*)&e.unk10 = r.mPos.x;
        *(f32*)((u8*)&e + 0x14) = r.mPos.y;
        e.unk4 = frame;
        target->StartEffect(&e);
    }
}

// Kind 0x36: one of three results.
extern "C" void fn_3_FFA0(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    GolemAceResult& r = *(GolemAceResult*)t;
    CCreature* target = FindCreature(t->mId);
    if (!target) {
        while (true) {
        }
    }
    u32 result = r.mResult;
    if (result != 0) {
        EffectParam e;
        e.mId = 0x63;
        e.unk4 = frame;
        e.unk8 = 0xAE;
        e.unkC = 0;
        e.unk10 = 0;
        e.unk14 = 0x21;
        e.unk18 = 0;
        switch (result) {
        case 1:
            e.unkC = lbl_3_rodata_26C70;
            break;
        case 2:
            e.unkC = lbl_3_rodata_26C74;
            break;
        case 3:
            e.unkC = lbl_3_rodata_26C78;
            break;
        }
        target->StartEffect(&e);
    }
}

// Kind 0x37: 0xD0, and the creature's charge is set.
extern "C" void fn_3_10078(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    DevilCurseResult& r = *(DevilCurseResult*)t;
    CCreature* target = FindCreature(t->mId);
    if (!target) {
        while (true) {
        }
    }
    EffectParam e;
    InitCondition(e, frame);
    e.unkC = lbl_3_rodata_26CB8;
    e.unk8 = 0xD0;
    e.unk10 = r.mChance;
    target->StartEffect(&e);
    if (target->V88()) {
        target->V88()->SetChecked(r.mCurse);
    }
}

FlagAndValue* Creature::V88() {
    return 0;
}

// Kind 0x3A: a teleport's result shown over the actor.
extern "C" void fn_3_10154(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    TeleTransportResult& r = *(TeleTransportResult*)t;
    switch (r.mResult) {
    case 1: {
        FloatText* ft = &actor->mFloatText;
        ft->ShowDefault(lbl_3_rodata_26BBC);
        break;
    }
    case 0:
    case 2: {
        FloatText* ft = &actor->mFloatText;
        ft->ShowDefault(lbl_3_rodata_26BC0);
        break;
    }
    case 3: {
        FloatText* ft = &actor->mFloatText;
        ft->ShowDefault(lbl_3_rodata_26BC0);
        break;
    }
    }
}

extern const char* const lbl_3_rodata_26AF4; // (placeholders)
extern const int lbl_3_rodata_26C50;
extern const int lbl_3_rodata_26C54;
extern const int lbl_3_rodata_26C58;
extern const int lbl_3_rodata_26C5C;
extern const int lbl_3_rodata_26D24;
extern const int lbl_3_rodata_26D28;
extern const int lbl_3_rodata_26D2C;
extern const int lbl_3_rodata_26D30;
extern const int lbl_3_rodata_26D34;
extern const int lbl_3_rodata_26D38;
extern const int lbl_3_rodata_26D3C;
extern const int lbl_3_rodata_26DD8;
extern const int lbl_3_rodata_26DE0;
extern const int lbl_3_rodata_26DE4;
extern const int lbl_3_rodata_26DE8;
extern const int lbl_3_rodata_26DEC;
extern const int lbl_3_rodata_26DF0;
extern const int lbl_3_rodata_26DF4;
extern const int lbl_3_rodata_2695C;
extern const char* const gMsgFieldReflectEnd;
extern "C" {
int fn_3_3A794(u8 condition, const ActionParam* param);     // (placeholder)
void fn_3_108B0(ActionTarget* t, CCreature* actor, int frame, int b);
}

// Kind 0x3F: a message over the actor (items 0xE5-0xED).
extern "C" void fn_3_10228(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    int item = TD(t, u8, 0x8);
    switch (item) {
    case 0xE5:
    case 0xE6:
    case 0xE7:
    case 0xE8:
    case 0xE9:
    case 0xEA:
    case 0xEB:
    case 0xEC:
    case 0xED:
        if (TD(t, int, 0xC) == 0) {
            FloatText* ft = &actor->mFloatText;
            ft->ShowDefault(lbl_3_rodata_26AF4);
        }
        break;
    default:
        while (true) {
        }
    }
}

extern "C" void fn_3_1029C(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {}

// Kind 0x3D: one of six results over the actor.
extern "C" void fn_3_102A0(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    u8 show = 0;
    EffectParam e;
    e.mId = 0x63;
    e.unk4 = frame;
    e.unk8 = 0xAE;
    e.unkC = 0;
    e.unk10 = 0;
    e.unk14 = 0x21;
    e.unk18 = 0;
    e.unk8 = 0xDF;
    switch (TD(t, u8, 0x8)) {
    case 0:
    case 4:
        break;
    case 1:
        e.unkC = lbl_3_rodata_26C50;
        show = 1;
        break;
    case 2:
        e.unkC = lbl_3_rodata_26C54;
        show = 1;
        break;
    case 3:
        e.unk8 = 0xD3;
        e.unkC = lbl_3_rodata_26C58;
        show = 1;
        break;
    case 5:
        e.unkC = lbl_3_rodata_26C5C;
        show = 1;
        break;
    case 6:
        fn_3_1F99C(actor, (s16)TD(t, int, 0x10), frame);
        e.unk8 = 0xBE;
        e.unkC = lbl_3_rodata_26C88;
        e.unk10 = TD(t, int, 0xC);
        show = 1;
        break;
    }
    if (show) {
        actor->StartEffect(&e);
    }
}

// Kind 0x3E: the devil veil put on or taken off (a flag on the creature).
extern "C" void fn_3_103CC(ActionTarget* t, CCreature* target, int frame, const ActionParam* param) {
    SuccessResult& r = *(SuccessResult*)t;
    CCreature* c = FindCreature(t->mId);
    if (!c) {
        while (true) {
        }
    }
    EffectParam e;
    e.unk4 = frame;
    e.mId = 4;
    s8 on = r.mSuccess;
    *(s8*)&e.unk8 = on;
    if (on) {
        ((u8*)c)[0x23] |= 0x40;
    } else {
        ((u8*)c)[0x23] &= ~0x40;
    }
    c->StartEffect(&e);
}

// Kind 0x24: a field reflect raised, cured or failed.
extern "C" void fn_3_10454(ActionTarget* t, CCreature* actor, int frame, const ActionParam* param) {
    CCreature* const target = FindCreature(t->mId);
    int a = param->a;
    if (a == 4) {
        u32 b = param->b;
        if (b == 3 && !TD(t, s8, 0xA)) {
            fn_3_108B0(t, actor, frame, param->b);
            return;
        }
    }
    EffectParam e;
    e.unk4 = frame;
    e.mId = 0x63;
    e.unk8 = 0xAE;
    e.unkC = 0;
    e.unk10 = 0;
    e.unk14 = 0x21;
    e.unk18 = 0;
    e.unk8 = 0xAE;
    u8 mode = TD(t, u8, 0x9);
    if (mode == 0 || mode == 1) {
        switch (TD(t, s8, 0xA)) {
        case 0:
            e.unk14 = TD(t, u8, 0x8);
            if (TD(t, u8, 0x8) == 5) {
                e.unk8 = 0xCC;
            }
            target->StartEffect(&e);
            fn_3_20310(target, TD(t, u8, 0x8), frame);
            break;
        case 1:
            e.mId = 0x64;
            e.unk8 = fn_3_3A794(TD(t, u8, 0x8), param);
            target->StartEffect(&e);
            break;
        case 2:
            e.mId = 0x64;
            e.unk8 = (int)target->mCondition.SlotText(TD(t, u8, 0x8));
            target->StartEffect(&e);
            break;
        }
    } else if (mode == 2 || mode == 3) {
        if (TD(t, s8, 0xA) == 1) {
            if (mode == 3) {
                if (TD(t, u8, 0x8) == 5) {
                    return;
                }
            }
            if (TD(t, u8, 0x8) == 0xC) {
                e.unk8 = lbl_3_rodata_26DD8;
            } else {
                e.unk8 = lbl_3_rodata_26DF0;
            }
            e.mId = 0x64;
            target->StartEffect(&e);
        } else {
            e.unk8 = 0xCB;
            u8 kind = TD(t, u8, 0x8);
            if (kind < 0x1B) {
                switch (kind) {
                case 0xB:
                case 0xC:
                    e.unkC = lbl_3_rodata_26DE4;
                    break;
                case 0:
                    e.unkC = lbl_3_rodata_26D24;
                    break;
                case 2:
                    e.unkC = lbl_3_rodata_26D2C;
                    break;
                case 1:
                    e.unkC = lbl_3_rodata_26D28;
                    break;
                case 3:
                    e.unkC = lbl_3_rodata_26D30;
                    break;
                case 4:
                    e.unkC = lbl_3_rodata_26D34;
                    break;
                case 5:
                    e.unk8 = 0xDF;
                    e.unkC = lbl_3_rodata_26DF4;
                    break;
                case 0x17:
                    e.unk8 = 0xDF;
                    e.unkC = lbl_3_rodata_26D3C;
                    break;
                default:
                    while (true) {
                    }
                }
                target->StartEffect(&e);
                target->ShowFieldReflect(TD(t, u8, 0x8), frame);
            } else if (kind == 0x1E) {
                e.unkC = lbl_3_rodata_26DE0;
                target->StartEffect(&e);
                u8* elements = (u8*)&target->mCondition;
                if (elements[0] != 0x21) {
                    target->ShowFieldReflect(elements[0], frame);
                }
                if (elements[1] != 0x21) {
                    target->ShowFieldReflect(elements[1], frame);
                }
                if (elements[2] != 0x21) {
                    target->ShowFieldReflect(elements[2], frame);
                }
            } else if (kind == 0x20) {
                e.unkC = lbl_3_rodata_26DE8;
                target->StartEffect(&e);
                int element = ((u8*)target)[0x64];
                if (element == 0x21) {
                    while (true) {
                    }
                }
                target->ShowFieldReflect(element, frame);
            } else if (kind == 0x1C) {
                e.unkC = lbl_3_rodata_26DEC;
                target->StartEffect(&e);
                CCondition* conditions = (CCondition*)&target->mCondition;
                for (int i = 0; i < 0x1B; i++) {
                    if (i == ((u8*)conditions)[conditions->Find(i)]) {
                        target->ShowFieldReflect(i, frame);
                    }
                }
            } else if (kind == 0x1D) {
                e.unkC = lbl_3_rodata_26DEC;
                target->StartEffect(&e);
                int i;
                CCondition* conditions = (CCondition*)&target->mCondition;
                for (i = 0; i < 0x1B; i++) {
                    if (!conditions->IsPermanent(i)) {
                        if (i == ((u8*)conditions)[conditions->Find(i)]) {
                            target->ShowFieldReflect(i, frame);
                        }
                    }
                }
            }
        }
    }
}

// A field reflect's element raised (kind 4, technique 3).
#pragma push
#pragma optimization_level 1
extern "C" void fn_3_108B0(ActionTarget* t, CCreature* actor, int frame, int b) {
    CCreature* target = FindCreature(t->mId);
    switch (b) {
    case 3: {
        EffectParam e;
        e.unk8 = 0x9E;
        e.mId = 0x5E;
        e.unkC = 0x21;
        e.unk8 = 0xD1;
        e.unkC = TD(t, u8, 0x8);
        e.unk4 = frame;
        target->StartEffect(&e);
        fn_3_20310(target, TD(t, u8, 0x8), frame);
        break;
    }
    }
}
#pragma pop

// After any target: a field reflect broken (1) and one ending (2, 4: shown).
static inline void StartReflect(CCreature* c, int frame) {
    EffectParam e;
    e.unk4 = frame;
    InitCondition(e);
    e.unkC = lbl_3_rodata_26D38;
    e.unk8 = 0xDF;
    c->StartEffect(&e);
    c->ShowFieldReflect(5, frame);
}
static inline void StartFieldReflect(CCreature* c, int frame, u8 flags) {
    EffectParam e;
    e.unk4 = frame;
    InitCondition(e);
    u32 end = flags & 4;
    if (end) {
        e.unkC = (int)gMsgFieldReflectEnd;
    } else {
        e.unkC = lbl_3_rodata_2695C;
    }
    switch (((u8*)c)[0x64]) {
    case 0x13:
        e.unk8 = 0xDB;
        break;
    case 0x14:
        e.unk8 = 0xDC;
        break;
    case 0x15:
        e.unk8 = 0xDD;
        break;
    case 0x16:
        e.unk8 = 0xDE;
        break;
    }
    c->StartEffect(&e);
    if (end) {
        c->ShowFieldReflect(((u8*)c)[0x64], frame);
    }
}

extern "C" void fn_3_10944(u8 effect, CCreature* c, int frame) {
    u8 flags = effect;
    if (flags & 1) {
        StartReflect(c, frame);
    }
    if (flags & 2) {
        StartFieldReflect(c, frame, flags);
    }
}


extern "C" void fn_3_10AB8(ActionTarget* t, int kind, int* condition, int* effect, const u8** info) {
    if (info) {
        *info = (const u8*)t + 8;
    }
    for (int i = 0; i < 6; i++) {
        if (kind == sConditionKinds[i].mKind) {
            *condition = sConditionKinds[i].mCondition;
            *effect = sConditionKinds[i].mEffect;
            return;
        }
    }
}
