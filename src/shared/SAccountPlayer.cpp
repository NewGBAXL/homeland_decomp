// An account player on the host (alone and server): a player with an
// account (money), a look, its jump slots, its pending script request and
// the request replies from the clients. Placeholder names.
// NONMATCHING: a few functions are not exact yet. The layout is in
// game/SCreature.h (class SAccountPlayer). Leads, tried but not used:
// - SendAppear: alone reads id, pos, facing, kind, hp, power, level, exp and
//   resist before GetCharge, the server after GetMask. Reading them in the
//   call through getters gives server 96.9 but alone 93.3; as plain fields,
//   alone loses more. The bag count is masked to a byte once, before the
//   three arrays are written; not reproduced.
// - Recv10F: fetching the player's item through an inline (a wrapper around
//   fn_8001983C) removes the last extra copy (97.9 -> 98.5); the rest is
//   the registers of this, msg and itemId.
// - CollectParty, PartyReady: PartyIter's copy-initialised form (WarpTo)
//   makes the FollowerIter loops worse.
// - PayRequest, V15C, Recv11B: one pair of registers swapped; VAC: a compare
//   and a store in the other order. Local, operand and declaration order
//   changes do not help.
// - SetHandsLeader: the original sign-extends the team byte; an int local or
//   an int-returning getter does not reproduce it.
// - Recv132: reading the id after data and size makes the server copy exact
//   but costs alone its match (100 -> 99.7).
// - fn_4_33750 (server): exact when the connection's id reaches fn_4_EB34C
//   through an inline taking const u16&. mpsPlayerServerSystem::Disconnect
//   is not that inline: with const u16& three exact functions of
//   mpsPlayerServerSystem_2.cpp no longer match.
#include "game/StateS.h"
#include "game/HostMsg.h"
#include "game/main/mpsStream.h"
#include "game/SItem.h"
#include "game/StateCC.h"
#include "game/Phenomenon.h"
#include "game/STechnique.h"

// Unreferenced file statics (as in AppearanceCCreature).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;
#include "game/ServerPtmf.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
char* strcpy(char* dst, const char* src);
}

void* FindScriptClass(void* table, const char* name);
void ScriptInit(void* self, void* cls, SCreature* owner);
extern void* gScriptClasses;

// Request replies (Req147768.cpp).
void AskRecord(Request* r, void* record);
void ReplyInt149110(Request* r, int value);
void ReplyText(Request* r, int id, const char* text);
void ReplyList(Request* r, u8 count, u16* ids, int a);
void ReplyObjects(Request* r, u8 count, u16* ids, int a);
void ReplyU814937C(Request* r, int value);
void ReplyU81493C8(Request* r, int value);
void ReplyInt149414(Request* r, int value);
void ReplyInt149610(Request* r, int value);
void ReplyObject(Request* r, int id);
// (ReplyOne takes only the request; the caller passes the player's ID too.)
extern "C" void ReplyOne__FP7Request(Request* r, u16 id);

void GiftPrepare(SCreature* owner); // alone 0xF526C (placeholder)

// Other lanes' functions, by address name.
#ifdef MODULE_SERVER
#define PlayerInit490 fn_4_E7110
#define AccountOf fn_4_74FAC
#else
#define PlayerInit490 fn_2_223B8
#define AccountOf fn_2_110D74
#endif
extern "C" {
void PlayerInit490(void* p, SCreature* owner, int a); // the object at SPlayer+0x490 (placeholder)
SMoneyItem* AccountOf(SItem* item);                   // the player's money (placeholder)
}

// The look parts (16 bytes each; the look slot at +8; HostSystem143D9C.cpp).
struct LookPart {
    u8 unk0[8];
    int mSlot;
    u8 unkC[4];
};

#ifdef MODULE_SERVER
#define sLookParts lbl_4_rodata_3AE0
#define PLAYER_MAX 0x23
#define kSlotFreedText lbl_4_rodata_26408
#define SayTo fn_4_138F8
#else
#define sLookParts lbl_2_rodata_3AE8
#define PLAYER_MAX 0x12
#define kSlotFreedText lbl_2_rodata_5EE18
#define SayTo fn_2_A0888
#endif
extern "C" {
extern const LookPart sLookParts[];
extern const char* const kSlotFreedText; // "%s ..." (a message text; placeholder)
void SayTo(SCreature* c, const char* text, int a, int b); // a speech balloon (placeholder)
int sprintf(char* buf, const char* fmt, ...);
u32 strlen(const char* s);
u8 IsUndead__9CCreatureFv(SCreature* c);
}

u32 BagHasRoom(SBag* bag); // alone 0x110CE0 (placeholder)
void StartList4(SZone* zone, int obj, int kind, int d); // ZoneManager1088DC.cpp
void AddToListHere(SCreature* c, u16 v, f32 f);
void AddToListAt(SCreature* c, const f32* pos, const f32* dir);
void CommitList();
u8 CanStartList(int id, s16 value);

static inline int ActionId(SCreature* c) {
    return c->mActionStates.Cur() ? c->mActionStates.Cur()->GetId() : 0;
}

class StateSCreatureShowGift : public ActionStateSCreature {
public:
    StateSCreatureShowGift(u16 obj, int a, u16 b, s8 c);
    StateSCreatureShowGift(int refused);
    /* 0x04 */ u16 mObj;    // the item's object ID (0xFFFF: none)
    /* 0x06 */ u16 mKind;   // the item ID (0x77: money)
    /* 0x08 */ int mAmount;
    /* 0x0C */ u16 mTarget; // 0xFFFF: anyone
    u8 unkE[0x1C - 0xE];
};

// The net objects, a kind at a time (CellIters00C77C.cpp).
struct PoolView {
    u8 unk0[4];
    u8* mCells;
    u8 unk8[4];
    int mCellSize;
};

struct PoolIter {
    PoolIter(void* array, int start, int count, int kind);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int unk8;
    int mEnd;
    int mIndex;
};

extern CellArray gNetObjects;

// The members of a party (null entries skipped; placeholder names).
struct PlayerParty {
    PlayerParty() {
        int i = PLAYER_MAX;
        while (i--) {
            mMembers[i] = 0;
        }
    }
    void Add(SCreature* c) {
        for (int i = 0; i < PLAYER_MAX; i++) {
            if (!mMembers[i]) {
                mMembers[i] = c;
                return;
            }
        }
    }
    u16 Count() {
        u16 n = 0;
        for (int i = 0; i < PLAYER_MAX; i++) {
            if (mMembers[i]) {
                n++;
            }
        }
        return n;
    }
    SCreature* mMembers[PLAYER_MAX];
};

struct PartyIter {
    PartyIter(PlayerParty* party) {
        mParty = party;
        mCur = party->mMembers;
        if (!*mCur) {
            Next();
        }
    }
    bool Valid() { return mCur < mParty->mMembers + PLAYER_MAX; }
    void Next() {
        while (!*++mCur && Valid()) {
        }
    }
    SCreature** mCur;
    PlayerParty* mParty;
};


// A player's followers: a ring of four at SPlayer+0x504 (placeholder names).
struct FollowerQueue {
    SCreature* At(int i) {
        if (i >= mCount) {
            HANG();
        }
        u32 k = mHead + i;
        if (k >= 4) {
            k -= 4;
        }
        return mItems[k];
    }
    SCreature* mItems[4];
    u32 mHead;
    int mCount;
};

struct FollowerIter {
    FollowerIter(FollowerQueue* q) : mQueue(q), mIndex(0) {}
    ~FollowerIter() {}
    bool Valid() { return mIndex < mQueue->mCount; }
    void Next() {
        if (mIndex < mQueue->mCount) {
            mIndex++;
        }
    }
    SCreature* Get() { return mQueue->At(*(u32*)&mIndex); }
    FollowerQueue* mQueue;
    int mIndex;
};

// All net objects (CellIters00C77C.cpp).
struct CellIter {
    CellIter(void* array, int start, int count);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int mEnd;
    int mIndex;
};

SCreature* ResolveFirst(SCreature* c); // Creature_2.cpp (placeholder)
u8 WorldQuery1();
int CreatureEventId(SCreature* creature); // SCreature.cpp
class StateSCreatureEvent {
public:
    void Answer(SPlayer* player, int ok);
};
StateSCreatureEvent* CreatureEvent(SCreature* creature); // StateSCreatureEvent.cpp
extern "C" const u32 lbl_800E2808[5]; // the active flags' bits (main.dol)
int CountActive(int i);

// A running script object (ScriptThread11A5D0.cpp; placeholder layout).
struct ScriptObj {
    /* 0x000 */ void* mTable;
    /* 0x004 */ int mId;
    /* 0x008 */ u8 unk8[0x244 - 0x8];
    /* 0x244 */ int mState; // 2: waiting for a player

    void AddWait(void* func, void* arg); // calls func(this, arg) when it ends
};
void ScriptObjStart(ScriptObj* obj);

// A script value: an integer tagged as (n << 2) | 1.
struct ScriptValue {
    ScriptValue() {}
    static ScriptValue Make(int raw);
    int mRaw;
    int ToInt() const;
};
struct ScriptObject;
ScriptValue GetScriptSlot(ScriptObject* obj, int index);
ScriptValue GetScriptElement(ScriptObject* obj, int index);

void EndTechnique(SCreature* creature);
void BagDuplicate(SBag* bag, int item);
void BagRemove(SBag* bag, SItem* item);
struct ItemList;
void SortItems(const ItemList* list); // (Item.cpp)
void ReplyU16149460(Request* r, int value);
extern "C" SItem* ValuableAt(const ItemList* list, int index); // valuable by position (main.dol Item.cpp)

// A request's item list (Request+0x10; placeholder names).
struct RequestItems {
    /* 0x00 */ u8 mCount;
    /* 0x02 */ u16 mIds[11];
    /* 0x18 */ int mMoney;
};
// What V88 returns for a player (placeholder).
struct BusyCharge {
    u8 mFlag;
    s16 mValue;
};
extern u8 gIdObjects[];
extern int gWorldId;
extern "C" void* fn_8001983C(void* objects, u16 id); // a net object by ID (main.dol)
void HostAddressZone(SCreature* c);
class STechniqueFeatTeleTransport {
public:
    void SetArgs(int a, int b, SCreature* player);
};
#ifdef MODULE_SERVER
#define PlayerSendState fn_4_2D93C
#define PlayerSet490 fn_4_E7538
#define kSlotGivenText lbl_4_rodata_26404
#else
#define PlayerSendState fn_2_BC208
#define PlayerSet490 fn_2_22760
#define kSlotGivenText lbl_2_rodata_5EE14
#endif
extern "C" {
void PlayerSendState(SAccountPlayer* p);                      // (placeholder)
void PlayerSet490(void* obj, SCreature* owner, int a, u8* state); // the object at SPlayer+0x490 (placeholder)
extern const char* const kSlotGivenText; // "%s ..." (a message text; placeholder)
}
SItem* MakeItem(int id);                    // SItemManager.cpp
u8 BagAdd(SBag* bag, SItem* item, int a);   // SItemManager.cpp
void ReplyU161494AC(Request* r, int value);
void ReplyInt1495C4(Request* r, int value);
// Incoming request replies (message layouts; placeholder names).
struct MsgByte {
    u8 unk0[2];
    u8 mValue;
};
struct MsgU16 {
    u8 unk0[2];
    u16 mValue;
};
struct MsgInt {
    u8 unk0[4];
    int mValue;
};
struct MsgText {
    u8 unk0[4];
    int mId;
    char mText[1];
};
struct MsgList {
    u8 unk0[2];
    u8 mCount;
    u8 unk3;
    u16 mIds[10];
    int m18;
};
struct MsgTarget {
    u8 unk0[4];
    int mId;
    u8 unk8[4];
    u8 mData[1];
};

