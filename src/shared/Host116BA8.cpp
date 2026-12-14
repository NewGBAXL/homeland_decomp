// Teams (alone unk_116BA8, server unk_0AADA8): up to 13 teams in a pool
// with an intrusive list, the team members (player ids) in one list, and
// the five-team assignment of the players. Callees without stable names go
// through game/ScriptBuiltinCallees.h. Names are placeholders.
// NONMATCHING: AssignTeams (93%), SendTeamList (92%), CollectTeams (99.8%),
// TeamCall117950 (96.7%), ZoneOccupied (99.9%: the script argument and value swap stack slots; declaration orders tried), TeamCall117D8C (96.6%: frame),
// TeamCall117194, TeamCall1173DC, TeamCall1174EC, ResetTeams, CountTeamPlayers
// and PickSmallestTeam (90-99%: register choice and ordering);
// all functions are written, and the data sections match.
#include "types.h"
#include "game/HostRodata.h"
#include "game/common.h"
#include "game/TeamPool.h"
#include "game/SCreature.h"
#include "game/ScriptBuiltinCallees.h"

// main.dol callees and data, declared through their alone addresses so
// renames follow.
extern "C" {
int SBC_80018A94(int stream, s16 v);
int SBC_80018A64(void* stream, s8 v);
int SBC_80018B8C(void* stream, void* data, u32 size);
int SBC_8001A938(int* random, int lo, int hi);
}
extern int SBD_4ACB8;
extern int gNetObjects;


#ifdef MODULE_SERVER
#define PLAYER_MAX 0x23
#else
#define PLAYER_MAX 0x12
#endif

// A list position handed to the script builtins (TeamScript144AD0.cpp).
struct MemberList {
    MemberList() {}

    TeamPool* mPool;
    TeamNode* mHead;
};

// The message stream: direct calls in alone, virtual in the server.
#ifdef MODULE_SERVER
struct HostStream {
    virtual void V8();
    virtual void VC();
    virtual void WriteS16(s16 v);
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual void WriteS8(s8 v);
};
#define SEND_S16(x) ((HostStream*)SBD_4ACB8)->WriteS16(x)
#define SEND_S8(x) ((HostStream*)SBD_4ACB8)->WriteS8(x)
#else
#define SEND_S16(x) SBC_80018A94(SBD_4ACB8, x)
#define SEND_S8(x) SBC_80018A64((void*)SBD_4ACB8, x)
#endif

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

// The players' fields used here.
struct TeamPlayer {
    u16 mId;
    u8 unk2[0x14 - 2];
    u8 mRank;
    u8 unk15[0x4C - 0x15];
    s8 mTeam;
    u8 unk4D[0x110 - 0x4D];
    void* mZone;
    u8 unk114[0x4EC - 0x114];
    int m4EC;
};


struct Random;
extern Random lbl_801ACAA4; // the game's random generator (main.dol)

struct TeamBasePos {
    s16 mZone;
    u16 mPoint;
};
// This unit's .bss after game/common.h's statics and the REL prefix block
// (the pool's destructor record comes before it).
static TeamPool sTeams;
static TeamMembers sTeamMembers;

// The default teams: each one's level and members.
static const s8 sDefaultLevels[13] = {3, 2, 3, 3, 4, 4, 4, 5, 5, 6, 5, 7, 5};
static const s16 sDefaultTeam0[2] = {22, 23};
static const s16 sDefaultTeam1[1] = {16};
static const s16 sDefaultTeam2[2] = {26, 28};
static const s16 sDefaultTeam3[4] = {55, 56, 57, 52};
static const s16 sDefaultTeam4[5] = {73, 69, 70, 71, 72};
static const s16 sDefaultTeam5[1] = {93};
static const s16 sDefaultTeam6[1] = {108};
static const s16 sDefaultTeam7[2] = {132, 131};
static const s16 sDefaultTeam8[6] = {126, 121, 122, 123, 124, 125};
static const s16 sDefaultTeam9[4] = {145, 142, 143, 144};
static const s16 sDefaultTeam10[2] = {156, 155};
static const s16 sDefaultTeam11[3] = {161, 159, 160};
static const s16 sDefaultTeam12[3] = {195, 193, 194};

