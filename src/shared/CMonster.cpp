// A monster on the client (alone and client): its action states (moving,
// about to bind, binding, escaping), the players binding it, and the host
// messages about it. Names are placeholders.
// .data/.text layout notes: CMonster's key function is VBC (declared first,
// defined last), and ActionStateCMonster::GetId and the handler's Get are
// inline (weak copies), as ActionStateCCP's are in CControllablePlayer. The
// original emitted those two weak copies right after an accessor like
// CControllablePlayer::GetInputMode, which nothing calls, so the REL link
// strips it in both modules; GetStateId below reconstructs it. (Other weak
// copies here, e.g. the handlers' destructors, are unreferenced and
// stripped too.)
#include "game/StateCMonster.h"
#include "game/StateCC.h"
#include "game/StateCCP.h"
#include "game/Effect.h"
#include "game/Camera.h"
#include "game/main/mpsStream.h"
#include "game/ManualMsgRecver.h"

extern "C" {
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
}
extern const char* gMsgMonsterEscaped; // shown when it escapes
// The players' binding of a monster (CPlayer.cpp). Placeholder names.
u8 BindsMonster(CCreature* obj, const CMonster* monster);
u8 PreBindsMonster(CCreature* obj, const CMonster* monster);
void UpdatePreBind(CCreature* obj, CMonster* monster);
void UpdateBind(CCreature* obj, CMonster* monster);
u8 HoldsMonster(CCreature* obj, const CMonster* monster);
extern const char* gCitizenNames[0x26C];
CCreature* FindCreature(u16 id);
CControllablePlayer* ControllerOf(CCreature* creature);
f32 CreatureDistance(CCreature* a, CCreature* b);

// A walk over a range of the object table (unk_00BF88).
struct ObjectRange {
    ObjectRange(void* table, int from, int count);
    void Next();

    /* 0x0 */ CCreature** mBegin;
    /* 0x4 */ CCreature** mEnd;
    /* 0x8 */ CCreature** mCur;
};

// The action targets in a buffer of a given size (unk_087CEC.cpp).
class ActionTargetReader {
public:
    ActionTargetReader(void* buf, u32 size);
    u8 Next(ActionTarget* target);

    /* 0x00 */ MemReader mReader;
    /* 0x10 */ u32 mSize;
};

// The monster states (StateCMonster*.cpp).
class StateCMonsterMove : public ActionStateCMonster {
public:
    virtual void Update(CMonster* owner);
    virtual int GetId();
};

class StateCMonsterPreBind : public ActionStateCMonster {
public:
    virtual void Update(CMonster* owner);
    virtual int GetId();
};

class StateCMonsterBind : public ActionStateCMonster {
public:
    virtual void Update(CMonster* owner);
    virtual void Enter(CMonster* owner);
    virtual void Exit(CMonster* owner);
    virtual int GetId();
};

class StateCMonsterBindEscape : public ActionStateCMonster {
public:
    StateCMonsterBindEscape(CMonster* owner, const Vec2* to);
    virtual void Update(CMonster* owner);
    virtual int GetId();
};

// A creature vanishes (MotionStateCCVanish.cpp).
class MotionStateCCVanish : public MotionStateCCreature {
public:
    MotionStateCCVanish();
    virtual void Update(CCreature* owner);
    virtual void Enter(CCreature* owner);
    virtual void Exit(CCreature* owner);
    virtual int GetId();

    /* 0x4 */ s16 mFrame;
};

// The object table's creature slots.
#ifdef MODULE_ALONE
#define kObjectSlots 0x12
#else
#define kObjectSlots 0x23
#endif

static const ActionParam sHitParam = {6, 0};

void* ActionStateCMonster::operator new(unsigned long size, CMonster* owner) {
    if (size > 4) {
        while (true) {
        }
    }
    if (owner->mStates.mState != (TState<CMonster>*)owner->mStates.mBuffers[0]) {
        return owner->mStates.mBuffers[0];
    }
    return owner->mStates.mBuffers[1];
}

CMonster::CMonster(u16 id, int a, int b, int c, int d, s16 e, f32 f) : CCreature(id, 0x4020, a, b, c, d, e, 0) {
    m30 = f;
    mModel = new AppearanceCNpc(this);
    InitModel(unk2, 0);
    mStates.mOwner = this;
    mStates.mState = 0;
    mStates.Change(new (this) StateCMonsterMove);
    mLabel.SetText(GetName());
    m3CC = 0;
}