struct MsgEquip {
    u8 unk0[2];
    u16 mSlot;
    s8 mEquip;
};
struct MsgInt16 {
    u8 unk0[4];
    u16 mId;
};
struct MsgDup {
    u8 unk0[2];
    u16 mItem;
    u32 mCount;
};
struct MsgWord {
    u8 unk0[2];
    u16 mId;
    u8 unk4[4];
    char mWord[1];
};
struct MsgTele {
    u8 unk0[2];
    u16 mItem;
    int m4;
    u16 mTo;
};
struct MsgDrop {
    u8 unk0[4];
    int mValue;
    u16 mItem;
};
SAccountPlayer::SAccountPlayer(int a, const u8* look, int b, const char* name)
    : SPlayer(0x8011, a, name), mRequest(this) {
    m5B8 = b;
    if (!m4C8) {
        HANG();
    }
    mAccount = AccountOf(m4C8);
    m5C0 = 0;
    m5C4 = 0;
    m5C6 = 0;
    m620 = -1;
    m622 = -1;
    m624 = 0;
    mJumpCost = 0;
    mJumpItem = 0xFFFF;
    m62C = 0;
    if (look) {
        for (int i = 0; i < 4; i++) {
            mLook[i] = look[i];
        }
    } else {
        for (int i = 0; i < 4; i++) {
            mLook[i] = 0xFF;
        }
    }
    m634 = 0;
    PlayerInit490(m490, this, 0);
    ScriptInit(&mScriptObj, FindScriptClass(&gScriptClasses, "Player"), this);
    for (int i = 0; i < 3; i++) {
        mCallbacks[i].mObj = 0;
        mCallbacks[i].mFunc = 0;
    }
    m65C = 0;
    m65D = 0;
    ClearSlots();
    ClearBusy();
}

SAccountPlayer::~SAccountPlayer() {
    mActionStates.Change(0);
}

// Walks an item array (CBackpack.cpp in alone; out of line at the end of
// the server's SAccountPlayer.cpp; placeholder names).
struct ItemArrayIter {
    ItemArrayIter(SItem** items, int count, int reverse);
    void Reset();
    u8 IsEnd();
    void Next();

    SItem** mBegin;
    SItem** mEnd;
    int mCount;
    int mReverse;
    SItem** mCur;
};

struct Item;
Item* ItemIterGet(ItemArrayIter* it); // ItemList.cpp

#ifdef MODULE_SERVER
#define Player490Save fn_4_E7718
#else
#define Player490Save fn_2_22884
#endif
extern "C" {
void Player490Save(void* obj, void* out);       // the object at SPlayer+0x490 (placeholder)
}

#ifdef MODULE_SERVER
#define APPEAR_INLINE inline
#include "shared/SAccountPlayerAppear.inc"
#else
#define APPEAR_INLINE
void HostSendAppear(u16 id, Vec2* pos, f32* facing, u16 kind, u32 look3, u8 b44, s8 b161, s8 b162,
                    f32 f58, f32 f5C, s16 hp, s16 power, u8 level, u32 exp, u32 resist, void* state,
                    void* look, u32 mask, void* letters, void* params, s8 b4A, u8 b40, u32 w5C0,
                    s16 h5C4, u16 h24, u8 b160, s8 busy, s8 b49, u8 b5C6, s8 skill, u32 charge);
#endif

// Message 0x21F: the items in a player's bag.
static inline void HostSendBag(u16 id, u16 bag, int money, int n, u16* ids, u16* kinds, u8* flags) {
    if (BeginHostMsg(0x21F)) {
        HostWriteU16(id);
        HostWriteU16(bag);
        HostWriteSize(money);
        HostWriteU8(n);
        HostWriteData(ids, n * 2);
        HostWriteData(kinds, n * 2);
        HostWriteData(flags, n);
        EndHostMsg();
    }
}

// Tells the clients about this player: its appearance (0x17C), its bag
// (0x21F) and its state.
void SAccountPlayer::SendAppear() {
    s16 hp;
    s16 power;
    u8 level;
    u8 busy;
    int* charge;
    u32 resist;
    u32 exp;
    u16 kind;
    u16 id;
    u8 state[0x2E];
    u16 ids[14];
    u16 kinds[14];
    u16 letters[8];
    u8 flags[14];
    Vec2 pos;
    u32 look3;
    u8 look[4];
    s8 params[3];
    f32 facing;
    look3 = 0;
    memcpy(&look3, &unk21, 3);
    Player490Save(m490, state);
    V154(look);
    busy = 0;
    if (ActionId(this) == 3) {
        busy = 1;
    }
    mParams.GetLetters(letters, params);
    resist = mResistFlags;
    exp = mExp;
    level = unk14;
    power = mPower;
    hp = mHp;
    kind = unk2;
    *(u32*)&facing = *(u32*)&mFacing;
    pos = mPos;
    id = mId;
    charge = GetCharge();
    HostSendAppear(id, &pos, &facing, kind, look3, m44, m161, *(s8*)&m162, m58, m5C, hp, power, level,
                   exp, resist, state, look, mParams.GetMask(), letters, params, unk4A, mState40, m5C0,
                   m5C4, *(u16*)&m24, m160, busy, mActive49, m5C6, mSkill20, *charge);
    SBag* bag = (SBag*)m4C8;
    if (bag) {
        int n = bag->mCount;
        if (n > 0) {
            ItemArrayIter it = ItemArrayIter(bag->mItems, bag->mCount, 0);
            int i = 0;
            for (; !it.IsEnd(); it.Next(), i++) {
                SItem* item = (SItem*)ItemIterGet(&it);
                ids[i] = item->mNetId;
                kinds[i] = item->mId;
                flags[i] = item->mState;
            }
            HostSendBag(mId, *(u16*)m4C8, GetMoney(), n, ids, kinds, flags);
        }
    }
    if (ActionId(this) == 2) {
#ifdef MODULE_SERVER
        int event = CreatureEventId(this);
        u16 me = mId;
#else
        int event = CreatureEventId(this);
        u16 me = mId;
#endif
        if (BeginHostMsg(0x265)) {
            HostWriteU16(me);
            HostWriteSize(event);
            EndHostMsg();
        }
    }
    if (WorldQuery1()) {
#ifdef MODULE_SERVER
        u16 me = mId;
        s8 team = mTeam4C;
#else
        s8 team = mTeam4C;
        u16 me = mId;
#endif
        if (BeginHostMsg(0x1F4)) {
            HostWriteU16(me);
            HostWriteS8(team);
            EndHostMsg();
        }
    }
    PlayerSendState(this);
}

#ifndef MODULE_SERVER
#include "shared/SAccountPlayerAppear.inc"
#endif

void SAccountPlayer::SendEscaped(int how) {
    HostSendEscaped(this);
    u16 id = mId;
    if (BeginHostMsg(0x236)) {
        HostWriteU16(id);
        HostWriteS8(how);
        EndHostMsg();
    }
}

void SAccountPlayer::SetJumpCost(int cost) {
    mJumpCost = cost;
}

void SAccountPlayer::SetJumpItem(u16 netId) {
    mJumpItem = netId;
}

u8 SAccountPlayer::CanJumpTo(SCreature* other) {
    return HasSlot(other->mId);
}

// Gives another player a jump slot (show: say so).
#pragma push
#pragma optimization_level 3
u8 SAccountPlayer::SetHandsPartner(SAccountPlayer* other, int show) {
    u16 id = other->mId;
    if (id == mId) {
        return 0;
    }
    if (HasSlot(id)) {
        return 0;
    }
    for (int i = 0; i < ACCOUNT_SLOTS; i++) {
        if (mSlots[i] == 0xFFFF) {
            mSlots[i] = id;
            if ((u8)show) {
                char buf[0x194];
                sprintf(buf, kSlotGivenText, other->GetName());
                if (strlen(buf) >= 0x191) {
                    HANG();
                }
                SayTo(this, buf, 0, 0);
            }
            return 1;
        }
    }
    HANG();
}
#pragma pop

void SAccountPlayer::SetHandsAll(u8 both) {
    PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
    for (; it.mIndex < it.mEnd; it.Next()) {
        SAccountPlayer* p = (SAccountPlayer*)it.Get();
        if (p->mTeam4C == mTeam4C) {
            SetHandsPartner(p, 0);
            if (both) {
                p->SetHandsPartner(this, 0);
            }
        }
    }
}

u8 SAccountPlayer::FreeSlotOf(SCreature* other, u8 show) {
    return FreeSlot(other->mId, show);
}

u8 SAccountPlayer::FreeSlot(u16 id, u8 show) {
    for (int i = 0; i < ACCOUNT_SLOTS; i++) {
        if (mSlots[i] == id) {
            mSlots[i] = 0xFFFF;
            if (show) {
                SAccountPlayer* p = FindPlayer(id);
                if (p) {
                    char buf[0x194];
                    sprintf(buf, kSlotFreedText, p->GetName());
                    if (strlen(buf) >= 0x191) {
                        HANG();
                    }
                    SayTo(this, buf, 0, 0);
                }
            }
            return 1;
        }
    }
    return 0;
}

void SAccountPlayer::ClearSlots() {
    for (int i = 0; i < ACCOUNT_SLOTS; i++) {
        mSlots[i] = 0xFFFF;
    }
}

u8 SAccountPlayer::HasSlot(u16 id) {
    for (int i = 0; i < ACCOUNT_SLOTS; i++) {
        if (mSlots[i] == id) {
            return 1;
        }
    }
    return 0;
}

void SAccountPlayer::SetLookPart(int part, u8 send) {
    if (part != 0xFF) {
        if ((u32)part >= 0x3C) {
            HANG();
        }
        int slot = sLookParts[part].mSlot;
        if (mLook[slot] != part) {
            mLook[slot] = part;
        } else {
            mLook[slot] = 0xFF;
        }
    } else {
        for (int i = 0; i < 4; i++) {
            mLook[i] = 0xFF;
        }
    }
    if (send) {
        u8 look[4];
        V154(look);
        mZone->Touch();
        u16 id = mId;
        if (BeginHostMsg(0x217)) {
            HostWriteU16(id);
            HostWriteData(look, 4);
            EndHostMsg();
        }
    }
}