// Each team's zone and base point.
static const u16 sTeamZones[13] = {9, 4, 5, 8, 17, 2, 10, 3, 2, 2, 3, 29, 14};
static const TeamBasePos sTeamBases[13] = {
    {23, 4}, {7, 28}, {28, 13}, {51, 12}, {69, 5}, {81, 48}, {107, 30},
    {131, 6}, {121, 14}, {142, 8}, {155, 16}, {159, 18}, {193, 2},
};
s8 TeamCall1175A0(int leader);


TeamInfo* GetTeam(s8 team);
int TeamCall117150();
u8 TeamCall11739C(s8 team);
int TeamCall11745C(s8 team);
s8 TeamCall1174EC(s16 id);

int MemberIdOf(void* player) {
    int i = *(int*)((u8*)player + 4);
    if (i >= sTeamMembers.mCount) {
        HANG();
    }
    return sTeamMembers.mIds[i];
}

void ClearTeams() {
    sTeams.mHead = 0;
    memset(sTeams.mNodes, 0, sizeof(sTeams.mNodes));
    sTeamMembers.mCount = 0;
}

void Host116C18() {}

int TeamCall117150() {
    int n = 0;
    for (TeamNode* t = sTeams.mHead; t != 0;) {
        if (t != 0) {
            t = t->mNext;
        }
        n++;
    }
    return n;
}

MemberList TeamCall117180() {
    MemberList list;
    list.mPool = &sTeams;
    list.mHead = sTeams.mHead;
    return list;
}

static inline s16 MemberAt(int i) {
    if (i >= sTeamMembers.mCount) {
        HANG();
    }
    return sTeamMembers.mIds[i];
}

int TeamCall117304(s8 team) {
    return MemberAt(GetTeam(team)->mFirst);
}

int TeamCall117350(s8 team, s8 level) {
    if (level < 1) {
        HANG();
    }
    TeamInfo* t = GetTeam(team);
    if (t == 0) {
        HANG();
    }
    t->mLevel = level;
}

u8 TeamCall11739C(s8 team) {
    if (team == -1) {
        HANG();
    }
    TeamInfo* t = GetTeam(team);
    if (t == 0) {
        HANG();
    }
    return t->mLevel;
}

int TeamCall1173DC(s16 id) {
    int team = TeamCall1174EC(id);
    if ((s8)team != -1) {
        return TeamCall11745C(team);
    }
    return -1;
}

int TeamCall117414(s8 team, int leader) {
    if (leader == -1) {
        HANG();
    }
    TeamInfo* t = GetTeam(team);
    if (t == 0) {
        HANG();
    }
    t->mLeader = leader;
}

int TeamCall11745C(s8 team) {
    TeamInfo* t = GetTeam(team);
    if (t != 0) {
        return t->mLeader;
    }
    return -1;
}

TeamInfo* GetTeam(s8 team) {
    TeamPool* pool = &sTeams;
    TeamNode* t = pool->mHead;
    u32 n = team;
    while (n != 0 && t != 0) {
        n--;
        if (t != 0) {
            t = t->mNext;
        }
    }
    if (pool != 0) {
        if (t == 0) {
            HANG();
        }
        return &t->mInfo;
    }
    return 0;
}

s8 TeamCall1174EC(s16 id) {
    int index = sTeamMembers.IndexOf(id);
    if (index != -1) {
        s8 team = 0;
        for (TeamIter it = sTeams.Begin(); it.mNode != 0; ++it, team++) {
            TeamInfo& info = *it;
            if (info.mFirst <= index && index < info.mFirst + info.mCount) {
                return team;
            }
        }
    }
    return -1;
}

s8 TeamCall1175A0(int leader) {
    s8 sum = 0;
    for (s8 t = 0; t < TeamCall117150(); t++) {
        if (leader == TeamCall11745C(t)) {
            sum += TeamCall11739C(t);
        }
    }
    return sum;
}

// Tells the clients a player's team.
static inline void SendTeam(TeamPlayer* p) {
    SBC_A341C((int)p->mZone);
    u16 id = p->mId;
    s8 team = p->mTeam;
    if ((u8)SBC_A35EC(0x1F4)) {
        SEND_S16((s16)id);
        SEND_S8(team);
        SBC_A3668();
    }
}

static inline int Min(int a, int b) {
    return a < b ? a : b;
}

void TeamStartPoint(int team, int* zone, u16* point);

