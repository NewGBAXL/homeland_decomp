// The zone manager (alone unk_1088DC, server PlayerNetIDArray.cpp): the
// pools of object lists and their nodes, the object list being built (an
// event: a set of objects that act together), and moving players between
// zones (each move is a SZoneCollectInfo: the players' ids, the target
// zone and position). Callees without stable names go through
// game/ScriptBuiltinCallees.h. Names are placeholders.
// NONMATCHING: the zone-move creators (MoveZone, MoveMaps, MovePlayers,
// MoveAll: 89-95%) and CommitMove (97%): the original stores the move's
// angle through a stack temp and a word copy (an Angle passed by value)
// and calls the serial before GetDirAngle; ZoneOf (96%), StartList/
// AddToList (97%), PlaceNode (98%), UpdateLists, CommitList and state 3
// (99%+): register and stack-slot order. Alone's .data counts the weak
// PlayerNetIDArray vtable copy as extra (the linker kept SNetStartupTask's).
// Tried (2026-12-16): an `Angle angle` constructor parameter puts its
// copy before every other argument; with the serial as `const int&`
// ahead of it the order comes right (MoveAll 89 -> 93) but MoveZone drops,
// as the original also loads VEC2_ZERO.x and .y before the other calls.
// Leads outside this file: List10C::Add takes no argument in the original
// (AddToList passes nothing in r4; with Add() it is exact); StartList's
// last parameter is u16 (CommitMove passes mTarget unextended: 98.4%);
// MoveMaps's cue is a pointer (cmplwi; the text SBC_A0888 shows).
// StartList's fresh flag matches (99.2%) only through an int-returning
// predicate helper, which was not kept.
// MoveMaps, MovePlayers and MoveAll pass the zone a player is leaving to
// FlagZone, as the original does. An earlier draft passed 0, which scored
// higher for MoveMaps (92.9% against 91.5% now) but left those zones'
// scripts running, so players could stay stuck after a zone load in the
// full-source build. Keep the zone argument.
#include "types.h"
#include "game/common.h"
#include "game/Camera.h"
#include "game/HostRodata.h"
#include "game/main/CellArray.h"
#include "game/ZonePools.h"
#include "game/HostMsg.h"
#include "game/ScriptBuiltinCallees.h"

#define HANG() while (true) {}

// A second table after HostRodata.h's (124 words; nothing here reads it).
#ifdef MODULE_SERVER
static const u32 sZoneTable[124] = {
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
    0x1070108, 0x109010A, 0x12F0130, 0x140FFFF, 0x6000, 0x6000, 0xC000, 0x4000,
    0x10000, 0x4000, 0x14000, 0xC000,
};
#else
static const u32 sZoneTable[124] = {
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
    0x1070108, 0x109010A, 0x12F0130, 0x140FFFF, 0x6000, 0x6000, 0xC000, 0x4000,
    0x10000, 0x4000, 0x14000, 0xC000,
};
#endif

// The zone script events a finished list raises.
static const char sOnEnterPlayers[] = "onEnterPlayers";
static const char sOnEnterPlayersFromLobby[] = "onEnterPlayersFromLobby";

extern "C" void* memset(void* dst, int c, u32 n);

#ifdef MODULE_SERVER
#define PLAYER_MAX 0x23
#define ZONE_MAP 0x104   // SZone: its map id
#define ZONE_STATE 0x524 // SZone: 1 while it unloads
#define ZONE_LOAD 0x510  // SZone: its load state (2-3: loaded)
#define ZONE_NEXT 0x54C  // SZone: the point it sends its players to next
extern u8 sBitsAC[];
#define ZONE_FLAGS sBitsAC // zones' flags (0x146 bits; SZoneManager.cpp)
#else
#define PLAYER_MAX 0x12
#define ZONE_MAP 0xC0
#define ZONE_STATE 0x4E4
#define ZONE_LOAD 0x4D0
#define ZONE_NEXT 0x50C
extern u8 sBitsAC[];
#define ZONE_FLAGS sBitsAC
#endif
#define ZONE_FLAG_MAX 0x146

class SZone;
class SCreature;

// An object list (List10C520.cpp).
struct PoolEntry10C;
class List10C {
public:
    PoolEntry10C* Add(void* user);
    static void* operator new(unsigned long size);
    static void operator delete(void* p);
    List10C(void* a, void* b, void* c, int d, u8 e, s16 f, s16 g, u8 h);
    ~List10C();
    int UseA();
    int UseB();
    int Tick();
    void SetNext(List10C* next);
    void Merge(List10C* other);

    /* 0x00 */ int mCount;
    /* 0x04 */ void* mHead;
    /* 0x08 */ void* mTail;
    /* 0x0C */ void* mA;
    /* 0x10 */ int mB;
    /* 0x14 */ void* m14;
    /* 0x18 */ int m18;
    /* 0x1C */ u8 m1C;
    /* 0x20 */ int m20;
    /* 0x24 */ List10C* mNext;
    /* 0x28 */ int mTimer;
    /* 0x2C */ s16 m2C;
    /* 0x2E */ u8 m2E;
    /* 0x30 */ u16 m30;
    /* 0x32 */ u8 m32;
};

// Walks a list's nodes (ListIter10CC00.cpp).
struct ListNode10C {
    SCreature* mObject;
    int mMode; // 0: placed at mPos, 1: at a zone point
    u16 mPoint;
    f32 mAlong; // how far along the point's path
    Vec2 mPos;
    f32 mAngle;
    u32 mFlags; // 1: arrived, 2: ready, 4: placed
    List10C* mList;
};
class ListIter10C {
public:
    ListIter10C(List10C* list);
    void Reset();
    void Next();
    bool IsDone();

    List10C* mList;
    ListNode10C* mCur;
};

class SPlayer;
struct WorldObject;

inline void* operator new(unsigned long, void* p) {
    return p;
}

// Walks a zone's creatures.
struct CreatureIter {
    CreatureIter(void* zone, int from, int count);
    void Next();

    SCreature** mBegin;
    SCreature** mEnd;
    SCreature** mCur;
};

// Walks a zone's objects (CreatureIter-style range).
struct ObjectRange {
    ObjectRange(void* table, int from, int count);
    void Next();

    SCreature** mBegin;
    SCreature** mEnd;
    SCreature** mCur;
};
struct PoolView {
    u8 unk0[4];
    u8* mCells;
    u8 unk8[4];
    int mCellSize;
};
// All net objects.
struct CellIter {
    CellIter(void* array, int start, int count);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int mEnd;
    int mIndex;
};
extern u8 gNetObjects[];
void* GameCallA(void* size);
void GameCallB(void* p);

// A set of maps (up to 40).
struct MapSet {
    MapSet() { mCount = 0; }
    int IndexOf(int map) {
        for (int i = 0; i < mCount; i++) {
            if (map == mMaps[i]) {
                return i;
            }
        }
        return -1;
    }
    u8 Add(int map) {
        if (IndexOf(map) >= 0) {
            return 0;
        }
        if (mCount < 0x28) {
            mMaps[mCount++] = map;
            return 1;
        }
        return 0;
    }
    int At(int i) {
        if (i < 0 || i >= mCount) {
            HANG();
        }
        return mMaps[i];
    }
    void Check(int i) {
        if (i >= mCount) {
            HANG();
        }
    }