void SAccountPlayer::V154(u8* out) {
    memcpy(out, mLook, 4);
}

void SAccountPlayer::SetLook(const u8* look) {
    memcpy(mLook, look, 4);
}

void SAccountPlayer::V94() {
    SPlayer::V94();
    UpdateBusy();
    UpdateHome();
}

#ifndef MODULE_SERVER
extern "C" void fn_80006B9C(const char* name); // (main.dol; placeholder)

void SAccountPlayer::SetName(const char* name) {
    strcpy(mName, name);
    fn_80006B9C(name);
}

extern int lbl_804D6DA4;
extern char lbl_8017CCD0[];

const char* SAccountPlayer::GetName() {
    if (lbl_804D6DA4 == 0) {
        return lbl_8017CCD0;
    }
    return mName;
}
#endif

void SAccountPlayer::Escape() {
    if (!ShowGift()) {
        SPlayer::Escape();
    }
}

// Identity inline: passing a value through it changes MWCC's register allocation (docs/permuter.md).
template <class T> static inline const T PassConst(const T v) { return v; }
u8 SAccountPlayer::ShowGift() {
    SItem* gift = (SItem*)BagHasRoom(GetBag());
    if (gift && !m4EC && mHp > 0) {
        SetAction(new (this) StateSCreatureShowGift(PassConst(gift->mNetId), 0, 0xFFFF, 0));
        return 1;
    }
    return 0;
}

int SAccountPlayer::GetMoney() {
    return mAccount->mAmount;
}

int SAccountPlayer::SetMoney(int amount, u8 send) {
#ifdef MODULE_SERVER
    int money;
    u16 id;
#else
    u16 id;
    int money;
#endif
    int rest = mAccount->SetAmount(amount);
    if (send) {
        HostSendEscaped(this);
        id = mId;
        money = mAccount->mAmount;
        if (BeginHostMsg(0x23A)) {
            HostWriteU16(id);
            HostWriteSize(money);
            EndHostMsg();
        }
    }
    return rest;
}

int SAccountPlayer::AddMoney(int amount, int send) {
#ifdef MODULE_SERVER
    int money;
    u16 id;
#else
    u16 id;
    int money;
#endif
    int rest = mAccount->AddAmount(amount);
    if ((u8)send) {
        HostSendEscaped(this);
        id = mId;
        money = mAccount->mAmount;
        if (BeginHostMsg(0x23A)) {
            HostWriteU16(id);
            HostWriteSize(money);
            EndHostMsg();
        }
    }
    return rest;
}

void SAccountPlayer::SetScore(int score, s16 rate) {
#ifdef MODULE_SERVER
    int sc;
    s16 r;
    u16 id;
#else
    u16 id;
    int sc;
    s16 r;
#endif
    m5C0 = score;
    if (m5C0 < 0) {
        m5C0 = 0;
    } else if (m5C0 > 999999) {
        m5C0 = 999999;
    }
    m5C4 = rate;
    if (m5C4 < 0) {
        m5C4 = 0;
    }
    if (m5C4 > 100) {
        m5C4 = 100;
    }
    HostSendEscaped(this);
#ifdef MODULE_SERVER
    id = mId;
    r = m5C4;
    sc = m5C0;
#else
    r = m5C4;
    sc = m5C0;
    id = mId;
#endif
    if (BeginHostMsg(0x23B)) {
        HostWriteU16(id);
        HostWriteSize(sc);
        HostWriteS16(r);
        EndHostMsg();
    }
}

int SAccountPlayer::Score() {
    return 0.5f + m5C0 * ((100 - m5C4) / 100.0f);
}

void SAccountPlayer::OnHpZero() {
    SPlayer::OnHpZero();
}

void SAccountPlayer::OnDying() {
    HANG();
}

u8 SAccountPlayer::VAC(int* reason) {
    ActionStateSCreature* s = mActionStates.Cur();
    *reason = 0;
    if ((s ? s->GetId() : 0) == 3) {
        return 0;
    }
    u8 busy = 0;
    if (V74() && V78()) {
        busy = 1;
    }
    if (busy) {
        *reason = 2;
        return 0;
    }
    return 1;
}

void SAccountPlayer::VB0(int side, SCreature* other) {
    GiftPrepare(other);
}

extern int lbl_804D6DA4; // nonzero: two players

void SAccountPlayer::WarpHere(int map, int a, int b, u16 point, f32 f) {
    if (V74()) {
        Halt(0, 0);
    }
    PlayerParty party;
    CollectParty(&party);
    StartList4(mZone, map, a, b);
    for (PartyIter it = PartyIter(&party); it.Valid(); it.Next()) {
        AddToListHere(*it.mCur, point, f);
    }
    CommitList();
}

u8 IsNearCreature(SCreature* a, SCreature* b); // Creature_2.cpp

// The creatures that move along with this player: its leader (or itself),
// the partner and followers, and in a two-player game the linked players
// with their followers (those not near the leader).
void SAccountPlayer::CollectParty(PlayerParty* party) {
    SCreature* l = mLeader;
    SCreature* head = l;
    if (!l) {
        head = this;
    }
    party->Add(head);
    SAccountPlayer* leader = AsAccountPlayer(head);
    if (!leader) {
        if (((SPlayer*)head)->mType != 0x8014 || ((SPlayer*)head)->mLeader) {
            HANG();
        }
        return;
    }
    SCreature* partner = leader->Partner();
    if (partner) {
        party->Add(partner);
    }
    for (FollowerIter it((FollowerQueue*)&leader->mFollowers); it.Valid(); it.Next()) {
        party->Add(it.Get());
    }
    if (!lbl_804D6DA4) {
        return;
    }
    if (leader->V74()) {
        HANG();
    }
    SCreature* c = leader;
    while ((c = c->GetLinked(1)) != 0) {
        SAccountPlayer* p = AsAccountPlayer(c);
        if (!p) {
            return;
        }
        if (p->m4EC) {
            party->Add(p);
            for (FollowerIter it((FollowerQueue*)&p->mFollowers); it.Valid(); it.Next()) {
                if (!IsNearCreature(leader, it.Get())) {
                    party->Add(it.Get());
                }
            }
        } else if (p->mLeader != leader) {
            party->Add(p);
        }
    }
}

void SAccountPlayer::WarpTo(int map, int a, int b, Vec2* pos, f32* angle) {
    if (V74()) {
        Halt(0, 0);
    }
    PlayerParty party;
    CollectParty(&party);
    StartList4(mZone, map, a, b);
    for (PartyIter it = PartyIter(&party); it.Valid(); it.Next()) {
        AddToListAt(*it.mCur, (const f32*)pos, &mFacing);
    }
    CommitList();
}

// Whether this player's party can move (reason 3: someone is stuck).
u8 SAccountPlayer::CanMoveParty(int* reason) {
    if (!mZone) {
        return 0;
    }
    *reason = -1;
    SCreature* partner = Partner();
    if (partner && partner->CanGuard()) {
        *reason = 3;
        return 0;
    }
    if (!PartyReady(this)) {
        *reason = 3;
        return 0;
    }
    SCreature* c = this;
    while ((c = c->GetLinked(1)) != 0) {
        SAccountPlayer* p = AsAccountPlayer(c);
        if (p) {
            if (p->CanGuard() || (p->mHp <= 0 && ResolveFirst(p) != this)) {
                *reason = 3;
                return 0;
            }
            if (p->m4EC && !PartyReady(p)) {
                *reason = 3;
                return 0;
            }
        }
    }
    return 1;
}

// Whether all of p's followers can move along with this player.
u8 SAccountPlayer::PartyReady(SAccountPlayer* p) {
    for (FollowerIter it((FollowerQueue*)&p->mFollowers); it.Valid(); it.Next()) {
        SCreature* c = it.Get();
        if (c->CanGuard() || (c->mHp <= 0 && ResolveFirst(c) != this)) {
            return 0;
        }
    }
    return 1;
}

// A warp list (ZoneManager1088DC.cpp; the fields read here).
class List10C {
public:
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ int mA;   // the map
    /* 0x10 */ int mB;   // the map it leads to
    /* 0x14 */ int m14;  // the zone point
    /* 0x18 */ int m18;  // the kind (5: ...)
    /* 0x1C */ u8 unk1C[0x32 - 0x1C];
    /* 0x32 */ u8 m32;
};

struct ModeHeader {
    /* 0x0 */ int mId;
};
extern ModeHeader* gCurrentMode;

#ifdef MODULE_SERVER
#define SetWarpKind fn_4_135A8
#else
#define SetWarpKind fn_2_A0594
#endif
extern "C" void SetWarpKind(bool on); // (placeholder)

static inline bool InMode(ModeHeader* mode, int id) {
    return mode ? mode->mId == id : false;
}

// Joins a warp list.
void SAccountPlayer::V15C(List10C* list) {
    SPlayer::V15C(list);
    DropCallbacks();
    ModeHeader* mode = gCurrentMode;
    if (InMode(mode, 11) || InMode(mode, 17)) {
        if (list->mA != list->mB) {
            m620 = list->mA;
        }
    }
    if (list->m32) {
        if (mZone->mMap != list->mB) {
            m622 = -1;
            m624 = 0;
        }
    } else {
        m622 = list->m14;
        m624 = 1;
    }
    if (lbl_804D6DA4 == 0) {
        SetWarpKind(list->m18 == 5);
    }
}

// Enters the zone with a warp list (kind 1: a new player, 5: a loaded one,
// 2: a jump; placeholders).
void SAccountPlayer::V164(List10C* list) {
    SPlayer::V164(list);
    switch (list->m18) {
    case 1:
        InitAccount();
        CallMethod("_onInitialize", 0, 0);
        CallMethod("onInitialize", 0, 0);
        break;
    case 5:
        CallMethod("_onInitialize", 0, 0);
        CallMethod("onInitialize", 0, 0);
        break;
    case 2:
        if (m4EC && mHp <= 0) {
            OnRevive(1);
        }
        break;
    }
    if (m65C) {
        m65C = 0;
        Arrive();
    }
    if (m622 == -1) {
        if (mJumpCost > 0) {
            LosePower(mJumpCost);
        }
        u16 item = mJumpItem;
        if (item != 0xFFFF) {
            GetBag()->Discard(item);
        }
    } else if (mJumpCost > 0) {
        LosePower(0);
    }
    mJumpCost = 0;
    mJumpItem = 0xFFFF;
    SetHomePoint();
}

void SAccountPlayer::V168() {
    SPlayer::V168();
    if (m624) {
        HostSendEscaped(this);
        if (BeginHostMsg(0x172)) {
            HostWriteSize(1);
            EndHostMsg();
        }
        m624 = 0;
    }
}

void SAccountPlayer::UpdateHome() {
    if (m622 != -1 && CanStartList(m622, -1)) {
        HostSendEscaped(this);
        if (BeginHostMsg(0x172)) {
            HostWriteSize(2);
            EndHostMsg();
        }
        m622 = -1;
        m624 = 0;
    }
}

