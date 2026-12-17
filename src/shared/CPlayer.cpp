// A player (client): the common base of the local and remote players, with
// the creatures binding it. Placeholder names.
// NONMATCHING: all 69 functions written (.text 97%); 51 match, the rest
// are at 79-99.7%. Most misses are the binder list walks. The .data can't
// match: this unit emits a weak __vt__15BindCCrIterator that the linker
// dropped (it kept the copy at 0x7894), shifting what follows.
// Leads (2026-12-16): the callers of RemovePreBinder/RemoveNearBinder pass
// the iterator itself (no copy), so those take a const BindIter& (their
// mangled names are placeholders); renaming them lifts VF4, ReleasePreBinders,
// UpdatePreBind and UpdateBind to 95-98%. EndPreBind/EndBind get the player
// in r4 (an unused binder argument, like StartBind). BindsMonster,
// PreBindsMonster and HoldsMonster (like SPlayer's V130) differ only in an
// lhzu and in scheduling the template load before the frame; named-local,
// by-pointer, while/for and pragma forms of FindBinder didn't help.
// fn_3_369C0 reads msg bytes 4 and 5 before the template's last word is
// stored; u8 fields at EffectSpec+0x10/0x11 didn't do it.
#include "game/MaxPlayers.h"
#ifdef MODULE_ALONE
#include "alone/CPlayer.h"
#endif
#include "game/StateCCP.h"
#include "game/StateCMonster.h"
#include "game/Camera.h"
#include "game/main/CellArray.h"
#include "game/main/mpsStream.h"
#include "game/StateCC.h"
#include "game/Item.h"
#include "game/Effect.h"
#include "game/ManualMsgRecver.h"

extern const char* gCitizenNames[0x26C];
extern CellArray gObjectTable;
extern "C" {
}
int CountPlayers();               // (CMyPlayer.cpp)
extern "C" {
u8 fn_3_139D4(CameraField* field, f32 radius, const Vec3* to, void* at, int flags); // whether the ground is free
void fn_80008E84(Vec3* out, const Vec2* in); // (x, 0, y) (main.dol)
}
extern "C" const char* const lbl_3_rodata_26978; // the warning text (placeholder)
extern "C" const char* const lbl_3_rodata_26910; // the text shown when the player is freed (placeholder)
extern "C" const u32 lbl_3_rodata_367D0;         // its colour (placeholder)
extern const char* gMsgMonsterEscaped;
extern "C" {
void fn_3_1E288(CControllablePlayer* player, int a, const void* b, u8 c); // (CControllablePlayer.cpp)
u8 fn_3_875F4(CCreature* creature, CCreature* other);   // (placeholder)
void* fn_3_33654(CCreature* player);                    // the remote player (CNetPlayer.cpp)
void fn_3_332B4(void* player, int item, int a);         // equips (CNetPlayer.cpp)
void fn_3_33318(void* player, int item, int a);         // unequips (CNetPlayer.cpp)
void fn_3_2CEAC(CMyPlayer* player, CItem* item, int a); // equips (CMyPlayer_2.cpp)
void fn_3_2CF58(CMyPlayer* player, CItem* item, int a); // unequips (CMyPlayer_2.cpp)
unsigned long strlen(const char* s);
extern const char* const lbl_3_rodata_26B08;
extern const char* const lbl_3_rodata_26B64;
extern const char* const lbl_3_rodata_26BEC;
extern const char* const lbl_3_rodata_26BF0;
extern const char* const lbl_3_rodata_26BF4;
extern const char* const lbl_3_rodata_26B68;
extern const char* const lbl_3_rodata_26B6C;
extern const char* const lbl_3_rodata_26B70;
extern const char* const lbl_3_rodata_26B74;
extern const char* const lbl_3_rodata_26B78;
extern const char* const lbl_3_rodata_26B7C;
extern const char* const lbl_3_rodata_26B80;
extern const char* const lbl_3_rodata_26B84;
extern const char* const lbl_3_rodata_26B88;
extern const char* const lbl_3_rodata_26B8C;
extern const char* const lbl_3_rodata_26B90;
extern const char* const lbl_3_rodata_26B94;
extern const char* const lbl_3_rodata_26B98;
extern const char* const lbl_3_rodata_26B9C;
extern const char* const lbl_3_rodata_26BA0;
extern const char* const lbl_3_rodata_26BA4;
extern const char* const lbl_3_rodata_26BA8;
extern const char* const lbl_3_rodata_26BAC;
}
// A flag and a value (unk_00C2A0.cpp).
struct FlagAndValue {
    u8 IsSet();
    void SetChecked(u16 value);
    u16 Get();
    void Set(u16 value);

    /* 0x0 */ s8 mFlag;
    /* 0x2 */ u16 mValue;
};

CItem* FindItem(u16 id); // (placeholder)
f32 GetDirAngle(s8 dir);
extern "C" {
void fn_3_1F9F8(CCreature* creature, int value, int frames); // (CCreature.cpp)
void fn_3_1F928(CCreature* creature, s16 value, int frames); // (CCreature.cpp)
void fn_3_1F99C(CCreature* creature, s16 value, int frames); // (CCreature.cpp)
extern const char* const lbl_3_rodata_26CC8;
}
class ActionTargetReader {
public:
    ActionTargetReader(void* buf, u32 size);
    u8 Next(ActionTarget* target);

    /* 0x00 */ MemReader mReader;
    /* 0x10 */ u32 mSize;
};
// Warps a player (MotionStateCCPWarp.cpp).
class MotionStateCCPWarp : public MotionStateCCreature {
public:
    MotionStateCCPWarp(const Vec3& to) : mTo(to) {}
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual void Exit(CCreature* owner);

