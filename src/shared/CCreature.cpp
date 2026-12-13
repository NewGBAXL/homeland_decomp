// A creature on the client (alone and client): its construction, stats as
// shown, model, motions, effects, conditions and the host's messages about
// it. Placeholder names throughout.
// NONMATCHING: draft, in progress.
#ifdef MODULE_ALONE
#include "alone/CCreature.h"
#endif
#include "game/CCreature.h"
#include "game/StateCC.h"
#include "game/Camera.h"
#include "game/main/CellArray.h"
#include "game/common.h"
#include "game/Effect.h"
#include "game/StateCCP.h"
#include "game/NetMsg.h"

// A field of the creature by offset (for the fields not yet named).
#include "game/CreatureHeadTable.h"

// The camera's creature slots and area number (smaller in alone).
#include "game/MaxPlayers.h"
#ifdef MODULE_ALONE
#define CAMERA_PLAYER_SLOTS 0x12
#define CAMERA_AREA 0xC0
#else
#define CAMERA_PLAYER_SLOTS 0x23
#define CAMERA_AREA 0x104
#endif

#define CF(T, off) (*(T*)((u8*)this + (off)))
#define PF(p, T, off) (*(T*)((u8*)(p) + (off)))

extern "C" {
void fn_3_85308(CCreature* c, int type, int a, int b, const f32* facing); // Creature's init
void* memcpy(void* dst, const void* src, u32 n);
void fn_3_29058(CCreature* c); // its motion buffer (CMyPlayer.cpp)
void fn_3_29108(CCreature* c); // its reflect buffer (CMyPlayer.cpp)
void fn_3_29200(CCreature* c);
void fn_3_290B8(CCreature* c);
u16 fn_800197F8(CellArray* table, void* object); // the object's index (main.dol)
void fn_3_2070C(CCreature* c);
void fn_3_21B78(CCreature* c, int frames);
u8 fn_3_85DF4(CCreature* c, int level, int oldExp, int exp); // the level for the experience
void fn_3_1FAE8(CCreature* c, int levels, s16 frame);
}
extern u8 lbl_3_bss_5C12C[]; // the shared balloon (placeholder)
extern u16 lbl_3_data_1B298; // the creature using it (0xFFFF: none)
void DropFrames(int frames);
int CountNonPlayers();
#include "game/ObjArray.h" // the object table (CMyPlayer.cpp defines it)
extern ObjArray gObjectTable;

// The camera's creature slots (gCamera; main.dol).
class SlotTable65 {
public:
    void Add(void* item, int lo, int hi);
};

inline void CreatureInit(Creature* cr, int type, int a, int b, const f32* facing) {
    CCreature* c = (CCreature*)cr;
    for (int i = 2; i >= 0; i--) {
        (&c->mFlags21)[i] = 0;
    }
    fn_3_85308(c, type, a, b, facing);
}

CCreature::CCreature(int id, int type, int a, int b, int c, int d, int e, s16 f)
    : Creature(type, a, b, (const f32*)c), mCondition(this), mShownCondition(this), mBinds(0), mFlags36D(0), m3B4(0) {
    if (!((mFlags23 >> 4) & 1)) {
        mFacing2E8 = *(const f32*)c;
    }
    memcpy(&mFlags21, &d, 3);
    mHp = e;
    mPower = f;
    mId = id;
    m369 = 0;
    CF(f32, 0x2F4) = 0.0f;
    mTurning = 0;
    m385 = 0;
    CF(s16, 0x33C) = 0;
    CF(s16, 0x334) = mHp;
    mPower338 = mPower;
    mConditionMax = GetMaxHp();
    mPowerMax33A = GetMaxPower();
    mShownCondition = mCondition;
    CF(int, 0x340) = mExp;
    CF(s16, 0x344) = 0;
    CF(u8, 0x346) = mLevel;
    CF(s16, 0x348) = 0;
    CF(s16, 0x34A) = 0;
    m36B = 0;
    m36C = 0;
    m24 = 0;
    for (u8 i = 0; i < 2; i++) {
        (&mHeldBy)[i] = 0xFFFF;
    }
    CF(u8, 0x368) = 0;
    CF(u8, 0x36A) = 0;
    CF(s16, 0x362) = 60;
    Balloon* balloon = GetBalloon();
    *(f32*)((u8*)balloon + 0x10) = -1.5f;
    mBeamNode = fn_800197F8(&gObjectTable, this);
    CF(s16, 0x394) = 0;
    CF(f32, 0x390) = 0.0f;
    CF(f32, 0x2F0) = 31.415928f;
    CF(f32, 0x2EC) = 31.415928f;
    if (mType & 0x10) {
        ((SlotTable65*)&gCamera)->Add(this, 0, CAMERA_PLAYER_SLOTS);
    } else {
        ((SlotTable65*)&gCamera)->Add(this, CAMERA_PLAYER_SLOTS, CAMERA_SLOTS);
    }
    mHeight = 0.0f;
    fn_3_2070C(this);
    mSunk = 0;
    mDodgeFree = 1;
    mTurnFree = 1;
    CF(u8, 0x387) = 0;
    CF(f32, 0x388) = 0.0f;
    CF(f32, 0x38C) = 0.0f;
    CF(int, 0x350) = 0;
    mReflect = 0;
    fn_3_29058(this);
    fn_3_29108(this);
}

// Creature's destructor (its vtable back in place).
#ifndef MODULE_ALONE // Creature's destructor is elsewhere in alone
#endif

CCreature::~CCreature() {
    if (!CF(s8, 0x3B4)) {
        while (true) {
        }
    }
}

// Deletes the creature.
extern "C" void fn_3_1F6C8(CCreature* c) {
    c->V90();
    delete c;
}

// The host's state for a new creature: expression, knockback and frames.
extern "C" void fn_3_1F720(CCreature* c, int anim, int expression, int knockback, f32 distance, f32 power, int frames) {
    c->mAnimOverride = anim;
    if (expression != -1) {
        c->SetExpression(expression, -1);
    }
    if (knockback) {
        c->Knockback(knockback, -1, distance, power);
    }
    DropFrames(frames);
    fn_3_21B78(c, frames);
}

// Leaving the world: the field reflect ends, the buffers are freed, the
// camera forgets it and the model goes.
void CCreature::V90() {
    EndFieldReflect();
    fn_3_29200(this);
    fn_3_290B8(this);
    int i = CAMERA_SLOTS;
    while (i-- != 0) {
        if (((CCreature**)&gCamera)[i] == this) {
            ((CCreature**)&gCamera)[i] = 0;
            break;
        }
    }
    if (mModel) {
        delete mModel;
        mModel = 0;
    }
    CF(u8, 0x3B4) = 1;
}

void* CCreature::operator new(unsigned long size) {
    if (CountNonPlayers() < 30) {
        return gObjectTable.Alloc(size);
    }
    return 0;
}

void CCreature::operator delete(void* p) {
    ObjArray* table = &gObjectTable;
    table->Free(table->IndexOf(p));
}

// The shared balloon while this creature uses it, else its own label.
Balloon* CCreature::GetBalloon() {
    if (lbl_3_data_1B298 == mId) {
        return (Balloon*)lbl_3_bss_5C12C;
    }
    return (Balloon*)&mLabel;
}

// The HP set, shown after frames (now if 0).
extern "C" void fn_3_1F928(CCreature* c, s16 hp, int frames) {
    if (PF(c, s16, 0x33C) > 0) {
        PF(c, s16, 0x334) = c->mHp;
    }
    c->SetHp(hp);
    PF(c, s16, 0x33C) = frames;
    if (PF(c, s16, 0x33C) == 0) {
        PF(c, s16, 0x334) = c->mHp;
    }
}

// The power set, shown after frames (now if 0).
extern "C" void fn_3_1F99C(CCreature* c, s16 power, int frames) {
    c->mPower = power;
    PF(c, s16, 0x33C) = frames;
    if (PF(c, s16, 0x33C) == 0) {
        c->mPower338 = c->mPower;
    }
}

// How hurt it looks: 0 above half HP, 2 at a fifth or less, else 1.
extern "C" int fn_3_1F9BC(CCreature* c) {
    s16 max = c->mConditionMax;
    s16 shown = PF(c, s16, 0x334);
    if (shown > max / 2) {
        return 0;
    }
    int look = 2;
    if (shown > max / 5) {
        look = 1;
    }
    return look;
}

// The experience set: the level follows (shown after frames + 3).
extern "C" void fn_3_1F9F8(CCreature* c, int exp, s16 frames) {
    int old = c->mExp;
    c->mExp = exp;
    PF(c, s16, 0x344) = frames;
    u8 level = c->mLevel;
    s16 later = frames + 3;
    u8 now = fn_3_85DF4(c, level, old, c->mExp);
    if (now != c->mLevel) {
        fn_3_1FAE8(c, now - c->mLevel, later);
    }
    if (c->mLevel != level) {
        PF(c, s16, 0x348) = later;
    }
}

// The experience set now (the level follows; the shown level too).
extern "C" void fn_3_1FA80(CCreature* c, int exp) {
    int old = c->mExp;
    c->mExp = exp;
    PF(c, int, 0x340) = exp;
    u8 now = fn_3_85DF4(c, c->mLevel, old, c->mExp);
    if (now != c->mLevel) {
        fn_3_1FAE8(c, now - c->mLevel, -1);
    }
    PF(c, u8, 0x346) = c->mLevel;
}

extern "C" u8 fn_3_285B8(u8* level, u8 max, int delta); // raises or lowers a level within 1..max

// Levels gained: players get their stats.
extern "C" void fn_3_1FAE8(CCreature* c, int levels, s16 frame) {
    if (c->mType & 0x10) {
        u8 old = c->mLevel;
        fn_3_285B8(&c->mLevel, 50, levels);
        c->SetStats(old, c->mLevel, frame);
    }
}

struct LevelStats {
    s16 mHp;
    s16 mMp;
    u8 mA;
    u8 mB;
    u8 mC;
    u8 pad;
};
void GetLevelStats(int cls, u8 level, LevelStats* out);
struct LevelUpInfo {
    /* 0x00 */ s16 mLife;
    /* 0x02 */ s16 mPower;
    /* 0x04 */ s16 mForce;
    /* 0x06 */ s16 mMind;
    /* 0x08 */ s16 mAgility;
    /* 0x0C */ int mTechCount;
    /* 0x10 */ u8 mTechs[0x30];
};
class CLevelUpCreature : public CCreature {
public:
    void GetLevelUp(LevelUpInfo* out, u8 from, u8 to);
};
extern "C" int fn_3_8BF38(u8* techs, int kind, u8 from, u8 to); // techniques learned (placeholder)

// The gains between two levels.
void CLevelUpCreature::GetLevelUp(LevelUpInfo* out, u8 from, u8 to) {
    int kind = unk2;
    LevelStats a;
    LevelStats b;
    GetLevelStats(kind, from, &a);
    GetLevelStats(kind, to, &b);
    out->mLife = b.mHp - a.mHp;
    out->mPower = b.mMp - a.mMp;
    out->mForce = b.mA - a.mA;
    out->mAgility = b.mB - a.mB;
    out->mMind = b.mC - a.mC;
    out->mTechCount = fn_3_8BF38(out->mTechs, kind, from, to);
}

extern "C" void fn_3_1FCA8(CCreature* c, u8 effects);

// Per frame: the shown HP, power and experience catch up after their delays.
extern "C" void fn_3_1FC20(CCreature* c) {
    if (PF(c, s16, 0x33C) <= 0) {
        PF(c, s16, 0x334) = c->mHp;
        c->mPower338 = c->mPower;
        fn_3_1FCA8(c, 1);
    }
    if (PF(c, s16, 0x33C) >= 0) {
        PF(c, s16, 0x33C)--;
    }
    if (PF(c, s16, 0x344) <= 0) {
        PF(c, int, 0x340) = c->mExp;
    }
    if (PF(c, s16, 0x344) >= 0) {
        PF(c, s16, 0x344)--;
    }
}

// A condition's look: its effect, a model flag and a sound (11 entries).
struct ConditionLook {
    /* 0x00 */ int mCondition;
    /* 0x04 */ s16 mModelFlag;
    /* 0x08 */ int mSound;
    /* 0x0C */ EffectSpec mEffect;
};
static const ConditionLook sConditionLooks[11] = {
    {0x0, 0, 0x96, {0x69F, 0, 0, 1.0f, 4, 0, 0, 0, 0x101, 0}},
    {0x1, 0x1E, 0x8A, {0x640, 0, 0, 1.0f, 5, 0, 0, 0, 0, 0}},
    {0x2, 0, 0x92, {0x68C, 0, 0, 1.0f, 0, 0, 0, 0, 0, 0}},
    {0x3, 0, 0x77, {0x592, 0, 0, 1.0f, 0, 0, 0, 1, 0, 0}},
    {0x4, 0x1A, 0xFB, {0x5FF, 0, 0, 1.0f, 5, 0, 0, 8, 0, 0}},
    {0x6, 0, 0x84, {0x5FF, 0, 0, 1.0f, 5, 0, 0, 4, 0, 0}},
    {0x7, 0, 0x91, {0x688, 0, 0, 1.0f, 5, 0, 0, 1, 0x100, 0}},
    {0x9, 0x14, 0x7A, {0x679, 0, 0, 1.0f, 5, 0, 0, 0, 0, 0}},
    {0xA, 0x14, 0x90, {0x679, 0, 0, 1.0f, 5, 0, 0, 0, 0, 0}},
    {0xB, 0, 0x9B, {0x6AF, 0, 0, 1.0f, 5, 0, 1, 0, 0, 0}},
    {0xC, 0, 0x9B, {0x6AF, 0, 0, 1.0f, 5, 0, 1, 0, 0, 0}},
};
extern "C" void fn_8002A3F8(int sound, const Vec3& pos, u8 volume, s16 a, u8 attenuate);

// The conditions shown catch up with the real ones: the new ones start
// their effects and sounds, and the shown set becomes the real one.
extern "C" void fn_3_1FCA8(CCreature* c, u8 effects) {
    CCondition* real = (CCondition*)&c->mCondition;
    if (effects) {
        for (u32 i = 0; i < 11; i++) {
            const ConditionLook* look = &sConditionLooks[i];
            int cond = look->mCondition;
            if (cond == c->mShownCondition.mSlots[c->mShownCondition.Find(cond)]) {
                continue;
            }
            if (cond != real->mSlots[real->Find(cond)]) {
                continue;
            }
            EffectPtr<EffectCCr> effect;
            effect.mEffect = new (4) EffectCCr(&look->mEffect, c);
            if (effect.mEffect && !effect.mEffect->mAlive) {
                delete effect.mEffect;
                effect.mEffect = 0;
            }
            if (look->mModelFlag > 0) {
                c->mModel->HideEffectFor(look->mModelFlag);
            }
            if (look->mSound != -1) {
                fn_8002A3F8(look->mSound, c->GetPosition(), 100, 0, 1);
            }
        }
        if (PF(c, u8, 0x307) == 5 && PF(real, u8, 3) != 5) {
            PF(c, u8, 0x387) = 0x11;
        }
    }
    if (c->mType == 0x4011) {
        if (PF(c, u8, 0x311) != 0x17 && PF(real, u8, 0xD) == 0x17) {
            if (effects) {
                PF(c, f32, 0x38C) = 0.1f;
            } else {
                PF(c, f32, 0x388) = 1.0f;
            }
        } else if (PF(c, u8, 0x311) == 0x17 && PF(real, u8, 0xD) != 0x17) {
            if (effects) {
                PF(c, f32, 0x38C) = -0.1f;
            } else {
                PF(c, f32, 0x388) = 0.0f;
            }
        }
    }
    c->mShownCondition = *real;
}

extern const char* const lbl_3_rodata_26CA0; // "level %d" (placeholder)
extern const char* const lbl_3_rodata_26CA4;
extern "C" int ItemFormat(char* buf, int size, const char* fmt, ...);

// The level changed: up shows an effect and the new level, down a message.
void CCreature::V98(int from, int to) {
    char text[0x20];
    u8 t = to;
    u8 f = from;
    if (t > f) {
        EffectParam e;
        e.mId = 0x16;
        e.unk4 = 0;
        e.unk8 = 0xB7;
        StartEffect(&e);
        ItemFormat(text, 0x20, lbl_3_rodata_26CA0, (u8)to);
    } else if (t < f) {
        ItemFormat(text, 0x20, lbl_3_rodata_26CA4);
    }
    FloatText* ft = &mFloatText;
    ft->ShowDefault(text);
}

// The kind's variant: the maxima follow.
void CCreature::SetRank(s8 a) {
    m20 = a;
    mConditionMax = GetMaxHp();
    mPowerMax33A = GetMaxPower();
}

// Per frame: the shown level catches up after its delay.
extern "C" void fn_3_1FFE4(CCreature* c) {
    if (PF(c, s16, 0x348) <= 0) {
        if (c->mLevel == PF(c, u8, 0x346)) {
            return;
        }
        c->mConditionMax = c->GetMaxHp();
        c->mPowerMax33A = c->GetMaxPower();
        c->V98(PF(c, u8, 0x346), c->mLevel);
        PF(c, u8, 0x346) = c->mLevel;
    }
    if (PF(c, s16, 0x348) > 0) {
        PF(c, s16, 0x348)--;
    }
}

