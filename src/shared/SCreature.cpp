// A creature on the host (alone and server). Placeholder names.
// NONMATCHING: a draft; most functions are not written yet. The layout is in
// game/SCreature.h.
#include "game/MaxPlayers.h"
#include "game/HostRodata.h"
#include "game/Condition.h"

#include "game/StateS.h"

#include "game/StateCC.h"

#include "game/STechnique.h"

#include "game/Phenomenon.h"

#include "game/HostMsg.h"

#include "game/Camera.h"

#include "game/TargetFilter.h"

#include "game/main/mpsStream.h"
#ifdef MODULE_SERVER
#include "game/GodState.h"
#endif

extern "C" {
void* fn_8001983C(void* array, u16 id);                  // a net object by ID (main.dol)
void fn_8001B72C(s8* dst, const char* src, u32 size);    // bounded string copy (main.dol)
}

// A script value (as in RandomScript145948.cpp).
struct ScriptValue {
    ScriptValue() {}
    static ScriptValue Make(int raw);
    int mRaw;
};

// More unreferenced constants after the host table (the same in both
// modules; placeholder name).
static const u32 sCreatureRodata[124] = {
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

extern CellArray gNetObjects; // the net objects (creatures and items)

class StateSCreatureAttack : public StateSCreatureDoAction {
public:
    StateSCreatureAttack(SCreature* owner, u16 target);
    virtual int GetId();
    virtual bool IsBlocked(SCreature* owner);
    virtual void Act(SCreature* owner);
};

struct ScriptRef;

int ScriptObjStop(ScriptObj* obj);

class StateSCreatureEvent : public ActionStateSCreature {
public:
    StateSCreatureEvent(SCreature* owner, ScriptRef* ref, int arg);
    ScriptObj* GetScript();
    u8 Join(ScriptObj* obj, SCreature* who);
    void Attach(SCreature* partner);
    int& mArg18() { return *(int*)((u8*)this + 0x18); }
    void Cancel();
    void Leave(SCreature* who);
    void OpenQueue();
    void ClearScript();
    SAccountPlayer* Player() { return *(SAccountPlayer**)((u8*)this + 0x54); }
    int& mArg() { return *(int*)((u8*)this + 0x10); }
    s8& m14() { return *(s8*)((u8*)this + 0x14); }
    u8& m58() { return *(u8*)((u8*)this + 0x58); }
    u16 GiftObj() { return *(u16*)((u8*)this + 0x5A); }
    u16& GiftObjRef() { return *(u16*)((u8*)this + 0x5A); }
    int& mArg5C() { return *(int*)((u8*)this + 0x5C); }
    void SetPlayer(SAccountPlayer* player);
    void Start(ScriptObj* obj, int text, int arg);
    u8 GiveGift(SCreature* receiver);

    u8 mBody[0x60 - sizeof(ActionStateSCreature)]; // (0x60 bytes in all)
};

StateSCreatureEvent* CreatureEvent(SCreature* creature); // the current event state (alone 0xB1D30)

void CreatureEventBegin(SCreature* creature, int a);      // alone 0xAD0E8 (placeholder)

void CreatureStopMove(SCreature* creature);               // alone 0xAF63C (placeholder)

extern "C" void* memcpy(void* dst, const void* src, u32 n);

#ifdef MODULE_SERVER

#define CREATURE_POOL_FIRST 0x23

#else

#define CREATURE_POOL_FIRST 0x12

#endif

void* FindScriptClass(void* table, const char* name);

void ScriptInit(void* self, void* cls, SCreature* owner); // alone 0x11EA1C (placeholder)

extern void* gScriptClasses;

struct ScriptObject;

void ScriptCall11E770(ScriptObject* obj);

extern "C" u16 fn_800197F8(void* array, void* p); // the net ID of an object (main.dol)

// Not moving (MoveAlgorithmNull.cpp).
class MoveAlgorithmNull : public MoveAlgorithm {
public:
    MoveAlgorithmNull(SCreature* owner) : MoveAlgorithm(owner) {}
    virtual void Enter();
    virtual void Update();
    virtual int V14();
};

f32 ReachDistance(CCreature* a, CCreature* b);

#ifdef MODULE_SERVER

#define NEARBY_MAX 65

#else

#define NEARBY_MAX 48

#endif

// ---- batch 12 ----

SCreature* ResolveRoot(SCreature* c);   // alone 0x2066C (Creature_2.cpp; placeholder)

SCreature* ResolveFirst(SCreature* c);  // alone 0x206C0 (Creature_2.cpp; placeholder)

u8 IsNearCreature(SCreature* c, SCreature* other); // alone 0x20714 (Creature_2.cpp; placeholder)

void TellPlayer(SCreature* player, int a);          // alone 0xB3BE4 (SPlayer.cpp; placeholder)

int DropFrames(int frames);

u8 SameSide(CCreature* a, CCreature* b);

SAccountPlayer* FirstAccountPlayer();

void* ScriptCreate(void* table, const char* name, char* text, int argc, ScriptValue* argv);

void* TripleAt(struct Triple* t, int i);

extern "C" char* strcpy(char* dst, const char* src);

void FieldMark(struct CameraField* field, u16 a, Vec2* pos); // alone 0x17AD0 (placeholder)

void PhenomenonEnded(SCreature* c, SCreature* by, int arg, Phenomenon* p); // alone 0xEFB90 (placeholder)

u8 GetKindRate(int kind, int idx);

f32 ItemBonusRateProduct(const u16* items, int kind);

// The angle from one creature to another, built in place (as an argument).
struct AngleBetweenOf : public Angle {
    AngleBetweenOf(SCreature* from, SCreature* to) { AngleBetween(&value, from->Base(), to->Base()); }
};

void NoWarpDone(SCreature* creature);

Vec2* EntryPos(int entry); // alone 0x101FD0 (SZone.cpp; placeholder)

void FindPlace(Vec2* out, struct Camera* area, const Vec2* pos, struct PlaceObject* obj, u8 strict);

#ifdef MODULE_SERVER
// Adds to a byte, keeping it within 1..max (a weak copy at the end of the server unit;
// alone's is in CCreature.cpp).
inline u8 SetBaseValue(void* p, int max, int delta);
#else
void SetBaseValue(void* p, int kind, int value); // alone 0x43DB0 (placeholder)
#endif

static inline void CopyVec2(Vec2* dst, const Vec2* src) {
    dst->x = src->x;
    dst->y = src->y;
}

struct Vec2Pod {
    f32 x, y;
};

// ---- batch 12, part 2 ----


int ScriptRawOf(void* p);

// The client a message came from (as SModeStateWorldClear.cpp reads it).
struct ClientRecord {
    /* 0x0 */ u32 mId;
    /* 0x4 */ SCreature* mPlayer;
};

extern ClientRecord* gCurClient;

int GetModeFrameCount();


// A creature message with a 16-bit argument (placeholder).
struct CreatureMsg {
    /* 0x0 */ u16 m0;
    /* 0x2 */ s16 mArg;
};

static inline int ActionId(SCreature* c) {
    return c->mActionStates.Cur() ? c->mActionStates.Cur()->GetId() : 0;
}

// ---- batch 12, part 3 ----

f32 ReachDistance(CCreature* a, CCreature* b);

u8 TechniqueC14C(int technique); // alone 0xC14C (placeholder)

// ---- batch 12, part 4 ----

// The life state while alive (inline; its GetId is a weak copy at the end).
class AliveStateSCreatureAlive : public AliveStateSCreature {
public:
    virtual int GetId() { return 1; }
};

int ConditionKind(SCreature* c);            // alone 0x1D814 (Creature_2.cpp; placeholder)

int AddHp(SCreature* c, s16 amount);         // alone 0x1D910 (Creature_2.cpp; placeholder)

void EntryTrack(int entry, Vec2* pos);       // alone 0x101FF0 (SZone.cpp; placeholder)

extern const u32 gTechniqueMasks[];

extern "C" char* strcat(char* dst, const char* src);

static char sSpellText[0x44];

// ---- batch 12, part 5 ----

class StateSCreatureShowGift : public ActionStateSCreature {
public:
    StateSCreatureShowGift(int kind, int amount);
    u8 Give(SCreature* giver, SCreature* receiver);
    u8 unk4[0x1C - 0x4];
};

// What an experience change reports (placeholder).
struct ExpInfo {
    int mKind;
    int mText;
};

inline SMonster* AsMonsterC(SCreature* c) {
    return (c->mType & 0x20) ? (SMonster*)c : 0;
}

inline SCreature* AsPlayerC(SCreature* c) {
    return (c->mType & 0x10) ? c : 0;
}

void MonsterStop(SMonster* m, int a);     // alone 0xC705C (SMonster.cpp; placeholder)

void PlayerStop(SCreature* p, int a);     // alone 0xB37A4 (SPlayer.cpp; placeholder)

// A flag byte as bits (placeholder).
struct Flags8 {
    u8 b80 : 1;
    u8 b40 : 1;
    u8 b20 : 1;
    u8 b10 : 1;
    u8 b08 : 1;
    u8 b04 : 1;
    u8 b02 : 1;
    u8 b01 : 1;
};

static inline int MinInt(int a, int b) {
    return a < b ? a : b;
}

extern "C" double floor(double);

extern "C" double ceil(double);

static inline f32 FloorF(f32 x) {
    return floor(x);
}

static inline f32 CeilF(f32 x) {
    return ceil(x);
}

static inline int RoundF(f32 x) {
    return x >= 0.0f ? FloorF(0.5f + x) : CeilF(x - 0.5f);
}

static inline f32 ToF(s16 v) {
    return v;
}

static inline s16 ToS(s16 v) {
    return v;
}

static inline f32 StatRate(s16 cur, s16 max) {
    return (f32)cur / (f32)max;
}

static inline f32 StatRate2(s16 max, s16 cur) {
    f32 m = max;
    return (f32)cur / m;
}

// Same team byte (+0x4C, not -1/-2; Creature_2.cpp, alone 0x1D6DC).
#ifdef MODULE_SERVER

#define SameTeam fn_4_E3A70

#else

#define SameTeam fn_2_1D6DC

#endif

extern "C" u8 SameTeam(SCreature* a, SCreature* b);

extern s8 gWorldFlagA;

// ---- batch 12, part 6 ----

void StateHit(SCreature* c, SCreature* by, s16 motion, s16* time); // alone 0xE9B64 (placeholder)

u8 CanWalkTo(SCreature* c, SZone* zone, Vec2* to, int a);          // alone 0x200B4 (Creature_2.cpp; placeholder)

u8 WalkTo(SCreature* c, int a, Vec2* from, Vec2* to, int b);       // alone 0x1FC54 (Creature_2.cpp; placeholder)


extern int lbl_804D6DA4; // online (main.dol)

void GiftPrepare(SCreature* owner); // alone 0xF526C (placeholder)

// The kind and argument of an action (ActionKey+0x4; placeholder).
struct ActionKind {
    int mKind;
    int mArg;
};

SMonster* CreatureCallC7BAC(CCreature* creature); // the creature as a monster (placeholder)

int BrainKind(void* brain);           // alone 0xC7B7C (placeholder)

int ScriptValueIsTrue(ScriptValue* v); // ScriptValue1204A8.cpp

#ifdef MODULE_SERVER


#endif


// ---- batch 12, part 7 ----

extern "C" void fn_800088D0(Vec2* pos, const f32* angle, f32 distance); // move along an angle (main.dol)

u8 IsBlockedAt(SCreature* c, Vec2* pos);                      // alone 0x1EB54 (Creature_2.cpp; placeholder)

#ifdef MODULE_SERVER
#define LevelForExp fn_4_E4448
#else
#define LevelForExp fn_2_1E0E4
#endif
extern "C" u8 LevelForExp(SCreature* c, u8 level, int oldExp, int newExp); // Creature_2.cpp (placeholder)

void MonsterUnveil(SMonster* m, s16 time);                      // alone 0xC7AE8 (SMonster.cpp; placeholder)

#ifndef MODULE_SERVER

#endif

// Free functions defined below.
void CreatureStopMove(SCreature* creature);

void GiftStop(SCreature* owner);

SItem* PlayerEquipped(SAccountPlayer* player, int i);

void CreatureEventBegin(SCreature* creature, int a);

void NoWarpDone(SCreature* creature);

void SlideMoved(SCreature* creature);

f32 SlideStep(SCreature* creature, f32 distance);

StateSCreatureEvent* CreatureEvent(SCreature* creature);

u8 SameSideCb(SCreature* a, SCreature* b);

int OtherSideCb(SCreature* a, SCreature* b);

u8 FriendCb(SCreature* a, SCreature* b);

void EndTechnique(SCreature* creature);

int AgilityDelay(SCreature* creature);

u8 CreatureCallB0504(CCreature* c, int i, void* p);

int CreatureEventId(SCreature* creature);

char* SpellSlot(SCreature* creature, int id);

int DrainPlayers(SCreature* creature, u8 drain, u8 quiet);

void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to);

void CreatureEventEnd(SCreature* creature);

// The move buffer not in use.
static inline u8* FreeMoveBuf(SCreature* c) {
    u8* a = c->mMoveBufA;
    if ((u8*)c->mMove != a) {
        return a;
    }
    return c->mMoveBufB;
}

// ---- batch 14 ----

void SetFocus(SCreature* creature, u8 on); // alone 0x208F4 (Creature_2.cpp; placeholder)

// Free functions defined below.
int DrainPlayers(SCreature* creature, u8 drain, u8 quiet);

void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to);

void GiftStop(SCreature* owner);

SItem* PlayerEquipped(SAccountPlayer* player, int i);

char* SpellSlot(SCreature* creature, int id);

void EndTechnique(SCreature* creature);

void CreatureEventBegin(SCreature* creature, int a);

void NoWarpDone(SCreature* creature);

void SlideMoved(SCreature* creature);

f32 SlideStep(SCreature* creature, f32 distance);

void CreatureStopMove(SCreature* creature);

void CreatureEventEnd(SCreature* creature);

int AgilityDelay(SCreature* creature);

u8 CreatureCallB0504(CCreature* c, int i, void* p);

StateSCreatureEvent* CreatureEvent(SCreature* creature);

int CreatureEventId(SCreature* creature);

u8 SameSideCb(SCreature* a, SCreature* b);

int OtherSideCb(SCreature* a, SCreature* b);

u8 FriendCb(SCreature* a, SCreature* b);

// Texts for the creature's clients (messages 0x1A7, 0x1AA, 0x1B0; placeholder
// names).
extern "C" u32 strlen(const char* s);

// Free functions defined below.
int DrainPlayers(SCreature* creature, u8 drain, u8 quiet);

void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to);

void GiftStop(SCreature* owner);

SItem* PlayerEquipped(SAccountPlayer* player, int i);

char* SpellSlot(SCreature* creature, int id);

void EndTechnique(SCreature* creature);

void CreatureEventBegin(SCreature* creature, int a);

void NoWarpDone(SCreature* creature);

void SlideMoved(SCreature* creature);

f32 SlideStep(SCreature* creature, f32 distance);

void CreatureStopMove(SCreature* creature);

void CreatureEventEnd(SCreature* creature);

int AgilityDelay(SCreature* creature);

u8 CreatureCallB0504(CCreature* c, int i, void* p);

StateSCreatureEvent* CreatureEvent(SCreature* creature);

int CreatureEventId(SCreature* creature);

u8 SameSideCb(SCreature* a, SCreature* b);

int OtherSideCb(SCreature* a, SCreature* b);

u8 FriendCb(SCreature* a, SCreature* b);

// Free functions defined below.
int DrainPlayers(SCreature* creature, u8 drain, u8 quiet);

void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to);

void GiftStop(SCreature* owner);

SItem* PlayerEquipped(SAccountPlayer* player, int i);

char* SpellSlot(SCreature* creature, int id);

void EndTechnique(SCreature* creature);

void CreatureEventBegin(SCreature* creature, int a);

void NoWarpDone(SCreature* creature);

void SlideMoved(SCreature* creature);

f32 SlideStep(SCreature* creature, f32 distance);

void CreatureStopMove(SCreature* creature);

void CreatureEventEnd(SCreature* creature);

int AgilityDelay(SCreature* creature);

u8 CreatureCallB0504(CCreature* c, int i, void* p);

StateSCreatureEvent* CreatureEvent(SCreature* creature);