    /* 0x04 */ Vec3 mTo;
    /* 0x10 */ u8 unk10[8];
};

// An angle read from a message.
struct Angle {
    f32 mValue;
};
// The facing slots of a chain message (their constructor is in CCreature.cpp).
struct AngleSlot {
    AngleSlot();
    f32 mValue;
};

// Switches the creature's motion; the new one must differ.
static inline void SetMotion(CCreature* c, TState<CCreature>* state) {
    if (state && c->mMotions.mCurrent == state) {
        while (true) {
        }
    }
    c->mMotions.Change(state);
}
const char* AbioName(int id); // a technique's name (CAbio.cpp)
extern "C" void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
extern "C" void fn_8002A3F8(int sound, const Vec3& pos, u8 volume, s16 a, u8 attenuate);
extern "C" void fn_3_203F0(CCreature* creature, int a); // (CCreature.cpp)
extern "C" {
void fn_8000C728(void* log, const char* text, int a); // adds a line to the message log (main.dol)
extern void* lbl_804D6FB8;                            // the message log
u8 fn_3_871F0(CCreature* creature, Camera* camera, const Vec2* pos, int level);
void fn_3_3D8C0(void* motion);    // (placeholder)
void fn_3_2070C(CCreature* creature); // (CCreature.cpp)
void fn_3_176C0(CameraFollow* f); // the camera takes up its followed point (unk_0172C4.cpp)
int sprintf(char* buf, const char* format, ...);
extern const char* const lbl_3_rodata_26C90; // "learned %s" (placeholder)
extern const char* const lbl_3_rodata_2697C;
extern const char* const lbl_3_rodata_26980;
extern const char* const lbl_3_rodata_26984;
extern const char* const lbl_3_rodata_26988;
extern const char* const lbl_3_rodata_2698C;
extern const char* const lbl_3_rodata_26990;
extern const char* const lbl_3_rodata_26994;
extern const char* const lbl_3_rodata_26998;
extern const char* const lbl_3_rodata_2699C;
extern const char* const lbl_3_rodata_269A0;
extern const char* const lbl_3_rodata_269A4;
extern const char* const lbl_3_rodata_269A8;
extern const char* const lbl_3_rodata_269AC;
extern const char* const lbl_3_rodata_269B0;
extern const char* const lbl_3_rodata_269B4;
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


// Walks the creatures binding a player (BindCCrIteratorPl.cpp).
class BindCCrIterator {
public:
    virtual u8 Done() = 0;
    virtual void Next() = 0;
    virtual CCreature* GetObject() const = 0;
};
class BindCCrIteratorPl : public BindCCrIterator {
public:
    virtual u8 Done();
    virtual void Next();
    virtual CCreature* GetObject() const;

    /* 0x4 */ CControllablePlayer* mPlayer;
    /* 0x8 */ s8 mIndex;
    /* 0xC */ int mKind;
};
class NearBindCCrIteratorPl : public BindCCrIteratorPl {
public:
    NearBindCCrIteratorPl(CControllablePlayer* player);
};
class RemoteBindCCrIteratorPl : public BindCCrIteratorPl {
public:
    RemoteBindCCrIteratorPl(CControllablePlayer* player);
};

extern "C" {
CCreature* fn_8001983C(CellArray* table, u16 id); // the object with an ID (main.dol)
u8 fn_8001A830(void* rng, u8 lo, u8 hi);          // a random number in [lo, hi] (main.dol)
extern u8 lbl_801ACAA4[];                         // the game's random generator
}

BindIter RemovePreBinder(CCreature* player, BindIter it); // fn_3_34894 (placeholder)
BindIter RemoveNearBinder(CCreature* player, BindIter it); // fn_3_34C40 (placeholder)
extern "C" void fn_3_83E94(); // (unk_083xxx)
extern "C" void fn_3_34F54(CPlayer* player);         // (placeholder)
u8 HasBinderKind(CPlayer* player, int mask);          // fn_3_3464C (placeholder)
void ReleasePreBinders(CPlayer* player);              // fn_3_34E90 (placeholder)
bool BindsMonster(CCreature* obj, CMonster* monster);

// The citizen name of a kind (as the server's inline Creature::GetName).
static inline const char* PlayerKindName(int kind) {
    if (kind == 0) {
        while (true) {
        }
    }
    if (kind >= 0x26C) {
        while (true) {
        }
    }
    return gCitizenNames[kind];
}

CPlayer::CPlayer(u16 id, int type, int a, int b, int c, int d, s16 e, s16 f)
    : CCreature(id, type, a, b, c, d, e, f) {
    mBinders.mCount = 0;
    m400 = 0;
    m402 = 0;
    mModel = new AppearanceCPlayer(this);
    if (!mModel) {
        while (true) {
        }
    }
    InitModel(unk2, 0);
    mLabel.SetText(PlayerKindName(unk2));
    mWarn = 0;
}

void* CPlayer::operator new(unsigned long size) {
    if (CountPlayers() < MAX_PLAYERS) {
        return gObjectTable.Alloc(size);
    }
    return 0;
}

void CPlayer::VDC() {
    if (((CControllablePlayer*)this)->IsBusy()) {
        fn_3_34F54(this);
    }
    if (mWarn) {
        if (--mWarnTimer <= 0) {
            mWarnTimer = 150;
            { FloatText* ft = &mFloatText; ft->ShowColored(lbl_3_rodata_26978, gFloatTextColor); }
        }
    }
    CCreature::VDC();
}

void CPlayer::SetStats(int a, int b, s16 c) {
    ApplyStats();
    if (c == -1) {
        mDelayedMaxHp = GetMaxHp();
        mDelayedMaxPower = GetMaxPower();
    }
}

u8 CPlayer::V58(void* camera_, const Vec2* to) {
    f32 radius = mRadius;
    if (((Camera*)camera_)->GetField() && V5C()) {
        Vec3 at;
        fn_80008E84(&at, to);
        if (!fn_3_139D4(((Camera*)camera_)->GetField(), radius, &at, mCells, 0x20)) {
            return 0;
        }
    }
    return 1;
}

void CControllablePlayer::CancelInput() {
    if (!V74()) {
        PointerSlot it;
        for (it.Set(this); it.mPtr; ((CreatureRef*)&it)->Refresh()) {
            ((CCreature*)it.Get())->SetModelFlag(0);
        }
    }
}

u8 CControllablePlayer::IsBusy() {
    return HasBinderKind(this, 4);
}

bool PreBindsMonster(CCreature* obj, CMonster* monster) {
    BindEntry key = {0, 4};
    key.mId = monster->mBeamNode;
    return FindBinder(((CPlayer*)obj)->mBinders, key) >= 0;
}

#pragma push
#pragma opt_loop_invariants off
#pragma push
#pragma opt_common_subs off
void UpdatePreBind(CCreature* obj, CMonster* monster) {
    if (!monster) {
        while (true) {
        }
    }
    if (PreBindsMonster(obj, monster)) {
        BindEntry key = {0, 4};
        key.mId = monster->mBeamNode;
        RemovePreBinder(obj, FindIter(&((CPlayer*)obj)->mBinders, key));
    }
}
#pragma pop
#pragma pop

u8 CPlayer::V64(Creature* other_) {
    CCreature* other = (CCreature*)other_;
    if (other->mType & 0x20) {
        return ((u8 (*)(CCreature*, CMonster*))BindsMonster)(this, (CMonster*)other); // (read as a u8)
    }
    return 0;
}

u8 CPlayer::CanGuard() {
    return HasBinderKind(this, 1);
}

bool BindsMonster(CCreature* obj, CMonster* monster) {
    BindEntry key = {0, 1};
    key.mId = monster->mBeamNode;
    return FindBinder(((CPlayer*)obj)->mBinders, key) >= 0;
}

// The number of creatures binding it from near.
u8 CPlayer::VA0() {
    u8 count = 0;
    for (BindCursor it(&mBinders); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (entry.mKind == 1) {
            count++;
        }
    }
    return count;
}

// A random creature binding the player from near.
// A random index into the binders.
static inline u8 PickBinder(u8 count) { return fn_8001A830(lbl_801ACAA4, 0, count - 1); }
CCreature* FindBindEscape(CControllablePlayer* player) {
    u8 count = player->VA0();
    if (count) {
        u8 pick = PickBinder(count);
        NearBindCCrIteratorPl it = NearBindCCrIteratorPl(player);
        for (; !it.Done(); it.Next()) {
            if (!pick) {
                return it.GetObject();
            }
            pick--;
        }
        while (true) {
        }
    }
    return 0;
}

// Adds a creature binding the player from afar.
void CPlayer::VE8(CCreature* monster) {
    BindEntry key = {0, 2};
    key.mId = monster->mBeamNode;
    AddBinder(mBinders, key);
}

#pragma push
#pragma opt_loop_invariants off
// Removes a creature binding the player from afar.
void CPlayer::VEC(CCreature* monster) {
    BindEntry key = {0, 2};
    key.mId = monster->mBeamNode;
    BindIter it = FindIter(&mBinders, key);
    if (it.IsEnd()) {
        while (true) {
        }
    }
    mBinders.Erase(it.mIndex);
}
#pragma pop

// The creatures binding the player by any of the kinds in flags.
BinderList CPlayer::VA4(int flags) {
    BinderList list;
    for (BindCursor it(&mBinders); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (flags & entry.mKind) {
            BindEntry binder = (*it.mList)[it.mIndex];
            list.Add(fn_8001983C(&gObjectTable, binder.mId));
        }
    }
    return list;
}

u8 HasBinderKind(CPlayer* player, int mask) {
    for (BindCursor it(&player->mBinders); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (mask & entry.mKind) {
            return 1;
        }
    }
    return 0;
}

// A monster starts binding the player from near: the player walks to it
// unless busy.
void AddPreBinder(CCreature* obj, CMonster* monster, const Vec2* to, const f32* angle, u8 slow) {
    if (!monster) {
        while (true) {
        }
    }
    if (PreBindsMonster(obj, monster)) {
        while (true) {
        }
    }
    u8 move = 0;
    CPlayer* player = (CPlayer*)obj;
    if (!((CControllablePlayer*)player)->IsBusy() && !player->CanGuard()) {
        move = 1;
    }
    BindEntry key = {0, 4};
    key.mId = monster->mBeamNode;
    if (AddBinder(player->mBinders, key)) {
        if (move) {
            player->mMoveTo = *to;
            player->mMover.Start(player, &player->mMoveTo, angle, 1, 0, slow ? 0 : 1, 2.0f);
        }
        player->VE0(monster);
    }
}

BindIter RemovePreBinder(CCreature* obj, BindIter it) {
    CPlayer* player = (CPlayer*)obj;
    BindEntry entry = (*it.mList)[it.mIndex];
    if (entry.mKind != 4) {
        while (true) {
        }
    }
    BindEntry binder = (*it.mList)[it.mIndex];
    CMonster* monster = (CMonster*)fn_8001983C(&gObjectTable, binder.mId);
    if (it.mIndex >= it.mList->mCount) {
        while (true) {
        }
    }
    player->mBinders.Erase(it.mIndex);
    int index = it.mIndex;
    monster->EndPreBind();
    player->VE4(monster);
    BindIter next(&player->mBinders);
    next.mIndex = index;
    return next;
}

// A monster binds the player.
void CPlayer::VF0(CCreature* other) {
    CPlayer* player = this;
    CMonster* monster = (CMonster*)other;
    if (!monster) {
        while (true) {
        }
    }
    if (BindsMonster(player, monster)) {
        return;
    }
    if (PreBindsMonster(player, monster)) {
        return;
    }
    BindEntry key = {0, 1};
    key.mId = monster->mBeamNode;
    if (AddBinder(player->mBinders, key)) {
        monster->StartBind(player);
    }
    fn_3_83E94();
}

#pragma push
#pragma opt_loop_invariants off
#pragma push
#pragma opt_common_subs off
void UpdateBind(CCreature* obj, CMonster* monster) {
    if (!monster) {
        while (true) {
        }
    }
    if (PreBindsMonster(obj, monster)) {
        UpdatePreBind(obj, monster);
    } else {
        BindEntry key = {0, 1};
        key.mId = monster->mBeamNode;
        RemoveNearBinder(obj, FindIter(&((CPlayer*)obj)->mBinders, key));
    }
}
#pragma pop
#pragma pop

#pragma push
#pragma opt_propagation off
BindIter RemoveNearBinder(CCreature* obj, BindIter it) {
    if (it.mIndex >= it.mList->mCount) {
        while (true) {
        }
    }
    BindEntry entry = (*it.mList)[it.mIndex];
    if (entry.mKind != 1) {
        while (true) {
        }
    }
    BindEntry binder = (*it.mList)[it.mIndex];
    CMonster* monster = (CMonster*)fn_8001983C(&gObjectTable, binder.mId);
    if (it.mIndex >= it.mList->mCount) {
        while (true) {
        }
    }
    ((CPlayer*)obj)->mBinders.Erase(it.mIndex);
    BindIter next(&((CPlayer*)obj)->mBinders);
    next.mIndex = it.mIndex;
    if (!((CPlayer*)obj)->CanGuard()) {
        ((CPlayer*)obj)->VF8();
        fn_3_83E94();
    }
    monster->EndBind();
    return next;
}
#pragma pop

#pragma push
#pragma opt_propagation off
void CPlayer::VF4() {
    ReleasePreBinders(this);
    for (BindIter it(&mBinders); !it.IsEnd();) {
        BindEntry entry = *it;
        if (entry.mKind == 1) {
            it = RemoveNearBinder(this, it);
        } else {
            ++it;
        }
    }
    if (CanGuard()) {
        while (true) {
        }
    }
}
#pragma pop

#pragma push
#pragma opt_propagation off
void ReleasePreBinders(CPlayer* player) {
    for (BindIter it(&player->mBinders); !it.IsEnd();) {
        BindEntry entry = *it;
        if (entry.mKind == 4) {
            it = RemovePreBinder(player, it);
        } else {
            ++it;
        }
    }
}
#pragma pop

// Drops the pre-binders that have stopped walking.
extern "C" void fn_3_34F54(CPlayer* player) {
    if (player->mMover.mActive) {
        return;
    }
    for (BindIter it(&player->mBinders); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (entry.mKind == 4) {
            BindEntry binder = *it;
            CMonster* monster = (CMonster*)fn_8001983C(&gObjectTable, binder.mId);
            if (!monster) {
                while (true) {
                }
            }
            if (!monster->mMover.mActive) {
                BindEntry key = {0, 4};
                key.mId = monster->mBeamNode;
                player->mBinders.Remove(key);
                player->VF0(monster);
            }
        }
    }
}

void CPlayer::VA8() {
    if (!(unk48 & 2)) {
        FloatText* t = &mFloatText;
        t->unk90 = 7;
        u32 color = lbl_3_rodata_367D0;
        t->Show(lbl_3_rodata_26910, &color);
        fn_8002A3F8(0x9D, GetPosition(), 100, 0, 1);
    }
    CCreature::VA8();
}

// Runs from a monster to to.
void CPlayer::VB0(const Vec2* to) {
    f32 angle;
    fn_800087E0(&angle, &mPos, to);
    mMover.Start(this, to, &angle, 1, 0, 0, 1.0f);
    { FloatText* ft = &mFloatText; ft->ShowColored(gMsgMonsterEscaped, gFloatTextColor); }
}

u8 CPlayer::V70() {
    return HasBinderKind(this, 2);
}

bool HoldsMonster(CCreature* obj, CMonster* monster) {
    BindEntry key = {0, 2};
    key.mId = monster->mBeamNode;
    return FindBinder(((CPlayer*)obj)->mBinders, key) >= 0;
}

RemoteBindCCrIteratorPl RemoteBinders(CControllablePlayer* player) {
    return RemoteBindCCrIteratorPl(player);
}

// Stops all motion.
void StopMotion(CPlayer* player) {
    if (player->mMotions.mCurrent) {
        player->mMotions.mCurrent->Exit(player->mMotions.mOwner);
    }
    player->mMotions.mCurrent = 0;
    player->mHeight = 0.0f;
    player->mMover.Stop(player);
}

void ResetControl(CPlayer* player, int a) {
    if (!player->V74()) {
        player->SetControl(0, 0, 0, 0);
        PointerSlot it;
        for (it.Set(player); it.mPtr; ((CreatureRef*)&it)->Refresh()) {
            CCreature* c = (CCreature*)it.Get();
            if ((c->mType & 0x10) || ((c->mType & 0x40) && (c->mFlags23 & 0x20))) {
                fn_3_203F0(c, a);
            }
        }
    }
}

void CPlayer::VBC() {
    if (mModel) {
        delete mModel;
        mModel = 0;
    }
    mModel = new AppearanceCPlayer(this);
    if (!mModel) {
        while (true) {
        }
    }
}

// Changes a part of a player's model while it is disguised (reaction 0x21).
void CCreature::SetPart(int slot, int part) {
    if (mCondition.mSlots[0xB] == 0x21) {
        ((AppearanceCPlayer*)mModel)->SetMotionModel(slot, part);
    }
}

void CPlayer::VFC(const f32* angle) {
    mWarn = 1;
    mWarnTimer = 0;
    if (!(mFlags23 & 0x10)) {
        mFacing = *angle;
    }
    if (!V78()) {
        ((AppearanceCPlayer*)mModel)->Hold(1);
    }
}

// Lets go of a held monster, saying why.
void CPlayer::V100(int reason) {
    CPlayer* player = this;
    player->mWarn = 0;
    ((AppearanceCPlayer*)player->mModel)->Release();
    switch (reason) {
    case 1:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26984, gFloatTextColor); }
        break;
    case 2:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26988, gFloatTextColor); }
        break;
    case 12:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_2698C, gFloatTextColor); }
        break;
    case 13:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26990, gFloatTextColor); }
        break;
    case 3:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26994, gFloatTextColor); }
        break;
    case 14:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_269AC, gFloatTextColor); }
        break;
    case 15:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_269AC, gFloatTextColor); }
        break;
    case 5:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_269B0, gFloatTextColor); }
        break;
    case 4:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_2697C, gFloatTextColor); }
        if (player->mType == 0x4011) {
            fn_8000C728(lbl_804D6FB8, lbl_3_rodata_26998, 1);
        }
        break;
    case 6:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26980, gFloatTextColor); }
        break;
    case 7:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26988, gFloatTextColor); }
        if (player->mType == 0x4011) {
            fn_8000C728(lbl_804D6FB8, lbl_3_rodata_2699C, 1);
        }
        break;
    case 8:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_269A0, gFloatTextColor); }
        break;
    case 9:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26988, gFloatTextColor); }
        if (player->mType == 0x4011) {
            fn_8000C728(lbl_804D6FB8, lbl_3_rodata_269A4, 1);
        }
        break;
    case 10:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26988, gFloatTextColor); }
        if (player->mType == 0x4011) {
            fn_8000C728(lbl_804D6FB8, lbl_3_rodata_269A8, 1);
        }
        break;
    case 11:
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_2697C, gFloatTextColor); }
        if (player->mType == 0x4011) {
            fn_8000C728(lbl_804D6FB8, lbl_3_rodata_269B4, 1);
        }
        break;
    }
}

