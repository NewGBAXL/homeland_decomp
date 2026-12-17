// SAbio (alone; server SAbio_2.cpp; type flag 0x80): a still creature, the
// base of the boxes. Announced with message 0x182. One can be locked into a
// jail cell (WorldObjectUse13C): it then holds the creature linked to it
// (halting it after 300 frames), and fn_4_159E0 lets a creature out through
// the cell's exit in the direction it comes from (0x212, 0x213). Also the
// weak copies of SCreature's inline virtuals live here (SCreature.h).
// Placeholder names.
// NONMATCHING: what is left.
// - V90: the original passes m162 to HostWriteS8 unextended from a plain lbz,
//   so the field is an s8 (a header change; with it and an s8 local, alone
//   99.5%, server 96.4%). An s8 view of the u8 field adds an extsb instead.
// - WorldObjectUse13C's 0x277 block: alone loads the id last, the server
//   first. Id last gives alone 99.9% but drops the server to 97.9%; sending
//   through an inline does the same.
// - fn_4_159E0: only the 0x212/0x213 blocks' load order and registers.
// - The server's weak Creature::GetName and V60 come from SCreature.h.
#include "types.h"
#include "game/HostRodata.h"
#include "game/SCreature.h"
#include "game/StateS.h"
#include "game/HostMsg.h"

#ifdef MODULE_ALONE
#define fn_4_15764 fn_2_A5788
#define fn_4_159E0 fn_2_A59D4
#endif

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance); // moves a point along an angle
}
f32 GetDirAngle(s8 dir);
f32 NormalizeAngle(f32 angle);
int GetModeFrameCount();
int UnkModeFrameFunc(int start);
void EntryTrack(int entry, Vec2* pos);
void AngleBetween(f32* angle, CCreature* from, CCreature* to);
u8 CanWalkTo(SCreature* c, SZone* zone, Vec2* to, int a);

// A jail cell's exit, and a cell.
struct JailExit {
    /* 0x0 */ Vec2 mPos;
    /* 0x8 */ u16 mSlot;
};
struct JailCell {
    /* 0x00 */ Vec2 mPos;
    /* 0x08 */ u16 mSlot;
    /* 0x0C */ JailExit* mExits[4]; // by direction (0, 4, 8, 12)
};
// A jail (22 of them, Host118864.cpp's rodata).
struct Jail {
    /* 0x00 */ JailCell* mCells;
    /* 0x04 */ u32 mCount;
    /* 0x08 */ u32 mIndex; // the cell the track goes through
    /* 0x0C */ int mMap;
    /* 0x10 */ int mEntry;
};
extern const Jail sJail604CC[22];

// The facing, copied as a word.
struct Facing {
    f32 v;
};

// The zone's map id.
static inline int ZoneId(SZone* zone) {
#ifdef MODULE_SERVER
    return *(int*)((u8*)zone + 0x104);
#else
    return *(int*)((u8*)zone + 0xC0); // alone's zone keeps the map id 0x44 earlier
#endif
}

SAbio::SAbio(int a, int type) : SCreature(type, a) {
    mCell = -1;
}

SAbio::~SAbio() {
    mActionStates.Change(0);
}

// The creature states' empty base virtuals (TState.h) are defined here.
template <>
void TState<SCreature>::Enter(SCreature*) {}
#ifndef MODULE_SERVER // (the server's is in SPlayer)
template <>
void TState<SCreature>::Exit(SCreature*) {}
#endif

// A frame: a jailer lets its prisoner go after 300 frames.
void SAbio::V94() {
    if (mFlags23 & 8) {
        SCreature* held = GetLinked(0);
        if (held && (u32)UnkModeFrameFunc(mLockTime) >= 300) {
            held->Halt(1, 2);
        }
    }
    if (mActionStates.mCurrent) {
        mActionStates.mCurrent->Update(mActionStates.mOwner);
    }
    mEventLink.Update();
    TickTimers();
}

template <>
void TState<SCreature>::Update(SCreature*) {}

// Tells the clients about it.
#pragma push
#pragma optimization_level 1
void SAbio::V90(int noWarp) {
    u32 look = 0;
    memcpy(&look, &unk21, 3);
    u8 m44 = this->m44;
    Facing facing = *(const Facing*)&mFacing;
    u16 m3E = this->m3EU;
    f32 a = m58;
    f32 b = m5C;
    u8 c = m162;
    s8 d = m161;
    u32 lookWord = look;
    u16 kind = unk2;
    f32 x = mPos.x;
    f32 y = mPos.y;
    u16 id = mId;
    if (BeginHostMsg(0x182)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(facing.v);
        HostWriteU16(kind);
        HostWriteU32(lookWord);
        HostWriteU8(m44);
        HostWriteS8(d);
        HostWriteS8(c);
        HostWriteFloat(a);
        HostWriteFloat(b);
        HostWriteU8(noWarp);
        HostWriteU16(m3E);
        HostWriteU16(0);
        EndHostMsg();
    }
}
#pragma pop

void SAbio::Escape() {
    mActionStates.Change(0);
}

void SAbio::Act(u16 target, int* kind) {
    Escape();
}

u8 SAbio::VAC(int* reason) {
    *reason = 0;
    if (V74()) {
        *reason = 2;
        return 0;
    }
    return 1;
}

// Hands joined: a jailer notes when it took its prisoner.
void SAbio::VB0(int side, SCreature* other) {
    if (mFlags23 & 8) {
        mLockTime = GetModeFrameCount();
    }
}