// Deals the players into the five teams in rank order, back and forth
// (0 1 2 3 4 4 3 2 1 0 0 1 ...), and sends each to its team's start.
void AssignTeams() {
    int n = 0;
    TeamPlayer* players[PLAYER_MAX];
    for (u8 rank = 50; rank >= 1; rank--) {
        PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
        for (; it.mIndex < it.mEnd; it.Next()) {
            TeamPlayer* p = (TeamPlayer*)it.Get();
            if (rank == p->mRank) {
                players[n++] = p;
            }
        }
    }
    if (n <= 0) {
        HANG();
    }
    int sizes[5];
    for (int k = 0; k < 5; k++) {
        sizes[k] = 0;
    }
    int step = 1;
    s8 team = 0;
    for (int i = 0; i < n; i++) {
        TeamPlayer* p = players[i];
        p->mTeam = team;
        int zone;
        u16 point;
        TeamStartPoint(team, &zone, &point);
        SBC_C0148((int)p, zone, point, (int)"\x83\x58\x83\x5E\x81\x5B\x83\x67\x82\xBF\x82\xC4\x82\xF1", 1);
        SendTeam(p);
        sizes[team]++;
        team += step;
        if (team == 5) {
            step = -1;
            team = 4;
        } else if (team < 0) {
            step = 1;
            team = 0;
        }
    }
    PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
    for (; it.mIndex < it.mEnd; it.Next()) {
        TeamPlayer* p = (TeamPlayer*)it.Get();
        ((SCreature*)p)->Halt(1, 0);
        SBC_B98EC((int)p);
        SBC_BEF04((int)p);
        SBC_BED18((int)p, 0);
        if (p->m4EC == 0) {
            SBC_B5D0C((int)p, 1);
        }
    }
}

void ResetTeams() {
    if (SBC_109F80()) {
        ClearTeams();
        PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
        for (; it.mIndex < it.mEnd; it.Next()) {
            TeamPlayer* p = (TeamPlayer*)it.Get();
            p->mTeam = -1;
            SendTeam(p);
        }
    }
}

#pragma push
#pragma opt_dead_assignments off
int CountTeamPlayers(int team) {
    int n = 0;
    PoolIter it = PoolIter(&gNetObjects, 0, PLAYER_MAX, 0x8011);
    for (; it.mIndex < it.mEnd; it.Next()) {
        TeamPlayer* p = (TeamPlayer*)it.Get();
        if (team == p->mTeam) {
            n++;
        }
    }
    return n;
}
#pragma pop

// Up to 5 team numbers.
struct TeamChoice {
    void Add(s8 team) {
        mItems[mCount++] = team;
        if (mCount > 5) {
            HANG();
        }
    }

    int mCount;
    s8 mItems[5];
};

int PickSmallestTeam() {
    int counts[5];
    int least = 0x7FFFFFFF;
    for (int i = 0; i < 5; i++) {
        counts[i] = CountTeamPlayers(i);
        least = Min(least, counts[i]);
    }
    TeamChoice choice;
    choice.mCount = 0;
    for (s8 t = 0; t < 5; t++) {
        if (least == counts[t]) {
            choice.Add(t);
        }
    }
    int r = SBC_8001A938((int*)&lbl_801ACAA4, 0, choice.mCount - 1);
    if (r >= choice.mCount) {
        HANG();
    }
    return choice.mItems[r];
}

void TeamScores(s8* out) {
    for (s8 i = 0; i < 5; i++) {
        out[i] = TeamCall1175A0(i);
    }
}

s8 TeamRank(s8 team) {
    s8 scores[5];
    TeamScores(scores);
    s8 rank = 1;
    s8 mine = scores[team];
    for (s8 i = 0; i < 5; i++) {
        if (scores[i] > mine) {
            rank++;
        }
    }
    return rank;
}

s8 TeamCall1178DC(s8* out, s8 rank) {
    s8 n = 0;
    for (s8 i = 0; i < 5; i++) {
        if (rank == TeamRank(i)) {
            out[n++] = i;
        }
    }
    return n;
}

void TeamStartPoint(int team, int* zone, u16* point) {
    *zone = 0xB3;
    *point = 0xE;
}

u16 TeamZone(s8 team) {
    return sTeamZones[team];
}

void TeamBase(s8 team, s16* out) {
    if (team >= 13) {
        HANG();
    }
    out[0] = sTeamBases[team].mZone;
    out[1] = sTeamBases[team].mPoint;
}