int CreatureEventId(SCreature* creature);

u8 SameSideCb(SCreature* a, SCreature* b);

int OtherSideCb(SCreature* a, SCreature* b);

u8 FriendCb(SCreature* a, SCreature* b);

// Starts a talk script with a text (in the current event, or a new one;
// placeholder names).
struct ScriptManager;

extern ScriptManager* gScriptManager;

// Free functions defined below.
int DrainPlayers(SCreature* creature, u8 drain, u8 quiet);

void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to);

void GiftStop(SCreature* owner);

SItem* PlayerEquipped(SAccountPlayer* player, int i);

char* SpellSlot(SCreature* creature, int id);

void EndTechnique(SCreature* creature);

void CreatureEventBegin(SCreature* creature, int a);

void NoWarpDone(SCreature* creature);

void SlideMoved(SCreature* creature);

f32 SlideStep(SCreature* creature, f32 distance);

void CreatureStopMove(SCreature* creature);

void CreatureEventEnd(SCreature* creature);

int AgilityDelay(SCreature* creature);

u8 CreatureCallB0504(CCreature* c, int i, void* p);

StateSCreatureEvent* CreatureEvent(SCreature* creature);

int CreatureEventId(SCreature* creature);

u8 SameSideCb(SCreature* a, SCreature* b);

int OtherSideCb(SCreature* a, SCreature* b);

u8 FriendCb(SCreature* a, SCreature* b);

// Hears a word of another creature: onListenWord(speaker, word) or
// onListenWordInvisible (placeholder names).
void* ScriptWordNew(void* instances, int word); // alone 0x11EF74 (AmeInstance_2.cpp; placeholder)

void ScriptCall11E7A0(void* p, ScriptManager* mgr);

#ifdef MODULE_SERVER

#define ZONE_INSTANCES 0x22748

#else

#define ZONE_INSTANCES 0x22708

#endif

// Two script arguments, nil at first.
struct ScriptArgs2 {
    ScriptArgs2() {
        r0 = -1;
        r1 = -1;
    }
    ScriptValue* V() { return (ScriptValue*)this; }
    int r0;
    int r1;
};

// Free functions defined below.
int DrainPlayers(SCreature* creature, u8 drain, u8 quiet);
void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to);
void GiftStop(SCreature* owner);
SItem* PlayerEquipped(SAccountPlayer* player, int i);
char* SpellSlot(SCreature* creature, int id);
void EndTechnique(SCreature* creature);
void CreatureEventBegin(SCreature* creature, int a);
void NoWarpDone(SCreature* creature);
void SlideMoved(SCreature* creature);
f32 SlideStep(SCreature* creature, f32 distance);
void CreatureStopMove(SCreature* creature);
void CreatureEventEnd(SCreature* creature);
int AgilityDelay(SCreature* creature);
u8 CreatureCallB0504(CCreature* c, int i, void* p);
StateSCreatureEvent* CreatureEvent(SCreature* creature);
int CreatureEventId(SCreature* creature);
u8 SameSideCb(SCreature* a, SCreature* b);
int OtherSideCb(SCreature* a, SCreature* b);
u8 FriendCb(SCreature* a, SCreature* b);

SCreature::SCreature(int type, int a) : Creature(type, a), mParams(this), mEventLink(this) {
    mId = fn_800197F8(&gNetObjects, this);
    mActionPending = 0;
    mZone = 0;
    mActing = 0;
    m165 = 0;
    m169 = 0;
    m168 = 1;
    m16A = 0;
    mState40 = 0;
    mMarkTime = 0;
    m15C = 0;
    m15E = 0;
    mNoWarp = 0;
    m45A = 0;
    mNoWarpDone = 0;
    m161 = -1;
    m162 = 0;
    m114 = -1;
    mPhenomenonBy = 0;
    mPhenomenon = 0;
    ClearB101C();
    ClearB1058();
    mMoveOwner = this;
    mMove = 0;
    ChangeMove(new (this) MoveAlgorithmNull(this));
    for (u8 i = 0; i < 2; i++) {
        m158[i] = 0xFFFF;
    }
    InitActionStates();
    InitAliveStates();
    void* cls = FindScriptClass(&gScriptClasses, "Creature");
    ScriptInit(ScriptSelf(), cls, this);
    m24 = 0;
    m160 = 0x3F;
    for (int j = 0; j < 7; j++) {
        m3FC[j] = 0;
    }
    mMemos.m30 = m418;
    mMemos.m2C = 4;
    ResetTrail();
    ClearZoneJump();
    ClearM474();
    ClearM478();
}

SCreature::~SCreature() {
    FreeActionStates();
    FreeAliveStates();
    if (mZone) {
        mZone->RemoveCreature(this);
    }
    ScriptCall11E770((ScriptObject*)&mScriptObj);
    SetMove(0);
}

void* SCreature::operator new(u32 size) {
    return gNetObjects.AllocFrom(size, CREATURE_POOL_FIRST);
}

void SCreature::operator delete(void* p) {
    CellArray* pool = &gNetObjects;
    pool->Free(pool->IndexOf(p));
}

void SCreature::EndHpZero() {
    if (mType == 0x8011 || mType == 0x8014) {
        HANG();
    }
    mFlags48 |= 8;
}

void SCreature::V98() {
    if (ActionId(this) != 2) {
        V144(0, 1);
    }
    mFlags48 |= 8;
    V148();
}

void SCreature::Tick() {
    UpdateB062C();
    if (mMarkTime > 0) {
        mMarkTime -= mZone->mFrames;
    }
    if (mFlags48 == 0 && ActionId(this) != 2) {
        mParams.Update();
    }
    mEventLink.Update();
    if (m165) {
        TickPower();
    }
    mMemos.Tick(this);
    TickB08A8();
    TickB0B14();
}

void EventSCreature::V0C() {
}

void SCreature::TickTimers() {
    if (m114 != -1) {
        EntryTrack(m114, &mPos);
    }
    if (mNoWarp > 0) {
        if (mZone) {
            mNoWarp -= mZone->mFrames;
            if (mNoWarp <= 0) {
                CreatureEventBegin(this, 1);
            }
        } else {
            CreatureEventBegin(this, 0);
        }
    }
    if (m45A > 0 && mZone) {
        m45A -= mZone->mFrames;
    }
}

void SCreature::SetHp(s16 hp) {
    Base()->CCreature::SetHp(hp);
    if ((ConditionKind(this) == 1 || ConditionKind(this) == 2) && mHp > 0) {
        SetSlot(1, 0);
    } else {
        ClearSlot(1);
    }
    UpdateB0A80(0);
}

void SCreature::SetPowerTo(int power) {
    Base()->SetPower(power);
}

void SCreature::GainPower(s16 amount) {
    if (amount < 0) {
        HANG();
    }
    if (amount > 999) {
        HANG();
    }
    SetPowerTo((s16)(mPower + amount));
}

void SCreature::LosePower(s16 amount) {
    if (amount < 0) {
        HANG();
    }
    if (amount > 999) {
        HANG();
    }
    SetPowerTo((s16)(mPower - amount));
}

int SCreature::Heal(s16 amount, SCreature* by, s16 power) {
    if (mHp <= 0) {
        if (AliveStateId() == 2 && ((AliveStateSCreatureHPZero*)mAliveStates.Cur())->mPhase == 1) {
            SetAliveState(new (this) AliveStateSCreatureAlive());
        } else {
            return 0;
        }
    }
    return AddHp(this, amount);
}

#ifdef MODULE_SERVER
// AliveStateSCreature's key function: defining it here emits its vtable
// (alone's copy was folded into StateClientLogin's identical IsBusy).
int AliveStateSCreature::GetId() {
    return 0;
}
#endif

int SCreature::RestoreHp(SCreature* by, s16 power) {
    if (mHp <= 0) {
        if (AliveStateId() == 2 && ((AliveStateSCreatureHPZero*)mAliveStates.Cur())->mPhase == 1) {
            SetAliveState(new (this) AliveStateSCreatureAlive());
        } else {
            return 0;
        }
    }
    return AddHp(this, Base()->GetMaxHp() - mHp);
}

f32 SCreature::GetResistRate(int kind) {
    f32 rate = GetKindRate(unk2, kind) / 100.0f;
    if (V48()) {
        rate *= ItemBonusRateProduct(V48(), kind);
    }
    if (kind == 11 && ((mResistFlags & 0x40) || (mResistFlags & 0x40000))) {
        rate *= 0.3f;
    }
    if ((int)unk2 == 0x68 && (mFlags23 & 0x40)) {
        rate = 0.0f;
    }
    return rate;
}

void* SCreature::StartScript(void* self, const char* name, int argc, ScriptValue* args) {
#ifdef MODULE_SERVER
    void* thread = ScriptCreate((u8*)mZone + 0x23FA4, (const char*)self, (char*)name, argc, args);
#else
    void* thread = ScriptCreate((u8*)mZone + 0x23F64, (const char*)self, (char*)name, argc, args);
#endif
    if (thread) {
        V144(thread, 10);
    }
    return thread;
}

void* SCreature::StartScriptWith(SCreature* other, const char* name, int argc, ScriptValue* args) {
    void* thread = StartOwnScript(name, argc, args);
    if (!thread) {
        return 0;
    }
    if (!V144(thread, 10)) {
        HANG();
    }
    if (this != other && !other->V144(thread, 10)) {
        HANG();
    }
    return thread;
}

void* SCreature::StartEventScript(SCreature* other, const char* name, int argc, ScriptValue* args) {
    if (CreatureEventId(this) >= 10) {
        return 0;
    }
    if (CreatureEventId(other) >= 10) {
        return 0;
    }
    void* thread = StartOwnScript(name, argc, args);
    if (!thread) {
        return 0;
    }
    BindEvent(thread, other);
    return thread;
}

SCreature* SCreature::GetLinked(int a) const {
    if (!mZone) {
        HANG();
    }
    return mZone->Find(((SCreature*)this)->LinkId(a));
}

int SCreature::GetGroup(SCreature** out) {
    int n = 0;
    SCreature* c = ResolveFirst(this);
    while (c) {
        out[n] = c;
        c = c->GetLinked(1);
        n++;
    }
    return n;
}

SCreature* SCreature::LinkedAt(int a) {
    return (SCreature*)fn_8001983C(&gNetObjects, LinkId(a));
}

SCreature* SCreature::LinkRoot() {
    SCreature* c = this;
    SCreature* next;
    while ((next = c->LinkedAt(0)) != 0) {
        c = next;
    }
    return c;
}

#pragma push
#pragma optimize_for_size off
void SCreature::ConnectHands(SCreature* other, f32 a, int b, int c) {
    if (V78()) {
        HANG();
    }
    if (other->V74()) {
        HANG();
    }
    if (mType & 0x80) {
        HANG();
    }
    if (other->mType & 0x10) {
        SPlayer* p = ToPlayer(other);
        if (p->V70()) {
            SPlayer* first = ToPlayer(ResolveFirst(this));
            SCreatureList watchers = p->GetWatchers(2);
            for (int i = 0; i < watchers.mCount; i++) {
                CreatureCallC7BAC(watchers[i]->Base())->SwitchTarget(p, first);
            }
        }
    }
    f32 turn = NormalizeAngle(2.3561945f);
    Angle between;
    AngleBetween(&between.value, Base(), other->Base());
    f32 facing = NormalizeAngle(between.value - turn);
    if (!(mFlags23 & 0x10)) {
        mFacing = facing;
    }
    if (!(other->mFlags23 & 0x10)) {
        other->mFacing = facing;
    }
    SetLink(1, other->mId);
    other->SetLink(0, mId);
    VB0(1, other);
    other->VB0(0, this);
    if (!(u8)b) {
        mZone->Touch();
        Angle otherFacing = *(Angle*)&other->mFacing;
        Angle myFacing = *(Angle*)&mFacing;
        f32 ox = other->mPos.x;
        f32 oy = other->mPos.y;
        u16 oid = other->mId;
        f32 x = mPos.x;
        f32 y = mPos.y;
        u16 id = mId;
        if (BeginHostMsg(0x1D6)) {
            HostWriteU16(id);
            HostWriteFloat(myFacing.value);
            HostWriteFloat(x);
            HostWriteFloat(y);
            HostWriteU16(oid);
            HostWriteFloat(otherFacing.value);
            HostWriteFloat(ox);
            HostWriteFloat(oy);
            HostWriteS8(a);
            EndHostMsg();
        }
        if (mType & 0x10) {
            PlayerStop(ToPlayer(this), 0);
        }
        if (other->mType & 0x10) {
            PlayerStop(ToPlayer(other), 0);
        }
        SpreadRank(c);
        TellLeader(1);
    }
}
#pragma pop

void SCreature::VB0(int side, SCreature* other) {
}

// NONMATCHING (97.3%): the original passes a and b on to Leave (u8
// parameters) without a clrlwi, so they are probably u8 here too. Halt(u8, u8)
// gives 98.5% in both modules and drops nothing, but needs the header, the
// symbol (Halt__9SCreatureFUcUc) and ScriptBuiltinCallees.h renamed.
void SCreature::Halt(int a, int b) {
    SCreature* c = this;
    u8 linked = 0;
    if (c->V74() || c->V78()) {
        linked = 1;
    }
    if (linked) {
        s8 n = 0;
        SCreature* chain[ZONE_SLOTS];
        SCreature* first = ResolveFirst(c);
        SCreature* m = first;
        while (m) {
            chain[n] = m;
            m = m->GetLinked(1);
            n++;
        }
        SCreature* next = c->GetLinked(1);
        c->Leave(a, 1, b);
        while (next) {
            c = next;
            next = c->GetLinked(1);
            u8 out = 0;
            if (c->V150()) {
                if (c->mActive49 && !c->V74()) {
                    out = 1;
                }
            } else {
                SCreature* player = (c->mType & 0x10) ? c : 0;
                SCreature* owner;
                if (player && (owner = *(SCreature**)((u8*)player + 0x500)) != 0) {
                    SCreature* p = player->GetLinked(0);
                    while (p) {
                        if (p == owner) {
                            break;
                        }
                        p = p->GetLinked(0);
                    }
                    if (!p) {
                        out = 1;
                    }
                } else if (!ResolveFirst(c)->V150()) {
                    out = 1;
                }
            }
            if (out) {
                c->Leave(1, 1, b);
            }
        }
        s8 count = n;
        for (s8 i = 0; i < count; i++) {
            SCreature* m = chain[i];
            if (m == first || !m->V74()) {
                m->SpreadRank(1);
                m->TellLeader(1);
            }
        }
    }
}

// A facing in a stack array (its empty constructor is CCreature.cpp's in
// alone).
static inline u16 IdOf(SCreature* c) {
    return c->mId;
}

struct AngleSlot {
    AngleSlot() {}
    f32 value;
};

static inline void SendFacings(u32 k, AngleSlot* f) {
    while (k--) {
        HostWriteFloat(f->value);
        f++;
    }
}

// The leave message (0x1D7).
static inline void SendLeave(u16 id, Angle facing, u8 sides, u8 cause) {
    if (BeginHostMsg(0x1D7)) {
        HostWriteU16(id);
        HostWriteFloat(facing.value);
        HostWriteU8(sides);
        HostWriteU8(cause);
        EndHostMsg();
    }
}

u8 SCreature::Leave(u8 both, u8 send, u8 cause) {
    static const u8 kFront = 1;
    static const u8 kBack = 2;
    u8 sides = 0;
    SCreature* other = GetLinked(0);
    if (other) {
        sides |= kFront;
        if (other->LinkId(1) != IdOf(this)) {
            HANG();
        }
        SetLink(0, 0xFFFF);
        other->SetLink(1, 0xFFFF);
    }
    other = GetLinked(1);
    if ((both || !sides) && other) {
        sides |= kBack;
        if (other->LinkId(0) != IdOf(this)) {
            HANG();
        }
        SetLink(1, 0xFFFF);
        other->SetLink(0, 0xFFFF);
    }
    if (sides && send) {
        mZone->Touch();
        SendLeave(mId, *(Angle*)&mFacing, sides, cause);
    }
    return sides;
}

