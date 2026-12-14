// The host's zone manager (server SZoneManager, alone SZoneManager; named by
// its pool's "SZoneManager"): the pool of loaded zones (TObjArray<SZone>),
// updated a few at a time; idle zones sleep and the longest-idle one is
// freed when the pool is full. Also the maps visited and marked (saved with
// the world), the 24 entry positions, the world's flags and their messages
// (0x2C0, 0x2C1) and the world ID. Other units call these by their address
// names (server; alone/SZoneManager.h maps them). Placeholder names.
// NONMATCHING: the update, request, free and sleep loops (97-99.7%) differ
// in registers; EntryTrack (82.5%) loads the position's y first.
#include "game/MaxPlayers.h"
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/SZoneManager.h"
#endif
#include "game/common.h"
#include "game/SCreature.h"
#include "game/ObjArray.h"
#include "game/BitArray.h"
#include "game/HostMsg.h"
#include "game/main/mpsStream.h"
#ifdef MODULE_SERVER
#include "game/SModeGame.h"
#include "game/GodState.h"
#endif


#ifdef MODULE_SERVER
#define ZONE_MAX 0x24 // the zones loaded at once
#else
#define ZONE_MAX 3
#endif
#define MAP_MAX 0x146


// The players (gNetObjects; as in SModeStateWorldClear.cpp).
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
extern u8 gNetObjects[];

extern "C" {
void OSYieldThread(void);
void* fn_80019178(CellArray* cells, int index); // ObjArray::Get
int fn_800197F8(CellArray* cells, void* p);     // ObjArray's id of a cell
void fn_8001878C(mpsStream* s, void* data, u32 size); // reads a block
void fn_4_15764();
extern s32 lbl_804D6DA4; // the number of players
extern s32 lbl_804D6D48; // the game kind
extern const ZoneEntrySource lbl_4_rodata_26420; // the start zone: no players
extern const ZoneEntrySource lbl_4_rodata_26468; // with players
extern const ZoneEntrySource lbl_4_rodata_264B0; // kind 0xB
}
int GetModeFrameCount();
int FramesSince(int then, int now);
void HostAddressAll();
void AssignTeams();
void ResetTeams();
void WriteTeams(mpsStream* s);
void ReadTeams(mpsStream* s);
#ifdef MODULE_SERVER
extern Mode* gCurrentMode;
#endif

#define HANG() while (true) {}

// The maps (bits by map id).
struct MapBits : BitArray<MAP_MAX> {
    MapBits() { Clear(); }
};

// (Other units call these by their address names.)
#define ZoneManagerInit fn_4_57D80
#define ZoneManagerTerm fn_4_57E84
#define ZoneManagerUpdate fn_4_57EB0
#define ZoneById fn_4_57FA4
#define DeleteZones fn_4_5802C
#define RequestZone fn_4_580B0
#define FreeOldestZone fn_4_58140
#define FreeZone fn_4_58290
#define SleepZones fn_4_582B4
#define SetVisited fn_4_58370
#define IsVisited fn_4_583EC
#define MarkZone fn_4_58428
#define WriteZones fn_4_58460
#define ReadZones fn_4_5852C
#define StartZones fn_4_58600
#define GetStartEntry fn_4_5866C
#define SendWorldFlags fn_4_58750
#define Set534BB fn_4_58AC8
extern "C" {
void ZoneManagerInit();
void ZoneManagerTerm();
void ZoneManagerUpdate();
SZone* ZoneById(int map);
void DeleteZones();
void RequestZone(int map);
u8 FreeOldestZone(int* map);
u8 FreeZone();
void SleepZones();
void SetVisited(int map, u8 on);
bool IsVisited(u32 map);
void MarkZone(SZone* zone);
void WriteZones(mpsStream* s);
void ReadZones(mpsStream* s);
void StartZones();
void GetStartEntry(ZoneEntry* out);
void SendWorldFlags();
void Set534BB(s8 on);
}

TObjArray<SZone> sZones;
static u32 sCursor;      // the next zone to update
MapBits sMarked;         // the maps whose zone ran (ZoneApi132450 reads it)
MapBits sBitsAC;         // (ZoneApi132450 reads it)
static MapBits sVisited;
s8 gWorldFlagA;          // message 0x2C0
int gWorldId;
static Vec2 sEntryPos[0x18];
static s8 s1C8;          // the teams are assigned
s8 gWorldFlagB;          // message 0x2C1
s8 gWorldFlagC;
static s8 s1CB;
u8 s1CC;                 // the highest Luki cause (SPlayer.cpp)
s8 s1CD;                 // global: SPlayer.cpp reads it (gLukiWarned)