#pragma push
#pragma opt_dead_assignments off
int TeamCall117194(s8 level, s8 count, s8* members) {
    if (sTeams.Count() >= 13) {
        HANG();
    }
    if (level > 10) {
        HANG();
    }
    if (level < 2) {
        HANG();
    }
    TeamInfo info;
    info.mLeader = -2;
    info.mLevel = level;
    info.mFirst = sTeamMembers.mCount;
    info.mCount = count;
    sTeams.Insert(sTeams.End(), info);
    if (count + sTeamMembers.mCount >= 50) {
        HANG();
    }
    for (int i = 0; i < count; i++) {
        sTeamMembers.Add(((s16*)members)[i]);
    }
}
#pragma pop

int TeamCall116EE4() {
    TeamCall117194(sDefaultLevels[0], 2, (s8*)sDefaultTeam0);
    TeamCall117194(sDefaultLevels[1], 1, (s8*)sDefaultTeam1);
    TeamCall117194(sDefaultLevels[2], 2, (s8*)sDefaultTeam2);
    TeamCall117194(sDefaultLevels[3], 4, (s8*)sDefaultTeam3);
    TeamCall117194(sDefaultLevels[4], 5, (s8*)sDefaultTeam4);
    TeamCall117194(sDefaultLevels[5], 1, (s8*)sDefaultTeam5);
    TeamCall117194(sDefaultLevels[6], 1, (s8*)sDefaultTeam6);
    TeamCall117194(sDefaultLevels[7], 2, (s8*)sDefaultTeam7);
    TeamCall117194(sDefaultLevels[8], 6, (s8*)sDefaultTeam8);
    TeamCall117194(sDefaultLevels[9], 4, (s8*)sDefaultTeam9);
    TeamCall117194(sDefaultLevels[10], 2, (s8*)sDefaultTeam10);
    TeamCall117194(sDefaultLevels[11], 3, (s8*)sDefaultTeam11);
    TeamCall117194(sDefaultLevels[12], 3, (s8*)sDefaultTeam12);
}

class mpsStream {
public:
    void ReadS8(s8* out);
    void ReadU16(u16* out);
    void WriteS8(s8 v);
    void WriteS16(s16 v);
};

void ReadTeams(mpsStream* s) {
    for (int i = 0; i < 13; i++) {
        TeamInfo info;
        s->ReadS8(&info.mLeader);
        s->ReadS8(&info.mLevel);
        s->ReadS8(&info.mFirst);
        s->ReadS8(&info.mCount);
        if (info.mCount != 0) {
            sTeams.Insert(sTeams.End(), info);
        }
    }
    for (int j = 0; j < 50; j++) {
        s16 id;
        s->ReadU16((u16*)&id);
        if (id != -1) {
            sTeamMembers.Add(id);
        }
    }
}

// A set of up to 5 teams.
struct TeamSet {
    TeamSet() { mCount = 0; }
    void Remove(int team) {
        int i;
        for (i = 0; i < mCount; i++) {
            if (team == mTeams[i]) {
                break;
            }
        }
        if (i < mCount) {
            for (mCount--; i < mCount; i++) {
                mTeams[i] = mTeams[i + 1];
            }
        }
    }
    int At(int i) {
        if (i < 0 || i >= mCount) {
            HANG();
        }
        return mTeams[i];
    }

    int IndexOf(int team) {
        for (int i = 0; i < mCount; i++) {
            if (team == mTeams[i]) {
                return i;
            }
        }
        return -1;
    }
    void Add(int team) {
        if (IndexOf(team) < 0 && mCount < 5) {
            mTeams[mCount++] = team;
        }
    }

    int mTeams[5];
    int mCount;
};

struct CreatureIter {
    CreatureIter(void* table, int from, int count);
    void Next();

    void** mBegin;
    void** mEnd;
    void** mCur;
};

// The teams of the creatures in an area.
void CollectTeams(void* area, TeamSet* out) {
    out->mCount = 0;
    CreatureIter it = CreatureIter(area, 0, PLAYER_MAX);
    for (; it.mCur < it.mEnd; it.Next()) {
        u8 team = ((TeamPlayer*)*it.mCur)->mTeam;
        if ((s8)team == -1) {
            HANG();
        }
        out->Add((s8)team);
    }
}

#ifdef MODULE_SERVER
#ifndef fn_4_EFD3C
#define fn_4_EFD3C Write__20mtStreamOutputBufferFPCviii // mtStreamOutputBuffer::Write(data, size, offset, whence), by its symbol name
#endif
extern "C" void fn_4_EFD3C(void* stream, void* data, u32 size, int, int); // the server stream write (as in SManualMsgSender.cpp)
#define SEND_DATA(p, n) fn_4_EFD3C((void*)SBD_4ACB8, p, n, 0, 2)
#else
#define SEND_DATA(p, n) SBC_80018B8C((void*)SBD_4ACB8, p, n)
#endif