static inline const char* CitizenName(int index) {
    if (index == 0) {
        while (true) {
        }
    }
    if (index >= 0x26C) {
        while (true) {
        }
    }
    return gCitizenNames[index];
}

const char* CMonster::GetName() {
    if (((CreatureStatus*)V4C())->mState == 0x11 && m24 != 0) {
        return CitizenName(m24);
    }
    return CitizenName(unk2);
}

template <>
void TState<CMonster>::Enter(CMonster* owner) {}

template <>
void TState<CMonster>::Exit(CMonster* owner) {}

void CMonster::V90() {
    if (mStates.mState) {
        mStates.mState->Exit(mStates.mOwner);
    }
    mStates.mState = 0;
    CCreature::V90();
}

// The current action state's ID (0 if none). Unreferenced: stripped at link.
int CMonster::GetStateId() {
    ActionStateCMonster* state = mStates.Get();
    if (state) {
        return state->GetId();
    }
    return 0;
}

void CCreature::OnLanded() {
    CMonster* self = (CMonster*)this;
    if (CanGuard()) {
        self->mStates.Change(new (self) StateCMonsterBind);
    } else {
        self->mStates.Change(new (self) StateCMonsterMove);
    }
}

u8 CMonster::VA0() {
    CCreature* obj;
    u8 count = 0;
    ObjectRange range = ObjectRange(&gCamera, 0, kObjectSlots);
    while (range.mCur < range.mEnd) {
        obj = *range.mCur;
        range.Next();
        if (BindsMonster(obj, this)) {
            count++;
        }
    }
    return count;
}

u8 CMonster::CountPreBinders() {
    CCreature* obj;
    u8 count = 0;
    ObjectRange range = ObjectRange(&gCamera, 0, kObjectSlots);
    while (range.mCur < range.mEnd) {
        obj = *range.mCur;
        range.Next();
        if (PreBindsMonster(obj, this)) {
            count++;
        }
    }
    return count;
}

void CMonster::StartPreBind(void* by, const Vec2* to, const f32* angle, u8 slow) {
    if (!by) {
        while (true) {
        }
    }
    if (VA0() + CountPreBinders() == 1) {
        mMoveTo = *to;
        mMover.Start(this, &mMoveTo, angle, 1, 0, slow ? 0 : 1, 2.0f);
        mStates.Change(new (this) StateCMonsterPreBind);
    }
}

void CMonster::EndPreBind() {
    if (mStates.Get()->GetId() == 2 && !HasPreBinder()) {
        mStates.Change(new (this) StateCMonsterMove);
    }
}

u8 CMonster::HasPreBinder() {
    ObjectRange range = ObjectRange(&gCamera, 0, kObjectSlots);
    while (range.mCur < range.mEnd) {
        CCreature* obj = *range.mCur;
        range.Next();
        if (PreBindsMonster(obj, this)) {
            return 1;
        }
    }
    return 0;
}

void CMonster::UpdateBinders() {
    ObjectRange range = ObjectRange(&gCamera, 0, kObjectSlots);
    while (range.mCur < range.mEnd) {
        CCreature* obj = *range.mCur;
        range.Next();
        if (BindsMonster(obj, this)) {
            UpdateBind(obj, this);
        } else if (PreBindsMonster(obj, this)) {
            UpdatePreBind(obj, this);
        }
    }
}

void CMonster::StartBind(CCreature* binder) {
    mStates.Change(new (this) StateCMonsterBind);
}

void CMonster::EndBind() {
    if (!CanGuard()) {
        mStates.Change(new (this) StateCMonsterMove);
    }
}

u8 CMonster::CanGuard() const {
    for (ObjectRange range = ObjectRange(&gCamera, 0, kObjectSlots); range.mCur < range.mEnd; range.Next()) {
        if (BindsMonster(*range.mCur, this)) {
            return 1;
        }
    }
    return 0;
}

u8 CMonster::IsBoundBy(CCreature* other) {
    if (other->mType & 0x10) {
        return BindsMonster(other, this);
    }
    return 0;
}

int CMonster::VD0() {
    return 0;
}

void CMonster::VDC() {
    CCreature::VDC();
    if (mStates.mState) {
        mStates.mState->Update(mStates.mOwner);
    }
    UpdateModel();
}