    int mMaps[0x28];
    int mCount;
};

extern s32 lbl_804D6DA4; // nonzero: two players
extern int gWorldId;
extern "C" void* fn_8001983C(void* objects, int id); // a net object by id
SCreature* WorldKeyB(void* p);
class SZone;
class CellArrayZones;
extern CellArray sZones;

extern "C" void* fn_80019178(CellArray* array, int index); // CellArray::Get
void Host106D88(void* p);
extern void* gScriptManager;

u8 ListHasPlayer(List10C* list);
SCreature* ToAccountPlayer(SCreature* c);

void ListNodeEnter(List10C* list, ListNode10C* node);

int DropFramesAtLeast30(int a);

struct PlaceObject;
extern "C" {
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
f32 fn_8000874C(const Vec2* from, const Vec2* to);
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance);
}
f32 NormalizeAngle(f32 angle);

class SZone {
public:
    Vec2 Place(PlaceObject* obj, const Vec2* pos);
    bool IsFreeSpot(Vec2* pos, int a, f32 size);
    void Unlock();
    void EnterPlayers(SCreature** players, int count, int kind, u8 a, const char* event);
    void PlacePlayers(SCreature** players, int count);
    void Start();
    void Load();
    void Lock();
    void LeaveHero(SCreature* c);
    void RemoveCreature(SCreature* c);
    void SetFlag538();
    void Touch();
    u16 Update1017BC();
};
void ListObjects(List10C* list, WorldObject** out);
void ListObjectIds(List10C* list, u16* out);
void CollectPlayers(void* list, void* user, WorldObject** out, int* count);
int DropDelay2(int a);
void HostAddressPlayers(SPlayer** players, int count);

// The host creature as far as used here (its vtable is at +0x54).
#define SLOT(n) virtual void S##n();
class SCreature {
public:
    SCreature* LinkRoot();

    u8 mBase[0x54];
    virtual ~SCreature();
    SLOT(C) SLOT(10) SLOT(14) SLOT(18) SLOT(1C) SLOT(20) SLOT(24) SLOT(28) SLOT(2C) SLOT(30)
    SLOT(34) SLOT(38) SLOT(3C) SLOT(40) SLOT(44) SLOT(48) SLOT(4C) SLOT(50) SLOT(54) SLOT(58)
    SLOT(5C) SLOT(60) SLOT(64) SLOT(68) SLOT(6C) SLOT(70)
    virtual bool V74() const; // slot 0x74
    virtual bool V78() const; // slot 0x78
    SLOT(7C) SLOT(80)
    SLOT(84) SLOT(88) SLOT(8C)
    virtual void V90(int a); // slot 0x90
    SLOT(94) SLOT(98) SLOT(9C) SLOT(A0) SLOT(A4) SLOT(A8)
    SLOT(AC) SLOT(B0) SLOT(B4) SLOT(B8) SLOT(BC) SLOT(C0) SLOT(C4) SLOT(C8) SLOT(CC) SLOT(D0)
    SLOT(D4) SLOT(D8) SLOT(DC) SLOT(E0) SLOT(E4) SLOT(E8) SLOT(EC) SLOT(F0) SLOT(F4) SLOT(F8)
    SLOT(FC) SLOT(100) SLOT(104) SLOT(108) SLOT(10C) SLOT(110) SLOT(114) SLOT(118) SLOT(11C)
    SLOT(120) SLOT(124) SLOT(128) SLOT(12C) SLOT(130) SLOT(134) SLOT(138) SLOT(13C) SLOT(140)
    SLOT(144) SLOT(148) SLOT(14C) SLOT(150) SLOT(154) SLOT(158)
    virtual void JoinList(List10C* list);  // slot 0x15C
    virtual void LeaveList(List10C* list); // slot 0x160
    virtual void EnterList(List10C* list); // slot 0x164
    virtual void ListDone();               // slot 0x168
};
#undef SLOT

// A pool walk (the pools' iterator has a word more than CellArray's).
struct PoolIter12 {
    CellArray::Iterator* It() { return (CellArray::Iterator*)this; }
    bool IsEnd() { return It()->IsEnd(); }
    void* Get() { return It()->Get(); }
    void Next() { It()->Next(); }

    CellArray* mArray;
    u32 mIndex;
    u32 unk8;
};

// A walk over a CellArray with the pools' extra word.
struct ZoneIter12 : public CellArray::Iterator {
    ZoneIter12(CellArray* array) : CellArray::Iterator(array) {}
    u32 unk8;
};

// The object-list pool and the node pool (game/ZonePools.h).
typedef SZonePassengerGroupArray ListPool;
typedef SZonePassengerArray NodePool;

// A zone move: the players to move (ids), the target zone and position.
// The ids are a plain base; the vtables (of ZoneMoveBase and of
// SZoneCollectInfo) are in other units.
template <class T, int N>
struct TUniqueSet {
    TUniqueSet() { mCount = 0; }

    int IndexOf(T id) {
        for (int i = 0; i < mCount; i++) {
            if (id == mIds[i]) {
                return i;
            }
        }
        return -1;
    }
    void Add(T id) {
        if (IndexOf(id) < 0 && mCount < N) {
            mIds[mCount++] = id;
        }
    }
    void Remove(T id) {
        int i;
        for (i = 0; i < mCount; i++) {
            if (id == mIds[i]) {
                break;
            }
        }
        if (i < mCount) {
            mCount--;
            for (; i < mCount; i++) {
                mIds[i] = mIds[i + 1];
            }
        }
    }

    T mIds[N];
    int mCount;
};
class PlayerNetIDArray : public TUniqueSet<unsigned short, PLAYER_MAX> {
public:
    virtual ~PlayerNetIDArray() = 0;
};

// An angle passed by value.
struct Angle {
    Angle(f32 a) { mValue = a; }
    f32 mValue;
};

class SZoneCollectInfo : public PlayerNetIDArray {
public:
    static void* operator new(unsigned long size, void* p) { return p; }
    SZoneCollectInfo(int map, int a, u8 busy, int b, s16 target, int kind, u16 g, f32 f48, f32 x,
                     f32 y, f32 angle, int m58_) {
        mMap = map;
        m30 = a;
        mBusy = busy;
        m38 = b;
        mTarget = target;
        m40 = kind;
        m44 = g;
        m48 = f48;
        mX = x;
        mY = y;
        mAngle = angle;
        m58 = m58_;
    }
    virtual ~SZoneCollectInfo();

    int mMap;
    int m30;
    u8 mBusy;
    int m38;
    u16 mTarget;
    int m40;
    u16 m44;
    f32 m48;
    f32 mX;
    f32 mY;
    f32 mAngle;
    s16 m58;
};

// The zone moves (ZoneCollect10CF60.cpp; CollectNode is in
// game/ZonePools.h, its constructor and destructor in CellArray_10BD68.cpp).
struct CollectIter {
    CollectIter(CollectNode* node) { mNode = node; }
    SZoneCollectInfo* operator*() {
        if (mNode == 0) {
            HANG();
        }
        return mNode->mInfo;
    }
    void operator++() {
        if (mNode != 0) {
            mNode = mNode->mNext;
        }
    }