struct SPlayer;

// Sends a player every team's leader and level.
void SendTeamList(SPlayer* player) {
    s8 leaders[16];
    s8 levels[16];
    s8 n = 0;
    for (TeamIter it = sTeams.Begin(); it.mNode != 0; ++it) {
        TeamInfo& t = *it;
        s8 i = n++;
        leaders[i] = t.mLeader;
        levels[i] = t.mLevel;
    }
    SBC_A31D0((int)player);
    const u16 id = *(u16*)player;
    if ((u8)SBC_A35EC(0x263)) {
        SEND_S16((s16)id);
        SEND_S8(n);
        SEND_DATA(leaders, n);
        SEND_DATA(levels, n);
        SBC_A3668();
    }
}

void WriteTeams(mpsStream* s) {
    int n = 0;
    for (TeamIter it = sTeams.Begin(); it.mNode != 0; ++it) {
        s->WriteS8((*it).mLeader);
        s->WriteS8((*it).mLevel);
        s->WriteS8((*it).mFirst);
        s->WriteS8((*it).mCount);
        n++;
    }
    for (; n < 13; n++) {
        s->WriteS8(-1);
        s->WriteS8(0);
        s->WriteS8(0);
        s->WriteS8(0);
    }
    int j;
    for (j = 0; j < sTeamMembers.mCount; j++) {
        s->WriteS16(sTeamMembers.At(j));
    }
    for (; j < 50; j++) {
        s->WriteS16(-1);
    }
}

// A position in a team's members: the team and a member index.
union MemberCursor {
    struct {
        TeamInfo* mTeam;
        int mIndex;
    } s;
    u64 v;
};

u64 TeamMembersOf(s8 team) {
    MemberCursor c;
    c.s.mTeam = GetTeam(team);
    c.s.mIndex = c.s.mTeam->mFirst;
    return c.v;
}

struct CellIter {
    CellIter(void* array, int start, int count);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int mEnd;
    int mIndex;
};

// Up to PLAYER_MAX players.
struct PlayerList {
    PlayerList() { Clear(); }
    void Clear() {
        for (int i = PLAYER_MAX; i-- > 0;) {
            mItems[i] = 0;
        }
    }
    void Add(void* p) {
        for (int i = 0; i < PLAYER_MAX; i++) {
            if (mItems[i] == 0) {
                mItems[i] = p;
                return;
            }
        }
    }
    int Count() {
        u16 n = 0;
        for (int i = 0; i < PLAYER_MAX; i++) {
            if (mItems[i] != 0) {
                n++;
            }
        }
        return n;
    }

    void* mItems[PLAYER_MAX];
};

// Sends each team's players to its start point.
#pragma push
#pragma opt_dead_assignments off
int TeamCall117950(void* p) {
    PlayerList list;
    for (int team = 0; team < 5; team++) {
        int zone;
        u16 point;
        TeamStartPoint(team, &zone, &point);
        list.Clear();
        CellIter it = CellIter(&gNetObjects, 0, PLAYER_MAX);
        for (; it.mIndex < it.mEnd; it.Next()) {
            TeamPlayer* player = (TeamPlayer*)it.Get();
            if (team == player->mTeam) {
                list.Add(player);
            }
        }
        if (list.Count() > 0) {
            SBC_109954((int*)list.mItems, zone, 0, 1, 1, point);
        }
    }
}
#pragma pop

struct ScriptObj;
struct ScriptValue {
    ScriptValue() {}
    int mRaw;
    void Make(int raw);
};


static inline int ZoneId(SZone* zone) {
    return zone->MapId();
}

// A team-member position, unaligned (the u64 view is only for the return).
struct MemberPos {
    TeamInfo* mTeam;
    int mIndex;
};

static inline u8 AtEnd(MemberPos* c) {
    return c->mIndex >= c->mTeam->mFirst + c->mTeam->mCount ? 1 : 0;
}