int CPlayer::VCC() {
    int level = 0;
    if (fn_3_871F0(this, &gCamera, &mPos, 2)) {
        level = 3;
    } else if (fn_3_871F0(this, &gCamera, &mPos, 1)) {
        level = 2;
    } else if (fn_3_871F0(this, &gCamera, &mPos, 0)) {
        level = 1;
    }
    return level;
}

void CPlayer::V108() {
}

void CPlayer::V10C() {
    fn_3_3D8C0(m3AC);
    mFlags21 &= ~0x10;
    mFlags22 &= ~0x4;
    mFlags21 &= ~0x20;
}

// Shows an icon over the player (0xFFFF: none).
extern "C" void fn_3_35ACC(CCreature* player, u16 id) {
    Balloon* balloon = player->GetBalloon();
    if (id == 0xFFFF) {
        balloon->ClearIcon();
    } else {
        balloon->AddIcon(id);
    }
}

// Shows icons over the player, up to a zero.
extern "C" void fn_3_35B14(CCreature* player, const u16* ids) {
    Balloon* balloon = player->GetBalloon();
    for (int i = 0; ids[i]; i++) {
        if (ids[i] == 0xFFFF) {
            balloon->ClearIcon();
        } else {
            balloon->AddIcon(ids[i]);
        }
    }
}