void SCreature::StopSpell(u8 cause) {
    u8 linked = 0;
    if (V74() || V78()) {
        linked = 1;
    }
    if (linked) {
        if (V74()) {
            HANG();
        }
        SCreature* c = this;
        int n = 0;
        AngleSlot facing[ZONE_SLOTS];
        SCreature* chain[ZONE_SLOTS];
        while (c) {
            SCreature* next = c->GetLinked(1);
            if (next) {
                if (next->LinkId(0) != IdOf(c)) {
                    HANG();
                }
                c->SetLink(1, 0xFFFF);
                next->SetLink(0, 0xFFFF);
            }
            facing[n].value = c->mFacing;
            chain[n] = c;
            n++;
            c = next;
        }
        mZone->Touch();
        u16 id = mId;
        if (BeginHostMsg(0x1D8)) {
            HostWriteU16(id);
            HostWriteU8(cause);
            HostWriteSize(n);
            SendFacings(n, facing);
            EndHostMsg();
        }
        for (int i = 0; i < n; i++) {
            chain[i]->SpreadRank(1);
            chain[i]->TellLeader(1);
        }
    }
}

u8 SCreature::IsNear(u16 id) {
    if (!mZone) {
        HANG();
    }
    SCreature* other = mZone->FindCreature(id);
    if (other) {
        return IsNearCreature(this, other);
    }
    return 0;
}

int SCreature::CountChain() {
    int n = 0;
    SCreature* c = ResolveRoot(this);
    while (c) {
        c = c->GetLinked(1);
        n++;
    }
    return n;
}

s8 SCreature::CountActiveChain() {
    s8 n = 0;
    for (SCreature* c = ResolveRoot(this); c; c = c->GetLinked(1)) {
        if (c->mActive49 == 0 && !(c->mType & 0x80)) {
            n++;
        }
    }
    if (n > 1) {
        return n;
    }
    return 1;
}

int DrainPlayers(SCreature* creature, u8 drain, u8 quiet) {
    ExpInfo info = {2, 0x33};
    if (!quiet) {
        info.mText = 0x55;
    }
    int n = 0;
    for (SCreature* c = ResolveFirst(creature); c; c = c->GetLinked(1)) {
        if ((c->mType == 0x8011 || c->mType == 0x8014) && c->mHp > 0) {
            if (drain) {
                // (the original tests quiet here; both limits are the same)
                int max = quiet ? 16000 : 16000;
                int amount = max;
                if (c->mExp < max) {
                    amount = c->mExp;
                }
                c->AddExpInfo(-amount, &info);
            }
            n++;
        }
    }
    return n;
}

f32 GetDirAngle(s8 dir); // (main.dol)
extern "C" f32 fn_8000874C(void* a, f32* b);
int FindFreePos(CCreature* c, Vec2* out, int a, int b, Vec2* pos, f32* facing, int c2, int d, f32 radius, f32 step, u16 e);


// Whether hands joining may move it (placeholder).
static inline bool CanBeMoved(SCreature* c) {
    bool ok = !c->CanGuard();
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
    return ok;
}

u8 SCreature::FindHandsPos(Vec2* mine, Vec2* theirs, SCreature* other, int side) {
    static const int kDirs[4] = {0, 4, 8, 12};
    f32 bx;
    f32 by;
    Angle dir;
    Angle a;
    Angle between;
    Angle back;
    Angle back2;
    int mode = 0;
    if ((u8)side) {
        mode = 3;
    }
    f32 reach = ReachDistance(Base(), other->Base());
    if (!(other->mFlags23 & 8)) {
        if (reach > 0.5f) {
            u8 found = 0;
            f32 radius = 0.5f + (Base()->mRadius + other->Base()->mRadius);
            AngleBetween(&between.value, Base(), other->Base());
            dir.value = between.value;
            if (V74()) {
                AngleBetween(&back.value, Base(), GetLinked(0)->Base());
                dir.value = NormalizeAngle(3.1415927f + back.value);
            }
            if (CanBeMoved(other)) {
                if (FindFreePos(other->Base(), theirs, 1, V84(), &mPos, &dir.value, 0x12, mode, radius, 10.0f, 0xFFFF)) {
                    found = 1;
                    mine->x = mPos.x;
                    mine->y = mPos.y;
                }
            }
            if (!found && CanBeMoved(this)) {
                back2.value = NormalizeAngle(3.1415927f + dir.value);
                if (FindFreePos(Base(), mine, 1, other->V84(), &other->mPos, &back2.value, 0x12, mode, radius, 10.0f, 0xFFFF)) {
                    found = 1;
                    theirs->x = other->mPos.x;
                    theirs->y = other->mPos.y;
                }
            }
            return found;
        }
        mine->x = mPos.x;
        mine->y = mPos.y;
        theirs->x = other->mPos.x;
        theirs->y = other->mPos.y;
        return 1;
    }
    f32 best = -1.0f;
    CameraField* field = ((Camera*)mZone)->GetField();
    f32 dist = 0.05f + (4.0f + Base()->mRadius);
    for (u32 i = 0; i < 4; i++) {
        a.value = GetDirAngle(kDirs[i]);
        Vec2 p;
        p.x = other->mPos.x;
        p.y = other->mPos.y;
        fn_800088D0(&p, &a.value, dist);
        if (CanWalkTo(this, mZone, &p, mode) && !field->IsBlocked(&mPos, &p)) {
            f32 d = fn_8000874C(&mPos, &p.x);
            if (best < 0.0f || best < d) {
                best = d;
                bx = p.x;
                by = p.y;
            }
        }
    }
    if (best < 0.0f) {
        return 0;
    }
    mine->x = bx;
    mine->y = by;
    theirs->x = other->mPos.x;
    theirs->y = other->mPos.y;
    return 1;
}

// The 0x1DB message: the creature's m3E value and flag.
static inline void SendM3E(SCreature* c) {
#ifdef MODULE_SERVER
    u16 id = c->mId;
    s8 bit = c->unk21 & 1;
    u16 v = c->m3EU;
#else
    s8 bit = c->unk21 & 1;
    u16 v = c->m3EU;
    u16 id = c->mId;
#endif
    if (BeginHostMsg(0x1DB)) {
        HostWriteU16(id);
        HostWriteU16(v);
        HostWriteS8(bit);
        EndHostMsg();
    }
}

void SCreature::SetM3E(u16 value, u8 flag) {
    if (!(mType & 0x40) && !(mType & 0x80)) {
        HANG();
    }
    m3EU = value;
    if (flag) {
        unk21 |= 1;
    } else {
        *(s8*)&unk21 &= ~1;
    }
    mZone->Touch();
    SendM3E(this);
}

void SCreature::TellLeader(int a) {
    SCreature* c = ResolveFirst(this);
    SCreature* player = (c->mType & 0x10) ? c : 0;
    if (player) {
        TellPlayer(player, a);
    }
}

// Gives the players of the chain their rank (the leader the highest; a
// player that is out ranks 0) and tells the clients (placeholder).
// NONMATCHING: the alone and server copies answer local changes in opposite
// directions (dropping the `first` local: server 94->97%, alone 96->95%), so
// the two were probably built from slightly different source.
void SCreature::SpreadRank(int cause) {
    SCreature* first = ResolveFirst(this);
    int last = CountActiveChain() - 1;
    SCreature* c = first;
    s8 arg = cause;
    for (; c; c = c->GetLinked(1)) {
        if (c->mType & 0x10) {
            int old = c->mSkill20;
            s8 rank = last;
            if (c->mActive49) {
                rank = 0;
            }
            if (old != rank) {
                c->SetRank(rank);
                s16 hp;
                s16 power;
                RescaleStats(&hp, &power, c, old, rank);
                c->SetHp(hp);
                c->Base()->SetPower(power);
                c->mZone->Touch();
                s8 r = c->mSkill20;
                s16 p = c->mPower;
                s16 h = c->mHp;
                u16 id = c->mId;
                if (BeginHostMsg(0x1DC)) {
                    HostWriteU16(id);
                    HostWriteS8(r);
                    HostWriteS16(h);
                    HostWriteS16(p);
                    HostWriteS8(arg);
                    EndHostMsg();
                }
            }
        }
    }
}

// NONMATCHING (96.8%): the original has no clrlwi after `mLeader != 0`.
// Returning bool removes it but every caller (CCreature, FriendCb,
// PhenomenonTransform) then drops, so the virtual is u8; a bool inline on
// SPlayer did not help.
u8 SCreature::IsFriendOf(Creature* other_) {
    SCreature* other = (SCreature*)other_;
    if (other_ == this) {
        return 1;
    }
    if (mType & 0x10) {
        SFellow* fellow = FellowOf(other);
        if (fellow) {
            return fellow->mLeader != 0;
        }
        return (other->mType & 0x10) != 0;
    }
    if (mType & 0x20) {
        return (other->mType & 0x20) != 0;
    }
    return 0;
}

// The HP and power a creature keeps when its rank changes from `from` to
// `to`, in proportion to the maximums (placeholder).
// NONMATCHING (99.6%): the original passes the saved rank back to SetRank
// without the extsb ours adds; an s8 local drops the extsb at the load as
// well (91%), and s16/int/long, a cast at the call or dropping either pragma
// do not help.
#pragma push
#pragma optimization_level 2
#pragma push
#pragma opt_propagation off
void RescaleStats(s16* hp, s16* power, SCreature* c, s8 from, s8 to) {
    int rank = c->mSkill20;
    c->SetRank(from);
    int v = c->mHp;
    f32 hpRate = (s16)v / (f32)(s16)c->Base()->GetMaxHp();
    v = c->mPower;
    f32 powerRate = (s16)v / (f32)(s16)c->Base()->GetMaxPower();
    c->SetRank(to);
    v = RoundF(hpRate * (s16)c->Base()->GetMaxHp());
    v = MinInt(v, (s16)c->Base()->GetMaxHp());
    int newHp = 1;
    if (v > 1) {
        newHp = v;
    }
    if (c->mHp <= 0) {
        newHp = 0;
    }
    v = RoundF(powerRate * (s16)c->Base()->GetMaxPower());
    v = MinInt(v, (s16)c->Base()->GetMaxPower());
    v = v > 0 ? v : 0;
    c->SetRank(rank);
    *hp = newHp;
    *power = v;
}
#pragma pop
#pragma pop

#pragma push
#pragma optimization_level 1
void SCreature::SetFlag22x10(u8 on) {
    u32 old = (mFlags22 >> 4) & 1;
    if (on) {
        mFlags22 |= 0x10;
    } else {
        mFlags22 &= ~0x10;
    }
    if (on != old) {
        mZone->Touch();
        u16 id = mId;
        if (BeginHostMsg(0x196)) {
            HostWriteU16(id);
            HostWriteS8(on);
            EndHostMsg();
        }
    }
}
#pragma pop

#pragma push
#pragma optimization_level 1
void SCreature::SetFlag22x20(u8 on) {
    u32 old = (mFlags22 >> 4) & 1;
    if (on) {
        mFlags22 |= 0x20;
    } else {
        mFlags22 &= ~0x20;
    }
    if (on != old) {
        mZone->Touch();
        u16 id = mId;
        if (BeginHostMsg(0x197)) {
            HostWriteU16(id);
            HostWriteS8(on);
            EndHostMsg();
        }
    }
}
#pragma pop

bool SCreature::IsEnemyOf(SCreature* other) {
    u8* mine = (u8*)V4C();
    u8* theirs = (u8*)other->V4C();
    if (SameTeam(this, other)) {
        return 0;
    }
    if (theirs[0xB] == 0x10) {
        return 0;
    }
    if ((int)unk2 == 0x249 && gWorldFlagA) {
        return (other->mType & 0x10) != 0;
    }
    if (mType & 0x20) {
        if (theirs[0xB] == 0x11) {
            return 0;
        }
        return (other->mType & 0x10) != 0;
    }
    if (mType & 0x10) {
        if (other->mType & 0x20) {
            return mine[0xB] != 0x11;
        }
        return 0;
    }
    return 0;
}

u8 SCreature::HasQueuedAction() const {
    SZone* zone = mZone;
    if (zone == 0) {
        return 0;
    }
    return zone->Actions()->Has(mId);
}

void SCreature::EndTarget(u16 target) {
    if (!mZone) {
        HANG();
    }
    IdPair pair = {mId, target};
    mZone->Actions()->Remove(&pair);
}

void SCreature::EscapeFrom(SCreature* from) {
    SetAction(new (this) StateSCreatureEscape(this, AngleBetweenOf(from, this)));
}

void SCreature::Attack(u16 target) {
    SetAction(new (this) StateSCreatureAttack(this, target));
}

void SCreature::FollowFar(SCreature* target) {
    if (!target) {
        HANG();
    }
    SMonster* m = AsMonsterC(this);
    if (m) {
        MonsterStop(m, 0);
    }
    SetMove(new (this) MoveAlgorithmTowardCreature(this, target, 100000.0f, 0.5f));
}

void SCreature::FollowNear(SCreature* target) {
    if (!target) {
        HANG();
    }
    SMonster* m = AsMonsterC(this);
    if (m) {
        MonsterStop(m, 0);
    }
    SetMove(new (this) MoveAlgorithmTowardCreature(this, target, -1.0f, 18.0f));
}

u8 SCreature::AttackNearby() {
    SCreature* found[NEARBY_MAX];
    SCreature* c;
    CreatureIter it = AreaCreatures((Camera*)mZone);
    int n = 0;
    for (; it.mCur < it.mEnd; it.Next()) {
        c = (SCreature*)*it.mCur;
        if (c != this && c->CanGuard()) {
            ReachDistance(Base(), c->Base());
            if (ReachDistance(Base(), c->Base()) < 4.0f) {
                found[n++] = c;
            }
        }
    }
    if (n != 0) {
        int r = fn_8001A830(&lbl_801ACAA4, 0, n - 1);
        Attack(found[r]->mId);
        return 1;
    }
    return 0;
}

void SCreature::Guard() {
    SetAction(new (this) StateSCreatureGuardStart(this));
}

void SCreature::UseTechniqueById(int id, int a, int b) {
    if (id < 1 || id >= 0xFB) {
        HANG();
    }
    UseTechniqueAs(id, gTechniqueInfo[id].mClass, a, b);
}

// (StateSCreatureUseTechnique.cpp; only its constructor is needed here)
class StateSCreatureUseTechnique : public StateSCreatureDoAction {
public:
    StateSCreatureUseTechnique(SCreature* owner, int id, int kind, u16 target, int arg);
    virtual void Act(SCreature* owner);
    /* 0x1C */ u8 mTechnique[TECHNIQUE_BUF]; // 0x54 bytes in alone, 0x78 in server
};

// Uses a technique: the basic actions (0xF5-0xFA) directly, any other one
// through StateSCreatureUseTechnique. Self-targeted kinds aim at itself.
// NONMATCHING (99.0%): the original never truncates a to u16 (ours: a clrlwi
// at entry). A u16 parameter matches the entry but UseTechniqueById then
// truncates before the call, which its original does not.
void SCreature::UseTechniqueAs(int id, int kind, int a, int arg) {
    u16 target = a;
    if (kind == 2 || kind == 1) {
        target = mId;
    }
    switch (id) {
    case 0xF5:
        Attack(target);
        break;
    case 0xF6:
        EscapeFrom(mZone->Find(target));
        break;
    case 0xF7:
        Guard();
        break;
    case 0xF8:
        if (CanGuard()) {
            if (mParams.mSlots[2] == 3) {
                CanNotAct(1, target);
            } else if (mParams.mSlots[2] == 4) {
                CanNotAct(2, target);
            } else {
                CanNotAct(8, target);
            }
        } else if (V70() && (mType & 0x20)) {
            if (mParams.mSlots[2] == 3) {
                CanNotAct(1, target);
            } else {
                CanNotAct(8, target);
            }
        }
        break;
    case 0xF9:
        FollowFar(mZone->Find(target));
        break;
    case 0xFA:
        FollowNear(mZone->Find(target));
        break;
    default:
        SetAction(new (this) StateSCreatureUseTechnique(this, id, kind, target, arg));
        break;
    }
}

void SCreature::CanNotAct(int reason, u16 target) {
    SetAction(new (this) StateSCreatureCanNotAction(this, reason, target));
}

void GiftStop(SCreature* owner) {
    if (((SCondition*)owner->GetStatus())->mSlots[3] == 5) {
        s16 time;
        u8 buf[TECHNIQUE_BUF];
        CreateTechnique(0x43, 1, owner->mId, 0, buf, sizeof(buf));
        ((STechnique*)buf)->Execute(owner, &time);
    }
}