void ZoneManagerInit() {
    sZones.Create(2, sizeof(SZone), ZONE_MAX, (int)"SZoneManager");
    sCursor = 0;
    sMarked.Clear();
    sBitsAC.Clear();
    sVisited.Clear();
    gWorldFlagA = 0;
    gWorldId = -1;
    s1C8 = 0;
    gWorldFlagB = 0;
    s1CB = 0;
    gWorldFlagC = 0;
    s1CD = 0;
    for (int i = 0; i < 0x18; i++) {
        sEntryPos[i].x = 0.0f;
        sEntryPos[i].y = 0.0f;
    }
    fn_4_15764();
}

void ZoneManagerTerm() {
    DeleteZones();
    sZones.Release();
}

// Updates up to five zones, round robin.
void ZoneManagerUpdate() {
    SleepZones();
#ifdef MODULE_SERVER
    int n = 4;
    do {
#else
    for (int n = 5; n-- != 0;) {
#endif
        if (sCursor < ZONE_MAX) {
            SZone* zone = (SZone*)fn_80019178(&sZones, sCursor);
            if (zone != NULL) {
                zone->Update();
                if (zone->mState == SZone::kStateSleeping) {
                    delete zone;
                }
                OSYieldThread();
            }
        }
        if (++sCursor >= 0x24) {
            sCursor = 0;
#ifdef MODULE_ALONE
            break;
#endif
        }
#ifdef MODULE_SERVER
    } while (n-- != 0);
#else
    }
#endif
    SleepZones();
}

u16 ZoneUpdate1017BC(SZone* zone) {
    return fn_800197F8(&sZones, zone);
}

SZone* ZoneById(int map) {
    for (CellArrayIterator3 it = CellArrayIterator3(&sZones); !it.IsEnd(); it.Next()) {
        SZone* zone = (SZone*)it.Get();
        if (map == zone->MapId()) {
            return zone;
        }
    }
    return NULL;
}

void DeleteZones() {
    for (int i = sZones.mCount; i-- != 0;) {
        if (sZones.mUsed[i]) {
            SZone* zone = (SZone*)fn_80019178(&sZones, i);
            delete zone;
        }
    }
}

// Loads the zone of map unless it is loaded.
void RequestZone(int map) {
    SZone* zone = ZoneById(map);
    if (zone == NULL) {
        u32 max = sZones.mCount;
        u32 used = sZones.CountUsed();
        if (used == max) {
            if (!FreeZone()) {
                HANG();
            }
        }
        zone = new SZone(map);
    }
    zone->mFrames = 5;
}