// The player's position (message 0x203).
struct MsgPosition {
    u8 unk0[4];
    Vec2 mPos;
    f32 mAngle;
};
extern "C" void fn_3_35B80(CPlayer* player, const MsgPosition* msg) {
    player->mPos = msg->mPos;
    if (!(player->mFlags23 & 0x10)) {
        player->mFacing = msg->mAngle;
    }
    if (!(player->mFlags23 & 0x10)) {
        player->mFacing2E8 = player->mFacing;
    }
    fn_3_2070C(player);
    if (player->mType == 0x4011) {
        CameraFollow* follow = &gCamera.mFollow;
        f32 ground;
        f32 x = player->mPos.x;
        f32 z = player->mPos.y;
        AppearanceCCreature* model = player->mModel;
        ground = player->GroundHeight();
        Vec3 pos = model->Position();
        f32 y = pos.y - ground;
        if (follow->mCur.mMode != 3) {
            follow->mFollowPos.x = x;
            follow->mFollowPos.y = y;
            follow->mFollowPos.z = z;
        }
        fn_3_176C0(follow);
    }
}

// A technique learned or forgotten (message 0x204).
struct MsgTechnique {
    u8 unk0[2];
    s8 mForget;
    u8 mId;
};

// Whether it is the local player's type (0x4011 or 0x4012).
static inline bool IsMyPlayerType(CCreature* c) {
    bool is = false;
    if (c->mType == 0x4011 || c->mType == 0x4012) {
        is = true;
    }
    return is;
}