SItem* PlayerEquipped(SAccountPlayer* player, int i) {
    struct Triple* t = (struct Triple*)player->V108();
    if (t) {
        return (SItem*)TripleAt(t, i);
    }
    return 0;
}

void SCreature::ShowGift(int kind) {
    if (ActionId(this) == 2) {
        HANG();
    }
    if (ActionId(this) != 3) {
        SetAction(new (this) StateSCreatureShowGift(kind, 0));
    }
}

u8 SCreature::GiveGiftTo(SCreature* to) {
    if (ActionId(this) == 2) {
        StateSCreatureEvent* e = CreatureEvent(this);
        if (e && e->GiftObj() != 0xFFFF) {
            return e->GiveGift(to);
        }
    }
    if (ActionId(this) != 3) {
        return 0;
    }
    return ((StateSCreatureShowGift*)mActionStates.Cur())->Give(this, to) != 0;
}

void SCreature::EscapeIfFleeing() {
    if ((mActionStates.Cur() ? mActionStates.Cur()->GetId() : 0) == 3) {
        Escape();
    }
}

// Takes back a gift on offer (placeholder).
void SCreature::CloseGift() {
    if (ActionId(this) == 2) {
        if (CreatureEvent(this)->GiftObj() != 0xFFFF) {
            mZone->Touch();
            u16 id = mId;
            if (BeginHostMsg(0x1DE)) {
                HostWriteU16(id);
                HostWriteS8(0);
                EndHostMsg();
            }
        }
    } else if (ActionId(this) == 3) {
        Escape();
    }
}

// What a confused creature does instead of its action: 1 if it did
// something (placeholder).
u8 SCreature::ActConfused() {
    if (V4C()->IsActionLocked()) {
        int reason = 8;
        if (mParams.mSlots[2] == 4) {
            reason = 2;
        }
        SetAction(new (this) StateSCreatureCanNotAction(this, reason, 0xFFFF));
        return 1;
    }
    if (mParams.mSlots[1] == 1) {
        if (mParams.mSlots[2] != 3) {
            if (CanGuard()) {
                int r = fn_8001A938(&lbl_801ACAA4, 0, 100);
                if (r < 50) {
                    if (AttackNearby()) {
                        return 1;
                    }
                    SetAction(new (this) StateSCreatureCanNotAction(this, 6, 0xFFFF));
                    return 1;
                }
                if (r < 70) {
                    Guard();
                    return 1;
                }
                SetAction(new (this) StateSCreatureCanNotAction(this, 6, 0xFFFF));
                return 1;
            }
            if (AttackNearby()) {
                return 1;
            }
            SetAction(new (this) StateSCreatureCanNotAction(this, 6, 0xFFFF));
        } else {
            SetAction(new (this) StateSCreatureCanNotAction(this, 1, 0xFFFF));
            return 1;
        }
    }
    return 0;
}

void SCreature::StopGuard(u8 a) {
    unk4A = 0;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1B6)) {
        HostWriteU16(id);
        HostWriteU8(a);
        EndHostMsg();
    }
}

void SCreature::StopState40(u8 a) {
    mState40 = 0;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1BC)) {
        HostWriteU16(id);
        HostWriteU8(a);
        EndHostMsg();
    }
}

char* SpellSlot(SCreature* creature, int id) {
    u8 ok = 0;
    if (id >= 0xB0 && id <= 0xF0) {
        ok = 1;
    }
    if (!ok) {
        HANG();
    }
    u32 mask = gTechniqueMasks[id];
    strcpy(sSpellText, "\x81\xDB");
    strcat(sSpellText, creature->mParams.SealText((const char*)(mask)));
    return sSpellText;
}

void SCreature::Damage(SCreature* by, s16 amount, s16 power, u8* result, u8 show) {
    if (mHp > 0) {
        AddHp(this, -amount);
        OnDamaged(by, amount, power, result, show);
        if (mHp <= 0) {
            OnKilled(power);
        }
    }
}

void SCreature::Kill(SCreature* by, s16 power) {
    SCreature* p = AsPlayerC(this);
    if (p) {
        PlayerStop(p, 0);
    }
    SetHp(0);
    OnKilled(power);
}

// After a hit: a creature hit by a 0x66 weapon gives experience to its
// attacker's... (placeholder); invisibility ends, and a badly hurt creature
// may panic. result gets the flags, or the clients are told.
// Whether a hit of amount leaves less than half the HP (an inline: hp is read
// before GetMaxHp is called).
static inline bool HurtBadly(s16 hp, s16 amount, SCreature* c) {
    return hp + amount < 0.5f * c->Base()->GetMaxHp();
}

#pragma push
#pragma optimization_level 2
void SCreature::OnDamaged(SCreature* by, s16 amount, s16 power, u8* result, u8 show) {
    static const u8 kRevealed = 1;
    static const u8 kPanicked = 4;
    static const u8 kHurt = 2;
    if (GetStatus()->mState == 0x21 && by && mHp > 0 && GetWeapon() && *(u16*)((u8*)GetWeapon() + 4) == 0x66) {
        PhenomenonAddExp exp((f32)amount);
        exp.unk14 = 1;
        PhenomenonResult res;
        res.mFlags = 0;
        res.mDamageResult = 0;
        Receive(&exp, &res, 0);
        TechniqueMsg msg;
        msg.Add(&res);
        mZone->Touch();
        u8* data = msg.mWriter.Begin();
        u32 size = msg.mWriter.Size();
        u16 id = mId;
        if (BeginHostMsg(0x216)) {
            HostWriteU16(id);
            HostWriteSize(size);
            HostWriteData(data, size);
            EndHostMsg();
        }
    }
    if (m165) {
        EndActing(true);
    }
    u8 flags = 0;
    if (mParams.mSlots[3] == 5 && fn_8001A740(&lbl_801ACAA4, 100)) {
        mParams.Clear(5);
        flags |= kRevealed;
    }
    if (mParams.mSlots[0xC] != 0x21 && HurtBadly(mHp, amount, this) && fn_8001A740(&lbl_801ACAA4, 15)) {
        if (mParams.TryPanic()) {
            flags |= kPanicked;
        }
        flags |= kHurt;
    }
    if (result) {
        *result = flags;
    } else {
        mZone->Touch();
        u16 id = mId;
        if (BeginHostMsg(0x1CC)) {
            HostWriteU16(id);
            HostWriteU8(flags);
            EndHostMsg();
        }
    }
    m169 = 3;
}
#pragma pop

void SCreature::AttackTimes(s16* motion, s16* time) {
    int alt = Base()->UseAltSwing() ? 1 : 0;
    if (motion) {
        *motion = VariantA(alt, unk2);
    }
    if (time) {
        *time = VariantB(alt, unk2);
    }
}

PhenomenonDamage* SCreature::MakeAttack(s16 power, int a, int flags, int b) {
    PhenomenonDamage* p = new PhenomenonDamageNormal(1, (s16)Base()->GetAttack(b), power);
    p->SetCritical(CriticalChance(Base()));
    p->mDamageFlags = flags;
    p->mSource = this;
    return p;
}

void SCreature::OnAttacked(SCreature* by, s16 motion, s16* time, int damage) {
    *time = 0;
    if (Base()->Kind() == 0x71) {
        OnHitSpecial(by, motion, damage);
    }
    if ((int)mState40 != 0 && (int)mState40 != 1) {
        StateHit(this, by, motion, time);
    }
    if (((SCondition*)GetStatus())->mSlots[0xB] == 0x21) {
        SShield* shield = (SShield*)PlayerEquipped((SAccountPlayer*)this, 1);
        if (shield) {
            shield->OnGuard(this, by, motion, (int)time, damage);
        }
    }
}

void SCreature::OnKilled(s16 power) {
    SetAliveState(new (this) AliveStateSCreatureHPZero(power));
    if (ActionId(this) != 2) {
        SetAction(new (this) StateSCreatureNormal());
    }
}

void SCreature::OnHpZero() {
    mActive49 = 1;
    GiftPrepare(this);
    mParams.ClearAll();
    SpreadRank(0);
    TellLeader(0);
    ClearSlot(1);
    SetSlot(0, 0);
    if (m165) {
        EndActing(true);
    }
    mZone->PlayerAverage();
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1B2)) {
        HostWriteU16(id);
        EndHostMsg();
    }
    mZone->PlayerAverage();
    if (mFlags22 & 0x80) {
        AliveStateSCreatureHPZero* state =
            (AliveStateSCreatureHPZero*)AliveStateSCreature::Expect(&mAliveStates, 2);
        state->Reset();
        void* thread = StartOwnScript("onRetire", 0, 0);
        V144(thread, 10);
    }
}

// Slot 0xD0: marks it inactive (the subclasses add to it).
void SCreature::OnDying() {
    mActive49 = 0;
    unk4B[0] = 1;
}

void SCreature::Revive(int a, s16 power) {
    SetAliveState(new (this) AliveStateSCreatureRevive(a, power));
    ClearSlot(0);
}

void SCreature::ReviveFull() {
    OnRevive(3);
}

void SCreature::OnRevive(int how) {
    s16 power;
    s16 hp;
    u16 id;
    switch (how) {
    case 0:
    case 2:
        SetHp(Base()->GetMaxHp());
        break;
    case 1:
        if (lbl_804D6DA4 == 0) {
            SetHp(5);
        } else {
            SetHp(Base()->GetMaxHp());
            if (!Base()->IsUndead()) {
                Base()->SetPower(Base()->GetMaxPower());
            }
        }
        break;
    case 3:
        SetHp(5);
        break;
    }
    mActive49 = 0;
    int cause = 1;
    if (how == 3) {
        cause = 0;
    }
    SpreadRank(cause);
    TellLeader(cause);
    mParams.ClearAll();
    ClearSlot(0);
    SetAliveState(new (this) AliveStateSCreatureAlive());
    if (ActionId(this) == 1) {
        SAccountPlayer* player = AsAccountPlayer(this);
        if (player) {
            player->ShowGift();
        }
    }
    mZone->Touch();
    power = mPower;
    hp = mHp;
    id = mId;
    if (BeginHostMsg(0x1B3)) {
        HostWriteU16(id);
        HostWriteS16(hp);
        HostWriteS16(power);
        EndHostMsg();
    }
}

void SCreature::LeaveZone() {
    OnEscaped();
    EndHpZero();
}

// Applies a phenomenon to this creature (by: its source).
void SCreature::Receive(Phenomenon* p, PhenomenonResult* out, SCreature* by) {
    p->mTarget = this;
    p->mSource = by;
    if (GetStatus()->mState == 0x10 || GetStatus()->mState == 0x12) {
        if (p->GetId() != 0x31 && p->GetId() != 0x23) {
            GiftPrepare(this);
        }
    }
    if (mState40 != 1 || p->V14()) {
        p->Apply(out);
    } else {
        p->ApplyAgain(out);
    }
    if (p->GetId() != 0x14 && m165) {
        EndActing(true);
    }
}

void SCreature::ReceiveTechnique(SCreature* by, int technique, Phenomenon* p, PhenomenonResult* out) {
    p->mSource = by;
    p->mTarget = this;
    u8 deferred = 0;
    if (TechniqueC14C(technique) && mParams.mSlots[0xC] != 0x21) {
        mPhenomenonBy = by;
        mPhenomenonArg = technique;
        mPhenomenon = p->Clone();
        if (this != by) {
            deferred = 1;
        }
    }
    if (deferred) {
        p->ApplyQuiet(out);
    } else {
        Receive(p, out, by);
    }
}

void SCreature::EndPhenomenon() {
    if (mParams.mSlots[0xC] != 0x21) {
        SCreature* by = mPhenomenonBy;
        if (!by) {
            HANG();
        }
        if (this != by) {
            PhenomenonEnded(this, by, mPhenomenonArg, mPhenomenon);
        }
    }
    mPhenomenonBy = 0;
    mPhenomenonArg = 0;
    if (mPhenomenon) {
        delete mPhenomenon;
        mPhenomenon = 0;
    }
}

// A point 14 down to 6 units away in a direction that the creature can walk
// to.
void SCreature::OnHitSpecial(SCreature* by, s16 motion, int damage) {
    u32 size;
    u8* data;
    int amount;
    s16 power;
    power = motion + 0x17;
    Phenomenon* p = 0;
    amount = 1.8f * damage;
    switch (fn_8001A830(&lbl_801ACAA4, 0, 5)) {
    case 0:
        p = new PhenomenonDamageNormal(0, amount, power);
        break;
    case 1:
        p = new PhenomenonFire(0, amount, power);
        break;
    case 2:
        p = new PhenomenonWind(0, amount, power, 1, (u8)Base()->GetMind(), AttackInfo(0xF0, 3, 0x14A, 4, 0x1A4, 1));
        break;
    case 3:
        p = new PhenomenonLightning(0, amount, power, (u8)Base()->GetMind(), AttackInfo(0xF0, 3, 0x14A, 4, 0x1A4, 1));
        break;
    case 4:
        p = new PhenomenonCold(0, amount, power, (u8)Base()->GetMind(), AttackInfo(0xF0, 3, 0x14A, 4, 0x1A4, 1));
        break;
    case 5: {
        PhenomenonDamage* d = new PhenomenonDamageNormal(0, amount, power);
        p = d;
        d->SetCondition(0xB, AttackInfo(0x7FFF, 1), 0, 0x1E);
        break;
    }
    }
    if (p) {
        PhenomenonResult res;
        res.mFlags = 0;
        res.mDamageResult = 0;
        by->Receive(p, &res, 0);
        delete p;
        TechniqueMsg msg;
        msg.Add(&res);
        mZone->Touch();
        data = msg.mWriter.Begin();
        size = msg.mWriter.Size();
        u16 id = mId;
        if (BeginHostMsg(0x1B9)) {
            HostWriteU16(id);
            HostWriteS16(motion);
            HostWriteSize(size);
            HostWriteData(data, size);
            EndHostMsg();
        }
    }
}

u8 SCreature::FindEscapePos(Angle* dir, Vec2* out) {
    if (!CanEscape(dir)) {
        return 0;
    }
    u8 found = 0;
    for (f32 d = 14.0f; d >= 6.0f; d -= 2.0f) {
        Vec2 p;
        p.x = mPos.x;
        p.y = mPos.y;
        fn_800088D0(&p, &dir->value, d);
        if (VE0(&p)) {
            found = 1;
            out->x = p.x;
            out->y = p.y;
            break;
        }
    }
    return found;
}

u8 SCreature::VE0(Vec2* to) {
    if (((Camera*)mZone)->GetField()->IsBlocked(&mPos, to)) {
        return 0;
    }
    if (CanWalkTo(this, mZone, to, 0)) {
        return WalkTo(this, V84(), &mPos, to, 2);
    }
    return 0;
}

int SCreature::Watch(SCreature* target) {
    if (GetStatus()->mState == 0x10 || GetStatus()->mState == 0x12) {
        GiftPrepare(this);
    }
    ScriptValue arg = ScriptValue::Make(ScriptRawOf(target->ScriptSelf()));
    SMonster* monster = AsMonster(this);
    if (monster && BrainKind(monster) == 9 && ((SCondition*)target->GetStatus())->mSlots[3] == 5) {
        StartOwnScript("onFindInvisibleEnemy", 1, &arg);
        return 1;
    }
    ScriptValue r = CallMethod("onFindEnemy", 1, (int)&arg);
    if ((u32)r.mRaw == 0xFFFFFFFB) {
        return 1;
    }
    return ScriptValueIsTrue(&r);
}

ZoneJump* SCreature::GetZoneJump() {
    return &mZoneJump;
}

void EndTechnique(SCreature* creature) {
    if (creature->mZoneJump.mId != 0xFFFF) {
        int map;
        int a;
        int kind;
        u16 entry;
        SCreature* target = creature->mZone->Find(creature->mZoneJump.mId);
        entry = creature->mZoneJump.mEntry;
        kind = creature->mZoneJump.mKind;
        a = creature->mZoneJump.m8;
        map = creature->mZoneJump.mMap;
        SAccountPlayer* player = ToAccountPlayer(target);
        player->WarpHere(map, a, kind, entry, 0.5f);
        creature->ClearZoneJump();
    }
}