    CollectNode* mNode;
};
struct CollectList {
    CollectList() {
        mHead = 0;
        memset(mNodes, 0, sizeof(mNodes));
    }
    CollectIter Begin(u32 skip) {
        CollectNode* n = mHead;
        while (skip != 0 && n != 0) {
            skip--;
            if (n != 0) {
                n = n->mNext;
            }
        }
        return CollectIter(n);
    }

    CollectNode* mHead;
    CollectNode mNodes[8];
};
struct SZoneCollectInfoArray {
    ~SZoneCollectInfoArray();
    void Setup();
    u8 HasMap(s16 map);
    u8 AnyBusy();

    TCellArray<SZoneCollectInfo> mCells;
    CollectList mList;
};

// An object list's node in the node pool (Pool10C0D4.cpp).
struct PoolEntry10C {
    void Init(void* object, void* b, u16 c, f32 d, const f32* pos, const f32* dir);
};
f32 GetDirAngle(s8 dir);

static ListPool sListPool;
static NodePool sNodePool;
static List10C* sList; // the list being built
static u8 sListFlag;
static s16 sSerial;
static SZoneCollectInfoArray sMoves;

void ZoneManagerSetup() {
    sNodePool.Setup();
    sListPool.Setup();
    sMoves.Setup();
    sList = 0;
    sListFlag = 0;
    sSerial = 0;
}

void ZoneManagerRelease() {
    sNodePool.Release();
    sListPool.Release();
}

void* ListPoolOf() {
    return &sListPool;
}

void* HostPool10C() {
    return &sNodePool;
}

void* GameManager10D() {
    return &sMoves;
}

static inline int ZoneFlag(s16 i) {
    if ((u32)i >= ZONE_FLAG_MAX) {
        HANG();
    }
    return (1 << (i & 7)) & (s8)ZONE_FLAGS[(u32)i >> 3];
}

// Whether an object may start a list: its zone isn't unloading, its flag
// is clear and no list of it is running with another value.
u8 CanStartList(int id, s16 value) {
    u8* zone = (u8*)SBC_1017EC((void*)id);
    if (zone != 0 && *(int*)(zone + ZONE_STATE) == 1) {
        return 0;
    }
    if (ZoneFlag(id)) {
        return 0;
    }
    TCellIter it = SZonePassengerGroupIter(&sListPool);
    for (; !it.IsEnd(); it.Next()) {
        List10C* list = (List10C*)it.Get();
        if (id == list->mB && list->m1C != 0 && value != list->m2C) {
            return 0;
        }
    }
    return 1;
}

void StartList4(SZone* zone, int obj, int kind, int d) {
    SBC_108AFC((int)zone, obj, kind, d, SBC_10A43C(), 0xFFFF);
}

void StartList(SZone* zone, int obj, int kind, int d, s16 value, s16 g) {
    if (obj == -1) {
        HANG();
    }
    if (d == 0xB) {
        HANG();
    }
    if (sList != 0) {
        HANG();
    }
    u8 ok = CanStartList(obj, value);
    if (!ok && zone == 0) {
        HANG();
    }
    if ((u16)g != 0xFFFF || kind == 4) {
        ok = 1;
    }
    int map = zone != 0 ? *(int*)((u8*)zone + ZONE_MAP) : -1;
    u8 fresh = sListPool.HasValue(value) == 0;
    sList = new List10C((void*)map, (void*)obj, (void*)kind, d, fresh, value, g, ok);
}

static inline void SendListIds(s16 b, u8 kind, int n, u16* ids) {
    if (BeginHostMsg(0x2C5)) {
        HostWriteS16(b);
        HostWriteU8(kind);
        HostWriteSize(n);
        HostWriteData(ids, n * 2);
        EndHostMsg();
    }
}
static inline void SendListAround(u8 kind, int n, u16* ids) {
    if (BeginHostMsg(0x2CB)) {
        HostWriteU8(kind);
        HostWriteSize(n);
        HostWriteData(ids, n * 2);
        EndHostMsg();
    }
}

// Commits the list being built: an empty one is dropped, a kind-4 one
// runs at once; otherwise its objects join it, the players are told
// (0x2C5 to the objects, 0x2CB to the players around) and it waits.
void CommitList() {
    if (sList->mCount == 0) {
        delete sList;
        sList = 0;
        return;
    }
    if (sList->m18 == 4) {
        if (sList->mCount != 1) {
            HANG();
        }
        SBC_10B788(sList, sList->mHead);
        delete sList;
        sList = 0;
        return;
    }
    ListIter10C it = ListIter10C(sList);
    void* user = (void*)sList->UseA();
    if (user != 0) {
        for (it.Reset(); !it.IsDone(); it.Next()) {
            it.mCur->mObject->JoinList(sList);
        }
        WorldObject* objects[PLAYER_MAX];
        u16 ids[PLAYER_MAX];
        int count;
        ListObjects(sList, objects);
        ListObjectIds(sList, ids);
        HostAddressPlayers((SPlayer**)objects, sList->mCount);
        SendListIds(sList->mB, sList->m20, sList->mCount, ids);
        CollectPlayers(sList, user, objects, &count);
        HostAddressPlayers((SPlayer**)objects, count);
        SendListAround(sList->m20, sList->mCount, ids);
    }
    for (it.Reset(); !it.IsDone(); it.Next()) {
        u8* o = (u8*)it.mCur->mObject;
        o[0x48] |= 1;
    }
    SBC_10BA0C(sList);
    sList->mTimer = DropDelay2(sList->m20);
    sList->SetNext((List10C*)1);
    sList = 0;
}

// Adds an object to the list being built.
void AddToList(SCreature* c, void* b, u16 v, const f32* pos, const f32* dir, f32 f) {
    if (sNodePool.Find(c)) {
        HANG();
    }
    void* user;
    sList->UseA();
    PoolEntry10C* e = sList->Add(user);
    if (sList->m32 != 0) {
        e->Init(c, b, v, f, pos, dir);
    } else {
        e->Init(c, 0, 0xFFFF, 0.0f, (f32*)((u8*)c + 0x28), (f32*)((u8*)c + 0x50));
    }
}

void AddToListHere(SCreature* c, u16 v, f32 f) {
    f32 angle = GetDirAngle(0);
    f32 pos[2];
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    AddToList(c, (void*)1, v, pos, &angle, f);
}

void AddToListAt(SCreature* c, const f32* pos, const f32* dir) {
    AddToList(c, 0, 0xFFFF, pos, dir, 0.0f);
}

// The map a creature is in or moving to.
int ZoneOf(SCreature* c) {
    int map = -1;
    for (CollectIter it = sMoves.mList.Begin(0); it.mNode != 0; ++it) {
        SZoneCollectInfo* move = *it;
        u16 id = *(u16*)c;
        if (move->IndexOf(id) >= 0) {
            map = move->mMap;
        }
    }
    if (map != -1) {
        return map;
    }
    List10C* list = (List10C*)sListPool.Find(c);
    if (list != 0) {
        return list->mB;
    }
    u8* zone = *(u8**)((u8*)c + 0x110);
    if (zone != 0) {
        return *(int*)(zone + ZONE_MAP);
    }
    return -1;
}