// A team occupies a zone (-1: a random team present there other than the
// owner; none: the zone has no owner): runs the zone's
// onJintoriOccupiedBossZone and its team's running zones'
// onJintoriOccupiedSubZone.
void ZoneOccupied(void* who, int team) {
    if (team == -2) {
        HANG();
    }
    SZone* zone = *(SZone**)((u8*)who + 0x110);
    int owner = TeamCall1173DC(ZoneId(zone));
    if (team != -1) {
        TeamSet here;
        CollectTeams(zone, &here);
        if (here.IndexOf(team) < 0) {
            team = -1;
        }
    }
    if (team == -1) {
        TeamSet here;
        CollectTeams(zone, &here);
        if (owner != -2) {
            here.Remove(owner);
        }
        if (here.mCount > 0) {
            team = here.At(SBC_8001A938((int*)&lbl_801ACAA4, 0, here.mCount - 1));
        }
    }
    if (team == -1) {
        SBC_1091D4(ZoneId(zone), 0, 0, 4);
        return;
    }
    int value = (team << 2) | 1;
    ScriptValue args[1];
    args[0].mRaw = -1;
    ScriptValue v;
    v.Make(value);
    args[0] = v;
    zone->CallScript("onJintoriOccupiedBossZone", 1, args, 2);
    MemberPos c;
    *(u64*)&c = TeamMembersOf(TeamCall1174EC(ZoneId(zone)));
    for (; !AtEnd(&c); c.mIndex++) {
        SZone* z = (SZone*)SBC_1017EC((void*)MemberIdOf(&c));
        if (z != 0 && z != zone && z->mState == SZone::kStateRunning) {
            ScriptValue args2[1];
            args2[0].mRaw = -1;
            ScriptValue w;
            w.Make(value);
            args2[0] = w;
            z->CallScript("onJintoriOccupiedSubZone", 1, args2, 2);
        }
    }
}

// Up to 40 zone ids, each added once.
struct ZoneList {
    ZoneList() { mCount = 0; }
    int IndexOf(int id) {
        for (int i = 0; i < mCount; i++) {
            if (id == mIds[i]) {
                return i;
            }
        }
        return -1;
    }
    bool Contains(int id) { return IndexOf(id) >= 0; }
    bool Add(int id) {
        if (IndexOf(id) >= 0) {
            return false;
        }
        if (mCount < 40) {
            mIds[mCount++] = id;
            return true;
        }
        return false;
    }
    int At(int i) {
        if (i < 0 || i >= mCount) {
            HANG();
        }
        return mIds[i];
    }

    int mIds[40];
    int mCount;
};

void TeamBase(s8 team, s16* out);
u16 TeamZone(s8 team);

// Starts a team's round: players of the other teams in its members' zones
// go to its base (flagged when the base zone is one of them), its own
// players there to its leader's start, then the zones restart.
int TeamCall117D8C(s8 team) {
    ZoneList zones;
    MemberPos c;
    *(u64*)&c = TeamMembersOf(team);
    for (; !AtEnd(&c); c.mIndex++) {
        if (!zones.Add(MemberIdOf(&c))) {
            HANG();
        }
    }
    int leader = TeamCall11745C(team);
    PlayerList list;
    list.Clear();
    CellIter it = CellIter(&gNetObjects, 0, PLAYER_MAX);
    for (; it.mIndex < it.mEnd; it.Next()) {
        TeamPlayer* p = (TeamPlayer*)it.Get();
        int zone = SBC_1090C0(p);
        if (leader != p->mTeam && zones.Contains(zone)) {
            list.Add(p);
        }
    }
    u8 inside = 1;
    s16 base[2];
    TeamBase(team, base);
    if (!zones.Contains(base[0])) {
        inside = 0;
    }
    SBC_109954((int*)list.mItems, base[0], 0, 1, inside, ((u16*)base)[1]);
    list.Clear();
    CellIter it2 = CellIter(&gNetObjects, 0, PLAYER_MAX);
    for (; it2.mIndex < it2.mEnd; it2.Next()) {
        TeamPlayer* p = (TeamPlayer*)it2.Get();
        int zone = SBC_1090C0(p);
        if (leader == p->mTeam && zones.Contains(zone)) {
            list.Add(p);
        }
    }
    int count = TeamCall117304(team);
    SBC_109954((int*)list.mItems, count, 0, 1, 1, TeamZone(team));
    for (int i = 0; i < zones.mCount; i++) {
        void* z = (void*)SBC_1017EC((void*)zones.At(i));
        if (z != 0) {
            SBC_104260(z);
        }
        if (i >= zones.mCount) {
            HANG();
        }
    }
}