void SAccountPlayer::SetHome(int map, u16 point, const char* name, u8 check) {
    if (!check || !IsUndead__9CCreatureFv(this)) {
        mHome.Set(map, point, name);
    }
}

#ifdef MODULE_SERVER
#define SetWarpFlag fn_4_13234
#else
#define SetWarpFlag fn_2_A01CC
#endif
extern "C" {
void SetWarpFlag(int on); // (placeholder)
#ifdef MODULE_SERVER
extern const char* const lbl_4_rodata_263A4[]; // the rate-up text (placeholder)
int fn_4_14A4(char* buf, int size, const char* fmt, ...); // (placeholder)
#endif
}
#ifdef MODULE_SERVER
static inline const char* RateUpText() { return lbl_4_rodata_263A4[0]; }
#endif

// Sends the player home (how 2: it fell, losing half its money; in a
// two-player game its rate rises; placeholder names).
void SAccountPlayer::ReturnHome(int how, int b) {
#ifdef MODULE_SERVER
    u8 n;
    u16 id;
#else
    u16 id;
    u8 n;
#endif
    if (how == 2) {
        Halt(1, 0);
        SetMoney(GetMoney() / 2, 1);
        if (lbl_804D6DA4 != 0 && m4EC && !IsUndead__9CCreatureFv(this)) {
            s16 rate = m5C4;
            if (rate < 50) {
                SetScore(m5C0, rate + 5);
            }
#ifdef MODULE_SERVER
            if (rate != m5C4) {
                char buf[0x100];
                fn_4_14A4(buf, 0xFF, RateUpText(), m5C4);
                SayTo(this, buf, 0, 0);
            }
#endif
            if (m5C6 < 99) {
                m5C6++;
                HostSendEscaped(this);
#ifdef MODULE_SERVER
                id = mId;
                n = m5C6;
#else
                n = m5C6;
                id = mId;
#endif
                if (BeginHostMsg(0x23C)) {
                    HostWriteU16(id);
                    HostWriteU8(n);
                    EndHostMsg();
                }
            }
        }
    }
    if (lbl_804D6DA4 == 0) {
        SetWarpFlag(0);
    }
    WarpHere(mHome.mMap, how, b, *(volatile u16*)&mHome.mPoint, 0.5f);
}

void SAccountPlayer::SetHomePoint() {
    m610.Set(mZone->MapId(), &mPos);
}

#ifdef MODULE_SERVER
extern "C" {
extern const char* const lbl_4_rodata_263FC[]; // (placeholder)
void fn_4_2AD28(SAccountPlayer* p);            // (SPlayer.cpp; placeholder)
}
static inline const char* Label263FC() { return lbl_4_rodata_263FC[0]; }
#endif

// A player logging in again takes its place next to its leader
// (StateClientLogin; placeholder name).
void SAccountPlayer::Rejoin() {
    if (m4EC) {
        HANG();
    }
#ifdef MODULE_SERVER
    SCreature* leader = mLeader;
    if (AliveStateId() == 2 && mLeader) {
        OnRevive(2);
        mZone->Touch();
        int len = strlen(Label263FC()) + 1;
        u16 id = mId;
        if (BeginHostMsg(0x1B0)) {
            HostWriteU16(id);
            HostWriteSize(len);
            HostWriteData((void*)Label263FC(), len);
            EndHostMsg();
        }
    }
    fn_4_2AD28(this);
    Halt(1, 0);
    if (m165) {
        EndActing(1);
    }
    PlaceNear(leader);
#else
    PlaceNear(mLeader);
#endif
    if (ActionId(this) == 3) {
        SetAction(new (this) StateSCreatureNormal());
    }
}

void SAccountPlayer::SetPending(void* p) {
    if (m4EC) {
        HANG();
    }
    m4EC = p;
}

void SAccountPlayer::CallEscape() {
    Escape();
}

void SAccountPlayer::Nop41C() {
}

void SAccountPlayer::ClearPending() {
    m4EC = 0;
    if (mZone) {
        Arrive();
    } else {
        m65C = 1;
    }
}

void GiftStop(SCreature* owner);
void HostAddressParty(SCreature* c);
void PlayerStop(SCreature* p, int a); // alone 0xB37A4 (SPlayer.cpp; placeholder)
#ifdef MODULE_SERVER
extern int lbl_4_bss_53FAC; // the god system's state (placeholder)
#endif

// The player is in its zone and free: drops its followers, tells the
// clients, runs the waiting callbacks and stops.
void SAccountPlayer::Arrive() {
    GiftPrepare(this);
    GiftStop(this);
    Halt(1, 0);
    while (((FollowerQueue*)&mFollowers)->mCount > 0) {
        RemoveFollower(*(SCreature**)((u8*)this + 0x504 + ((FollowerQueue*)&mFollowers)->mHead * 4));
    }
    HostAddressParty(this);
    u16 id = mId;
    if (BeginHostMsg(0x1FC)) {
        HostWriteU16(id);
        HostWriteS8(0);
        EndHostMsg();
    }
#ifdef MODULE_SERVER
    gActingList.CreatureCall10(mId);
#endif
    RunCallbacks();
    if (m165) {
        EndActing(1);
    }
    PlayerStop(this, 0);
    if (ActionId(this) != 2) {
        Escape();
    }
#ifdef MODULE_SERVER
    if (lbl_4_bss_53FAC == 3 || lbl_4_bss_53FAC == 10) {
        SetLeft();
    }
#endif
}

#ifdef MODULE_SERVER
#define ZoneEntryInit fn_4_5866C
#else
#define ZoneEntryInit fn_2_101E68
#endif
extern "C" void ZoneEntryInit(ZoneEntry* e); // (placeholder)
int PickSmallestTeam(); // Host116BA8.cpp
#ifdef MODULE_SERVER
// (SSocketMS.h; its HostStreamWriteData declaration clashes with HostMsg.h)
class SSocketMS {
public:
    void Request2015(int count, s32* values);
};
extern SSocketMS lbl_4_bss_54548; // the master-server socket (SNetStartupTask.cpp)
extern "C" {
void fn_4_139B0(const char* text, int a, int b, int c); // a log line (placeholder)
}
#endif

// A new player's first zone: home, money, team.
void SAccountPlayer::InitAccount() {
#ifdef MODULE_SERVER
    s8 team;
    u16 id;
#else
    u16 id;
    s8 team;
#endif
    ZoneEntryInit(&mHome);
#ifdef MODULE_SERVER
    lbl_4_bss_54548.Request2015(1, (s32*)&m5B8);
    char buf[0x100];
    sprintf(buf, "%s\x82\xB3\x82\xF1\x82\xAA \x82\xB9\x82\xA9\x82\xA2\x82\xC9 \x82\xC9\x82\xE3\x82\xA4\x82\xB6\x82\xE5\x82\xA4\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81\x42", GetName()); // "%s joined the world."
    fn_4_139B0(buf, 1, 0, 1);
    SItem* item = MakeItem(0x91);
    if (item) {
        BagAdd((SBag*)m4C8, item, 0);
    }
    gActingList.Forward0(this);
#endif
    if (lbl_804D6DA4 != 0) {
        SetMoney(30, 1);
    }
    if (WorldQuery1() && mTeam4C == -1) {
        mTeam4C = PickSmallestTeam();
        mZone->Touch();
#ifdef MODULE_SERVER
        id = mId;
        team = mTeam4C;
#else
        team = mTeam4C;
        id = mId;
#endif
        if (BeginHostMsg(0x1F4)) {
            HostWriteU16(id);
            HostWriteS8(team);
            EndHostMsg();
        }
        SetHandsAll(1);
    }
}

void SAccountPlayer::SetLeft() {
    m65D = 1;
}

int HostSay(const char* text, bool a, int b); // alone 0xA07F0 (placeholder)
#ifdef MODULE_SERVER
extern s8 gItemNotice; // SItemManager.cpp
int BagCall110B48(SBag* bag, int a);

// Whether the player can leave the world now (server; placeholder).
u8 SAccountPlayer::CanLeave() {
    if (!m65D) {
        return 0;
    }
    if (mFlags48 || (mZone && ((int*)&mZone->mTask)[1]) || ActionId(this) == 2) {
        return 0;
    }
    if (gWorldId != -1 && mZone->mMap != 0x102) {
        return 0;
    }
    return 1;
}
#endif

// The player leaves the world: frees its jump slots everywhere.
void SAccountPlayer::LeaveWorld() {
    if (mZone) {
        HANG();
    }
    PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
    for (; it.mIndex < it.mEnd; it.Next()) {
        ((SAccountPlayer*)it.Get())->FreeSlotOf(this, 0);
    }
#ifdef MODULE_SERVER
    gItemNotice = 1;
    BagCall110B48(GetBag(), 0);
    gItemNotice = 0;
    char buf[0x100];
    sprintf(buf, "%s\x82\xB3\x82\xF1\x82\xAA \x82\xB9\x82\xA9\x82\xA2\x82\xA9\x82\xE7 \x82\xBD\x82\xA2\x82\xB6\x82\xE5\x82\xA4\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81\x42", GetName()); // "%s left the world."
    HostSay(buf, 1, 0);
    gActingList.Forward1(this);
#endif
}

// Moves the player next to other (or to its entry point) if it stands
// where it cannot.
void SAccountPlayer::PlaceNear(SCreature* other) {
    if (!V58((void*)V84(), &mPos) && ActionId(this) != 2) {
        if (other && V58((void*)V84(), &other->mPos)) {
            SetHeading(&other->mPos, (int)&mFacing);
            return;
        }
        Vec2 pos;
        mZone->PickPos(unk2, 0, 1, &pos);
        SetHeading(&pos, (int)&mFacing);
    }
}

void SAccountPlayer::DropCallbacks() {
    for (int i = 0; i < 3; i++) {
        mCallbacks[i].mObj = 0;
        mCallbacks[i].mFunc = 0;
    }
    RequestDropped(&mRequest);
}

void SAccountPlayer::V14C() {
    DropCallbacks();
    SCreature::V14C();
}

void* ScriptWordNew(void* instances, int word); // alone 0x11EF74 (AmeInstance_2.cpp; placeholder)
int ScriptRawOf(void* p);
class ScriptManager;
void ScriptCall11E7A0(void* p, ScriptManager* mgr);
void ScriptCall11E770(ScriptObject* obj);
#ifdef MODULE_SERVER
#define ZONE_INSTANCES 0x22748
#else
#define ZONE_INSTANCES 0x22708
#endif

// Three script arguments, nil at first.
struct ScriptArgs3 {
    ScriptArgs3() {
        r0 = -1;
        r1 = -1;
        r2 = -1;
    }
    ScriptValue* V() { return (ScriptValue*)this; }
    int r0;
    int r1;
    int r2;
};