static inline int IdOf(SCreature* c) {
    return *(u16*)c;
}
static inline u16 TypeOf(SCreature* c) {
    return *(u16*)((u8*)c + 4);
}

// Moves everyone in a zone (and the players heading there) to another map.
void MoveZone(int map, int a, int b, int kind) {
    SZone* zone;
    if (!sMoves.AnyBusy() && (zone = (SZone*)SBC_1017EC((void*)map)) != 0 &&
        *(int*)((u8*)zone + ZONE_MAP) != 0x12B) {
        SBC_10A474(zone);
        ObjectRange r = ObjectRange(zone, 0, PLAYER_MAX);
        for (; r.mCur < r.mEnd; r.Next()) {
            SCreature* o = *r.mCur;
            if (TypeOf(o) == 0x8011) {
                zone->Touch();
                u16 id = IdOf(o);
                if (BeginHostMsg(0x1D2)) {
                    HostWriteU16(id);
                    HostWriteS8(0);
                    EndHostMsg();
                }
            }
        }
        u16 g = 0xFFFF;
        u16 next = *(u16*)((u8*)zone + ZONE_NEXT);
        if (next != 0xFFFF) {
            kind = 2;
            g = next;
        }
        SZoneCollectInfo* move = (SZoneCollectInfo*)GameCallA((void*)sizeof(SZoneCollectInfo));
        // (no null check: the original constructs it unconditionally)
        new (move) SZoneCollectInfo(map, a, 0, b, zone->Update1017BC(), kind, g, 0.0f, VEC2_ZERO.x,
                                    VEC2_ZERO.y, GetDirAngle(0), SBC_10A43C());
        CellIter it = CellIter(gNetObjects, 0, PLAYER_MAX);
        for (; it.mIndex < it.mEnd; it.Next()) {
            SCreature* o = (SCreature*)it.Get();
            if ((TypeOf(o) != 0x8014 || *(u32*)((u8*)o + 0x500) != 0) && map == ZoneOf(o)) {
                move->Add(IdOf(o));
            }
        }
        if (move->mCount > 0) {
            SBC_10A154(move);
        } else {
            GameCallB(move);
        }
    }
}

void MoveMaps(MapSet* maps, int map, int a, int b, u8 here, u16 g, int cue);

void MoveMap(int map, int a, int b, int c, u8 here, u16 g) {
    MapSet maps;
    if (!maps.Add(map)) {
        HANG();
    }
    MoveMaps(&maps, a, b, c, here, g, 0);
}

// Moves the players in a set of maps to another map; with a cue, the
// players not already there get it.
void MoveMaps(MapSet* maps, int map, int a, int b, u8 here, u16 g, int cue) {
    if (lbl_804D6DA4 == 0) {
        HANG();
    }
    if (!sMoves.AnyBusy()) {
        SZone* zone = (SZone*)SBC_1017EC((void*)map);
        u16 target = 0xFFFF;
        if (zone != 0 && here) {
            target = zone->Update1017BC();
            SBC_10A474(zone);
        }
        for (int i = 0; i < maps->mCount; i++) {
            SZone* from = (SZone*)SBC_1017EC((void*)maps->At(i));
            if (from != 0) {
                SBC_10A474(from);
            }
            maps->Check(i);
        }
        SZoneCollectInfo* move = (SZoneCollectInfo*)GameCallA((void*)sizeof(SZoneCollectInfo));
        new (move) SZoneCollectInfo(map, a, 0, b, target, 2, g, 0.5f, VEC2_ZERO.x, VEC2_ZERO.y,
                                    GetDirAngle(0), SBC_10A43C());
        CellIter it = CellIter(gNetObjects, 0, PLAYER_MAX);
        for (; it.mIndex < it.mEnd; it.Next()) {
            SCreature* o = (SCreature*)it.Get();
            int in = ZoneOf(o);
            if (maps->IndexOf(in) >= 0) {
                move->Add(IdOf(o));
            } else if (move->mTarget != 0xFFFF && in == map) {
                move->Add(IdOf(o));
            }
        }
        if (cue != 0) {
            for (int j = 0; j < move->mCount; j++) {
                if (j < 0 || j >= move->mCount) {
                    HANG();
                }
                SCreature* o = WorldKeyB(fn_8001983C(gNetObjects, move->mIds[j]));
                u8* zone2 = *(u8**)((u8*)o + 0x110);
                if (zone2 == 0 || map != *(int*)(zone2 + ZONE_MAP)) {
                    SBC_A0888(o, cue, 0, 0);
                }
                if (j >= move->mCount) {
                    HANG();
                }
            }
        }
        if (move->mCount > 0) {
            SBC_10A154(move);
        } else {
            GameCallB(move);
        }
    }
}

// Walks the set slots of a player array (placeholder name; the end is
// re-added from the base each time, as in GodStateDetailView's SlotIter).
struct PlayerSlotIter {
    PlayerSlotIter(SCreature** base) {
        mBase = base;
        mCur = base;
        if (*mCur == 0) {
            Next();
        }
    }
    bool More() { return mCur < mBase + PLAYER_MAX; }
    void Next() {
        while (*++mCur == 0 && mCur < mBase + PLAYER_MAX) {
        }
    }

    SCreature** mBase;
    SCreature** mCur;
};

// Moves the given players (and the players heading to the map) there.
void MovePlayers(SCreature** players, int map, int a, int b, u8 here, u16 g) {
    if (lbl_804D6DA4 == 0) {
        HANG();
    }
    if (!sMoves.AnyBusy()) {
        SZone* zone = (SZone*)SBC_1017EC((void*)map);
        u16 target = 0xFFFF;
        if (zone != 0 && here) {
            SBC_10A474(zone);
            target = zone->Update1017BC();
        }
        SZoneCollectInfo* move = (SZoneCollectInfo*)GameCallA((void*)sizeof(SZoneCollectInfo));
        if (move != 0) {
            new (move) SZoneCollectInfo(map, a, 0, b, target, 2, g, 0.5f, VEC2_ZERO.x, VEC2_ZERO.y,
                                        GetDirAngle(0), SBC_10A43C());
        }
        for (PlayerSlotIter it = PlayerSlotIter(players); it.More(); it.Next()) {
            SCreature* c = *it.mCur;
            SZone* from = *(SZone**)((u8*)c + 0x110); // the zone it is leaving
            if (from != 0) {
                SBC_10A474(from);
            }
            move->Add(IdOf(c));
        }
        CellIter it = CellIter(gNetObjects, 0, PLAYER_MAX);
        for (; it.mIndex < it.mEnd; it.Next()) {
            SCreature* o = (SCreature*)it.Get();
            if (move->mTarget != 0xFFFF && ZoneOf(o) == map) {
                move->Add(IdOf(o));
            }
        }
        if (move->mCount > 0) {
            SBC_10A154(move);
        } else {
            GameCallB(move);
        }
    }
}