int SCreature::ReportFailure(PhenomenonResult* result) {
    switch (result->mSuccess) {
    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        if (mType & 0x10) {
#ifdef MODULE_SERVER
            u8 a;
            s8 b;
            u16 id;
            HostSendEscaped(WorldKeyB(this));
            b = result->mBytes[1];
            id = mId;
            a = result->mSuccess;
#else
            u16 id;
            u8 a;
            s8 b;
            HostSendEscaped(WorldKeyB(this));
            b = result->mBytes[1];
            a = result->mSuccess;
            id = mId;
#endif
            if (BeginHostMsg(0x1C1)) {
                HostWriteU16(id);
                HostWriteU8(a);
                HostWriteS8(b);
                EndHostMsg();
            }
        }
        return 1;
    }
    return 0;
}

void SCreature::ClearZoneJump() {
    mZoneJump.mId = 0xFFFF;
}

void SCreature::TickPower() {
    m166 += mZone->mFrames;
    s16 max = mPower; // (one variable holds the power, then the maximum)
    int power = max;
    max = Base()->GetMaxPower();
    if ((s16)power == max) {
        if (m166 >= 0) {
            EndActing(true);
        }
    } else {
        s16 step = 1800 / m18;
        if (step < 1) {
            HANG();
        }
        if (m166 > step) {
            int n = m166 / step;
            GainPower(n < 999 ? n : 999);
            m166 %= step;
        }
    }
}

void SCreature::EndActing(bool notify) {
    m165 = 0;
    if (notify) {
        mZone->Touch();
        u16 id = mId;
        if (BeginHostMsg(0x1C3)) {
            HostWriteU16(id);
            EndHostMsg();
        }
    }
}

void SCreature::VEC(u32 kind) {
    switch (kind) {
    case 0:
        SetSlot(2, 0);
        break;
    case 1:
        SetSlot(3, 0);
        break;
    case 2:
        SetSlot(4, 0);
        break;
    case 3:
    case 4:
        SetSlot(4, 0);
        unk4A = 0;
        break;
    case 11:
    case 12:
        SetSlot(5, 0);
        break;
    case 25:
        m3C++;
        break;
    }
}

void SCreature::VF0(u32 kind) {
    switch (kind) {
    case 0:
        ClearSlot(2);
        break;
    case 1:
        ClearSlot(3);
        break;
    case 2:
    case 3:
    case 4:
        ClearSlot(4);
        break;
    case 11:
    case 12:
        ClearSlot(5);
        break;
    case 25:
        m3C--;
        break;
    }
}

void SCreature::OnTechniqueTarget(SCreature* target) {
    if (!target) {
        HANG();
    }
    s16 id = target->mId;
    if (mTargeted.Find(id) < 0 && mTargeted.mCount < 30) {
        mTargeted.mIds[mTargeted.mCount++] = target->mId;
    }
    ActionStateSCreature* state = mActionStates.Cur();
    if (state && state->V18()) {
        ActionKind kind = *(ActionKind*)&((StateSCreatureDoAction*)state)->mKey.mKind;
        if (this != target) {
            target->NoticeAction(this, &kind);
        }
    }
}

// Within reach of another creature (placeholder).
u8 SCreature::InReach(SCreature* other) {
    return ReachDistance(Base(), other->Base()) <= 18.0f;
}

void SCreature::CollectTargetedAllies(s8* count, SCreature** out) {
    *count = 0;
    SCreatureIdList* list = &mTargeted;
    for (int i = 0; i < list->mCount; i++) {
        SCreature* c = mZone->Find(list->At(i));
        if (c && SameSide(Base(), c->Base()) && !V64(c) &&
            (!(c->mType & 0x20) || !CreatureCallC7BAC(c->Base())->V130(this))) {
            out[*count] = c;
            (*count)++;
        }
        if (i >= list->mCount) {
            HANG();
        }
    }
}

// Lets the allies react to a helping action: a technique with the flag at
// +9 of its info, or one of six items (placeholder).
void SCreature::NotifyAllies(s8 count, SCreature** allies, ActionKind* kind) {
    static u16 sHelpItems[6] = {0x93, 0x94, 0x95, 0x96, 0x97, 0x1C};
    u8 help = false;
    if (kind->mKind == 1) {
        const s8* info = (const s8*)gTechniqueInfo;
        if (info[kind->mArg * 0x14 + 9]) {
            help = true;
        }
    } else if (kind->mKind == 2) {
        u32 item = kind->mArg;
        for (int i = 0; i < 6; i++) {
            if (item == sHelpItems[i]) {
                help = true;
                break;
            }
        }
    }
    if (help) {
        for (s8 i = 0; i < count; i++) {
            allies[i]->V134(this);
        }
    }
}

// Walks a creature's hands chain (main.dol-side helper; as in
// CControllablePlayer.cpp).
struct CreatureRef2 {
    void Refresh();
    CCreature* mCreature;
};

// A one-pointer holder (SlotPairs.cpp).
struct SlotB : public CreatureRef2 {
    void Set(void* p);
    void* Get();
};

// Saves the positions and facings of the chain from this creature (at most
// max of them).
void SCreature::WriteChain(mpsStream* stream, u32 max) {
    SlotB slot;
    CreatureRef2 it;
    it.mCreature = (CCreature*)this;
    u32 n = 0;
    while (it.mCreature) {
        it.Refresh();
        n++;
    }
    u32 count = max;
    if (n < max) {
        count = n;
    }
    stream->WriteU32(count);
    slot.Set(this);
    for (u32 i = 0; i < count; i++) {
        SCreature* c = (SCreature*)slot.Get();
        stream->WriteVec2(&c->mPos.x);
        stream->WriteF32(&c->mFacing);
        slot.Refresh();
    }
}

void SCreature::SetNoWarp(s16 time, void (*done)(SCreature*)) {
    if (mNoWarp > 0) {
        CreatureEventBegin(this, 1);
    }
    mNoWarp = time;
    mNoWarpDone = done;
}

void CreatureEventBegin(SCreature* creature, int a) {
    void (*done)(SCreature*) = creature->mNoWarpDone;
    creature->mNoWarp = 0;
    creature->mNoWarpDone = 0;
    if ((u8)a && done) {
        done(creature);
    }
}

void SCreature::BlockWarp(int frames) {
    s16 time = DropFrames(frames);
    if (time > 0) {
        SetNoWarp(time, NoWarpDone);
    }
}

void NoWarpDone(SCreature* creature) {
}

void SCreature::ClearFlags21x10(int a) {
    unk21 &= ~0x10;
    mFlags22 &= ~4;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1F1)) {
        HostWriteU16(id);
        HostWriteU8(a);
        EndHostMsg();
    }
}

void SCreature::SetFlags21x10(int a) {
    unk21 |= 0x10;
    mFlags22 |= 4;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1F2)) {
        HostWriteU16(id);
        HostWriteU8(a);
        EndHostMsg();
    }
}

void SCreature::StartAction() {
    if (mActionPending) {
        mActionPending = 0;
        if (mNoWarp <= 0) {
            mZone->Touch();
            Angle facing = *(Angle*)&mFacing;
#ifdef MODULE_SERVER
            u16 id = mId;
            f32 x = mPos.x;
            f32 y = mPos.y;
#else
            f32 x = mPos.x;
            f32 y = mPos.y;
            u16 id = mId;
#endif
            if (BeginHostMsg(0x188)) {
                HostWriteU16(id);
                HostWriteU8(0);
                HostWriteFloat(x);
                HostWriteFloat(y);
                HostWriteFloat(facing.value);
                EndHostMsg();
            }
        }
    }
}

// Runs the current move algorithm, unless the creature is idle and may not
// wander (placeholder).
static inline bool CanWander(SCreature* c) {
    bool ok = !c->V4C()->IsHeld();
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
        ok = c->m45A <= 0;
    }
    if (ok) {
        ActionStateSCreature* state = c->mActionStates.Cur();
        bool busy = state != 0;
        if (busy) {
            busy = state->V18();
        }
        ok = !busy;
    }
    return ok;
}

void SCreature::UpdateMove() {
    if (ActionId(this) != 2) {
        if (mMove->V14() == 0xE) {
            if (mMove) {
                mMove->Update();
            }
            return;
        }
        if (!CanWander(this)) {
            return;
        }
        if (V74()) {
            return;
        }
    }
    if (mMove) {
        mMove->Update();
    }
}

void SlideMoved(SCreature* creature) {
    creature->ShiftTrail();
    creature->mActionPending = 1;
}

void SCreature::RedirectMove(int target, int a) {
    if (mMove->V14() == 9) {
        u8* move = (u8*)mMove;
        *(u16*)(move + 0x1E) = target;
        *(int*)(move + 0x18) = a;
        *(u8*)(move + 0x21) = 0;
        UpdateMove();
        *(u8*)(move + 0x21) = 1;
    }
}

void SCreature::ShiftTrail() {
    u8 moved = 0;
    if (mTrail[0].x != mPos.x || mTrail[0].y != mPos.y) {
        moved = 1;
    }
    if (moved) {
        for (int i = 2; i > 0; i--) {
            mTrail[i] = mTrail[i - 1];
        }
        mTrail[0] = mPos;
    }
}

void SCreature::ResetTrail() {
    for (int i = 0; i < 3; i++) {
        mTrail[i] = mPos;
    }
}

// Every frame: a lasting condition acts every 75 frames, and a harmful
// ground (kinds 10-12, unless resisted) hurts every 30 frames.
void SCreature::TickGround() {
    if (mFlags22 & 8 || mHp <= 0) {
        return;
    }
    SCondition* cond = &mParams;
    if (cond->mSlots[7] != 0x21) {
        m15C += mZone->mFrames;
        if (m15C >= 75) {
            u8 buf[0x10];
            cond->TickLasting(buf);
            m15C = 0;
        }
    } else {
        m15C = 0;
    }
    u8 ground = GroundType(Base());
    if ((ground == 11 && !(mResistFlags & 0x10000)) || (ground == 10 && !(mResistFlags & 0x1020)) ||
        (ground == 12 && !(mResistFlags & 0x20000))) {
        m15E += mZone->mFrames;
        if (m15E >= 30) {
            HurtByGround();
            m15E = 0;
        }
    } else {
        m15E = 30;
    }
}

// A harmful ground hurts the creature: lava (11), poison (10, which also
// poisons) and 12 (which also gives condition 3). Placeholder names.
// RoundF narrowed to s16 inside the inline (the variable's extsh is left to
// its uses).
static inline s16 RoundS(f32 x) {
    return x >= 0.0f ? FloorF(0.5f + x) : CeilF(x - 0.5f);
}

void SCreature::HurtByGround() {
    if (!(mType & 0x10)) {
        return;
    }
    if (mHp <= 0) {
        return;
    }
    SCondition* cond;
    s16 damage;
    u8 ground;
    Phenomenon* p;
    damage = -1;
    ground = GroundType(Base());
    cond = &mParams;
    p = 0;
    if (ground == 11) {
        u16 r = fn_8001A8E0(&lbl_801ACAA4, 0, 10);
        damage = RoundS((r + 25) * GetResistRate(0));
        if (mResistFlags & 0x81) {
            damage /= 2;
        }
    } else if (ground == 10) {
        damage = RoundS(4.0f * GetResistRate(11));
        p = new PhenomenonCondition(11, 0, 50, AttackInfo(0x7FFF, 1));
    } else if (ground == 12) {
        damage = RoundS(15.0f * GetResistRate(2));
        if (mResistFlags & 0x408) {
            damage /= 2;
        }
        p = new PhenomenonCondition(3, 0, 50, AttackInfo(300, 1));
    }
    if (p) {
        PhenomenonResult res;
        res.mFlags = 0;
        res.mDamageResult = 0;
        Receive(p, &res, this);
        if (!res.mBytes[2]) {
            cond->Show(res.mBytes[0]);
        }
        delete p;
    }
    if (damage >= 0) {
        u8 out;
        Damage(0, damage, 0, &out, 1);
        mZone->Touch();
        u8 shown;
        s16 hp;
#ifdef MODULE_SERVER
        u16 id;
        hp = mHp;
        id = mId;
        shown = out;
#else
        hp = mHp;
        shown = out;
        u16 id = mId;
#endif
        if (BeginHostMsg(0x1CB)) {
            HostWriteU16(id);
            HostWriteS16(hp);
            HostWriteS16(damage);
            HostWriteU8(ground);
            HostWriteU8(shown);
            EndHostMsg();
        }
    }
}

void SCreature::MarkField(u16 a) {
    FieldMark(((Camera*)mZone)->GetField(), a, &mPos);
}

// Sets the facing (unless locked) and tells the clients the position and
// facing (placeholder name).
void SCreature::SendPlace(f32* angle) {
    if (!(mFlags23 & 0x10)) {
        mFacing = *angle;
    }
    mZone->Touch();
    Angle facing = *(Angle*)&mFacing;
#ifdef MODULE_SERVER
    u16 id = mId;
    f32 x = mPos.x;
    f32 y = mPos.y;
#else
    f32 x = mPos.x;
    f32 y = mPos.y;
    u16 id = mId;
#endif
    if (BeginHostMsg(0x188)) {
        HostWriteU16(id);
        HostWriteU8(0);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(facing.value);
        EndHostMsg();
    }
}

void SCreature::SetFacing(f32* angle) {
    if (!(mFlags23 & 0x10)) {
        mFacing = *angle;
    }
    mZone->Touch();
    Angle facing = *(Angle*)&mFacing;
    u16 id = mId;
    if (BeginHostMsg(0x19E)) {
        HostWriteU16(id);
        HostWriteFloat(facing.value);
        EndHostMsg();
    }
}

void SCreature::LockFacing(f32* angle) {
    mFlags23 &= ~0x10;
    if (!(mFlags23 & 0x10)) {
        mFacing = *angle;
    }
    mFlags23 |= 0x10;
}

void SCreature::LockFacingNotify(f32* angle) {
    LockFacing(angle);
    mZone->Touch();
    Angle facing = *(Angle*)&mFacing;
    u16 id = mId;
    if (BeginHostMsg(0x1A1)) {
        HostWriteU16(id);
        HostWriteFloat(facing.value);
        EndHostMsg();
    }
}

void SCreature::UnlockFacing() {
    mFlags23 &= ~0x10;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1A2)) {
        HostWriteU16(id);
        EndHostMsg();
    }
}

void SCreature::SetFacingSpeed(f32* angle, f32 speed) {
    if (!(mFlags23 & 0x10)) {
        mFacing = *angle;
    }
    mZone->Touch();
    Angle facing = *(Angle*)&mFacing;
    u16 id = mId;
    if (BeginHostMsg(0x19F)) {
        HostWriteU16(id);
        HostWriteFloat(facing.value);
        HostWriteFloat(speed);
        EndHostMsg();
    }
}

// alone only
void SCreature::SetFacingMotion(int motion, f32* angle, f32 speed) {
    if (!(mFlags23 & 0x10)) {
        mFacing = *angle;
    }
    mZone->Touch();
    Angle facing = *(Angle*)angle;
    u16 id = mId;
    if (BeginHostMsg(0x1A0)) {
        HostWriteU16(id);
        HostWriteS16((s16)motion);
        HostWriteFloat(facing.value);
        HostWriteFloat(speed);
        EndHostMsg();
    }
}

// Faces a point (unless the facing is locked).
static inline void FacePoint(SCreature* c, Vec2* to) {
    if (c->mPos != *to) {
        f32 angle;
        fn_800087E0(&angle, &c->mPos, to);
        if (!(c->mFlags23 & 0x10)) {
            c->mFacing = angle;
        }
    }
}

void SCreature::Face(SCreature* target) {
    if (target) {
        Vec2* to = &target->mPos;
        FacePoint(this, to);
    }
    if (mActionPending) {
        StartAction();
    } else {
        mZone->Touch();
        Angle facing = *(Angle*)&mFacing;
        u16 id = mId;
        if (BeginHostMsg(0x19D)) {
            HostWriteU16(id);
            HostWriteFloat(facing.value);
            EndHostMsg();
        }
    }
}

static inline bool CanAimNpc(SCreature* c) {
    if (!(c->mType & 0x40)) {
        return false;
    }
    if (c->mFlags23 & 0x20) {
        return true;
    }
    return false;
}

// The zone's regions (0x3C bytes each; placeholder names).
struct ZoneRegion {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u32 mFlags; // 0x4: open; 0x10: blocked (placeholder)
    /* 0x14 */ u8 unk14[0x3C - 0x14];
};