extern "C" void fn_3_35C84(CControllablePlayer* player, const MsgTechnique* msg) {
    if (!msg->mForget) {
        char buf[0x100];
        sprintf(buf, lbl_3_rodata_26C90, AbioName(msg->mId));
        FloatText* t = &player->mFloatText;
        t->unk90 = 0;
        u32 color = gFloatTextColor;
        t->Show(buf, &color);
    }
    bool local = IsMyPlayerType(player);
    if (local) {
        u8 id = msg->mId;
        bool ok;
        if (msg->mForget) {
            ok = player->mTechs.Remove(1, &id);
        } else {
            ok = player->mTechs.Add(1, &id);
        }
        TechniqueArray& shown = player->mTechsShown;
        shown = player->mTechs;
        if (!ok) {
            while (true) {
            }
        }
    }
}

// Techniques learned or forgotten (message 0x205).
struct MsgTechniques {
    u8 unk0[2];
    s8 mForget;
    s8 mCount;
    u8 mIds[0x2E];
    s8 mAnnounce;
};
#pragma push
#pragma opt_dead_assignments off
extern "C" void fn_3_35DCC(CControllablePlayer* player, const MsgTechniques* msg) {
    if (msg->mAnnounce && !msg->mForget) {
        for (int i = 0; i < msg->mCount; i++) {
            char buf[0x100];
            sprintf(buf, lbl_3_rodata_26C90, AbioName(msg->mIds[i]));
            player->mFloatText.ShowColored(buf, gFloatTextColor);
        }
    }
    bool local = IsMyPlayerType(player);
    if (local) {
        if (msg->mForget) {
            player->mTechs.Remove(msg->mCount, msg->mIds);
        } else {
            player->mTechs.Add(msg->mCount, msg->mIds);
        }
        TechniqueArray& shown = player->mTechsShown;
        shown = player->mTechs;
    }
}
#pragma pop