extern CCreature* gLocalPlayer;
u8 CanSeeHidden(CCreature* c);
extern "C" {
u8 fn_3_875F4(CCreature* c, CCreature* viewer); // sees through its invisibility (placeholder)
u8 fn_3_9E3FC(void* view, CCreature* c);         // in the local player's view (placeholder)
u8 fn_3_20210(CCreature* c);
}

static inline u8 IsLocalPlayer(CCreature* c) {
    u8 local = 0;
    if (c->mType == 0x4011 || c->mType == 0x4012) {
        local = 1;
    }
    return local;
}

// Whether the creature is drawn: not hidden, in view, and (unless the
// local player sees hidden things) not invisible or blinking off.
#pragma push
#pragma opt_propagation off
u8 IsDrawn(CCreature* c) {
    if (!c->FieldCheckB()) {
        return 0;
    }
    if (!c->FieldCheckA()) {
        return 0;
    }
    if (!fn_3_20210(c)) {
        return 0;
    }
    CCreature* me = gLocalPlayer;
    if (!CanSeeHidden(me)) {
        if (!IsLocalPlayer(c) && PF(c, u8, 0x307) == 5 && !fn_3_875F4(c, me)) {
            return 0;
        }
        u8 blink = PF(c, u8, 0x387);
        if (blink != 0) {
            u8 n = blink - 1;
            if (n < 9) {
                if (n % 3 == 0) {
                    return 0;
                }
            } else if ((n - 9) % 2 == 0) {
                return 0;
            }
        }
    }
    return 1;
}
#pragma pop

u8 CCreature::FieldCheckB() {
    s8 flags = mFlags36D;
    if ((flags & 1) || (flags & 2) || (flags & 4) || (flags & 8)) {
        return 0;
    }
    return 1;
}

u8 CCreature::FieldCheckA() {
    return fn_3_9E3FC((u8*)gLocalPlayer + 0x72C, this);
}


// In some states only the local players are drawn.
extern "C" u8 fn_3_20210(CCreature* c) {
    u8 others = 1;
    if (PF(gLocalPlayer, u8, 0x308) != 6) {
        bool m = ((CControllablePlayer*)gLocalPlayer)->GetInputMode() == 13;
        if (!m) {
            others = 0;
        }
    }
    if (others && !IsLocalPlayer(c)) {
        return 0;
    }
    return 1;
}

// Players are friends of players (a named remote player only while it
// says so); monsters of monsters.
#pragma push
#pragma optimization_level 1
u8 CCreature::IsFriendOf(Creature* other_) {
    CCreature* other = (CCreature*)other_;
    u16 type = mType;
    if (type & 0x10) {
        if (other->mType == 0x4013 && PF(other, s8, 0x411)) {
            return PF(other, s8, 0x413) != 0;
        }
        return (other->mType >> 4) & 1;
    }
    if (type & 0x20) {
        return (other->mType >> 5) & 1;
    }
    return 0;
}
#pragma pop

extern "C" void fn_3_243FC(CCreature* c, int a, int frame);

// An element taken on (shown from the frame); fire and ice stop a burning one.
extern "C" void fn_3_20310(CCreature* c, int element, int frame) {
    c->mCondition.Add(element);
    PF(c, s16, 0x33C) = frame;
    if ((element == 4 || element == 3) && (s8)c->unk4A) {
        fn_3_243FC(c, 0, frame);
    }
}

void CCreature::ShowFieldReflect(int kind, int frame) {
    mCondition.Drop(kind);
    CF(s16, 0x33C) = frame;
}

// Warping in and out (condition 0x19).
extern "C" void fn_3_203C0(CCreature* c, int condition) {
    if (condition == 0x19) {
        c->mWarpCount++;
    }
}

extern "C" void fn_3_203D8(CCreature* c, int condition) {
    if (condition == 0x19) {
        c->mWarpCount--;
    }
}

// The zone map (gCamera+0x108); its objects are the areas a creature may
// be blocked by.
static inline CameraField* ZoneField() {
    return (CameraField*)((u8*)&gCamera + CAM_OFS(0x108));
}
static const volatile u32 sBlockedFlag = 0x10; // FieldObject: no walls (the original loads it from .rodata)
extern "C" u8 fn_3_206D8(CCreature* c, const Vec2* pos, int a);

static inline FieldObject* AreaAt(u16 i) {
    return ZoneField()->GetObject(i);
}

// Whether the creature can stand with every area but one blocked; if
// not, the host is told.
extern "C" void fn_3_203F0(CCreature* c, u16 area) {
    Vec2 pos = c->mPos;
    if (c->mMover.mActive) {
        pos = *(Vec2*)&c->mMover;
    }
    if (!ZoneField()->mObjects) {
        while (true) {
        }
    }
    u32 flag = sBlockedFlag;
    for (u16 i = 0; i < ZoneField()->mHead.mObjectCount; i++) {
        AreaAt(i)->mFlags |= flag;
    }
    fn_3_206D8(c, &pos, 3);
    AreaAt(area)->mFlags &= ~0x10;
    u8 blocked = fn_3_206D8(c, &pos, 3) == 0;
    for (u16 i = 0; i < ZoneField()->mHead.mObjectCount; i++) {
        FieldObject* a = AreaAt(i);
        if (a->mFlags & 4) {
            a->mFlags |= sBlockedFlag;
        } else {
            a->mFlags &= ~0x10;
        }
    }
    if (blocked) {
        u16 id = c->mId;
        if (NetMsgBegin(0x15A)) {
            NetMsgWriteU16(id);
            NetMsgWriteU16(area);
            NetMsgEnd();
        }
    }
}

extern const char* const lbl_3_rodata_26B14; // (placeholders)
extern const char* const lbl_3_rodata_26B18;
extern const char* const lbl_3_rodata_26B1C;

// Why an action can't be done (0-2).
extern "C" const char* fn_3_205EC(int reason) {
    switch (reason) {
    case 2:
        return lbl_3_rodata_26B14;
    case 0:
        return lbl_3_rodata_26B18;
    case 1:
        return lbl_3_rodata_26B1C;
    }
    return 0;
}

extern "C" CCreature* fn_3_8754C(CCreature* c); // the creature holding it (placeholder)

// The walk speed (a held creature moves at its holder's).
extern "C" f32 fn_3_20644(CCreature* c) {
    if (c->V74() && !(c->mFlags21 & 0x80)) {
        c = fn_3_8754C(c);
    }
    return c->WalkSpeed(c->mWalkMode);
}

void CCreature::SetModelFlag(u8 value) {
    if (mModel) {
        *((u8*)mModel + 0xBC6A) = value;
    }
}

extern "C" void fn_3_206C0(CCreature* c, u8 value) {
    if (c->mModel) {
        *((u8*)c->mModel + 0xBC6B) = value;
    }
}

extern "C" u8 fn_3_87148(CCreature* c, Camera* camera, const Vec2* pos, int a); // can stand at pos (placeholder)

extern "C" u8 fn_3_206D8(CCreature* c, const Vec2* pos, int a) {
    return fn_3_87148(c, &gCamera, pos, a);
}

// The control last sent: none, at the creature's place and facing.
extern "C" void fn_3_2070C(CCreature* c) {
    c->m386 = 0;
    PF(c, f32, 0x370) = c->mPos.x;
    PF(c, f32, 0x374) = c->mPos.y;
    PF(c, f32, 0x378) = c->mFacing;
}

// One-pointer holders (unk_0385AC.cpp, unk_00CB2C.cpp).
struct PointerSlot {
    void Set(void* p);
    void* Get();

    void* mPtr;
};
struct CreatureRef {
    void Refresh();
    CCreature* mCreature;
};

#include "game/main/mpsStream.h"
// ManualMsgSender::Begin and Send (src/shared/ManualMsgSender.cpp), by their
// symbol names.
#define fn_3_368C Begin__15ManualMsgSenderFUs
#define fn_3_36A4 Send__15ManualMsgSenderFv
extern "C" {
mpsStream* fn_3_368C(void* sender, int id); // begins a manual message (CManualMsgSender)
void fn_3_36A4(void* sender);                // ends it
extern u8 gManualMsgSender[];
}

// Whether the creature has moved since its position was last sent.
static inline u8 SentPosDiffers(const CCreature* c) {
    u8 moved = 0;
    if (*(f32*)((u8*)c + 0x370) != c->mPos.x || *(f32*)((u8*)c + 0x374) != c->mPos.y) {
        moved = 1;
    }
    return moved;
}

// Sends the creature's control (and the chain it leads) when it changed.
// The facing is sent from a word copy of the sent facing.
// Identity inline: passing a value through it changes MWCC's register allocation (docs/permuter.md).
template <class T> static inline T ReadRef(T& v) { return v; }
u8 CCreature::SetControl(int control, int b, int c, int d) {
    u8 changed = 0;
    if (!(u8)control || (u8)c) {
        CF(s16, 0x362) = 60;
    }
    if ((u8)c) {
        m386 = control;
        changed = 1;
        CF(f32, 0x370) = *(f32*)((u8*)&mMover + 0);
        CF(f32, 0x374) = *(f32*)((u8*)&mMover + 4);
        CF(f32, 0x378) = *(f32*)((u8*)&mMover + 8);
        goto done;
    }
    if (mMover.mActive) {
        goto done;
    }
    if ((u8)d || !V74()) {
        if (m386 != (u8)control || SentPosDiffers(this) || CF(f32, 0x378) != mFacing) {
            m386 = control;
            changed = 1;
            CF(f32, 0x370) = mPos.x;
            CF(f32, 0x374) = mPos.y;
            CF(f32, 0x378) = mFacing;
        }
    }
    if (V74()) {
        goto done;
    }
    {
        PointerSlot it;
        it.Set(this);
        CCreature* chain[CAMERA_SLOTS];
        u32 n = 0;
        while (it.mPtr) {
            chain[n] = (CCreature*)it.Get();
            if (n != 0) {
                if (PF(chain[n], s8, 0x368)) {
                    break;
                }
                changed = changed | chain[n]->SetControl(control, b, 0, 1);
            }
            ((CreatureRef*)&it)->Refresh();
            n++;
        }
        if ((u8)d || !changed) {
            goto done;
        }
        if (m386) {
            if (n == 1) {
                u32 facing = CF(u32, 0x378);
                Vec2 pos = *(Vec2*)((u8*)this + 0x370);
                u16 id = ReadRef(mId);
                if (NetMsgBegin(0x138)) {
                    NetMsgWriteU16(id);
                    NetMsgWriteU8(b);
                    NetMsgWriteVec2(&pos);
                    NetMsgWriteFloatPtr((f32*)&facing);
                    NetMsgEnd();
                }
            } else {
                mpsStream* s = fn_3_368C(gManualMsgSender, 0x139);
                s->WriteS16(mId);
                s->WriteU8(b);
                s->WriteU32(n);
                for (u32 i = 0; i < n; i++) {
                    s->WriteVec2((const f32*)((u8*)chain[i] + 0x370));
                    s->WriteF32((const f32*)((u8*)chain[i] + 0x378));
                }
                fn_3_36A4(gManualMsgSender);
            }
        } else if (n == 1) {
            u32 facing = CF(u32, 0x378);
            Vec2 pos = *(Vec2*)((u8*)this + 0x370);
            u16 id = ReadRef(mId);
            if (NetMsgBegin(0x13A)) {
                NetMsgWriteU16(id);
                NetMsgWriteU8(b);
                NetMsgWriteVec2(&pos);
                NetMsgWriteFloatPtr((f32*)&facing);
                NetMsgEnd();
            }
        } else {
            mpsStream* s = fn_3_368C(gManualMsgSender, 0x13B);
            s->WriteS16(mId);
            s->WriteU8(b);
            s->WriteU32(n);
            for (u32 i = 0; i < n; i++) {
                s->WriteVec2((const f32*)((u8*)chain[i] + 0x370));
                s->WriteF32((const f32*)((u8*)chain[i] + 0x378));
            }
            fn_3_36A4(gManualMsgSender);
        }
    }
done:
    return changed;
}

// Faces an angle and locks the facing.
extern "C" void fn_3_20AD4(CCreature* c, const f32* angle) {
    c->mFlags23 &= ~0x10;
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *angle;
    }
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing2E8 = c->mFacing;
    }
    c->mFlags23 |= 0x10;
}

struct Angle {
    f32 value;
    bool Clamp(f32 lo, f32 hi);
    f32 Distance(const Angle& other) const;
    f32 Direction(const Angle& other) const;
};
f32 NormalizeAngle(f32 angle);
extern "C" f32 fn_3_20C50(CCreature* c);

// Turns the shown facing toward the facing at the turn speed (or over a
// set number of frames).
extern "C" void fn_3_20B18(CCreature* c) {
    f32 speed = fn_3_20C50(c);
    c->m385 = c->mTurning;
    f32 left = ((Angle*)&c->mFacing)->Distance(*(Angle*)&c->mFacing2E8);
    s16 frames = PF(c, s16, 0x394);
    if (frames != 0) {
        if (frames > 0) {
            PF(c, s16, 0x394)--;
        }
        if (PF(c, s16, 0x394) == 0) {
            if (!(c->mFlags23 & 0x10)) {
                c->mFacing2E8 = c->mFacing;
            }
            PF(c, f32, 0x390) = 0.0f;
        } else {
            f32 a = NormalizeAngle(c->mFacing2E8 + NormalizeAngle(speed));
            if (!(c->mFlags23 & 0x10)) {
                c->mFacing2E8 = a;
            }
        }
    } else if (left <= speed) {
        PF(c, f32, 0x390) = 0.0f;
        c->mTurning = 0;
        if (0.0f != left && !(c->mFlags23 & 0x10)) {
            c->mFacing2E8 = c->mFacing;
        }
    } else {
        f32 dir = ((Angle*)&c->mFacing2E8)->Direction(*(Angle*)&c->mFacing);
        f32 a = NormalizeAngle(c->mFacing2E8 + NormalizeAngle(speed * dir));
        if (!(c->mFlags23 & 0x10)) {
            c->mFacing2E8 = a;
        }
    }
}


// The turn speed: set, or by kind (players and held creatures turn faster).
extern "C" f32 fn_3_20C50(CCreature* c) {
    f32 speed = PF(c, f32, 0x390);
    if (0.0f != speed) {
        return speed;
    }
    if (c->CanGuard()) {
        return 0.5235988f;
    }
    if (c->V74()) {
        return 0.17453293f;
    }
    if (c->mType == 0x4011 || c->mType == 0x4012) {
        return 0.5235988f;
    }
    if (c->mType == 0x4013 && !PF(c, s8, 0x411) && !PF(c, s8, 0x412)) {
        return 0.5235988f;
    }
    return 0.2617994f;
}

// Hovering: 0 off, 1 risen, 2 bobbing; the height keeps the creature where it is.
void CCreature::PlayLoopMotion(int motion) {
    f32 before = GroundHeight();
    mFlags21 |= 2;
    switch (motion) {
    case 1:
        mFlags21 |= 4;
        mFlags21 &= ~8;
        break;
    case 2:
        mFlags21 |= 4;
        mFlags21 |= 8;
        break;
    case 0:
        mFlags21 &= ~4;
        mFlags21 &= ~8;
        break;
    }
    CF(f32, 0x2F4) = 0.0f;
    mHeight = before + mHeight - GroundHeight();
}

void CCreature::SnapToGround() {
    f32 before = GroundHeight();
    mFlags21 &= ~2;
    mFlags21 &= ~4;
    mFlags21 &= ~8;
    mHeight = before + mHeight - GroundHeight();
}

extern "C" {
double cos(double x);
double sin(double x);
Vec3* fn_80008E84(Vec3* out, const Vec2* pos); // a field point (main.dol)
f32 fn_3_21258(CCreature* c);
}

// The creature's position: its point, swaying when shaken, at its height.
Vec3 CCreature::GetPosition() {
    Vec3 p;
    fn_80008E84(&p, &mPos);
    if (CF(int, 0x350) == 1) {
        f32 c = cos(CF(f32, 0x35C));
        p.x += CF(f32, 0x358) * c;
    }
    f32 ground = GroundHeight();
    f32 h = fn_3_21258(this);
    p.y = h + ground;
    return p;
}


// The height above the ground (hovering and bobbing, and shaken).
f32 CCreature::GroundHeight() {
    f32 h = mHeight;
    s8 flags = mFlags21;
    if ((flags >> 1) & 1) {
        h += 5.0f;
        if (flags & 4) {
            f32 s = sin(CF(f32, 0x2F4));
            h += s * ((mFlags21 & 8) ? 1.5f : 0.5f);
        }
    }
    if (CF(int, 0x350) == 2) {
        h += CF(f32, 0x358) * (f32)cos(CF(f32, 0x35C));
    }
    return h;
}

extern "C" void fn_3_2360C(CCreature* c);

static inline bool NoneSet(const s8* flags, int count) {
    while (count--) {
        if (flags[count]) {
            return false;
        }
    }
    return true;
}

// Keeps a held or holding creature's facing within its allowed arc.
extern "C" void fn_3_21004(CCreature* c) {
    u8 bound = 0;
    if (c->V74() || c->V78()) {
        bound = 1;
    }
    if (!bound) {
        return;
    }
    bool free = NoneSet(&c->mBinds, 1) && !(c->mFlags21 & 0x80);
    if (!free) {
        return;
    }
    fn_3_2360C(c);
    if (31.415928f == PF(c, f32, 0x2EC)) {
        return;
    }
    Angle a;
    a.value = c->mFacing;
    bool clamped = a.Clamp(PF(c, f32, 0x2EC), PF(c, f32, 0x2F0));
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = a.value;
    }
    if (clamped && !c->V74()) {
        c->SetFacing(NormalizeAngle(PF(c, f32, 0x2EC)));
    }
}