template <>
void TState<CMonster>::Update(CMonster* owner) {}

BinderList CMonster::VA4(int flags) {
    BinderList list;
    for (ObjectRange range = ObjectRange(&gCamera, 0, kObjectSlots); range.mCur < range.mEnd; range.Next()) {
        if ((flags & 1) && BindsMonster(*range.mCur, this)) {
            list.Add(*range.mCur);
        }
        if ((flags & 2) && HoldsMonster(*range.mCur, this)) {
            list.Add(*range.mCur);
        }
    }
    return list;
}

void CMonster::VA8() {
    CCreature::VA8();
}

void CMonster::VB0(const Vec2* to) {
    mStates.Change(new (this) StateCMonsterBindEscape(this, to));
    { FloatText* ft = &mFloatText; ft->ShowColored(gMsgMonsterEscaped, gFloatTextColor); }
}

u8 CMonster::V70() const {
    for (ObjectRange range = ObjectRange(&gCamera, 0, kObjectSlots); range.mCur < range.mEnd; range.Next()) {
        if (HoldsMonster(*range.mCur, this)) {
            return 1;
        }
    }
    return 0;
}

void CMonster::VBC() {
    if (mModel) {
        delete mModel;
        mModel = 0;
    }
    mModel = new AppearanceCNpc(this);
    if (!mModel) {
        while (true) {
        }
    }
}

// The host's messages about a monster (CSocketPS.cpp's table).
struct MonsterMsg {
    /* 0x0 */ u16 unk0;
    /* 0x2 */ u16 mId;
};

static inline bool PosDiffers(const Vec2& a, const Vec2* pb) {
    const Vec2& b = *pb;
    bool differs = false;
    if (a.x != b.x || a.y != b.y) {
        differs = true;
    }
    return differs;
}

// Turns the monster toward the target, unless its facing is locked.
void OnMonsterAttack(CMonster* monster, const MonsterMsg* msg) {
    CCreature* target = FindCreature(msg->mId);
    if (!target) {
        return;
    }
    if (target) { // (tested again, as in the original)
        const Vec2* to = &target->mPos;
        bool differs = false;
        if (monster->mPos.x != to->x || monster->mPos.y != to->y) {
            differs = true;
        }
        if (differs) {
            f32 angle;
            fn_800087E0(&angle, &monster->mPos, to);
            if (!(monster->mFlags23 & 0x10)) {
                monster->mFacing = angle;
            }
        }
    }
    MotionStateCCMES* motion = new (monster) MotionStateCCMES(0);
    monster->mMotions.Change(motion);
}

void OnMonsterBinders(CMonster* monster, const MonsterMsg* msg) {
    monster->UpdateBinders();
}

void OnMonsterBindStart(CMonster* monster, const MonsterMsg* msg) {
    ControllerOf(FindCreature(msg->mId))->VE8(monster);
}

void OnMonsterBindEnd(CMonster* monster, const MonsterMsg* msg) {
    ControllerOf(FindCreature(msg->mId))->VEC(monster);
}

void OnMonsterHit(CMonster* monster, mpsStream* stream) {
    u16 id;
    u32 size;
    stream->ReadU16(&id);
    stream->ReadU32(&size);
    ActionTarget target;
    ActionTargetReader reader(stream->mCur, size);
    while (reader.Next(&target)) {
        CCreature* creature = FindCreature(target.mId);
        if (!creature) {
            while (true) {
            }
        }
        int frames = CreatureDistance(monster, creature);
        target.Apply(monster, (s16)frames < 60 ? frames : 60, &sHitParam);
    }
    if (!(monster->mFlags23 & 2)) {
        EffectSpec spec = {0x5F5, 0, 0, 1.0f, 4, 1, 1, 3, 0x101, 0};
        EffectCCr* effect = new (4) EffectCCr(&spec, monster);
        if (effect && !effect->mAlive) {
            delete effect;
        }
    }
}

void OnMonsterVanish(CMonster* monster, const MonsterMsg* msg) {
    monster->mActive49 = 0;
    monster->m4B = 1;
    monster->ChangeMotion(new (monster) MotionStateCCVanish);
}

CCreature* ToCreature(void* obj) {
    if (!(((CCreature*)obj)->mType & 0x20)) {
        while (true) {
        }
    }
    return (CCreature*)obj;
}