// The player's buffs changed (message 0x211): announces new ones to the
// local player.
struct MsgBuffs {
    u8 unk0[4];
    u32 mBuffs;
    int mTechnique;
    u8 mData[0x13];
    s8 mAnnounce;
};
extern "C" void fn_3_35F30(CControllablePlayer* player, const MsgBuffs* msg) {
    static const char* sItemMsgs[6] = {lbl_3_rodata_26B68, lbl_3_rodata_26B6C, lbl_3_rodata_26B70,
                                       lbl_3_rodata_26B74, lbl_3_rodata_26B78, lbl_3_rodata_26B7C};
    static const char* sSkillMsgs[12] = {lbl_3_rodata_26B80, lbl_3_rodata_26B84, lbl_3_rodata_26B88,
                                         lbl_3_rodata_26B8C, lbl_3_rodata_26B90, lbl_3_rodata_26B94,
                                         lbl_3_rodata_26B98, lbl_3_rodata_26B9C, lbl_3_rodata_26BA0,
                                         lbl_3_rodata_26BA4, lbl_3_rodata_26BA8, lbl_3_rodata_26BAC};
    u32 was = player->mBuffs;
    u32 old = was;
    u32 buffs = msg->mBuffs;
    player->mBuffs = buffs;
    if (msg->mAnnounce && player->mType == 0x4011) {
        if ((buffs & 0x3F) && !(was & 0x3F)) {
            for (int i = 0; i < 6; i++) {
                if (buffs & (1 << i)) {
                    fn_8000C728(lbl_804D6FB8, sItemMsgs[i], 1);
                    old |= 1 << (i + 7);
                    break;
                }
            }
        }
        int added[12];
        int count = 0;
        for (int i = 0; i < 12; i++) {
            u32 bit = 1 << (i + 7);
            if (!(old & bit) && (msg->mBuffs & bit)) {
                added[count++] = i;
            }
        }
        if (count > 2) {
            char buf[0x80];
            sprintf(buf, lbl_3_rodata_26B64, count);
            fn_8000C728(lbl_804D6FB8, buf, 1);
        } else if (count > 0) {
            for (int i = 0; i < count; i++) {
                fn_8000C728(lbl_804D6FB8, sSkillMsgs[added[i]], 1);
            }
        }
    }
    bool local = IsMyPlayerType(player);
    if (local) {
        fn_3_1E288(player, msg->mTechnique, msg->mData, msg->mAnnounce != 0);
    }
}

// A monster starts binding the player (message 0x206).
struct MsgPreBind {
    u8 unk0[4];
    Vec2 mTo;
    f32 mAngle;
    u16 mMonster;
    Vec2 mMonsterTo;
    f32 mMonsterAngle;
    u8 mFlags;
};
extern "C" void fn_3_36278(CPlayer* player, const MsgPreBind* msg) {
    CCreature* c = FindCreature(msg->mMonster);
    if (!(c->mType & 0x20)) {
        while (true) {
        }
    }
    CMonster* monster = (CMonster*)c;
    AddPreBinder(player, monster, &msg->mTo, &msg->mAngle, msg->mFlags & 1);
    monster->StartPreBind(player, &msg->mMonsterTo, &msg->mMonsterAngle, (msg->mFlags >> 1) & 1);
}