#ifdef MODULE_SERVER
#define ZONE_REGION_COUNT 0x10C
#define ZONE_REGIONS 0x214
#else
#define ZONE_REGION_COUNT 0xC8
#define ZONE_REGIONS 0x1D4
#endif

struct ZoneRegions {
    u32 Count() { return *(u32*)((u8*)this + ZONE_REGION_COUNT); }
    ZoneRegion* Items() {
        ZoneRegion* items = *(ZoneRegion**)((u8*)this + ZONE_REGIONS);
        if (!items) {
            HANG();
        }
        return items;
    }
    ZoneRegion& At(u16 i) {
        ZoneRegion* items = Items();
        if (i >= Count()) {
            HANG();
        }
        return items[i];
    }
};

// A free spot near pos, searched in rings of step up to radius
// (unk_00B1AC.cpp; placeholder).
u8 FindSpotNear(SZone* zone, Vec2* out, SCreature* c, Vec2* pos, f32* facing, f32 radius, f32 step);

static inline void AddOffset(Vec2* dst, const Vec2* src, f32 dx, f32 dy) {
    f32 y = src->y + dy;
    dst->x = src->x + dx;
    dst->y = y;
}

u8 SwapPlaces(SCreature* a, SCreature* b);

// Moves to spot, facing the way it went, and tells the clients
// (placeholder).
static inline void PlaceAt(SCreature* c, Vec2* spot) {
    FacePoint(c, spot);
    c->mPos.x = spot->x;
    c->mPos.y = spot->y;
    c->mActionPending = 1;
    if (c->mMove->V14() == 9) {
        ((u8*)c->mMove)[0x22] = 1;
    }
    c->mZone->Touch();
    Angle facing = *(Angle*)&c->mFacing;
    f32 y;
    f32 x = c->mPos.x;
    y = c->mPos.y;
    u16 id = c->mId;
    if (BeginHostMsg(0x188)) {
        HostWriteU16(id);
        HostWriteU8(0);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(facing.value);
        EndHostMsg();
    }
}

// Steps aside for other: to a free spot to the side, or trading places, or
// ahead along angle (placeholder).
u8 StepAside(SCreature* c, SCreature* other, f32* angle) {
    if (c->V4C()->IsActionBlocked() || c->CanGuard() || c->mFlags48 != 0 || c->mNoWarp > 0 || ActionId(c) == 2) {
        return 0;
    }
    u8 linked = 0;
    if (c->V74() || c->V78()) {
        linked = 1;
    }
    if (linked) {
        if (other->GetLinked(1) == c && !c->V78()) {
            return SwapPlaces(c, other);
        }
        return 0;
    }
    if (!*(s8*)&c->m168 || (c->mFlags22 & 0x10)) {
        return 0;
    }
    Vec2 spot;
    Vec2 best;
    Angle dir;
    dir.value = NormalizeAngle(*angle + NormalizeAngle(1.5707964f));
    u8 found = 0;
    for (u32 i = 0; i < 2; i++) {
        if (FindFreePos(c->Base(), &spot, 1, c->V84(), &c->mPos, &dir.value, 4, 0, 6.0f, 0.17453294f, 0xFFFF)
            && !((Camera*)c->V84())->GetField()->IsBlocked(&c->mPos, &spot)
            && (!found || fn_8000874C(&other->mPos, &spot.x) >= fn_8000874C(&other->mPos, &best.x))) {
            found = 1;
            best.x = spot.x;
            best.y = spot.y;
        }
        dir.value = NormalizeAngle(3.1415927f + dir.value);
    }
    if (found) {
        PlaceAt(c, &best);
        return 1;
    }
    linked = 0;
    if (other->V74() || other->V78()) {
        linked = 1;
    }
    if (!linked && SwapPlaces(c, other)) {
        return 1;
    }
    if (FindFreePos(c->Base(), &spot, 1, c->V84(), &c->mPos, angle, 4, 0, 6.0f, 0.17453294f, 0xFFFF)
        && !((Camera*)c->V84())->GetField()->IsBlocked(&c->mPos, &spot)) {
        PlaceAt(c, &spot);
        return 1;
    }
    return 0;
}

// Two creatures trade places, the bigger one first; the clients are told
// (placeholder).
u8 SwapPlaces(SCreature* a, SCreature* b) {
    Vec2 bigPos;
    Vec2 smallPos;
    Vec2 spot;
    Vec2 spot2;
    Angle face;
    Angle back;
    Angle dir;
    SCreature* big;
    SCreature* small;
    if (a->Base()->mRadius >= b->Base()->mRadius) {
        big = a;
        small = b;
    } else {
        big = b;
        small = a;
    }
    bigPos.x = big->mPos.x;
    bigPos.y = big->mPos.y;
    smallPos.x = small->mPos.x;
    smallPos.y = small->mPos.y;
    fn_800087E0(&dir.value, &bigPos, &smallPos);
    face.value = dir.value;
    back.value = NormalizeAngle(3.1415927f + dir.value);
    AddOffset(&small->mPos, &smallPos, 2.0f * (2.0f + big->Base()->mRadius), 0.0f);
    if (FindSpotNear(big->mZone, &spot, big, &smallPos, &face.value, 2.0f, 0.5f)) {
        big->mPos.x = spot.x;
        big->mPos.y = spot.y;
        if (FindSpotNear(small->mZone, &spot2, small, &bigPos, &back.value, 2.0f, 0.5f)) {
            small->mPos.x = spot2.x;
            small->mPos.y = spot2.y;
            if (!(big->mFlags23 & 0x10)) {
                big->mFacing = face.value;
            }
            if (!(small->mFlags23 & 0x10)) {
                small->mFacing = back.value;
            }
            big->mZone->Touch();
            Angle bigFacing = *(Angle*)&big->mFacing;
            Angle smallFacing = *(Angle*)&small->mFacing;
            f32 sx = small->mPos.x;
            f32 sy = small->mPos.y;
            u16 sid = small->mId;
            f32 bx = big->mPos.x;
            f32 by = big->mPos.y;
            u16 bid = big->mId;
            if (BeginHostMsg(0x1A4)) {
                HostWriteU16(bid);
                HostWriteFloat(bx);
                HostWriteFloat(by);
                HostWriteFloat(bigFacing.value);
                HostWriteU16(sid);
                HostWriteFloat(sx);
                HostWriteFloat(sy);
                HostWriteFloat(smallFacing.value);
                EndHostMsg();
            }
            return 1;
        }
    }
    big->mPos.x = bigPos.x;
    big->mPos.y = bigPos.y;
    small->mPos.x = smallPos.x;
    small->mPos.y = smallPos.y;
    return 0;
}

// Turns to a region unless the creature could walk there with every other
// region blocked (placeholder name).
#pragma push
#pragma optimization_level 3
void SCreature::TurnToRegion(u16 region) {
    static const u32 kBlocked = 0x10;
    SPlayer* player = (mType & 0x10) ? (SPlayer*)this : 0;
    if (V74()) {
        return;
    }
    if (!((player && !*(void**)((u8*)player + 0x4EC)) || ((mType & 0x40) && (mFlags23 & 0x20)))) {
        return;
    }
    ZoneRegions* regions = (ZoneRegions*)mZone;
    regions->Items();
    for (u16 i = 0; i < regions->Count(); i++) {
        regions->At(i).mFlags |= kBlocked;
    }
    ZoneRegion* one = &((ZoneRegions*)mZone)->At(region);
    one->mFlags &= ~0x10;
    bool blocked = !CanWalkTo(this, mZone, &mPos, 3);
    regions = (ZoneRegions*)mZone;
    regions->Items();
    for (u16 i = 0; i < regions->Count(); i++) {
        u32& f = regions->At(i).mFlags;
        if (f & 4) {
            f |= kBlocked;
        } else {
            f &= ~0x10;
        }
    }
    if (blocked) {
        TurnTo(region);
    }
}
#pragma pop

// FindSpot's search state (as in Creature_2.cpp).
struct SpotState {
    /* 0x00 */ Vec2 mPos;
    /* 0x08 */ u8 mOutside;
    /* 0x0C */ u32 mRing;
    /* 0x10 */ u32 mStep;
    /* 0x14 */ s8 mRestart;
    /* 0x15 */ s8 mOtherSide;
};

// Steps aside to a free spot near it (a region it may not stand in).
void SCreature::TurnTo(u16 region) {
    SpotSearch search;
    SpotState st;
    search.mZone = mZone;
    search.mPos = mPos;
    search.mDistance = 4.0f;
    search.mAngle = 0.0f;
    search.mSpread = 4.0f;
    search.mStep = 0.17453294f;
    search.mTries = 2;
    search.m20 = 0x12;
    search.m24 = 3;
    search.m28 = 0xFFFF;
    search.m2A = region;
    st.mRestart = 1;
    if (FindSpot(this, &search, &st.mPos)) {
        Halt(1, 0);
        FacePoint(this, &st.mPos);
        mPos = st.mPos;
        mZone->Touch();
#ifdef MODULE_SERVER
        u16 id = mId;
        Angle facing = *(Angle*)&mFacing;
        f32 x = mPos.x;
        f32 y = mPos.y;
#else
        Angle facing = *(Angle*)&mFacing;
        f32 x = mPos.x;
        f32 y = mPos.y;
        u16 id = mId;
#endif
        if (BeginHostMsg(0x18C)) {
            HostWriteU16(id);
            HostWriteFloat(x);
            HostWriteFloat(y);
            HostWriteFloat(facing.value);
            HostWriteFloat(2.0f);
            HostWriteS8(1);
            EndHostMsg();
        }
        SlideMoved(this);
    }
}

void SCreature::SetHeadingTo(int a) {
    SetHeading(EntryPos(a), (int)&mFacing);
    m114 = a;
}

// Places the creature at pos facing *(f32*)facing and tells the clients.
void SCreature::SetHeading(const Vec2* pos, int facing) {
    GiftPrepare(this);
    OnEscaped();
    mPos = *pos;
    ResetTrail();
    if (!(mFlags23 & 0x10)) {
        mFacing = *(f32*)facing;
    }
    mZone->Touch();
    Angle angle = *(Angle*)&mFacing;
#ifdef MODULE_SERVER
    u16 id = mId;
    f32 x = mPos.x;
    f32 y = mPos.y;
#else
    f32 x = mPos.x;
    f32 y = mPos.y;
    u16 id = mId;
#endif
    if (BeginHostMsg(0x1A3)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(angle.value);
        EndHostMsg();
    }
}

void SCreature::PlaceAt(const Vec2* pos, int a) {
    Vec2 p;
    Vec2 found;
    FindPlace(&found, (struct Camera*)mZone, pos, (struct PlaceObject*)this, 1);
    p = found;
    SetHeading(&p, a);
}

// Moves the creature to a point at once (placeholder name).
void SCreature::MoveTo(const Vec2* pos, s16 motion, u8 face, f32 speed) {
    unk21 &= ~2;
    if (face && mPos != *pos) {
        FacePoint(this, (Vec2*)pos);
    }
    mPos = *pos;
    ResetTrail();
    mZone->Touch();
#ifdef MODULE_SERVER
    u16 id = mId;
    f32 px = pos->x;
    f32 py = pos->y;
#else
    f32 px = pos->x;
    f32 py = pos->y;
    u16 id = mId;
#endif
    if (BeginHostMsg(0x1E8)) {
        HostWriteU16(id);
        HostWriteFloat(px);
        HostWriteFloat(py);
        HostWriteFloat(speed);
        HostWriteS16(motion);
        HostWriteS8(face);
        EndHostMsg();
    }
}

void SCreature::SetDisplace(int frames, u8 on, int mode, f32 x, f32 y, f32 z) {
    if ((u32)mode >= 3) {
        HANG();
    }
    if (!on && mode != 0) {
        HANG();
    }
    if (on) {
        unk21 |= 2;
    } else {
        *(s8*)&unk21 &= ~2;
    }
    switch (mode) {
    case 1:
        unk21 |= 4;
        *(s8*)&unk21 &= ~8;
        break;
    case 2:
        unk21 |= 4;
        unk21 |= 8;
        break;
    case 0:
        *(s8*)&unk21 &= ~4;
        *(s8*)&unk21 &= ~8;
        break;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1E9)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteS16(frames);
        HostWriteFloat(y);
        HostWriteFloat(z);
        HostWriteS8(on);
        HostWriteU8(mode);
        EndHostMsg();
    }
}

void SCreature::SetM30(f32 value) {
    if (value != 0.0f) {
        m30 = value;
        mZone->Touch();
#ifdef MODULE_SERVER
        u16 id = mId;
        f32 v = m30;
#else
        f32 v = m30;
        u16 id = mId;
#endif
        if (BeginHostMsg(0x199)) {
            HostWriteU16(id);
            HostWriteFloat(v);
            EndHostMsg();
        }
    }
}

void SCreature::SetM30Scaled(f32 value) {
    SetM30(value * gModelInfo[unk2].mSpeed);
}

f32 SlideStep(SCreature* creature, f32 distance) {
    int frames = creature->mZone->mFrames;
    f32 max = creature->Base()->WalkSpeed(0);
    max *= frames;
    return distance < max ? distance : max;
}

u8 SCreature::V54(void* zone_, f32 step, f32* facing, f32* angle, f32* distance, int a, int b) {
    SZone* zone = (SZone*)zone_;
    if (Base()->Creature::V54((Camera*)zone, step, facing, angle, distance, a, b)) {
        if (V5C()) {
            Vec2 pos = mPos;
            fn_800088D0(&pos, angle, *distance);
            if (!IsBlockedAt(this, &pos) && V58((void*)V84(), &pos)) {
                return 1;
            }
        } else {
            return 1;
        }
    }
    return 0;
}

void SCreature::SetMove(MoveAlgorithm* move) {
    if (move && move->V14() == 2 && mMove->V14() == 2) {
        u8* cur = (u8*)mMove;
        u8 same = 0;
        if (*(u16*)(cur + 0x18) == *(u16*)((u8*)move + 0x18) && *(f32*)(cur + 0x20) == *(f32*)((u8*)move + 0x20)) {
            same = 1;
        }
        if (same) {
            return;
        }
    }
    ChangeMove(move);
}

void SCreature::StartMove(MoveAlgorithm* move) {
    SetMove(move);
    CreatureStopMove(this);
}

void CreatureStopMove(SCreature* creature) {
    memcpy(creature->mMoveSaved, creature->mMove, 0x60);
}

void CreatureEventEnd(SCreature* creature) {
    u8* buf = FreeMoveBuf(creature);
    memcpy(buf, creature->mMoveSaved, 0x60);
    creature->ChangeMove((MoveAlgorithm*)buf);
}

void SCreature::Behave() {
    if (mHp > 0) {
        CallMethod("behave", 0, 0);
    }
}

void SCreature::SetAction(ActionStateSCreature* state) {
    mActionStates.Change(state);
}

void SCreature::SetAliveState(AliveStateSCreature* state) {
    mAliveStates.Change(state);
}

void SCreature::AddExp(int exp) {
    if (mHp > 0) {
        int old = mExp;
        int v = mExp + exp; // (read again)
        int lim = 0xFFFFFF;
        if (v < lim) {
            lim = v;
        }
        mExp = lim > 0 ? lim : 0;
        u8 level = LevelForExp(this, unk14, old, mExp);
        if (level != unk14) {
            SetBase14(level - unk14);
        }
    }
}

// Experience with a cause the clients show (placeholder).
void SCreature::AddExpInfo(int amount, ExpInfo* info) {
    if (mHp > 0) {
        PhenomenonAddExp exp(amount);
        PhenomenonResult res;
        res.mFlags = 0;
        res.mDamageResult = 0;
        Receive(&exp, &res, 0);
        TechniqueMsg msg;
        msg.Add(&res);
        mZone->Touch();
        u32 size = msg.mWriter.Size();
        u16 id = mId;
        int text = info->mText;
        u8 kind = info->mKind;
        u8* data = msg.mWriter.Begin();
        if (BeginHostMsg(0x1F5)) {
            HostWriteU16(id);
            HostWriteU8(kind);
            HostWriteU32(text);
            HostWriteSize(size);
            HostWriteData(data, size);
            EndHostMsg();
        }
    }
}

