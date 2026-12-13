// SCitizen (server and alone; type 0x8040): a townsperson with a name,
// announced with its name (messages 0x180, 0x278). As a capture target of
// the jailbreak event it waits at its post, turning every so often (0x1F3),
// and is freed (0x1E3/0x1E7) once its target's switch is taken. The host
// code also reaches it as WorldNames13F. Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#include "game/HostRodata.h"
#include "game/SCreature.h"
#include "game/StateS.h"
#include "game/HostMsg.h"

#ifdef MODULE_ALONE
#define fn_4_E486C fn_2_1E508
#define fn_4_374D0 fn_2_C83EC
#define fn_4_3750C fn_2_C8428
#endif

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void fn_8001B72C(char* dst, const char* src, int size); // a bounded copy (main.dol)
f32 fn_4_E486C(SCreature* c);                            // its speed (Creature_2.cpp)
}
extern const char* gCitizenNames[0x26C];
f32 GetDirAngle(s8 dir);
f32 CreatureDistance(SCreature* a, SCreature* b);

struct WorldNames13F; // (the host code's name for a citizen)

// A capture target (Host118864.cpp).
struct CaptureTargetInfo {
    /* 0x0 */ u8 unk0[8];
    /* 0x8 */ s16 mInterval; // frames between turns
    /* 0xA */ u8 unkA[2];
    /* 0xC */ int mSwitch;   // the switch point that frees it, -1 for none
};
const CaptureTargetInfo* GetCaptureTarget(u32 i);
void* FindCaptureTarget(void* self);
void WorldCallF(int a, int b);
extern s8 gCaptureWaiting;

template <int N>
struct HostBits {
    u8 Test(u32 i) const {
        if (i >= N) {
            HANG();
        }
        return (mBits[i >> 3] & (1 << (i & 7))) != 0;
    }
    s8 mBits[4];
};
extern HostBits<4> gHostFlags; // the switch points' taken bits (Host118864.cpp)

// Walks a zone's objects of a kind (ObjectIters00B71C.cpp).
struct KindIter {
    KindIter(void* table, int from, int count, int kind);
    void Next();

    SCreature** mBegin;
    SCreature** mEnd;
    SCreature** mCur;
    int mKind;
};

// The facing, copied as a word.
struct Facing {
    f32 v;
};

void CitizenReset(void* citizen);
u8 WorldNamesQuery(WorldNames13F* w);
extern "C" void fn_4_374D0(WorldNames13F* w);
extern "C" void fn_4_3750C(WorldNames13F* w);

SCitizen::SCitizen(int name) : SCreature(0x8040, name) {
    mCapture = -1;
    mCaptureTime = 0;
    mActionStates.Change(0);
    if (name == 0) {
        HANG();
    }
    if (name >= 0x26C) {
        HANG();
    }
    fn_8001B72C(mName, gCitizenNames[name], 0x15);
    CitizenReset(this);
}

SCitizen::~SCitizen() {
    mActionStates.Change(0);
}

// Tells the clients about it, then its name.
void SCitizen::V90(int noWarp) {
    u16 kind;
    u16 m24;
    u8 m44;
    s8 d;
    s8 c;
    f32 speed;
    f32 a;
    u16 m3E;
    u32 mask;
    f32 b;
    u32 lookWord;
    u8 m160;
    s8 active;
    s16 hp;
    u8 dying;
    u32 look = 0;
    memcpy(&look, &unk21, 3);
    dying = 0;
    if ((mActionStates.Cur() ? mActionStates.Cur()->GetId() : 0) == 3) {
        dying = 1;
    }
    active = mActive49;
    m160 = this->m160;
    m24 = *(const u16*)&this->m24S;
    mask = mParams.GetMask();
    hp = mHp;
    m3E = this->m3EU;
    m44 = this->m44;
    b = m5C;
    a = m58;
    c = *(const s8*)&m162;
    d = m161;
    lookWord = look;
    kind = unk2;
    speed = fn_4_E486C(this);
    Facing facing = *(const Facing*)&mFacing;
    f32 x = mPos.x;
    u16 id = mId;
    f32 y = mPos.y;
    if (BeginHostMsg(0x180)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(facing.v);
        HostWriteFloat(speed);
        HostWriteU16(kind);
        HostWriteU32(lookWord);
        HostWriteU8(m44);
        HostWriteS8(d);
        HostWriteS8(c);
        HostWriteFloat(a);
        HostWriteFloat(b);
        HostWriteU8(noWarp);
        HostWriteS16(hp);
        HostWriteU16(m3E);
        HostWriteU32(mask);
        HostWriteU16(m24);
        HostWriteU8(m160);
        HostWriteS8(dying);
        HostWriteS8(active);
        EndHostMsg();
    }
    u16 id2 = mId;
    if (BeginHostMsg(0x278)) {
        HostWriteU16(id2);
        HostWriteData(mName, 0x15);
        EndHostMsg();
    }
}