// The zone's onListenWord(player, target, word) for a word said to a
// creature (0xFFFF: to nobody).
void SAccountPlayer::Target(u16 id, const u8* data) {
    void* str = ScriptWordNew((u8*)mZone + ZONE_INSTANCES, (int)data);
    ScriptArgs3 args;
    args.V()[0] = ScriptValue::Make(ScriptRawOf(ScriptSelf()));
    if (id == 0xFFFF) {
        args.V()[1] = ScriptValue::Make(-3);
    } else {
        args.V()[1] = ScriptValue::Make((id << 2) | 1);
    }
    args.V()[2] = ScriptValue::Make(ScriptRawOf(str));
    void* thread = mZone->StartScript("onListenWord", 3, args.V());
    if (thread) {
        ScriptCall11E7A0(str, (ScriptManager*)thread);
    } else {
        ScriptCall11E770((ScriptObject*)str);
        HANG();
    }
}

// Jumps the creature out of its zone (a zone jump-out of kind 3); 0 when
// it could not (its technique ends then).
u8 JumpOutNow(SCreature* c, int arg) {
    PhenomenonZoneJumpOut jump(3, 0, arg);
    PhenomenonResult result;
    jump.mTarget = c;
    jump.mSource = c;
    result.mFlags = 0;
    result.mDamageResult = 0;
    jump.Apply(&result);
    u8 ok = result.mSuccess;
    if (!ok) {
        EndTechnique(c);
    }
    return ok;
}

void PlayerEventTurn(SAccountPlayer* player, int more) {
    if (ActionId(player) == 2) {
        CreatureEvent(player)->Answer(player, more);
    }
}

// Waits for a script object: func(arg) runs when the player answers.
void SAccountPlayer::AddCallback(ScriptObj* obj, void (*func)(void* arg)) {
    int i;
    for (i = 0; i < 3; i++) {
        if (!mCallbacks[i].mObj) {
            break;
        }
    }
    if (i >= 3) {
        HANG();
    }
    mCallbacks[i].mFunc = func;
    mCallbacks[i].mArg = &mRequest;
    mCallbacks[i].mObj = obj;
    obj->mState = 2;
}

// Lets a waiting script object go on.
void SAccountPlayer::RemoveCallback(ScriptObj* obj) {
    if (obj) {
        if (obj->mState != 2) {
            HANG();
        }
        int i;
        for (i = 0; i < 3; i++) {
            if (mCallbacks[i].mObj == obj) {
                break;
            }
        }
        if (i >= 3) {
            HANG();
        }
        ScriptObjStart(obj);
        mCallbacks[i].mObj = 0;
    }
}

void SAccountPlayer::RunCallbacks() {
    for (int i = 0; i < 3; i++) {
        if (mCallbacks[i].mObj && mCallbacks[i].mFunc) {
            mCallbacks[i].mFunc(mCallbacks[i].mArg);
        }
    }
}

// Buys the script's items (an array of item kinds) for cost.
void SAccountPlayer::BuyItems(ScriptObject* items, int cost) {
    if (GetMoney() - cost >= 0) {
        SetMoney(GetMoney() - cost, 1);
        for (int i = 0; i < GetScriptSlot(items, 0).ToInt(); i++) {
            int kind = GetScriptElement(items, i).ToInt();
            BagDuplicate((SBag*)m4C8, kind);
        }
    }
}

// Pays for a request's items (the request's money and item list).
void SAccountPlayer::PayRequest() {
    RequestItems* data = (RequestItems*)&mRequest.unk8[8];
    AddMoney(data->mMoney, 1);
    for (int i = 0; i < data->mCount; i++) {
        u16 id = data->mIds[i];
        fn_8001983C(gIdObjects, id);
        ((SBag*)m4C8)->Discard(id);
    }
}

void SAccountPlayer::Ask(void* record) {
    AskRecord(&mRequest, record);
}

void PlayerSetActive(void* player, int i, u8 on) {
    if (i < 0 || i >= 5) {
        HANG();
    }
    if (on) {
        ((SAccountPlayer*)player)->m634 |= lbl_800E2808[i];
    } else {
        ((SAccountPlayer*)player)->m634 &= ~lbl_800E2808[i];
    }
    CountActive(i);
}

int PlayerIsActive(void* player, int i) {
    if (i < 0 || i >= 5) {
        HANG();
    }
    return (((SAccountPlayer*)player)->m634 & lbl_800E2808[i]) ? 1 : 0;
}

// The account players with active flag i.
int CountActive(int i) {
    if (i < 0 || i >= 5) {
        HANG();
    }
    u32 bit = lbl_800E2808[i];
    int n = 0;
    CellIter it = CellIter(&gNetObjects, 0, PLAYER_MAX);
    for (; it.mIndex < it.mEnd; it.Next()) {
        SAccountPlayer* p = AsAccountPlayer((SCreature*)it.Get());
        if (p && (p->m634 & bit)) {
            n++;
        }
    }
    return n;
}

extern "C" void fn_800187B8(mpsStream* stream, void* data, u32 size); // reads raw data

// Reads the saved state.
void SAccountPlayer::V174(mpsStream* s) {
    SPlayer::V174(s);
    s->ReadU32((u32*)&m5B8);
    fn_800187B8(s, &mHome, sizeof(mHome));
    fn_800187B8(s, &m610, sizeof(m610));
    s->ReadU16((u16*)&m620);
    fn_800187B8(s, &m634, sizeof(m634));
    s->ReadU32((u32*)&m5C0);
    s->ReadU16((u16*)&m5C4);
    s->ReadU8(&m5C6);
    fn_800187B8(s, mSlots, sizeof(mSlots));
    s->ReadU16((u16*)&mBusy);
    s->ReadU16(&m660);
}

// Writes the saved state.
void SAccountPlayer::V178(mpsStream* s) {
    SPlayer::V178(s);
    s->WriteU32(m5B8);
    s->WriteData(&mHome, sizeof(mHome));
    s->WriteData(&m610, sizeof(m610));
    s->WriteS16(m620);
    s->WriteData(&m634, sizeof(m634));
    s->WriteU32(m5C0);
    s->WriteS16(m5C4);
    s->WriteU8(m5C6);
    s->WriteData(mSlots, sizeof(mSlots));
    s->WriteS16(mBusy);
    s->WriteS16(m660);
}

SCreature* SAccountPlayer::GetHandsLeader() {
    return m62C;
}

SCreature* SAccountPlayer::Partner() {
    SCreature* c = m62C;
    if (!c) {
        return 0;
    }
    if (c->mFlags48 & 8) {
        return 0;
    }
    return c;
}

void SAccountPlayer::SetHandsLeader(SCreature* leader) {
    if (m62C) {
        HANG();
    }
    m62C = leader;
    if (WorldQuery1()) {
        leader->mTeam4C = (s8)(int)mTeam4C;
    }
}

void SAccountPlayer::ClearPartner() {
    if (!m62C) {
        HANG();
    }
    m62C = 0;
}

void PlayerRefresh(void* player) {
    if (!((SAccountPlayer*)player)->V88()) {
        HANG();
    }
    ((SAccountPlayer*)player)->SetBusy(0, 0);
}

FlagAndValue* SAccountPlayer::V88() {
    return (FlagAndValue*)m5B4;
}

void SAccountPlayer::SetBusy(SCreature* by, s16 busy) {
    if (by) {
        m660 = by->mId;
    } else {
        m660 = 0xFFFF;
    }
    mBusy = busy;
}

void SAccountPlayer::ClearBusy() {
    mBusy = -1;
    m660 = 0xFFFF;
}

// Counts the busy time down; when it runs out the business ends (by the
// player that made it, if any).
void SAccountPlayer::UpdateBusy() {
    if (mBusy == -1) {
        return;
    }
    if (mBusy == -2) {
        if (mFlags48 != 0 || !mZone) {
            return;
        }
        EndBusy();
        return;
    }
    u8 nobody = 0;
    if (m660 == 0xFFFF) {
        nobody = 1;
    }
    if (gWorldId != -1) {
        ClearBusy();
        return;
    }
    if (mFlags48 != 0 || !mZone) {
        return;
    }
    if (!nobody && ActionId(this) == 2) {
        return;
    }
    mBusy -= mZone->mFrames;
    if (mBusy <= 0) {
        SAccountPlayer* by = 0;
        if (m660 != 0xFFFF) {
            SCreature* c = (SCreature*)fn_8001983C(&gNetObjects, m660);
            if (c) {
                by = AsAccountPlayer(c);
            }
        }
        FinishBusy(by, nobody);
        ClearBusy();
    }
}

#ifdef MODULE_SERVER
#define PlayerSet490Ex fn_4_E7390
#define PlayerDropFollowers fn_4_2ACD8
#else
#define PlayerSet490Ex fn_2_225F0
#define PlayerDropFollowers fn_2_B98EC
#endif
extern "C" {
void PlayerSet490Ex(void* obj, SCreature* owner, int a, u8* state, int b); // (placeholder)
void PlayerDropFollowers(SPlayer* p);                                     // (placeholder)
}

// Four script arguments, nil at first.
struct ScriptArgs4 {
    ScriptArgs4() {
        r0 = -1;
        r1 = -1;
        r2 = -1;
        r3 = -1;
    }
    ScriptValue* V() { return (ScriptValue*)this; }
    int r0;
    int r1;
    int r2;
    int r3;
};

// The busy time ran out (by: the player that made it; nobody: no one did):
// the player is devilized and sent home.
void SAccountPlayer::FinishBusy(SAccountPlayer* by, u8 nobody) {
    if (!V88()) {
        HANG();
    }
    BusyCharge* f = (BusyCharge*)V88();
    f->mFlag = 1;
    f->mValue = 0;
    u8 freed = 0;
    if (FreeAllSlots() > 0) {
        freed = 1;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x21A)) {
        HostWriteU16(id);
        HostWriteS8(0);
        HostWriteS8(freed);
        EndHostMsg();
    }
    SCondition* cond = &mParams;
    if ((int)cond->mSlots[cond->Find(5)] == 5) {
        cond->Clear(5);
        cond->ShowEnd(5);
    }
    static const u8 kDevil[1] = {0xF0};
    u8 state = kDevil[0];
    PlayerSet490Ex(m490, this, 1, &state, 0);
    SetDevilHome();
    ScriptArgs4 args;
    args.V()[0] = ScriptValue::Make(ScriptRawOf(ScriptSelf()));
    if (by) {
        args.V()[1] = ScriptValue::Make(ScriptRawOf(by->ScriptSelf()));
    } else {
        args.V()[1].mRaw = -1;
    }
    args.V()[2] = ScriptValue::Make(((nobody ? 1 : 0) << 2) | 1);
    args.V()[3] = ScriptValue::Make(((freed ? 1 : 0) << 2) | 1);
    mZone->CallClassMethod("ScenarioDevil", "onDevilizedMsg", 4, args.V());
    if (!nobody && !mZone->CheckEnding() && mZone->mMap != mHome.mMap) {
        Halt(1, 0);
        if (mFollowers.mCount > 0) {
            PlayerDropFollowers(this);
        }
        // (a volatile read: the original loads the point before the map)
        WarpHere(mHome.mMap, 0, 1, *(volatile u16*)&mHome.mPoint, 0.5f);
    }
}