// Whether the facing is within the allowed arc.
extern "C" bool fn_3_2114C(CCreature* c) {
    fn_3_2360C(c);
    if (31.415928f != PF(c, f32, 0x2EC)) {
        Angle a;
        a.value = c->mFacing;
        return !a.Clamp(PF(c, f32, 0x2EC), PF(c, f32, 0x2F0));
    }
    return 1;
}

extern "C" f32 fn_3_14048(CameraField* field, const Vec3* pos, s16* cells, int* out); // the ground's height

// The ground's height at the creature (its cells remembered).
f32 CCreature::GroundY() {
    f32 y = 0.0f;
    CameraField* field = gCamera.GetField();
    if (field) {
        Vec3 p;
        fn_80008E84(&p, &mPos);
        int out = 0;
        y = fn_3_14048(field, &p, mCells, &out);
        if (mCells[0] == -1) {
            y = -1.0f;
        }
    }
    return y;
}

// The same, leaving the remembered cells alone.
extern "C" f32 fn_3_21258(CCreature* c) {
    f32 y = 0.0f;
    CameraField* field = gCamera.GetField();
    if (field) {
        Vec3 p;
        fn_80008E84(&p, &c->mPos);
        int out = 0;
        s16 cells[4];
        for (int i = 0; i < 4; i++) {
            cells[i] = c->mCells[i];
        }
        y = fn_3_14048(field, &p, cells, &out);
        if (cells[0] == -1) {
            y = -1.0f;
        }
    }
    return y;
}

// The ground's height at a point.
f32 GroundYAt(const Vec2* pos) {
    f32 y = 0.0f;
    CameraField* field = gCamera.GetField();
    if (field) {
        Vec3 p;
        fn_80008E84(&p, pos);
        int out = 0;
        s16 cells[4];
        for (int i = 0; i < 4; i++) {
            cells[i] = -1;
        }
        y = fn_3_14048(field, &p, cells, &out);
        if (cells[0] == -1) {
            y = -1.0f;
        }
    }
    return y;
}

void CreatureEffect(CCreature* c, int anim, u8 priority, int mode, bool hold, int arg, int speed);

// Sinks into the ground (or rises): the shadow and a player's shield follow.
extern "C" void fn_3_213D4(CCreature* c, u8 on, u8 sound) {
    if (on) {
        CreatureEffect(c, 10, 2, 1, 0, 0, 1);
        c->mSunk = 1;
        c->mModel->SetShadow(1);
        if (c->mType & 0x10) {
            ((AppearanceCPlayer*)c->mModel)->SetShieldShow(1);
        }
        if (sound) {
            fn_8002A3F8(9, c->GetPosition(), 100, 0, 1);
        }
    } else {
        c->StopMotionEffect();
        c->mSunk = 0;
        c->mModel->SetShadow(0);
        if (c->mType & 0x10) {
            ((AppearanceCPlayer*)c->mModel)->SetShieldShow(0);
        }
    }
}

// A disguise: another model.
extern "C" void fn_3_214B8(CCreature* c, int model) {
    c->VBC();
    c->InitModel(model, 0);
}

void CCreature::SetForm(int form) {
    VBC();
    m24 = form;
    InitModel(form, 1);
}

extern "C" s8 lbl_3_bss_5B78C; // (placeholder)

// In areas 0x6B-0x6D and 0x80-0x81.

// A costume on (0x251, or 0x249 in some areas) or off.
void CCreature::SetCostume(int on) {
    int model = 0;
    if ((u8)on) {
        model = 0x251;
    }
    if (lbl_3_bss_5B78C) {
        switch (*(int*)((u8*)GetCamera() + CAMERA_AREA)) {
        case 0x6B:
        case 0x6C:
        case 0x6D:
        case 0x80:
        case 0x81:
            model = 0x249;
            break;
        }
    }
    VBC();
    InitModel(model, 2);
}

// Whether the creature wears the area's costume.
extern "C" u8 fn_3_21618(CCreature* c) {
    if (!lbl_3_bss_5B78C) {
        return 0;
    }
    if (((u8*)c->GetStatus())[0xB] != 0x10) {
        return 0;
    }
    switch (*(int*)((u8*)c->GetCamera() + CAMERA_AREA)) {
    case 0x6B:
    case 0x6C:
    case 0x6D:
    case 0x80:
    case 0x81:
        return 1;
    }
    return 0;
}

// Back to its own model and name.
void CCreature::ResetModel() {
    m24 = 0;
    VBC();
    InitModel(unk2, 0);
    mLabel.SetText(GetName());
}

void CCreature::VBC() {
    while (true) {
    }
}

f32 GetDirAngle(s8 dir); // (main.dol)

// Builds the model at the creature (mode 2 keeps its facing).
void CCreature::InitModel(int model, int mode) {
    if (!mModel) {
        while (true) {
        }
    }
    Vec3 pos(mPos.x, 0.0f, mPos.y);
    f32 angle;
    if (mode == 2) {
        angle = mFacing;
    } else {
        angle = GetDirAngle(0);
    }
    if (!mModel->Setup(model, &pos, mode, angle)) {
        while (true) {
        }
    }
}


// Per frame: the model follows the creature, the label and balloon its
// head; the bobbing and the shaking run on.
void CCreature::UpdateModel() {
    if (mModel) {
        Vec3 p = GetPosition();
        if (mDodgeFree) {
            mModel->SetPosition(&p);
        }
        if (mTurnFree) {
            mModel->SetAngle(mFacing2E8);
        }
        mModel->V14();
        *(Vec3*)&mFloatText = p;
        *(Vec3*)((u8*)GetBalloon() + 0x18) = p;
        Vec3 head;
        mModel->HeadPosition(&head);
        p = head;
        *(Vec3*)((u8*)GetBalloon() + 0x4) = p;
    }
    if (((mFlags21 >> 1) & 1) && (mFlags21 & 4)) {
        CF(f32, 0x2F4) += (mFlags21 & 8) ? 0.05235988f : 0.10471976f;
    }
    if (CF(int, 0x350) != 0) {
        f32 a = CF(f32, 0x35C) + 3.1415927f / CF(f32, 0x354);
        while (a < 0.0f) {
            a += 6.2831855f;
        }
        while (a > 6.2831855f) {
            a -= 6.2831855f;
        }
        CF(f32, 0x35C) = a;
        if (CF(s16, 0x360) >= 0 && --CF(s16, 0x360) <= 0) {
            CF(int, 0x350) = 0;
        }
    }
}

// Plays an animation on the creature's model.
void CreatureEffect(CCreature* c, int anim, u8 priority, int mode, bool hold, int arg, int speed) {
    c->mModel->PlayAnim(mode, anim, priority, hold, arg, speed);
}

void CCreature::StopMotionEffect() {
    if (mModel) {
        mModel->ClearFlag69();
    }
}

class MotionStateCCWarpOut : public MotionStateCCreature {
public:
    MotionStateCCWarpOut(int motion);
    u8 unk4[0x14];
};
class MotionStateCCCycloneOut : public MotionStateCCreature {
public:
    MotionStateCCCycloneOut();
    u8 unk4[0x10];
};
class MotionStateCCHoleOut : public MotionStateCCreature {
public:
    MotionStateCCHoleOut(int motion);
    u8 unk4[0x14];
};
class MotionStateCCGetouted : public MotionStateCCreature {
public:
    MotionStateCCGetouted(int motion);
    u8 unk4[0x1C];
};
extern "C" u8 fn_3_2469C(CCreature* c);

// Leaving by a kind of exit: warp, cyclone, hole, or thrown out.
extern "C" void fn_3_21A24(CCreature* c, int kind) {
    switch (kind) {
    case 1:
    case 6:
        c->ChangeMotion(new (c) MotionStateCCWarpOut(0xFF));
        break;
    case 2:
        if (fn_3_2469C(c)) {
            c->ChangeMotion(new (c) MotionStateCCWarpOut(8));
        } else {
            c->ChangeMotion(new (c) MotionStateCCWarpOut(0xFF));
        }
        break;
    case 3:
        c->ChangeMotion(new (c) MotionStateCCCycloneOut);
        break;
    case 4:
    case 5:
        c->ChangeMotion(new (c) MotionStateCCHoleOut(0xFF));
        break;
    case 8:
        c->ChangeMotion(new (c) MotionStateCCGetouted(5));
        break;
    case 0:
    case 7:
    case 9:
        break;
    }
}

// Motion states made here (their own units). Sizes from the original's news.
#define MOTION_CLASS(Name, size, params)            \
    class Name : public MotionStateCCreature {      \
    public:                                         \
        Name params;                                \
        u8 unk4[(size) - 4];                        \
    };
MOTION_CLASS(MotionStateCCWarpIn, 0x14, ())
MOTION_CLASS(MotionStateCCCycloneIn, 0x14, ())
MOTION_CLASS(MotionStateCCHoleIn, 0x14, ())
MOTION_CLASS(MotionStateCCGetoutedIn, 0xC, (int motion))
MOTION_CLASS(MotionStateCCJumpOut, 0x24, (const Vec2& from, const Vec2& to))
MOTION_CLASS(MotionStateCCDroped, 0xC, ())
MOTION_CLASS(MotionStateCCGolemAceOut, 0x28, (const Vec2& from, const Vec2& to, s16 frames))
MOTION_CLASS(MotionStateCCUseToolBoomerang, 0x3FC, (int item, const ActionTargetList* targets))
MOTION_CLASS(MotionStateCCThrowItem, 0x3F0, (CCreature* owner, const ActionTargetList* targets, int item))
MOTION_CLASS(MotionStateCCUseItemHealWidely, 0x3F4, (int item, const ActionTargetList* targets))
MOTION_CLASS(MotionStateCCThrow, 0xAC, (CCreature* owner, int motion, const Vec2& to, f32 height, int frames))
MOTION_CLASS(MotionStateCCUseItemBigBraveSwordToDevil, 0x3F4, (int item, const ActionTargetList* targets))
MOTION_CLASS(MotionStateCCUseItemBigBraveSwordNormal, 0x3F4, (int item, const ActionTargetList* targets))
MOTION_CLASS(MotionStateCCUseItemShieldBigBrave, 0x3F4, (int item, const ActionTargetList* targets))

// Arriving by a kind of entrance.
extern "C" void fn_3_21B78(CCreature* c, int kind) {
    switch (kind) {
    case 1:
    case 2:
    case 5:
    case 7:
        c->ChangeMotion(new (c) MotionStateCCWarpIn);
        break;
    case 3:
        c->ChangeMotion(new (c) MotionStateCCCycloneIn);
        break;
    case 4:
    case 6:
        c->ChangeMotion(new (c) MotionStateCCHoleIn);
        break;
    case 8:
        c->ChangeMotion(new (c) MotionStateCCGetoutedIn(5));
        break;
    case 9:
        c->ChangeMotion(new (c) MotionStateCCJumpOut(Vec2(c->mPos), Vec2(c->mPos)));
        break;
    case 0xA:
        c->ChangeMotion(new (c) MotionStateCCDroped);
        break;
    case 0xD:
        c->ChangeMotion(new (c) MotionStateCCGolemAceOut(Vec2(c->mPos), Vec2(c->mPos), 30));
        break;
    case 0xC: {
        CCreature* me = gLocalPlayer;
        if (me) {
            c->ChangeMotion(new (c) MotionStateCCJumpOut(Vec2(me->mPos), Vec2(c->mPos)));
        }
        break;
    }
    }
}

extern "C" void fn_3_19BC4(ActionTarget* dst, const ActionTarget* src); // ActionTarget's copy

// Room for an ActionTarget that its copy (fn_3_19BC4) fills in: the
// original builds the copy without running the default constructor first.
struct ActionTargetRaw {
    u32 w[7];
};

// Using an item: its motion by item.
extern "C" void fn_3_21D84(CCreature* c, int item, const ActionTargetList* targets) {
    switch (item) {
    case 0x93:
    case 0x94:
    case 0x95:
    case 0x96:
    case 0x97:
        c->ChangeMotion(new (c) MotionStateCCUseToolBoomerang(item, targets));
        break;
    case 0x7A:
    case 0x7B:
    case 0x7C:
    case 0x7D:
    case 0x7F:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x8B:
    case 0x8C:
    case 0x98:
        c->ChangeMotion(new (c) MotionStateCCThrowItem(c, targets, item));
        break;
    case 0x7E:
        c->ChangeMotion(new (c) MotionStateCCUseItemHealWidely(item, targets));
        break;
    case 0x78:
    case 0x79:
        u16 id = (*targets)[0].mId;
        if (id == c->mId) {
            ActionParam param;
            param.a = 2;
            param.b = 0x79;
            ActionTargetRaw t;
            fn_3_19BC4((ActionTarget*)&t, &(*targets)[0]);
            ((ActionTarget*)&t)->Apply(c, 0, &param);
        } else {
            c->ChangeMotion(new (c) MotionStateCCUseItem(item, targets));
        }
        break;
    case 0x8A:
        if (*((u8*)&(*targets)[0] + 0x8) == 0) {
            Vec2 to;
            to.x = *(f32*)((u8*)targets + 0x10);
            to.y = *(f32*)((u8*)targets + 0x14);
            c->ChangeMotion(new (c) MotionStateCCThrow(c, 0xF6, to, 0.0f, 30));
        } else {
            c->ChangeMotion(new (c) MotionStateCCUseItem(item, targets));
        }
        break;
    case 0x33:
        if (targets->mCount == 1 && (*targets)[0].mKind == 0x3E) {
            c->ChangeMotion(new (c) MotionStateCCUseItemBigBraveSwordToDevil(item, targets));
        } else {
            c->ChangeMotion(new (c) MotionStateCCUseItemBigBraveSwordNormal(item, targets));
        }
        break;
    case 0x55:
        c->ChangeMotion(new (c) MotionStateCCUseItemShieldBigBrave(item, targets));
        break;
    default:
        c->ChangeMotion(new (c) MotionStateCCUseItem(item, targets));
        break;
    }
}

// Technique motions (their own units). Inline ones only set their vtable
// after the technique's; sizes from the original's news.
#define TECH_CLASS(Name, Base, size, params)        \
    class Name : public Base {                      \
    public:                                         \
        Name params;                                \
        u8 pad[(size) - sizeof(Base)];              \
    };
#define TECH_CLASS0(Name, Base, params)             \
    class Name : public Base {                      \
    public:                                         \
        Name params;                                \
    };
#define TECH_INLINE(Name, Base, size)                                                      \
    class Name : public Base {                                                             \
    public:                                                                                \
        Name(int technique, const ActionTargetList* targets) : Base(technique, targets) {} \
        virtual int GetId();                                                               \
        u8 pad[(size) - sizeof(Base)];                                                     \
    };
#define TECH_INLINE0(Name, Base)                                                           \
    class Name : public Base {                                                             \
    public:                                                                                \
        Name(int technique, const ActionTargetList* targets) : Base(technique, targets) {} \
        virtual int GetId();                                                               \
    };