extern const u32 gLevelExp[32][50];

// The experience a level of a class needs.
static inline u32 LevelExp(int kind, u8 level) {
    if (kind < 1 || kind > 32) {
        HANG();
    }
    if (level < 1 || level > 50) {
        HANG();
    }
    return gLevelExp[kind - 1][(u32)(level - 1)];
}

static inline u8 MinU8(u8 a, u8 b) {
    return a >= b ? b : a;
}

static inline u8 MaxU8(u8 a, u8 b) {
    return a <= b ? b : a;
}

// Sets the level (1-50) by giving the experience it needs (placeholder).
void SCreature::SetLevel(u8 level, u8 quiet) {
    u8 l = MaxU8(MinU8(level, 50), 1);
    if (unk14 == l) {
        return;
    }
    u32 need = LevelExp(unk2, l);
    if (quiet) {
        AddExpInfo(need - mExp, (ExpInfo*)sRodataHead6);
        return;
    }
    AddExp(need - mExp);
    mZone->Touch();
    s16 power = mPower;
    s16 hp = mHp;
#ifdef MODULE_SERVER
    u16 id = mId;
    int exp = mExp;
#else
    int exp = mExp;
    u16 id = mId;
#endif
    if (BeginHostMsg(0x19C)) {
        HostWriteU16(id);
        HostWriteSize(exp);
        HostWriteS16(hp);
        HostWriteS16(power);
        EndHostMsg();
    }
}

void SCreature::SetBase14(int a) {
    SetBaseValue(&unk14, 0x32, a);
    VA0();
}

void SCreature::SetNoRevive() {
    mFlags22 |= 0x80;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1D4)) {
        HostWriteU16(id);
        HostWriteS8(1);
        EndHostMsg();
    }
}

void SCreature::SetFlag23(void) {
    mFlags23 |= 1;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1D5)) {
        HostWriteU16(id);
        HostWriteS8(1);
        EndHostMsg();
    }
}

// Flag bits the clients mirror (messages 0x1CD-0x1D2; placeholder names).
void SCreature::SetFlag21x10Msg(u8 on) {
    if (on) {
        unk21 |= 0x10;
    } else {
        unk21 &= ~0x10;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1CD)) {
        HostWriteU16(id);
        HostWriteS8(on);
        EndHostMsg();
    }
}

void SCreature::SetFlag21x40() {
    unk21 |= 0x40;
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1CE)) {
        HostWriteU16(id);
        EndHostMsg();
    }
}

void SCreature::SetFlag23x20Msg(u8 on) {
    if (on) {
        mFlags23 |= 0x20;
    } else {
        mFlags23 &= ~0x20;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1CF)) {
        HostWriteU16(id);
        HostWriteS8(on);
        EndHostMsg();
    }
}

void SCreature::SetFlag22x1Msg(u8 on) {
    if (on) {
        mFlags22 |= 0x1;
    } else {
        *(s8*)&mFlags22 &= ~0x1;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1D0)) {
        HostWriteU16(id);
        HostWriteS8(on);
        EndHostMsg();
    }
}

void SCreature::SetFlag22x2Msg(u8 on) {
    if (on) {
        mFlags22 |= 0x2;
    } else {
        mFlags22 &= ~0x2;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1D1)) {
        HostWriteU16(id);
        HostWriteS8(on);
        EndHostMsg();
    }
}

void SCreature::SetFlag21x80Msg(u8 on) {
    if (on) {
        unk21 |= 0x80;
    } else {
        *(s8*)&unk21 &= ~0x80;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1D2)) {
        HostWriteU16(id);
        HostWriteS8(on);
        EndHostMsg();
    }
}

void SCreature::SetItemEffect(bool on, int a) {
    if (on) {
        mFlags22 |= 0x40;
    } else {
        mFlags22 &= ~0x40;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1D3)) {
        HostWriteU16(id);
        HostWriteS8(on);
        HostWriteS8(a);
        EndHostMsg();
    }
}

void SCreature::SetDevilVeil(u8 on, s16 time) {
    SMonster* m = AsMonsterC(this);
    if (m && !on) {
        MonsterUnveil(m, time);
    }
    if (on) {
        mFlags23 |= 0x40;
    } else {
        mFlags23 &= ~0x40;
    }
}

void SCreature::EnterZone(SZone* zone, const Vec2& pos) {
    mZone = zone;
    mPos = pos;
    ResetTrail();
}

void SCreature::ClearZone() {
    mZone = 0;
}

extern "C" f32 fn_8000874C(void* a, f32* b); // the distance between two points (main.dol)

// Whether the creature could stand at pos: no other creature (except those
// near it, and those of another group that cannot guard) is in the way.
u8 SCreature::IsSpotClear(SCreature* group, Vec2* pos) {
    Camera* area = (Camera*)mZone;
    if (!V58(area, pos)) {
        return 0;
    }
    for (CreatureIter it = AreaCreatures(area); it.mCur < it.mEnd; it.Next()) {
        bool guard;
        SCreature* c = (SCreature*)*it.mCur;
        if (c == this) {
            continue;
        }
        if (!c->V60()) {
            continue;
        }
        if (IsNearCreature(this, c)) {
            continue;
        }
        guard = false;
        if (c->CanGuard() || ResolveFirst(c)->CanGuard()) {
            guard = true;
        }
        if (!guard && ResolveFirst(c) != group) {
            continue;
        }
        f32 reach = Base()->mRadius + c->Base()->mRadius;
        if (fn_8000874C(&c->mPos, (f32*)pos) < reach) {
            return 0;
        }
    }
    return 1;
}

#pragma push
#pragma opt_common_subs off
u8 SCreature::V68(int model) {
    const SCreatureList& watchers = GetWatchers(1);
    for (int i = 0; i < watchers.mCount; i++) {
        if (model == ((SCreatureList&)watchers)[i]->unk2) {
            return 1;
        }
    }
    return 0;
}
#pragma pop

#pragma push
#pragma optimization_level 2
int AgilityDelay(SCreature* creature) {
    u8 agility = creature->Base()->GetAgility();
    return (int)(22.0f * ((f32)(255 - agility) / 255.0f));
}
#pragma pop

u8 SCreature::SlotElapsed(int i, int extra) {
    if (m3FC[i] != 0) {
        if (i == 5 && GroundType(Base()) == 10) {
            return 0;
        }
        if (GetModeFrameCount() >= m3FC[i] + (s16)extra) {
            return 1;
        }
    }
    return 0;
}

u8 CreatureCallB0504(CCreature* c, int i, void* p) {
    int d = AgilityDelay((SCreature*)p);
    return ((SCreature*)c)->SlotElapsed(i, d);
}

u8 SCreature::AnySlotElapsed(int extra) {
    for (int i = 0; i < 7; i++) {
        if (SlotElapsed(i, extra)) {
            return 1;
        }
    }
    return 0;
}

u8 SCreature::AnySlotElapsedFor(SCreature* other) {
    int extra = AgilityDelay(other);
    for (int i = 0; i < 7; i++) {
        if (SlotElapsed(i, extra)) {
            return 1;
        }
    }
    return 0;
}

void SCreature::UpdateB062C() {
}

void SCreature::SetSlot(int i, int extra) {
    static s16 sSlotTime[8] = {150, 0, 60, 60, 60, 60, 0, 0};
    if (m3FC[i] == 0) {
        u32 now = GetModeFrameCount() + (s16)extra;
        m3FC[i] = sSlotTime[i] + now;
    }
}

void SCreature::ClearSlot(int i) {
    m3FC[i] = 0;
}

// Remembers who helped it (healing or curing spells and items; for the
// undead, the reverse): onHelped runs when the timer ends.
void SCreature::NoticeAction(SCreature* by, ActionKind* kind) {
    if (!by) {
        return;
    }
    u8 notice = 0;
    s16 time = 75;
    switch (kind->mKind) {
    case 1:
        switch (kind->mArg) {
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 0x32:
        case 0xA1:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
            if (!Base()->IsUndead()) {
                notice = 1;
            }
            break;
        case 0xA:
        case 0x34:
        case 0xA0:
        case 0xBF:
        case 0xC0:
            notice = 1;
            break;
        case 0xF0:
            if (Base()->IsUndead()) {
                notice = 1;
            }
            break;
        }
        break;
    case 2:
        switch (kind->mArg) {
        case 0x80:
        case 0x81:
        case 0x82:
            notice = 1;
            break;
        case 0x31:
            notice = 1;
            break;
        case 0x78:
        case 0x79:
            notice = 1;
            break;
        case 0x55:
            notice = 1;
            time = 120;
            break;
        case 0x7F:
            notice = 1;
            break;
        case 0x17:
        case 0x21:
        case 0x30:
        case 0x4A:
        case 0x7A:
        case 0x7B:
        case 0x7C:
        case 0x7D:
        case 0x7E:
        case 0x83:
        case 0x98:
            if (!Base()->IsUndead()) {
                notice = 1;
            }
            break;
        }
        break;
    }
    if (notice) {
        m474 = by->mId;
        m476 = time;
    }
}

void SCreature::ClearM474() {
    m474 = 0xFFFF;
}

// Tells the script whom it was helped by, once the timer runs out.
void SCreature::TickB08A8() {
    if (m474 == 0xFFFF) {
        return;
    }
    if (V150() || mType == 0x8012) {
        ClearM474();
        return;
    }
    if (!mZone || mFlags48) {
        ClearM474();
        return;
    }
    bool dying = AliveStateId() == 3;
    if (HasQueuedAction() || ActionId(this) == 2 || GetStatus()->mKind == 4 || (mHp <= 0 && !dying)) {
        ClearM474();
        return;
    }
    m476 -= mZone->mFrames;
    if (!dying && m476 <= 0) {
        SCreature* helper = mZone->Find(m474);
        if (helper) {
            void* self = helper->ScriptSelf();
            ScriptArgs2 args;
            if (!self) {
                HANG();
            }
            args.V()[0] = ScriptValue::Make(ScriptRawOf(self));
            CallMethod("onHelped", 1, (int)args.V());
        }
        ClearM474();
    }
}

void SCreature::ClearM478() {
    m478 = 0;
}

void SCreature::UpdateB0A80(int a) {
    int kind = ConditionKind(this);
    if (kind != m478) {
        switch (kind) {
        case 1:
            m478 = 1;
            mDangerTimer = (s16)a + 150;
            break;
        case 2:
            m478 = 2;
            mDangerTimer = (s16)a + 150;
            break;
        default:
            m478 = 0;
            break;
        }
    }
}

// Tells the script its HP is low, every 180 frames while it stays low.
void SCreature::TickB0B14() {
    if (m478 == 0) {
        return;
    }
    if (V150() || mType == 0x8012) {
        ClearM478();
        return;
    }
    if (!mZone || mFlags48) {
        return;
    }
    if (HasQueuedAction()) {
        return;
    }
    if (ActionId(this) == 2) {
        return;
    }
    if (mHp <= 0 || mParams.mSlots[2] == 4) {
        return;
    }
    s16& time = mDangerTimer;
    time -= mZone->mFrames;
    if (time <= 0) {
        CallMethod("onDangerHP", 0, 0);
        switch (ConditionKind(this)) {
        case 1:
            time = 180;
            break;
        case 2:
            time = 180;
            break;
        default:
            m478 = 0;
            break;
        }
    }
}

void SCreature::SetEventFlag58(u8 value) {
    if (ActionId(this) == 2) {
        CreatureEvent(this)->m58() = value;
    }
}

void SCreature::EventLeave(SCreature* who) {
    if (ActionId(this) == 2) {
        CreatureEvent(this)->Leave(who);
    }
}

void SCreature::CancelEvent() {
    if ((mActionStates.Cur() ? mActionStates.Cur()->GetId() : 0) == 2) {
        CreatureEvent(this)->Cancel();
    }
}

void SCreature::Run1(s8* p) {
    if (mEventLink.mScript == 0) {
        u16 id;
        u32 size;
        const char* text;
        text = mParams.SealText((const char*)((u32)p));
        mZone->Touch();
        size = strlen(text) + 1;
        id = mId;
        if (BeginHostMsg(0x1A7)) {
            HostWriteU16(id);
            HostWriteSize(size);
            HostWriteData((void*)text, size);
            EndHostMsg();
        }
#ifdef MODULE_SERVER
        gActingList.CreatureCall0((int)text, (s16)strlen(text), mId);
#endif
    }
}

void SCreature::StartTalk(s8* p, int arg) {
    ScriptObj* mgr;
    const char* text = mParams.SealText((const char*)((u32)p));
    if (ActionId(this) == 2) {
        mgr = (ScriptObj*)gScriptManager;
        CreatureEvent(this)->Start(mgr, (int)text, arg);
    } else {
        mEventLink.Start((ScriptObj*)gScriptManager, 0, (int)text, 0, arg);
    }
}

void SCreature::SayB0F10(s8* p) {
    if (mEventLink.mScript == 0) {
        u16 id;
        u32 size;
        const char* text;
        text = mParams.SealText((const char*)((u32)p));
        mZone->Touch();
        size = strlen(text) + 1;
        id = mId;
        if (BeginHostMsg(0x1AA)) {
            HostWriteU16(id);
            HostWriteSize(size);
            HostWriteData((void*)text, size);
            EndHostMsg();
        }
#ifdef MODULE_SERVER
        gActingList.CreatureCall2(mId);
        gActingList.CreatureCall0((int)text, (s16)strlen(text), mId);
#endif
    }
}

void SCreature::ClearSub1C0() {
    mEventLink.Reset();
}

void SCreature::SetPending1(const char* text) {
    fn_8001B72C(mPending1, text, 0x21);
}

s8* SCreature::Pending1() {
    return mPending1;
}

void SCreature::ClearB101C() {
    mPending1[0] = 0;
}

void SCreature::SetPending2(const char* text) {
    fn_8001B72C(mPending2, text, 0x21);
}

s8* SCreature::Pending2() {
    return mPending2;
}

void SCreature::ClearB1058() {
    mPending2[0] = 0;
}

void SCreature::PlayerName(char* out) {
#ifdef MODULE_SERVER
    SAccountPlayer* player;
    if ((mActionStates.Cur() ? mActionStates.Cur()->GetId() : 0) == 2 &&
        (player = CreatureEvent(this)->Player()) != 0) {
        strcpy(out, player->GetName());
    } else {
        strcpy(out, "\x81\x9C\x81\x9C\x81\x9C\x81\x9C\x81\x9C\x81\x9C");
    }
#else
    strcpy(out, FirstAccountPlayer()->GetName());
#endif
}

void SCreature::Run2(s8* p) {
#ifdef MODULE_SERVER
    u32 size;
    u16 id;
#else
    u16 id;
    u32 size;
#endif
    mZone->Touch();
    size = strlen((const char*)p) + 1;
    id = mId;
    if (BeginHostMsg(0x1B0)) {
        HostWriteU16(id);
        HostWriteSize(size);
        HostWriteData(p, size);
        EndHostMsg();
    }
}

extern s8* const gTextAskBusy;  // alone 0x5EE08 (unk_115184.cpp; placeholder)
extern s8* const gTextAskBusy2; // alone 0x5EE0C (placeholder)

// Another creature talks to this one: runs the script's onAsk (or
// onAskInvisible) as an event of both.
void SCreature::OnAsk(SCreature* asker) {
    if (CreatureEventId(asker) >= 10) {
        return;
    }
    if (CreatureEventId(this) > 10) {
        return;
    }
    if (CreatureEventId(this) == 10 && CreatureEvent(this)->mArg18() != 1) {
        return;
    }
    if (mHp <= 0) {
        return;
    }
    if (CanGuard()) {
        return;
    }
    if (mParams.mSlots[2] == 4) {
        Run2(gTextAskBusy);
        return;
    }
    if (mParams.mSlots[6] == 10) {
        Run2(gTextAskBusy2);
        return;
    }
    ScriptValue arg = ScriptValue::Make(ScriptRawOf(asker->ScriptSelf()));
    void* thread;
    if (asker->mParams.mSlots[3] == 5) {
        thread = StartOwnScript("onAskInvisible", 1, &arg);
    } else {
        thread = StartOwnScript("onAsk", 1, &arg);
    }
    if (!thread) {
        return;
    }
    if (CreatureEventId(this) < 10) {
        BindEvent(thread, asker);
        return;
    }
    if (!CreatureEvent(this)->Join((ScriptObj*)thread, asker)) {
        ScriptObjStop((ScriptObj*)thread);
        return;
    }
    asker->V144(thread, 10);
    CreatureEvent(asker)->Attach(this);
    HostSendEscaped((SPlayer*)asker);
    u16 id = mId;
    u16 askerId = asker->mId;
    if (BeginHostMsg(0x240)) {
        HostWriteU16(askerId);
        HostWriteU16(id);
        HostWriteS8(1);
        EndHostMsg();
    }
}