// Moves every player to a map.
void MoveAll(int map, int a, int b, u16 g) {
    if (lbl_804D6DA4 == 0) {
        HANG();
    }
    if (map == 0x104 && gWorldId == -1) {
        HANG();
    }
    SZone* zone = (SZone*)SBC_1017EC((void*)map);
    u16 target = 0xFFFF;
    if (zone != 0) {
        target = zone->Update1017BC();
    }
    for (ZoneIter12 z = ZoneIter12(&sZones); !z.IsEnd(); z.Next()) {
        SBC_10A474(z.Get());
    }
    SZoneCollectInfo* move = (SZoneCollectInfo*)GameCallA((void*)sizeof(SZoneCollectInfo));
    new (move) SZoneCollectInfo(map, a, 1, b, target, 2, g, 0.5f, VEC2_ZERO.x, VEC2_ZERO.y,
                                GetDirAngle(0), SBC_10A43C());
    CellIter it = CellIter(gNetObjects, 0, PLAYER_MAX);
    for (; it.mIndex < it.mEnd; it.Next()) {
        move->Add(IdOf((SCreature*)it.Get()));
    }
    if (move->mCount > 0) {
        SBC_10A154(move);
    } else {
        GameCallB(move);
    }
}

#ifdef MODULE_SERVER
// Where the god zone sends its players (server only; SZonePointLoc.cpp).
struct ZoneEntry {
    ZoneEntry();

    s16 mMap;
    u16 mPoint;
    char mName[0x41];
};
extern "C" void fn_4_5866C(ZoneEntry* exit);

void LeaveGodZone() {
    SZone* zone = (SZone*)SBC_1017EC((void*)0x102);
    if (zone != 0) {
        if (SBC_C9954() > 0) {
            ZoneEntry exit;
            fn_4_5866C(&exit);
            SBC_101B6C(exit.mMap, 1);
            MoveAll(exit.mMap, 0, 0, exit.mPoint);
        }
        zone->SetFlag538();
    }
}
#endif

// Puts a creature into a zone at a position (alone: its zone's map).
void PutInZone(SCreature* c, SZone* zone, const f32* pos, const f32* dir) {
    if (zone == 0) {
        HANG();
    }
    StartList4(*(SZone**)((u8*)c + 0x110), *(int*)((u8*)zone + ZONE_MAP), 4, 0);
    AddToListAt(c, pos, dir);
    CommitList();
}

// Sends a creature to map 0x12B (the lobby). SZone.cpp calls it by its
// address name, which it keeps.
#ifdef MODULE_SERVER
#define SendToLobby fn_4_60FC0
#else
#define SendToLobby fn_2_109F28
#endif
extern "C" void SendToLobby(SCreature* c) {
    StartList4(*(SZone**)((u8*)c + 0x110), 0x12B, 3, 1);
    AddToListHere(c, 0, 0.5f);
    CommitList();
}

int ListsIdle() {
    return sNodePool.mCells.CountUsed() == 0 ? 1 : 0;
}

void UpdateMoves();
void ListState1(List10C* list);
void ListState2(List10C* list);
void ListState3(List10C* list);
void ListState4(List10C* list);
void ListState5(List10C* list);
void ListState6(List10C* list);
void ListState7(List10C* list);
void ListState8(List10C* list);
void ListState9(List10C* list);
void UpdateListsDone();

// Runs every object list through its states.
void UpdateLists() {
    UpdateMoves();
    for (int i = 0; i < sListPool.mCells.mCount; i++) {
        List10C* list = (List10C*)fn_80019178(&sListPool.mCells, i);
        if (list != 0) {
            int state;
            do {
                state = (int)list->mNext;
                switch (state) {
                case 1:
                    ListState1(list);
                    break;
                case 2:
                    ListState2(list);
                    break;
                case 3:
                    ListState3(list);
                    break;
                case 4:
                    ListState4(list);
                    break;
                case 5:
                    ListState5(list);
                    break;
                case 6:
                    ListState6(list);
                    break;
                case 7:
                    ListState7(list);
                    break;
                case 8:
                    ListState8(list);
                    break;
                }
            } while (state != (int)list->mNext);
            switch ((int)list->mNext) {
            case 9:
                ListState9(list);
                break;
            case 10:
                delete list;
                break;
            }
        }
    }
    UpdateListsDone();
}

void UpdateMoves() {
    CollectIter it = sMoves.mList.Begin(0);
    while (it.mNode != 0) {
        SZoneCollectInfo* move = *it;
        ++it;
        SBC_10A154(move);
    }
}

s16 NextSerial() {
    if (++sSerial == -1) {
        sSerial = 0;
    }
    return sSerial;
}

// Marks a zone as touched by a move (and stops its script unless it is
// the running one).
void FlagZone(SZone* zone) {
    if (zone != 0) {
#ifdef MODULE_SERVER
        const int clock = 0x40; // the server's zone fields sit 0x40 later
#else
        const int clock = 0;
#endif
        void* script = *(void**)((u8*)zone + 0x4EC + clock);
        if (script != 0 && gScriptManager != script) {
            Host106D88((u8*)zone + 0x4E0 + clock);
        }
        zone->SetFlag538();
    }
}

// Commits a zone move into every loaded zone it touches: each zone with
// a player of the move gets an object list of those players (placed by
// the move's kind), and the players leave the move.
void CommitMove(SZoneCollectInfo* move) {
    ZoneIter12 it = ZoneIter12(&sZones);
    for (; !it.IsEnd(); it.Next()) {
        int max = sListPool.mCells.mCount;
        if (max == sListPool.mCells.CountUsed()) {
            break;
        }
        SZone* zone = (SZone*)it.Get();
        int state = *(int*)((u8*)zone + ZONE_LOAD);
        u8 loaded = 0;
        if (state >= 2 && state <= 3) {
            loaded = 1;
        }
        if (loaded) {
            StartList(zone, move->mMap, move->m30, move->m38, move->m58, move->mTarget);
            CreatureIter ci = CreatureIter(zone, 0, PLAYER_MAX);
            for (; ci.mCur < ci.mEnd; ci.Next()) {
                SCreature* c = *ci.mCur;
                u16 id = IdOf(c);
                if (move->IndexOf(id) >= 0) {
                    move->Remove(id);
                    switch (move->m40) {
                    case 1:
                        AddToListAt(c, &move->mX, &move->mAngle);
                        break;
                    case 2:
                        AddToListHere(c, move->m44, move->m48);
                        break;
                    case 3: {
                        SCreature* who = c;
                        SCreature* owner = *(SCreature**)((u8*)c + 0x500);
                        if (owner != 0) {
                            who = owner;
                        }
                        u8 follow = 0;
                        if (who->V74() || who->V78()) {
                            follow = 1;
                        }
                        if (follow) {
                            who = WorldKeyB((void*)SBC_206C0((int)who));
                        }
                        f32* at = (f32*)((u8*)who + 0x4F0); // its position, then its angle
                        AddToListAt(c, at, at + 2);
                        break;
                    }
                    case 4:
                        AddToListAt(c, (f32*)((u8*)c + 0x28), (f32*)((u8*)c + 0x50));
                        break;
                    default:
                        HANG();
                    }
                }
            }
            CommitList();
        }
    }
    SBC_20EC0(move);
    if (move->mCount == 0) {
        GameCallB(move);
    }
}

