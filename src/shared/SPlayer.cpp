// SPlayer (alone SPlayer, server SPlayer_2): the host side of a player
// creature. It holds its name, the techniques it knows (and the ones the
// players holding its hands lend it), its bag, its followers (two rings of
// four) and leader, and its turn wait; it announces itself with message
// 0x17E. Placeholder names.
// NONMATCHING: draft (in progress).
// V134 and fn_2_BC31C/BC464/BC5F4/BC73C return early (HP gone, or warp
// turns left): the original skips over an unconditional branch to the
// epilogue (bgt .+8; b end) where ours folds it into one ble/bgt. Tried:
// return, nested if, else return, do/while(0) with break, goto end, and
// #pragma peephole off. (They used to hang there, which scored higher only
// because the instruction count matched.)
// Open (2026-12-16): SendJumpPoints sign-extends its s8 argument again
// before HostWriteS8, and the server copy keeps id/data in the other
// registers (declaring data first fixes server, breaks alone). fn_2_BC208's
// alone copy and fn_2_BC8A4 want a different local order per module. The
// ChainRing loops re-read the index for At's check (getter on ChainIter: no
// change). MakeAttack: the original passes GetAttack's int and the int
// flags to SWeapon::MakeDamage (s16, u8) without narrowing. VA0 calls
// GetMaxHp before GetMaxPower and extends its result at each use (an int
// return), but making GetMaxHp int lowers VA0 and three exact functions.
#include "game/MaxPlayers.h"
#include "types.h"
// The unit's .rodata (both modules): the host blocks, then more
// unreferenced header constants (the same block as SCreature.cpp's, here
// before the host table; it ends with two u16 lists of the client messages
// a joining player may send), the host table and the zone sizes. Names are
// placeholders.
#define HOSTRODATA_TABLE_ONLY
#include "types.h"
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sPlayerRodata[116] = {
    0x1EC, 0x1EC, 0x1EC, 0x34, 0x1, 0x20, 0x1, 0x1EC,
    0x1, 0x1, 0x1, 0x1, 0x1, 0x2, 0xC, 0xC,
    0x2, 0x4, 0x4, 0x2, 0x2, 0x6, 0x18, 0x80,
    0x84, 0x4, 0x4, 0x2, 0xC, 0x2, 0x4, 0x8,
    0x4C, 0x4, 0x6, 0x80, 0x1C, 0x1C, 0x4, 0x4,
    0x8, 0x8, 0x4, 0xC, 0x2, 0x4, 0x2, 0x2,
    0x2, 0x8, 0x8, 0x8, 0x4, 0x4, 0x2, 0x2,
    0x10, 0x1EC, 0x10, 0x1EC, 0xC, 0x2, 0x4, 0x2E,
    0x2, 0x2E, 0x2, 0xC, 0x2, 0x4, 0x2, 0x4,
    0x8, 0x10, 0x8, 0xC, 0x2, 0x2, 0x4, 0x4,
    0x2, 0x2, 0x2, 0x4, 0x8, 0x8, 0x4, 0x8,
    0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4,
    0x82, 0x4, 0x4, 0x20, 0x4, 0x1, 0x6, 0x4,
    0x1, 0x1, 0x1EC, 0x1070108, 0x109010A, 0x112012F, 0x1300140, 0xFFFF0000,
    0x1070108, 0x109010A, 0x12F0130, 0x140FFFF,
};
#include "game/HostRodata.h"
static const u32 sZoneSizes[8] = {0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000, 0x14000, 0xC000};
#include "game/SCreature.h"
#include "game/StateS.h"
#include "game/HostMsg.h"
#include "game/Condition.h"
#include "game/SItem.h"
#include "game/Camera.h"
#include "game/ManualMsgSender.h"
#include "game/Phenomenon.h"
#include "game/Random.h"
#include "game/BitArray.h"
#include "game/main/mpsStream.h"

#ifdef MODULE_SERVER
#define ZONE_EVENT_FLAG 0x530
#else
#define ZONE_EVENT_FLAG 0x4F0
#endif

#ifdef MODULE_SERVER
#define PLAYER_GRANTS 0x13
#else
#define PLAYER_GRANTS 0x13
#endif

// The server's names for the alone address names used here.
#ifdef MODULE_SERVER
#define fn_2_110970 fn_4_74B9C
#define fn_2_110DE8 fn_4_75020
#define fn_2_110EE4 fn_4_7511C
#define fn_2_1D6DC fn_4_E3A70
#define fn_2_1E580 fn_4_E48E4
#define fn_2_223B8 fn_4_E7110
#define fn_2_2255C fn_4_E72FC
#define fn_2_22838 fn_4_E76CC
#define fn_2_22884 fn_4_E7718
#define fn_2_229F8 fn_4_E7798
#define fn_2_A01CC fn_4_13234
#define fn_2_A59D4 fn_4_159E0
#define fn_2_B3938 fn_4_249A0
#define fn_2_B5118 fn_4_26404
#define fn_2_B53A8 fn_4_26694
#define fn_2_B5D0C fn_4_27040
#define fn_2_B5D20 fn_4_27054
#define fn_2_B7DA8 fn_4_290FC
#define fn_2_B7EDC fn_4_29230
#define fn_2_B98EC fn_4_2ACD8
#define fn_2_B993C fn_4_2AD28
#define fn_2_B9C38 fn_4_2B03C
#define fn_2_B9EAC fn_4_2B34C
#define fn_2_BC208 fn_4_2D93C
#define fn_2_BC31C fn_4_2DA74
#define fn_2_BC464 fn_4_2DBF8
#define fn_2_BC5F4 fn_4_2DD88
#define fn_2_BC73C fn_4_2DF0C
#define fn_2_BC8A4 fn_4_2E074
#define fn_2_BC94C fn_4_2E134
#define fn_2_BC9A4 fn_4_2E1B0
#define fn_2_BCA20 fn_4_2E268
#define fn_2_BCAB8 fn_4_2E334
#define fn_2_BCB50 fn_4_2E410
#define fn_2_BCBBC fn_4_2E498
#define fn_2_BCC14 fn_4_2E514
#define fn_2_BCD7C fn_4_2E67C
#define fn_2_BCFC4 fn_4_2E930
#define fn_2_BD01C fn_4_2E994
#define fn_2_BD0B8 fn_4_2EA30
#define fn_2_BD158 fn_4_2EAD0
#define fn_2_BD1B4 fn_4_2EB2C
#define fn_2_BD24C fn_4_2EBC4
#define fn_2_BD2F8 fn_4_2EC70
#define fn_2_BD3A8 fn_4_2ED20
#define fn_2_BD3CC fn_4_2ED44
#define fn_2_BD3EC fn_4_2ED64
#define fn_2_BD444 fn_4_2EDBC
#define fn_2_BD518 fn_4_2EE9C
#define fn_2_BD5B0 fn_4_2EF34
#define fn_2_BD5D8 fn_4_2EF5C
#define fn_2_BD5F8 fn_4_2EF7C
#define fn_2_BD61C fn_4_2EFA0
#define fn_2_BD628 fn_4_2EFAC
#define fn_2_BD76C fn_4_2F108
#define fn_2_BD80C fn_4_2F1A8
#define fn_2_BD810 fn_4_2F1AC
#define fn_2_BDB0 fn_4_A970
#define fn_2_C9CD0 fn_4_14C78
#define fn_2_CA5B4 fn_4_3B85C
#define fn_2_CA618 fn_4_3B8C0
#define fn_2_102250 fn_4_58AC8
#define fn_2_476BC fn_4_25CB0
#define fn_2_47714 fn_4_25D08
#define fn_2_4776C fn_4_25D60
#define fn_2_477C4 fn_4_25DB8
#define fn_2_4781C fn_4_25E10
#define fn_2_47874 fn_4_25E68
#define fn_2_478C8 fn_4_25EBC
#define fn_2_4791C fn_4_25F10
#endif

#ifdef MODULE_SERVER
#define SameTeam fn_4_E3A70
#else
#define SameTeam fn_2_1D6DC
#endif

extern "C" {
void* fn_80017DDC(u32 size, void* buf, u32 cap); // placement allocation with a size check (main.dol)
u8 SameTeam(SCreature* a, SCreature* b);
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
void* memcpy(void* dst, const void* src, u32 n);
void fn_8001B72C(char* dst, const char* src, int size); // a bounded copy (main.dol)
void qsort(void* base, u32 count, u32 size, int (*cmp)(const void*, const void*));
int fn_2_C9CD0(SPlayer* p);                 // its slot in the zone (placeholder)
void fn_2_22838(void* list);                // clears a technique list
void fn_2_2255C(void* list, int n, const u8* ids); // sets it
Vec3* fn_80008E84(Vec3* out, const Vec2* pos);
int fn_2_476BC(int id); // the equipment stats (CMyPlayer_2.cpp)
int fn_2_47714(int id);
int fn_2_4776C(int id);
int fn_2_477C4(int id);
int fn_2_4781C(int id);
int fn_2_47874(int id);
int fn_2_478C8(int id);
int fn_2_4791C(int id);
void fn_2_BC208(SPlayer* p);
void fn_2_B98EC(SPlayer* p);
void fn_2_B993C(SPlayer* p);
void fn_2_B9EAC(SPlayer* p);
}
void HostBD28(void* p, u16 a);
u8 WorldQuery1();
u8 WorldQuery2();
SItem* PlayerEquipped(SAccountPlayer* player, int slot);
void PlayerCallBBFA0(SAccountPlayer* player, int a);
SCreature* ResolveFirst(SCreature* c);
u8 FieldBlocked(CameraField* field, Vec3* at, s16* cells, int flags, f32 radius);
extern int lbl_804D6DA4; // offline flag, an int (system_save.cpp)

// The host's message sender (as STechnique.cpp declares it).
class SManualMsgSender : public ManualMsgSender {
public:
    virtual u8 BeginMsg(u16 id);
    virtual void EndMsg();
    virtual void WriteU16(u16 value);
    virtual void WriteU32(u32 value);
    virtual void WriteData(void* data, u32 size);
};
extern SManualMsgSender gSManualMsgSender;

// A walk along a hand-holding chain (as AppearanceCCreature.cpp has it).
struct SlotA {
    void Set(void* p);
    SCreature* Get();
    void* mPtr;
};
struct CreatureRef {
    void Refresh();
    SCreature* mCreature;
};

// A 16-bit value the server writes unsigned and alone signed.
#ifdef MODULE_SERVER
#define HostWriteId HostWriteU16
#else
#define HostWriteId HostWriteS16
#endif

// The facing, copied as a word.
struct Facing {
    f32 v;
};

// Seven flags packed into a byte, in order.
struct PackedFlags7 {
    PackedFlags7() {
        mBits[0] = 0;
        mCount = 0;
    }
    void Clear() {
        mBits[0] = 0;
        mCount = 0;
    }
    void Push(bool on) {
        if ((u32)mCount >= 7) {
            HANG();
        }
        if (on) {
            mBits[mCount / 8] |= 1 << (mCount % 8);
        } else {
            mBits[mCount / 8] &= ~(1 << (mCount % 8));
        }
        mCount++;
    }
    u8 mBits[1];
    s8 mCount;
};

static inline int ActionId(const SCreature* c) {
    return c->mActionStates.Cur() ? c->mActionStates.Cur()->GetId() : 0;
}

// A walk over both follower rings (8 slots).
struct RingPairIter {
    RingPairIter(SCreatureRing4* a, SCreatureRing4* b);
    SCreature* Get();
    void Next();
    u8 m0;
    int mIndex;
    SCreatureRing4* mRings;
    SCreatureRing4* mSecond; // RingPairIter0BDFB8.cpp: the iterator is 0x10 bytes
};

f32 CreatureDistance(CCreature* a, CCreature* b);

// Its followers sorted by agility, fastest first.
struct SortedFollowers {
    SortedFollowers(SPlayer* p);
    SCreature* Get() { return mRingPtr->At(mIndex); }
    SCreatureRing4* mRingPtr;
    int mIndex;
    SCreatureRing4 mRing;
};

static int CompareAgility(const void* a, const void* b);

SortedFollowers::SortedFollowers(SPlayer* p) {
    mRing.mHead = 0;
    mRing.mCount = 0;
    mRing = p->mFollowers;
    qsort(&mRing.mItems[mRing.mHead], mRing.mCount, 4, CompareAgility);
    mRingPtr = &mRing;
    mIndex = 0;
}

static int CompareAgility(const void* a, const void* b) {
    CCreature* y = *(CCreature**)a;
    CCreature* x = *(CCreature**)b;
    if ((u8)y->GetAgility() > (u8)x->GetAgility()) {
        return -1;
    }
    return (u8)y->GetAgility() < (u8)x->GetAgility();
}

SPlayer::SPlayer(int type, int a, const char* name) : SCreature(type, a) {
    f32 unused;
    *(int*)(m490 + 0x30) = 0; // the technique count (TechniqueArray::mCount at +0x30)
    m4C4 = 0;
    m4CC = 0;
    m4D0 = 0;
    m4D4 = 0;
    for (int i = 0; i < 3; i++) {
        m4D8[i] = 0;
    }
    m4E0 = 0;
    mFollowers.mHead = 0;
    mFollowers.mCount = 0;
    mFollowers2.mHead = 0;
    mFollowers2.mCount = 0;
    mBinders.mCount = 0;
    m5B4[0] = 0;
    *(u16*)&m5B4[2] = 0;
    m4C8 = new SBackpack(this);
    if (!m4C8) {
        HANG();
    }
    mPlayerIndex = fn_2_C9CD0(this);
    fn_8001B72C(mName, name, 0xD);
    m4EC = 0;
    mLeader = 0;
    SetAction(0);
    SetAliveState(0);
    if (a == 0x1D) {
        static const u32 kFlag = 0x40;
        mResistFlags |= kFlag;
    }
    mHandsReady = 0;
    mWaitingTurn = 0;
    m4F0.x = VEC3_ZERO.x;
    m4F0.y = VEC3_ZERO.y;
    m4F8 = unused;
    m4FC = 0;
    m59C = 0;
    m59E = 0xFFFF;
    mIdleTime = 0;
    m5A4 = 0;
    mTurnFollower = 0;
    mTurnFlag = 0;
    mTroubled = 0;
    m48D = 0;
    HostBD28(m5B4, 0);
}

SPlayer::~SPlayer() {
    if (mZone) {
        OnEscaped();
    }
    if (mFollowers.mCount > 0) {
        fn_2_B98EC(this);
    } else if (mLeader) {
        fn_2_B993C(this);
    }
    fn_2_B9EAC(this);
    if (m4C8) {
        delete m4C8;
        m4C8 = 0;
    }
}

#ifdef MODULE_SERVER
static inline void SendPlayer(s16 id, const Vec2* pos, const f32* facing, s16 kind, u32 look, u8 m44, s8 m161, s8 m162,
                       f32 m58, f32 m5C, u8 noWarp, s16 hp, s16 power, u8 m14, u32 exp, const char* name,
                       const u16* items, u32 charge, const u8* look4, u32 mask, u8 m40, u16 m24, u8 m160, s8 m20,
                       u8 m48, u8 flags) {
    if (BeginHostMsg(0x17E)) {
        HostWriteId(id);
        HostWriteFloat(pos->x);
        HostWriteFloat(pos->y);
        HostWriteFloat(*facing);
        HostWriteId(kind);
        HostWriteU32(look);
        HostWriteU8(m44);
        HostWriteS8(m161);
        HostWriteS8(m162);
        HostWriteFloat(m58);
        HostWriteFloat(m5C);
        HostWriteU8(noWarp);
        HostWriteS16(hp);
        HostWriteU16(power);
        HostWriteU8(m14);
        HostWriteSize(exp);
        HostWriteData((void*)name, 0xD);
        HostWriteData((void*)items, 6);
        HostWriteSize(charge);
        HostWriteData((void*)look4, 4);
        HostWriteU32(mask);
        HostWriteU8(m40);
        HostWriteU16(m24);
        HostWriteU8(m160);
        HostWriteS8(m20);
        HostWriteU8(m48);
        HostWriteU8(flags);
        EndHostMsg();
    }
}
#else
static void SendPlayer(s16 id, const Vec2* pos, const f32* facing, s16 kind, u32 look, u8 m44, s8 m161, s8 m162,
                       f32 m58, f32 m5C, u8 noWarp, s16 hp, s16 power, u8 m14, u32 exp, const char* name,
                       const u16* items, u32 charge, const u8* look4, u32 mask, u8 m40, u16 m24, u8 m160, s8 m20,
                       u8 m48, u8 flags);
#endif