#define TL (int technique, const ActionTargetList* targets)
class MotionStateCCFeatHeal : public MotionStateCCTechnique {
public:
    MotionStateCCFeatHeal(int technique, const ActionTargetList* targets) : MotionStateCCTechnique(technique, targets) {}
    virtual int GetId();
    static void HealNow(CCreature* actor, ActionTargetList* targets);
};
TECH_INLINE0(MotionStateCCTechHealWidely, MotionStateCCTechnique)
class MotionStateCCSpellLightning : public MotionStateCCTechnique {
public:
    MotionStateCCSpellLightning(int technique, const ActionTargetList* targets) : MotionStateCCTechnique(technique, targets) {}
    virtual int GetId();
    static void Strike(CCreature* caster, int technique, ActionTargetArray* targets);
};
TECH_INLINE0(MotionStateCCSpellFire, MotionStateCCTechnique)
TECH_INLINE0(MotionStateCCSpellBlast, MotionStateCCTechnique)
TECH_INLINE0(MotionStateCCSpellFrost, MotionStateCCTechnique)
TECH_INLINE0(MotionStateCCSpellPlasmaDash, MotionStateCCTechnique)
TECH_CLASS0(MotionStateCCSpellDevilCurse, MotionStateCCTechnique, TL)
TECH_CLASS(MotionStateCCFeatBlowAround, MotionStateCCTechnique, 0x3F8, TL)
TECH_INLINE(MotionStateCCSpellAbsorb, MotionStateCCTechnique, 0x400)
TECH_INLINE0(MotionStateCCSpellWideDefault, MotionStateCCTechnique)
TECH_INLINE0(MotionStateCCFeatBlock, MotionStateCCTechnique)
TECH_CLASS0(MotionStateCCFeatPenetrateGuardAttack, MotionStateCCTechnique, (CCreature* owner, const ActionTargetList* targets))
TECH_CLASS0(MotionStateCCFeatUnfailingAttack, MotionStateCCTechnique, (CCreature* owner, const ActionTargetList* targets))
TECH_CLASS0(MotionStateCCFeatRemoteAttack, MotionStateCCTechnique, TL)
TECH_CLASS0(MotionStateCCFeatAttackTwice, MotionStateCCTechnique, TL)
TECH_CLASS0(MotionStateCCFeatCombo, MotionStateCCTechnique, TL)
TECH_CLASS(MotionStateCCFeatTransform, MotionStateCCTechnique, 0x3F8, TL)
TECH_CLASS(MotionStateCCFeatRevertDisguise, MotionStateCCTechnique, 0x3F8, TL)
TECH_CLASS0(MotionStateCCFeatConceal, MotionStateCCTechnique, TL)
TECH_CLASS0(MotionStateCCFeatTeletransport, MotionStateCCTechnique, TL)
TECH_CLASS(MotionStateCCFeatSearchTreasure, MotionStateCCTechnique, 0x3F8, TL)
TECH_CLASS(MotionStateCCFeatField, MotionStateCCTechnique, 0x408, TL)
TECH_INLINE0(MotionStateCCFeatExploitToRecover, MotionStateCCTechnique)
TECH_CLASS0(MotionStateCCFeatExploitToRecoverLifePow, MotionStateCCTechnique, (CCreature* owner, int technique, const ActionTargetList* targets))
TECH_CLASS0(MotionStateCCFeatExploitToRevival, MotionStateCCTechnique, (CCreature* owner, int technique, const ActionTargetList* targets))
TECH_INLINE0(MotionStateCCFeatExchangeLife, MotionStateCCTechnique)
TECH_INLINE0(MotionStateCCFeatColdBreathRemotely, MotionStateCCTechnique)
TECH_CLASS0(MotionStateCCFeatZapWidely, MotionStateCCTechnique, TL)
TECH_CLASS0(MotionStateCCFeatBarrage, MotionStateCCTechnique, TL)
TECH_CLASS(MotionStateCCFeatSentinelBeam, MotionStateCCTechnique, 0x408, TL)
TECH_CLASS(MotionStateCCFeatSentinelZapWidely, MotionStateCCTechnique, 0x3F8, TL)
TECH_CLASS(MotionStateCCFeatSentinelFlash, MotionStateCCTechnique, 0x3F8, TL)
TECH_CLASS(MotionStateCCFeatSpotRadiation, MotionStateCCTechnique, 0x3F8, TL)
TECH_INLINE(MotionStateCCFeatThroughWall, MotionStateCCTechnique, 0x3F8)
TECH_INLINE(MotionStateCCSpellDoppelganger, MotionStateCCTechnique, 0x400)
TECH_INLINE(MotionStateCCFeatDivide, MotionStateCCTechniqueOpMsg, 0x484)
TECH_CLASS0(MotionStateCCFeatRockstoneWidely, MotionStateCCTechnique, TL)
TECH_INLINE0(MotionStateCCFeatSlashAround, MotionStateCCTechnique)
TECH_INLINE0(MotionStateCCFeatEarthquake, MotionStateCCTechnique)
TECH_INLINE(MotionStateCCFeatHighJumpKick, MotionStateCCTechnique, 0x40C)
TECH_INLINE(MotionStateCCFeatWarp, MotionStateCCTechnique, 0x404)
TECH_INLINE0(MotionStateCCFeatRedirectCreature, MotionStateCCTechnique)

class MotionStateCCDevilTransform : public MotionStateCCreature {
public:
    MotionStateCCDevilTransform(s8 toDevil);
    u8 unk4[4];
};

// A shot: its effect, then how it hits.
struct TechShotSpec {
    EffectSpec mSpec;
    int mShotA;
    int mDelay;
};
class MotionStateCCTechShot : public MotionStateCCTechnique {
public:
    MotionStateCCTechShot(int technique, const ActionTargetList* targets, const TechShotSpec& spec)
        : MotionStateCCTechnique(technique, targets), mShot(spec) {}
    virtual int GetId();
    TechShotSpec mShot;
};

struct TechBeamSpec {
    EffectSpec mSpec;
    int mBeamA;
};
class MotionStateCCTechBeam : public MotionStateCCTechniqueOpMsg {
public:
    MotionStateCCTechBeam(int technique, const ActionTargetList* targets, const TechBeamSpec& spec)
        : MotionStateCCTechniqueOpMsg(technique, targets), mBeam(spec) {}
    virtual int GetId();
    TechBeamSpec mBeam;
};

#define CHANGE(expr) c->ChangeMotion(expr)

// Doing a technique: its motion by technique.
extern "C" void fn_3_220CC(CCreature* c, int technique, const ActionTargetList* targets) {
    switch (technique) {
    case 0x5:
    case 0x6:
    case 0x7:
    case 0xA:
    case 0xB:
    case 0xA1:
    case 0xA2:
        c->mMotions.Change(new (c) MotionStateCCFeatHeal(technique, targets));
        break;
    case 0x8:
    case 0x9:
    case 0xB3:
    case 0xB4:
        c->mMotions.Change(new (c) MotionStateCCTechHealWidely(technique, targets));
        break;
    case 0xBA:
    case 0xBB:
    case 0xBC:
    case 0xBD:
    case 0xBE:
    case 0xF2:
    case 0xF3:
        CHANGE(new (c) MotionStateCCSpellLightning(technique, targets));
        break;
    case 0x97:
    case 0x98:
    case 0x99:
        MotionStateCCSpellLightning::Strike(c, technique, (ActionTargetArray*)targets);
        break;
    case 0x9C:
        MotionStateCCAction::ApplyDefault(c, (ActionTargetArray*)targets);
        break;
    case 0x9A:
    case 0x9B:
        MotionStateCCFeatHeal::HealNow(c, (ActionTargetList*)targets);
        break;
    case 0xB5:
    case 0xB6:
    case 0xB7:
    case 0xB8:
    case 0xB9:
    case 0xF1:
        CHANGE(new (c) MotionStateCCSpellFire(technique, targets));
        break;
    case 0xC1:
    case 0xC2:
    case 0xC3:
    case 0xF4:
        CHANGE(new (c) MotionStateCCSpellBlast(technique, targets));
        break;
    case 0xC4:
        CHANGE(new (c) MotionStateCCSpellFrost(technique, targets));
        break;
    case 0xE2:
        CHANGE(new (c) MotionStateCCSpellPlasmaDash(0xE2, targets));
        break;
    case 0xF0:
        CHANGE(new (c) MotionStateCCSpellDevilCurse(technique, targets));
        break;
    case 0x1D:
        CHANGE(new (c) MotionStateCCFeatBlowAround(technique, targets));
        break;
    case 0xC9:
    case 0xCA:
    case 0xCB:
    case 0xCC:
        CHANGE(new (c) MotionStateCCSpellAbsorb(technique, targets));
        break;
    case 0xD1:
    case 0xD3:
    case 0xD5:
    case 0xD8:
    case 0xD9:
    case 0xDB:
        CHANGE(new (c) MotionStateCCSpellWideDefault(technique, targets));
        break;
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0xA3:
        CHANGE(new (c) MotionStateCCFeatBlock(technique, targets));
        break;
    case 0x18:
        CHANGE(new (c) MotionStateCCFeatPenetrateGuardAttack(c, targets));
        break;
    case 0x28:
        CHANGE(new (c) MotionStateCCFeatUnfailingAttack(c, targets));
        break;
    case 0x2A:
    case 0xAA:
        CHANGE(new (c) MotionStateCCFeatRemoteAttack(technique, targets));
        break;
    case 0x61:
        CHANGE(new (c) MotionStateCCFeatAttackTwice(technique, targets));
        break;
    case 0x62:
    case 0x63:
    case 0x64:
        CHANGE(new (c) MotionStateCCFeatCombo(technique, targets));
        break;
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
    case 0x3E:
        CHANGE(new (c) MotionStateCCFeatTransform(technique, targets));
        break;
    case 0x3F:
    case 0x40:
        CHANGE(new (c) MotionStateCCFeatRevertDisguise(technique, targets));
        break;
    case 0x42:
        CHANGE(new (c) MotionStateCCFeatConceal(technique, targets));
        break;
    case 0x20:
        CHANGE(new (c) MotionStateCCFeatTeletransport(technique, targets));
        break;
    case 0x22:
        CHANGE(new (c) MotionStateCCFeatSearchTreasure(technique, targets));
        break;
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x9E:
        CHANGE(new (c) MotionStateCCFeatField(technique, targets));
        break;
    case 0x32:
        CHANGE(new (c) MotionStateCCFeatExploitToRecover(technique, targets));
        break;
    case 0x33:
        CHANGE(new (c) MotionStateCCFeatExploitToRecoverLifePow(c, technique, targets));
        break;
    case 0x34:
    case 0xA0:
        CHANGE(new (c) MotionStateCCFeatExploitToRevival(c, technique, targets));
        break;
    case 0x35:
        {
            TechShotSpec spec = {{0x653, 0, -1, 1.0f, 9, 0, 1, 3, 0, 0}, 4, 10};
            CHANGE(new (c) MotionStateCCTechShot(technique, targets, spec));
        }
        break;
    case 0x36:
        {
            TechShotSpec spec = {{0x651, 0, -1, 1.0f, 9, 0, 1, 5, 0, 0}, 4, 10};
            CHANGE(new (c) MotionStateCCTechShot(technique, targets, spec));
        }
        break;
    case 0x8F:
        CHANGE(new (c) MotionStateCCFeatExchangeLife(technique, targets));
        break;
    case 0x5C:
    case 0x65:
    case 0x66:
    case 0x67:
    case 0x68:
        {
            TechBeamSpec spec = {{0x58D, 0, 10, 1.0f, 9, 2, 1, 6, 0, 0}, 4};
            switch (technique) {
            case 0x65:
                spec.mSpec.mVariant = 2;
                spec.mSpec.unk6 = 13;
                break;
            case 0x66:
                spec.mSpec.mVariant = 5;
                spec.mSpec.unk6 = 13;
                break;
            case 0x67:
                spec.mSpec.mVariant = 0;
                spec.mSpec.unk6 = 13;
                break;
            case 0x68:
                spec.mSpec.mVariant = 1;
                spec.mSpec.unk6 = 13;
                break;
            }
            CHANGE(new (c) MotionStateCCTechBeam(technique, targets, spec));
        }
        break;
    case 0x1F:
    case 0x27:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
    case 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
    case 0x50:
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x56:
    case 0x57:
    case 0x58:
    case 0x5A:
    case 0x5B:
    case 0x5E:
    case 0x5F:
    case 0x60:
    case 0x69:
    case 0x6A:
    case 0x6B:
    case 0x6C:
    case 0x6D:
    case 0x6E:
    case 0x6F:
    case 0x70:
    case 0x72:
    case 0x73:
    case 0x74:
    case 0x75:
    case 0x76:
    case 0x77:
    case 0x78:
    case 0x79:
    case 0x7A:
    case 0x7B:
    case 0x7C:
    case 0x7D:
    case 0x7E:
    case 0x7F:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x89:
    case 0x90:
        CHANGE(new (c) MotionStateCCTechniqueOpMsg(technique, targets));
        break;
    case 0x59:
        CHANGE(new (c) MotionStateCCFeatColdBreathRemotely(technique, targets));
        break;
    case 0x83:
        CHANGE(new (c) MotionStateCCFeatZapWidely(technique, targets));
        break;
    case 0x84:
        CHANGE(new (c) MotionStateCCFeatBarrage(technique, targets));
        break;
    case 0x85:
        CHANGE(new (c) MotionStateCCFeatSentinelBeam(technique, targets));
        break;
    case 0x86:
        CHANGE(new (c) MotionStateCCFeatSentinelZapWidely(technique, targets));
        break;
    case 0x87:
        CHANGE(new (c) MotionStateCCFeatSentinelFlash(technique, targets));
        break;
    case 0x88:
        CHANGE(new (c) MotionStateCCFeatSpotRadiation(technique, targets));
        break;
    case 0x5D:
        CHANGE(new (c) MotionStateCCFeatThroughWall(technique, targets));
        break;
    case 0xEE:
    case 0xEF:
        CHANGE(new (c) MotionStateCCSpellDoppelganger(technique, targets));
        break;
    case 0x8E:
        CHANGE(new (c) MotionStateCCFeatDivide(technique, targets));
        break;
    case 0x8C:
    case 0x8D:
        CHANGE(new (c) MotionStateCCFeatRockstoneWidely(technique, targets));
        break;
    case 0x29:
    case 0xAF:
        CHANGE(new (c) MotionStateCCFeatSlashAround(technique, targets));
        break;
    case 0x91:
        CHANGE(new (c) MotionStateCCFeatEarthquake(technique, targets));
        break;
    case 0x92:
        CHANGE(new (c) MotionStateCCFeatHighJumpKick(technique, targets));
        break;
    case 0x95:
        CHANGE(new (c) MotionStateCCFeatWarp(technique, targets));
        break;
    case 0x94:
        CHANGE(new (c) MotionStateCCFeatRedirectCreature(technique, targets));
        break;
    case 0x93:
        CHANGE(new (c) MotionStateCCDevilTransform(1));
        break;
    case 0x71:
        break;
    default:
        CHANGE(new (c) MotionStateCCTechnique(technique, targets));
        break;
    }
}

template <>
void TState<CCreature>::Enter(CCreature* owner) {
}

template <>
void TState<CCreature>::Exit(CCreature* owner) {
}

void CCreature::ChangeMotion(MotionStateCCreature* state) {
    mMotions.Change(state);
}

void CCreature::ToIdleMotion() {
    mMotions.Change(0);
}

extern "C" void* fn_8001983C(void* objects, u16 id); // an object by ID (main.dol)

// The creature it is held by (0) or holds (1).
#pragma push
#pragma optimization_level 1
extern "C" CCreature* fn_3_22EC0(CCreature* c, u8 which) {
    return (CCreature*)fn_8001983C(&gObjectTable, (&c->mHeldBy)[which]);
}
#pragma pop

// Whether the creature sees hidden things (a buff, or a sharp enough eye).
u8 CanSeeHidden(CCreature* c) {
    u8 sees = 0;
    if ((c->mBuffs & 0x8000) || PF(c, f32, 0x388) >= 0.5f) {
        sees = 1;
    }
    return sees;
}

// Whether the creature is hidden from the local player.
extern "C" u8 fn_3_22F28(CCreature* c) {
    u8 hidden = 0;
    CCreature* me = gLocalPlayer;
    if ((!me || !CanSeeHidden(me)) && PF(c, u8, 0x307) == 5) {
        hidden = 1;
    }
    return hidden;
}

// Holds another creature.
void CCreature::VC8(CCreature* other, int effect) {
    VC4(1, other->mBeamNode);
    other->VC4(0, mBeamNode);
    other->unk36A = 0;
    PF(other, s16, 0x362) = 60;
    mModel->Hold(other->mBeamNode, effect);
    if (mType & 0x10) {
        ((CPlayer*)this)->V100(0);
    }
    if (other->mType & 0x10) {
        ((CPlayer*)other)->V100(0);
    }
}

extern "C" void fn_3_239A4(CCreature* c, u8 held, u8 holding);

// Lets go: of the creature holding it, and of the one it holds.
#pragma push
#pragma optimization_level 2
extern "C" void fn_3_23068(CCreature* c, u8 held, u8 holding) {
    if (held) {
        CCreature* holder = fn_3_22EC0(c, 0);
        if (!holder) {
            while (true) {
            }
        }
        if (holder->mHolding != c->mBeamNode) {
            while (true) {
            }
        }
        c->VC4(0, 0xFFFF);
        holder->VC4(1, 0xFFFF);
        u16 node = c->mBeamNode;
        holder->mModel->Detach(node);
        fn_3_239A4(holder, 0, 1);
    }
    if (holding) {
        CCreature* other = fn_3_22EC0(c, 1);
        if (!other) {
            while (true) {
            }
        }
        if (other->mHeldBy != c->mBeamNode) {
            while (true) {
            }
        }
        c->VC4(1, 0xFFFF);
        other->VC4(0, 0xFFFF);
        u16 node = other->mBeamNode;
        c->mModel->Detach(node);
        fn_3_239A4(other, 1, 0);
    }
    fn_3_239A4(c, held, holding);
}
#pragma pop

void CCreature::SetFlagPair(int index, int on) {
    if ((u32)index >= 2) {
        while (true) {
        }
    }
    if ((u8)on) {
        ((u8*)&mBinds)[(u32)index >> 3] |= 1 << (index & 7);
    } else {
        ((u8*)&mBinds)[(u32)index >> 3] &= ~(1 << (index & 7));
    }
    mModel->UpdateBind(0);
}

// Whether the creature can be led (a free-standing monster).
extern "C" u8 fn_3_2324C(CCreature* c) {
    u8 led = 0;
    u8 boss;
    u8 notMonster = 1;
    boss = 0;
    u8 still = 0;
    u8 ok = 1;
    if (((u8*)c->V4C())[2] != 3 && ((u8*)c->V4C())[0xB] != 0x10) {
        ok = 0;
    }
    if (!ok && ((u8*)c->V4C())[0xB] != 0x12) {
        notMonster = 0;
    }
    if (!notMonster && !c->mMover.mActive) {
        still = 1;
    }
    if (still && !c->CanGuard()) {
        boss = 1;
    }
    if (boss) {
        u8 held = 0;
        if (c->V78() && fn_3_22EC0(c, 1)->unk368) {
            held = 1;
        }
        if (!held) {
            led = 1;
        }
    }
    return led;
}