void SAccountPlayer::SetBusyDone() {
    ClearBusy();
    mBusy = -2;
    m660 = 0xFFFF;
}

// Back to idle: drops the busy state and tells the zone.
void SAccountPlayer::EndBusy() {
    if (mZone) {
        ClearBusy();
        BusyCharge* f = (BusyCharge*)V88();
        f->mFlag = 0;
        f->mValue = 0;
        HostAddressZone(this);
        PlayerSendState(this);
        static const u8 kIdle[1] = {0xF0};
        u8 state = kIdle[0];
        PlayerSet490(m490, this, 1, &state);
    }
}

const char* ScriptValueString(const ScriptValue* v, void* image);

// Sets the home to the devil scenario's home point (placeholder).
void SAccountPlayer::SetDevilHome() {
    if (!mZone) {
        HANG();
    }
    AmeThreadArray* threads = &mZone->mThreads;
    ScriptClass* cls = (ScriptClass*)FindScriptClass(&gScriptClasses, "ScenarioDevil");
    ScriptValue zone = threads->CallMethod(cls, "getDevilHomePointZone", 0);
    ScriptValue gen = threads->CallMethod(cls, "getDevilHomePointGen", 0);
    ScriptValue name = threads->CallMethod(cls, "getDevilHomePointName", 0);
    SetHome(zone.ToInt(), gen.ToInt(), ScriptValueString(&name, *(void**)cls), 0);
}

// Frees the jump slots between this player and every other living one;
// how many of this player's were freed.
int SAccountPlayer::FreeAllSlots() {
    SAccountPlayer* p;
    int n = 0;
    PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
    for (; it.mIndex < it.mEnd; it.Next()) {
        p = (SAccountPlayer*)it.Get();
        if (!IsUndead__9CCreatureFv(p)) {
            if (FreeSlotOf(p, 0)) {
                n++;
            }
            p->FreeSlotOf(this, 0);
        }
    }
    return n;
}

#ifdef MODULE_SERVER
extern "C" {
void fn_4_13540(int account);                  // (unk_013160.cpp; placeholder)
void fn_4_EB34C(void* net, u16 id);            // drops a connection (StateClientNone.cpp's NetDisconnect)
void fn_8001BA64(char** out, long value);      // formats a number (main.dol)
}
extern void* gClientsActive;                   // the network connection set
extern const char* const lbl_4_rodata_263B8[]; // "%s (%s) was kicked" (unk_094DC4.cpp)

// Kicks a player off the server (MenuGodGame; placeholder name).
extern "C" u8 fn_4_33750(SAccountPlayer* p) {
    char buf[0x100];
    char id[0x100];
    if (!p->m4EC) {
        return 0;
    }
    fn_4_13540(p->m5B8);
    fn_4_EB34C(gClientsActive, *(u16*)p->m4EC);
    char* out = id;
    fn_8001BA64(&out, p->m5B8);
    sprintf(buf, lbl_4_rodata_263B8[0], p->GetName(), id);
    fn_4_139B0(buf, 0, 0, 1);
    return 1;
}
#endif

// Message 0x116: the player steps on a route node (a warp, or an event).
struct MsgRoute {
    u8 unk0[2];
    /* 0x02 */ u16 mNode;
    /* 0x04 */ f32 mF4;
    /* 0x08 */ s8 mUsed;
    /* 0x0C */ f32 mX;
    /* 0x10 */ f32 mY;
    /* 0x14 */ f32 mAngle;
};
// Where a route node is and where it leads (placeholder names).
struct RouteDest {
    int mKind;
    u16 mIndex;
    s8 mUsed;
    s8 mLinked;
    s16 mMap;
    u16 mPoint;
};
// A spot a player is put on (SPlayer.cpp; placeholder).
struct PlayerSpot {
    s16 mMap;
    Vec2 mPos;
    f32 mAngle;
};
int RouteNodeKind(CameraField* f, u16 id, u16* index); // SerLoader.cpp
u8 RouteLink(CameraField* f, u16 node, u16* to, u16* how); // SerLoader.cpp
#ifdef MODULE_SERVER
#define PlayerPutAt fn_4_2DA74
#else
#define PlayerPutAt fn_2_BC31C
#endif
extern "C" void PlayerPutAt(SPlayer* p, PlayerSpot* spot); // (SPlayer.cpp; placeholder)

static inline bool NodeUsed(CameraField* f, u16 node) { return f->mRoute.mNodes[node].mKind != 0; }

void SAccountPlayer::Recv116(const MsgRoute* msg) {
#ifdef MODULE_SERVER
    int r;
#else
    u16 id;
#endif
    RouteDest d;
    PlayerSpot spot;
    int reason = -1;
    SZone* zone;
    u8 failed = 0;
    if (mFlags48) {
        return;
    }
    zone = mZone;
    if (!zone) {
        HANG();
    }
    CameraField* field = ((Camera*)zone)->GetField();
    d.mKind = RouteNodeKind(field, msg->mNode, &d.mIndex);
    d.mUsed = NodeUsed(field, msg->mNode);
    d.mLinked = RouteLink(field, msg->mNode, (u16*)&d.mMap, &d.mPoint);
    if (mHp > 0 && ActionId(this) != 2 && !V74()) {
        if (d.mLinked) {
            if (CanMoveParty(&reason)) {
                WarpHere(d.mMap, 0, 0, d.mPoint, msg->mF4);
                return;
            }
            failed = 1;
        } else {
            if (msg->mUsed != d.mUsed) {
                HostSendEscaped(this);
#ifdef MODULE_SERVER
                u16 id = mId;
                s8 used = d.mUsed;
#else
                s8 used = d.mUsed;
                u16 id = mId;
#endif
                if (BeginHostMsg(0x21C)) {
                    HostWriteU16(id);
                    HostWriteS8(used);
                    EndHostMsg();
                }
            }
            if (d.mUsed) {
                spot.mPos.x = msg->mX;
                spot.mPos.y = msg->mY;
                spot.mAngle = msg->mAngle;
                PlayerPutAt(this, &spot);
            }
            zone->GenEvent(this, msg->mNode, d.mUsed != 0);
            return;
        }
    }
    HostSendEscaped(this);
#ifdef MODULE_SERVER
    u16 id = mId;
#else
    id = mId;
#endif
    if (BeginHostMsg(0x21D)) {
        HostWriteU16(id);
        EndHostMsg();
    }
    if (failed) {
#ifdef MODULE_SERVER
        r = reason;
#else
        int r = reason;
#endif
        if (BeginHostMsg(0x172)) {
            HostWriteSize(r);
            EndHostMsg();
        }
    }
}

// Message 0x10D: sorts the player's bag.
void SAccountPlayer::Recv10D(const void* msg) {
    SortItems((ItemList*)((u8*)GetBag() + 0x4C));
    HostSendEscaped(this);
    u16 id = mId;
    if (BeginHostMsg(0x220)) {
#ifdef MODULE_SERVER
        HostWriteU16(id);
#else
        HostWriteS16(id);
#endif
        EndHostMsg();
    }
}

// Message 0x10E: shows an item to a creature (gift; placeholder layout).
struct MsgGift {
    u8 unk0[2];
    /* 0x2 */ u16 mItem;
    /* 0x4 */ int mArg;
    /* 0x8 */ u16 mTo; // 0xFFFF: nobody
};
int CreatureEventId(SCreature* creature); // SCreature.cpp
extern s8* const gTextAskBusy;  // alone 0x5EE08 (unk_115184.cpp; placeholder)
extern s8* const gTextAskBusy2; // alone 0x5EE0C (placeholder)

void SAccountPlayer::Recv10E(const MsgGift* msg) {
    u16 id;
    if (msg->mItem == 0xFFFF) {
        HANG();
    }
    if (mHp > 0 && !CanGuard() && ActionId(this) != 2) {
        u16 itemId = msg->mItem;
        u16 to = msg->mTo;
        void* item = fn_8001983C(gIdObjects, itemId);
        SCreature* c = mZone->Find(to);
        if (item) {
            if (to != 0xFFFF && !c) {
                goto refused;
            }
            if (c && !c->V150()) {
                if (CreatureEventId(c) < 10 && !c->CanGuard() && c->mHp > 0 && c->mNoWarp <= 0 && !c->V4C()->IsActionBlocked()) {
                    if (c->mParams.mSlots[2] == 4) {
                        c->Run2(gTextAskBusy);
                        goto refused;
                    }
                    if (c->mParams.mSlots[6] == 10) {
                        c->Run2(gTextAskBusy2);
                        goto refused;
                    }
                    ScriptArgs3 args;
                    args.V()[0] = ScriptValue::Make((itemId << 2) | 1);
                    args.V()[1] = ScriptValue::Make((msg->mArg << 2) | 1);
                    args.V()[2] = ScriptValue::Make(ScriptRawOf(ScriptSelf()));
                    void* thread;
                    if (mParams.mSlots[3] == 5) {
                        thread = c->StartOwnScript("onGiftShownNetIDInvisible", 3, args.V());
                    } else {
                        thread = c->StartOwnScript("onGiftShownNetID", 3, args.V());
                    }
                    if (thread) {
                        c->BindGiftEvent(thread, this, itemId, msg->mArg);
                        return;
                    }
                    goto refused;
                }
                SetAction(new (this) StateSCreatureShowGift(1));
                return;
            }
            SetAction(new (this) StateSCreatureShowGift(itemId, msg->mArg, to, 0));
            return;
        }
    refused:
        HostSendEscaped(this);
        id = mId;
        if (BeginHostMsg(0x249)) {
            HostWriteU16(id);
            EndHostMsg();
        }
    }
}

u8 ListHas(void* list, void* p);      // alone 0x20C0 (placeholder)
void BagTake(SBag* bag, SItem* item); // alone 0x110894 (placeholder)
extern s8* const gTextGiftTimeout;    // (unk_115184.cpp; placeholder)
extern s8* const gTextGiftRefused;
extern s8* const gTextGiftBagFull;