void SCreature::ListenWord(SCreature* speaker, int word) {
    if (mHp > 0) {
        void* str = ScriptWordNew((u8*)mZone + ZONE_INSTANCES, word);
        ScriptArgs2 args;
        args.V()[0] = ScriptValue::Make(ScriptRawOf(speaker->ScriptSelf()));
        args.V()[1] = ScriptValue::Make(ScriptRawOf(str));
        void* thread;
        if (speaker->mParams.mSlots[3] == 5) {
            thread = StartOwnScript("onListenWordInvisible", 2, args.V());
        } else {
            thread = StartOwnScript("onListenWord", 2, args.V());
        }
        if (thread) {
            ScriptCall11E7A0(str, (ScriptManager*)thread);
        } else {
            ScriptCall11E770((ScriptObject*)str);
        }
    }
}

void SCreature::SetFocused(u8 on, u8 b) {
    SetFocus(this, on);
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1AF)) {
        HostWriteU16(id);
        HostWriteS8(on);
        HostWriteS8(b);
        EndHostMsg();
    }
}

// Script events about another creature (placeholder names).
void SCreature::OnCalledForEnemy(SCreature* other) {
    if (GetStatus()->mState == 0x10 || GetStatus()->mState == 0x12) {
        GiftPrepare(this);
    }
    void* self = other->ScriptSelf();
    if (!self) {
        HANG();
    }
    ScriptValue arg = ScriptValue::Make(ScriptRawOf(self));
    CallMethod("onCalledForEnemy", 1, (int)&arg);
}

void SCreature::OnHearHandbell(SCreature* other) {
    if (GetStatus()->mState == 0x10 || GetStatus()->mState == 0x12) {
        GiftPrepare(this);
    }
    void* self = other->ScriptSelf();
    if (!self) {
        HANG();
    }
    ScriptValue arg = ScriptValue::Make(ScriptRawOf(self));
    CallMethod("onHearHandbell", 1, (int)&arg);
}

// A script wants to run an event on this creature with a priority; a
// running event with the same or a higher priority keeps going.
u8 SCreature::V144(void* thread, int priority) {
    OnEscaped();
    if (GetStatus()->mState == 0x10 || GetStatus()->mState == 0x12) {
        GiftPrepare(this);
    } else if (priority == 1 || priority == 100000) {
        GiftPrepare(this);
    }
    if (ActionId(this) == 2) {
        StateSCreatureEvent* event = CreatureEvent(this);
        ScriptObj* cur = event->GetScript();
        if (event->mArg() >= priority) {
            if (thread && cur != thread) {
                ScriptObjStop((ScriptObj*)thread);
            }
            return 0;
        }
        event->m14() = 1;
        if (cur && cur != thread) {
            ScriptObjStop(cur);
        }
    }
    if (m165) {
        EndActing(true);
    }
    CreatureEventBegin(this, 1);
    SetAction(new (this) StateSCreatureEvent(this, (ScriptRef*)thread, priority));
    return 1;
}

void SCreature::V148() {
    if (ActionId(this) == 2) {
        Escape();
    }
}

void SCreature::V14C() {
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1DE)) {
        HostWriteU16(id);
        HostWriteS8(0);
        EndHostMsg();
    }
    mEventLink.Reset();
    V148();
}

void SCreature::EventOpenQueue() {
    if (ActionId(this) != 2) {
        HANG();
    }
    CreatureEvent(this)->OpenQueue();
}

// Runs a script as an event of this creature and of player.
void SCreature::BindEvent(void* thread, SCreature* player) {
    if (!V144(thread, 10)) {
        HANG();
    }
    if (this != player && !player->V144(thread, 10)) {
        HANG();
    }
    CreatureEvent(this)->SetPlayer((SAccountPlayer*)player);
    HostSendEscaped((SPlayer*)player);
#ifdef MODULE_SERVER
    u16 id = mId;
    u16 playerId = player->mId;
#else
    u16 playerId;
    u16 id;
    id = mId;
    playerId = player->mId;
#endif
    if (BeginHostMsg(0x240)) {
        HostWriteU16(playerId);
        HostWriteU16(id);
        HostWriteS8(0);
        EndHostMsg();
    }
}

// The same for a gift (obj) from player (placeholder name).
void SCreature::BindGiftEvent(void* thread, SCreature* player, u16 obj, int arg) {
    if (!V144(thread, 10)) {
        HANG();
    }
    if (this != player && !player->StartGiftEvent(thread, obj, arg)) {
        HANG();
    }
    CreatureEvent(this)->SetPlayer((SAccountPlayer*)player);
    HostSendEscaped((SPlayer*)player);
#ifdef MODULE_SERVER
    u16 id = mId;
    u16 playerId = player->mId;
    u16 pid;
#else
    u16 pid;
    u16 playerId;
    u16 id;
    id = mId;
    playerId = player->mId;
#endif
    if (BeginHostMsg(0x240)) {
        HostWriteU16(playerId);
        HostWriteU16(id);
        HostWriteS8(0);
        EndHostMsg();
    }
    player->mZone->Touch();
    pid = player->mId;
    if (BeginHostMsg(0x1DD)) {
        HostWriteU16(pid);
        HostWriteS8(1);
        EndHostMsg();
    }
}

void SCreature::EventSetPlayer(int unused, SCreature* player) {
    if (ActionId(this) != 2) {
        HANG();
    }
    if (ActionId(player) != 2) {
        HANG();
    }
    CreatureEvent(this)->SetPlayer((SAccountPlayer*)player);
}

u8 SCreature::StartGiftEvent(void* thread, u16 obj, int arg) {
    if (mType != 0x8011) {
        HANG();
    }
    if (V144(thread, 10)) {
        StateSCreatureEvent* e = CreatureEvent(this);
        e->GiftObjRef() = obj;
        e->mArg5C() = arg;
        return 1;
    }
    return 0;
}

void SCreature::EventSetFlag14() {
    if (ActionId(this) != 2) {
        HANG();
    }
    CreatureEvent(this)->m14() = 1;
}

StateSCreatureEvent* CreatureEvent(SCreature* creature) {
    return (StateSCreatureEvent*)ActionStateSCreature::Expect(&creature->mActionStates, 2);
}

int CreatureEventId(SCreature* creature) {
    if (ActionId(creature) != 2) {
        return 0;
    }
    return CreatureEvent(creature)->mArg();
}

ScriptValue SCreature::CallMethod(const char* name, int a, int b) {
    if (!mZone) {
        HANG();
    }
#ifdef MODULE_SERVER
    return ((AmeThreadArray*)((u8*)mZone + 0x23FA4))->CallMember((ScriptInstance*)ScriptSelf(), name, a, (ScriptValue*)b);
#else
    return ((AmeThreadArray*)((u8*)mZone + 0x23F64))->CallMember((ScriptInstance*)ScriptSelf(), name, a, (ScriptValue*)b);
#endif
}

void* SCreature::StartOwnScript(const char* name, int argc, ScriptValue* args) {
    if (!mZone) {
        HANG();
    }
#ifdef MODULE_SERVER
    return ScriptCreate((u8*)mZone + 0x23FA4, (const char*)ScriptSelf(), (char*)name, argc, args);
#else
    return ScriptCreate((u8*)mZone + 0x23F64, (const char*)ScriptSelf(), (char*)name, argc, args);
#endif
}

void SCreature::EventClearScript() {
    if (ActionId(this) == 2) {
        CreatureEvent(this)->ClearScript();
    }
}

struct ScriptObject;
void SetScriptSlot(ScriptObject* obj, int index, ScriptValue value);
void SetScriptElement(ScriptObject* obj, int index, ScriptValue value);

static inline void SetSlotRaw(ScriptObject* obj, int i, int raw) {
    SetScriptSlot(obj, i, ScriptValue::Make(raw));
}

static inline void SetElementRaw(ScriptObject* obj, int i, int raw) {
    SetScriptElement(obj, i, ScriptValue::Make(raw));
}

// A creature found near another, and how far off it is.
struct NearEntry {
    SCreature* mCreature;
    f32 mDistance;
};

// The creatures within range of c that pred accepts, nearest first (at most
// 40), into a script array (World13839C and others; placeholder).
void CollectNear(SCreature* c, ScriptObject* out, u8 (*pred)(SCreature*, SCreature*), f32 range) {
    int n;
    NearEntry list[CAMERA_SLOTS];
    Camera* area = (Camera*)c->mZone;
    Vec2 pos;
    pos.x = c->mPos.x;
    n = 0;
    pos.y = c->mPos.y;
    CreatureIter it = AreaCreatures(area);
    for (; it.mCur < it.mEnd; it.Next()) {
        SCreature* other = (SCreature*)*it.mCur;
        if (other->mType == 0x8012 && other->AliveStateId() == 2) {
            continue;
        }
        if (!pred(c, other)) {
            continue;
        }
        f32 ra = c->Base()->mRadius;
        f32 rb = other->Base()->mRadius;
        f32 d = fn_8000874C(&pos, &other->mPos.x) - ra - rb;
        if (d > range) {
            continue;
        }
        int j;
        for (j = 0; j < n; j++) {
            if (d < list[j].mDistance) {
                for (int k = n; k > j; k--) {
                    list[k].mCreature = list[k - 1].mCreature;
                    list[k].mDistance = list[k - 1].mDistance;
                }
                break;
            }
        }
        n++;
        list[j].mCreature = other;
        list[j].mDistance = d;
    }
    if (n > 40) {
        n = 40;
    }
    SetSlotRaw(out, 0, (n << 2) | 1);
    for (int i = 0; i < n; i++) {
        SetScriptElement(out, i, ScriptValue::Make(ScriptRawOf(list[i].mCreature->ScriptSelf())));
    }
}

u8 SameSideCb(SCreature* a, SCreature* b) {
    return SameSide(a->Base(), b->Base());
}

int OtherSideCb(SCreature* a, SCreature* b) {
    return SameSide(a->Base(), b->Base()) ? 0 : 1;
}

u8 FriendCb(SCreature* a, SCreature* b) {
    return a->IsFriendOf(b);
}

u8 SCreature::HasAllyWithin(f32 range) {
    for (CreatureIter it = AreaCreatures((Camera*)mZone); it.mCur < it.mEnd; it.Next()) {
        CCreature* c = *it.mCur;
        if (SameSide(Base(), c) && ReachDistance(Base(), c) <= range) {
            return 1;
        }
    }
    return 0;
}

void* MoveAlgorithm::operator new(u32 size, SCreature* owner) {
    if (size > 0x60) {
        HANG();
    }
    if ((u8*)owner->mMove != owner->mMoveBufA) {
        return owner->mMoveBufA;
    }
    return owner->mMoveBufB;
}

void SCreature::SetMark(const Vec2* pos) {
    mMark = *pos;
    mMarkTime = 300;
}

u8 SCreature::GetMark(Vec2* out) const {
    if (mMarkTime == 0) {
        return 0;
    }
    *out = mMark;
    return 1;
}

void SCreature::SetFlag23x4(u8 on) {
    if (on) {
        mFlags23 |= 4;
    } else {
        mFlags23 &= ~4;
    }
    mZone->Touch();
    u16 id = mId;
    if (BeginHostMsg(0x1E5)) {
        HostWriteU16(id);
        HostWriteS8(on);
        EndHostMsg();
    }
}

int SCreature::AttackAmount(SCreature* target, u8 clamp) {
    Phenomenon* p = (Phenomenon*)MakeAttack(0, 1, 0, 1);
    p->mTarget = target;
    int amount = p->GetAmount(clamp != 0);
    delete p;
    return amount;
}

int SCreature::AmountOf(Phenomenon* p, SCreature* by, int clamp) {
    p->mTarget = this;
    p->mSource = by;
    int c = clamp != 0;
    return p->GetAmount(c);
}

int SCreature::WouldReceive(SCreature* by, int technique, Phenomenon* p, int flag) {
    p->mSource = by;
    p->mTarget = this;
    if (flag == 1 && TechniqueC14C(technique) && mParams.mSlots[0xC] != 0x21) {
        return 0;
    }
    return AmountOf(p, by, flag);
}

void SCreature::PsCancelEvent(const CreatureMsg* msg) {
    CancelEvent();
}

void SCreature::PsEventLeave(const CreatureMsg* msg) {
    EventLeave(ToAccountPlayer(mZone->Find(*(const u16*)&msg->mArg)));
}

void SCreature::PsTurnTo(const CreatureMsg* msg) {
    TurnTo(*(const u16*)&msg->mArg);
}

void SCreature::OnOutGenConnectHands(const CreatureMsg* msg) {
    SAccountPlayer* player = ToAccountPlayer(mZone->Find(*(const u16*)&msg->mArg));
    ScriptValue v = ScriptValue::Make(ScriptRawOf(player->ScriptSelf()));
    StartEventScript(player, "onOutGenConnectHands", 1, &v);
}

// The emote message (0x1E0).
static inline void SendEmote(SCreature* c, const CreatureMsg* msg, s16 time) {
#ifdef MODULE_SERVER
    u16 id = c->mId;
    s8 kind = *(const s8*)&msg->mArg;
#else
    s8 kind = *(const s8*)&msg->mArg;
    u16 id = c->mId;
#endif
    if (BeginHostMsg(0x1E0)) {
        HostWriteU16(id);
        HostWriteS8(kind);
        HostWriteS16(time);
        EndHostMsg();
    }
}

void SCreature::PsEmote(const CreatureMsg* msg) {
    int time;
    s8 k = *(const s8*)&msg->mArg;
    if (k >= 21) {
        HANG();
    }
    switch (k) {
    case 15:
        time = 10;
        break;
    case 16:
        time = 45;
        break;
    case 17:
        time = 10;
        break;
    default:
        time = 30;
        break;
    }
    mZone->Touch();
    SendEmote(this, msg, time);
}

void SCreature::PsSetHp(const CreatureMsg* msg) {
    if (mHp > 0) {
        SetHp(msg->mArg);
        mZone->Touch();
#ifdef MODULE_SERVER
        s16 hp;
        u16 id;
#else
        u16 id;
        s16 hp;
#endif
        hp = mHp;
        id = mId;
        if (BeginHostMsg(0x1F9)) {
            HostWriteU16(id);
            HostWriteS16(hp);
            EndHostMsg();
        }
    }
}

void SCreature::KillByClient(const CreatureMsg* msg) {
    ClientRecord* client;
    s16 power;
    ClientRecord* cur;
    power = msg->mArg;
    cur = gCurClient;
    client = cur;
    while (mHp > 0) {
        Damage(client->mPlayer, 999, power, 0, 1);
    }
}

void SCreature::PsSetFlag22x4(const CreatureMsg* msg) {
    if (*(const s8*)&msg->mArg) {
        mFlags22 |= 4;
    } else {
        mFlags22 &= ~4;
    }
    mZone->Touch();
#ifdef MODULE_SERVER
    s8 on;
    u16 id;
#else
    u16 id;
    s8 on;
#endif
    on = *(const s8*)&msg->mArg;
    id = mId;
    if (BeginHostMsg(0x194)) {
        HostWriteU16(id);
        HostWriteS8(on);
        EndHostMsg();
    }
}

void SCreature::SetScriptClass(const CreatureMsg* msg) {
    void* cls = FindScriptClass(&gScriptClasses, (const char*)&msg->mArg);
    if (!cls) {
        HANG();
    }
    ScriptInit(ScriptSelf(), cls, this);
}

void SCreature::PsNop(const CreatureMsg* msg) {
}

#ifdef MODULE_SERVER
inline u8 SetBaseValue(void* p, int max, int delta) {
    int v = *(u8*)p + delta;
    if (delta < 0) {
        if (v < 1) {
            v = 1;
        }
    } else if (v > (u8)max) {
        v = (u8)max;
    }
    *(u8*)p = v;
    return *(u8*)p;
}
#endif