f32 CreatureDistance(CCreature* a, CCreature* b);
extern "C" int fn_3_86D94(CCreature* c, Vec2* out, int a, Camera* camera, const Vec2* from, const f32* angle,
                          int b, int view, f32 range, f32 step, int d); // a free spot beside (placeholder)

// Leads a monster beside the creature: 0 moved, 1 not yet, 2 timed out,
// 3 blocked, 4 already near.
static inline f32 Reach(CCreature* c) {
    return 0.1f * c->mModel->ScaledSize() + c->mRadius;
}
static inline f32 Reach2(CCreature* c) {
    return c->mRadius + 0.1f * c->mModel->ScaledSize();
}

extern "C" int fn_3_23390(CCreature* c, CCreature* target, u8 quiet) {
    f32 mineSize = c->mModel->ScaledSize();
    f32 theirSize = target->mModel->ScaledSize();
    f32 mine = 0.1f * mineSize + c->mRadius;
    f32 range = mine + target->mRadius + 0.1f * theirSize;
    if (CreatureDistance(c, target) > range) {
        if (!fn_3_2324C(target)) {
            return 1;
        }
        if (target->mFlags23 & 8) {
            if (!(target->mType & 0x80)) {
                while (true) {
                }
            }
            if (quiet) {
                while (true) {
                }
            }
            if (--PF(c, s16, 0x362) <= 0) {
                PF(c, s16, 0x362) = 60;
                return 2;
            }
            return 1;
        }
        int view = target->VCC();
        if (!quiet) {
            int mine = c->VCC();
            switch (view) {
            case 0:
                view = mine;
                break;
            case 1:
                if (mine == 3) {
                    view = mine;
                }
                break;
            }
        }
        f32 angle;
        AngleBetween(&angle, c, target);
        Vec2 spot;
        int found = fn_3_86D94(target, &spot, 1, c->GetCamera(), &c->mPos, &angle, 0x2D, view, range, 0.017453292f,
                               target->m3EU);
        if (found > 0) {
            target->mPos = spot;
            target->unk36A = 0;
            return 0;
        }
        if (!quiet && found == -1 && (target->mFlags21 & 1) && target->unk36A == 0) {
            target->unk36A = 60;
            return 3;
        }
        return 1;
    }
    PF(c, s16, 0x362) = 60;
    return 4;
}

extern "C" u8 fn_3_871F0(CCreature* c, Camera* camera, const Vec2* pos, int a); // out of view (placeholder)

int CCreature::VCC() {
    int far = 0;
    if (fn_3_871F0(this, &gCamera, &mPos, 0)) {
        far = 2;
    }
    return far;
}

static inline f32 WrapAngle(f32 a) {
    while (a < 0.0f) {
        a += 6.2831855f;
    }
    while (a > 6.2831855f) {
        a -= 6.2831855f;
    }
    return a;
}

extern "C" void fn_3_2385C(CCreature* c, f32* lo, f32* hi, f32 a0, f32 a1, f32 b0, f32 b1);

// The facing arc a held or holding creature may turn within (none: the
// 31.415928 sentinel).
#pragma push
#pragma opt_common_subs off
extern "C" void fn_3_2360C(CCreature* c) {
    f32 holdLo = 31.415928f;
    f32 holdHi = holdLo;
    f32 heldLo = holdLo;
    f32 heldHi = holdLo;
    CCreature* other = fn_3_22EC0(c, 1);
    if (other) {
        f32 a;
        AngleBetween(&a, c, other);
        holdLo = WrapAngle(-2.3561945f + a);
        holdHi = WrapAngle(a);
    }
    other = fn_3_22EC0(c, 0);
    if (other) {
        f32 a;
        AngleBetween(&a, c, other);
        heldLo = WrapAngle(a);
        heldHi = WrapAngle(2.3561945f + a);
    }
    if (31.415928f != holdLo || 31.415928f != heldLo) {
        fn_3_2385C(c, &PF(c, f32, 0x2EC), &PF(c, f32, 0x2F0), holdLo, holdHi, heldLo, heldHi);
        if (31.415928f == PF(c, f32, 0x2EC)) {
            f32 mid = WrapAngle(0.5f * (heldHi + holdLo + (heldHi > holdLo ? 6.2831855f : 0.0f)));
            PF(c, f32, 0x2F0) = mid;
            PF(c, f32, 0x2EC) = mid;
        }
    } else {
        PF(c, f32, 0x2EC) = 31.415928f;
        PF(c, f32, 0x2F0) = 31.415928f;
    }
}
#pragma pop

// Intersects the arcs [a0, a1] and [b0, b1] (either may be none).
extern "C" void fn_3_2385C(CCreature* c, f32* lo, f32* hi, f32 a0, f32 a1, f32 b0, f32 b1) {
    if (31.415928f == a0 || 31.415928f == a1) {
        *lo = b0;
        *hi = b1;
        return;
    }
    if (31.415928f == b0 || 31.415928f == b1) {
        *lo = a0;
        *hi = a1;
        return;
    }
    if (a0 > a1) {
        a1 += 6.2831855f;
    }
    if (b0 > b1) {
        b1 += 6.2831855f;
    }
    if (a1 < b0) {
        a0 += 6.2831855f;
        a1 += 6.2831855f;
    } else if (b1 < a0) {
        b0 += 6.2831855f;
        b1 += 6.2831855f;
    }
    *lo = a0 >= b0 ? a0 : b0;
    *hi = a1 <= b1 ? a1 : b1;
    if (*lo > *hi) {
        *hi = 31.415928f;
        *lo = 31.415928f;
        return;
    }
    *lo = WrapAngle(*lo);
    *hi = WrapAngle(*hi);
}

extern "C" void fn_3_83E94();

// After letting go: the chain it leads drops its model flag.
extern "C" void fn_3_239A4(CCreature* c, u8 held, u8 holding) {
    if (held) {
        if (c->V74()) {
            while (true) {
            }
        }
        PointerSlot it;
        it.Set(c);
        while (it.mPtr) {
            CCreature* m = (CCreature*)it.Get();
            if (m->mMover.mActive) {
                m->mMover.mMovingFlag = 0;
            } else {
                m->SetModelFlag(0);
            }
            ((CreatureRef*)&it)->Refresh();
        }
    }
    fn_3_83E94();
}

// Whether the camera may move for the creature (not in some areas).
u8 CanControlCamera(CCreature* c) {
    int area = *(int*)((u8*)c->GetCamera() + CAMERA_AREA);
    if (area == 4 || area == 0x22 || area == 0x5C || area == 0xE9) {
        return 0;
    }
    return 1;
}


extern CCreature* gSubPlayer;
int MotionParam6(int motion, int kind); // the attack camera's frames (placeholder)
int MotionParam8(int motion, int kind);
int MotionParamC(int motion, int kind);
int MotionParam10(int motion, int kind);
extern "C" {
void fn_80008F8C(Vec3* pos, const f32* angle, f32 distance); // move along an angle
void fn_3_9DBD4(void* view, CCreature* c, const Vec3* eye, const Vec3* at, int frames, int length, int a, int b,
                f32 yaw, int d); // starts an attack camera (placeholder)
}
int MotionLength(int motion, int kind);

// An attack's camera, for the local player's (or its ally's) attacks.
void CCreature::StartAttack(int motion, CCreature* target) {
    s16 frames = MotionParam6(motion, unk2);
    if (!CanControlCamera(this)) {
        return;
    }
    if (IsGolemAce(unk2) || (target && IsGolemAce(target->unk2))) {
        return;
    }
    if (frames < 1) {
        return;
    }
    if (gSubPlayer) {
        return;
    }
    u8 bound = 0;
    if (V74() || V78()) {
        bound = 1;
    }
    if (bound) {
        return;
    }
    if (CanGuard() && VA0() != 1) {
        return;
    }
    u8 show = 0;
    if (mType == 0x4011) {
        show = 1;
    } else if (V64(gLocalPlayer) && gLocalPlayer->VA0() == 1) {
        show = 1;
    }
    if (!show) {
        return;
    }
    Vec3 eye;
    fn_80008E84(&eye, &mPos);
    Vec3 at;
    fn_80008E84(&at, &mPos);
    // dir stays in a register; facing is the copy whose address is passed.
    f32 dir = mFacing;
    f32 facing = dir;
    f32 yaw = 6.2831855f - dir;
    f32 dist = mRadius * 1.5f;
    if (!CanGuard()) {
        fn_80008F8C(&eye, &facing, dist);
        yaw += 0.34906587f;
        f32 back = NormalizeAngle(3.1415927f + facing);
        fn_80008F8C(&at, &back, 1.5f * dist);
    } else {
        fn_80008F8C(&eye, &facing, dist);
        if (dir < 3.1415927f) {
            yaw += 0.7853982f;
        } else {
            yaw -= 0.7853982f;
        }
    }
    yaw = NormalizeAngle(yaw);
    eye.y = 2.0f + GroundY();
    f32 back = NormalizeAngle(3.1415927f + facing);
    fn_80008F8C(&at, &back, 1.5f * dist);
    at.y = GroundY();
    int d = MotionParam10(motion, unk2);
    int a;
    int b = MotionParamC(motion, unk2);
    a = MotionParam8(motion, unk2);
    int length = MotionLength(motion, unk2);
    fn_3_9DBD4((u8*)gLocalPlayer + 0x72C, this, &eye, &at, frames, length, a, b, yaw, d);
}

int CCreature::V84() {
    return (int)&gCamera;
}

extern "C" {
void fn_3_1FC20(CCreature* c);
void fn_3_24408(CCreature* c);
void fn_3_3D6B0(void* p);
void fn_800398CC(f32 sight); // (main.dol, placeholder)
void fn_3_21004(CCreature* c);
void fn_3_20B18(CCreature* c);
}

// Per frame: stats, moving, motions, facing, blinking, the local
// player's sight, and the hidden flags.
#pragma push
#pragma opt_common_subs off
void CCreature::VDC() {
    fn_3_1FC20(this);
    fn_3_1FFE4(this);
    fn_3_24408(this);
    mMover.Update(this);
    if (!mMover.mActive) {
        unk368 = 0;
    }
    fn_3_3D6B0(m3AC);
    if (mMotions.mCurrent) {
        mMotions.mCurrent->Update(mMotions.mOwner);
    }
    if (mReflect) {
        mReflect->Update(this);
    }
    fn_3_21004(this);
    fn_3_20B18(this);
    if (unk387[0]) {
        unk387[0]--;
    }
    if (mType == 0x4011) {
        f32 step = CF(f32, 0x38C);
        if (step != 0.0f) {
            CF(f32, 0x388) += step;
            if (CF(f32, 0x388) <= 0.0f) {
                CF(f32, 0x388) = 0.0f;
                CF(f32, 0x38C) = 0.0f;
            } else if (CF(f32, 0x388) >= 1.0f) {
                CF(f32, 0x388) = 1.0f;
                CF(f32, 0x38C) = 0.0f;
            }
        }
        fn_800398CC(CF(f32, 0x388));
    }
    if (mFlags21 & 0x10) {
        mFlags36D |= 2;
    } else {
        mFlags36D &= ~2;
    }
    if (mFlags21 & 0x20) {
        mFlags36D |= 4;
    } else {
        mFlags36D &= ~4;
    }
    if (mFlags21 & 0x40) {
        mFlags36D |= 8;
    } else {
        mFlags36D &= ~8;
    }
}
#pragma pop

template <>
void TState<CCreature>::Update(CCreature* owner) {
}

static inline CCreature* const& BinderAt(const BinderList& list, int i) {
    if (i >= list.mCount) {
        while (true) {
        }
    }
    return list.mItems[i];
}

// Whether a creature of the kind binds it.
u8 CCreature::V68(int kind) {
    const BinderList& binders = VA4(1);
    for (int i = 0; i < binders.mCount; i++) {
        if (kind == BinderAt(binders, i)->unk2) {
            return 1;
        }
    }
    return 0;
}

// The binder of the kind.
extern "C" CCreature* fn_3_24074(CCreature* c, int kind) {
    const BinderList& binders = c->VA4(1);
    for (int i = 0; i < binders.mCount; i++) {
        if (kind == BinderAt(binders, i)->unk2) {
            return BinderAt(binders, i);
        }
    }
    return 0;
}

extern "C" void fn_3_1F928(CCreature* c, s16 hp, int frames);
extern const int lbl_3_rodata_26C94; // (placeholder)

// HP taken (shown after a delay); a zombie's charm glows.
#pragma push
#pragma optimization_level 1
extern "C" void fn_3_24114(CCreature* c, int a, int amount, s16 hp, int frames) {
    fn_3_1F928(c, hp, frames);
    if (((u8*)c->GetStatus())[0xB] == 0x21 && c->mHp > 0 && c->GetWeapon() &&
        *(u16*)((u8*)c->GetWeapon() + 4) == 0x66) {
        EffectParam param(0x63, 0x21);
        int at = frames + 1;
        param.unk4 = at;
        param.unk8 = 0xB5;
        param.unkC = lbl_3_rodata_26C94;
        f32 f = amount;
        param.unk10 = f;
        c->StartEffect(&param);
        PF(c, s16, 0x344) = at;
        PF(c, s16, 0x348) = at;
    }
}
#pragma pop


// Dies.
void CCreature::VA8() {
    mHp = 0;
    mActive49 = 1;
    mCondition.DropAll();
}

// Revives.
void CCreature::VAC(s16 hp, s16 power) {
    mActive49 = 0;
    mHp = hp;
    mPower = power;
    mCondition.DropAll();
    MotionStateCCreature* state = mMotions.Current();
    if (state && state->GetId() == 0x6B) {
        ChangeMotion(0);
    }
    fn_3_83E94();
}

extern const char* const lbl_3_rodata_268C4; // (placeholder)

// Faces an angle with a word over its head.
void CCreature::VB4(const f32* facing) {
    { FloatText* ft = &mFloatText; ft->ShowDefault(lbl_3_rodata_268C4); }
    if (!(mFlags23 & 0x10)) {
        mFacing = *facing;
    }
    if (!(mFlags23 & 0x10)) {
        mFacing2E8 = mFacing;
    }
}


// Guards (shown at once).
extern "C" void fn_3_243A8(CCreature* c) {
    fn_3_243FC(c, 1, -1);
    CreatureEffect(c, 4, 2, 1, 0, 0, 1);
}

extern "C" void fn_3_243FC(CCreature* c, int guarding, int frames) {
    c->unk4A = guarding;
    PF(c, s16, 0x34A) = frames;
}

// Per frame: the guard's look ends with its time.
extern "C" void fn_3_24408(CCreature* c) {
    if (PF(c, s16, 0x34A) == 0 && !(s8)c->unk4A && (int)*((u8*)c->mModel + 0xBC48) == 4) {
        c->StopMotionEffect();
    }
    if (PF(c, s16, 0x34A) >= 0) {
        PF(c, s16, 0x34A)--;
    }
}

class MotionStateCCGuardStart : public MotionStateCCMES {
public:
    MotionStateCCGuardStart() : MotionStateCCMES(0x9D) {}
    virtual int GetId();
};

// Guards (with its motion).
extern "C" void fn_3_24474(CCreature* c) {
    fn_3_243FC(c, 1, -1);
    c->mMotions.Change(new (c) MotionStateCCGuardStart);
}

extern const char* const lbl_3_rodata_26A28; // (placeholder)

// Stops guarding; a broken guard says so.
extern "C" void fn_3_24534(CCreature* c, const u8* msg) {
    fn_3_243FC(c, 0, -1);
    if ((int)*((u8*)c->mModel + 0xBC48) == 4) {
        c->StopMotionEffect();
    }
    if (msg[2]) {
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26A28); }
        fn_8002A3F8(0x74, c->GetPosition(), 100, 0, 1);
    }
}

// Shakes (a kind-6 creature to the end).
extern "C" void fn_3_245F0(CCreature* c, int on) {
    if (on) {
        if (c->unk2 == 6) {
            c->mModel->PlayAnim(1, 7, 2, 0, -1, 1);
            c->mModel->ShakeToEnd();
        } else {
            c->mModel->PlayAnim(1, 4, 2, 0, -1, 1);
        }
    }
}

extern "C" void fn_3_3D50C(void* effects, const EffectParam* param);

void CCreature::StartEffect(const EffectParam* param) {
    fn_3_3D50C(m3AC, param);
}

// Whether the creature can warp out with its own motion (alive, and not
// of kinds 3 or 4).
#pragma push
#pragma optimization_level 1
extern "C" u8 fn_3_2469C(CCreature* c) {
    u8 can = 0;
    u8 alive = 0;
    bool dead = c->mHp == 0;
    if (!dead && ((u8*)c->V4C())[2] != 4) {
        alive = 1;
    }
    if (alive && ((u8*)c->V4C())[2] != 3) {
        can = 1;
    }
    return can;
}
#pragma pop

class MotionStateCCFeatMeditate : public MotionStateCCTechnique {
public:
    MotionStateCCFeatMeditate(int technique, const ActionTargetList* targets);
    u8 unk3F4[4];
};

// Meditates.
void CCreature::VD4() {
    ActionTargetList none;
    mMotions.Change(new (this) MotionStateCCFeatMeditate(0xC, &none));
}