// Tracks every jail's current cell.
extern "C" void fn_4_15764() {
    const Jail* jail = sJail604CC;
    for (u32 i = 0; i < 22; i++, jail++) {
        if (jail->mIndex >= jail->mCount) {
            HANG();
        }
        Vec2 pos(jail->mCells[jail->mIndex].mPos.x, jail->mCells[jail->mIndex].mPos.y);
        EntryTrack(jail->mEntry, &pos);
    }
}

// Whether a position is exactly a cell's.
static inline u8 SamePos(const Vec2& a, f32 x, f32 y) {
    u8 here = 0;
    if (a.x == x && a.y == y) {
        here = 1;
    }
    return here;
}

// Locks the abio into a jail cell: it faces the cell's way, its cell slot
// turns on, and the clients are told (0x277).
void WorldObjectUse13C(void* obj, void* cell) {
    SAbio* a = (SAbio*)obj;
    if ((u32)cell >= 22) {
        HANG();
    }
    a->mCell = (int)cell;
    SZone* zone = a->mZone;
    const Jail* jail = &sJail604CC[a->mCell];
    if (jail->mMap != ZoneId(zone)) {
        HANG();
    }
    a->SetHeadingTo(jail->mEntry);
    u32 i;
    const JailCell* c = jail->mCells;
    for (i = 0; i < jail->mCount; i++, c++) {
        if (SamePos(a->mPos, c->mPos.x, c->mPos.y)) {
            break;
        }
    }
    if (i >= jail->mCount) {
        HANG();
    }
    zone->SlotOn(c->mSlot, 0, 0, 0);
    f32 facing = GetDirAngle(0);
    a->LockFacing(&facing);
    a->mFlags23 |= 8;
    a->m168 = 0;
    a->mFlags22 |= 4;
    zone->Touch();
    u16 id = a->mId;
    Facing f = *(const Facing*)&a->mFacing;
    f32 x = a->mPos.x;
    f32 y = a->mPos.y;
    if (BeginHostMsg(0x277)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(f.v);
        EndHostMsg();
    }
}

static inline f32 Abs(f32 x) {
    return __fabs(x);
}

// Whether a position is a cell's, give or take.
static inline u8 IsNear(f32 ax, f32 ay, f32 x, f32 y) {
    u8 here = 0;
    if (Abs(ax - x) <= 0.001f && Abs(ay - y) <= 0.001f) {
        here = 1;
    }
    return here;
}

// A creature asks a jailer to be let out: it steps out through the cell's
// exit on its side (0x212), and the clients are told it is done (0x213).
extern "C" void fn_4_159E0(SAbio* a, SCreature* who) {
    if (!(a->mFlags23 & 8)) {
        HANG();
    }
    SZone* zone = a->mZone;
    if (a == who->V7C(1) && (who->mActionStates.Cur() ? who->mActionStates.Cur()->GetId() : 0) != 2 &&
        (a->mActionStates.Cur() ? a->mActionStates.Cur()->GetId() : 0) != 2 && who->mNoWarp <= 0 && a->mNoWarp <= 0) {
        const JailCell* c = sJail604CC[a->mCell].mCells;
        u32 count = sJail604CC[a->mCell].mCount;
        f32 x = a->mPos.x;
        f32 y = a->mPos.y;
        u32 i;
        for (i = 0; i < count; i++, c++) {
            if (IsNear(x, y, c->mPos.x, c->mPos.y)) {
                break;
            }
        }
        if (i >= count) {
            HANG();
        }
        f32 facing;
        f32 angle;
        AngleBetween(&angle, a->Base(), who->Base());
        u32 side = (u32)(NormalizeAngle(0.7853982f + angle) / 1.5707964f);
        facing = GetDirAngle(side * 4);
        const JailExit* exit = c->mExits[side];
        if (exit) {
            Vec2 to;
            to.x = who->mPos.x;
            to.y = who->mPos.y;
            fn_800088D0(&to, &facing, 8.0f);
            if (CanWalkTo(who, who->mZone, &to, 3) && zone->SetTimer(c->mSlot, 30)) {
                who->mPos.x = to.x;
                who->mPos.y = to.y;
                if (!(who->mFlags23 & 0x10)) {
                    who->mFacing = facing;
                }
                a->mPos = Vec2(exit->mPos.x, exit->mPos.y);
                who->SetNoWarp(0x10, 0);
                a->SetNoWarp(0x10, 0);
                zone->Touch();
                u16 aid = a->mId;
                f32 ax = a->mPos.x;
                Facing f = *(const Facing*)&who->mFacing;
                u16 wid = who->mId;
                f32 ay = a->mPos.y;
                f32 wx = who->mPos.x;
                f32 wy = who->mPos.y;
                if (BeginHostMsg(0x212)) {
                    HostWriteU16(wid);
                    HostWriteFloat(wx);
                    HostWriteFloat(wy);
                    HostWriteFloat(f.v);
                    HostWriteU16(aid);
                    HostWriteFloat(ax);
                    HostWriteFloat(ay);
                    EndHostMsg();
                }
                zone->SlotOn(exit->mSlot, 1, 0, 0);
                a->mLockTime = GetModeFrameCount();
                return; // 0x213 is only for the failures
            }
        }
    }
    zone->Touch();
    u16 id = who->mId;
    if (BeginHostMsg(0x213)) {
        HostWriteU16(id);
        EndHostMsg();
    }
}

// The abio behind a world object (type flag 0x80).
void* WorldObject13C(void* obj) {
    if (!(((SCreature*)obj)->mType & 0x80)) {
        HANG();
    }
    return obj;
}