// Message 0x10F: trades an item (or money) for what another player shows.
void SAccountPlayer::Recv10F(const MsgGift* msg) {
    if (msg->mItem == 0xFFFF) {
        HANG();
    }
    if (mHp > 0 && !CanGuard() && ActionId(this) != 2) {
        u16 myKind;
        SItem* mine;
        u16 kind;
        u16 obj;
        int amount;
        SAccountPlayer* other;
        SItem* theirs;
        u16 to = msg->mTo;
        u16 itemId = msg->mItem;
        mine = (SItem*)fn_8001983C(gIdObjects, itemId);
        SCreature* c = mZone->Find(to);
        if (!mine) {
            return;
        }
        if (!ListHas((u8*)GetBag() + 0x4C, mine)) {
            return;
        }
        if (to != 0xFFFF && !c) {
            return;
        }
        if (ActionId(c) != 3) {
            return;
        }
        other = ToAccountPlayer(c);
        StateSCreatureShowGift* st = (StateSCreatureShowGift*)other->mActionStates.Cur();
        kind = st->mKind;
        obj = st->mObj;
        myKind = mine->mId;
        u16 target = st->mTarget;
        amount = st->mAmount;
        theirs = 0;
        if (obj != 0xFFFF) {
            SItem* t = (SItem*)fn_8001983C(gIdObjects, obj);
            theirs = t;
            if (!t) {
                return;
            }
        }
        if (target != 0xFFFF && target != mId) {
            Run2(gTextGiftRefused);
            other->Run2(gTextGiftTimeout);
            return;
        }
        if (other->mHp <= 0 || other->mParams.IsActionBlocked()) {
            return;
        }
        u8 gave = 0;
        u8 got = 0;
        if (kind != 0x77 && (int)mine->mId == 0x77) {
            SBag* bag = GetBag();
            if (bag->mFree == bag->mCount) {
                Run2(gTextGiftBagFull);
                other->Run2(gTextGiftTimeout);
                return;
            }
        }
        if (kind == 0x77 && (int)mine->mId != 0x77) {
            SBag* bag = other->GetBag();
            if (bag->mFree == bag->mCount) {
                Run2(gTextGiftTimeout);
                other->Run2(gTextGiftBagFull);
                return;
            }
        }
        if (kind == 0x77) {
            int left = AddMoney(amount, 1);
            if (amount == left) {
                Run2(gTextGiftBagFull);
                other->Run2(gTextGiftTimeout);
                return;
            }
            other->AddMoney(left - amount, 1);
            gave = 1;
        }
        if ((int)mine->mId == 0x77) {
            int left = other->AddMoney(msg->mArg, 1);
            if (msg->mArg == left) {
                Run2(gTextGiftTimeout);
                other->Run2(gTextGiftBagFull);
                return;
            }
            AddMoney(left - msg->mArg, 1);
            got = 1;
        }
        if (!gave) {
            if (theirs->mState & 1) {
                other->Unequip(theirs, 1);
            }
            BagTake(other->GetBag(), theirs);
        }
        if (!got) {
            if (mine->mState & 1) {
                Unequip(mine, 1);
            }
            BagTake(GetBag(), mine);
        }
        if (!gave) {
            BagAdd(GetBag(), (SItem*)fn_8001983C(gIdObjects, obj), 1);
        }
        if (!got) {
            BagAdd(other->GetBag(), (SItem*)fn_8001983C(gIdObjects, itemId), 1);
        }
        HostAddressZone(this);
        u16 id = mId;
        if (BeginHostMsg(0x1DF)) {
            HostWriteU16(id);
            HostWriteU16(kind);
            EndHostMsg();
        }
        u16 otherId = other->mId;
        if (BeginHostMsg(0x1DF)) {
            HostWriteU16(otherId);
            HostWriteU16(myKind);
            EndHostMsg();
        }
        other->Escape();
    }
}

void SAccountPlayer::Flee() {
    EscapeIfFleeing();
}

// Message 0x115: equips or unequips an item.
#include "game/ManualMsgSender.h"
// The host's ManualMsgSender (HostMsg0A3084.cpp).
class SManualMsgSender : public ManualMsgSender {
public:
    ~SManualMsgSender();
    SManualMsgSender();
    virtual u8 BeginMsg(u16 id);
    virtual void EndMsg();
    virtual void WriteU16(u16 value);
    virtual void WriteU32(u32 value);
    virtual void WriteData(void* data, u32 size);
};
extern SManualMsgSender gSManualMsgSender;

// Message 0x111: gives a gift to a creature.
void SAccountPlayer::Recv111(const MsgU16* msg) {
    if (ActionId(this) != 2 && mHp > 0 && !CanGuard()) {
        SCreature* c = mZone->Find(msg->mValue);
        if (c && ActionId(c) != 2) {
            c->GiveGiftTo(this);
        }
    }
    if (ActionId(this) != 2) {
        HostSendEscaped(this);
        u16 id = mId;
        if (BeginHostMsg(0x268)) {
            HostWriteU16(id);
            EndHostMsg();
        }
    }
}

// Message 0x112: throws away an item from the bag.
void SAccountPlayer::Recv112(const MsgU16* msg) {
#ifdef MODULE_SERVER
    int slot;
    u16 id;
#else
    u16 id;
    int slot;
#endif
    SItem* item = GetBag()->Find(msg->mValue);
    if (item) {
        if (mFlags48) {
            HostSendEscaped(this);
            slot = msg->mValue;
            id = mId;
            if (BeginHostMsg(0x238)) {
                HostWriteU16(id);
                HostWriteU16(slot);
                HostWriteS8(0);
                EndHostMsg();
            }
        } else {
            if (item->mState & 1) {
                Unequip(item, 1);
            }
            GetBag()->Discard(msg->mValue);
            HostSendEscaped(this);
#ifdef MODULE_SERVER
            u16 id = mId;
#else
            id = mId;
#endif
            if (BeginHostMsg(0x1F3)) {
                HostWriteU16(id);
                HostWriteSize(10);
                HostWriteU8(100);
                HostWriteS16(0);
                EndHostMsg();
            }
        }
    }
}

// Message 0x113: shows the gift in the bag.
void SAccountPlayer::Recv113(const void* msg) {
    if (mHp > 0 && !CanGuard() && ActionId(this) != 2) {
        u8 busy = 0;
        if (V74() || V78()) {
            busy = 1;
        }
        if (!busy) {
            SItem* gift = (SItem*)BagHasRoom(GetBag());
            if (gift && m4EC && ActionId(this) != 3) {
                SetAction(new (this) StateSCreatureShowGift(PassConst(gift->mNetId), 0, 0xFFFF, 1));
            }
        }
    }
}

void SAccountPlayer::Recv115(const MsgEquip* msg) {
    if (ActionId(this) != 2 && mHp > 0) {
        SetAction(new (this) StateSAccountPlayerEquip(this, msg->mSlot, msg->mEquip != 0));
    }
}

// Message 0x11C: a tele-transport to another player.
// Message 0x11B: lists the other players in the world.
void SAccountPlayer::Recv11B(const void* msg) {
    HostSendEscaped(this);
    mpsStream* s = (mpsStream*)gSManualMsgSender.Begin(0x244);
    s->WriteS16(mId);
    if (ActionId(this) == 2) {
        s->WriteU32(0);
    } else {
        PlayerParty party;
        PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
        for (; it.mIndex < it.mEnd; it.Next()) {
            if (this != (SCreature*)it.Get()) {
                party.Add((SCreature*)it.Get());
            }
        }
        s->WriteU32(party.Count());
        PlayerParty* pp = &party;
        for (PartyIter i(pp); i.Valid(); i.Next()) {
            s->WriteS16((*i.mCur)->mId);
        }
        for (PartyIter i(pp); i.Valid(); i.Next()) {
            s->WriteData((void*)(*i.mCur)->GetName(), 0xD);
        }
    }
    gSManualMsgSender.Send();
}

void SAccountPlayer::Recv11C(const MsgTele* msg) {
    if (ActionId(this) != 2) {
        UseTechniqueAs(0x20, 2, mId, 0);
        void* item;
        SAccountPlayer* to = FindPlayer(msg->mTo);
        item = fn_8001983C(gIdObjects, msg->mItem);
        if (ActionId(this) == 8) {
            ((STechniqueFeatTeleTransport*)((u8*)mActionStates.Cur() + 0x1C))->SetArgs((int)item, msg->m4, to);
        }
    }
}

void SAccountPlayer::Recv11F(const MsgInt* msg) {
    ReplyInt149110(&mRequest, msg->mValue);
}

void SAccountPlayer::Recv120(const MsgText* msg) {
    ReplyText(&mRequest, msg->mId, msg->mText);
}

#ifdef MODULE_SERVER
extern "C" {
void fn_80029A04(int a);                // (main.dol; placeholder)
void fn_800295EC(int a, int b, int c);  // (main.dol; placeholder)
}
#else
extern "C" void fn_2_9F260(int a, int b, int c); // a jingle (placeholder)
#endif

// The return-home event ended: tells the client and sends the player home.
void ReturnHomeDone(void* obj, SAccountPlayer* p) {
    HostSendEscaped(p);
    u16 id = p->mId;
    if (BeginHostMsg(0x21E)) {
        HostWriteU16(id);
        HostWriteU8(1);
        EndHostMsg();
    }
    p->ReturnHome(2, 1);
}

// Message 0x114: the player gives up and returns home (a devil retreats).
void SAccountPlayer::Recv114(const void* msg) {
    s16 map;
    u16 id;
    if (mFlags48) {
        return;
    }
    if (ActionId(this) == 2) {
        return;
    }
    if (IsUndead__9CCreatureFv(this)) {
        SZone* zone = mZone;
        if (!zone) {
            HANG();
        }
        ScriptClass* cls = (ScriptClass*)FindScriptClass(&gScriptClasses, "ScenarioDevil");
        ScriptValue arg = ScriptValue::Make(ScriptRawOf(ScriptSelf()));
        zone->mThreads.CallMethod(cls, "onDevilRetreat", 1, &arg);
    }
    map = mHome.mMap;
    if (!CanStartList(map, -1)) {
        HostSendEscaped(this);
        if (BeginHostMsg(0x172)) {
            HostWriteSize(1);
            EndHostMsg();
        }
        id = mId;
        if (BeginHostMsg(0x21E)) {
            HostWriteU16(id);
            HostWriteU8(0);
            EndHostMsg();
        }
        m622 = map;
        m624 = 0;
        return;
    }
    if (lbl_804D6DA4 == 0) {
        if (mZone) {
            mZone->SetFlag538();
        }
        ScriptValue arg = ScriptValue::Make(ScriptRawOf(ScriptSelf()));
        mZone->CallScript("onFirstPlayReturnHomeByDead", 1, &arg, 1)->AddWait((void*)ReturnHomeDone, this);
#ifdef MODULE_SERVER
        fn_80029A04(4);
        fn_800295EC(0x3F, 100, 1);
#else
        fn_2_9F260(0x3F, 100, 0);
#endif
        return;
    }
    ReturnHomeDone(0, this);
}


// Message 0x121: lists the players holding this player's jump slots.
void SAccountPlayer::Recv121(const void* msg) {
    HostSendEscaped(this);
    mpsStream* s = (mpsStream*)gSManualMsgSender.Begin(0x23D);
    s->WriteS16(mId);
    for (u32 i = 0; i < ACCOUNT_SLOTS; i++) {
        if (mSlots[i] != 0xFFFF) {
            SAccountPlayer* p = FindPlayer(mSlots[i]);
            if (p) {
                s->WriteS16(p->mId);
                s->WriteData((void*)p->GetName(), 0xD);
                s->WriteS8(p->m4EC != 0);
            }
        }
    }
    s->WriteS16(-1);
    gSManualMsgSender.Send();
}