// Stops meditating.
void CCreature::VD8() {
    mMotions.Change(0);
}

extern "C" void fn_3_24880(CCreature* c) {
    c->VD4();
}

void CCreature::SetExpression(int effect, int frames) {
    mModel->SetEffect(effect, frames);
}

extern "C" void fn_3_248D0(CCreature* c) {
    c->mModel->ClearEffect();
}

// Shaken: sideways (1) or up and down (2), with a speed and size.
void CCreature::Knockback(int kind, int frames, f32 speed, f32 size) {
    if (kind == 0) {
        while (true) {
        }
    }
    if (!speed) {
        while (true) {
        }
    }
    CF(int, 0x350) = kind;
    CF(f32, 0x354) = speed;
    CF(f32, 0x358) = size;
    CF(s16, 0x360) = frames;
    CF(f32, 0x35C) = 0.0f;
}

extern "C" void fn_3_2492C(CCreature* c) {
    PF(c, int, 0x350) = 0;
}

void CCreature::EndFieldReflect() {
    if (mReflect) {
        mReflect->Exit(this);
        mReflect = 0;
    }
}

extern "C" void fn_3_1F6C8(CCreature* c);

extern "C" void fn_3_24988(CCreature* c) {
    fn_3_1F6C8(c);
}

// The host's move messages: to a point with a facing (+4, +0xC).
extern "C" void fn_3_249A8(CCreature* c, const u8* msg) {
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), 0, 0, msg[2], 0.0f);
}

extern "C" void fn_3_249F0(CCreature* c, const u8* msg) {
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), ((const s8*)msg)[0x14] != 0, 0, 0,
                    *(const f32*)(msg + 0x10));
}

extern "C" void fn_3_24A44(CCreature* c, const u8* msg) {
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), 0, 1, msg[2], 0.0f);
}

extern "C" {
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to); // the angle from one point to another
f32 fn_8000874C(const Vec2* a, const Vec2* b);                  // the distance
}

// Walks to a point, facing it.
extern "C" void fn_3_24A8C(CCreature* c, const u8* msg) {
    f32 facing;
    f32 angle;
    fn_800087E0(&angle, &c->mPos, (const Vec2*)(msg + 4));
    facing = angle;
    c->mMover.Start(c, (const Vec2*)(msg + 4), &facing, 0, 1, 0, 0.0f);
}

// Slides to a point (at most a tenth of a frame's... the speed by distance).
extern "C" void fn_3_24B04(CCreature* c, const u8* msg) {
    f32 speed = fn_8000874C(&c->mPos, (const Vec2*)(msg + 4)) / 9.0f;
    if (speed > 1.0) {
        speed = 1.0f;
    }
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), 1, 1, 0, speed);
}

extern "C" void fn_3_24B84(CCreature* c, const u8* msg) {
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), 1, 1, 1, 0.0f);
}

extern "C" void fn_3_24BCC(CCreature* c, const u8* msg) {
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), 1, 1, 2, 0.0f);
}

// A chain's move: each member to its point, all arriving together.
extern "C" void fn_3_24C14(CCreature* c, mpsStream* s) {
    u16 id;
    s->ReadU16(&id);
    u8 mode;
    s->ReadU8(&mode);
    u32 count;
    s->ReadU32(&count);
    if (c->V74()) {
        return;
    }
    f32 speed = c->WalkSpeed(mode);
    f32 frames;
    PointerSlot it;
    it.Set(c);
    for (u32 i = 0; it.mPtr && i < count; i++) {
        CCreature* m = (CCreature*)it.Get();
        Vec2 to;
        s->ReadVec2((f32*)&to);
        f32 facing;
        s->ReadAngle(&facing);
        if (i == 0) {
            frames = fn_8000874C(&m->mPos, &to) / speed;
            if (0.0f == frames) {
                frames = 1.0f;
            }
        }
        m->mMover.Start(m, &to, &facing, 1, 0, 0, fn_8000874C(&m->mPos, &to) / frames);
        ((CreatureRef*)&it)->Refresh();
    }
}

extern "C" void fn_3_24D78(CCreature* c, mpsStream* s) {
    u16 id;
    s->ReadU16(&id);
    u8 mode;
    s->ReadU8(&mode);
    u32 count;
    s->ReadU32(&count);
    if (c->V74()) {
        return;
    }
    f32 speed = c->WalkSpeed(mode);
    f32 frames;
    PointerSlot it;
    it.Set(c);
    for (u32 i = 0; it.mPtr && i < count; i++) {
        CCreature* m = (CCreature*)it.Get();
        Vec2 to;
        s->ReadVec2((f32*)&to);
        f32 facing;
        s->ReadAngle(&facing);
        if (i == 0) {
            frames = fn_8000874C(&m->mPos, &to) / speed;
            if (0.0f == frames) {
                frames = 1.0f;
            }
        }
        m->mMover.Start(m, &to, &facing, 1, 1, 0, fn_8000874C(&m->mPos, &to) / frames);
        ((CreatureRef*)&it)->Refresh();
    }
}

extern "C" void fn_3_24EDC(CCreature* c, const u8* msg) {
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), 1, 0, 0, 2.0f);
}

// A chain's quick move (each member at speed 2).
extern "C" void fn_3_24F24(CCreature* c, mpsStream* s) {
    u16 id;
    s->ReadU16(&id);
    u32 count;
    s->ReadU32(&count);
    PointerSlot it;
    it.Set(c);
    for (u32 i = 0; it.mPtr && i < count; i++) {
        CCreature* m = (CCreature*)it.Get();
        Vec2 to;
        s->ReadVec2((f32*)&to);
        f32 facing;
        s->ReadAngle(&facing);
        m->mMover.Start(m, &to, &facing, 1, 0, 0, 2.0f);
        ((CreatureRef*)&it)->Refresh();
    }
}

extern "C" void fn_3_24FFC(CCreature* c, const u8* msg) {
}

// The host's flag messages (msg[2]: on).
extern "C" void fn_3_25000(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags22 |= 4;
    } else {
        c->mFlags22 &= ~4;
    }
}

extern "C" void fn_3_2502C(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags22 |= 8;
    } else {
        c->mFlags22 &= ~8;
    }
}

extern const char* const lbl_3_rodata_26CBC; // (placeholders)
extern const char* const lbl_3_rodata_26CC0;

extern "C" void fn_3_25058(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags22 |= 0x10;
    } else {
        c->mFlags22 &= ~0x10;
    }
    if (((const s8*)msg)[2]) {
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26CBC); }
    } else {
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26CC0); }
    }
}

extern "C" void fn_3_2510C(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags22 |= 0x20;
    } else {
        c->mFlags22 &= ~0x20;
    }
}

extern "C" void fn_3_206C0(CCreature* c, u8 value);

extern "C" void fn_3_25138(CCreature* c, const u8* msg) {
    fn_3_206C0(c, ((const s8*)msg)[2] != 0);
}

extern "C" void fn_3_2516C(CCreature* c, const u8* msg) {
}

extern "C" {
void fn_3_B0A0(Balloon* balloon); // clears it (placeholder)
void fn_3_AE88(Balloon* balloon);
void fn_3_AF70(Balloon* balloon, int kind, const void* text, int a, u8 b, u8 d); // says (placeholder)
}

// The host's balloon messages.
extern "C" void fn_3_25170(CCreature* c, const u8* msg) {
    Balloon* balloon = c->GetBalloon();
    fn_3_B0A0(balloon);
    balloon->Set(msg + 8);
}

extern "C" void fn_3_251B8(CCreature* c, const u8* msg) {
    fn_3_AF70(c->GetBalloon(), *(const int*)(msg + 4), msg + 8, 1, 0, ((const s8*)msg)[0x9E] != 0);
}

extern "C" void fn_3_2520C(CCreature* c, const u8* msg) {
    int other = *(const u16*)(msg + 0x9E) != gLocalPlayer->mId ? 1 : 0;
    fn_3_AF70(c->GetBalloon(), *(const int*)(msg + 4), msg + 8, other, ((const s8*)msg)[0xA0] != 0, ((const s8*)msg)[0xA1] != 0);
}

extern "C" void fn_3_25298(CCreature* c) {
    fn_3_AE88(c->GetBalloon());
}

extern "C" void fn_3_252BC(CCreature* c, const u8* msg) {
    fn_3_AF70(c->GetBalloon(), *(const int*)(msg + 4), msg + 8, 2, 0, 0);
}

extern "C" void fn_3_25300(CCreature* c) {
    fn_3_B0A0(c->GetBalloon());
}

extern "C" void fn_3_25324(CCreature* c) {
    Balloon* b = c->GetBalloon();
    b->unk100 = 0;
}

static char sEmptyMessage[4] = ""; // an empty balloon message

extern "C" void fn_3_2534C(CCreature* c) {
    Balloon* balloon = c->GetBalloon();
    balloon->Set(sEmptyMessage);
    balloon->unk104 = 0;
}

extern "C" {
void fn_3_8C00(NameLabel* label);   // clears it (placeholder)
void fn_3_877A0(CCreature* c, u8 talking);
}

// Talking: the window shows the creature's name.
extern "C" void fn_3_2538C(CCreature* c, const u8* msg) {
    fn_3_8C00((NameLabel*)lbl_3_bss_5C12C);
    if (((const s8*)msg)[3]) {
        ((NameLabel*)lbl_3_bss_5C12C)->SetText(c->GetName());
    }
#ifndef MODULE_ALONE
    fn_3_877A0(c, ((const s8*)msg)[2] != 0);
#endif
}

extern "C" void fn_3_25418(CCreature* c, const u8* msg) {
    { FloatText* ft = &c->mFloatText; ft->ShowDefault((const char*)(msg + 8)); }
}

extern const char* const lbl_3_rodata_26CC4; // (placeholder)

extern "C" void fn_3_25458(CCreature* c) {
    { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26CC4); }
}

extern "C" void fn_3_254A4(CCreature* c) {
    c->VA8();
}

extern "C" void fn_3_254D0(CCreature* c, const u8* msg) {
    c->VAC(*(const s16*)(msg + 2), *(const s16*)(msg + 4));
}

extern "C" void fn_3_25508(CCreature* c, const u8* msg) {
    c->SetHp(*(const s16*)(msg + 2));
}

extern "C" void fn_3_85F64(CCreature* c, s16 power);

extern "C" void fn_3_25538(CCreature* c, const u8* msg) {
    fn_3_85F64(c, *(const s16*)(msg + 2));
}

extern "C" void fn_3_1FA80(CCreature* c, int exp);

extern "C" void fn_3_2555C(CCreature* c, const u8* msg) {
    fn_3_1FA80(c, *(const int*)(msg + 4));
    c->SetHp(*(const s16*)(msg + 8));
    fn_3_85F64(c, *(const s16*)(msg + 0xA));
}

extern "C" void fn_3_255BC(CCreature* c, const u8* msg) {
    c->m30 = *(const f32*)(msg + 4);
}

class CControllablePlayer;
extern "C" CControllablePlayer* fn_3_1EFB0(CCreature* c);

// Facing messages: at once, turning fully, or at a speed.
extern "C" void fn_3_255C8(CCreature* c, const u8* msg) {
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *(const f32*)(msg + 4);
    }
    PF(c, f32, 0x90) = *(const f32*)(msg + 4);
    PF(c, f32, 0x390) = 0.0f;
    if (IsLocalPlayer(c)) {
        CControllablePlayer* player = fn_3_1EFB0(c);
        PF(player, f32, 0x434) = *(const f32*)(msg + 4);
    }
}

extern "C" void fn_3_25648(CCreature* c, const u8* msg) {
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *(const f32*)(msg + 4);
    }
    PF(c, f32, 0x90) = *(const f32*)(msg + 4);
    PF(c, f32, 0x390) = 6.2831855f;
    if (IsLocalPlayer(c)) {
        CControllablePlayer* player = fn_3_1EFB0(c);
        PF(player, f32, 0x434) = *(const f32*)(msg + 4);
    }
}

extern "C" void fn_3_256C8(CCreature* c, const u8* msg) {
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *(const f32*)(msg + 4);
    }
    PF(c, f32, 0x90) = *(const f32*)(msg + 4);
    PF(c, f32, 0x390) = *(const f32*)(msg + 8);
    if (IsLocalPlayer(c)) {
        CControllablePlayer* player = fn_3_1EFB0(c);
        PF(player, f32, 0x434) = *(const f32*)(msg + 4);
    }
}

static inline int Abs(int x) {
    return x < 0 ? -x : x;
}

// Spins round a number of times on the way to a facing (-1: for ever).
extern "C" void fn_3_25744(CCreature* c, const u8* msg) {
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *(const f32*)(msg + 4);
    }
    int turns = *(const s16*)(msg + 2);
    f32 speed;
    f32 total = 6.2831855f * turns;
    speed = *(const f32*)(msg + 8);
    if (speed > 0.0f) {
        f32 d = c->mFacing - c->mFacing2E8;
        if (0.0f != d) {
            if (d > 0.0f) {
                total += d;
            } else {
                total += 6.2831855f + d;
            }
        }
    } else {
        f32 d = c->mFacing - c->mFacing2E8;
        if (0.0f != d) {
            if (d > 0.0f) {
                total += 6.2831855f - d;
            } else {
                total -= d;
            }
        }
    }
    int frames = __abs((int)(total / speed));
    if (turns == -1) {
        frames = -1;
    }
    PF(c, s16, 0x394) = frames;
    PF(c, f32, 0x390) = *(const f32*)(msg + 8);
}

extern "C" void fn_3_20AD4(CCreature* c, const f32* angle);

extern "C" void fn_3_25838(CCreature* c, const u8* msg) {
    fn_3_20AD4(c, (const f32*)(msg + 4));
}

extern "C" void fn_3_2585C(CCreature* c) {
    c->mFlags23 &= ~0x10;
}

// Put at a point.
extern "C" void fn_3_2586C(CCreature* c, const u8* msg) {
    c->mMover.Stop(c);
    c->mPos = *(const Vec2*)(msg + 4);
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *(const f32*)(msg + 0xC);
    }
}

// Two creatures moved together.
extern "C" void fn_3_258D0(CCreature* c, const u8* msg) {
    c->mMover.Start(c, (const Vec2*)(msg + 4), (const f32*)(msg + 0xC), 1, 0, 0, 0.5f);
    CCreature* other = FindCreature(*(const u16*)(msg + 0x10));
    if (other) {
        other->mMover.Start(other, (const Vec2*)(msg + 0x14), (const f32*)(msg + 0x1C), 1, 0, 0, 0.5f);
    }
}

extern "C" void fn_3_25958(CCreature* c, const u8* msg) {
    PF(c, u16, 0xA0) = *(const u16*)(msg + 2);
}

u32 ReadActionTargets(ActionTargetList* list, void* buf, u32 size);
class CToolItem {
public:
    static void ShowGot(int id, CCreature* creature, CCreature* from);
};
extern const char* gItemNames[];
extern const char* const lbl_3_rodata_2693C; // (placeholders)
extern const char* const lbl_3_rodata_26940;
extern const char* const lbl_3_rodata_26944;
extern "C" int sprintf(char* buf, const char* format, ...);
extern "C" void fn_3_48028(MotionStateCCTechniqueOpMsg* state, const char* message); // sets its message

// An item used (kind 0), or failing to be (with a message).
extern "C" void fn_3_25964(CCreature* c, mpsStream* s) {
    u16 id;
    s->ReadU16(&id);
    ActionTargetList unused;
    u8 kind;
    s->ReadU8(&kind);
    u16 from;
    s->ReadU16(&from);
    u16 b;
    s->ReadU16(&b);
    u16 item;
    s->ReadU16(&item);
    s16 power;
    s->ReadU16((u16*)&power);
    u32 size;
    s->ReadU32(&size);
    if (kind == 0) {
        ActionTargetList targets;
        ReadActionTargets(&targets, s->mCur, size);
        CToolItem::ShowGot(item, c, FindCreature(from));
        fn_3_21D84(c, item, &targets);
        fn_3_85F64(c, power);
    } else {
        ActionTargetList none;
        MotionStateCCTechniqueOpMsg* state = new (c) MotionStateCCTechniqueOpMsg(0x71, &none);
        char text[0x80];
        if (kind == 1) {
            sprintf(text, lbl_3_rodata_2693C, gItemNames[item]);
        } else if (kind == 2) {
            sprintf(text, lbl_3_rodata_26944);
        } else if (kind == 3) {
            sprintf(text, lbl_3_rodata_26940, gItemNames[item]);
        }
        fn_3_48028(state, text);
        c->mMotions.Change(state);
    }
}

// A technique done; one aimed at the local player pulls the camera in.
extern "C" void fn_3_25BCC(CCreature* c, mpsStream* s) {
    u16 id;
    s->ReadU16(&id);
    ActionTargetList targets;
    s16 power;
    s->ReadU16((u16*)&power);
    u8 technique;
    s->ReadU8(&technique);
    u32 size;
    s->ReadU32(&size);
    ReadActionTargets(&targets, s->mCur, size);
    fn_3_85F64(c, power);
    fn_3_220CC(c, technique, &targets);
    if (c->mType == 0x4011) {
        return;
    }
    CameraFollow* follow = &gCamera.mFollow;
    if (!*((u8*)follow + 0xA4)) { // (a follow flag, read through it)
        return;
    }
    CCreature* me = gLocalPlayer;
    for (int i = 0; i < targets.mCount; i++) {
        ActionTarget* t = &targets[i];
        if (t->mId == me->mId) {
            if (!c->V64(me) && !*((u8*)gLocalPlayer + 0x72D)) {
                follow->ResetDistance();
            }
            break;
        }
    }
}