// Tells the clients about it (0x17E; with a leader, 0x1FD; its team, 0x1F4).
void SPlayer::V90(int noWarp) {
    SPlayer* p = this;
    u32 look = 0;
    memcpy(&look, &p->unk21, 3);
    u16 items[3];
    for (int i = 0; i < 3; i++) {
        SItem* item = PlayerEquipped((SAccountPlayer*)p, i);
        if (item) {
            items[i] = item->mId;
        } else {
            items[i] = 0;
        }
    }
    u8 look4[4];
    p->V154(look4);
    PackedFlags7 flags;
    flags.Clear();
    flags.Push(p->m4EC == 0);
    flags.Push(p->mType == 0x8014);
    flags.Push(p->mHandsReady);
    flags.Push(p->unk4A);
    flags.Push(p->m165);
    flags.Push(ActionId(p) == 3);
    flags.Push(p->mActive49);
#ifdef MODULE_SERVER
    Vec2 pos = p->mPos;
    SendPlayer(p->mId, &pos, &p->mFacing, p->unk2, look, p->m44, p->m161, p->m162, p->m58, p->m5C, noWarp,
               p->mHp, p->mPower, p->unk14, p->mExp, p->GetName(), items, *p->GetCharge(), look4,
               p->mParams.GetMask(), p->mState40, p->m24, p->m160, p->mSkill20, p->mFlags48, flags.mBits[0]);
#else
    u16 id = p->mId;
    Vec2 pos = p->mPos;
    f32 facing = p->mFacing;
    u16 kind = p->unk2;
    s16 hp = p->mHp;
    s16 power = p->mPower;
    u8 m14 = p->unk14;
    u32 exp = p->mExp;
    u32 mask = p->mParams.GetMask();
    int* charge = p->GetCharge();
    const char* name = p->GetName();
    SendPlayer(id, &pos, &facing, kind, look, p->m44, p->m161, p->m162, p->m58, p->m5C, noWarp, hp, power, m14, exp,
               name, items, *charge, look4, mask, p->mState40, p->m24, p->m160, p->mSkill20, p->mFlags48,
               flags.mBits[0]);
#endif
#ifndef MODULE_SERVER
    if (lbl_804D6DA4 && p->mType == 0x8011 && p->mLeader) {
        u16 id = p->mId;
        if (BeginHostMsg(0x1FD)) {
            HostWriteU16(id);
            HostWriteS8(1);
            EndHostMsg();
        }
    }
#endif
    if (WorldQuery1()) {
        s8 team = p->mTeam4C;
        u16 id = p->mId;
        if (BeginHostMsg(0x1F4)) {
            HostWriteU16(id);
            HostWriteS8(team);
            EndHostMsg();
        }
    }
    fn_2_BC208(p);
}

#ifndef MODULE_SERVER
static void SendPlayer(s16 id, const Vec2* pos, const f32* facing, s16 kind, u32 look, u8 m44, s8 m161, s8 m162,
                       f32 m58, f32 m5C, u8 noWarp, s16 hp, s16 power, u8 m14, u32 exp, const char* name,
                       const u16* items, u32 charge, const u8* look4, u32 mask, u8 m40, u16 m24, u8 m160, s8 m20,
                       u8 m48, u8 flags) {
    if (BeginHostMsg(0x17E)) {
        HostWriteS16((int)id);
        HostWriteFloat(pos->x);
        HostWriteFloat(pos->y);
        HostWriteFloat(*facing);
        HostWriteS16((int)kind);
        HostWriteU32(look);
        HostWriteU8(m44);
        HostWriteS8(m161);
        HostWriteS8(m162);
        HostWriteFloat(m58);
        HostWriteFloat(m5C);
        HostWriteU8(noWarp);
        HostWriteS16(hp);
        HostWriteS16(power);
        HostWriteU8(m14);
        HostWriteSize(exp);
        HostWriteData((void*)name, 0xD);
        HostWriteData((void*)items, 6);
        HostWriteSize(charge);
        HostWriteData((void*)look4, 4);
        HostWriteU32(mask);
        HostWriteU8(m40);
        HostWriteU16(m24);
        HostWriteU8(m160);
        HostWriteS8(m20);
        HostWriteU8(m48);
        HostWriteU8(flags);
        EndHostMsg();
    }
}
#endif

int* SPlayer::GetCharge() {
    return &m4E0;
}

#ifndef MODULE_SERVER // (the server's is in its SPlayer.cpp)
const char* SPlayer::GetName() {
    return mName;
}
#endif

// A hands request ends (0x210; while escaped, 0x268).
#pragma push
#pragma peephole off
void PlayerStop(SCreature* c, int result) {
    SPlayer* p = (SPlayer*)c;
    if (p->mHandsReady) {
        if (ActionId(p) == 0xA) {
            *(int*)((u8*)p->mActionStates.Cur() + 4) = result;
        } else {
            p->mZone->Touch();
            u16 id = p->mId;
            if (BeginHostMsg(0x210)) {
                HostWriteU16(id);
                HostWriteU8(result);
                EndHostMsg();
            }
        }
        p->mHandsReady = 0;
        if (ActionId(p) == 0xC) {
            HostSendEscaped(p);
            u16 id = p->mId;
            if (BeginHostMsg(0x268)) {
                HostWriteU16(id);
                EndHostMsg();
            }
        }
        if (ActionId(p) == 0xC || ActionId(p) == 0xA) {
            p->Escape();
        }
    }
}
#pragma pop

// Lets go of the hands it holds: the fallen in the chain are named (0x1DA),
// or the chain is rejoined in place (0x1D9).
extern "C" void fn_2_B3938(SCreature* c) {
    if (c->V74()) {
        HANG();
    }
    if (!c->V78() || c->CanGuard()) {
        return;
    }
    SCreature* chain[CAMERA_SLOTS];
    u16 fallen[CAMERA_SLOTS];
    u32 count = 0;
    u32 nFallen = 0;
    CreatureRef it;
    it.mCreature = 0;
    SlotA first;
    first.Set(c);
    it = *(CreatureRef*)&first;
    while (it.mCreature) {
        SCreature* m = ((SlotA*)&it)->Get();
        if (!m->V150()) {
            fallen[nFallen++] = m->mId;
        } else if (m->mHp <= 0) {
            fallen[nFallen++] = m->mId;
        }
        chain[count++] = m;
        it.Refresh();
    }
    if (nFallen) {
        c->mZone->Touch();
        u16 id = c->mId;
        if (BeginHostMsg(0x1DA)) {
            HostWriteU16(id);
            HostWriteU32(nFallen);
            HostWriteData(fallen, nFallen * 2);
            EndHostMsg();
        }
        return;
    }
    u32 last = count - 1;
    for (u32 i = 0; i < last; i++) {
        chain[i]->Leave(1, 0, 0);
    }
    for (; last; last--) {
        chain[last]->ConnectHands(chain[last - 1], 1.0f, 1, 1);
    }
    c->mZone->Touch();
    mpsStream* out = (mpsStream*)gSManualMsgSender.Begin(0x1D9);
    out->WriteS16(c->mId);
    out->WriteU32(count);
    for (u32 i = 0; i < count; i++) {
        out->WriteVec2(&chain[i]->mPos.x);
        out->WriteF32(&chain[i]->mFacing);
    }
    gSManualMsgSender.Send();
    chain[count - 1]->TellLeader(1);
}

// Each technique a kind lends to the players holding its hands.
struct GrantedTechnique {
    int mSlot; // 0x9D-0xAF
    int mTechnique;
};
static GrantedTechnique sGranted[32][2] = {
    {{0, 0}, {0, 0}},       {{157, 12}, {0, 0}},    {{158, 43}, {159, 49}}, {{160, 52}, {0, 0}},
    {{161, 6}, {162, 11}},  {{163, 18}, {0, 0}},    {{164, 27}, {0, 0}},    {{0, 0}, {0, 0}},
    {{165, 65}, {166, 67}}, {{167, 38}, {0, 0}},    {{168, 25}, {169, 26}}, {{170, 42}, {0, 0}},
    {{0, 0}, {0, 0}},       {{0, 0}, {0, 0}},       {{0, 0}, {0, 0}},       {{0, 0}, {0, 0}},
    {{175, 41}, {162, 11}}, {{175, 41}, {162, 11}}, {{170, 42}, {0, 0}},    {{168, 25}, {169, 26}},
    {{0, 0}, {0, 0}},       {{0, 0}, {0, 0}},       {{165, 65}, {166, 67}}, {{171, 27}, {0, 0}},
    {{173, 30}, {0, 0}},    {{172, 27}, {0, 0}},    {{0, 0}, {0, 0}},       {{0, 0}, {0, 0}},
    {{160, 52}, {0, 0}},    {{0, 0}, {0, 0}},       {{0, 0}, {0, 0}},       {{0, 0}, {0, 0}},
};

static inline int FindTechnique(SPlayer* p, u8 id) {
    int n = *(int*)(p->m490 + 0x30);
    for (int i = 0; i < n; i++) {
        if (id == p->m490[i]) {
            return i;
        }
    }
    return -1;
}

// Works out the chain's shared resistances and the techniques its players
// lend each other, and tells each member (0x211).
void TellPlayer(SCreature* c, int cause) {
    if (c != ResolveFirst(c)) {
        HANG();
    }
    static const u32 kLead = 0x4000;
    static const u32 kFlagA = 0x40000;
    static const u32 kFlagB = 0x10000;
    static const u32 kFlagC = 0x1000;
    static const u32 kFlagD = 0x20000;
    u32 kept = 0;
    u32 all = 0;
    u32 lead = 0;
    SCreature* m = c;
    while (m) {
        if (m->mActive49) {
            m = m->GetLinked(1);
            continue;
        }
        switch (m->unk2) {
        case 0x10: // (listed, does nothing)
            break;
        case 0x1:
            kept |= (m->mResistFlags & 0x3F) << 7;
            break;
        case 0x14:
            lead |= kLead;
            break;
        case 0x1D:
            all |= kFlagA;
            break;
        case 0x16:
            all |= kFlagB;
            break;
        case 0x1F0:
            all |= kFlagB;
            break;
        case 0x1F1:
            all |= kFlagC;
            break;
        case 0x1F2:
            all |= kFlagD;
            break;
        }
        m = m->GetLinked(1);
    }
    u8 ids[PLAYER_GRANTS];
    s8 granted[PLAYER_GRANTS];
    int n = 0;
    for (int i = 0; i < PLAYER_GRANTS; i++) {
        granted[i] = 0;
    }
    for (SCreature* m = c->GetLinked(1); m; m = m->GetLinked(1)) {
        if (!m->mActive49 && (m->mType & 0x10)) {
            for (int j = 0; j < 2; j++) {
                GrantedTechnique* g = &sGranted[m->unk2 - 1][j];
                int slot = g->mSlot;
                if (slot) {
                    int tech = g->mTechnique;
                    if (FindTechnique((SPlayer*)c, tech) < 0) {
                        if (FindTechnique(WorldKeyB(m), tech) >= 0) {
                            granted[slot - 0x9D] = 1;
                        } else if (m->unk2 == 0x11 && j == 0) {
                            granted[slot - 0x9D] = 1;
                        }
                    }
                }
            }
        }
    }
    for (int i = 0; i < PLAYER_GRANTS; i++) {
        if (granted[i]) {
            ids[n++] = i + 0x9D;
        }
    }
    if (n > PLAYER_GRANTS) {
        HANG();
    }
    for (SCreature* m = c; m; m = m->GetLinked(1)) {
        SPlayer* p = (m->mType & 0x10) ? (SPlayer*)m : 0;
        if (p) {
            fn_2_22838(p->m490);
            if (c == p) {
                fn_2_2255C(p->m490, n, ids);
            }
            u32 flags = all;
            if (m == c) {
                flags = all | lead;
            }
            if (!p->mActive49) {
                u32 r = p->mResistFlags;
                flags = flags | (((r << 7) & 0x1F80) ^ kept) | (r & 0x7F);
            } else {
                flags = p->mResistFlags & 0x7F;
            }
            p->mResistFlags = flags;
            if (c == p) {
                HostSendEscaped(p);
                u16 id = p->mId;
                if (BeginHostMsg(0x211)) {
                    HostWriteU16(id);
                    HostWriteU32(flags);
                    HostWriteSize(n);
                    HostWriteData(ids, n);
                    HostWriteS8(cause);
                    EndHostMsg();
                }
            } else {
                u8 none[PLAYER_GRANTS]; // (the original sends an empty buffer of its own)
                HostSendEscaped(p);
                u16 id = p->mId;
                if (BeginHostMsg(0x211)) {
                    HostWriteU16(id);
                    HostWriteU32(flags);
                    HostWriteSize(0);
                    HostWriteData(none, 0);
                    HostWriteS8(cause);
                    EndHostMsg();
                }
            }
        }
    }
}

void SPlayer::V98() {
    while (true) {
    }
}

void SPlayer::OnKilled(s16 power) {
    mWaitingTurn = 0;
    SCreature::OnKilled(power);
}

void SPlayer::OnHpZero() {
    if (IsLukiKind() && WorldQuery2()) {
        PlayerCallBBFA0((SAccountPlayer*)this, 0);
    }
    OnEscaped();
    Halt(1, 0);
    SCreature::OnHpZero();
}

void SPlayer::Escape() {
    if (ActionId(this) != 1) {
        SetAction(new (this) StateSCreatureNormal);
    }
}

void SPlayer::UpdateMove() {
    u8 moved = 0;
    if (!m4EC || ActionId(this) == 2) {
        SCreature::UpdateMove();
        moved = 1;
    }
    if (!moved) {
        ShiftTrail();
    }
}

void SPlayer::VF8() {
    TickGround();
    if (mFollowers.mCount > 0) {
        TickFollowerTurn();
    }
    if (V70()) {
        TickPreBinders();
    }
}

u8 SPlayer::V58(void* area, const Vec2* to) {
    f32 radius = Base()->mRadius;
    if (((Camera*)area)->GetField() && V5C()) {
        Vec3 at;
        fn_80008E84(&at, to);
        if (!FieldBlocked(((Camera*)area)->GetField(), &at, Base()->mCells, 0x20, radius)) {
            return 0;
        }
    }
    return 1;
}

// The group (its hands' chain, or it and its followers) walks after its head.
void SPlayer::MoveGroup() {
    u8 linked = 0;
    if (V74() || V78()) {
        linked = 1;
    }
    if (linked) {
        SCreature* group[ZONE_SLOTS];
        int n = GetGroup(group);
        if (group[0] == this) {
            SCreature* ahead = group[n - 1];
            for (int i = 0; i < n; i++) {
                SPlayer* p = (group[i]->mType & 0x10) ? (SPlayer*)group[i] : 0;
                if (p) {
                    ahead = p->MoveFollowers(ahead);
                }
            }
        }
    } else if (mFollowers.mCount > 0) {
        MoveFollowers(this);
    }
}

SCreature* SPlayer::MoveFollowers(SCreature* ahead) {
    u8 still = 1;
    int n = CollectFollowers();
    for (int i = 0; i < n; i++) {
        m534[i]->RedirectMove(i, (int)ahead);
        if (m534[i]->mActionPending) {
            still = 0;
        }
        ahead = m534[i];
    }
    if (still) {
        m554 = 1;
    }
    return ahead;
}

// The followers that can walk after it, nearest first (m534).
int SPlayer::CollectFollowers() {
    int i;
    RingPairIter it = RingPairIter(&mFollowers, &mFollowers2);
    int n = 0;
    SCreature* found[8];
    while (it.mIndex < 8) {
        SCreature* c = it.Get();
        bool ok = !c->V4C()->IsActionBlocked();
        if (ok) {
            ok = c->mHp > 0;
        }
        if (ok) {
            ok = !c->CanGuard();
        }
        if (ok) {
            u8 near = (c->mType >> 5) & 1;
            if (near) {
                near = c->V70();
            }
            ok = !near;
        }
        if (ok) {
            bool linked = c->V74();
            if (!linked) {
                linked = c->V78();
            }
            ok = !linked;
        }
        if (ok) {
            ok = !(c->mFlags23 & 8);
        }
        if (ok) {
            ok = c->mNoWarp <= 0;
        }
        if (ok) {
            ActionStateSCreature* state = c->mActionStates.Cur();
            u8 busy = state != 0;
            if (busy) {
                busy = state->V18();
            }
            ok = !busy;
        }
        if (ok) {
            u16 kind = c->unk2;
            u8 statue = kind == 0x10E;
            if (!statue) {
                statue = kind == 0x10F;
            }
            ok = !statue;
        }
        if (ok) {
            found[n++] = c;
        }
        it.Next();
    }
    if (n == 0) {
        for (i = 0; i < 8; i++) {
            m534[i] = 0;
        }
        return 0;
    }
    if (m554 == 1) {
        for (i = 0; i < 8; i++) {
            m534[i] = 0;
        }
        m554 = 2;
    }
    int changed = n;
    for (i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (found[i] == m534[j]) {
                changed--;
                break;
            }
        }
    }
    if (changed) {
        for (i = 0; i < n; i++) {
            m534[i] = found[i];
        }
        for (i = 0; i < n; i++) {
            for (int j = i; j < n; j++) {
                f32 d = CreatureDistance(m534[j]->Base(), Base());
                if (CreatureDistance(m534[i]->Base(), Base()) > d) {
                    SCreature* t = m534[i];
                    m534[i] = m534[j];
                    m534[j] = t;
                }
            }
        }
    }
    return n;
}

void SPlayer::ResetFollowers() {
    m554 = 0;
}

void SPlayer::TouchFollowers() {
    if (m554 == 0) {
        m554 = 1;
    }
}

void SAccountPlayer::Equip(SItem* item, int notify) {
    if (!item) {
        HANG();
    }
    int slot = ItemSubtype(item->mId);
    if (!(item->mState & 1)) {
        SItem* old = PlayerEquipped(this, slot);
        if (old) {
            ((SEquipment*)old)->OnEquip(this, 0, notify != 0);
        }
        ((SEquipment*)item)->OnEquip(this, 1, notify != 0);
        if (notify) {
            mZone->Touch();
            u16 kind = item->mId;
            u16 iid = item->mNetId;
            u16 id = mId;
            if (BeginHostMsg(0x20B)) {
                HostWriteU16(id);
                HostWriteU16(iid);
                HostWriteU16(kind);
                HostWriteS8(1);
                HostWriteS8(notify == 2);
                EndHostMsg();
            }
        }
    }
}

void SAccountPlayer::Unequip(SItem* item, int notify) {
    if (item->mState & 1) {
        ((SEquipment*)item)->OnEquip(this, 0, notify != 0);
        if (notify) {
            SZone* zone = mZone;
            if (zone) {
                zone->Touch();
                u16 kind = item->mId;
                u16 iid = item->mNetId;
                u16 id = mId;
                if (BeginHostMsg(0x20B)) {
                    HostWriteU16(id);
                    HostWriteU16(iid);
                    HostWriteU16(kind);
                    HostWriteS8(0);
                    HostWriteS8(notify == 2);
                    EndHostMsg();
                }
            }
        }
    }
}