// Renames it and tells the clients.
void WorldNamesSet(WorldNames13F* w, const char* name) {
    SCitizen* c = (SCitizen*)w;
    fn_8001B72C(c->mName, name, 0x15);
    c->mZone->Touch();
    u16 id = c->mId;
    if (BeginHostMsg(0x278)) {
        HostWriteU16(id);
        HostWriteData(c->mName, 0x15);
        EndHostMsg();
    }
}

// A frame.
void SCitizen::V94() {
    UpdateCapture();
    if (mActionStates.mCurrent) {
        mActionStates.mCurrent->Update(mActionStates.mOwner);
    }
    mEventLink.Update();
    TickTimers();
}

// Back to standing (unless it already is).
void SCitizen::Escape() {
    if ((mActionStates.Cur() ? mActionStates.Cur()->GetId() : 0) != 1) {
        SetAction(new (this) StateSCreatureNormal);
    }
}

#pragma push
#pragma optimization_level 1
u8 SCitizen::VAC(int* reason) {
    u8 busy = 0;
    *reason = 0;
    if (V74() && V78()) {
        busy = 1;
    }
    if (busy) {
        *reason = 2;
        return 0;
    }
    return 1;
}
#pragma pop

// Makes it a capture target.
void WorldNamesSetB(WorldNames13F* w, void* target) {
    SCitizen* c = (SCitizen*)w;
    if ((u32)target >= 30) {
        HANG();
    }
    c->mCapture = (int)target;
    c->mCaptureTime = 0;
    fn_4_374D0(w);
}

// Frees it if its switch is already taken.
extern "C" void fn_4_374D0(WorldNames13F* w) {
    if (WorldNamesQuery(w)) {
        fn_4_3750C(w);
    }
}

// Frees it: tells the clients it is free (0x1E3) and plays its effect (0x1E7).
extern "C" void fn_4_3750C(WorldNames13F* w) {
    SCitizen* c = (SCitizen*)w;
    c->mZone->Touch();
    c->m44 = 0x6D;
    u8 m44 = c->m44;
    u16 id = c->mId;
    if (BeginHostMsg(0x1E3)) {
        HostWriteU16(id);
        HostWriteU8(m44);
        EndHostMsg();
    }
    u16 id2 = c->mId;
    if (BeginHostMsg(0x1E7)) {
        HostWriteU16(id2);
        HostWriteU32(0x6A3);
        HostWriteS16(0);
        HostWriteS16(0);
        HostWriteFloat(1.0f);
        HostWriteU8(4);
        HostWriteU8(0);
        HostWriteU8(0);
        HostWriteU8(0);
        HostWriteS8(0);
        HostWriteS8(0);
        EndHostMsg();
    }
}

// Whether its switch is taken.
u8 WorldNamesQuery(WorldNames13F* w) {
    int sw = GetCaptureTarget(((SCitizen*)w)->mCapture)->mSwitch;
    if (sw == -1) {
        return 0;
    }
    if ((u32)sw >= 4) {
        HANG();
    }
    return gHostFlags.Test(sw);
}

// While captured: keeps checking its target and turns every so often.
void SCitizen::UpdateCapture() {
    if (mCapture == -1) {
        return;
    }
    if (gCaptureWaiting) {
        return;
    }
    if ((mActionStates.Cur() ? mActionStates.Cur()->GetId() : 0) == 2) {
        return;
    }
    if (WorldNamesQuery((WorldNames13F*)this)) {
        return;
    }
    int found = (int)FindCaptureTarget(this);
    if (found) {
        WorldCallF((int)this, found);
    }
    if (gCaptureWaiting) {
        return;
    }
    s16 interval = GetCaptureTarget(mCapture)->mInterval;
    if (interval <= 0) {
        return;
    }
    mCaptureTime += mZone->mFrames;
    if (mCaptureTime < interval) {
        return;
    }
    mCaptureTime -= interval;
    s8 dir = (int)(0.19634955f + 16.0f * mFacing / 6.2831855f) % 16;
    dir = (dir + 12) % 16;
    Facing angle;
    angle.v = GetDirAngle((s8)(dir / 4 * 4));
    Facing to = angle;
    SendPlace(&to.v);
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1F3)) {
        HostWriteU16(id);
        HostWriteSize(0xCE);
        HostWriteU8(100);
        HostWriteS16(0);
        EndHostMsg();
    }
}

// The citizen behind a creature (type flag 0x40).
WorldNames13F* WorldKeyA(void* creature) {
    if (!(((SCreature*)creature)->mType & 0x40)) {
        HANG();
    }
    return (WorldNames13F*)creature;
}


void CitizenReset(void* citizen) {
    SCitizen* c = (SCitizen*)citizen;
    c->m4A1 = 0;
    c->m4A0 = 0;
}

// A player (flag 0x40 at 0x22) within 17 of it, if any.
SCreature* CitizenNearPlayer(void* citizen) {
    SCitizen* c = (SCitizen*)citizen;
    KindIter it = KindIter(c->mZone, 0, 0x12, 0x8011);
    while (it.mCur < it.mEnd) {
        SCreature* p = *it.mCur;
        if ((p->mFlags22 & 0x40) && CreatureDistance(p, c) < 17.0f) {
            return p;
        }
        it.Next();
    }
    return 0;
}