// Message 0x122: frees the jump slots between this player and another.
void SAccountPlayer::Recv122(const MsgInt16* msg) {
    FreeSlot(msg->mId, 1);
    SAccountPlayer* p = FindPlayer(msg->mId);
    if (p) {
        p->FreeSlotOf(this, 1);
    }
}

// Message 0x123: a chat line (0: to a player, 1: to the jump-slot holders,
// 2: to everyone).
struct MsgSay {
    u8 unk0[2];
    /* 0x2 */ s16 mKind;
    /* 0x4 */ u16 mItem;
    /* 0x6 */ u16 mTo;
    /* 0x8 */ int mLen;
    /* 0xC */ char mText[1];
};
#ifdef MODULE_SERVER
extern "C" {
extern const char* const lbl_4_rodata_263D0[]; // (placeholder)
extern const char* const lbl_4_rodata_263D4[]; // (placeholder)
extern const char* const lbl_4_rodata_263E0[]; // (placeholder)
void fn_80029A78(int a, int b, int c, int d, int e, int f); // a sound (main.dol; placeholder)
}
static inline const char* Label263D0() { return lbl_4_rodata_263D0[0]; }
static inline const char* Label263D4() { return lbl_4_rodata_263D4[0]; }
static inline const char* Label263E0() { return lbl_4_rodata_263E0[0]; }
#endif

void SAccountPlayer::Recv123(const MsgSay* msg) {
#ifdef MODULE_SERVER
    u8* item = (u8*)fn_8001983C(gIdObjects, msg->mItem);
#else
    fn_8001983C(gIdObjects, msg->mItem);
#endif
    const char* text = ((Condition*)GetStatus())->SealText(msg->mText);
    switch (msg->mKind) {
#ifdef MODULE_SERVER
    case 0: {
        if (item[4] != 3) {
            break;
        }
        SAccountPlayer* to = FindPlayer(msg->mTo);
        if (!to) {
            SayTo(this, Label263E0(), 0, 0);
            break;
        }
        if (!to->m4EC) {
            SayTo(this, Label263E0(), 0, 0);
            break;
        }
        SayTo(to, Label263D0(), 0, 1);
        SayTo(to, text, 0, 0);
        SayTo(this, Label263D4(), 0, 0);
        SayTo(this, text, 0, 0);
        break;
    }
    case 1:
        SayTo(this, Label263D4(), 0, 0);
        SayTo(this, text, 0, 0);
        for (u32 i = 0; i < PLAYER_MAX; i++) {
            SAccountPlayer* p = FindPlayer(mSlots[i]);
            if (p && p->m4EC) {
                SayTo(p, Label263D0(), 0, 1);
                SayTo(p, text, 0, 0);
            }
        }
        break;
#else
    case 0:
    case 1:
        break;
#endif
    case 2:
        HostSay(text, 0, 0);
#ifdef MODULE_SERVER
        fn_80029A78(0x13, 0x64, 0x40, 0, 0, 0);
#endif
        break;
    }
}

void SAccountPlayer::Recv124(const MsgList* msg) {
    ReplyList(&mRequest, msg->mCount, (u16*)msg->mIds, msg->m18);
}

void SAccountPlayer::Recv125(const MsgList* msg) {
    ReplyObjects(&mRequest, msg->mCount, (u16*)msg->mIds, msg->m18);
}

void SAccountPlayer::Recv126(const MsgByte* msg) {
    ReplyU814937C(&mRequest, msg->mValue);
}

void SAccountPlayer::Recv127(const MsgByte* msg) {
    ReplyU81493C8(&mRequest, msg->mValue);
}

void SAccountPlayer::Recv128(const MsgInt* msg) {
    ReplyInt149414(&mRequest, msg->mValue);
}

// Message 0x129: gives up a valuable (by its position); replies its ID.
void SAccountPlayer::Recv129(const MsgInt* msg) {
    int id = 0;
    if (msg->mValue >= 0) {
        SItem* item = ValuableAt((ItemList*)((u8*)m4C8 + 0x4C), msg->mValue);
        if (!item) {
            HANG();
        }
        id = item->mId;
        BagRemove((SBag*)m4C8, item);
    }
    ReplyU16149460(&mRequest, id);
}

// Message 0x12A: makes an item (by kind) in the bag; replies the kind.
void SAccountPlayer::Recv12A(const MsgU16* msg) {
    if (msg->mValue) {
        SItem* item = MakeItem(msg->mValue);
        if (item) {
            if (!BagAdd((SBag*)m4C8, item, 1)) {
                delete item;
            }
        }
    }
    ReplyU161494AC(&mRequest, msg->mValue);
}

// Message 0x12B: throws an item away; replies its kind (or the error).
void SAccountPlayer::Recv12B(const MsgDrop* msg) {
    int result = -2;
    int value = msg->mValue;
    if (value >= 0) {
        SItem* item = (SItem*)fn_8001983C(gIdObjects, msg->mItem);
        if (item) {
            result = item->mId;
            if (item->mState & 1) {
                Unequip(item, 1);
            }
            GetBag()->Discard(msg->mItem);
        }
    } else {
        result = value;
    }
    ReplyInt1495C4(&mRequest, result);
}

void SAccountPlayer::Recv12C(const void* msg) {
    ReplyInt149610(&mRequest, 0);
}

void SAccountPlayer::Recv12D(const MsgU16* msg) {
    ReplyObject(&mRequest, msg->mValue);
}

void SAccountPlayer::Recv12E(const void* msg) {
    ReplyOne__FP7Request(&mRequest, mId);
}

void SAccountPlayer::Recv12F(const void* msg) {
    SetLeft();
}

#ifdef MODULE_SERVER
extern "C" {
void fn_4_99890(TState<GodSystem>* state, const char* text); // a message on the screen (placeholder)
extern const char* const lbl_4_rodata_263B0[];
}
static inline const char* Label263B0() { return lbl_4_rodata_263B0[0]; }
#endif

// Message 0x130: the server shows a message on the god screen.
void SAccountPlayer::Recv130(const void* msg) {
#ifdef MODULE_SERVER
    fn_4_99890(gActingList.mState, Label263B0());
#endif
}

void SAccountPlayer::Recv131(const MsgInt* msg) {
    SetMoney(msg->mValue, 1);
}

// Message 0x132: sets the player's experience.
// Identity inline: passing a value through it changes MWCC's register allocation (docs/permuter.md).
template <class T> static inline T ReadRef(T& v) { return v; }
void SAccountPlayer::Recv132(const MsgInt* msg) {
    PhenomenonAddExp exp(msg->mValue - mExp);
    PhenomenonResult res;
    res.mFlags = 0;
    res.mDamageResult = 0;
    Receive(&exp, &res, 0);
    TechniqueMsg tm;
    tm.Add(&res);
    mZone->Touch();
    u16 id = ReadRef(mId);
    u8* data = tm.mWriter.Begin();
    u32 size = tm.mWriter.Size();
    if (BeginHostMsg(0x1F5)) {
        HostWriteU16(id);
        HostWriteU8(6);
        HostWriteU32(0);
        HostWriteSize(size);
        HostWriteData(data, size);
        EndHostMsg();
    }
}

// Message 0x133: duplicates an item in the bag.
void SAccountPlayer::Recv133(const MsgDup* msg) {
    u32 n = msg->mCount;
    for (u32 i = 0; i < n; i++) {
        BagDuplicate(GetBag(), msg->mItem);
    }
    if (ActionId(this) == 1) {
        ShowGift();
    }
}

void SAccountPlayer::Recv134(const void* msg) {
}

void SAccountPlayer::Recv135(const MsgByte* msg) {
    SetLookPart(msg->mValue, 1);
}

// Message 0x117: a word said to a creature.
void SAccountPlayer::Recv117(const MsgWord* msg) {
    SCreature* c = mZone->Find(msg->mId);
    if (c && ((c->mType & 0x40) || (c->mType & 0x80))) {
        c->ListenWord(this, (int)msg->mWord);
    }
}

void SAccountPlayer::Recv118(const MsgTarget* msg) {
    Target(msg->mId, msg->mData);
}

// Message 0x119: talks to a creature.
void SAccountPlayer::Recv119(const MsgU16* msg) {
    if (mHp > 0 && ActionId(this) != 3) {
        if (mZone) {
            SCreature* c = mZone->Find(msg->mValue);
            if (c) {
                c->OnAsk(this);
            }
        }
        if (ActionId(this) != 2) {
            HostSendEscaped(this);
            u16 id = mId;
            if (BeginHostMsg(0x268)) {
                HostWriteU16(id);
                EndHostMsg();
            }
        }
    }
}

// Message 0x11A: searches a field point.
void SAccountPlayer::Recv11A(const MsgU16* msg) {
    if (ActionId(this) != 2 && mHp > 0) {
        if (mZone) {
            mZone->Search(this, msg->mValue);
        }
        if (ActionId(this) != 2) {
            HostSendEscaped(this);
            u16 id = mId;
            if (BeginHostMsg(0x268)) {
                HostWriteU16(id);
                EndHostMsg();
            }
        }
    }
}

void SAccountPlayer::Recv11D(const void* msg) {
    if (mZone == 0) {
        return;
    }
}

void SAccountPlayer::Recv11E(const void* msg) {
    if (mZone == 0) {
        return;
    }
}

void SAccountPlayer::Recv136(const void* msg) {
    if (m165) {
        EndActing(1);
    }
}

void SAccountPlayer::Recv137(const void* msg) {
    SetLeft();
}

SAccountPlayer* ToAccountPlayer(SCreature* creature) {
    if (creature->mType != 0x8011) {
        HANG();
    }
    return (SAccountPlayer*)creature;
}

FlagAndValue* SAccountPlayer::V8C() {
    return (FlagAndValue*)m5B4;
}

bool SAccountPlayer::V150() {
    return m4EC != 0;
}

#ifdef MODULE_SERVER
ItemArrayIter::ItemArrayIter(SItem** items, int count, int reverse) {
    mBegin = items;
    mEnd = items + count;
    mCount = count;
    mReverse = reverse;
    Reset();
}

void ItemArrayIter::Reset() {
    mCur = mReverse == 0 ? mBegin : mEnd - 1;
}

u8 ItemArrayIter::IsEnd() {
    u8 end = 0;
    SItem** cur = mCur;
    if (cur >= mEnd || cur < mBegin) {
        end = 1;
    }
    return end;
}

void ItemArrayIter::Next() {
    if (IsEnd()) {
        while (true) {
        }
    }
    if (mReverse == 0) {
        mCur++;
    } else {
        mCur--;
    }
}
#endif

// A party member that cannot move along: guarding, or down and not
// revived by the leader.
static inline int Team(SCreature* c) { return c->mTeam4C; }
static inline bool IsStuck(SCreature* c, SAccountPlayer* leader) {
    return c->CanGuard() || (c->mHp <= 0 && ResolveFirst(c) != leader);
}