// Frees the zone idle the longest (or the one the god view shows).
u8 FreeOldestZone(int* map) {
    *map = -1;
#ifdef MODULE_SERVER
    SZone* shown = (SZone*)gActingList.CurrentZone();
#endif
    int now = GetModeFrameCount();
    int most = 0;
    SZone* oldest = NULL;
    for (CellArrayIterator3 it = CellArrayIterator3(&sZones); !it.IsEnd(); it.Next()) {
        SZone* zone = (SZone*)it.Get();
#ifdef MODULE_SERVER
        if (zone != shown && zone->CanSleep()) {
#else
        if (zone != NULL && zone->CanSleep()) {
#endif
            int idle = FramesSince(zone->unk4D4, now);
            if (most < idle) {
                most = idle;
                oldest = zone;
            }
        }
    }
    if (oldest != NULL) {
        *map = oldest->MapId();
        delete oldest;
        return 1;
    }
#ifdef MODULE_SERVER
    if (shown != NULL) {
        *map = shown->MapId();
        delete shown;
        return 1;
    }
#endif
    return 0;
}

u8 FreeZone() {
    int map;
    return FreeOldestZone(&map);
}

// Puts the zones without players to sleep and frees the sleeping ones.
void SleepZones() {
    for (int i = 0; i < sZones.mCount; i++) {
        SZone* zone = (SZone*)fn_80019178(&sZones, i);
        if (zone != NULL) {
            if (zone->mState != SZone::kStateSleeping && *(s8*)&zone->m538 && zone->CanSleep()) {
                zone->Sleep();
            }
            if (zone->mState == SZone::kStateSleeping) {
                delete zone;
            }
        }
    }
}

void SetVisited(int map, u8 on) {
    if (map == -1) {
        HANG();
    }
    if (on) {
        sVisited.Set(map, 1);
    } else {
        sVisited.Set(map, 0);
    }
}

bool IsVisited(u32 map) {
    return sVisited.Get(map);
}

void MarkZone(SZone* zone) {
    sMarked.Set(zone->MapId(), 1);
}

void WriteZones(mpsStream* s) {
    s->WriteData(&sMarked, sizeof(sMarked.mBits));
    s->WriteData(&sVisited, sizeof(sVisited.mBits));
    for (u32 i = 0; i < 0x18; i++) {
        s->WriteVec2(&sEntryPos[i].x);
    }
    s->WriteU8(gWorldFlagA);
    s->WriteS8(s1C8);
    WriteTeams(s);
    s->WriteS8(gWorldFlagB);
    s->WriteS8(gWorldFlagC);
    s->WriteS8(s1CB);
    s->WriteU8(s1CC);
}

void ReadZones(mpsStream* s) {
    fn_8001878C(s, &sMarked, sizeof(sMarked.mBits));
    fn_8001878C(s, &sVisited, sizeof(sVisited.mBits));
    for (u32 i = 0; i < 0x18; i++) {
        s->ReadVec2(&sEntryPos[i].x);
    }
    u8 flag;
    s->ReadU8(&flag);
    gWorldFlagA = flag;
    s->ReadS8(&s1C8);
    ReadTeams(s);
    s->ReadS8(&gWorldFlagB);
    s->ReadS8(&gWorldFlagC);
    s->ReadS8(&s1CB);
    s->ReadU8(&s1CC);
}

void StartZones() {
    for (CellArrayIterator3 it = CellArrayIterator3(&sZones); !it.IsEnd(); it.Next()) {
        ((SZone*)it.Get())->Start();
    }
}

// The zone the game starts in.
void GetStartEntry(ZoneEntry* out) {
    int kind = lbl_804D6D48;
    if (lbl_804D6DA4 == 0) {
        *out = ZoneEntry(&lbl_4_rodata_26420);
        return;
    }
    if (kind == 0xB) {
        *out = ZoneEntry(&lbl_4_rodata_264B0);
        return;
    }
    *out = ZoneEntry(&lbl_4_rodata_26468);
}

void SendWorldFlags() {
    s8 a = gWorldFlagA;
    if (BeginHostMsg(0x2C0)) {
        HostWriteS8(a);
        EndHostMsg();
    }
    s8 b = gWorldFlagB;
    if (BeginHostMsg(0x2C1)) {
        HostWriteS8(b);
        EndHostMsg();
    }
}

Vec2* EntryPos(int i) {
    if ((u32)i >= 0x18) {
        HANG();
    }
    return &sEntryPos[i];
}

void EntryTrack(int i, Vec2* pos) {
    if ((u32)i >= 0x18) {
        HANG();
    }
    sEntryPos[i].x = pos->x;
    sEntryPos[i].y = pos->y;
}

void WorldSetFlag(u8 on) {
    gWorldFlagA = on;
    HostAddressAll();
    s8 a = gWorldFlagA;
    if (BeginHostMsg(0x2C0)) {
        HostWriteS8(a);
        EndHostMsg();
    }
}

extern "C" void WorldCall1__Fv(int id) {
    gWorldId = id;
#ifdef MODULE_SERVER
    SModeGame* mode = gCurrentMode->mId == 0x11 ? (SModeGame*)gCurrentMode : NULL;
    mode->StopReporting();
#endif
}

void WorldCall2() {
    gWorldId = -1;
}

void WorldCall3() {
    if (s1C8 == 1) {
        HANG();
    }
    s1C8 = 1;
    AssignTeams();
}

u8 WorldQuery1() {
    return s1C8 != 0;
}

void WorldCall4() {
    if (s1C8) {
        s1C8 = 0;
        ResetTeams();
    }
}

void WorldGet1() {
    gWorldFlagB = 1;
    HostAddressAll();
    if (BeginHostMsg(0x2C1)) {
        HostWriteS8(1);
        EndHostMsg();
    }
}

void WorldCall5() {
    gWorldFlagB = 0;
    HostAddressAll();
    if (BeginHostMsg(0x2C1)) {
        HostWriteS8(0);
        EndHostMsg();
    }
    for (PoolIter it = PoolIter(gNetObjects, 0, MAX_PLAYERS, 0x8011); it.mIndex < it.mEnd; it.Next()) {
        ((SAccountPlayer*)it.Get())->SetBusyDone();
    }
}

void Set534BB(s8 on) {
    s1CB = on;
}

u8 WorldQuery2() {
    return s1CB != 0;
}