class MotionStateCCMissCast : public MotionStateCCMES {
public:
    MotionStateCCMissCast(int motion, int technique, int reason);
    u8 unk98[8];
};

// A technique failed.
extern "C" void fn_3_25D34(CCreature* c, const u8* msg) {
    fn_3_85F64(c, *(const s16*)(msg + 2));
    c->ChangeMotion(new (c) MotionStateCCMissCast(0x89, msg[4], msg[5]));
}

extern "C" const char* fn_3_205EC(int reason);
extern const char* const lbl_3_rodata_26B20; // (placeholders)
extern const char* const lbl_3_rodata_26B24;
extern const char* const lbl_3_rodata_26B28;
extern const char* const lbl_3_rodata_26B2C;
extern const char* const lbl_3_rodata_26B30;
extern const char* const lbl_3_rodata_26B34;

// Why the local player's action failed, over its head.
extern "C" void fn_3_25DA0(CCreature* c, const u8* msg) {
    if (c->mType != 0x4011) {
        return;
    }
    switch (msg[2]) {
    case 1:
        { const char* t = fn_3_205EC(((const s8*)msg)[3]); FloatText* ft = &c->mFloatText; ft->ShowDefault(t); }
        break;
    case 7:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26B34); }
        break;
    case 3:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26B20); }
        break;
    case 4:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26B24); }
        break;
    case 5:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26B28); }
    case 6:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26B2C); }
        break;
    case 2:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26B30); }
        break;
    }
}

extern "C" void fn_3_25F60(CCreature* c) {
    c->VD4();
}

extern "C" void fn_3_25F8C(CCreature* c) {
    c->VD8();
}

class MotionStateCCParamChanged : public MotionStateCCMES {
public:
    MotionStateCCParamChanged(int motion, const char* format, int value, u8 reaction, int flag)
        : MotionStateCCMES(motion) {
        mFormat = format;
        mValue = value;
        mReaction = reaction;
        mReactionFlag = flag;
    }
    virtual int GetId();

    /* 0x98 */ const char* mFormat;
    /* 0x9C */ int mValue;
    /* 0xA0 */ u8 mReaction;
    /* 0xA4 */ int mReactionFlag;
};
class MotionStateCCDamaged : public MotionStateCCMES {
public:
    MotionStateCCDamaged(int motion, int damage, int reaction);
    u8 unk98[8];
};
class MotionStateCMFakeDead : public MotionStateCCreature {
public:
    MotionStateCMFakeDead();
    u8 unk4[4];
};
struct Random;
extern "C" {
extern Random lbl_801ACAA4;
int fn_8001A938(Random* r, int lo, int hi);
}
extern const char* const lbl_3_rodata_26C80; // (placeholder)

// A reaction the host shows.
extern "C" void fn_3_25FB8(CCreature* c, const u8* msg) {
    MotionStateCCreature* state;
    u8 reaction;
    int hurt;
    int motion;
    int value;
    switch (msg[2]) {
    case 0:
        state = new (c) MotionStateCCParamChanged(0xC3, lbl_3_rodata_26C80, 0, 0x21, 0);
        break;
    case 1:
        state = new (c) MotionStateCCParamChanged(0xBE, lbl_3_rodata_26C80, 0, 0x21, 0);
        break;
    case 2:
        motion = 0xC5;
        reaction = 0xD;
        value = fn_8001A938(&lbl_801ACAA4, 1, 0x7F);
        goto changed;
    case 3:
        motion = 0xC9;
        reaction = 0xE;
        value = fn_8001A938(&lbl_801ACAA4, 1, 0x7F);
        goto changed;
    case 4:
        motion = 0xC7;
        reaction = 0xF;
        value = fn_8001A938(&lbl_801ACAA4, 1, 0x7F);
    changed:
        state = new (c) MotionStateCCParamChanged(motion, 0, 0, reaction, value);
        break;
    case 5:
        hurt = 0x9E;
        goto damaged;
    case 6:
        hurt = 0xA7;
        goto damaged;
    case 7:
        hurt = 0xA4;
        goto damaged;
    case 8:
        hurt = 0xA5;
    damaged: {
        value = fn_8001A938(&lbl_801ACAA4, 10, 0x6F);
        state = new (c) MotionStateCCDamaged(hurt, value, 0x21);
        break;
    }
    case 9:
        state = new (c) MotionStateCMFakeDead;
        break;
    default:
        while (true) {
        }
    }
    c->ChangeMotion(state);
}

extern const char* const lbl_3_rodata_26A0C; // (placeholders)
extern const char* const lbl_3_rodata_26A10;

// Looked at (by msg+2); a message names the looker.
extern "C" void fn_3_261F4(CCreature* c, const u8* msg) {
    CCreature* other = FindCreature(*(const u16*)(msg + 2));
    if (other) {
        const Vec2* to = &other->mPos;
        u8 moved = 0;
        if (c->mPos.x != to->x || c->mPos.y != to->y) {
            moved = 1;
        }
        if (moved) {
            f32 angle;
            fn_800087E0(&angle, &c->mPos, to);
            if (!(c->mFlags23 & 0x10)) {
                c->mFacing = angle;
            }
        }
    }
    if (((const s8*)msg)[4]) {
        ActionTargetList none;
        MotionStateCCTechniqueOpMsg* state = new (c) MotionStateCCTechniqueOpMsg(0x80, &none);
        char text[0x80];
        sprintf(text, lbl_3_rodata_26A0C, FindCreature(*(const u16*)(msg + 2))->GetName());
        fn_3_48028(state, text);
        c->ChangeMotion(state);
    } else {
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26A10); }
    }
}

#include "game/ManualMsgRecver.h"

class ActionTargetReader {
public:
    ActionTargetReader(void* buf, u32 size);
    u8 Next(ActionTarget* target);

    /* 0x00 */ MemReader mReader;
    /* 0x10 */ u32 mSize;
};
class MotionStateCCAttack : public MotionStateCCAction {
public:
    MotionStateCCAttack(const ActionTargetList* targets, int mode, const void* message);
    u8 unk3F0[4];
};

// Attacks the one target in the message.
extern "C" void fn_3_26360(CCreature* c, const u8* msg) {
    fn_3_85F64(c, *(const s16*)(msg + 4));
    if (!FindCreature(*(const u16*)(msg + 2))) {
        while (true) {
        }
    }
    ActionTargetList targets;
    ActionTarget target;
    ActionTargetReader reader((void*)(msg + 0xC), *(const u32*)(msg + 8));
    reader.Next(&target);
    targets.Add(target);
    c->ChangeMotion(new (c) MotionStateCCAttack(&targets, 1, 0));
}

#ifndef MODULE_ALONE // in unk_087CEC.cpp in alone
#include "shared/ActionTargetCopy.inc"
#endif

extern "C" const char* const gMsgMissCast4;
extern "C" const char* const gMsgMissCast5;
extern const char* const lbl_3_rodata_268E4; // (placeholders)
extern const char* const lbl_3_rodata_268E8;
extern const char* const lbl_3_rodata_268EC;
extern const char* const lbl_3_rodata_26908;
extern const char* const lbl_3_rodata_2690C;

// Why a technique can't be used (8: no word).
extern "C" void fn_3_266D0(CCreature* c, const u8* msg) {
    static const char* sReasons[] = {
        lbl_3_rodata_268E4, lbl_3_rodata_268E8, lbl_3_rodata_268EC, lbl_3_rodata_26908,
        gMsgMissCast4,      gMsgMissCast5,      lbl_3_rodata_2690C,
    };
    if (msg[2] != 8) {
        FloatText* text = &c->mFloatText;
        text->ShowDefault(sReasons[msg[2]]);
    }
}

extern "C" void fn_80029A78(int sound, int volume, int pan, int a, int b, int d); // plays a sound

// Moved (with a sound) or turned by the host.
extern "C" void fn_3_267C0(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->VB0((const Vec2*)(msg + 4));
        fn_80029A78(0x67, 100, 0x40, 0, 0, 0);
    } else {
        c->VB4((const f32*)(msg + 0xC));
    }
}

class MotionStateCCReflectBySentinelShield : public MotionStateCCreature {
public:
    MotionStateCCReflectBySentinelShield(s16 frames, u16 node);
    u8 unk4[8];
};

// A sentinel's shield reflects the attack.
extern "C" void fn_3_26830(CCreature* c, const u8* msg) {
    ActionTarget target;
    ActionTargetReader reader((void*)(msg + 8), *(const u32*)(msg + 4));
    reader.Next(&target);
    c->ChangeMotion(new (c) MotionStateCCReflectBySentinelShield(*(const s16*)(msg + 2),
                                                                 FindCreature(target.mId)->mBeamNode));
    target.Apply(c, (s16)(*(const s16*)(msg + 2) + 0xF), &sReflectParam);
}

void PlaySoundAt(int sound, const Vec3& pos, int volume, int delay);

// A shield blocks the attack.
extern "C" void fn_3_268F4(CCreature* c, const u8* msg) {
    ActionTarget target;
    ActionTargetReader reader((void*)(msg + 8), *(const u32*)(msg + 4));
    reader.Next(&target);
    MotionStateCCUseItem::ShowShield(c, *(const s16*)(msg + 2));
    PlaySoundAt(0x106, c->GetPosition(), 100, *(const s16*)(msg + 2));
    ActionParam param = {5, 0};
    target.Apply(c, (s16)(*(const s16*)(msg + 2) + 0xF), &param);
}

// (The hit's effect is EffectCCrFeatBlockGas.)

// A hit of a kind (2-6): the attacker's effect and motion, the flying
// effect, then the target's damage when it lands.
#pragma push
#pragma optimization_level 2
extern "C" void fn_3_269BC(CCreature* c, const u8* msg) {
    EffectParam param;
    int kind = msg[2];
    param.unk4 = *(const s16*)(msg + 4);
    int motions[5] = {0xB0, 0xB1, 0xB2, 0xB3, 0xB4};
    int motion = motions[kind - 2];
    ActionTarget target;
    ActionTargetReader reader((void*)(msg + 0xC), *(const u32*)(msg + 8));
    reader.Next(&target);
    param.mId = 0x63;
    param.unk8 = 0xAE;
    param.unkC = 0;
    param.unk10 = 0;
    param.unk14 = 0x21;
    param.unk18 = 0;
    param.unk8 = motion;
    c->StartEffect(&param);
    int length = MotionLength(motion, *(int*)((u8*)c->mModel + 0xBC44));
    CCreature* other = FindCreature(target.mId);
    switch (kind) {
    case 3:
    case 4:
    case 6: {
        f32 scale[3] = {1.0f, 1.0f, 1.0f};
        EffectSpec spec = {0x5FB, 0, -1, 1.0f, 4, 1, 1, 0, 1, 0};
        spec.unk4 = *(const s16*)(msg + 4);
        spec.mVariant = 4;
        EffectPtr<EffectCCrFeatBlockGas> effect;
        effect.mEffect = new (4) EffectCCrFeatBlockGas(&spec, c, other, (const Vec3*)scale);
        if (effect.mEffect && !effect.mEffect->mAlive) {
            delete effect.mEffect;
            effect.mEffect = 0;
        }
        length = EffectCCrFeatBlockGas::TravelFrames(c, other) + 5;
        break;
    }
    case 5: {
        f32 scale[3] = {1.0f, 1.0f, 1.0f};
        EffectSpec spec = {0x5FB, 0, -1, 1.0f, 4, 1, 1, 0, 1, 0};
        spec.unk4 = *(const s16*)(msg + 4);
        spec.mVariant = 8;
        EffectPtr<EffectCCrFeatBlockGas> effect;
        effect.mEffect = new (4) EffectCCrFeatBlockGas(&spec, c, other, (const Vec3*)scale);
        if (effect.mEffect && !effect.mEffect->mAlive) {
            delete effect.mEffect;
            effect.mEffect = 0;
        }
        length = EffectCCrFeatBlockGas::TravelFrames(c, other) + 5;
        break;
    }
    case 2: {
        EffectSpec spec = {0x5E3, 0, 0, 1.0f, 0, 1, 0, 0, 0x101, 0};
        spec.unk4 = *(const s16*)(msg + 4);
        EffectCCr* effect = new (4) EffectCCr(&spec, other);
        if (effect && !effect->mAlive) {
            delete effect;
        }
        break;
    }
    }
    ActionParam hit = {4, 0};
    hit.b = msg[2];
    target.Apply(c, (s16)(*(const s16*)(msg + 4) + length), &hit);
}
#pragma pop

// A guard broken by the host.
extern "C" void fn_3_26D60(CCreature* c, const u8* msg) {
    c->mBlockLevel = 0;
    c->mModel->ClearFlag69();
    if (msg[2]) {
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26A28); }
        fn_8002A3F8(0x74, c->GetPosition(), 100, 0, 1);
    }
    MotionStateCCreature* state = c->mMotions.Current();
    if (state && state->GetId() == 0x31) {
        c->ChangeMotion(0);
    }
}

class MotionStateCCFieldReflect {
public:
    static void Start(CCreature* owner, int technique, CCreature* caster, s8 show, ActionTargetList* targets);
};

// A field reflect starts.
extern "C" void fn_3_26E44(CCreature* c, mpsStream* s) {
    u16 id;
    s->ReadU16(&id);
    ActionTargetList targets;
    u8 technique;
    s->ReadU8(&technique);
    u16 caster;
    s->ReadU16(&caster);
    s8 show;
    s->ReadS8(&show);
    u32 size;
    s->ReadU32(&size);
    ReadActionTargets(&targets, s->mCur, size);
    MotionStateCCFieldReflect::Start(c, technique, FindCreature(caster), show, &targets);
}

// Elements and conditions the host sets.
extern "C" void fn_3_26F08(CCreature* c, const u8* msg) {
    fn_3_20310(c, msg[2], 0);
    c->mCondition.Play(msg[2], 0);
}

static inline void CheckLevelKind(u32 kind) {
    if (kind < 0xD || kind > 0xF) {
        while (true) {
        }
    }
}

extern "C" void fn_3_26F58(CCreature* c, const u8* msg) {
    CheckLevelKind(msg[2]);
    CCondition* reaction = &c->mCondition;
    reaction->Add(msg[2]);
    int kind = msg[2];
    s8 level = msg[3];
    if (kind < 0xD || kind > 0xF) {
        while (true) {
        }
    }
    reaction->mParams[kind - 0xD] = level;
    reaction->Play(kind, (s8)msg[4]);
}


extern "C" void fn_3_26FE4(CCreature* c, const u8* msg) {
    CCondition* reaction = &c->mCondition;
    reaction->Drop(msg[2]);
    reaction->PlayEnd(msg[2]);
}

extern "C" void fn_3_27030(CCreature* c) {
    c->mCondition.DropAll();
}

extern "C" void fn_8001B56C(int n, char* out); // formats a count
extern "C" void fn_3_10944(u8 effect, CCreature* c, int frame);
extern const char* const lbl_3_rodata_268F0; // (placeholders)
extern const char* const lbl_3_rodata_268F4;
extern const char* const lbl_3_rodata_268F8;
extern const char* const lbl_3_rodata_268FC;
extern const u32 lbl_3_rodata_367D0; // the healing colour (placeholder)

// Healed (0xB: HP, 0xC: power).
extern "C" void fn_3_27054(CCreature* c, const u8* msg) {
    c->SetHp(*(const s16*)(msg + 4));
    char count[0xC];
    fn_8001B56C(*(const s16*)(msg + 6), count);
    char text[0x44];
    switch (msg[2]) {
    case 0xB:
        sprintf(text, lbl_3_rodata_268F0, count);
        break;
    case 0xC:
        sprintf(text, lbl_3_rodata_268F4, count);
        break;
    }
    FloatText* ft = &c->mFloatText;
    ft->unk90 = 7;
    u32 color = lbl_3_rodata_367D0;
    ft->Show(text, &color);
    if (*(const s16*)(msg + 6) > 0) {
        Vec3 p;
        fn_8002A3F8(0x76, *fn_80008E84(&p, &c->mPos), 100, 0, 1);
        CreatureEffect(c, 5, 1, 0, 0, 0xF, 1);
    }
    fn_3_10944(msg[8], c, 0);
}

// Hurt by a condition (poison 0xA, ...), with its motion.
extern "C" void fn_3_27184(CCreature* c, const u8* msg) {
    const char* format;
    int motion;
    switch (msg[6]) {
    case 0xA:
        motion = 0xA9;
        format = lbl_3_rodata_268F0;
        break;
    case 0xB:
        motion = 0xA7;
        format = lbl_3_rodata_268F8;
        break;
    case 0xC:
        motion = 0xA4;
        format = lbl_3_rodata_268FC;
        break;
    default:
        while (true) {
        }
    }
    char count[0xC];
    fn_8001B56C(*(const s16*)(msg + 4), count);
    char text[0x40];
    sprintf(text, format, count);
    FloatText* ft = &c->mFloatText;
    ft->unk90 = 7;
    u32 color = lbl_3_rodata_367D0;
    ft->Show(text, &color);
    if (*(const s16*)(msg + 4) > 0) {
        c->SetHp(*(const s16*)(msg + 2));
        c->ChangeMotion(new (c) MotionStateCCMES(motion));
    }
    fn_3_10944(msg[7], c, 0);
}