static inline void SendListGoneAs(u16 msg, int n, u16* ids) {
    if (BeginHostMsg(msg)) {
        HostWriteSize(n);
        HostWriteData(ids, n * 2);
        EndHostMsg();
    }
}
static inline void SendListGone(int n, u16* ids) {
    if (BeginHostMsg(0x2CC)) {
        HostWriteSize(n);
        HostWriteData(ids, n * 2);
        EndHostMsg();
    }
}

// State 1: when its timer runs out, the list's objects leave their zone
// (the players are told); account players of a kind-3 list are dropped.
void ListState1(List10C* list) {
    if (list->Tick() > 0) {
        return;
    }
    SCreature* c;
    SZone* zone = (SZone*)list->UseA();
    if (zone != 0) {
        ListIter10C it = ListIter10C(list);
        for (; !it.IsDone(); it.Next()) {
            c = it.mCur->mObject;
            c->LeaveList(list);
            zone->LeaveHero(c);
            zone->RemoveCreature(c);
        }
        WorldObject* objects[PLAYER_MAX];
        u16 ids[PLAYER_MAX];
        ListObjects(list, objects);
        HostAddressPlayers((SPlayer**)objects, list->mCount);
        if (BeginHostMsg(0x2C6)) {
            EndHostMsg();
        }
        ListObjectIds(list, ids);
        zone->Touch();
        SendListGone(list->mCount, ids);
    }
    if (list->m18 == 3) {
        ListIter10C it2 = ListIter10C(list);
        for (; !it2.IsDone(); it2.Next()) {
            SCreature* p = ToAccountPlayer(it2.mCur->mObject);
            SBC_C0668(p);
            delete p;
        }
        list->SetNext((List10C*)10);
    } else {
        list->SetNext((List10C*)2);
    }
}

// State 2: waits while a move into the list's map is pending or another
// list of the same object runs.
void ListState2(List10C* list) {
    if (sMoves.HasMap(list->m2C)) {
        return;
    }
    if (lbl_804D6DA4 == 0 && ListHasPlayer(list) && sListPool.mCells.CountUsed() >= 2) {
        return;
    }
    if (list->m1C != 0) {
        TCellIter it = SZonePassengerGroupIter(&sListPool);
        for (; !it.IsEnd(); it.Next()) {
            List10C* other = (List10C*)it.Get();
            if (other != list && other->m2C != list->m2C && other->mB == list->mB) {
                return;
            }
        }
    }
    list->SetNext((List10C*)3);
}

static inline u8 IsPlayerWithScript(SCreature* c) {
    return TypeOf(c) == 0x8011 && *(void**)((u8*)c + 0x4EC) != 0;
}

// State 3: waits while the target zone still has the index the list
// recorded (m30, when set), until it is loaded (loading it if needed)
// and until every player of the list has arrived, then locks the zone.
void ListState3(List10C* list) {
    SZone* zone = (SZone*)list->UseB();
    u16 want = list->m30;
    if (want != 0xFFFF && zone != 0 && zone->Update1017BC() == want) {
        return;
    }
    if (zone == 0) {
        SZone* z = (SZone*)SBC_1018F8(list->mB);
        if (z == 0) {
            HANG();
        }
        z->Load();
        return;
    }
    int state = *(int*)((u8*)zone + ZONE_LOAD);
    u8 loaded = 0;
    if (state >= 2 && state <= 3) {
        loaded = 1;
    }
    if (!loaded) {
        return;
    }
    ListIter10C it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        SCreature* c = it.mCur->mObject;
        if (TypeOf(c) == 0x8011 && *(void**)((u8*)c + 0x4EC) != 0 && !(it.mCur->mFlags & 1)) {
            return;
        }
    }
    it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        zone->Lock();
    }
    list->SetNext((List10C*)4);
}

void MarkArrived(SCreature* c) {
    ListNode10C* node = (ListNode10C*)sNodePool.Find(c);
    if (node != 0) {
        if ((int)node->mList->mNext > 3) {
            HANG();
        }
        node->mFlags |= 1;
    }
}

// State 4: once every player's script is far enough, the objects enter
// the zone (the ones that are not followers first), and the players are
// told (0x2C7).
// Identity inline: passing a value through it changes MWCC's register allocation (docs/permuter.md).
template <class T> static inline T ReadRef(T& v) { return v; }
void ListState4(List10C* list) {
    SZone* zone = (SZone*)list->UseB();
    ListIter10C it = ListIter10C(list);
    u8 ok = 1;
    for (; !it.IsDone(); it.Next()) {
        SCreature* c = it.mCur->mObject;
        if (TypeOf(c) == 0x8011) {
            void* script = *(void**)((u8*)c + 0x4EC);
            if (script != 0 && SBC_A3EA0(script) < 0x46) {
                ok = 0;
            }
        }
    }
    if (ok) {
        for (it.Reset(); !it.IsDone(); it.Next()) {
            ListNode10C* node = ReadRef(it.mCur);
            if (SBC_20770(node->mObject)) {
                ListNodeEnter(list, node);
                SBC_107ADC(zone, node);
            }
        }
        for (it.Reset(); !it.IsDone(); it.Next()) {
            ListNode10C* node = it.mCur;
            if (!SBC_20770(node->mObject)) {
                ListNodeEnter(list, node);
                SBC_107ADC(zone, node);
            }
        }
        SBC_107B24(zone, list);
        WorldObject* objects[PLAYER_MAX];
        ListObjects(list, objects);
        HostAddressPlayers((SPlayer**)objects, list->mCount);
        if (BeginHostMsg(0x2C7)) {
            EndHostMsg();
        }
        list->SetNext((List10C*)5);
    }
}

// State 5: waits until every player of the list is ready.
void ListState5(List10C* list) {
    ListIter10C it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        SCreature* c = it.mCur->mObject;
        if (TypeOf(c) == 0x8011 && *(void**)((u8*)c + 0x4EC) != 0 && !(it.mCur->mFlags & 2)) {
            return;
        }
    }
    list->SetNext((List10C*)6);
}

void MarkReady(SCreature* c) {
    ListNode10C* node = (ListNode10C*)sNodePool.Find(c);
    if (node != 0) {
        if ((int)node->mList->mNext != 5) {
            HANG();
        }
        node->mFlags |= 2;
    }
}

void ListState6(List10C* list) {}

// Merges the lists that wait (state 6) for the same object into the
// leading one, which then starts (state 7).
void UpdateListsDone() {
    List10C* list;
    for (u32 i = 0; i < PLAYER_MAX; i++) {
        list = (List10C*)fn_80019178(&sListPool.mCells, i);
        if (list != 0 && list->m2E != 0 && (int)list->mNext == 6) {
            u8 all = 1;
            for (u32 j = 0; j < PLAYER_MAX; j++) {
                List10C* other = (List10C*)fn_80019178(&sListPool.mCells, j);
                if (other != 0 && other->m2E == 0 && other->m2C == list->m2C) {
                    if ((int)other->mNext == 6) {
                        list->Merge(other);
                    } else {
                        all = 0;
                    }
                }
            }
            if (all) {
                list->SetNext((List10C*)7);
            }
        }
    }
}