// A monster starts binding a chain of players (message 0x207).
extern "C" void fn_3_36300(CPlayer* player, mpsStream* stream) {
    u16 unused;
    u8 flags;
    u16 id;
    Vec2 to;
    f32 angle;
    stream->ReadU16(&unused);
    stream->ReadU8(&flags);
    stream->ReadU16(&id);
    stream->ReadVec2((f32*)&to);
    stream->ReadAngle(&angle);
    Vec2 points[CAMERA_SLOTS];
    AngleSlot angles[CAMERA_SLOTS];
    u32 total;
    stream->ReadU32(&total);
    PointerSlot it;
    it.Set(player);
    u32 count;
    for (count = 0; it.mPtr && count < total; count++) {
        stream->ReadVec2((f32*)&points[count]);
        stream->ReadAngle(&angles[count].mValue);
        ((CreatureRef*)&it)->Refresh();
    }
    CCreature* found = FindCreature(id);
    if (!(found->mType & 0x20)) {
        while (true) {
        }
    }
    CMonster* monster = (CMonster*)found;
    AddPreBinder(player, monster, &points[0], &angles[0].mValue, flags & 1);
    monster->StartPreBind(player, &to, &angle, (flags >> 1) & 1);
    PointerSlot first;
    first.Set(player);
    it.mPtr = first.mPtr;
    ((CreatureRef*)&it)->Refresh();
    for (u32 i = 1; i < count; i++, ((CreatureRef*)&it)->Refresh()) {
        CCreature* c = (CCreature*)it.Get();
        c->mMover.Start(c, &points[i], &angles[i].mValue, 1, 0, 0, 2.0f);
    }
}

// A monster binds the player (message 0x208).
extern "C" void fn_3_364F4(CPlayer* player, const u16* msg) {
    CCreature* monster = FindCreature(msg[1]);
    if (!monster) {
        while (true) {
        }
    }
    if (!(monster->mType & 0x20)) {
        while (true) {
        }
    }
    UpdateBind(player, (CMonster*)monster);
}

// The binders let go (message 0x209).
extern "C" void fn_3_3654C(CPlayer* player) {
    player->VF4();
}

// message 0x20A
extern "C" void fn_3_36578(CPlayer* player, const u16* msg) {
    CCreature* target = FindCreature(msg[1]);
    if (!fn_3_875F4(player, target)) {
        { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26B08, gFloatTextColor); }
    }
}

// An item equipped or put away (message 0x20B).
struct MsgEquip {
    u8 unk0[2];
    u16 mItem;
    u16 mKind;
    s8 mEquip;
    s8 mAnnounce;
};
extern "C" void fn_3_365F4(CControllablePlayer* player, const MsgEquip* msg) {
    int kind = msg->mKind;
    if (player->mType == 0x4011) {
        CMyPlayer* me = ToMyPlayer(player);
        CItem* item = FindItem(msg->mItem);
        if (msg->mEquip) {
            fn_3_2CEAC(me, item, 0);
        } else {
            fn_3_2CF58(me, item, 0);
        }
    } else if (player->mType == 0x4013) {
        void* other = fn_3_33654(player);
        if (msg->mEquip) {
            fn_3_332B4(other, kind, 0);
        } else {
            fn_3_33318(other, kind, 0);
        }
    } else {
        while (true) {
        }
    }
    if (msg->mAnnounce) {
        char buf[0x20];
        if (msg->mEquip) {
            if (strlen(gItemNames[kind]) <= 0x12) {
                sprintf(buf, lbl_3_rodata_26BEC, gItemNames[kind]);
            } else {
                sprintf(buf, lbl_3_rodata_26BF0, gItemNames[kind]);
            }
            { FloatText* ft = &player->mFloatText; ft->ShowColored(buf, gFloatTextColor); }
            switch (ItemSubtype(kind)) {
            case 0:
                player->mMotions.Change(new ((CCreature*)player) MotionStateCCMES(0x8F));
                break;
            case 1:
                player->mMotions.Change(new ((CCreature*)player) MotionStateCCMES(0x90));
                break;
            case 2:
                player->mMotions.Change(new ((CCreature*)player) MotionStateCCMES(0x91));
                break;
            }
        } else {
            sprintf(buf, lbl_3_rodata_26BF4, gItemNames[kind]);
            { FloatText* ft = &player->mFloatText; ft->ShowColored(buf, gFloatTextColor); }
            player->mMotions.Change(new ((CCreature*)player) MotionStateCCMES(0x92));
        }
    }
}

// A weapon effect (message 0x20D).
struct MsgEffect {
    u8 unk0[4];
    int mId;
    s16 unk4;
    s16 unk6;
    f32 mScale;
    u8 mBytes[6];
};
extern "C" void fn_3_369C0(CCreature* player, const MsgEffect* msg) {
    EffectSpec spec = {0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0};
    spec.mId = msg->mId;
    spec.unk4 = msg->unk4;
    spec.unk6 = msg->unk6;
    spec.mScale = msg->mScale;
    spec.unkC = msg->mBytes[0];
    spec.unkD = msg->mBytes[1];
    spec.unkE = msg->mBytes[2];
    spec.mVariant = msg->mBytes[3];
    ((u8*)&spec)[0x10] = msg->mBytes[4];
    ((u8*)&spec)[0x11] = msg->mBytes[5];
    DropIfDead(new (4) EffectCCrWeapon(&spec, player));
}