#ifdef MODULE_SERVER
// An item's equipment stats (as CMyPlayer_2.cpp has them; the server's
// copies of the accessors live here).
struct ItemStats {
    /* 0x00 */ u8 unk0[6];
    /* 0x06 */ s16 mAttack;  // weapons
    /* 0x08 */ s16 mDefense; // armour
    /* 0x0A */ s8 mForce;
    /* 0x0B */ s8 mAgility;
    /* 0x0C */ s8 mMind;
    /* 0x0D */ s8 mHit;      // to-hit bonus
    /* 0x0E */ s8 mEvade;
    /* 0x0F */ s8 mCritical; // critical-hit chance
    /* 0x10 */ u8 unk10[8];
};
static inline void CheckItem(int id) {
    if (id < 1 || id > 0x75) {
        while (true) {
        }
    }
}
#define STAT(id, f) (CheckItem(id), ((const ItemStats*)(gItemTable - 1))[(id)].f)
#endif

int SPlayer::GetHitBonus() {
    return SumEquipped(fn_2_476BC);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_476BC(int id) {
    return STAT(id, mHit);
}
#endif

int SPlayer::GetEvadeBonus() {
    return SumEquipped(fn_2_47714);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_47714(int id) {
    return STAT(id, mEvade);
}
#endif

int SPlayer::V24() {
    return SumEquipped(fn_2_4776C);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_4776C(int id) {
    return STAT(id, mForce);
}
#endif

int SPlayer::V28() {
    return SumEquipped(fn_2_477C4);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_477C4(int id) {
    return STAT(id, mAgility);
}
#endif

int SPlayer::V2C() {
    return SumEquipped(fn_2_4781C);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_4781C(int id) {
    return STAT(id, mMind);
}
#endif

int SPlayer::V30() {
    return SumEquipped(fn_2_47874);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_47874(int id) {
    return STAT(id, mAttack);
}
#endif

int SPlayer::V34() {
    return SumEquipped(fn_2_478C8);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_478C8(int id) {
    return STAT(id, mDefense);
}
#endif

int SPlayer::V38() {
    return SumEquipped(fn_2_4791C);
}
#ifdef MODULE_SERVER
extern "C" int fn_2_4791C(int id) {
    return STAT(id, mCritical);
}
#endif

int SPlayer::SumEquipped(int (*stat)(int id)) {
    int sum = 0;
    for (int i = 0; i < 3; i++) {
        SItem* item = PlayerEquipped((SAccountPlayer*)this, i);
        if (item) {
            sum += stat(item->mId);
        }
    }
    return sum;
}

void SPlayer::V154(u8* out) {
    for (int i = 0; i < 4; i++) {
        out[i] = 0xFF;
    }
}

void SPlayer::V158(const u8* look) {
}

bool SPlayer::V10C() const {
    if (mFlags48 != 0 || mHp <= 0 || V74() || m3C != 0 || mNoWarp > 0 || ActionId(this) == 2 || ActionId(this) == 9) {
        return 0;
    }
    return V114() != 8;
}

extern "C" u8 fn_2_B5118(const SCreature* player, const SCreature* monster);

// Whether it can bind the monster.
u8 SPlayer::V110(SCreature* other) {
    if (!(other->mType & 0x20)) {
        return 0;
    }
    if (!V10C() || !other->V10C()) {
        return 0;
    }
    if (fn_2_B5118(this, other)) {
        return 0;
    }
    return !SameTeam(this, other);
}

// The monsters binding it from near.
u8 SPlayer::V114() const {
    u8 count = 0;
    for (BindCursor it(&mBinders); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (entry.mKind == 1) {
            count++;
        }
    }
    return count;
}

static u8 HasBinderKind(const SPlayer* player, int mask);

u8 SPlayer::CanGuard() const {
    return HasBinderKind(this, 1);
}

static u8 HasBinderKind(const SPlayer* player, int mask) {
    for (BindCursor it(&player->mBinders); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (mask & entry.mKind) {
            return 1;
        }
    }
    return 0;
}

// The monsters binding it by any of the kinds in flags.
#pragma push
#pragma opt_common_subs off
SCreatureList SPlayer::GetWatchers(int flags) const {
    SCreatureList list;
    list.mCount = 0;
    for (BindCursor it(&mBinders); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (!mZone->Find(entry.mId)) {
            HANG();
        }
        BindEntry e = *it;
        if (flags & e.mKind) {
            BindEntry binder = *it;
            list.mItems[list.mCount++] = mZone->Find(binder.mId);
            if (list.mCount > SCreatureList::MAX) {
                HANG();
            }
        }
    }
    return list;
}
#pragma pop

extern "C" u8 fn_2_B5118(const SCreature* player, const SCreature* monster) {
    BindEntry key = {0, 1};
    key.mId = monster->mId;
    return FindBinder(((SPlayer*)player)->mBinders, key) >= 0;
}

u8 SameSide(CCreature* a, CCreature* b);
extern "C" {
void fn_2_A01CC(int a);
u8 fn_2_B53A8(SPlayer* p, SMonster* monster, int cause, u8 notify);
}
void GiftPrepare(SCreature* owner);

int SPlayer::Bind(SCreature* monster) {
    if (!monster) {
        HANG();
    }
    if (!SameSide(Base(), monster->Base())) {
        HANG();
    }
    if (!V110(monster)) {
        return 0;
    }
    if (!fn_2_B5118(this, monster)) {
        if (V130(monster)) {
            Unprebind(monster, 4);
        }
        if (mBinders.mCount == 8) {
            if (V114() >= 8) {
                HANG();
            }
            DropFarthestPreBinder();
        }
        BindEntry key = {0, 1};
        key.mId = monster->mId;
        if (AddBinder(mBinders, key)) {
            ((SMonster*)monster)->TakeTurn(this);
            OnBound(monster);
            return 1;
        }
    }
    return 0;
}

// A monster stops binding it (0x208).
#pragma push
#pragma opt_loop_invariants off
#pragma push
#pragma opt_propagation off
extern "C" u8 fn_2_B53A8(SPlayer* p, SMonster* monster, int cause, u8 notify) {
    if (!monster) {
        HANG();
    }
    BindEntry key = {0, 1};
    key.mId = monster->mId;
    BindIter it = FindIter(&p->mBinders, key);
    if (!it.IsEnd()) {
        if (it.mIndex >= it.mList->mCount) {
            HANG();
        }
        p->mBinders.Erase(it.mIndex);
        p->Unbound(monster, cause);
        monster->Leave(p, cause);
        p->mZone->PlayerAverage();
        if (notify) {
            p->mZone->Touch();
            u16 who = monster->mId;
            u16 id = p->mId;
            if (BeginHostMsg(0x208)) {
                HostWriteU16(id);
                HostWriteU16(who);
                EndHostMsg();
            }
        }
        p->mZone->PlayerAverage();
        return 1;
    }
    return 0;
}
#pragma pop
#pragma pop

// A monster binds it: its battle starts (0x260), waiting for its turn
// when the turn wait is over.
void SPlayer::OnBound(SCreature* monster) {
    if (!monster) {
        HANG();
    }
    if (GetStatus()->mState == 0x10) {
        GiftPrepare(this);
    }
    CreatureRef it;
    it.mCreature = 0;
    SlotA first;
    first.Set(this);
    it = *(CreatureRef*)&first;
    while (it.mCreature) {
        ((SlotA*)&it)->Get()->mActionPending = 0;
        it.Refresh();
    }
    if ((u8)V114() == 1) {
        SetSlot(6, 0);
        if (m165) {
            EndActing(true);
        }
        if (!lbl_804D6DA4 && mType == 0x8011 && monster->unk2 == 0x68) {
            fn_2_A01CC(0);
        }
        PlayerStop(this, 0);
        if (ActionId(this) == 3) {
            SetAction(new (this) StateSCreatureNormal);
        }
        u8 waiting = 0;
        if (IsTurnWaitDone()) {
            ActionStateSCreature* state = mActionStates.Cur();
            if (!(state ? state->V18() : false) && ActionId(this) != 0xB) {
                SetAction(new (this) StateSPlayerWaitTurn);
                waiting = 1;
            }
        }
        HostSendEscaped(this);
        u16 id = mId;
        if (BeginHostMsg(0x260)) {
            HostWriteU16(id);
            HostWriteS8(waiting);
            EndHostMsg();
        }
        if (!V4C()->IsActionBlocked()) {
            ActionStateSCreature* state = mActionStates.Cur();
            if (!(state ? state->V18() : false)) {
                m59E = monster->mId;
                if (monster) {
                    bool moved = 0;
                    if (mPos.x != monster->mPos.x || mPos.y != monster->mPos.y) {
                        moved = 1;
                    }
                    if (moved) {
                        f32 angle;
                        fn_800087E0(&angle, &mPos, &monster->mPos);
                        if (!(mFlags23 & 0x10)) {
                            mFacing = angle;
                        }
                    }
                }
                m5A0 = 1;
                return;
            }
        }
        m5A0 = 0;
    }
}

void SPlayer::Unbound(SCreature* monster, int cause) {
    if (!monster) {
        HANG();
    }
    if (!CanGuard()) {
        EndBattle(cause);
    }
}

void SPlayer::OnEscaped() {
    V11C(0);
    ReleasePreBinders(6);
}

SMonster* CreatureCallC7BAC(CCreature* c);

// Every monster binding it lets go (0x209).
void SPlayer::V11C(int cause) {
    bool bound = V114() != 0;
    BindList* list = &mBinders;
    for (int i = 0; i < list->mCount;) {
        BindEntry entry = (*list)[i];
        if (entry.mKind == 1) {
            BindEntry binder = (*list)[i];
            if (i >= list->mCount) {
                HANG();
            }
            mBinders.Erase(i);
            list = &mBinders;
            SCreature* c = mZone->Find(binder.mId);
            if (!c) {
                HANG();
            }
            CreatureCallC7BAC(c->Base())->Leave(this, cause);
        } else {
            if (i >= list->mCount) {
                HANG();
            }
            i++;
        }
    }
    if (bound) {
        EndBattle(cause);
        mZone->Touch();
        u16 id = mId;
        if (BeginHostMsg(0x209)) {
            HostWriteU16(id);
            EndHostMsg();
        }
    }
}

// Its battle is over.
void SPlayer::EndBattle(int cause) {
    ClearSlot(6);
    if (unk4A) {
        StopGuard(0);
    }
    if (mState40) {
        StopState40(0);
    }
    if (mWaitingTurn) {
        mWaitingTurn = 0;
    }
    if (m5AD) {
        m5AD = 0;
    }
    if (ActionId(this) == 0xB) {
        HostSendEscaped(this);
        u16 id = mId;
        if (BeginHostMsg(0x268)) {
            HostWriteU16(id);
            EndHostMsg();
        }
        Escape();
    }
    if (!m4EC && !HasQueuedAction()) {
        Behave();
    }
    if (ActionId(this) == 1) {
        SAccountPlayer* account = mType == 0x8011 ? (SAccountPlayer*)this : 0;
        if (account) {
            account->ShowGift();
        }
    }
}

SCreature* SPlayer::V120() const {
    SCreature* c = mZone->Find(m59E);
    if (c && c->mHp > 0 && fn_2_B5118(this, c)) {
        return c;
    }
    return 0;
}

u8 SPlayer::GetLookKind() {
    return m48D;
}

extern "C" void fn_2_B5D0C(SPlayer* p, u8 kind) {
    if (kind <= 2) {
        p->m48D = kind;
    }
}

// ---- Encounters: a player and a monster meet and are placed for battle.

f32 ReachDistance(CCreature* a, CCreature* b);
int CircleIntersect(Vec2* out1, Vec2* out2, const Vec2* c1, const Vec2* c2, f32 r1, f32 r2);
extern "C" {
f32 fn_8000874C(const Vec2* a, const Vec2* b); // distance (main.dol)
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance);
void fn_2_BCD7C(SPlayer* p, SMonster* m);
}
f32 NormalizeAngle(f32 angle);

// A predicate for SZone::Collect (as PhenomenonTransform.cpp has it).
struct SZone::FilterObj {
    virtual u8 Test(SCreature* creature) const = 0;
};
template <class T, int N>
struct TPtrArray {
    struct SortObj {
        virtual int Compare(T* a, T* b) const = 0;
    };
};

// The creatures nearer to the owner first.
struct NearerSortObj : public TPtrArray<SCreature, 65>::SortObj {
    NearerSortObj(SCreature* owner) : mOwner(owner) {}
    virtual int Compare(SCreature* a, SCreature* b) const;
    SCreature* mOwner;
};

// The enemies the owner could bind from where they stand.
struct EnemyBindableInPreBindDistanceFilterObj : public SZone::FilterObj {
    EnemyBindableInPreBindDistanceFilterObj(SCreature* owner) : mOwner(owner) {}
    virtual u8 Test(SCreature* creature) const;
    SCreature* mOwner;
};

// The steps of whether a creature can take part in an encounter.
static inline bool IsDead(SCreature* c) {
    return c->mHp <= 0;
}
static inline bool IsAlive(SCreature* c) {
    return !IsDead(c);
}
static inline bool CanAct(SCreature* c) {
    bool ok = 0;
    if (!c->V4C()->IsActionBlocked() && IsAlive(c)) {
        ok = 1;
    }
    return ok;
}
static inline bool CanActFree(SCreature* c) {
    bool ok = 0;
    if (CanAct(c) && !c->CanGuard()) {
        ok = 1;
    }
    return ok;
}
static inline bool IsLinked(SCreature* c) {
    bool linked = 0;
    if (c->V74() || c->V78()) {
        linked = 1;
    }
    return linked;
}
static inline bool CanActAlone(SCreature* c) {
    bool ok = 0;
    if (CanActFree(c) && !IsLinked(c)) {
        ok = 1;
    }
    return ok;
}
static inline bool IsWarpBlocked(SCreature* c) {
    return c->mNoWarp > 0;
}
static inline bool IsWarpFree(SCreature* c) {
    return !IsWarpBlocked(c);
}
static inline bool CanWarp(SCreature* c) {
    bool ok = 0;
    if (CanActAlone(c) && IsWarpFree(c)) {
        ok = 1;
    }
    return ok;
}
static inline bool IsBusy(SCreature* c) {
    bool busy = 0;
    ActionStateSCreature* state = c->mActionStates.Cur();
    if (state && state->V18()) {
        busy = 1;
    }
    return busy;
}
static inline bool CanMove(SCreature* c) {
    bool ok = 0;
    if (CanWarp(c) && !IsBusy(c)) {
        ok = 1;
    }
    return ok;
}
static inline bool IsStatue(SCreature* c) {
    bool statue = 0;
    if (c->unk2 == 0x10E || c->unk2 == 0x10F) {
        statue = 1;
    }
    return statue;
}
static inline bool CanEncounter(SCreature* c) {
    bool ok = 0;
    if (CanMove(c) && !IsStatue(c)) {
        ok = 1;
    }
    return ok;
}

static int Approach(SCreature* a, SCreature* b);
static int MeetBoth(SCreature* a, SCreature* b);
static int MeetBeside(SCreature* a, SCreature* b);
static u8 GatherAllies(SCreature* c, SCreatureList* list, u8 free, u8 first);
static int MeetAlly(SCreature* c, SCreature* other, u8 free);

static inline void AddTo(SCreatureList* list, SCreature* c) {
    list->mItems[list->mCount++] = c;
    if (list->mCount > SCreatureList::MAX) {
        HANG();
    }
}

// A and b meet: if they can be placed side by side they bind, and the
// others near each that are free join in.
extern "C" void fn_2_B5D20(SCreature* a, SCreature* b) {
    if (!b) {
        HANG();
    }
    if (!a->V110(b)) {
        return;
    }
    SCreatureList withA;
    withA.mCount = 0;
    SCreatureList withB;
    withB.mCount = 0;
    bool freeA = CanEncounter(a);
    bool freeB = CanEncounter(b);
    if (Approach(a, b) == 1) {
        AddTo(&withA, b);
        if ((u8)a->V114() == 1) {
            GatherAllies(a, &withA, freeA, 1);
        }
        if ((u8)b->V114() == 1) {
            GatherAllies(b, &withB, freeB, 0);
        }
        for (int i = 0; i < withA.mCount; i++) {
            SMonster* monster = CreatureCallC7BAC(withA[i]->Base());
            fn_2_BCD7C((SPlayer*)a, monster);
        }
        for (int i = 0; i < withB.mCount; i++) {
            fn_2_BCD7C(WorldKeyB(withB[i]), (SMonster*)b);
        }
    }
}

// Binds the player of the two to the monster.
#pragma push
#pragma optimization_level 1
int Meet(SCreature* a, SCreature* b) {
    SPlayer* p = (a->mType & 0x10) ? (SPlayer*)a : 0;
    SMonster* m;
    if (p) {
        m = CreatureCallC7BAC(b->Base());
    } else {
        p = WorldKeyB(b);
        m = CreatureCallC7BAC((CCreature*)a);
    }
    return p->Bind(m);
}
#pragma pop

// Brings a and b together, moving whichever can move.
static int Approach(SCreature* a, SCreature* b) {
    bool moveA = 0;
    CameraField* field = ((Camera*)a->mZone)->GetField();
    moveA = CanEncounter(a);
    bool moveB = CanEncounter(b);
    int met;
    if (moveA && moveB) {
        met = MeetBoth(a, b);
    } else if (moveA && !moveB) {
        met = MeetBeside(a, b);
    } else if (!moveA && moveB) {
        met = MeetBeside(b, a);
    } else {
        met = 0;
    }
    if (met) {
        return met;
    }
    if (ReachDistance(a->Base(), b->Base()) <= 2.0f && !field->IsBlocked(&a->mPos, &b->mPos) &&
        a->IsSpotClear(b, &a->mPos) && b->IsSpotClear(a, &b->mPos)) {
        met = Meet(a, b);
    }
    return met;
}

// Both walk halfway; failing that, one walks beside the other.
static int MeetBoth(SCreature* a, SCreature* b) {
    if (!CanEncounter(a)) {
        HANG();
    }
    if (!CanEncounter(b)) {
        HANG();
    }
    CameraField* field = ((Camera*)a->mZone)->GetField();
    if (!field) {
        return 0;
    }
    Vec2 pa = a->mPos;
    Vec2 pb = b->mPos;
    Vec2 oldA = pa;
    Vec2 oldB = pb;
    f32 half = fn_8000874C(&pa, &pb) / 2.0f;
    f32 angle;
    fn_800087E0(&angle, &pa, &oldB);
    fn_800088D0(&pa, &angle, (half - a->Base()->mRadius) - 1.0f);
    f32 angle2;
    fn_800087E0(&angle2, &pb, &oldA);
    fn_800088D0(&pb, &angle2, (half - b->Base()->mRadius) - 1.0f);
    a->mPos = pa;
    b->mPos = pb;
    if (a->IsSpotClear(b, &pa) && b->IsSpotClear(a, &pb) && !field->IsBlocked(&pa, &pb) &&
        !field->IsBlocked(&oldA, &pa) && !field->IsBlocked(&oldB, &pb)) {
        // Both spots are clear: meet there, or not at all (no side approach).
        int met = Meet(a, b);
        if (!met) {
            a->mPos = oldA;
            b->mPos = oldB;
        }
        return met;
    }
    a->mPos = oldA;
    b->mPos = oldB;
    int met = MeetBeside(a, b);
    if (!met) {
        met = MeetBeside(b, a);
    }
    return met;
}

// A walks to b's side, trying angles out from straight on.
static int MeetBeside(SCreature* a, SCreature* b) {
    CameraField* field = ((Camera*)a->mZone)->GetField();
    if (!field) {
        return 0;
    }
    Vec2 from = a->mPos;
    Vec2 to = b->mPos;
    f32 dir;
    f32 start, base, limit, distance, offset;
    f32 angle;
    fn_800087E0(&angle, &to, &from);
    offset = 0.0f;
    start = offset;
    base = angle;
    limit = 3.1415927f;
    distance = 2.0f + (a->Base()->mRadius + b->Base()->mRadius);
    while (offset < limit) {
        dir = NormalizeAngle(base + NormalizeAngle(offset));
        Vec2 at = to;
        fn_800088D0(&at, &dir, distance);
        a->mPos = at;
        if (a->IsSpotClear(b, &a->mPos) && b->IsSpotClear(a, &b->mPos) && !field->IsBlocked(&from, &at) &&
            !field->IsBlocked(&at, &to)) {
            int met = Meet(a, b);
            if (met) {
                return met;
            }
        }
        a->mPos = from;
        if (offset <= start) {
            offset = 0.08726647f - offset;
        } else {
            offset = -offset;
        }
    }
    return 0;
}

// The enemies near c that can join its encounter.
static u8 GatherAllies(SCreature* c, SCreatureList* list, u8 free, u8 first) {
    ((Camera*)c->mZone)->GetField();
    NearerSortObj order(c);
    EnemyBindableInPreBindDistanceFilterObj filter(c);
    ZoneTable table = c->mZone->Collect((CreaturePredicate*)&filter, (CreatureOrder*)&order);
    u8 found = 0;
    SCreature** p = (SCreature**)table.mSlots;
    SCreature** end = p + ZONE_SLOTS;
    if (!*p) {
        while (!*++p && p < end) {
        }
    }
    while (p < end) {
        if (!CanEncounter(*p)) {
            if (MeetAlly(c, *p, free) == 1) {
                AddTo(list, *p);
                found |= 1;
            }
        } else if (first && MeetBeside(*p, c) == 1) {
            AddTo(list, *p);
            found |= 1;
        }
        while (!*++p && p < end) {
        }
    }
    return found;
}

// An enemy that cannot move joins c: c steps between it and the one it fights.
#pragma push
#pragma opt_common_subs off
static int MeetAlly(SCreature* c, SCreature* other, u8 free) {
    if (!c->V114()) {
        HANG();
    }
    if (CanEncounter(other)) {
        HANG();
    }
    CameraField* field = ((Camera*)c->mZone)->GetField();
    Vec2 old = c->mPos;
    if (free && (u8)c->V114() == 1) {
        SCreatureList watchers = c->GetWatchers(1);
        if (watchers.mCount != 1) {
            HANG();
        }
        SCreature* w = watchers[0];
        Vec2 hit1;
        Vec2 hit2;
        f32 r = c->Base()->mRadius;
        int n = CircleIntersect(&hit1, &hit2, &w->mPos, &other->mPos, 2.0f + (w->Base()->mRadius + r),
                                2.0f + (other->Base()->mRadius + r));
        if (n > 0) {
            if (n == 1) {
                c->mPos = hit1;
            } else if (n == 2) {
                f32 d2 = fn_8000874C(&c->mPos, &hit2);
                if (fn_8000874C(&c->mPos, &hit1) < d2) {
                    c->mPos = hit1;
                } else {
                    c->mPos = hit2;
                }
            }
            if (c->IsSpotClear(other, &c->mPos) && other->IsSpotClear(c, &other->mPos) &&
                !field->IsBlocked(&old, &c->mPos) && !field->IsBlocked(&c->mPos, &other->mPos)) {
                int met = Meet(c, other);
                if (met) {
                    return met;
                }
            }
        }
        c->mPos = old;
    }
    if (ReachDistance(c->Base(), other->Base()) <= 2.0f && other->IsSpotClear(c, &other->mPos) &&
        !field->IsBlocked(&c->mPos, &other->mPos)) {
        return Meet(c, other);
    }
    return 0;
}
#pragma pop

int SPlayer::V128() const {
    if (mFlags48 != 0 || mHp <= 0 || mNoWarp > 0 || ActionId(this) == 2 || ActionId(this) == 9) {
        return 0;
    }
    return 1;
}

// Whether it can pre-bind the monster.
u8 SPlayer::V12C(SCreature* other) {
    if (!(other->mType & 0x20)) {
        return 0;
    }
    if (!V128() || !other->V128()) {
        return 0;
    }
    if (fn_2_B5118(this, other) || V130(other)) {
        return 0;
    }
    return !SameTeam(this, other);
}

u8 SPlayer::V70() const {
    return HasBinderKind(this, 2);
}

void SPlayer::SetTarget(u16 id) {
    if (CanGuard()) {
        SZone* zone = mZone;
        if (zone) {
            SCreature* c = zone->Find(id);
            if (c && (c->mType & 0x20) && c->mHp > 0 && fn_2_B5118(this, c)) {
                m59E = id;
            }
        }
    }
}

// Faces the monster it fights, choosing another when that one is gone.
void SPlayer::FaceTarget() {
    if (CanGuard() && !V4C()->IsActionBlocked()) {
        SCreature* c = mZone->Find(m59E);
        if (!c || c->mHp <= 0 || !fn_2_B5118(this, c)) {
            m59E = 0xFFFF;
            SCreatureList list(0);
            list = GetWatchers(1);
            for (int i = 0; i < list.mCount; i++) {
                if (list[i]->mHp > 0) {
                    m59E = list[i]->mId;
                    break;
                }
            }
        }
        SCreature* target = mZone->Find(m59E);
        if (target) {
            Face(target);
        }
    }
}

u8 SPlayer::CanMeetNow() {
    u8 ok = 0;
    if (!m4EC && !V74() && !V78() && V10C()) {
        ok = 1;
    }
    return ok;
}

// Walks the zone's monsters with the creature walk (ObjectIters00B71C.cpp).
struct KindIter {
    KindIter(void* table, int from, int count, int kind);
    void Next();

    SCreature** mBegin;
    SCreature** mEnd;
    SCreature** mCur;
    int mKind;
};

#ifdef MODULE_SERVER
#define MONSTER_FROM 0x23
#define MONSTER_COUNT 0x1E
#else
#define MONSTER_FROM 0x12
#define MONSTER_COUNT 0x1E
#endif

// Meets a monster that is near enough (within 3).
void SPlayer::FindEncounter() {
    if (m4EC) {
        HANG();
    }
    if (!V10C()) {
        HANG();
    }
    if (mFlags48 == 0) {
        SCreature* m;
        SCreature* found = 0;
        KindIter it = KindIter(mZone, MONSTER_FROM, MONSTER_COUNT, 0x8020);
        while (it.mCur < it.mEnd) {
            m = *it.mCur;
            if (V110(m) && (!CanGuard() || !m->CanGuard()) && ReachDistance(Base(), m->Base()) < 3.0f) {
                found = m;
            }
            it.Next();
        }
        if (found) {
            fn_2_B5D20(this, found);
        }
    }
}

bool SPlayer::V130(const SCreature* other) const {
    BindEntry key = {0, 2};
    key.mId = other->mId;
    return FindBinder(mBinders, key) >= 0;
}

// Stops pre-binding the monster.
#pragma push
#pragma opt_loop_invariants off
#pragma push
#pragma opt_common_subs off
void SPlayer::Unprebind(SCreature* monster, int cause) {
    if (!monster) {
        HANG();
    }
    if (!V130(monster)) {
        HANG();
    }
    BindEntry key = {0, 2};
    key.mId = monster->mId;
    RemovePreBinder(FindIter(&mBinders, key), cause);
}
#pragma pop
#pragma pop

void SMonsterLeft(SMonster* m, SCreature* player, int cause);

BindIter SPlayer::RemovePreBinder(BindIter it, int cause) {
    BindEntry entry = (*it.mList)[it.mIndex];
    if (entry.mKind != 2) {
        HANG();
    }
    BindEntry binder = (*it.mList)[it.mIndex];
    SMonster* monster = CreatureCallC7BAC(mZone->Find(binder.mId)->Base());
    if (it.mIndex >= it.mList->mCount) {
        HANG();
    }
    int index = it.mIndex;
    mBinders.Erase(index);
    int at = it.mIndex;
    OnUnprebound(monster, cause);
    SMonsterLeft(monster, this, cause);
    BindIter next(&mBinders);
    next.mIndex = at;
    return next;
}

void SPlayer::OnUnprebound(SCreature* monster, int cause) {
}

// Full: lets go of the pre-binder farthest from it.
void SPlayer::DropFarthestPreBinder() {
    SCreature* far = 0;
    SCreatureList list = GetWatchers(2);
    for (int i = 0; i < list.mCount; i++) {
        SMonster* m = CreatureCallC7BAC(list[i]->Base());
        if (CreatureDistance(Base(), m->Base()) > -1.0f) {
            far = m;
        }
    }
    if (far) {
        Unprebind(far, 3);
    }
}

// A monster starts pre-binding it.
extern "C" u8 fn_2_B7DA8(SPlayer* p, SCreature* monster) {
    if (!monster) {
        HANG();
    }
    if (!p->V12C(monster)) {
        return 0;
    }
    BindEntry key = {0, 2};
    key.mId = monster->mId;
    return AddBinder(p->mBinders, key);
}

extern "C" void fn_2_B7EDC(SPlayer* p, SCreature* monster, int cause) {
    if (!monster) {
        HANG();
    }
    p->Unprebind(monster, cause);
}

#pragma push
#pragma opt_propagation off
void SPlayer::ReleasePreBinders(int cause) {
    for (BindIter it(&mBinders); !it.IsEnd();) {
        BindEntry entry = *it;
        if (entry.mKind == 2) {
            it = RemovePreBinder(it, cause);
        } else {
            ++it;
        }
    }
}
#pragma pop

int ScriptRawOf(void* p);
struct ScriptValue {
    ScriptValue() {}
    static ScriptValue Make(int raw);
    int ToInt() const;
    int mRaw;
};

// A remote action reaches it (onHaveRemoteAction).
void SPlayer::V134(SCreature* helper) {
    if (!m4EC && ActionId(this) != 2) {
        if (mHp <= 0) {
            return;
        }
        if (VB8() && mParams.mSlots[2] != 4 && !ActConfused()) {
            ScriptValue arg = ScriptValue::Make(ScriptRawOf(helper->ScriptSelf()));
            CallMethod("onHaveRemoteAction", 1, (int)&arg);
        }
    }
}

// ---- Turns.

// Waits for the hands it asked for (StateSPlayerWaitConnectHands.cpp).
class StateSPlayerWaitConnectHands : public ActionStateSCreature {
public:
    StateSPlayerWaitConnectHands() { mPartner = 0; }
    virtual void Update(SCreature* owner);
    virtual void Enter(SCreature* owner);
    virtual void Exit(SCreature* owner);
    virtual int GetId();
    /* 0x4 */ int mPartner;
};

extern "C" {
u8 fn_2_CA5B4(SActionQueue* queue, u16 a, u16 b); // a turn is queued (placeholder)
}
u8 CriticalChance(CCreature* creature);

void SPlayer::Act(u16 target, int* kind) {
    if (CanGuard()) {
        SetTarget(target);
    }
    s8 count;
    SCreature* allies[ZONE_SLOTS];
    CollectTargetedAllies(&count, allies);
    u32 n;
    NotifyBinders(&n);
    if (n == 0) {
        V11C(2);
    }
    OnIdle();
    NotifyAllies(count, allies, (ActionKind*)kind);
    m5AD = 0;
    if (mFollowers.mCount > 0 && NoFollowerTurn()) {
        BA1E8();
        if (CanGuard()) {
            m5AD = 1;
        }
    }
    if (IsTurnWaitDone()) {
        SetAction(new (this) StateSPlayerWaitTurn);
    } else {
        EndTurnWait();
    }
}

bool SPlayer::VB8() {
    if (HasQueuedAction()) {
        return 0;
    }
    if (ActionId(this) == 0xB) {
        return 0;
    }
    return 1;
}

// A walk over a follower ring.
struct FollowerRingIter {
    FollowerRingIter(SCreatureRing4* ring) : mRing(ring), mIndex(0) {}
    ~FollowerRingIter() {} // (keeps it in memory, as the original)
    SCreature* Get() { return mRing->At(mIndex); }
    void Next() {
        if (mIndex < mRing->mCount) {
            mIndex++;
        }
    }
    SCreatureRing4* mRing;
    int mIndex;
};
static inline FollowerRingIter BeginFollowers(SCreatureRing4* ring) {
    return FollowerRingIter(ring);
}

// Whether its turn must still wait (a follower or the queue holds one).
u8 SPlayer::IsTurnWaitDone() {
    if (mFollowers.mCount > 0 && m5AD) {
        if (!NoFollowerTurn()) {
            return 1;
        }
        for (FollowerRingIter it(&mFollowers); it.mIndex < it.mRing->mCount; it.Next()) {
            if (((SPlayer*)it.Get())->mTurnFlag) {
                return 1;
            }
        }
    }
    SZone* zone = mZone;
    if (zone) {
        return fn_2_CA5B4(&zone->mActions, mId, mId);
    }
    return 0;
}

// Its turn is over (0x25F while it has m4EC).
void SPlayer::EndTurnWait() {
    FaceTarget();
    if (mHandsReady) {
        if (ActionId(this) != 0xA) {
            SetAction(new (this) StateSPlayerWaitConnectHands);
        }
    } else {
        Escape();
    }
    if (!m4EC && !CanGuard()) {
        Behave();
    }
    if (m4EC) {
        HostSendEscaped(this);
        u16 id = mId;
        if (BeginHostMsg(0x25F)) {
            HostWriteU16(id);
            EndHostMsg();
        }
    }
}

// The monsters binding it get their turn.
void SPlayer::NotifyBinders(u32* count) {
    if (CanGuard()) {
        BindList* list = &mBinders;
        *count = 0;
        for (int i = 0; i < list->mCount; i++) {
            BindEntry entry = (*list)[i];
            if (entry.mKind == 1) {
                BindEntry binder = (*list)[i];
                CCreature* c = (CCreature*)mZone->FindObject(binder.mId);
                if (c) {
                    (*count)++;
                    CreatureCallC7BAC(c)->OnActionTurn(this);
                }
            }
            if (i >= list->mCount) {
                HANG();
            }
        }
    }
}

// The pre-binders in reach get a turn; the others let go.
void SPlayer::OnIdle() {
    BindList copy = mBinders;
    for (BindCursor it(&copy); !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (entry.mKind == 2) {
            BindEntry binder = (*it.mList)[it.mIndex]; // (checked against the list)
            CCreature* c = (CCreature*)mZone->FindObject(binder.mId);
            if (c) {
                SMonster* m = CreatureCallC7BAC(c);
                if (!InReach(m)) {
                    Unprebind(m, 2);
                } else {
                    m->OnActionTurn(this);
                }
            }
        }
    }
}

void SPlayer::TickPreBinders() {
    if (!V70()) {
        m59C = 0;
    } else {
        m59C += mZone->mFrames;
        if (m59C >= 0x1E) {
            m59C = 0;
            OnIdle();
        }
    }
}

void SPlayer::ActFailed(u16 target) {
    Escape();
    if (m4EC) {
        HostSendEscaped(this);
        u16 id = mId;
        if (BeginHostMsg(0x25F)) {
            HostWriteU16(id);
            EndHostMsg();
        }
    }
}

void SPlayer::OnDamaged(SCreature* by, s16 amount, s16 power, u8* result, u8 show) {
    SCreature::OnDamaged(by, amount, power, result, show);
    PlayerStop(this, 0);
    if (unk2 == 0x11 && IsLowHp()) {
        WarnLowHp(power);
    }
}

// Its attack: with its weapon when it holds one and is well.
PhenomenonDamage* SPlayer::MakeAttack(s16 power, int a, int flags, int b) {
    u8 weapon = a;
    if (GetStatus()->mState != 0x21) {
        weapon = 0;
    }
    SWeapon* w = (SWeapon*)PlayerEquipped((SAccountPlayer*)this, 0);
    PhenomenonDamage* p;
    if (weapon && w) {
        u8 crit = CriticalChance(Base());
        p = w->MakeDamage(this, Base()->GetAttack(b), crit, power, flags);
    } else {
        p = new PhenomenonDamageNormal(1, (s16)Base()->GetAttack(b), power);
        p->SetCritical(CriticalChance(Base()));
        p->mDamageFlags = flags;
    }
    p->mSource = this;
    return p;
}

void AngleBetween(f32* angle, CCreature* from, CCreature* to);
u8 IsAngleNear(f32 a, f32 b, f32 range);
void PlayerEventEnd(SPlayer* p);
class StateSCreatureEvent;
StateSCreatureEvent* CreatureEvent(SCreature* creature);
extern "C" void fn_2_1E580(CCreature* c);
#ifdef MODULE_SERVER
#define PlayerInit490 fn_4_E7110
#else
#define PlayerInit490 fn_2_223B8
#endif
extern "C" void PlayerInit490(void* p, SCreature* owner, int a);

// Whether it gets away from the monsters binding it: by its agility
// against the fastest of them, better when none faces it, and with the
// escape charm (item 0x46).
// A monster kind's stats (kinds 0x27-0x147), as SMonster.cpp's StatsDirect.
static inline const MonsterStats& StatsDirect(int kind) {
    if (kind < 0x27 || kind > 0x147) {
        HANG();
    }
    return (gMonsterStats - 0x27)[kind];
}

u8 SPlayer::CanEscape(Angle* dir) {
    u8 unseen;
    s16 fastest = -1;
    unseen = 0;
    SCreatureList list = GetWatchers(1);
    for (int i = 0; i < list.mCount; i++) {
        SCreature* m = list[i];
        if (m) {
            if ((m->mType & 0x20) && ((const s8*)&StatsDirect(m->unk2))[1]) {
                return 0;
            }
            if (m->mParams.mSlots[2] != 4 && m->mParams.mSlots[2] != 3) {
                if ((u8)m->Base()->GetAgility() > fastest) {
                    fastest = (u8)m->Base()->GetAgility();
                }
                f32 angle;
                AngleBetween(&angle, Base(), m->Base());
                if (IsAngleNear(dir->value, angle, 0.7853982f)) {
                    unseen = 1;
                }
            }
        }
    }
    f32 chance = 1.0f;
    bool stunned = mParams.mSlots[3] == 5;
    if (fastest != -1) {
        if (unseen) {
            chance = (stunned ? 0.8 : 0.0) + (f32)((u8)Base()->GetAgility() - (u8)fastest) / 100.0f;
        } else {
            chance = (stunned ? 1.0 : 0.5) + (f32)((u8)Base()->GetAgility() - (u8)fastest) / 100.0f;
        }
    }
    if (V48() && V48()[1] == 0x46) {
        chance += 0.5f;
    }
    return fn_8001A790(&lbl_801ACAA4, chance) != 0;
}

u16* SPlayer::V48() {
    return (u16*)m4D8;
}

// Walks to a point unless that leaves its hands' leader too far behind.
u8 SPlayer::VE0(Vec2* to) {
    SCreature* leader = GetHandsLeader();
    if (leader && fn_8000874C(to, &leader->mPos) > 14.0f) {
        return 0;
    }
    return SCreature::VE0(to);
}

SCreature* SPlayer::GetHandsLeader() {
    return 0;
}

// The last monster binding it escaped: it escapes too.
void SPlayer::OnWatchedEscaped(SCreature* who) {
    if ((u8)V114() == 1) {
        if (mHp > 0 && ActionId(this) == 1) {
            SetAction(new (this) StateSPlayerEscaped);
        } else if (ActionId(this) == 0xB) {
            mWaitingTurn = 0;
            SetAction(new (this) StateSPlayerEscaped);
        }
    }
}

void SPlayer::OnRevive(int a) {
    SCreature::OnRevive(a);
    if (ActionId(this) != 2) {
        PlayerEventEnd(this);
    }
}

void SPlayer::VEC(u32 kind) {
    SCreature::VEC(kind);
}

void SPlayer::VF0(u32 kind) {
    SCreature::VF0(kind);
}

void SPlayer::SetPowerTo(int power) {
    SCreature::SetPowerTo(power);
    if (m4EC) {
        HostSendEscaped(this);
        s16 value = mPower;
        u16 id = mId;
        if (BeginHostMsg(0x25E)) {
            HostWriteU16(id);
            HostWriteS16(value);
            EndHostMsg();
        }
    }
}

// Its stats changed: keeps its HP and power in step with the maxima.
void SPlayer::VA0() {
    int maxPower = Base()->GetMaxPower();
    s16 maxHp = Base()->GetMaxHp();
    Base()->ApplyStats();
    s16 hp = mHp;
    if (Base()->GetMaxHp() > maxHp) {
        hp += Base()->GetMaxHp() - maxHp;
    } else if (mHp > Base()->GetMaxHp()) {
        hp = Base()->GetMaxHp();
    }
    SetHp(hp);
    if (Base()->GetMaxPower() > maxPower) {
        mPower += Base()->GetMaxPower() - maxPower;
    } else if (mPower > Base()->GetMaxPower()) {
        mPower = Base()->GetMaxPower();
    }
    PlayerInit490(m490, this, 0);
    u8 tell = 0;
    if (unk2 == 1 && unk14 >= 10 && !(mResistFlags & 0x3F)) {
        tell = 1;
        mResistFlags |= 1 << fn_8001A830(&lbl_801ACAA4, 0, 5);
    }
    u8 linked = 0;
    if (V74() || V78()) {
        linked = 1;
    }
    if (linked) {
        tell = 1;
    }
    if (tell) {
        TellLeader(1);
    }
}

u8 SPlayer::V144(void* thread, int priority) {
    if (ActionId(this) != 2 || *(int*)((u8*)CreatureEvent(this) + 0x10) < priority) {
        PlayerStop(this, 0);
        mWaitingTurn = 0;
    }
    return SCreature::V144(thread, priority);
}

void SPlayer::OnAsk(SCreature* asker) {
    if ((mType == 0x8011 && !m4EC) || mType == 0x8014) {
        if (m165) {
            EndActing(true);
        }
        SCreature::OnAsk(asker);
    }
}

// An event lets it go: its look and speed come back (0x1CD, 0x1F8).
#ifndef MODULE_SERVER
static inline void SendSpeed(SPlayer* p) {
    f32 speed = p->m30;
    u16 id = p->mId;
    if (BeginHostMsg(0x1F8)) {
        HostWriteU16(id);
        HostWriteFloat(speed);
        EndHostMsg();
    }
}
#endif

void PlayerEventLeave(SPlayer* p) {
    if ((p->mType != 0x8014 || p->mLeader) && !(p->mFlags48 & 8)) {
        SZone* zone = p->mZone;
        if (!zone) {
            HANG();
        }
        zone->Touch();
        if (!*((s8*)p->mZone + ZONE_EVENT_FLAG)) {
            p->unk21 &= ~0x10;
            u16 id = p->mId;
            if (BeginHostMsg(0x1CD)) {
                HostWriteU16(id);
                HostWriteS8(0);
                EndHostMsg();
            }
        }
        p->mFlags22 &= ~4;
        p->mFlags21 &= ~0x80;
        fn_2_1E580(p->Base());
        p->m44 = 0xFF;
        p->m161 = -1;
        // Its speed (0x1F8); the modules order the reads differently.
#ifdef MODULE_SERVER
        u16 id = p->mId;
        f32 speed = p->m30;
        if (BeginHostMsg(0x1F8)) {
            HostWriteU16(id);
            HostWriteFloat(speed);
            EndHostMsg();
        }
#else
        SendSpeed(p);
#endif
    }
}

// ---- Warp lists and followers.

u8 RangeFilterRejects(void* filter, void* obj);
int ScriptObjStop(ScriptObj* obj);
void CreatureEventBegin(SCreature* creature, int a);
struct ScriptManager;
extern ScriptManager* gScriptManager;
class StateSCreatureEvent : public ActionStateSCreature {
public:
    ScriptObj* GetScript();
    s8& m15() { return *(s8*)((u8*)this + 0x15); }
};

// Not moving (MoveAlgorithmNull.cpp).
class MoveAlgorithmNull : public MoveAlgorithm {
public:
    MoveAlgorithmNull(SCreature* owner) : MoveAlgorithm(owner) {}
    virtual void Enter();
    virtual void Update();
    virtual int V14();
};
// Following a leader (MoveAlgorithmFollow.cpp).
class MoveAlgorithmFollow : public MoveAlgorithm {
public:
    MoveAlgorithmFollow(SCreature* owner, SCreature* leader);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual int V14();

    /* 0x18 */ u8 m18[0x24 - 0x18];
};

#ifdef MODULE_SERVER
#define ZONE_EVENT_ON 0x524
#define ZONE_EVENT_THREAD 0x52C
#else
#define ZONE_EVENT_ON 0x4E4
#define ZONE_EVENT_THREAD 0x4EC
#endif

// It joins a warp list: whatever it does stops, and the ones it holds or
// follows that stay behind let go.
void SPlayer::V15C(List10C* list) {
    int kind = *(int*)((u8*)list + 0x18);
    m4FC = 1;
    SCreature* leader = mLeader;
    if (leader && !RangeFilterRejects(list, leader)) {
        fn_2_B993C(this);
    }
    SCreature* c = GetLinked(1);
    if (c && !RangeFilterRejects(list, c)) {
        c->Halt(1, 0);
    }
    c = GetLinked(0);
    if (c && !RangeFilterRejects(list, c)) {
        c->Halt(1, 0);
    }
    SZone* zone = mZone;
    if (zone) {
        OnEscaped();
        if (zone->MapId() == 0xCB) {
            SetFlag22x10(0);
        }
    }
    if (ActionId(this) == 2) {
        ((StateSCreatureEvent*)CreatureEvent(this))->m15() = 1;
        StartMove(new (this) MoveAlgorithmNull(this));
        ScriptObj* script = ((StateSCreatureEvent*)CreatureEvent(this))->GetScript();
        if (script && script != (ScriptObj*)gScriptManager) {
            ScriptObjStop(script);
        } else {
            V14C();
        }
    }
    if (m165) {
        EndActing(true);
    }
    PlayerStop(this, 0);
    GiftPrepare(this);
    mWaitingTurn = 0;
    SetAction(0);
    if (kind == 3) {
        SetAction(0);
    }
    fn_2_B9EAC(this);
}

void SPlayer::V160(List10C* list) {
    CreatureEventBegin(this, 1);
    unk21 &= ~0x10;
    mFlags22 &= ~4;
    unk21 &= ~0x20;
    m4FC = 0;
    mActionPending = 0;
}

void SPlayer::V164(List10C* list) {
    m4F0 = mPos;
    m4F8 = mFacing;
    if (*(int*)((u8*)list + 0x18) == 2) {
        SCondition* c = &mParams;
        c->ClearAll();
        c->ShowCC1C0();
    } else {
        PlayerEventLeave(this);
    }
}

void SPlayer::V168() {
    Escape();
    SZone* zone = mZone;
    if (*(int*)((u8*)zone + ZONE_EVENT_ON)) {
        V144(*(void**)((u8*)zone + ZONE_EVENT_THREAD), 100000);
    }
    if (mZone->MapId() == 0xCB) {
        SetFlag22x10(1);
    }
}

// A creature starts following it (0x1FD).
u8 SPlayer::AddFollower(SCreature* c) {
    if ((u32)mFollowers.mCount >= 4) {
        return 0;
    }
    if (((SPlayer*)c)->V170(this)) {
        if ((u32)mFollowers.mCount < 4) {
            u32 j = mFollowers.mHead + mFollowers.mCount;
            if (j >= 4) {
                j -= 4;
            }
            mFollowers.mItems[j] = c;
            mFollowers.mCount++;
        }
        HostSendEscaped(this);
        u16 id = c->mId;
        if (BeginHostMsg(0x1FD)) {
            HostWriteU16(id);
            HostWriteS8(1);
            EndHostMsg();
        }
        return 1;
    }
    return 0;
}

bool SPlayer::FollowersFull() {
    return (u32)mFollowers.mCount >= 4;
}

static inline u8 RingRemove(SCreatureRing4* ring, SCreature* c) {
    int n = ring->mCount;
    u32 j = ring->mHead;
    for (; n > 0; n--) {
        if (ring->mItems[j] == c) {
            break;
        }
        if (++j >= 4) {
            j = 0;
        }
    }
    if (n <= 0) {
        return 0;
    }
    n--;
    ring->mCount--;
    for (; n > 0; n--) {
        u32 k = j + 1;
        if (k >= 4) {
            k = 0;
        }
        ring->mItems[j] = ring->mItems[k];
        j = k;
    }
    return 1;
}

extern "C" void fn_2_B9C38(SPlayer* follower, SPlayer* leader);

// A follower stops following it (0x1FD).
void SPlayer::RemoveFollower(SCreature* c) {
    if (!RingRemove(&mFollowers, c)) {
        HANG();
    }
    fn_2_B9C38((SPlayer*)c, this);
    HostSendEscaped(this);
    u16 id = c->mId;
    if (BeginHostMsg(0x1FD)) {
        HostWriteU16(id);
        HostWriteS8(0);
        EndHostMsg();
    }
}

extern "C" void fn_2_B98EC(SPlayer* p) {
    while (p->mFollowers.mCount > 0) {
        p->RemoveFollower(p->mFollowers.mItems[p->mFollowers.mHead]);
    }
}

// It stops following its leader.
extern "C" void fn_2_B993C(SPlayer* p) {
    if (p->mLeader) {
        p->StartMove(new (p) MoveAlgorithmNull(p));
        ((SPlayer*)p->mLeader)->EraseFollower(p);
        p->mLeader = 0;
    }
}

static inline int FollowerIndex(SCreatureRing4* ring, SCreature* c) {
    int i = 0;
    for (FollowerRingIter it(ring); it.mIndex < it.mRing->mCount; it.Next(), i++) {
        if (it.Get() == c) {
            return i;
        }
    }
    return -1;
}

int SPlayer::FindFollower(SCreature* c) {
    if (mFollowers.mCount > 0) {
        return FollowerIndex(&mFollowers, c);
    }
    return -1;
}

void SPlayer::EraseFollower(SCreature* c) {
    if (!RingRemove(&mFollowers, c)) {
        HANG();
    }
    HostSendEscaped(this);
    u16 id = c->mId;
    if (BeginHostMsg(0x1FD)) {
        HostWriteU16(id);
        HostWriteS8(0);
        EndHostMsg();
    }
}

u8 CanFollowAlone(SPlayer* p, SCreature* leader);

// It starts following leader.
u8 SPlayer::V170(SCreature* leader) {
    if (m48D == 1 && !CanFollowAlone(this, leader)) {
        return 0;
    }
    if (!mLeader) {
        mLeader = leader;
        SCreature* c = GetLinked(0);
        if (c && c != leader) {
            Halt(1, 0);
        }
        StartMove(new (this) MoveAlgorithmFollow(this, leader));
        return 1;
    }
    return 0;
}

// It stops following leader (and may open its gift).
extern "C" void fn_2_B9C38(SPlayer* follower, SPlayer* leader) {
    if (follower->mLeader == leader) {
        if (ActionId(follower) == 1 && !follower->CanGuard()) {
            SAccountPlayer* account = follower->mType == 0x8011 ? (SAccountPlayer*)follower : 0;
            if (account) {
                account->ShowGift();
            }
        }
        follower->StartMove(new (follower) MoveAlgorithmNull(follower));
        follower->mLeader = 0;
    }
}

// Whether the two may travel together (on the server, when either can
// jump to the other).
u8 CanFollowCheck(SCreature* a, SCreature* b) {
#ifdef MODULE_SERVER
    SAccountPlayer* pa = a->mType == 0x8011 ? (SAccountPlayer*)a : 0;
    SAccountPlayer* pb = b->mType == 0x8011 ? (SAccountPlayer*)b : 0;
    if (!pa || !pb || pa->CanJumpTo(pb)) {
        return 1;
    }
    return pb->CanJumpTo(pa) != 0;
#else
    return 1;
#endif
}

u8 CanFollowAlone(SPlayer* p, SCreature* leader) {
    return CanFollowCheck(p, leader);
}

// The ring of creatures following it from the second ring (+0x51C).
void PushFollower(SCreature* leader, SCreature* c) {
    SPlayer* p = (SPlayer*)leader;
    if ((u32)p->mFollowers2.mCount >= 4) {
        HANG();
    }
    if ((u32)p->mFollowers2.mCount < 4) {
        u32 j = p->mFollowers2.mHead + p->mFollowers2.mCount;
        if (j >= 4) {
            j -= 4;
        }
        p->mFollowers2.mItems[j] = c;
        p->mFollowers2.mCount++;
    }
}

#pragma push
#pragma opt_propagation off
void EraseFollower(SCreature* leader, SCreature* c) {
    SPlayer* p = (SPlayer*)leader;
    if (FollowerIndex(&p->mFollowers2, c) == -1) {
        HANG();
    }
    RingRemove(&p->mFollowers2, c);
}
#pragma pop

// Its second-ring followers stop.
extern "C" void fn_2_B9EAC(SPlayer* p) {
    while (p->mFollowers2.mCount > 0) {
        SCreature* c = p->mFollowers2.mItems[p->mFollowers2.mHead];
        c->SetMove(new (p) MoveAlgorithmNull(p));
    }
    if (p->mFollowers2.mCount != 0) {
        HANG();
    }
}

u8 SPlayer::TakeFollowerTurn() {
    if (!V74() && StartActionTurn()) {
        mTurnFlag = 1;
        return 1;
    }
    return 0;
}

// Its script acts for the turn (onActionTurn).
u8 SPlayer::StartActionTurn() {
    if (mHp <= 0 || ActionId(this) == 2) {
        return 0;
    }
    if (!VB8()) {
        return 0;
    }
    if (!CanGuard() && mParams.mSlots[2] == 4) {
        return 0;
    }
    if (ActConfused()) {
        return 1;
    }
    ScriptValue arg;
    arg.mRaw = -1;
    CallMethod("onActionTurn", 1, (int)&arg);
    return HasQueuedAction() != 0;
}

u8 SPlayer::AnyBinderV64(SCreature* other) {
    SCreatureList list = GetWatchers(1);
    int i;
    int n = list.mCount;
    for (i = 0; i < n; i++) {
        if (list[i]->V64(other)) {
            return 1;
        }
    }
    return 0;
}

// Every 150 frames without a follower's turn, the fastest takes one.
void SPlayer::TickFollowerTurn() {
    if (NoFollowerTurn()) {
        mIdleTime += mZone->mFrames;
        if (mIdleTime >= 0x96) {
            mIdleTime = 0;
            BA1E8();
        }
    }
}

void SPlayer::BA1E8() {
    if (mFollowers.mCount <= 0) {
        HANG();
    }
    if (NoFollowerTurn()) {
        SortedFollowers sorted(this);
        mTurnFollower = sorted.Get();
        m5A4 = 0xF;
    }
}

u8 SPlayer::NoFollowerTurn() {
    if (mFollowers.mCount <= 0) {
        HANG();
    }
    return mTurnFollower == 0;
}

// Passes the follower turn on to the next follower when this one's time is up.
#pragma push
#pragma opt_propagation off
void SPlayer::NextFollowerTurn() {
    if (!NoFollowerTurn() && (m5A4 < 0 || (m5A4 -= mZone->mFrames) <= 0)) {
        SCreature* next = 0;
        SortedFollowers sorted(this);
        while (sorted.mIndex < sorted.mRingPtr->mCount) {
            if (sorted.Get() == mTurnFollower) {
                if (((SPlayer*)mTurnFollower)->TakeFollowerTurn()) {
                    if (sorted.mIndex < sorted.mRingPtr->mCount) {
                        sorted.mIndex++;
                    }
                    if (sorted.mIndex < sorted.mRingPtr->mCount) {
                        next = sorted.Get();
                    }
                    break;
                }
                // this follower can't act: offer the turn to the next one now
                if (sorted.mIndex < sorted.mRingPtr->mCount) {
                    sorted.mIndex++;
                }
                if (sorted.mIndex < sorted.mRingPtr->mCount) {
                    mTurnFollower = sorted.Get();
                }
                continue;
            }
            if (sorted.mIndex < sorted.mRingPtr->mCount) {
                sorted.mIndex++;
            }
        }
        // the last follower's turn ends the round: none is pending
        mTurnFollower = next;
        m5A4 = 0xF;
    }
}
#pragma pop

int AgilityDelay(SCreature* creature);
struct ScriptObject;
ScriptObject* ScriptObjArrayAlloc(void* pool);
void SetScriptElement(ScriptObject* obj, int index, ScriptValue value);
ScriptValue GetScriptSlot(ScriptObject* obj, int index);
void ScriptCall11E770(ScriptObject* obj);
extern "C" u8 fn_2_CA618(SActionQueue* queue, u16 id, int count, const u16* ids);

// The group of hands-holding creatures (ChainGather0BDD60.cpp). The ring has
// a constructor and the iterator part is a base: the original copies a
// ChainRing member by member (the pair, the five slots, head and count),
// not as one 36-byte block.
struct ChainCreature;
struct ChainRing5 {
    ChainRing5() {}
    SCreature* At(int i) {
        if (i >= (int)mCount) {
            HANG();
        }
        u32 j = mHead + i;
        if (j >= 5) {
            j -= 5;
        }
        return mItems[j];
    }
    SCreature* mItems[5];
    u32 mHead;
    u32 mCount;
};
struct ChainIter {
    ChainRing5* mIter;
    int mIterIndex;
};
struct ChainRing : ChainIter {
    void Gather(ChainCreature* c);
    ChainRing5 mRing;
};

#ifdef MODULE_SERVER
#define ZONE_SCRIPT_POOL 0x22748
#else
#define ZONE_SCRIPT_POOL 0x22708
#endif

// Tells the followers in turn of their group's trouble.
#pragma push
#pragma optimization_level 2
#pragma push
#pragma opt_propagation off
void SPlayer::TickTrouble() {
    if (mFollowers.mCount <= 0) {
        HANG();
    }
    SCreature* c = 0;
    SortedFollowers first(this);
    while (first.mIndex < first.mRingPtr->mCount) {
        c = first.Get();
        break;
    }
    if (!c) {
        HANG();
    }
    if (!AnyChainSlotElapsed(AgilityDelay(c))) {
        mTroubled = 0;
        return;
    }
    if (!mTroubled || (mTroubleTime -= mZone->mFrames, mTroubleTime <= 0)) {
        // tell the follower after the last one told, wrapping to the first
        SortedFollowers sorted(this);
        while (sorted.mIndex < sorted.mRingPtr->mCount) {
            if (sorted.Get() == mTroubled) {
                if (sorted.mIndex < sorted.mRingPtr->mCount) {
                    sorted.mIndex++;
                }
                if (sorted.mIndex < sorted.mRingPtr->mCount) {
                    c = sorted.Get();
                    break;
                }
            }
            if (sorted.mIndex < sorted.mRingPtr->mCount) {
                sorted.mIndex++;
            }
        }
        ((SPlayer*)c)->TellTrouble();
        mTroubled = c;
        mTroubleTime = 0;
    }
}
#pragma pop
#pragma pop

u8 SPlayer::AnyChainSlotElapsed(int extra) {
    ChainRing chain;
    chain.Gather((ChainCreature*)this);
    ChainRing it = chain;
    while (it.mIterIndex < (int)it.mIter->mCount) {
        if (it.mIter->At(it.mIterIndex)->AnySlotElapsed(extra)) {
            return 1;
        }
        if (it.mIterIndex < (int)it.mIter->mCount) {
            it.mIterIndex++;
        }
    }
    return 0;
}

// The group members in trouble that are not already queued.
void SPlayer::CollectTroubled(ScriptObject* list) {
    int count = 0;
    int k = 0;
    u16 ids[5];
    ChainRing chain;
    chain.Gather((ChainCreature*)this);
    ChainRing it = chain;
    while (it.mIterIndex < (int)it.mIter->mCount) {
        count++;
        ids[k++] = it.mIter->At(it.mIterIndex)->mId;
        if (it.mIterIndex < (int)it.mIter->mCount) {
            it.mIterIndex++;
        }
    }
    int n = 0;
    if (AnySlotElapsedFor(this) && !fn_2_CA618(&mZone->mActions, mId, count, ids)) {
        n = 1;
        SetScriptElement(list, 0, ScriptValue::Make(ScriptRawOf(ScriptSelf())));
    }
    if (mLeader) {
        ChainRing chain2;
        chain2.Gather((ChainCreature*)this);
        ChainRing it2 = chain2;
        while (it2.mIterIndex < (int)it2.mIter->mCount) {
            SCreature* m = it2.mIter->At(it2.mIterIndex);
            if (this != m && CreatureDistance(Base(), m->Base()) < 36.0f && m->AnySlotElapsedFor(this) &&
                !fn_2_CA618(&mZone->mActions, m->mId, count, ids)) {
                SetScriptElement(list, n++, ScriptValue::Make(ScriptRawOf(m->ScriptSelf())));
            }
            if (it2.mIterIndex < (int)it2.mIter->mCount) {
                it2.mIterIndex++;
            }
        }
    }
}

// A follower hears of its group's trouble (onFellowHaveTrouble).
// A script list's count (slot 0), read through an inline: its temporary
// sits below the caller's own, as in the original.
static inline int ScriptCountOf(ScriptObject* list) {
    return GetScriptSlot(list, 0).ToInt();
}

u8 SPlayer::TellTrouble() {
    if (m4EC) {
        HANG();
    }
    if (!mLeader) {
        HANG();
    }
    if (mHp <= 0 || ActionId(this) == 2 || V4C()->IsActionLocked()) {
        return 0;
    }
    ScriptObject* list = ScriptObjArrayAlloc((u8*)mZone + ZONE_SCRIPT_POOL);
    if (!list) {
        HANG();
    }
    CollectTroubled(list);
    if (ScriptCountOf(list) > 0 && VB8()) {
        ScriptValue arg = ScriptValue::Make(ScriptRawOf(list));
        CallMethod("onFellowHaveTrouble", 1, (int)&arg);
        ScriptCall11E770(list);
        return 1;
    }
    ScriptCall11E770(list);
    return 0;
}

#ifdef MODULE_SERVER
// The monsters near it that are wandering walk toward it (unk_09E528).
extern "C" void fn_4_2BFD8(SPlayer* p) {
    KindIter it = KindIter(p->mZone, MONSTER_FROM, MONSTER_COUNT, 0x8020);
    while (it.mCur < it.mEnd) {
        SCreature* m = *it.mCur;
        bool ok = !m->V4C()->IsActionBlocked();
        if (ok) {
            ok = m->mHp > 0;
        }
        if (ok) {
            ok = !m->CanGuard();
        }
        if (ok) {
            u8 near = (m->mType >> 5) & 1;
            if (near) {
                near = m->V70();
            }
            ok = !near;
        }
        if (ok) {
            bool linked = m->V74();
            if (!linked) {
                linked = m->V78();
            }
            ok = !linked;
        }
        if (ok) {
            ok = !(m->mFlags23 & 8);
        }
        if (ok) {
            ok = m->mNoWarp <= 0;
        }
        if (ok) {
            ActionStateSCreature* state = m->mActionStates.Cur();
            u8 busy = state != 0;
            if (busy) {
                busy = state->V18();
            }
            ok = !busy;
        }
        if (ok) {
            u16 kind = m->unk2;
            u8 statue = kind == 0x10E;
            if (!statue) {
                statue = kind == 0x10F;
            }
            ok = !statue;
        }
        if (ok) {
            int kind = m->mMove->V14();
            if ((kind == 5 || kind == 4) && ReachDistance(p->Base(), m->Base()) < 50.0f) {
                m->SetMove(new (m) MoveAlgorithmTowardCreature(m, p, 50.0f, 0.5f));
            }
        }
        it.Next();
    }
}
#endif

// Which of the seven jump points' maps it has visited (0x262).
#define gVisitedMaps sMarked // SZoneManager.cpp
extern BitArray<0x146> gVisitedMaps;
extern const ZonePoint gJumpPoints[];

// (Cleared twice: the constructor and the caller both store the zero.)
struct JumpBits : BitArray<7> {
    JumpBits() { Clear(); }
};

void SPlayer::SendJumpPoints(s8 a) {
    JumpBits bits;
    bits.Clear();
    if (mZone) {
        for (u32 i = 0; i < 7; i++) {
            if (gVisitedMaps.Get(gJumpPoints[i].mMap)) {
                bits.Set(i, 1);
            }
        }
        HostSendEscaped(this);
        u16 id = mId;
        s8* data = bits.mBits;
        if (BeginHostMsg(0x262)) {
            HostWriteU16(id);
            HostWriteS8(a);
            HostWriteData(data, 1);
            EndHostMsg();
        }
    }
}

// ---- The saved state, and the frame.

extern "C" {
void fn_8001878C(mpsStream* s, void* out, u32 size); // reads bytes (main.dol)
void fn_800187B8(mpsStream* s, void* out, u32 size);
int fn_2_229F8(const u8* ids);              // the number of techniques in a saved list
void fn_2_22884(void* list, u8* out);       // saves a technique list
void fn_2_BDB0(void* slots, mpsStream* s);  // saves the equipment slots
void fn_2_110970(SBag* bag);                // (SBackpack.cpp)
void fn_2_110DE8(SBag* bag, mpsStream* out);
void fn_2_110EE4(SBag* bag, mpsStream* in);
}
void HostBE20(s8* slots, void* s);
void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to);

void SPlayer::V174(mpsStream* s) {
    fn_8001878C(s, mName, 0xD);
    s->ReadU16((u16*)&unk6[6]);
    s->ReadU16((u16*)&mHp);
    s->ReadU32((u32*)&mExp);
    s->ReadU8(&unk14);
    s->ReadU8(&mBaseParams[0]);
    s->ReadU8(&mBaseParams[1]);
    s->ReadU8(&mBaseParams[2]);
    s->ReadU16((u16*)&m18);
    s->ReadU16((u16*)&mPower);
    s->ReadU8(&m48D);
    u32 look;
    s->ReadU32(&look);
    memcpy(&unk21, &look, 3);
    mParams.Load(s);
    s->ReadU16((u16*)&m24);
    s->ReadU8(&m160);
    u8 techniques[0x2E];
    fn_800187B8(s, techniques, 0x2E);
    fn_2_2255C(m490, fn_2_229F8(techniques), techniques);
    fn_2_22838(m490);
    s->ReadU32(&mResistFlags);
    u8 look4[4];
    fn_800187B8(s, look4, 4);
    V158(look4);
    s->ReadS8(&mTeam4C);
    if (V88()) {
        HostBE20((s8*)V88(), s);
    }
    fn_2_110EE4(GetBag(), s);
    if (mHp <= 0) {
        AliveStateSCreatureHPZero* state = new (this) AliveStateSCreatureHPZero(0);
        SetAliveState(state);
        state->Reset();
        mParams.ClearAll();
        mActive49 = 1;
    }
}

void SPlayer::V178(mpsStream* s) {
    s16 hp;
    s16 power;
    RescaleStats(&hp, &power, this, (u8)mSkill20, 0);
    s->WriteData(mName, 0xD);
    s->WriteS16(*(s16*)&unk6[6]);
    s->WriteS16(hp);
    s->WriteU32(mExp);
    s->WriteU8(unk14);
    s->WriteU8(mBaseParams[0]);
    s->WriteU8(mBaseParams[1]);
    s->WriteU8(mBaseParams[2]);
    s->WriteS16(m18);
    s->WriteS16(power);
    s->WriteU8(m48D);
    u32 look = 0;
    memcpy(&look, &unk21, 3);
    s->WriteU32(look);
    mParams.Save(s);
    s->WriteS16(m24);
    s->WriteU8(m160);
    u8 techniques[0x2E];
    fn_2_22884(m490, techniques);
    s->WriteData(techniques, 0x2E);
    s->WriteU32(mResistFlags & 0x3F);
    u8 look4[4];
    V154(look4);
    s->WriteData(look4, 4);
    s->WriteS8(mTeam4C);
    if (V88()) {
        fn_2_BDB0(V88(), s);
    }
    fn_2_110DE8(GetBag(), s);
}

void SPlayer::V94() {
    Tick();
    if (CanMeetNow()) {
        FindEncounter();
    }
    if (mFollowers.mCount > 0) {
        NextFollowerTurn();
    }
    if (mFollowers.mCount > 0) {
        TickTrouble();
    }
    if (IsLukiKind()) {
        CheckLukiRevert();
    }
    if (mActionStates.mCurrent) {
        mActionStates.mCurrent->Update(mActionStates.mOwner);
    }
    if (mAliveStates.mCurrent) {
        mAliveStates.mCurrent->Update(mAliveStates.mOwner);
    }
    if (mFlags48 == 0) {
        MoveGroup();
    }
    TickTimers();
    if (!m4EC && mActive49) {
        fn_2_110970(GetBag());
    }
    if (Base()->IsUndead() && ActionId(this) != 2) {
        fn_2_110970(GetBag());
    }
}

// ---- Near lists for the scripts.

void SPlayer::SortByDistance(int n, NearEntry* e) {
    for (int i = 0; i < n - 1; i++) {
        int min = i;
        for (int j = i + 1; j < n; j++) {
            if (e[min].mDistance > e[j].mDistance) {
                min = j;
            }
        }
        if (min != i) {
            NearEntry t = e[i];
            e[i] = e[min];
            e[min] = t;
        }
    }
}

void SPlayer::SortByKind(int n, NearEntry* e) {
    for (int i = 0; i < n - 1; i++) {
        int min = i;
        for (int j = i + 1; j < n; j++) {
            if ((int)e[min].mCreature->unk2 > (int)e[j].mCreature->unk2) {
                min = j;
            }
        }
        if (min != i) {
            NearEntry t = e[i];
            e[i] = e[min];
            e[min] = t;
        }
    }
}

// The hand-holding group (and its partner) with their distances.
int SPlayer::CollectChain(u8 withSelf, int max, NearEntry* out, f32 range) {
    Vec2 pos = mPos;
    int n = 0;
    ChainRing chain;
    chain.Gather((ChainCreature*)this);
    ChainRing it = chain;
    while (it.mIterIndex < (int)it.mIter->mCount) {
        SCreature* c = it.mIter->At(it.mIterIndex);
        if (withSelf || c != this) {
            f32 r = Base()->mRadius;
            f32 rc = c->Base()->mRadius;
            f32 d = (fn_8000874C(&pos, &c->mPos) - r) - rc;
            if (!(range > 0.0f) || !(d > range)) {
                out[n].mCreature = c;
                out[n++].mDistance = d;
                if (n >= max) {
                    break;
                }
            }
        }
        if (it.mIterIndex < (int)it.mIter->mCount) {
            it.mIterIndex++;
        }
    }
    if (n >= max) {
        return n;
    }
    SAccountPlayer* account = mType == 0x8011 ? (SAccountPlayer*)this : 0;
    if (account) {
        SCreature* partner = account->Partner();
        if (partner && partner->AliveStateId() != 2) {
            out[n].mCreature = partner;
            out[n++].mDistance = fn_8000874C(&pos, &partner->mPos);
        }
    }
    return n;
}

int SPlayer::MergeNear(int max, NearEntry* out, int n, const NearEntry* in, int m) {
    int count = n;
    for (int i = 0; i < m; i++) {
        SCreature* c = in[i].mCreature;
        u8 dup = 0;
        for (int j = 0; j < n; j++) {
            if (out[j].mCreature == c) {
                dup = 1;
                break;
            }
        }
        if (!dup && count < max) {
            out[count].mCreature = c;
            out[count++].mDistance = in[i].mDistance;
        }
    }
    return count;
}

int SPlayer::RemoveNear(NearEntry* e, int n, SCreature* c) {
    for (int i = 0; i < n;) {
        if (e[i].mCreature == c) {
            e[i] = e[--n];
        } else {
            i++;
        }
    }
    return n;
}

void SetScriptSlot(ScriptObject* obj, int index, ScriptValue value);

// A list's count goes in slot 0 (written through an inline: its value's
// stack slots sit below the caller's own, as in the original).
static inline void SetScriptCount(ScriptObject* list, int n) {
    SetScriptSlot(list, 0, ScriptValue::Make((n << 2) | 1));
}

void SPlayer::NearChain(ScriptObject* list, u8 withSelf, f32 range) {
    NearEntry e[6];
    int k;
    int n = CollectChain(withSelf, 6, e, range);
    SortByDistance(n, e);
    if (n > 0x28) {
        n = 0x28;
    }
    int in = 0;
    for (int i = 0; i < n; i++) {
        if (e[i].mDistance > range) {
            continue;
        }
        in++;
    }
    SetScriptCount(list, in);
    k = 0;
    for (int i = 0; i < n; i++) {
        if (e[i].mDistance <= range) {
            SetScriptElement(list, k, ScriptValue::Make(ScriptRawOf(e[k].mCreature->ScriptSelf())));
            k++;
        }
    }
}

void SPlayer::ChainByKind(ScriptObject* list, u8 withSelf) {
    NearEntry e[6];
    int n = CollectChain(withSelf, 6, e, 0.0f);
    SortByKind(n, e);
    if (n > 0x28) {
        n = 0x28;
    }
    SetScriptCount(list, n);
    for (int i = 0; i < n; i++) {
        SetScriptElement(list, i, ScriptValue::Make(ScriptRawOf(e[i].mCreature->ScriptSelf())));
    }
}

// Its whole party: its leader's group and every hand-holding member's group.
#ifdef MODULE_SERVER
#define NEAR_PARTY_MAX 0x23
#else
#define NEAR_PARTY_MAX 0x12
#endif

void SPlayer::NearParty(ScriptObject* list) {
    SPlayer* leader = (SPlayer*)mLeader;
    if (!leader) {
        leader = this;
    }
    NearEntry all[NEAR_PARTY_MAX];
    int n = leader->CollectChain(0, NEAR_PARTY_MAX, all, 0.0f);
    Vec2 pos = leader->mPos;
    NearEntry hands[NEAR_PARTY_MAX];
    int m = 0;
    for (SCreature* c = ResolveFirst(leader); c; c = c->GetLinked(1)) {
        if (c != this) {
            NearEntry* h = &hands[m];
            h->mCreature = c;
            h->mDistance = fn_8000874C(&pos, &c->mPos);
            m++;
            SPlayer* p = c->mType == 0x8011 ? (SPlayer*)c : 0;
            if (p) {
                NearEntry more[NEAR_PARTY_MAX];
                int k = p->CollectChain(0, NEAR_PARTY_MAX, more, 0.0f);
                if (k > 0) {
                    n = MergeNear(NEAR_PARTY_MAX, all, n, more, k);
                }
            }
        }
    }
    n = RemoveNear(all, MergeNear(NEAR_PARTY_MAX, all, n, hands, m), this);
#ifndef MODULE_SERVER
    SAccountPlayer* account = mType == 0x8011 ? (SAccountPlayer*)this : 0;
    if (account) {
        SCreature* partner = account->Partner();
        if (partner && partner->AliveStateId() == 2) {
            n = RemoveNear(all, n, partner);
        }
    }
#endif
    SortByDistance(n, all);
    if (n > 0x28) {
        n = 0x28;
    }
    SetScriptSlot(list, 0, ScriptValue::Make((n << 2) | 1));
    for (int i = 0; i < n; i++) {
        SetScriptElement(list, i, ScriptValue::Make(ScriptRawOf(all[i].mCreature->ScriptSelf())));
    }
}

void PlayerEventEnd(SPlayer* p) {
    if (p->mLeader) {
        p->StartMove(new (p) MoveAlgorithmFollow(p, p->mLeader));
    }
}

extern s8 gWorldFlagC;

u8 SPlayer::IsLowHp() {
    if (!IsLukiKind()) {
        HANG();
    }
    u8 low = 0;
    if (mHp > 0 && !WorldQuery2() && gWorldFlagC && CanGuard() && mHp <= 5) {
        low = 1;
    }
    return low;
}

// Luki's transformation when its HP is low (EventSPlayerLukiTransform.cpp).
class EventSPlayerLukiTransform : public EventSCreature {
public:
    EventSPlayerLukiTransform() {}
    virtual void V10(SCreature* c);
};

#define gLukiWarned s1CD // SZoneManager.cpp
extern s8 gLukiWarned;

// The memo list's insertion (as game/main/PoolList.inc's): a position and
// the entry to put before it.
struct MemoIter {
    MemoIter(SCreatureMemos* list, SCreatureMemo* node) : mList(list), mNode(node) {}
    SCreatureMemos* mList;
    SCreatureMemo* mNode;
};
struct MemoValue {
    EventSCreature* mObj;
    u32 mTimer0;
    u32 mTimer1;
    FrameTimer& Timer() { return *(FrameTimer*)&mTimer0; }
};
static inline SCreatureMemo* MemoNewNode(SCreatureMemos* memos) {
    SCreatureMemo* node = memos->mItems;
    for (int k = 0; k < 2; k++, node++) {
        if (!(s8)node->m4) {
            return node;
        }
    }
    return 0;
}
static inline void MemoInsert(SCreatureMemos* memos, MemoIter pos, const MemoValue& v) {
    SCreatureMemo** p = &memos->mCount;
    while (true) {
        SCreatureMemo* n = *p;
        if (n == pos.mNode) {
            SCreatureMemo* node = MemoNewNode(memos);
            if (node) {
                node->m4 = 1;
                node->m8 = (SCreatureTimed*)v.mObj;
                node->mC = v.mTimer0;
                node->m10 = v.mTimer1;
                node->m0 = *p;
                *p = node;
            }
            return;
        }
        if (!n) {
            return;
        }
        p = &n->m0;
    }
}

// A free object of the memo pool.
static inline bool FindMemoSlot(SCreatureMemos* memos, void** buf, u32* size) {
    for (u32 i = 0; i < 2; i++) {
        if (i >= 2) {
            HANG();
        }
        if (i >= 2) {
            HANG();
        }
        if (!((1 << (i & 7)) & (s8)(&memos->m34)[i >> 3])) {
            *size = memos->m2C;
            *buf = memos->m30 + *size * i;
            return true;
        }
    }
    return false;
}

// Warns once that Luki is about to transform (a memo that fires after time).
#pragma push
#pragma opt_common_subs off
void SPlayer::WarnLowHp(s16 time) {
    if (!gLukiWarned) {
        SCreatureMemos* memos = &mMemos;
        void* buf;
        u32 size;
        if (FindMemoSlot(memos, &buf, &size)) {
            EventSCreature* e = new (buf, size) EventSPlayerLukiTransform;
            memos = &mMemos;
            if (memos->m30 > (u8*)e) {
                HANG();
            }
            if ((u8*)e > memos->m30 + memos->m2C) {
                HANG();
            }
            u32 slot = (u32)((u8*)e - memos->m30) / memos->m2C;
            if (slot >= 2) {
                HANG();
            }
            (&memos->m34)[slot >> 3] |= 1 << (slot & 7);
            MemoValue add;
            add.mObj = e;
            add.Timer().Start(time);
            MemoIter end = MemoIter(memos, 0);
            MemoIter pos = end;
            MemoInsert(memos, pos, add);
            gLukiWarned = 1;
        }
    }
}
#pragma pop

void PlayerCallBBE94(SAccountPlayer* player, int a);

void SPlayer::ResetLowHp() {
    gLukiWarned = 0;
    if (IsLowHp()) {
        PlayerCallBBE94((SAccountPlayer*)this, 0);
    }
}

u8 SPlayer::IsLukiKind() {
    u8 r = 0;
    if (unk2 == 0x11 || unk2 == 0x12) {
        r = 1;
    }
    return r;
}

// Luki transforms (0x218) while main.dol is in its first mode; the
// highest cause is remembered.
extern "C" void fn_2_102250(int on); // sets the world mode (placeholder)
#define gLukiCause s1CC // (SZoneManager.cpp, saved with the zones)
extern u8 gLukiCause;

void PlayerCallBBE94(SAccountPlayer* player, int cause) {
#ifdef MODULE_SERVER
    s16 hp;
    u16 id;
#else
    u16 id;
    s16 hp;
#endif
    if (!((SPlayer*)player)->IsLukiKind()) {
        HANG();
    }
    if (WorldQuery2()) {
        if ((u8)cause > gLukiCause) {
            gLukiCause = cause;
        }
    } else {
        gLukiCause = cause;
        fn_2_102250(1);
        player->unk2 = 0x12;
        player->Base()->ApplyStats();
        player->SetHp(player->Base()->GetMaxHp());
        player->mZone->Touch();
        hp = player->mHp;
        id = player->mId;
        if (BeginHostMsg(0x218)) {
            HostWriteU16(id);
            HostWriteS8(1);
            HostWriteS16(hp);
            EndHostMsg();
        }
    }
}

// The smaller of two HP values.
static inline s16 Min16(s16 a, s16 b) {
    return a < b ? a : b;
}

void PlayerCallBBFA0(SAccountPlayer* player, int cause) {
#ifdef MODULE_SERVER
    s16 now;
    u16 id;
#else
    u16 id;
    s16 now;
#endif
    if (!((SPlayer*)player)->IsLukiKind()) {
        HANG();
    }
    if (WorldQuery2() && (u8)cause >= gLukiCause) {
        fn_2_102250(0);
        player->unk2 = 0x11;
        player->Base()->ApplyStats();
        player->SetHp(Min16(player->mHp, player->Base()->GetMaxHp()));
        player->mZone->Touch();
        now = player->mHp;
        id = player->mId;
        if (BeginHostMsg(0x218)) {
            HostWriteU16(id);
            HostWriteS8(0);
            HostWriteS16(now);
            EndHostMsg();
        }
    }
}

// Luki changes back once no one in its group is bound.
void SPlayer::CheckLukiRevert() {
    if (!IsLukiKind()) {
        HANG();
    }
    if (WorldQuery2() && !AnyChainBound()) {
        PlayerCallBBFA0((SAccountPlayer*)this, 0);
    }
}

u8 SPlayer::AnyChainBound() {
    ChainRing chain;
    chain.Gather((ChainCreature*)this);
    ChainRing it = chain;
    while (it.mIterIndex < (int)it.mIter->mCount) {
        if (it.mIter->At(it.mIterIndex)->CanGuard()) {
            return 1;
        }
        if (it.mIterIndex < (int)it.mIter->mCount) {
            it.mIterIndex++;
        }
    }
    return 0;
}

u8 HostBD10(u8* charge);
u16 HostBD40(void* charge);
u16 HostBD80(void* charge);
void HostAddressParty(SCreature* c);

// Its equipment charge (0x219).
extern "C" void fn_2_BC208(SPlayer* p) {
    if (p->V88()) {
        u16 value;
        if (HostBD10((u8*)p->V88())) {
            value = HostBD80(p->V88());
        } else {
            value = HostBD40(p->V88());
        }
        s8 set = HostBD10((u8*)p->V88());
        u16 id = p->mId;
        if (BeginHostMsg(0x219)) {
            HostWriteId(id);
            HostWriteS8(set);
            HostWriteId(value);
            EndHostMsg();
        }
    }
}

// The game messages from a player's client (GameObject.cpp's table).
struct PsPutAt {
    /* 0x0 */ u16 mId;
    /* 0x2 */ u8 mMode;
    /* 0x4 */ Vec2 mPos;
    /* 0xC */ f32 mFacing;
};

// 0x138: it stands somewhere (0x18A).
// A creature's position and facing, to the host (0x188 / 0x18A). The alone
// copies send through this inline (it orders their temporaries).
static inline void SendPosition(int type, u16 id, u8 mode, f32 x, f32 y, Facing facing) {
    if (BeginHostMsg(type)) {
        HostWriteU16(id);
        HostWriteU8(mode);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(facing.v);
        EndHostMsg();
    }
}

extern "C" void fn_2_BC31C(SPlayer* p, const PsPutAt* msg) {
    if (!p->CanGuard()) {
        if (p->mNoWarp > 0) {
            return;
        }
        p->TouchFollowers();
        p->mPos = msg->mPos;
        if (!(p->mFlags23 & 0x10)) {
            p->mFacing = msg->mFacing;
        }
        p->mActionPending = 1;
        HostAddressParty(p);
#ifdef MODULE_SERVER
        u8 mode = msg->mMode;
        u16 id = p->mId;
        f32 x = p->mPos.x;
        f32 y = p->mPos.y;
        Facing facing = *(const Facing*)&msg->mFacing;
        if (BeginHostMsg(0x18A)) {
            HostWriteU16(id);
            HostWriteU8(mode);
            HostWriteFloat(x);
            HostWriteFloat(y);
            HostWriteFloat(facing.v);
            EndHostMsg();
        }
#else
        SendPosition(0x18A, p->mId, msg->mMode, p->mPos.x, p->mPos.y, *(const Facing*)&msg->mFacing);
#endif
    }
}

void SlideMoved(SCreature* creature);
u8 StepAside(SCreature* c, SCreature* other, f32* angle);
void HostAddressOthers(SPlayer* player);

// 0x139: its hand-holding chain moved (0x18B).
extern "C" void fn_2_BC464(SPlayer* p, mpsStream* in) {
    if (!p->CanGuard()) {
        if (p->mNoWarp > 0) {
            return;
        }
        p->TouchFollowers();
        Vec2 pos;
        u32 count;
        CreatureRef it;
        it.mCreature = 0;
        f32 facing;
        SlotA first;
        u16 id;
        u8 mode;
        in->ReadU16(&id);
        in->ReadU8(&mode);
        in->ReadU32(&count);
        first.Set(p);
        u32 n = 0;
        it = *(CreatureRef*)&first;
        while (it.mCreature && n < count) {
            SCreature* c = ((SlotA*)&it)->Get();
            in->ReadVec2(&pos.x);
            in->ReadAngle(&facing);
            c->mPos = pos;
            if (!(c->mFlags23 & 0x10)) {
                c->mFacing = facing;
            }
            SlideMoved(c);
            if (c->mType & 0x10) {
                PlayerStop(WorldKeyB(c), 0);
            }
            it.Refresh();
            n++;
        }
        HostAddressParty(p);
        mpsStream* out = (mpsStream*)gSManualMsgSender.Begin(0x18B);
        out->WriteS16(p->mId);
        out->WriteU8(mode);
        p->WriteChain(out, n);
        gSManualMsgSender.Send();
    }
}

// 0x13A: it stopped somewhere (0x188).
extern "C" void fn_2_BC5F4(SPlayer* p, const PsPutAt* msg) {
    p->ResetFollowers();
    if (!p->CanGuard()) {
        if (p->mNoWarp > 0) {
            return;
        }
        p->mPos = msg->mPos;
        if (!(p->mFlags23 & 0x10)) {
            p->mFacing = msg->mFacing;
        }
        p->mActionPending = 0;
        HostAddressParty(p);
#ifdef MODULE_SERVER
        u8 mode = msg->mMode;
        u16 id = p->mId;
        f32 x = p->mPos.x;
        f32 y = p->mPos.y;
        Facing facing = *(const Facing*)&p->mFacing;
        if (BeginHostMsg(0x188)) {
            HostWriteU16(id);
            HostWriteU8(mode);
            HostWriteFloat(x);
            HostWriteFloat(y);
            HostWriteFloat(facing.v);
            EndHostMsg();
        }
#else
        SendPosition(0x188, p->mId, msg->mMode, p->mPos.x, p->mPos.y, *(const Facing*)&p->mFacing);
#endif
    }
}

// 0x13B: its chain stopped (0x189).
extern "C" void fn_2_BC73C(SPlayer* p, mpsStream* in) {
    if (!p->CanGuard()) {
        if (p->mNoWarp > 0) {
            return;
        }
        Vec2 pos;
        u32 count;
        f32 facing;
        CreatureRef it;
        it.mCreature = 0;
        SlotA first;
        u16 id;
        u8 mode;
        in->ReadU16(&id);
        in->ReadU8(&mode);
        in->ReadU32(&count);
        first.Set(p);
        u32 n = 0;
        it = *(CreatureRef*)&first;
        while (it.mCreature && n < count) {
            SCreature* c = ((SlotA*)&it)->Get();
            in->ReadVec2(&pos.x);
            in->ReadAngle(&facing);
            c->mPos = pos;
            if (!(c->mFlags23 & 0x10)) {
                c->mFacing = facing;
            }
            c->mActionPending = 0;
            it.Refresh();
            n++;
        }
        HostAddressParty(p);
        mpsStream* out = (mpsStream*)gSManualMsgSender.Begin(0x189);
        out->WriteS16(p->mId);
        out->WriteU8(mode);
        p->WriteChain(out, n);
        gSManualMsgSender.Send();
    }
}

struct PsStepAside {
    /* 0x0 */ u16 mId;
    /* 0x4 */ f32 mAngle;
    /* 0x8 */ u16 mOther;
};

// 0x13C: it asks another to step aside (0x20A when it cannot).
extern "C" void fn_2_BC8A4(SPlayer* p, PsStepAside* msg) {
    SCreature* c = p->mZone->Find(msg->mOther);
    if (c && !StepAside(c, p, &msg->mAngle)) {
        p->mZone->Touch();
        u16 other = msg->mOther;
        u16 id = p->mId;
        if (BeginHostMsg(0x20A)) {
            HostWriteU16(id);
            HostWriteU16(other);
            EndHostMsg();
        }
    }
}

// 0x13D: (0x1FE).
extern "C" void fn_2_BC94C(SPlayer* p) {
    HostAddressParty(p);
    u16 id = p->mId;
    if (BeginHostMsg(0x1FE)) {
        HostWriteU16(id);
        EndHostMsg();
    }
#ifdef MODULE_SERVER
    gActingList.CreatureCall4(p->mId);
#endif
}

struct PsU8 {
    /* 0x0 */ u16 mId;
    /* 0x2 */ u8 mValue;
};

struct PsU16 {
    /* 0x0 */ u16 mId;
    /* 0x2 */ u16 mValue;
};
struct PsU16List {
    /* 0x0 */ u16 mId;
    /* 0x2 */ s16 mCount;
    /* 0x4 */ u16 mItems[1];
};

// 0x13E: (0x1FF).
#ifndef MODULE_SERVER // the server copy is built without it
#pragma push
#pragma optimization_level 1
#endif
extern "C" void fn_2_BC9A4(SPlayer* p, const PsU16* msg) {
    HostAddressParty(p);
#ifdef MODULE_SERVER
    u16 value = msg->mValue;
    u16 id = p->mId;
#else
    u16 id;
    u16 value;
    value = msg->mValue;
    id = p->mId;
#endif
    if (BeginHostMsg(0x1FF)) {
        HostWriteU16(id);
        HostWriteU16(value);
        EndHostMsg();
    }
#ifdef MODULE_SERVER
    u16 ids[2];
    ids[0] = msg->mValue;
    ids[1] = 0;
    gActingList.CreatureCall1((int)ids, p->mId);
#endif
}
#ifndef MODULE_SERVER
#pragma pop
#endif

// 0x13F: (0x200).
#pragma push
#pragma optimization_level 1
extern "C" void fn_2_BCA20(SPlayer* p, PsU16List* msg) {
    // Written twice: the declaration order differs by module.
#ifdef MODULE_SERVER
    HostAddressParty(p);
    s16 n = msg->mCount;
    u16 id = p->mId;
    if (BeginHostMsg(0x200)) {
        HostWriteU16(id);
        HostWriteS16(n);
        HostWriteData(msg->mItems, n * 2);
        EndHostMsg();
    }
    gActingList.CreatureCall1((int)msg->mItems, p->mId);
#else
    u16 id;
    s16 n;
    PsU16List* list = msg;
    HostAddressParty(p);
    n = list->mCount;
    id = p->mId;
    if (BeginHostMsg(0x200)) {
        HostWriteU16(id);
        HostWriteS16(n);
        HostWriteData(list->mItems, n * 2);
        EndHostMsg();
    }
#endif
}
#pragma pop

// 0x141: (0x201).
#pragma push
#pragma optimization_level 1
extern "C" void fn_2_BCAB8(SPlayer* p, PsU16List* msg) {
    // The declaration order differs (the server's later calls keep msg live).
#ifdef MODULE_SERVER
    PsU16List* list = msg;
    s16 n;
    u16 id;
#else
    u16 id;
    s16 n;
    PsU16List* list = msg;
#endif
    HostAddressParty(p);
    n = list->mCount;
    id = p->mId;
    if (BeginHostMsg(0x201)) {
        HostWriteU16(id);
        HostWriteS16(n);
        HostWriteData(list->mItems, n * 2);
        EndHostMsg();
    }
#ifdef MODULE_SERVER
    gActingList.CreatureCall10(p->mId);
    gActingList.CreatureCall1((int)list->mItems, p->mId);
#endif
}
#pragma pop

// 0x140: it marks where it stands (0x202).
extern "C" void fn_2_BCB50(SPlayer* p) {
    HostAddressOthers(p);
    u16 id = p->mId;
    if (BeginHostMsg(0x202)) {
        HostWriteU16(id);
        EndHostMsg();
    }
    p->SetMark(&p->mPos);
#ifdef MODULE_SERVER
    gActingList.CreatureCall5(p->mId);
#endif
}

// 0x142: (0x1AE).
extern "C" void fn_2_BCBBC(SPlayer* p) {
    HostAddressParty(p);
    u16 id = p->mId;
    if (BeginHostMsg(0x1AE)) {
        HostWriteU16(id);
        EndHostMsg();
    }
#ifdef MODULE_SERVER
    gActingList.Remove(p->mId);
#endif
}

struct PsMoveTo {
    /* 0x0 */ u16 mId;
    /* 0x2 */ u16 mMonster;
    /* 0x4 */ Vec2 mPos;
};

// 0x143: it walked up to a monster: they meet when one of its group is in reach.
extern "C" void fn_2_BCC14(SPlayer* p, const PsMoveTo* msg) {
    SCreature* c = p->mZone->Find(msg->mMonster);
    if (c) {
        SMonster* m = CreatureCallC7BAC(c->Base());
        if (p->V110(m) && (!p->CanGuard() || !m->CanGuard())) {
            if (!p->CanGuard()) {
                p->mPos = msg->mPos;
            }
            if (p->V74()) {
                HANG();
            }
            u8 near = 0;
            for (SCreature* q = p; q; q = q->GetLinked(1)) {
                if (ReachDistance(q->Base(), m->Base()) <= 15.0f) {
                    near = 1;
                    break;
                }
            }
            if (near) {
                fn_2_B5D20(p, m);
            }
        }
    }
}

static const u8 sEncounterBound[1] = {1};
static const u8 sEncounterMonsterFirst[1] = {2};

// The encounter, told to the clients (0x207 for a chain, 0x206).
extern "C" void fn_2_BCD7C(SPlayer* p, SMonster* m) {
    if (p->V74()) {
        HANG();
    }
    u8 flags = 0;
    if (*(s8*)&p->m5A0) {
        flags = sEncounterBound[0];
    }
    if (*(s8*)&m->m48E) {
        flags |= sEncounterMonsterFirst[0];
    }
    p->mZone->Touch();
    if (p->V78()) {
        mpsStream* out = (mpsStream*)gSManualMsgSender.Begin(0x207);
        out->WriteS16(p->mId);
        out->WriteU8(flags);
        out->WriteS16(m->mId);
        out->WriteVec2(&m->mPos.x);
        out->WriteF32(&m->mFacing);
        p->WriteChain(out, CAMERA_SLOTS);
        gSManualMsgSender.Send();
    } else {
    Facing mf = *(const Facing*)&m->mFacing;
    f32 mx = m->mPos.x;
    Facing pf = *(const Facing*)&p->mFacing;
    f32 my = m->mPos.y;
    u16 mid = m->mId;
    f32 px = p->mPos.x;
    f32 py = p->mPos.y;
    u16 id = p->mId;
    if (BeginHostMsg(0x206)) {
        HostWriteU16(id);
        HostWriteFloat(px);
        HostWriteFloat(py);
        HostWriteFloat(pf.v);
        HostWriteU16(mid);
        HostWriteFloat(mx);
        HostWriteFloat(my);
        HostWriteFloat(mf.v);
        HostWriteU8(flags);
        EndHostMsg();
    }
    }
}

void HostAddressZone(SCreature* c);

// 0x144: (0x20E).
extern "C" void fn_2_BCFC4(SPlayer* p) {
    HostAddressZone(p);
    u16 id = p->mId;
    if (BeginHostMsg(0x20E)) {
        HostWriteU16(id);
        EndHostMsg();
    }
}

// 0x145: it attacks.
extern "C" void fn_2_BD01C(SPlayer* p, const PsU16* msg) {
    if (ActionId(p) != 2 && p->mHp > 0) {
        SCreature* c = p->mZone->Find(msg->mValue);
        if (c && !(c->mType & 0x20)) {
            HANG();
        }
        p->Attack(msg->mValue);
    }
}

// 0x147: it cannot act.
extern "C" void fn_2_BD0B8(SPlayer* p, const PsU8* msg) {
    if (ActionId(p) != 2 && p->mHp > 0) {
        p->SetAction(new (p) StateSCreatureCanNotAction(p, msg->mValue, 0xFFFF));
    }
}

// 0x146: it guards.
extern "C" void fn_2_BD158(SPlayer* p) {
    if (ActionId(p) != 2) {
        p->Guard();
    }
}

struct PsAngle {
    /* 0x0 */ u16 mId;
    /* 0x4 */ Angle mAngle;
};

// 0x148: it escapes.
extern "C" void fn_2_BD1B4(SPlayer* p, const PsAngle* msg) {
    if (ActionId(p) != 2 && p->mHp > 0) {
        p->SetAction(new (p) StateSCreatureEscape(p, msg->mAngle));
    }
}

class StateSCreatureUseItem : public StateSCreatureDoAction {
public:
    StateSCreatureUseItem(SCreature* owner, u16 slot, int kind, u16 target, u16 b, int c);
    StateSCreatureUseItem(SCreature* owner, u16 slot, u16 a, u16 b);
    virtual int GetId();
    virtual bool IsBlocked(SCreature* owner);
    virtual void Act(SCreature* owner);
    virtual void Finish(SCreature* owner);

    /* 0x1C */ u16 mSlot;
    /* 0x1E */ u16 mItem;
    /* 0x20 */ int mKind;
    /* 0x24 */ u16 mA;
    /* 0x26 */ u16 mB;
    /* 0x28 */ int mC;
};

struct PsUseItem {
    /* 0x0 */ u16 mId;
    /* 0x2 */ u16 mSlot;
    /* 0x4 */ u16 mKind;
    /* 0x6 */ u16 mTarget;
    /* 0x8 */ u16 mB;
    /* 0xC */ int mC;
};

// 0x149: it uses an item.
extern "C" void fn_2_BD24C(SPlayer* p, const PsUseItem* msg) {
    if (p->mFlags48) {
        HANG();
    }
    if (ActionId(p) != 2) {
        p->SetAction(new (p) StateSCreatureUseItem(p, msg->mSlot, msg->mKind, msg->mTarget, msg->mB, msg->mC));
    }
}

// 0x14A: it uses an item on a target.
extern "C" void fn_2_BD2F8(SPlayer* p, const PsUseItem* msg) {
    if (p->mFlags48) {
        HANG();
    }
    if (ActionId(p) != 2 && p->mHp > 0) {
        p->SetAction(new (p) StateSCreatureUseItem(p, msg->mSlot, msg->mKind, msg->mTarget));
    }
}

extern "C" void fn_2_BD3A8(SPlayer* p) {
    p->SendJumpPoints(0);
}

void SendTeamList(SPlayer* player);

extern "C" void fn_2_BD3CC(SPlayer* p) {
    SendTeamList(p);
}

extern "C" void fn_2_A59D4(SCreature* c, SPlayer* by); // (placeholder)

extern "C" void fn_2_BD3EC(SPlayer* p, const PsU16* msg) {
    SCreature* c = p->mZone->Find(msg->mValue);
    c = (c->mType & 0x80) ? c : 0;
    if (c) {
        fn_2_A59D4(c, p);
    }
}

struct PsTechnique {
    /* 0x0 */ u16 mId;
    /* 0x2 */ u8 mTechnique;
    /* 0x4 */ u16 mKind;
    /* 0x6 */ u16 mTarget;
    /* 0x8 */ int mArg;
};

// 0x14B?: it uses a technique (only Revive while down).
extern "C" void fn_2_BD444(SPlayer* p, const PsTechnique* msg) {
    if (ActionId(p) != 2) {
        if (p->mHp <= 0 && msg->mTechnique != 0x34) {
            if (p->m4EC) {
                HostSendEscaped(p);
                u16 id = p->mId;
                if (BeginHostMsg(0x25F)) {
                    HostWriteU16(id);
                    EndHostMsg();
                }
            }
        } else {
            u16 target = msg->mTarget;
            p->UseTechniqueAs(msg->mTechnique, msg->mKind, target, msg->mArg);
        }
    }
}

class StateSPlayerRequestConnectHands : public StateSCreatureDoAction {
public:
    StateSPlayerRequestConnectHands(SCreature* owner, u16 target);
    virtual bool IsBlocked(SCreature* owner);
    virtual void Fail(SCreature* owner);
    virtual void Act(SCreature* owner);
    virtual int GetId();

    /* 0x1C */ int mReason;
};

// It asks to hold hands.
extern "C" void fn_2_BD518(SPlayer* p, const PsU16* msg) {
    if (ActionId(p) != 2 && p->mHp > 0) {
        p->SetAction(new (p) StateSPlayerRequestConnectHands(p, msg->mValue));
    }
}

extern "C" void fn_2_BD5B0(SPlayer* p) {
    p->Halt(0, 0);
}

extern "C" void fn_2_BD5D8(SPlayer* p) {
    fn_2_B3938(p);
}

extern "C" void fn_2_BD5F8(SPlayer* p) {
    PlayerStop(p, 0);
}

// A player id and a byte.
extern "C" void fn_2_BD61C(SPlayer* p, const PsU8* msg) {
    p->m48D = msg->mValue;
}

struct PsCheat {
    /* 0x0 */ u16 mId;
    /* 0x4 */ int mKind;
};

// The debug HP changes (0x1F9).
extern "C" void fn_2_BD628(SPlayer* p, const PsCheat* msg) {
#ifdef MODULE_SERVER
    s16 now;
    u16 id;
#else
    u16 id;
    s16 now;
#endif
    s16 hp = p->mHp;
    if (hp > 0) {
        switch (msg->mKind) {
        case 0:
            p->SetHp(hp + 10);
            break;
        case 1:
            p->Damage(0, 10, 0, 0, 1);
            break;
        case 2:
            p->Damage(0, hp - 1, 0, 0, 1);
            break;
        case 3:
            p->SetHp(p->Base()->GetMaxHp());
            break;
        case 4:
            p->Damage(0, hp, 0, 0, 1);
            break;
        }
        HostAddressZone(p);
        now = p->mHp;
        id = p->mId;
        if (BeginHostMsg(0x1F9)) {
            HostWriteU16(id);
            HostWriteS16(now);
            EndHostMsg();
        }
    }
}

// The debug power changes.
extern "C" void fn_2_BD76C(SPlayer* p, const PsCheat* msg) {
    switch (msg->mKind) {
    case 0:
        p->GainPower(10);
        break;
    case 1:
        p->LosePower(10);
        break;
    case 2:
        p->SetPowerTo(p->Base()->GetMaxPower());
        break;
    case 3:
        p->SetPowerTo(0);
        break;
    }
}

extern "C" void fn_2_BD80C() {
}

// A walk over the creatures of an area (ObjectIters00B71C.cpp).
struct CreatureIter {
    CreatureIter(Camera* area);
    void Next();
    SCreature** mBegin;
    SCreature** mEnd;
    SCreature** mCur;
};

// The debug: everyone with full power uses technique 200 (players) or 8.
extern "C" void fn_2_BD810(SPlayer* p, const PsCheat* msg) {
    int kind = msg->mKind;
    switch (kind) {
    case 0:
    case 1: {
        CreatureIter it = CreatureIter((Camera*)p->mZone);
        while (it.mCur < it.mEnd) {
            SCreature* c = *it.mCur;
            if (c->mHp > 0) {
                c->SetPowerTo(c->Base()->GetMaxPower());
                switch (msg->mKind) {
                case 0:
                    if (c->mType & 0x10) {
                        c->UseTechniqueById(0xC8, 0xFFFF, 0);
                    }
                    break;
                case 1:
                    c->UseTechniqueById(8, 0xFFFF, 0);
                    break;
                }
            }
            it.Next();
        }
        break;
    }
    default:
        HANG(); // (only kinds 0 and 1)
    }
}

SPlayer* WorldKeyB(void* creature) {
    if (!(((SCreature*)creature)->mType & 0x10)) {
        HANG();
    }
    return (SPlayer*)creature;
}


int NearerSortObj::Compare(SCreature* a, SCreature* b) const {
    f32 da = CreatureDistance(mOwner->Base(), a->Base());
    f32 db = CreatureDistance(mOwner->Base(), b->Base());
    if (da == db) {
        return 0;
    }
    if (da < db) {
        return -1;
    }
    return 1;
}

u8 EnemyBindableInPreBindDistanceFilterObj::Test(SCreature* c) const {
    u8 ok = 0;
    if (SameSide(mOwner->Base(), c->Base()) && mOwner->V110(c) && ReachDistance(mOwner->Base(), c->Base()) < 3.0f) {
        ok = 1;
    }
    return ok;
}

void* SPlayer::V108() {
    return &m4CC;
}

SEquipSlots* SPlayer::GetEquipSlots() {
    return (SEquipSlots*)&m4CC;
}

int* SPlayer::V40() {
    return (int*)&m4E0;
}

CreatureWeapon* SPlayer::GetWeapon() {
    return (CreatureWeapon*)m4D8;
}

u8 SPlayer::V64(Creature* target_) {
    SCreature* target = (SCreature*)target_;
    return fn_2_B5118(this, target);
}

u8 SPlayer::V80() {
    return 1;
}