static inline void SendListKind(u16 id, int kind, int n, u16* ids) {
    if (BeginHostMsg(id)) {
        HostWriteU8(kind);
        HostWriteSize(n);
        HostWriteData(ids, n * 2);
        EndHostMsg();
    }
}

// State 7: the objects are placed in the zone, the players are told
// (0x2C8; 0x2CD to the ones around) and the zone starts.
void ListState7(List10C* list) {
    SZone* zone;
    zone = (SZone*)list->UseB();
    WorldObject* objects[PLAYER_MAX];
    u16 ids[PLAYER_MAX];
    int count;
    ListObjects(list, objects);
    zone->PlacePlayers((SCreature**)objects, list->mCount);
    if (lbl_804D6DA4 == 0) {
        SBC_10BA0C(list);
    }
    ListIter10C it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        it.mCur->mObject->EnterList(list);
    }
    int kind = list->m20;
    if (list->m1C != 0) {
        kind = 0xB;
    }
    ListObjects(list, objects);
    ListObjectIds(list, ids);
    HostAddressPlayers((SPlayer**)objects, list->mCount);
    SendListKind(0x2C8, kind, list->mCount, ids);
    CollectPlayers(list, zone, objects, &count);
    if (count > 0) {
        HostAddressPlayers((SPlayer**)objects, count);
        SendListKind(0x2CD, kind, list->mCount, ids);
    }
    zone->Start();
    list->mTimer = DropFramesAtLeast30(kind);
    list->SetNext((List10C*)8);
}

#ifdef MODULE_SERVER
struct GodEvent98 {
    u8 unk0[0x28];
    int mState;
    int mMap;
};
extern "C" GodEvent98* fn_4_98BF4(void* list, int kind);
extern u8 gActingList[];
#endif

// State 8: waits out the timer (on the server, also while the god event
// of the god zone runs).
void ListState8(List10C* list) {
    if (list->Tick() > 0) {
        return;
    }
#ifdef MODULE_SERVER
    u8* zone = (u8*)list->UseB();
    if (gWorldId != -1 && *(int*)(zone + ZONE_MAP) == 0x104) {
        GodEvent98* event = fn_4_98BF4(gActingList, 3);
        if (event == 0 || event->mMap != 0x104 || event->mState != 2) {
            return;
        }
    }
#endif
    list->SetNext((List10C*)9);
}

struct AngleW {
    f32 mValue;
};
struct ObjView {
    u8 unk0[0x28];
    Vec2 mPos;
    u8 unk30[0x20];
    AngleW mAngle;
};

// Sends a node's object to its place in the list's zone (0x203 with its
// position and angle).
void ListNodeEnter(List10C* list, ListNode10C* node) {
    SCreature* c = node->mObject;
    SZone* zone;
    zone = (SZone*)list->UseB();
    SBC_10B214(node);
    SBC_10315C(zone, c, &((ObjView*)c)->mPos);
    node->mFlags |= 4;
    WorldObject* objects[PLAYER_MAX];
    int count;
    ListObjects(list, objects);
    HostAddressPlayers((SPlayer**)objects, list->mCount);
    AngleW angle = ((ObjView*)c)->mAngle;
    f32 x = *(f32*)((u8*)c + 0x28);
    f32 y = *(f32*)((u8*)c + 0x2C);
    u16 id = IdOf(c);
    if (BeginHostMsg(0x203)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(angle.mValue);
        EndHostMsg();
    }
    CollectPlayers(list, zone, objects, &count);
    HostAddressPlayers((SPlayer**)objects, count);
    c->V90(0);
}


// State 9: the list is done: the zone is unlocked, everyone is told
// (0x2C9, 0x2CE, 0x2CA), the zone's script hears onEnterPlayers (from the
// lobby when the list came from map 0x102) and the list is deleted.
void ListState9(List10C* list) {
    SZone* zone = (SZone*)list->UseB();
    ListIter10C it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        ((u8*)it.mCur->mObject)[0x48] &= ~1;
        zone->Unlock();
    }
    u16 ids[PLAYER_MAX];
    WorldObject* objects[PLAYER_MAX + 2];
    WorldObject* others[PLAYER_MAX];
    int count;
    ListObjects(list, objects);
    ListObjectIds(list, ids);
    CollectPlayers(list, zone, others, &count);
    HostAddressPlayers((SPlayer**)objects, list->mCount);
    if (BeginHostMsg(0x2C9)) {
        EndHostMsg();
    }
    HostAddressPlayers((SPlayer**)others, count);
    SendListGoneAs(0x2CE, list->mCount, ids);
    it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        it.mCur->mObject->ListDone();
    }
    const char* event = (int)list->mA == 0x102 ? sOnEnterPlayersFromLobby : sOnEnterPlayers;
    zone->EnterPlayers((SCreature**)objects, list->mCount, list->m20, list->m1C, event);
    HostAddressPlayers((SPlayer**)objects, list->mCount);
    if (BeginHostMsg(0x2CA)) {
        EndHostMsg();
    }
    delete list;
}

// Creature fields used by the placement (positions, angle, size, flags).
#define C_X(c) (*(f32*)((u8*)(c) + 0x28))
#define C_Y(c) (*(f32*)((u8*)(c) + 0x2C))
#define C_ANGLE(c) (*(f32*)((u8*)(c) + 0x50))
#define C_SIZE(c) (*(f32*)((u8*)(c) + 0x8))
#define C_KEEPS_ANGLE(c) (((u8*)(c))[0x23] & 0x10)

void PlaceFollower(ListNode10C* node, SZone* zone);
void PlaceBeside(ListNode10C* node, ListNode10C* lead, SZone* zone);