// message 0x20E
extern "C" void fn_3_36AC4(CCreature* player) {
    { FloatText* ft = &player->mFloatText; ft->ShowColored(lbl_3_rodata_26CC8, gFloatTextColor); }
}

// Shows or hides the weapon (message 0x20C).
extern "C" void fn_3_36B10(CCreature* player, const u8* msg) {
    ((AppearanceCPlayer*)player->mModel)->SetWeaponShow(msg[2]);
}

// Starts holding a monster (message 0x20F).
extern "C" void fn_3_36B38(CPlayer* player, const u8* msg) {
    player->VFC((const f32*)(msg + 4));
}

// Lets go of a monster (message 0x210).
extern "C" void fn_3_36B68(CPlayer* player, const u8* msg) {
    player->V100(msg[2]);
}

// Warps (message 0x214).
extern "C" void fn_3_36B98(CCreature* player, const u8* msg) {
    player->ChangeMotion(new (player) MotionStateCCPWarp(*(const Vec3*)(msg + 4)));
}

// message 0x215
extern "C" void fn_3_36C24(CCreature* player, const u8* msg) {
    if (player->GetCharge()) {
        *player->GetCharge() = *(const int*)(msg + 4);
    }
}

// Status changes as action targets (message 0x216).
extern "C" void fn_3_36C8C(CCreature* player, const u8* msg) {
    ActionTarget target;
    ActionTargetReader reader((void*)(msg + 8), *(const u32*)(msg + 4));
    reader.Next(&target);
    fn_3_1F9F8(player, *(int*)&target.mRaw[4], 30);
    fn_3_1F928(player, *(s16*)&target.mRaw[8], 30);
    fn_3_1F99C(player, *(s16*)&target.mRaw[0xA], 30);
}

// Flashes (message 0x218).
extern "C" void fn_3_36D18(CCreature* player, const u8* msg) {
    if (((const s8*)msg)[2]) {
        player->unk2 = 0x12;
        ((AppearanceCPlayer*)player->mModel)->StartFlash(1);
        EffectSpec spec = {0x628, 0, 0, 1.0f, 0, 0, 1, 0, 0x101, 0};
        EffectPtr<EffectCCr> effect;
        effect.Set(new (4) EffectCCr(&spec, player));
        EffectCCr* e = effect.mEffect;
        e->mColor.r = 0x96;
        e->mColor.g = 0x50;
        e->mColor.b = 0xFF;
        e->mColor.a = 0xFF;
    } else {
        player->unk2 = 0x11;
        ((AppearanceCPlayer*)player->mModel)->StartFlash(0);
        EffectSpec spec = {0x628, 0, 0, 1.0f, 0, 0, 1, 0, 0x101, 0};
        EffectPtr<EffectCCr> effect;
        effect.Set(new (4) EffectCCr(&spec, player));
        EffectCCr* e = effect.mEffect;
        e->mColor.r = 0x96;
        e->mColor.g = 0x50;
        e->mColor.b = 0xFF;
        e->mColor.a = 0xFF;
    }
    player->ApplyStats();
    player->SetHp(*(const s16*)(msg + 4));
}

// A monster throws the player (message 0x212).
struct MsgThrow {
    u8 unk0[4];
    Vec2 mTo;
    f32 mAngle;
    u16 mMonster;
    Vec2 mMonsterTo;
};
extern "C" void fn_3_36F14(CCreature* player, const MsgThrow* msg) {
    player->mMover.Start(player, &msg->mTo, &msg->mAngle, 1, 0, 0, 0.5f);
    CCreature* monster = FindCreature(msg->mMonster);
    if (!monster) {
        while (true) {
        }
    }
    f32 angle = GetDirAngle(0);
    monster->mMover.Start(monster, &msg->mMonsterTo, &angle, 1, 0, 0, 0.5f);
    fn_8002A3F8(0xD2, monster->GetPosition(), 100, 0, 1);
    CControllablePlayer* local = IsMyPlayerType(player) ? (CControllablePlayer*)player : 0;
    if (local && local->GetInputMode() == 8) {
        local->ReturnToNormal();
    }
}

// message 0x213
extern "C" void fn_3_3702C(CCreature* player) {
    CControllablePlayer* local = IsMyPlayerType(player) ? (CControllablePlayer*)player : 0;
    if (local && local->GetInputMode() == 8) {
        local->ReturnToNormal();
    }
}

// The charge (message 0x219).
extern "C" void fn_3_370A0(CCreature* player, const u8* msg) {
    if (!player->V88()) {
        while (true) {
        }
    }
    FlagAndValue* charge = player->V88();
    if (((const s8*)msg)[2]) {
        u16 v = *(const u16*)(msg + 4);
        charge->mFlag = 1;
        charge->mValue = v;
    } else {
        u16 v = *(const u16*)(msg + 4);
        charge->mFlag = 0;
        charge->mValue = v;
    }
}

// message 0x21A
extern "C" void fn_3_37134(CCreature* player) {
    if (!player->V88()) {
        while (true) {
        }
    }
    FlagAndValue* charge = player->V88();
    charge->mFlag = 1;
    charge->mValue = 0;
}

// message 0x21B
extern "C" void fn_3_3719C(CCreature* player, const u16* msg) {
    if (!player->V88()) {
        while (true) {
        }
    }
    player->V88()->Set(msg[1]);
}

// message 0x217
extern "C" void fn_3_37208() {
}

CControllablePlayer* ControllerOf(CCreature* creature) {
    if (!(creature->mType & 0x10)) {
        while (true) {
        }
    }
    return (CControllablePlayer*)creature;
}