extern "C" void fn_3_272B4(CCreature* c, const u8* msg) {
    fn_3_10944(msg[2], c, 0);
}

extern "C" void fn_3_272E4(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags21 |= 0x10;
    } else {
        c->mFlags21 &= ~0x10;
    }
}

extern "C" void fn_3_27310(CCreature* c) {
    c->mFlags21 |= 0x40;
}

// More flags the host sets.
extern "C" void fn_3_27320(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags23 |= 0x20;
    } else {
        c->mFlags23 &= ~0x20;
    }
}

extern "C" void fn_3_2734C(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        *(s8*)&c->mFlags22 |= 1;
    } else {
        *(s8*)&c->mFlags22 &= ~1;
    }
}

extern "C" void fn_3_27378(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags22 |= 2;
    } else {
        c->mFlags22 &= ~2;
    }
}

extern "C" void fn_3_273A4(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags21 |= 0x80;
    } else {
        c->mFlags21 &= ~0x80;
    }
    c->mModel->UpdateBind(0);
}

extern const char* const lbl_3_rodata_26C48; // (placeholders)
extern const char* const lbl_3_rodata_26C4C;

extern "C" void fn_3_273F4(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags22 |= 0x40;
    } else {
        c->mFlags22 &= ~0x40;
    }
    if (((const s8*)msg)[3]) {
        const char* t = ((const s8*)msg)[2] ? lbl_3_rodata_26C48 : lbl_3_rodata_26C4C;
        FloatText* text = &c->mFloatText;
        text->ShowDefault(t);
    }
}

extern "C" void fn_3_2748C(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        *(s8*)&c->mFlags22 |= 0x80;
    } else {
        *(s8*)&c->mFlags22 &= ~0x80;
    }
}

extern "C" void fn_3_274B8(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags23 |= 1;
    } else {
        c->mFlags23 &= ~1;
    }
}

static inline void MarkMoved(CCreature* c, const Vec2* to) {
    u8 moved = 0;
    if (c->mPos.x != to->x || c->mPos.y != to->y) {
        moved = 1;
    }
    if (moved) {
        c->unk368 = 1;
    }
}

// Picks a creature up: both move into place, then hold.
extern "C" void fn_3_274E4(CCreature* c, const u8* msg) {
    CCreature* other = FindCreature(*(const u16*)(msg + 0x10));
    if (!other) {
        while (true) {
        }
    }
    c->mMover.Start(c, (const Vec2*)(msg + 8), (const f32*)(msg + 4), 1, 0, 0, 1.0f);
    MarkMoved(c, (const Vec2*)(msg + 8));
    other->mMover.Start(other, (const Vec2*)(msg + 0x18), (const f32*)(msg + 0x14), 1, 0, 0, 1.0f);
    MarkMoved(other, (const Vec2*)(msg + 0x18));
    u8 f = ((const s8*)msg)[0x20] != 0;
    c->VC8(other, f);
    fn_3_83E94();
}

extern const char* const lbl_3_rodata_269B8; // (placeholders)
extern const char* const lbl_3_rodata_269BC;

// Let go (bit 0: of its holder, bit 1: of what it holds).
extern "C" void fn_3_27624(CCreature* c, const u8* msg) {
    fn_3_23068(c, msg[8] & 1, (msg[8] >> 1) & 1);
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *(const f32*)(msg + 4);
    }
    switch (msg[9]) {
    case 1:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_269B8); }
        fn_8002A3F8(0x69, c->GetPosition(), 100, 0, 1);
        break;
    case 2:
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_269BC); }
        break;
    }
}

// A whole chain lets go, each member facing its way.
struct ChainFacingMsg {
    u8 unk0[2];
    u8 mShow;
    u8 unk3;
    u32 mCount;
    f32 mFacings[1];
};
extern "C" void fn_3_27720(CCreature* c, const ChainFacingMsg* msg) {
    CCreature* m = c;
    for (u32 i = 0; m && i < msg->mCount; i++) {
        CCreature* next = fn_3_22EC0(m, 1);
        fn_3_23068(m, m->V74(), m->V78());
        if (!(m->mFlags23 & 0x10)) {
            m->mFacing = msg->mFacings[i];
        }
        m = next;
    }
    if (msg->mShow) {
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_269B8); }
        fn_8002A3F8(0x69, c->GetPosition(), 100, 0, 1);
    }
}

struct AngleSlot {
    AngleSlot();
    f32 value;
};

// A chain picked up again: each member moves into place and holds the one
// before it.
// The most creatures a zone holds (the object table's size).
#ifdef MODULE_ALONE
#define CHAIN_MAX 0x30
#else
#define CHAIN_MAX 0x41
#endif

extern "C" void fn_3_2784C(CCreature* c, mpsStream* s) {
    Vec2 to[CHAIN_MAX];
    CCreature* chain[CHAIN_MAX];
    AngleSlot facing[CHAIN_MAX];
    u16 id;
    s->ReadU16(&id);
    u32 count;
    s->ReadU32(&count);
    CCreature* m = c;
    u32 n = 0;
    for (; m && n < count; n++) {
        chain[n] = m;
        s->ReadVec2(&to[n].x);
        s->ReadAngle(&facing[n].value);
        CCreature* next = fn_3_22EC0(m, 1);
        fn_3_23068(m, m->V74(), m->V78());
        m = next;
    }
    for (int i = n - 1; i >= 0; i--) {
        chain[i]->mMover.Start(chain[i], (const Vec2*)&to[i], &facing[i].value, 1, 0, 0, 0.0f);
        MarkMoved(chain[i], (const Vec2*)&to[i]);
        if (i > 0) {
            chain[i]->VC8(chain[i - 1], 1);
        } else {
            fn_3_83E94();
        }
    }
}

AngleSlot::AngleSlot() {
}

extern const char* const lbl_3_rodata_269C0; // (placeholder)
extern const u32 lbl_3_rodata_367D8;         // (placeholder colour)

// A word over each creature listed.
#pragma push
#pragma opt_dead_assignments off
extern "C" void fn_3_27A54(CCreature* c, const u8* msg) {
    u32 color = lbl_3_rodata_367D8;
    u32 count = *(const u32*)(msg + 4);
    for (u32 i = 0; i < count; i++) {
        CCreature* other = FindCreature(((const u16*)(msg + 8))[i]);
        if (other) {
            FloatText* text = &other->mFloatText;
            text->ShowColored(lbl_3_rodata_269C0, color);
        }
    }
}
#pragma pop

extern "C" void fn_3_27AE8(CCreature* c, const u8* msg) {
    c->m3E = *(const u16*)(msg + 2);
    if (((const s8*)msg)[4]) {
        c->mFlags21 |= 1;
    } else {
        c->mFlags21 &= ~1;
    }
}

extern "C" void fn_3_1F99C(CCreature* c, s16 power, int frames);
extern const char* const lbl_3_rodata_26B58; // (placeholder)

// A new level (the local player is told when it rises).
extern "C" void fn_3_27B1C(CCreature* c, const u8* msg) {
    // (A volatile read reproduces the original's load order; the original
    // source likely read it some other way.)
    int old = (s8)*(volatile s8*)&c->m20;
    c->SetRank(((const s8*)msg)[2]);
    fn_3_1F928(c, *(const s16*)(msg + 4), 0);
    fn_3_1F99C(c, *(const s16*)(msg + 6), 0);
    if ((((const s8*)msg)[8] & (c->mType == 0x4011)) && ((const s8*)msg)[2] > old) {
        { FloatText* ft = &c->mFloatText; ft->ShowDefault(lbl_3_rodata_26B58); }
    }
}

extern "C" void fn_3_27BF0(CCreature* c, const u8* msg) {
    fn_3_213D4(c, 1, ((const s8*)msg)[2] != 0);
}

extern "C" void fn_3_27C2C(CCreature* c, const u8* msg) {
    fn_3_213D4(c, 0, ((const s8*)msg)[2] != 0);
}

extern const char* const lbl_3_rodata_26BE8; // (placeholder)

// An item found.
extern "C" void fn_3_27C68(CCreature* c, const u8* msg) {
    char text[0x80];
    sprintf(text, lbl_3_rodata_26BE8, gItemNames[*(const u16*)(msg + 2)]);
    { FloatText* ft = &c->mFloatText; ft->ShowDefault(text); }
    fn_8002A3F8(9, c->GetPosition(), 100, 0, 1);
}

struct ExpressionMsg {
    u8 unk0[2];
    s8 mExpression;
    s16 mFrames;
};
extern "C" void fn_3_27D00(CCreature* c, const ExpressionMsg* msg) {
    c->SetExpression(msg->mExpression, msg->mFrames);
}

extern "C" void fn_3_27D30(CCreature* c) {
    fn_3_248D0(c);
}

// An animation, or an effect while it lasts.
extern "C" void fn_3_27D50(CCreature* c, const u8* msg) {
    int frames = *(const s16*)(msg + 4);
    if (frames != 0) {
        EffectParam param;
        param.mId = 0x15;
        param.unk4 = frames;
        param.unk8 = msg[2];
        *(s16*)&param.unkC = *(const s16*)(msg + 6);
        c->StartEffect(&param);
    } else {
        s16 hold = *(const s16*)(msg + 6);
        CreatureEffect(c, msg[2], 2, 0, hold == 0 ? true : false, hold > 0 ? hold : 0, 1);
    }
}

extern "C" void fn_3_27DD0(CCreature* c, const u8* msg) {
    c->mAnimOverride = msg[2];
    c->StopMotionEffect();
}

extern "C" void fn_3_3D8C0(void* effects);

extern "C" void fn_3_27DF8(CCreature* c) {
    fn_3_3D8C0(c->m3AC);
}

extern "C" void fn_3_27E1C(CCreature* c, const u8* msg) {
    if (((const s8*)msg)[2]) {
        c->mFlags23 |= 4;
    } else {
        c->mFlags23 &= ~4;
    }
}

class MotionStateCCVanish : public MotionStateCCreature {
public:
    MotionStateCCVanish();
    u8 unk4[4];
};

extern "C" void fn_3_27E48(CCreature* c) {
    c->ChangeMotion(new (c) MotionStateCCVanish);
}

// An effect the host puts on the creature (following it).
extern "C" void fn_3_27E94(CCreature* c, const u8* msg) {
    EffectSpec spec = {0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0};
    u8 a = msg[0x14];
    u8 b = msg[0x15];
    spec.mId = *(const int*)(msg + 4);
    spec.unk4 = *(const s16*)(msg + 8);
    spec.unk6 = *(const s16*)(msg + 0xA);
    spec.mScale = *(const f32*)(msg + 0xC);
    spec.unkC = msg[0x10];
    spec.unkD = msg[0x11];
    spec.unkE = msg[0x12];
    spec.mVariant = msg[0x13];
    ((u8*)&spec.unk10)[0] = a;
    ((u8*)&spec.unk10)[1] = b;
    EffectPtr<EffectCCr> effect;
    effect.mEffect = new (4) EffectCCr(&spec, c);
    if (effect.mEffect && !effect.mEffect->mAlive) {
        delete effect.mEffect;
        effect.mEffect = 0;
    }
    if (effect.mEffect) {
        effect.mEffect->mFollow = 1;
    }
}

class MotionStateCCGrow : public MotionStateCCreature {
public:
    MotionStateCCGrow(f32 scale);
    u8 unk4[0x98];
};
class MotionStateCCChangeSize : public MotionStateCCreature {
public:
    MotionStateCCChangeSize(int frames, f32 from, f32 to);
    u8 unk4[0xC];
};
class MotionStateCCJump : public MotionStateCCreature {
public:
    MotionStateCCJump(f32 height, s16 frames, const Vec2& to);
    u8 unk4[0x24];
};
class MotionStateCCYMove : public MotionStateCCreature {
public:
    MotionStateCCYMove(f32 height, s16 frames, u8 a, int b, f32 c, f32 d);
    u8 unk4[0x14];
};

extern "C" void fn_3_27FB8(CCreature* c, const u8* msg) {
    c->ChangeMotion(new (c) MotionStateCCGrow(*(const f32*)(msg + 4)));
}

extern "C" void fn_3_28014(CCreature* c, const u8* msg) {
    c->ChangeMotion(new (c) MotionStateCCChangeSize(*(const int*)(msg + 4), *(const f32*)(msg + 8),
                                                     *(const f32*)(msg + 0xC)));
}

static inline u8 Differs(const Vec2& a, const Vec2& b) {
    u8 differs = 0;
    if (a.x != b.x || a.y != b.y) {
        differs = 1;
    }
    return differs;
}

struct JumpMsg {
    u8 unk0[4];
    Vec2 mTo;
    f32 mHeight;
    s16 mFrames;
    s8 mFace;
};

// Jumps to a point (facing it, if told).
extern "C" void fn_3_28078(CCreature* c, const JumpMsg* msg) {
    c->mMover.Stop(c);
    if (msg->mFace && Differs(c->mPos, msg->mTo)) {
        const Vec2* pos = &c->mPos;
        if (Differs(*pos, msg->mTo)) {
            f32 angle;
            fn_800087E0(&angle, &c->mPos, &msg->mTo);
            if (!(c->mFlags23 & 0x10)) {
                c->mFacing = angle;
            }
        }
    }
    c->ChangeMotion(new (c) MotionStateCCJump(msg->mHeight, msg->mFrames, Vec2(msg->mTo)));
}

extern "C" void fn_3_28184(CCreature* c, const u8* msg) {
    c->mMover.Stop(c);
    c->ChangeMotion(new (c) MotionStateCCYMove(*(const f32*)(msg + 4), *(const s16*)(msg + 8), ((const s8*)msg)[0x14] != 0,
                                                msg[0x15], *(const f32*)(msg + 0xC), *(const f32*)(msg + 0x10)));
}

extern "C" void fn_3_28210(CCreature* c, const u8* msg) {
    c->Knockback(1, *(const s16*)(msg + 0xC), *(const f32*)(msg + 4), *(const f32*)(msg + 8));
}

extern "C" void fn_3_28244(CCreature* c, const u8* msg) {
    c->Knockback(2, *(const s16*)(msg + 0xC), *(const f32*)(msg + 4), *(const f32*)(msg + 8));
}

extern "C" void fn_3_28278(CCreature* c) {
    fn_3_2492C(c);
}

// Jumps out where it stands (never a monster).
extern "C" void fn_3_28298(CCreature* c) {
    c->ChangeMotion(new (c) MotionStateCCJumpOut(Vec2(c->mPos), Vec2(c->mPos)));
    if (c->mType & 0x20) {
        while (true) {
        }
    }
}

// Thrown to a point.
extern "C" void fn_3_28314(CCreature* c, const u8* msg) {
    c->ChangeMotion(new (c) MotionStateCCThrow(c, *(const int*)(msg + 4), *(const Vec2*)(msg + 8),
                                                *(const f32*)(msg + 0x10), -1));
}

extern "C" void fn_3_28380(CCreature* c, const u8* msg) {
    fn_3_21B78(c, msg[2]);
}

extern "C" void fn_3_283A4(CCreature* c, const u8* msg) {
    fn_3_21A24(c, msg[2]);
}

extern "C" void fn_3_283C8(CCreature* c, const u8* msg) {
    PlaySoundAt(*(const int*)(msg + 4), c->GetPosition(), msg[8], *(const s16*)(msg + 0xA));
}

#pragma push
#pragma peephole off
extern "C" void fn_3_28410(CCreature* c, const u8* msg) {
    c->m4C = ((const s8*)msg)[2];
}
#pragma pop

// An action the host applies at once.
extern "C" void fn_3_28420(CCreature* c, const u8* msg) {
    ActionTarget target;
    ActionTargetReader reader((void*)(msg + 0xC), *(const u32*)(msg + 8));
    reader.Next(&target);
    ActionParam param;
    param.a = msg[2];
    param.b = *(const int*)(msg + 4);
    target.Apply(c, 0, &param);
}

// Hidden and shown again.
extern "C" void fn_3_284AC(CCreature* c) {
    c->mActive49 = 0;
    c->m4B = 1;
    c->mModel->SetVisible(0);
}

extern "C" void fn_3_284E4(CCreature* c) {
    c->mActive49 = 0;
    c->m4B = 0;
    c->mModel->SetVisible(1);
}

// Back to normal (flags, size, animation and expression).
extern "C" void fn_3_28518(CCreature* c, const u8* msg) {
    c->mFlags22 &= ~4;
    c->mFlags21 &= ~0x80;
    c->mModel->UpdateBind(0);
    c->m30 = *(const f32*)(msg + 4);
    c->mAnimOverride = 0xFF;
    c->StopMotionEffect();
    fn_3_248D0(c);
}

extern "C" void fn_3_28590(CCreature* c, const u8* msg) {
    fn_3_1F928(c, *(const s16*)(msg + 2), 0);
}

// A level raised or lowered within 1..max.
extern "C" u8 fn_3_285B8(u8* level, u8 max, int delta) {
    int value = *level + delta;
    if (delta < 0) {
        if (value < 1) {
            value = 1;
        }
    } else if (value > max) {
        value = max;
    }
    *level = value;
    return *level;
}