// Places a list node's object in the list's zone.
void PlaceNode(ListNode10C* node) {
    List10C* list = node->mList;
    SCreature* c = node->mObject;
    u16 point = node->mPoint;
    int mode = node->mMode;
    SZone* zone = (SZone*)list->UseB();
    if (mode == 0) {
        Vec2 pos = zone->Place((PlaceObject*)c, &node->mPos);
        C_X(c) = pos.x;
        C_Y(c) = pos.y;
        if (!C_KEEPS_ANGLE(c)) {
            C_ANGLE(c) = node->mAngle;
        }
        return;
    }
    if (node != (ListNode10C*)list->mHead) {
        if (SBC_207E0(c)) {
            PlaceFollower(node, zone);
            return;
        }
        if (*(u32*)((u8*)c + 0x500) != 0) {
            PlaceBeside(node, (ListNode10C*)list->mHead, zone);
            return;
        }
    }
    if (node->mMode != 1) {
        HANG();
    }
    if (point == 0xFFFF) {
        HANG();
    }
    void* field = ((Camera*)zone)->GetField();
    if (field == 0) {
        C_X(c) = 0.0f;
        C_Y(c) = 0.0f;
        return;
    }
    if (!C_KEEPS_ANGLE(c)) {
        C_ANGLE(c) = GetDirAngle(0);
    }
    u8 info[4];
    switch (SBC_16C9C(field, point, info)) {
    case 0: {
        Vec2 pos;
        SBC_1033EC(&pos, zone, c, point);
        C_X(c) = pos.x;
        C_Y(c) = pos.y;
        break;
    }
    case 1: {
        Vec2 to;
        Vec2 from;
        SBC_16D98(field, point, &from, &to);
        f32 angle;
        fn_800087E0(&angle, &from, &to);
        f32 dir = angle;
        f32 a = NormalizeAngle(dir - NormalizeAngle(1.5707964f));
        if (!C_KEEPS_ANGLE(c)) {
            C_ANGLE(c) = a;
        }
        f32 rest = 1.0f - node->mAlong;
        f32 len = fn_8000874C(&from, &to);
        f32 size = C_SIZE(c);
        if (len < 2.0f * size) {
            fn_800088D0(&from, &dir, len / 2.0f);
        } else if (rest < 0.5f) {
            f32 d = len * rest;
            if (d < size) {
                fn_800088D0(&from, &dir, size);
            } else {
                fn_800088D0(&from, &dir, d);
            }
        } else {
            if (len * (1.0f - rest) < size) {
                fn_800088D0(&from, &dir, len - size);
            } else {
                fn_800088D0(&from, &dir, len * rest);
            }
        }
        fn_800088D0(&from, &C_ANGLE(c), 4.0f);
        C_X(c) = from.x;
        C_Y(c) = from.y;
        break;
    }
    case 2:
    case 3: {
        Vec2 pos;
        SBC_1032B4(zone, *(u16*)((u8*)c + 2), point, 1, &pos);
        C_X(c) = pos.x;
        C_Y(c) = pos.y;
        break;
    }
    default:
        C_X(c) = VEC2_ZERO.x;
        C_Y(c) = VEC2_ZERO.y;
        break;
    }
}

// Places a follower behind its leader (or on it when that spot is taken).
void PlaceFollower(ListNode10C* node, SZone* zone) {
    SCreature* c = node->mObject;
    SCreature* leader = WorldKeyB(c->LinkRoot());
    if (leader == 0) {
        HANG();
    }
    ListNode10C* lead = (ListNode10C*)sNodePool.Find(leader);
    if (lead == 0 || !(lead->mFlags & 4)) {
        HANG();
    }
    Vec2 pos;
    pos.x = C_X(leader);
    pos.y = C_Y(leader);
    fn_800088D0(&pos, (f32*)&((ObjView*)leader)->mAngle, -2.0f);
    if (!zone->IsFreeSpot(&pos, 0, C_SIZE(c))) {
        pos.x = C_X(leader);
        pos.y = C_Y(leader);
    }
    C_X(c) = pos.x;
    C_Y(c) = pos.y;
    if (!C_KEEPS_ANGLE(c)) {
        C_ANGLE(c) = C_ANGLE(leader);
    }
}

extern f32 DIR_ANGLE_STEP;
extern s8 gZonesActive;

SCreature* WorldAccountPlayer(void* c);

// Runs a kind-4 list at once for its one node: the object leaves its old
// zone and enters the new one, with every message sent right away.
void RunListNow(List10C* list, ListNode10C* node) {
    SCreature* c;
    c = WorldAccountPlayer(node->mObject);
    u16 id = IdOf(c);
    SZone* from = (SZone*)list->UseA();
    if (from != 0) {
        c->JoinList(sList);
        from->Touch();
        SendListKind(0x2CB, 0, 1, &id);
        ((u8*)c)[0x48] |= 1;
        c->LeaveList(list);
        from->LeaveHero(c);
        from->RemoveCreature(c);
        from->Touch();
        SendListGone(1, &id);
    }
    SZone* to = (SZone*)list->UseB();
    if (to == 0) {
        HANG();
    }
    SBC_10315C(to, c, &node->mPos);
    if (!C_KEEPS_ANGLE(c)) {
        C_ANGLE(c) = node->mAngle;
    }
    to->Touch();
    c->V90(0);
    c->EnterList(list);
    to->Touch();
    SendListKind(0x2CD, 0, 1, &id);
    ((u8*)c)[0x48] &= ~1;
    SendListGoneAs(0x2CE, 1, &id);
    c->ListDone();
}

// Places a companion beside its owner (one of three slots around it).
void PlaceBeside(ListNode10C* node, ListNode10C* lead, SZone* zone) {
    SCreature* c = node->mObject;
    SCreature* leader = lead->mObject;
    void* owner = *(void**)((u8*)c + 0x500);
    if (owner == 0) {
        HANG();
    }
    int slot = SBC_B99C0(owner, c);
    if (slot == -1) {
        HANG();
    }
    slot %= 3;
    static f32 sSlots[3] = {0.0f, 2.0f * -DIR_ANGLE_STEP, 2.0f * DIR_ANGLE_STEP};
    Vec2 pos;
    pos.x = C_X(leader);
    pos.y = C_Y(leader);
    f32 side = NormalizeAngle(sSlots[slot]);
    f32 back = NormalizeAngle(3.1415927f + C_ANGLE(leader));
    f32 angle = NormalizeAngle(back + side);
    fn_800088D0(&pos, &angle, 2.0f);
    if (!zone->IsFreeSpot(&pos, 0, C_SIZE(c))) {
        pos.x = C_X(leader);
        pos.y = C_Y(leader);
    }
    C_X(c) = pos.x;
    C_Y(c) = pos.y;
    if (!C_KEEPS_ANGLE(c)) {
        C_ANGLE(c) = C_ANGLE(leader);
    }
}

// Holds the list's map for a player list in an active zone (not for
// kinds 1 and 5).
void HoldListMap(List10C* list) {
    int map = list->mB;
    int kind = list->m18;
    if (SBC_101BE8(map) && list->m2E != 0 && ListHasPlayer(list) && gZonesActive != 0 && kind != 5 &&
        kind != 1) {
        list->m1C = 1;
        SBC_101B6C(map, 0);
    }
}

#ifndef MODULE_SERVER
struct NetIter {
    NetIter(void* array, int start, int count, int kind);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int unk8;
    int mEnd;
    int mIndex;
};
SCreature* FirstAccountPlayer();

// Whether every player is in a loaded zone (alone only).
int PlayersSettled() {
    NetIter it = NetIter(gNetObjects, 0, PLAYER_MAX, 0x8011);
    for (; it.mIndex < it.mEnd; it.Next()) {
        SCreature* c = (SCreature*)it.Get();
        ListNode10C* node = (ListNode10C*)sNodePool.Find(c);
        if (node != 0) {
            u8* zone = (u8*)node->mList->UseB();
            if (zone == 0) {
                return 0;
            }
            int state = *(int*)(zone + ZONE_LOAD);
            u8 loaded = 0;
            if (state >= 2 && state <= 3) {
                loaded = 1;
            }
            if (!loaded) {
                return 0;
            }
        } else if (c == FirstAccountPlayer()) {
            return 0;
        }
    }
    return 1;
}
#endif
