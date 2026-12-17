#ifndef GAME_SCREATURE_H
#define GAME_SCREATURE_H

#include "game/CCreature.h"
#include "game/TState.h"
#include "game/BindList.h"
#include "game/TState2.h"
#include "game/Angle.h"
#include "game/FrameTimer.h"
#include "game/SItem.h"
#include "game/ObjArray.h"
#include "game/ScriptVM.h"
#include "game/ZoneSound.h"
#include "game/Camera.h"

#ifndef HANG
#define HANG() while (true) {}
#endif

class SCreature;
class SAccountPlayer;
class SZone;
class Phenomenon;
struct ScriptValue;
struct ScriptObj;
struct PhenomenonResult;

extern const char* gCitizenNames[0x26C]; // (SCreature::GetName)

class ActionStateSCreature;
class AliveStateSCreature;

// Runs one kind of a host creature's states (SCreature+0x244: action,
// +0x258: life). New states are built in whichever of the two buffers the
// current state is not using. The vtable pointer is at +0x10. The SCreature
// specialization of TStateHandlerExtBuf (StateCCP.h), with its own member
// names. Placeholder field names.
template <class T>
class TStateHandlerExtBuf;
template <>
class TStateHandlerExtBuf<SCreature> {
public:
    TStateHandlerExtBuf() : mCurrent(0), mOwner(0) {}
    ~TStateHandlerExtBuf() {}

    /* 0x00 */ TState<SCreature>* mCurrent;
    /* 0x04 */ SCreature* mOwner;
    /* 0x08 */ u8* mBufA;
    /* 0x0C */ u8* mBufB;
    /* 0x10 */ // vtable
    virtual TState<SCreature>* Get() { return mCurrent; } // slot 0x08 (alone fn_2_B2910)
};

// The two handlers (no overrides; their own vtables and type names).
#define SCREATURE_STATE_HANDLER(Name, S)                                   \
    class Name : public TStateHandlerExtBuf<SCreature> {                   \
    public:                                                                \
        S* Cur() const { return (S*)mCurrent; }                            \
        S* Current() { return (S*)Get(); }                                 \
        /* Exits the current state and enters s (SetAction, SetAliveState). */ \
        void Change(S* s) {                                                \
            if (s && mCurrent == (TState<SCreature>*)s) {                                 \
                HANG();                                                    \
            }                                                              \
            if (mCurrent) {                                                \
                mCurrent->Exit(mOwner);                                    \
            }                                                              \
            mCurrent = (TState<SCreature>*)s;                                   \
            if (mCurrent) {                                                \
                mCurrent->Enter(mOwner);                                   \
            }                                                              \
        }                                                                  \
        /* The buffer not in use (size: at most the buffers' size). */     \
        u8* FreeBuffer(u32 size) {                                         \
            if (size > (u32)(mBufB - mBufA)) {                             \
                HANG();                                                    \
            }                                                              \
            if (mCurrent != (TState<SCreature>*)mBufA) {                   \
                return mBufA;                                              \
            }                                                              \
            return mBufB;                                                  \
        }                                                                  \
    }
SCREATURE_STATE_HANDLER(ActionStateSCreatureHandler, ActionStateSCreature);
SCREATURE_STATE_HANDLER(AliveStateSCreatureHandler, AliveStateSCreature);

// A host creature's life state (SCreature+0x258; AliveStateSCreature*.cpp).
// Placeholder names.
class AliveStateSCreature : public TState<SCreature> {
public:
    // Built in the owner's free life-state buffer (unk_0DA074.cpp).
    static void* operator new(u32 size, SCreature* owner);
    // The current state, which must have the given ID.
    static AliveStateSCreature* Expect(AliveStateSCreatureHandler* machine, int id);

    virtual int GetId(); // slot 0x14: 2 = HP zero, 3 = reviving (placeholder)
};

// A host creature's conditions (SCreature+0x16C; SCondition.cpp): how long
// each slot's condition lasts, and the field effect's strength. Parameter
// indices 13-15 are STR, AGI and INT. Placeholder names.
struct SCondition : public Condition {
    SCondition(SCreature* owner); // fn_2_CB340
    void ResetTimes();                                // fn_2_CB3A0
    void ClearAll();                                  // fn_2_CB3CC
    void Update();                                    // fn_2_CB430: counts the timers down
    void TickCB53C();                                 // fn_2_CB53C
    void Tick(s16* time);                             // fn_2_CB5B4
    void CountDown(int slot, s16 frames);             // fn_2_CB5EC
    void TickLasting(void* out);                      // fn_2_CB664: the poison damage
    int AddTemporary(int id, s16 time, int amount);   // fn_2_CB82C: nonzero on failure
    void Clear(int id);                               // fn_2_CB9A8
    int Add00(s16 time);                              // fn_2_CBA08
    int Add01(s16 time);                              // fn_2_CBA44
    int Add02(s16 time);                              // fn_2_CBA80
    int Add03(s16 time);                              // fn_2_CBABC
    int Add04(s16 time);                              // fn_2_CBAF8
    int Add05(s16 time);                              // fn_2_CBB4C
    int Add17(s16 time);                              // fn_2_CBB74
    int Add06(s16 time);                              // fn_2_CBBB0
    int Add07(s16 time);                              // fn_2_CBBEC
    int Add08(s16 time);                              // fn_2_CBC14
    int AddSeal(s16 time);                            // fn_2_CBC3C: condition 9
    int Add0A(s16 time);                              // fn_2_CBC78
    int Add0B(s16 time);                              // fn_2_CBCB4
    int Add0C(s16 time);                              // fn_2_CBD08
    int Add10(s16 time);                              // fn_2_CBD5C
    int Add11(s16 time);                              // fn_2_CBD98
    int Add12(s16 time);                              // fn_2_CBDD4
    int Add18(s16 time);                              // fn_2_CBE10
    int Add19(s16 time);                              // fn_2_CBE38
    void SetField(int id, s8 a, s8 b);                // fn_2_CBE60
    u8 TryPanic();                                    // fn_2_CBF04
    int Start(int id, s16 time);                      // fn_2_CBF58
    int AddParam(int param, s16 time, int amount);    // fn_2_CBFB8
    void Show(s8 id) const;                           // fn_2_CC0B8
    void ShowEnd(int id) const;                             // fn_2_CC13C
    void ShowCC1C0();                                 // fn_2_CC1C0
    void Save(class mpsStream* stream);               // fn_2_CC224
    void Load(class mpsStream* stream);               // fn_2_CC2A8

    s8& Param(int i) {
        if (i < 13 || i > 15) {
            HANG();
        }
        return ((s8*)mParams - 13)[i];
    }

    virtual void OnAdd(int id);    // fn_2_CC330
    virtual void OnRemove(int id); // fn_2_CC374

    /* 0x2C */ SCreature* mOwner;
    /* 0x30 */ s16 mTimes[0x11]; // frames left per slot (0x7FFF: lasting)
    /* 0x52 */ s8 mField; // placeholder
    /* 0x53 */ u8 unk53;
};

// Who acts and on whom (a host action state's +0x4). Placeholder names.
struct ActionKey {
    /* 0x0 */ u16 mActorId;
    /* 0x2 */ u16 mTargetId; // 0xFFFF: none
    /* 0x4 */ int mKind; // what the action is (6: guard)
    /* 0x8 */ int mArg;
};

// A pair of IDs a monster remembers (SMonster+0x486/0x48A). Placeholder.
struct IdPair {
    u16 a;
    u16 b;
};
inline bool operator==(const IdPair& x, const IdPair& y) {
    return x.a == y.a && x.b == y.b;
}

// The zone's turn queue of actions (SZone+0x2D6D4/0x2D714): a list of
// slots from a fixed pool (0x30 in alone, 0x41 in the server, one per
// object-table slot). Placeholder names.
extern "C" void* memset(void* dst, int c, unsigned long n);
struct ActionSlot {
    ActionSlot() { mUsed = 0; }
    ~ActionSlot() {
        mUsed = 0;
        mNext = 0;
    }
    /* 0x0 */ ActionSlot* mNext;
    /* 0x4 */ s8 mUsed;
    /* 0x6 */ IdPair mPair;
};

// The slot pool and its list (placeholder).
struct ActionSlotList {
#ifdef MODULE_SERVER
    enum { SLOT_MAX = 0x41 };
#else
    enum { SLOT_MAX = 0x30 };
#endif
    ActionSlotList() {
        mHead = 0;
        memset(mSlots, 0, sizeof(mSlots));
    }

    /* 0x0 */ ActionSlot* mHead;
    /* 0x4 */ ActionSlot mSlots[SLOT_MAX];
};

struct SActionQueue : public ActionSlotList {
    void Add(ActionKey* key);                      // fn_2_CA0BC
    void AddFor(ActionKey* key, IdPair* pair);     // fn_2_CA198
    u8 IsTurn(ActionKey* key);                     // fn_2_CA2BC
    u8 Has(u16 id);                                // fn_2_CA514 (placeholder)
    void Remove(IdPair* pair);                     // fn_2_CA420 (placeholder)
};

// A map and an entry point in it (placeholder names).
struct ZonePoint {
    ZonePoint() {}
    ~ZonePoint() {}
    /* 0x0 */ s16 mMap; // -1: none
    /* 0x2 */ u16 mEntry;
};

// A pending zone change of a creature (SCreature+0x460). Placeholder names.
struct ZoneJump {
    /* 0x00 */ u16 mId;
    /* 0x04 */ int mMap;
    /* 0x08 */ int m8;
    /* 0x0C */ int mKind; // 2, 3
    /* 0x10 */ u16 mEntry;
};

#include "game/Zone.h"

// The zone's timer of its script values (unk_106A78.cpp; SZone+0x4E0,
// placeholder).
struct ZoneTask {
    ZoneTask(SZone* zone); // fn_2_106A78
    u8 unk0[0x2C];
};

// The zone's script instance (AmeInstance_2.cpp; placeholder).
struct AmeZone {
    AmeZone();                                     // fn_2_11EBF0
    void Init(ScriptClass* cls, SZone* zone);      // fn_2_11EC60
    u8 unk0[0x9C];
};

class AmeThread;
class AmeInstance;

// The zone's script instances: a TObjArray<AmeInstance> and its cells
// (AmeInstance_2.cpp; placeholder).
struct AmeInstanceArray {
    void Setup();   // fn_2_11ED80
    void Release(); // fn_2_11EDEC
    /* 0x00 */ TObjArray<AmeInstance> mArray;
    /* 0x1C */ u8 mCells[0x185C - 0x1C];
};

// A zone colour, zeroed at first (placeholder).
struct ZoneColor {
    ZoneColor() : r(0), g(0), b(0), a(0) {}
    u8 r, g, b, a;
};

// An entry of the zone's table at the end (SZone+0x2D91C; placeholder).
struct ZoneSlot {
    /* 0x0 */ u16 mId; // 0xFFFF: free
    /* 0x2 */ u8 mOn;  // SlotOn / OnTimer
    /* 0x4 */ f32 mTime;
};

// A zone event slot (SZone+0x2D1D4; placeholder).
struct ZoneEvent {
    ZoneEvent() { Init(0); }
    void Init(SZone* zone); // fn_2_10DBD4
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ u16 mId; // 0xFFFF: free
    /* 0x06 */ u8 unk6[0x50 - 0x6];
};

// The zone a host creature is in (SZone.cpp). Placeholder names.
class SZone : public Zone {
public:
    struct FilterObj; // a Collect predicate (PhenomenonTransform defines it)
    u8 GetWarpPos(int model, Vec2* out); // fn_2_10335C: 5 tries for a free spot
    SCreature* Find(u16 id);               // fn_2_103EFC
    // Calls a zone script event (alone 0x103108; placeholder).
    ScriptObj* CallScript(const char* name, int count, ScriptValue* args, int mode);
    void* FindObject(u16 id);              // fn_2_103FA8 (placeholder)
    SCreature* FindCreature(u16 id);       // fn_2_103F58 (placeholder)
    void RemoveCreature(SCreature* c);    // fn_2_10324C: when it is destroyed (placeholder)
    void Touch();                          // fn_2_A341C (unk_0A3084.cpp; placeholder)
    u32 PlayerAverage();                   // fn_2_105758: the players' average of fn_2_A3E6C (placeholder)
    // Where a jump out of the zone leads (the zone script's answer).
    void GetJumpOutPoint(struct ZonePoint* out); // fn_2_105938 (placeholder)
    u8 CanJumpOut();                              // fn_2_105998 (placeholder)
    bool IsFull();                         // fn_2_20D24: 30 creatures (placeholder)
    bool IsFreeSpot(Vec2* pos, int a, f32 size); // fn_2_2015C (placeholder)
    // The zone's map (placeholder).
#ifdef MODULE_SERVER
    int MapId() { return *(int*)((u8*)this + 0x104); }
#else
    int MapId() { return *(int*)((u8*)this + 0xC0); }
#endif
    // The zone's script image (placeholder).
#ifdef MODULE_SERVER
    void* ScriptImage() { return (u8*)this + 0x580; }
#else
    void* ScriptImage() { return (u8*)this + 0x540; }
#endif
    // Creates a creature of a script class at a position (placeholder).
    SCreature* Spawn(struct ScriptClass* cls, int kind, int a, int b, f32 x, f32 y); // fn_2_10349C
#ifdef MODULE_SERVER
    SActionQueue* Actions() { return (SActionQueue*)((u8*)this + 0x2D714); }
#else
    SActionQueue* Actions() { return (SActionQueue*)((u8*)this + 0x2D6D4); }
#endif

    // SZone.cpp (placeholders).
    static void* operator new(u32 size); // from the zone pool
    void Free();                          // back to the pool (not while loading)
    void ResetFrames();
    void Load();
    void LoadScript(u8* data);            // the zone script class "MyZone"
    void OnDiscLoaded();
    // The creatures here that pass test, sorted by order (either may be 0).
    ZoneTable Collect(struct CreaturePredicate* test, struct CreatureOrder* order);
    void Update();                        // each frame
    void OnTimer(u16 id);                 // the m534 timer ran out (placeholder)
    u8 CheckEnding();                     // the end of Update: the game ended (placeholder)
    struct ZoneEntry GetEnding();        // the ScenarioDevil script ending zone
    void Update1017BC();
    void ReleaseScript();
    ScriptValue CallMethod(const char* name, int argc, ScriptValue* args);
    ScriptValue CallClassMethod(const char* cls, const char* name, int argc, ScriptValue* args);
    void* StartScript(const char* name, int argc, ScriptValue* args);
    // Creates a creature of a script class at x, y: table 0-3 picks the
    // creature table id is looked up in (placeholder).
    SCreature* FindLinked(int table, void* cls, int id, int a, int b, f32 x, f32 y); // fn_2_10382C (placeholder)
    void* FindScriptOf(int table, void* cls, int id, int a, int b, f32 x, f32 y);    // its script object
    // Sets up a new creature of cls at x, y and starts its scripts (fn_2_103934; placeholder).
    SCreature* SetUpCreature(SCreature* c, void* cls, int dir, int noWarp, f32 x, f32 y);
    void AddCreature(SCreature* c, const Vec2* pos); // fn_2_10315C (placeholder)
    void* CreateScript0(void* cls, int id, int a, int b, f32 x, f32 y);
    void* CreateScript1(void* cls, int id, int a, int b, f32 x, f32 y);
    void* CreateScript2(void* cls, int id, int a, int b, f32 x, f32 y);
    void* CreateScript3(void* cls, int id, int a, int b, f32 x, f32 y);
    // The same at a spot picked for entry (placeholders).
    void* CreateScriptAt0(void* cls, int id, int a, u16 entry, int b);
    void* CreateScriptAt1(void* cls, int id, int a, u16 entry, int b);
    void* CreateScriptAt2(void* cls, int id, int a, u16 entry, int b);
    void* CreateScriptAt3(void* cls, int id, int a, u16 entry, int b);
    void* CreateScriptAt(int table, void* cls, int id, int a, u16 entry, int b); // fn_2_103AB0
    u8 PickPos(int id, u16 entry, int flag, Vec2* out);                       // fn_2_1032B4 (placeholder)
    Vec2 PlaceAt(struct PlaceObject* obj, int point); // a free spot at a field point
    Vec2 Place(struct PlaceObject* obj, const Vec2* pos);
    SAccountPlayer* FindPlayerIdle(u16 id);
    SAccountPlayer* FindPlayerHere(u16 id);
    void Start();
    void Activate();
    void Deactivate();
    void Lock();
    void Unlock();
    void SetFlag538();
    void StartTask(int mode, void* obj); // mTask runs a script object
    u8 HasEvent();
    SCreature* CreateBox(int dir, Vec2* pos, int arg); // a BoxUnstable (placeholder)
    void* CreateAtEntry(void* cls, int id, int dir, u16 entry, int a, int b, int c);
    // The zone events by ID (placeholders).
    u8 SetEvent(s16 id, u16 a, s16 b);             // the event or a free slot
    u8 AddEventEntry(int id, struct ScriptClass* cls, int kind, u16 weight);
    void AdvanceEvent(int id, int n);
    SCreature* SpawnRandom(const Vec2* pos, int b); // from a random ready event
    void StepEvent(int id, int n);
    void RewindEvent(int id);
    int EventAverage();                            // server only (placeholder)
    int CountPlayers();                            // server only: the players online
    // Batch 13 (placeholders).
    bool CanSleep();                      // fn_2_10412C: no player in it, not locked
    void Sleep();                         // fn_2_1041BC: mState = kStateSleeping
    void PlacePlayers(SCreature** creatures, int count); // fn_2_10426C: onPlacePlayers
    // Players entering: the zone script `name`, or the jailbreak capture.
    void EnterPlayers(SCreature** creatures, int count, int arg, u8 script, const char* name); // fn_2_104310
    void LeaveHero(SCreature* hero);      // fn_2_10443C: onLeaveHero
    void Send282(u16 a, int b, int c);    // fn_2_1044B8 (message 0x282)
    void Send283();                       // fn_2_104550 (message 0x283)
    void GenEvent(SCreature* by, u16 kind, u8 own); // fn_2_104598: onGenEvent
    void Search(SCreature* c, int point); // onSearch at a field point
    void ReleasePlayers(int a, int b);    // fn_2_104768 (message 0x1D2)
    void PlacePlayersAt(u16 entry);       // each player at a spot of an entry
    // Camera messages 0x286-0x299 (placeholders; the server has 0x295-0x299).
    void Send286(int on);                 // fn_2_104910: creature flag 0x20 at +0x21
    void Send287(int on, SCreature* except); // fn_2_1049FC
    void Send288(struct Vec3* a, struct Vec3* b, f32 f); // fn_2_104B0C
    void Send289(struct Vec3* pos, u32 a, u32 b);
    void Send28A(struct Vec3* pos, u32 a, u32 b);
    void Send28B(SCreature* c, u32 a, u32 b);
    void Send28C(u32 a, u32 b);
    void Send28D(f32 f, u32 a, u32 b);
    void Send28E(u32 a, u32 b);
    void Send28F(f32 f, u32 a, u32 b);
    void Send290(u32 a, u32 b);
    void Send291(f32 f, u32 a, u32 b);
    void Send292(f32 f);
    void Send293(struct Vec3* pos, f32 f1, f32 f2, f32 f3, u32 a, u32 b);
    void Send294(u32 a, u32 b);
    void Send295(struct Vec3* pos);
    void Send296(f32 f);
    void Send297(u32 a, u32 b);
    void Send298(f32 f);
    void Send299(int on);
    // Client messages 0x166 (debugScript<n>) and 0x167 (onOpenDebugMenu).
    void PsDebugScript(const struct CreatureMsg* msg);   // fn_2_10581C
    void PsOpenDebugMenu(const struct CreatureMsg* msg); // fn_2_1058CC

    // mState values.
    enum {
        kStateNew = 0,      // just built
        kStateLoading = 1,  // Load: the zone's files are loading
        kStateLoaded = 2,   // OnDiscLoaded
        kStateRunning = 3,  // Start: the zone (and its script) runs
        kStateSleeping = 4, // Sleep: stopped while no player is in it
    };

    // The zone's script instance and threads (placeholders).
#ifdef MODULE_SERVER
    void* ScriptSelf() { return (u8*)this + 0x226AC; }
    void* Threads() { return (u8*)this + 0x23FA4; }
    struct ZoneEvent* Events() { return (struct ZoneEvent*)((u8*)this + 0x2D214); }
    u16 EventId(int i) { return *(u16*)((u8*)this + i * 0x50 + 0x2D218); }
#else
    void* ScriptSelf() { return (u8*)this + 0x2266C; }
    void* Threads() { return (u8*)this + 0x23F64; }
    struct ZoneEvent* Events() { return (struct ZoneEvent*)((u8*)this + 0x2D1D4); }
    u16 EventId(int i) { return *(u16*)((u8*)this + i * 0x50 + 0x2D1D8); }
#endif

    // The constructor (alone fn_2_1024D4, server fn_4_58D4C) and its
    // second half; the destructor is the only virtual (alone fn_2_102914).
    SZone(int map);
    void Init(int map);
    void SetFlag2D190(int on);               // message 0x2B6
    void SetFlag2D191(int on);               // message 0x2B7
    void SetColors01(const ZoneColor* a, const ZoneColor* b, int time); // message 0x2B8
    void SetColors23(const ZoneColor* a, const ZoneColor* b, int time); // message 0x2B9
    void RestoreColors01(int time);          // from mColor4/5
    void RestoreColors23(int time);          // from mColor6/7
    void SetFog(s16 time, const ZoneColor* color, u8 x); // message 0x2AA (placeholder)
    void ResetSlots();                       // fn_2_105E84
    ZoneSlot* FindSlot(u16 id);              // the slot of id or a free one
    void SlotOn(u16 id, int turn, int b, u32 time); // message 0x27A
    void SlotsOn(u16 a, u16 b, u16 c, u16 d, u16 e); // message 0x27B
    u8 SetTimer(u16 id, s16 frames);         // OnTimer after frames
    void ToggleSlot(u16 id);
    void SwapSlots(u16 on, u16 off);         // message 0x27D
    void SetSlotTime(u16 id, f32 time);      // message 0x27E
    void Send27F(f32 f);                     // alone only
    void SendSlots();                        // the slots again
    SCreature* SpawnObject(void* cls, int kind, int dir, f32 x, f32 y); // alone only (placeholder)
    void DropPlayer(SAccountPlayer* player); // alone fn_2_106954 (placeholder)
    static void operator delete(void* p) { ((SZone*)p)->Free(); }

    /* 0x4D0 / 0x510 */ int mState; // kState* (placeholder names)
    /* 0x4D4 / 0x514 */ int unk4D4; // GetModeFrameCount at Init
    /* 0x4D8 / 0x518 */ int mFrames; // frames this tick (placeholder)
    /* 0x4DC / 0x51C */ u32 mFrameStart; // GetModeFrameCount at ResetFrames
    /* 0x4E0 / 0x520 */ ZoneTask mTask;
    /* 0x50C / 0x54C */ u16 m50C;
    /* 0x50E / 0x54E */ ZoneColor mColor0; // unk_107200.cpp sets 4-7
    /* 0x512 / 0x552 */ ZoneColor mColor1;
    /* 0x516 / 0x556 */ ZoneColor mColor2;
    /* 0x51A / 0x55A */ ZoneColor mColor3;
    /* 0x51E / 0x55E */ ZoneColor mColor4;
    /* 0x522 / 0x562 */ ZoneColor mColor5;
    /* 0x526 / 0x566 */ ZoneColor mColor6;
    /* 0x52A / 0x56A */ ZoneColor mColor7;
    /* 0x52E / 0x56E */ ZoneColor mColor8;
    /* 0x532 / 0x572 */ s16 mLocks; // Lock/Unlock (placeholder)
    /* 0x534 / 0x574 */ u16 m534;
    /* 0x536 / 0x576 */ s16 m536; // the m534 timer (frames left)
    /* 0x538 / 0x578 */ u8 m538;
    /* 0x539 / 0x579 */ u8 m539;
    /* 0x53A / 0x57A */ u8 m53A;
    /* 0x53B / 0x57B */ u8 m53B;
    /* 0x53C / 0x57C */ u8 m53C;
    /* 0x540 / 0x580 */ class ScriptImage mImage;
    /* 0x266C / 0x26AC */ u8 mScriptBuffer[0x20000];
    /* 0x2266C / 0x226AC */ AmeZone mScript;
    /* 0x22708 / 0x22748 */ AmeInstanceArray mInstances;
    /* 0x23F64 / 0x23FA4 */ AmeThreadArray mThreads;
    /* 0x2D190 / 0x2D1D0 */ s8 m2D190;
    /* 0x2D191 / 0x2D1D1 */ s8 m2D191;
    /* 0x2D192 / 0x2D1D2 */ u8 unk2D192[2];
    /* 0x2D194 / 0x2D1D4 */ ZoneSound mSound;
    /* 0x2D1D4 / 0x2D214 */ ZoneEvent mEvents[0x10];
    /* 0x2D6D4 / 0x2D714 */ SActionQueue mActions;
    /* 0x2D918 / 0x2DA24 */ // vtable
    virtual ~SZone();
    /* 0x2D91C / 0x2DA28 */ ZoneSlot mSlots[0x80];
};


// How a host creature moves (MoveAlgorithm*.cpp): a TState2 state of the
// creature, built in its free move buffer. Placeholder names.
class MoveAlgorithm : public TState2<SCreature> {
public:
    static void Call(SCreature* caller, SCreature* called, s8 near, f32 range); // fn_2_E1548
    // Built in the owner's free move buffer (SCreature.cpp).
    static void* operator new(u32 size, SCreature* owner); // fn_2_B224C

    MoveAlgorithm(SCreature* owner); // fn_2_DFE14
    // The nearest creature to watch within range (placeholder).
    static SCreature* FindWatched(SCreature* owner, f32 range); // fn_2_E07A4

    virtual int V14() = 0; // slot 0x14

    // Steps the owner along an angle (and faces it unless facing is locked).
    void MoveBy(const f32* angle, f32 distance); // fn_2_E0534
    // Switches the owner to MoveAlgorithmNull.
    void ToNull(); // fn_2_E0740
    // What a blocked owner does instead (placeholder).
    void OnBlocked(); // fn_2_E04A0
    // What a confused owner does instead (placeholder).
    void OnConfused(); // fn_2_E0314
    // Walks the owner toward a point (placeholder).
    void MoveToward(const Vec2* to, f32 margin, int flag); // fn_2_E0C28
    // The rest of MoveAlgorithm.cpp (placeholder names).
    void Sidestep();                   // a blocked step: as far as it gets, else a random turn
    void Walk();                       // a confused step
    void SendMove();                   // message 0x18A
    void SendPos();                    // message 0x18D
    // The creatures within range, nearest first (out: up to 48).
    static int SortByReach(SCreature* c, SCreature** out, f32 range);
    u8 Steer(Angle dir, int flag, Vec2* to, f32 step, f32 distance);
    u8 Straight(Angle dir, int flag, Vec2* to, f32 step, f32 distance);
    u8 HitWall(f32 distance);          // "onStopByWall" / "onHitByWall"
    u8 StopByCreature(int flag, Angle* dir); // "onStopByCreature"

    /* 0x08 */ s16 m8; // frames blocked (MoveToward)
    /* 0x0A */ s16 mA;
    /* 0x0C */ s16 mWalked; // Walk's distance since the last turn
    /* 0x0E */ s16 mStopped; // frames stopped by a creature
    /* 0x10 */ s16 mWallFrames; // frames against a wall
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ int mWalkMode; // Walk: 2 wander, 1 tell the clients, 0 done
};

// Stands still near a creature (MoveAlgorithmTroubleStop.cpp). Placeholder.
class MoveAlgorithmTroubleStop : public MoveAlgorithm {
public:
    MoveAlgorithmTroubleStop(SCreature* owner, SCreature* target); // fn_2_E2438
    virtual void Enter();
    virtual void Update();
    virtual int V14();
    /* 0x18 */ u16 mTargetId;
    /* 0x1A */ u8 unk1A[0x1C - 0x1A];
};

// Walks toward a creature (MoveAlgorithmTowardCreature.cpp). Placeholder.
class MoveAlgorithmTowardCreature : public MoveAlgorithm {
public:
    MoveAlgorithmTowardCreature(SCreature* owner, SCreature* target, f32 range, f32 margin);
    virtual void Update();
    virtual void Enter();
    virtual int V14();
    /* 0x18 */ u16 mTargetId;
    /* 0x1C */ f32 mRange;  // < 0: no limit (placeholder)
    /* 0x20 */ f32 mMargin; // how near is near enough (placeholder)
    /* 0x24 */ u16 mTimer;  // frames left (placeholder)
    /* 0x26 */ u8 unk26[0x28 - 0x26];
};

// Runs away from creatures (MoveAlgorithmRunAway.cpp). Placeholder.
class MoveAlgorithmRunAway : public MoveAlgorithm {
public:
    MoveAlgorithmRunAway(SCreature* owner, s16 range); // fn_2_E5098
    virtual void Update();
    virtual void Enter();
    virtual void Exit();
    virtual int V14();
    /* 0x18 */ u8 unk18[0x1C - 0x18];
    /* 0x1C */ s16 m1C;
    /* 0x1E */ s16 mRange;
    /* 0x20 */ s16 mTimer;    // frames to run (placeholder)
    /* 0x24 */ f32 mSideDir;  // the sidestep direction (placeholder)
    /* 0x28 */ u8 mSide;      // sidestepping
    /* 0x29 */ u8 unk29[0x2C - 0x29];
};

// An event's text, shown a page at a time (SEventLink+0xC; placeholder
// names).
struct EventText {
    EventText();
    void Clear();
    void Set(const char* text, bool shared);
    bool IsDone();
    void GetPage(const char** text, int* len);
    void NextPage();

    /* 0x00 */ char mBuf[0x64];
    /* 0x64 */ const char* mCur; // the page shown
    /* 0x68 */ const char* mEnd; // its end
};

// The creature's event link (SCreature+0x1C0; src/shared/SEventLink.cpp;
// placeholder names).
struct SEventLink {
    SEventLink(SCreature* owner); // fn_2_CA990
    void Start(ScriptObj* obj, SAccountPlayer* player, int a, u8 b, int c); // alone 0xCA9E4
    u8 Cancel();    // alone 0xCAA9C
    void Close();   // alone 0xCAE6C
    void Reset();   // alone 0xCAF00 (placeholder)
    void Finish();  // alone 0xCAF6C
    void Update();  // alone 0xCAFA0 (placeholder)
    void SendPage();                         // alone 0xCAB54 (placeholder)
    int PageTime(const char* text, int len); // alone 0xCAD98 (placeholder)

    /* 0x00 */ SCreature* mOwner;
    /* 0x04 */ class SAccountPlayer* mPlayer; // the player it talks to (0: none)
    /* 0x08 */ ScriptObj* mScript; // the event's script (0: none running)
    /* 0x0C */ EventText mText;
    /* 0x78 */ int mTimer;  // frames the page stays up (no player)
    /* 0x7C */ s8 m7C;      // sent with message 0x1A9 (placeholder)
    /* 0x7D */ s8 m7D;      // sent with messages 0x1A8/0x1A9 (placeholder)
    /* 0x80 */ int mSpeed;  // frames per character (text code 0xFD sets it)
};

// A fixed-size list of host creatures (returned by value). Placeholder names.
struct SCreatureList {
#ifdef MODULE_SERVER
    enum { MAX = 35 };
#else
    enum { MAX = 18 };
#endif
    SCreatureList() {}
    SCreatureList(int count) { mCount = count; } // (an empty list returned in place)
    SCreature* operator[](int i) {
        if (i >= mCount) {
            HANG();
        }
        return mItems[i];
    }

    /* 0x0 */ int mCount;
    /* 0x4 */ SCreature* mItems[MAX];
};

// Up to 30 creature IDs (SCreature+0x118). Placeholder names.
struct SCreatureIdList {
    SCreatureIdList() : mCount(0) {}
    int Find(u16 id) {
        for (int i = 0; i < mCount; i++) {
            if (id == mIds[i]) {
                return i;
            }
        }
        return -1;
    }
    u16 At(int i) {
        if (i < 0 || i >= mCount) {
            HANG();
        }
        return mIds[i];
    }

    /* 0x00 */ u16 mIds[30];
    /* 0x3C */ int mCount;
};

// A creature on the host (alone and server; SCreature.cpp). It shares the
// "Creature" base (fields up to 0x54, vtable at +0x54, the stat getters in
// Creature_2) with the client's CCreature, which is how that base is named
// in this project, so Base() gives the CCreature view for those calls.
// Host fields past the base are placeholders found by the Phenomenon/StateS
// classes.

// The creature's script instance (SCreature+0x60; AmeCreature.cpp).
struct AmeCreature {
    AmeCreature(); // fn_2_11E9A8
    u8 unk0[0x9C];
};

// A timed effect kept in the creature's memo pool (SCreature+0x418, 4-byte
// objects; placeholder names).
class SCreatureTimed {
public:
    virtual void V08();
    virtual void V0C();              // slot 0xC: finished (placeholder)
    virtual void V10(SCreature* c);  // slot 0x10: expired (placeholder)
};

// An entry of the creature's memo (SCreature+0x424; a node of a pool list:
// m0 the next node, m4 used, m8 the object, mC a FrameTimer). Placeholder
// names.
struct SCreatureMemo {
    FrameTimer& Timer() { return *(FrameTimer*)&mC; }
    SCreatureMemo() {
        mC = -1;
        m4 = 0;
    }
    ~SCreatureMemo() {
        m4 = 0;
        m0 = 0;
    }
    /* 0x00 */ SCreatureMemo* m0;
    /* 0x04 */ u8 m4;
    /* 0x05 */ u8 unk5[0x8 - 0x5];
    /* 0x08 */ SCreatureTimed* m8;
    /* 0x0C */ int mC;
    /* 0x10 */ int m10;
};

extern "C" void* memset(void* dst, int c, unsigned long n);

// SCreature+0x420: a pool list of memos (as game/main/PoolList.inc;
// placeholder names).
struct SCreatureMemoArray {
    // Trivially copyable (passed by value through a stack temporary).
    struct Iterator {
        Iterator(SCreatureMemoArray* list, SCreatureMemo* node) : mList(list), mNode(node) {}
        Iterator& operator=(const Iterator& o) {
            mList = o.mList;
            mNode = o.mNode;
            return *this;
        }
        SCreatureMemo& operator*() {
            if (!mNode) {
                while (true) {
                }
            }
            return *mNode;
        }
        void operator++() {
            if (mNode) {
                mNode = mNode->m0;
            }
        }
        bool IsEnd() const { return mNode == 0; }
        Iterator operator++(int) {
            Iterator t = *this;
            ++*this;
            return t;
        }

        /* 0x0 */ SCreatureMemoArray* mList;
        /* 0x4 */ SCreatureMemo* mNode;
    };

    SCreatureMemoArray() {
        mCount = 0;
        memset(mItems, 0, sizeof(mItems));
    }
    ~SCreatureMemoArray() {}

    Iterator Begin() { return Iterator(this, mCount); }

    bool Erase(Iterator it) {
        if (!it.mList) {
            return false;
        }
        SCreatureMemo** p = &mCount;
        while (*p) {
            if (*p == it.mNode) {
                *p = it.mNode->m0;
                if (it.mNode) {
                    it.mNode->m4 = 0;
                    it.mNode->m0 = 0;
                }
                return true;
            }
            p = &(*p)->m0;
        }
        return false;
    }

    /* 0x00 */ SCreatureMemo* mCount; // the first node
    /* 0x04 */ SCreatureMemo mItems[2];
};
struct SCreatureMemos : public SCreatureMemoArray {
    SCreatureMemos() {
        m34 = 0;
        Reset();
    }
    ~SCreatureMemos() {}
    void Reset() {
        m30 = 0;
        m34 = 0;
    }
    void Tick(SCreature* c) {
        Iterator it = Begin();
        while (!it.IsEnd()) {
            Iterator cur = it;
            ++it;
            SCreatureMemo& memo = *cur;
            if (memo.Timer().IsDone()) {
                memo.m8->V10(c);
                memo.m8->V0C();
                Free(memo.m8);
                Erase(cur);
            }
        }
    }

    // Frees an object of the pool.
    void Free(void* p) {
        u32 i = (u32)((u8*)p - m30) / m2C;
        if (i >= 2) {
            while (true) {
            }
        }
        (&m34)[i >> 3] &= ~(1 << (i & 7));
    }

    /* 0x2C */ u32 m2C;  // 4 (set by SCreature): the object size
    /* 0x30 */ u8* m30;  // SCreature+0x418 (set by SCreature)
    /* 0x34 */ u8 m34;
};

class SCreature : public Creature {
public:
    CCreature* Base() { return (CCreature*)this; }

    // The Creature-base methods (SetPower, AddPower, IsUndead, ...) are
    // CCreature's; call them through Base().

    // Host (SCreature.cpp); placeholders.
    int RestoreHp(SCreature* by, s16 power); // fn_2_A8828: heals to full
    void Damage(SCreature* by, s16 amount, s16 power, u8* result, u8 show); // fn_2_AB454
    void Revive(int a, s16 power);            // fn_2_ABC7C
    void SetDevilVeil(u8 on, s16 time);       // fn_2_B013C
    // Sets mNoWarp and what to call when it runs out (placeholder).
    void SetNoWarp(s16 time, void (*done)(SCreature*)); // fn_2_AD094
    int Heal(s16 amount, SCreature* by, s16 power); // fn_2_A8754
    // Lets go of the hands chain; the ones behind it that can't stay follow
    // (placeholder).
    void Halt(u8 a, u8 b);                    // fn_2_A90B0
    // Lets go of the creature in front (and, with both, the one behind);
    // the sides it let go of (1: front, 2: back). Placeholder.
    u8 Leave(u8 both, u8 send, u8 cause);     // fn_2_A9308
    void Kill(SCreature* by, s16 power);      // fn_2_AB4FC
    // Moves the creature by an offset over some frames (placeholder).
    void SetDisplace(int frames, u8 on, int mode, f32 x, f32 y, f32 z); // fn_2_AF12C
    void AttackTimes(s16* motion, s16* time); // fn_2_AB894 (placeholder)
    void LeaveZone(); // fn_2_ABF54: OnEscaped, then EndHpZero (placeholder)
    void EndHpZero();                         // fn_2_A82D4 (placeholder)
    // Placeholders used by the action states.
    void EndTarget(u16 target);               // fn_2_AA640
    void StartAction();                       // fn_2_AD2A0
    void ClearB101C();                        // fn_2_B101C
    void ClearB1058();                        // fn_2_B1058
    void StopGuard(u8 a);                     // fn_2_AB2B0
    // Breaks up the chain of joined hands it is in (placeholder).
    void StopSpell(u8 cause);                 // fn_2_A94FC
    void StopState40(u8 a);                   // fn_2_AB334
    s8* Pending1();                           // fn_2_B1014
    void Run1(s8* p);                         // fn_2_B0DA4
    s8* Pending2();                           // fn_2_B1050
    void Run2(s8* p);                         // fn_2_B10AC
    // Item 0xB7's effect on (on) or off (placeholder).
    void SetItemEffect(bool on, int a);       // fn_2_B0084 (message 0x1D3)
    // Tells the creature's player a phenomenon failed (placeholder).
    int ReportFailure(PhenomenonResult* result); // fn_2_AC950
    int GetGroup(SCreature** out);            // fn_2_A8C08: the creatures acting with it
    u8 HasCB4BC();                            // fn_2_CB4BC (SCondition.cpp)
    void Face(SCreature* target);             // fn_2_AE01C
    // A free spot in the given direction (placeholder).
    u8 FindEscapePos(Angle* dir, Vec2* out);  // fn_2_AC5D0
    void SetMove(class MoveAlgorithm* move);  // fn_2_AF510 (placeholder)
    void StartMove(class MoveAlgorithm* move); // (placeholder)
    // Runs one of the creature's script methods (placeholder).
    ScriptValue CallMethod(const char* name, int a, int b); // fn_2_B1DC0
    // Applies p to this creature (sets its target and source).
    void Receive(Phenomenon* p, PhenomenonResult* out, SCreature* by); // fn_2_ABF94
    // The same for a phenomenon of a technique (placeholder).
    void ReceiveTechnique(SCreature* by, int technique, Phenomenon* p, PhenomenonResult* out); // fn_2_AC0E8
    // Whether a technique's phenomenon would take effect (placeholder).
    int WouldReceive(SCreature* by, int technique, Phenomenon* p, int flag); // fn_2_B2438
    void AddExp(int exp);                     // fn_2_AF870
    // SCreature.cpp (placeholders).
    // Batch 14.
    u8 InReach(SCreature* other);             // fn_2_ACD94: reach distance <= 18
    void UpdateB062C();                       // fn_2_B062C (empty)
    void Tick();                              // fn_2_A838C: once a frame (subclasses call it; placeholder)
    void TickB08A8();                         // fn_2_B08A8 (placeholder)
    void TickB0B14();                         // fn_2_B0B14 (placeholder)
    void WriteChain(class mpsStream* stream, u32 max); // fn_2_ACFD0 (SPlayer saves; placeholder)
    void SetFlag21x40();                      // fn_2_AFD9C (message 0x1CE)
    void SetFocused(u8 on, u8 b);             // fn_2_B1478 (message 0x1AF)
    void EventSetPlayer(int unused, SCreature* player); // fn_2_B1BA4
    u8 StartGiftEvent(void* thread, u16 obj, int arg);   // fn_2_B1C48
    void SetFlag21x10Msg(u8 on);              // fn_2_AFCFC (message 0x1CD)
    void SetFlag23x20Msg(u8 on);              // fn_2_AFE04 (message 0x1CF)
    void SetFlag22x1Msg(u8 on);               // fn_2_AFEA4 (message 0x1D0)
    void SetFlag22x2Msg(u8 on);               // fn_2_AFF44 (message 0x1D1)
    void SetFlag21x80Msg(u8 on);              // fn_2_AFFE4 (message 0x1D2)
    void SayB0F10(s8* text);                  // fn_2_B0F10 (message 0x1AA)
    void StartTalk(s8* text, int arg);        // fn_2_B0E5C (placeholder)
    void ListenWord(SCreature* speaker, int word); // fn_2_B1378: onListenWord
    void OnCalledForEnemy(SCreature* other);  // fn_2_B1510: onCalledForEnemy
    void OnHearHandbell(SCreature* other);    // fn_2_B15C8: onHearHandbell
    SCreature(int type, int a);               // alone fn_2_A7E10
    // unk_0C8F48.cpp: the state handlers' buffers (placeholders).
    void InitActionStates();                  // fn_2_C9CFC
    void InitAliveStates();                   // fn_2_C9DAC
    void FreeActionStates();                  // fn_2_C9D5C
    void FreeAliveStates();                   // fn_2_C9E0C
    static void* operator new(u32 size);      // from gNetObjects
    static void operator delete(void* p);
    void GainPower(s16 amount);               // checked 0-999, through SetPowerTo
    void LosePower(s16 amount);
    SCreature* LinkedAt(int a);               // the net object VA4(a) names
    SCreature* LinkRoot();
    u8 HasQueuedAction() const;
    void SetAction(ActionStateSCreature* state);
    void Attack(u16 target);
    void Guard();
    void UseTechniqueById(int id, int a, int b);
    void UseTechniqueAs(int id, int kind, int a, int b); // fn_2_AAA6C
    void ReviveFull();
    void ClearZoneJump();
    void ResetTrail();
    void LockFacing(f32* angle);
    void ClearZone();
    void ClearSlot(int i);
    void ClearM474();
    void ClearM478();
    void CancelEvent();
    void SetPending1(const char* text);
    void SetPending2(const char* text);
    // Batch 12 (placeholders).
    int CountChain();                         // the creatures linked behind its root
    s8 CountActiveChain();
    void TellLeader(int a);
    void EscapeFrom(SCreature* from);
    void CanNotAct(int reason, u16 target);
    void EscapeIfFleeing();
    void SetAliveState(AliveStateSCreature* state);
    void EndPhenomenon();
    void EndActing(bool notify);
    void BlockWarp(int frames);
    void ShiftTrail();
    void MarkField(u16 a);
    void LockFacingNotify(f32* angle);
    void UnlockFacing();
    void SetHeadingTo(int a);
    void PlaceAt(const Vec2* pos, int a);
    void SetHeading(const Vec2* pos, int a);        // fn_2_AEDE4
    void SetM30(f32 value);
    void SetM30Scaled(f32 value);
    void Behave();
    void SetBase14(int a);
    void SetNoRevive();
    void ClearSub1C0();
    void PlayerName(char* out);
    void SetMark(const Vec2* pos);
    u8 GetMark(Vec2* out) const;
    void SetFlag23();
    u8 SlotElapsed(int i, int extra);
    u8 AnySlotElapsed(int extra);
    u8 AnySlotElapsedFor(SCreature* other);
    void SetSlot(int i, int extra);
    void SetEventFlag58(u8 value);
    void EventLeave(SCreature* who);
    void EventOpenQueue();
    void EventSetFlag14();
    void* StartOwnScript(const char* name, int argc, ScriptValue* args);
    void EventClearScript();
    void OnOutGenConnectHands(const struct CreatureMsg* msg);
    void KillByClient(const struct CreatureMsg* msg);
    void SetScriptClass(const struct CreatureMsg* msg);
    u8 HasAllyWithin(f32 range);
    void SetFlag23x4(u8 on);
    int AttackAmount(SCreature* target, u8 clamp);
    int AmountOf(Phenomenon* p, SCreature* by, int clamp);
    void TurnTo(u16 id);                      // fn_2_AEBA0 (placeholder)
    // Batch 13 (placeholders).
    bool IsEnemyOf(SCreature* other);          // fn_2_AA4EC
    u8 AttackNearby();                        // fn_2_AA8B0: attacks a random creature within 4
    void CloseGift();                         // fn_2_AAF98
    u8 ActConfused();                         // fn_2_AB08C
    void SpreadRank(int cause);               // fn_2_A9ECC
    // The allies among mTargeted that it can help (placeholder).
    void CollectTargetedAllies(s8* count, SCreature** out); // fn_2_ACDCC
    // Tells target about the current action (placeholder).
    void NoticeAction(SCreature* by, struct ActionKind* kind); // fn_2_B06B0
    void NotifyAllies(s8 count, SCreature** allies, struct ActionKind* kind); // fn_2_ACEE4
    // Client messages 0x158-0x161 (GameObject.cpp's table; placeholders).
    void PsCancelEvent(const struct CreatureMsg* msg);
    void PsEventLeave(const struct CreatureMsg* msg);
    void PsTurnTo(const struct CreatureMsg* msg);
    void PsEmote(const struct CreatureMsg* msg);
    void PsSetHp(const struct CreatureMsg* msg);
    void PsSetFlag22x4(const struct CreatureMsg* msg);
    void PsNop(const struct CreatureMsg* msg);
    void TickTimers();
    void UpdateB0A80(int a);                  // fn_2_B0A80 (placeholder)
    void BindEvent(void* thread, SCreature* other); // fn_2_B196C (placeholder)
    void AddExpInfo(int amount, struct ExpInfo* info); // fn_2_AF904 (placeholder)
    void SetM3E(u16 value, u8 flag);
    void SetFlag22x10(u8 on);
    void SetFlag22x20(u8 on);
    void FollowFar(SCreature* target);
    void FollowNear(SCreature* target);
    void ShowGift(int kind);
    u8 GiveGiftTo(SCreature* to);
    void OnHitSpecial(SCreature* by, s16 motion, int damage); // fn_2_AC230 (placeholder)
    void TickPower();
    void ClearFlags21x10(int a);
    void SetFlags21x10(int a);
    void RedirectMove(int target, int a);
    void SendPlace(f32* angle);           // fn_2_ADC00 (placeholder)
    void TickGround();                    // fn_2_AD720 (placeholder)
    void TurnToRegion(u16 region);        // fn_2_AE9A4 (placeholder)
    void MoveTo(const Vec2* pos, s16 motion, u8 face, f32 speed); // fn_2_AEF70 (placeholder)
    void SetLevel(u8 level, u8 quiet);    // fn_2_AFA54 (placeholder)
    void BindGiftEvent(void* thread, SCreature* player, u16 obj, int arg); // fn_2_B1A64 (placeholder)
    void HurtByGround();                  // fn_2_AD83C (placeholder)
    u8 IsSpotClear(SCreature* group, Vec2* pos); // fn_2_B0200 (placeholder)
    void SetFacing(f32* angle);
    void SetFacingSpeed(f32* angle, f32 speed);
    void SetFacingMotion(int motion, f32* angle, f32 speed);
    // Exits the current move and enters m (SetMove, CreatureEventEnd).
    inline void ChangeMove(MoveAlgorithm* m);
    f32 GetResistRate(int kind);              // fn_2_A8900 (placeholder)
    ZoneJump* GetZoneJump();                  // fn_2_AC8C8: +0x460 (placeholder)
    // Hands (StateSPlayerRequestConnectHands; placeholders).
    u8 IsNear(u16 id);                        // fn_2_A9730
    SCreature* GetLinked(int a) const;              // fn_2_A8BB4: Find(VA4(a))
    u8 FindHandsPos(Vec2* mine, Vec2* theirs, SCreature* other, int side); // fn_2_A991C
    void ConnectHands(SCreature* other, f32 a, int b, int c);              // fn_2_A8CEC
    // StartScriptWith unless either creature is in an event (placeholder).
    void* StartEventScript(SCreature* other, const char* name, int argc, ScriptValue* args); // fn_2_A8B10
    // Starts a script event on a script object / on this creature and
    // another; the thread, or 0 (placeholders).
    void* StartScript(void* self, const char* name, int argc, ScriptValue* args); // fn_2_A89F8
    void* StartScriptWith(SCreature* other, const char* name, int argc, ScriptValue* args); // fn_2_A8A60
    // The creature's script object (+0x60; placeholder).
    void* ScriptSelf() { return (u8*)this + 0x60; }

    int AliveStateId() { return mAliveStates.Cur() ? mAliveStates.Cur()->GetId() : 0; }

    // 0x00-0x53: Creature's fields (CCreature.h).
    /* 0x054 */ // vtable (Creature's; placeholder names)
    virtual ~SCreature();
    // Slots 0x0C-0x150 marked "inline" are SCreature's inline virtuals: MWCC
    // emits them as weak copies where a vtable needs them (the originals'
    // are in SAbio_2 / alone SAbio).
    virtual u8 IsFriendOf(Creature* other); // slot 0x14
    virtual void SetHp(s16 hp);              // slot 0x18
    virtual SCondition* V4C() { return &mParams; } // slot 0x4C (inline)
    virtual struct SCreatureStatus* GetStatus() { return (struct SCreatureStatus*)&mParams; } // slot 0x50 (inline)
    // Finds a way around obstacles (placeholder; CCreature::V54).
    virtual u8 V54(void* zone, f32 step, f32* facing, f32* angle, f32* distance, int a, int b); // slot 0x54
    // Slots 0x5C/0x60 (inline): whether it can act / be acted on (none of
    // the 0x4 (+0x22), 0x20 and 0x40 (+0x21) flags; V60 also needs it not
    // paused and alive, flagged 0x2 or linked). Placeholder names.
    u8 Flag22(u8 f) const {
        u8 on;
        if (mFlags22 & f) {
            on = 1;
        } else {
            on = 0;
        }
        return on;
    }
    u8 Flag21(u8 f) const {
        u8 on;
        if (unk21 & f) {
            on = 1;
        } else {
            on = 0;
        }
        return on;
    }
    bool NotFlag22(u8 f) const { return !Flag22(f); }
    bool NotFlag21(u8 f) const { return !Flag21(f); }
    bool HpIsZero() const { return mHp <= 0; } // zero or below
    virtual u8 V68(int a); // slot 0x68 (placeholder)
    virtual bool V74() const { return LinkId(0) != 0xFFFF; } // slot 0x74 (inline): linked on side 0
    virtual bool V78() const { return LinkId(1) != 0xFFFF; } // slot 0x78 (inline): linked on side 1
    virtual SCreature* V7C(int side) { return GetLinked(side); } // slot 0x7C (inline)
#ifdef MODULE_SERVER
    virtual int V84(); // slot 0x84: its zone (placeholder; passed to FindFreePos)
#else
    virtual int V84() { return (int)mZone; } // (inline in alone; weak copy in SAbio)
#endif
    virtual void V90(int noWarp) = 0; // slot 0x90: a new creature (SZone::SetUpCreature; placeholder)
    virtual void V94() = 0;
    virtual void V98();
    virtual void SetPowerTo(int power); // slot 0x9C
    virtual void VA0() {} // slot 0xA0 (inline)
    virtual u16 LinkId(int a) const { return m158[(u8)a]; } // slot 0xA4 (inline): the ID of a linked creature
    virtual void SetLink(int side, u16 id) { m158[(u8)side] = id; } // slot 0xA8 (inline): 0xFFFF unlinks
    virtual u8 VAC(int* reason) { // slot 0xAC (placeholder)
        *reason = 0;
        return 0;
    }
    virtual void VB0(int side, SCreature* other); // slot 0xB0: hands joined (empty; placeholder)
    virtual void Act(u16 target, int* kind) { // slot 0xB4 (placeholder)
        Behave();
        Escape();
    }
    virtual bool VB8() { return 1; } // slot 0xB8 (inline)
    virtual void ActFailed(u16 target) { Escape(); } // slot 0xBC (inline; placeholder)
    virtual void OnDamaged(SCreature* by, s16 amount, s16 power, u8* result, u8 show); // slot 0xC0 (placeholder)
    // Hit by an attack: how long it stuns (placeholder).
    virtual void OnAttacked(SCreature* by, s16 motion, s16* time, int damage); // slot 0xC4
    virtual void OnKilled(s16 power); // slot 0xC8 (placeholder)
    virtual void OnHpZero();       // slot 0xCC (placeholder)
    virtual void OnDying();        // slot 0xD0 (placeholder)
    virtual void OnRevive(int a);  // slot 0xD4 (placeholder)
    // A damage phenomenon for an attack (placeholder).
    virtual class PhenomenonDamage* MakeAttack(s16 power, int a, int flags, int b); // slot 0xD8
    virtual u8 CanEscape(Angle* dir) { return 0; } // slot 0xDC (inline): whether it may escape that way (placeholder)
    virtual u8 VE0(Vec2* to); // slot 0xE0: walks to a point if it can (placeholder)
    virtual void OnWatchedEscaped(SCreature* who) {} // slot 0xE4 (inline; placeholder)
    virtual int Watch(SCreature* target); // slot 0xE8: onFindEnemy (placeholder)
    virtual void VEC(u32 kind); // slot 0xEC: SetTimer (placeholder)
    virtual void VF0(u32 kind); // slot 0xF0: ClearTimer (placeholder)
    virtual void UpdateMove(); // slot 0xF4: runs the move algorithm (placeholder)
    virtual void VF8() {} // slot 0xF8 (inline)
    virtual void Escape() { // slot 0xFC (inline; every creature kind overrides it)
        while (true) {
        }
    }
    virtual struct SBag* GetBag() { return 0; } // slot 0x100 (inline; placeholder)
    virtual struct SEquipSlots* GetEquipSlots() { return 0; } // slot 0x104 (inline; placeholder)
    virtual void* V108() { return 0; } // slot 0x108 (inline): the equipped items (placeholder)
    virtual bool V10C() const { return 0; } // slot 0x10C (inline)
    virtual u8 V110(SCreature* other) { return 0; } // slot 0x110 (inline)
    virtual u8 V114() const { return 0; } // slot 0x114 (inline; placeholder; a size class?)
    virtual void OnEscaped() {} // slot 0x118 (inline; placeholder)
    virtual void V11C(int a) {} // slot 0x11C (inline)
    virtual SCreature* V120() const { return 0; } // slot 0x120 (inline)
    // The creatures watching this one (placeholder).
    virtual SCreatureList GetWatchers(int a) const { return SCreatureList(0); } // slot 0x124 (inline: none)
    virtual int V128() const { return 0; } // slot 0x128 (inline)
    virtual u8 V12C(SCreature* other) { return 0; } // slot 0x12C (inline)
    virtual bool V130(const SCreature* other) const { return 0; } // slot 0x130 (inline; placeholder)
    virtual void V134(SCreature* helper) {} // slot 0x134 (inline): an ally helps (placeholder)
    // Before a technique of this creature is applied to target (placeholder).
    virtual void OnTechniqueTarget(SCreature* target); // slot 0x138
    virtual void EnterZone(SZone* zone, const Vec2& pos); // slot 0x13C
    virtual void OnAsk(SCreature* asker); // slot 0x140: another creature talks to it (placeholder)
    virtual u8 V144(void* thread, int a); // slot 0x144: a script started (placeholder)
    virtual void V148(); // slot 0x148: an event ended (placeholder)
    virtual void V14C(); // slot 0x14C: an event ended (placeholder)
    virtual bool V150() { return false; } // slot 0x150 (inline; placeholder)
    // (Slots 0x154 on are each subclass's own: SPlayer's are declared there.)
    // The layout below comes from the constructor (alone fn_2_A7E10), which
    // is the same in alone and the server. The constructor stops at 0x47C;
    // the low-HP timer at 0x47C is set by UpdateB0A80 before it is read, and the
    // subclasses' fields start at 0x480.
    /* 0x058 */ f32 m58; // sent with message 0x17C (placeholder)
    /* 0x05C */ f32 m5C;
    /* 0x060 */ AmeCreature mScriptObj; // the script instance (ScriptSelf)
    /* 0x0FC */ Vec2 mLastPos; // placeholder
    /* 0x104 */ Vec2 mMark; // SetMark/GetMark (placeholder)
    /* 0x10C */ s16 mMarkTime; // 300 when set (placeholder)
    /* 0x10E */ u8 unk10E[2];
    /* 0x110 */ SZone* mZone;
    /* 0x114 */ int m114; // -1 at first
    /* 0x118 */ SCreatureIdList mTargeted; // the creatures its techniques were aimed at this turn
    /* 0x158 */ u16 m158[2]; // 0xFFFF at first
    /* 0x15C */ s16 m15C; // frames of a lasting condition (TickGround)
    /* 0x15E */ s16 m15E; // frames on a harmful ground (TickGround)
    /* 0x160 */ u8 m160;  // 0x3F at first
    /* 0x161 */ s8 m161;  // -1 at first
    /* 0x162 */ u8 m162;
    /* 0x163 */ s8 mActionPending; // StartAction tells the clients (placeholder)
    /* 0x164 */ u8 mActing; // placeholder
    /* 0x165 */ s8 m165;
    /* 0x166 */ s16 m166; // set to -60 by meditation (placeholder)
    /* 0x168 */ u8 m168;  // 1 at first
    /* 0x169 */ u8 m169;
    /* 0x16A */ u8 m16A;
    /* 0x16B */ u8 unk16B;
    /* 0x16C */ SCondition mParams; // built by fn_2_CB340(this+0x16C, owner)
    /* 0x1C0 */ SEventLink mEventLink; // built by fn_2_CA990(this+0x1C0, owner)
    /* 0x244 */ ActionStateSCreatureHandler mActionStates;
    /* 0x258 */ AliveStateSCreatureHandler mAliveStates;
    /* 0x26C */ MoveAlgorithm* mMove; // (a TState2 machine: +0x270 owner)
    /* 0x270 */ SCreature* mMoveOwner;
    /* 0x274 */ u8 mMoveBufA[0x60]; // MoveAlgorithm::operator new uses the free one
    /* 0x2D4 */ u8 mMoveBufB[0x60];
    /* 0x334 */ u8 mMoveSaved[0x60]; // a copy of the current move (CreatureStopMove)
    /* 0x394 */ Vec2 mTrail[3]; // the last positions (all mPos at first)
    /* 0x3AC */ SCreature* mPhenomenonBy; // EndPhenomenon (placeholder)
    /* 0x3B0 */ u8 mPhenomenonArg;
    /* 0x3B1 */ u8 unk3B1[3];
    /* 0x3B4 */ Phenomenon* mPhenomenon;
    /* 0x3B8 */ s8 mPending1[0x21]; // Pending1/Run1 (placeholder)
    /* 0x3D9 */ s8 mPending2[0x21]; // Pending2/Run2 (placeholder)
    /* 0x3FA */ u8 unk3FA[2];
    /* 0x3FC */ u32 m3FC[7]; // slot timers: frame counts (SetSlot, SlotElapsed)
    /* 0x418 */ u8 m418[8];
    /* 0x420 */ SCreatureMemos mMemos;
    /* 0x458 */ s16 mNoWarp; // > 0: cannot warp (placeholder)
    /* 0x45A */ s16 m45A;
    /* 0x45C */ void (*mNoWarpDone)(SCreature*); // SetNoWarp
    /* 0x460 */ ZoneJump mZoneJump; // GetZoneJump; mId 0xFFFF: none
    /* 0x474 */ u16 m474; // 0xFFFF at first
    /* 0x476 */ s16 m476; // frames until onHelped (placeholder)
    /* 0x478 */ int m478; // the low-HP state UpdateB0A80 last saw (ConditionKind: 1, 2; 0 none)
    /* 0x47C */ s16 mDangerTimer; // frames until the next onDangerHP call (TickB0B14)
};

// Slots 0x5C/0x60, built at optimization level 0 as CCreature's are
// (src/shared/CreatureFlags.inc).
#pragma push
#pragma optimization_level 0
#ifdef MODULE_SERVER
// The server's copies of Creature's slots 0x10, 0x5C and 0x60 are inline.
inline bool Creature::V5C() {
    return ((SCreature*)this)->NotFlag22(4) && ((SCreature*)this)->NotFlag21(0x20) &&
           ((SCreature*)this)->NotFlag21(0x40);
}
inline bool Creature::V60() {
    return !(s8)unk4B[0] && ((!((SCreature*)this)->HpIsZero() || ((SCreature*)this)->Flag22(2)) || (V74() || V78())) &&
           ((SCreature*)this)->NotFlag22(4) && ((SCreature*)this)->NotFlag21(0x20) && ((SCreature*)this)->NotFlag21(0x40);
}
extern const char* gCitizenNames[];
inline const char* Creature::GetName() { // slot 0x10: the citizen name of its kind
    int kind = unk2;
    if (kind == 0) {
        HANG();
    }
    if (kind >= 0x26C) {
        HANG();
    }
    return gCitizenNames[kind];
}
#endif
#pragma pop

inline void SCreature::ChangeMove(MoveAlgorithm* m) {
    if (m && mMove == m) {
        HANG();
    }
    if (mMove) {
        mMove->Exit();
    }
    mMove = m;
    if (mMove) {
        mMove->Enter();
    }
}

// What a host creature has equipped (GetEquipSlots). Placeholder names.
struct SEquipSlots {
    /* 0x0 */ SItem* mWeapon;
    /* 0x4 */ SItem* mShield;
    /* 0x8 */ SItem* mNecklace;
};

// A host creature's items (GetBag). Placeholder names.
struct SBag {
    SItem* Find(u16 slot); // fn_2_110C7C
    void Discard(u16 slot); // alone 0x110A54 (placeholder)

    /* 0x00 */ u8 unk0[0x4C];
    /* 0x4C */ SItem** mItems;
    /* 0x50 */ u8 mFree;  // placeholder (CanSteal: mCount - mFree)
    /* 0x51 */ u8 mCount; // placeholder
};

// A creature's status block (GetStatus). Placeholder names.
struct SCreatureStatus {
    /* 0x0 */ u8 unk0[2];
    /* 0x2 */ u8 mKind;
    /* 0x3 */ u8 unk3[3];
    /* 0x6 */ u8 mRank;
    /* 0x7 */ u8 unk7[4];
    /* 0xB */ u8 mState; // 0x21 = normal (placeholder)
    /* 0xC */ u8 unkC;
    /* 0xD */ u8 mKindD; // 0x17: STechniqueChangeCondition 0x44 is stronger (placeholder)
};

// An "abio" (SAbio.cpp; server SAbio_2.cpp; type flag 0x80): a still
// creature, the base of the boxes (SAbioBox*). One can be locked into a
// jail cell (sJail604CC): it then holds the creature linked to it, and lets
// a creature through the cell's exits. Placeholder names.
class SAbio : public SCreature {
public:
    SAbio(int a, int type);
    virtual ~SAbio();
    virtual u8 V80() { return 1; }
    virtual void V90(int noWarp);
    virtual void V94();
    virtual u8 VAC(int* reason);
    virtual void VB0(int side, SCreature* other);
    virtual void Act(u16 target, int* kind);
    virtual void Escape();

    /* 0x480 */ int mCell;     // its jail cell, -1 for none
    /* 0x484 */ u32 mLockTime; // when it took its prisoner (GetModeFrameCount)
};

// A box (SAbioBox.cpp; type 0x8081): an abio players ask to open. Kind
// (m493) 1 cannot be harmed, 2 opens for at most m490 players (each
// once), 3 needs the asker's force at least m488, 4 runs away. When it
// opens, the script answers through WorldStateQuery13C: an item, score, a
// spawn, healing or a phenomenon for the opener, each told to the clients
// and passed to the subclass (SAbioBoxStable, SAbioBoxUnstable).
// Placeholder names.
class SAbioBox : public SAbio {
public:
    SAbioBox(int a);
    virtual ~SAbioBox() {}
    virtual void V90(int noWarp);
    virtual u8 CanEscape(Angle* dir) { return 1; }
    virtual void OnAsk(SCreature* asker);
    virtual void OnOpen(SCreature* by) = 0;                         // slot 0x154
    virtual void OnItem(SCreature* by, int item, int result) = 0;   // slot 0x158
    virtual void OnSpawn(SCreature* by, SCreature* spawned) = 0;    // slot 0x15C
    virtual void OnScore(SCreature* by, u16 score) = 0;             // slot 0x160
    virtual void OnPhenomenon(SCreature* by, int code, u8 done) = 0; // slot 0x164
    virtual int V168() = 0;                                         // slot 0x168

    void Init();
    void Setup(s8 kind, u16 count);
    void Configure(s8 kind, u16 lo, u16 hi);
    u8 TryOpen(SCreature* asker);
    u8 HasOpened(SCreature* asker);

    /* 0x488 */ u16 mOpeners[4]; // kind 2: who opened it (0xFFFF: free); kind 3: the force needed
    /* 0x490 */ u8 mLeft;        // kind 2: openings left
    /* 0x491 */ u8 unk491;
    /* 0x492 */ u8 mState;       // 0: shut (sent with message 0x182)
    /* 0x493 */ s8 mKind;
};

// A stable box (SAbioBoxStable.cpp): one of 250 boxes whose state (0 shut
// for now, 1 opened, 2 broken) is kept in a saved table; its script's
// onAsk decides what it gives, and taking anything opens it for good.
// Placeholder names.
class SAbioBoxStable : public SAbioBox {
public:
    SAbioBoxStable(int a, u8 box, s8 kind, u16 count);
    virtual ~SAbioBoxStable() {}
    virtual void V98();
    virtual void OnOpen(SCreature* by);
    virtual void OnItem(SCreature* by, int item, int result);
    virtual void OnSpawn(SCreature* by, SCreature* spawned);
    virtual void OnScore(SCreature* by, u16 score);
    virtual void OnPhenomenon(SCreature* by, int code, u8 done);
    virtual int V168() { return 1; }
    void Close();

    /* 0x494 */ u8 mBox; // its entry in the table
};

// An unstable box (SAbioBoxUnstable.cpp): a box of a kind from the box
// table that vanishes after 840 frames (gone at 900) or once it has given
// its uses away; what it gives is rolled from its kind's weighted list.
// Placeholder names.
class SAbioBoxUnstable : public SAbioBox {
public:
    SAbioBoxUnstable(int a, int kind);
    virtual ~SAbioBoxUnstable() {}
    virtual void V94();
    virtual void OnAsk(SCreature* asker);
    virtual void OnOpen(SCreature* by);
    virtual void OnItem(SCreature* by, int item, int result);
    virtual void OnSpawn(SCreature* by, SCreature* spawned);
    virtual void OnScore(SCreature* by, u16 score);
    virtual void OnPhenomenon(SCreature* by, int code, u8 done);
    virtual int V168() { return 0; }
    void SetKind(int kind);
    void Vanish();
    void Use();

    /* 0x494 */ int mBoxKind;  // its entry in the box table
    /* 0x498 */ int mPending;  // an item it still holds for the opener (bag full)
    /* 0x49C */ s16 mAge;      // frames since it appeared
};

// A "thought being" (SThoughtBeing.cpp; type 0x8100): a creature that only
// runs its script (its onTouch when a player touches it). Placeholder names.
class SThoughtBeing : public SCreature {
public:
    SThoughtBeing(int a);
    virtual ~SThoughtBeing();
    virtual bool V60() { return 0; }
    virtual void V90(int noWarp);
    virtual void V94();
    virtual void Escape();

};

// A citizen (SCitizen.cpp; type 0x8040): a townsperson with a name. As a
// capture target (the jailbreak event) it is kept facing its post and
// turns every so often. The host code also sees it as WorldNames13F.
// Placeholder names.
class SCitizen : public SCreature {
public:
    SCitizen(int name);
    virtual ~SCitizen();
    virtual const char* GetName() { return mName; }
    virtual u8 V80() { return 1; }
    virtual void V90(int noWarp);
    virtual void V94();
    virtual u8 VAC(int* reason);
    virtual void Escape();
    void UpdateCapture(); // fn_4_377A0

    /* 0x480 */ int mCapture; // the capture target, -1 for none
    /* 0x484 */ s16 mCaptureTime;
    /* 0x488 */ Vec2 m488[3];
    /* 0x4A0 */ u8 m4A0;
    /* 0x4A1 */ u8 m4A1;
    /* 0x4A2 */ u8 unk4A2[2];
    /* 0x4A4 */ char mName[0x15];
};

// A monster (SMonster.cpp; type 0x8020). It keeps a 2-bit mark per player
// (0: none, 1: met) and the player it is fighting (mTarget), answers the
// players' turns through its script (onActionTurn, onHaveRemoteAction,
// onEscaped), and when it falls shares its exp among the players near it
// and may drop a box. Placeholder names.
class SMonster : public SCreature {
public:
    SMonster(int kind);
    virtual ~SMonster();
    virtual int GetHitBonus();
    virtual int GetEvadeBonus();
    virtual int V30();
    virtual int V34();
    virtual u8 V64(Creature* other);
    virtual u8 CanGuard() const; // a player is fighting it (placeholder name)
    virtual u8 V70() const;      // a player is near it in battle (placeholder)
    virtual void V90(int noWarp);
    virtual void V94();
    virtual void Act(u16 target, int* kind);
    virtual bool VB8();
    virtual void ActFailed(u16 target);
    virtual void OnDamaged(SCreature* by, s16 amount, s16 power, u8* result, u8 show);
    virtual void OnHpZero();
    virtual u8 CanEscape(Angle* dir);
    virtual void OnWatchedEscaped(SCreature* who);
    virtual int Watch(SCreature* target);
    virtual void UpdateMove();
    virtual void VF8();
    virtual void Escape();
    virtual bool V10C() const;
    virtual u8 V110(SCreature* other);
    virtual u8 V114() const;
    virtual void OnEscaped();
    virtual void V11C(int cause);
    virtual SCreature* V120() const;
    virtual SCreatureList GetWatchers(int a) const;
    virtual int V128() const;
    virtual u8 V12C(SCreature* other);
    virtual bool V130(const SCreature* other) const;
    virtual void V134(SCreature* helper);
    virtual void OnTechniqueTarget(SCreature* target);
    virtual void EnterZone(SZone* zone, const Vec2& pos);
    virtual void OnAsk(SCreature* asker);

    bool CanBeVeiled(); // fn_2_C7B60: flag 0x40 at +0x23 clear (placeholder)
    // Retargets from from to to when it targets from (alone 0xC710C; placeholder).
    void SwitchTarget(SCreature* from, SCreature* to);
    void ClearEvent();
    void TakeTurn(SCreature* player);           // a player's turn came (placeholder)
    void Leave(SCreature* player, int cause);   // a player left the fight (placeholder)
    void ChooseTarget(u16 a, u16 b);
    void FaceTarget();
    f32 EscapeChance(SCreature* player);
    void ShareExp();
    SPlayer* LastAttacker();
    void OnActionTurn(SCreature* player);
    void MissSwing(SCreature* target);
    void NopC7B58();
    void NopC7B5C();
    u8 Fights(const SCreature* player) const; // the player fights it

    // A 2-bit mark per player (MonsterList480.cpp; units that define
    // MonsterList480 first may define SMONSTER_MARKS to see it as one).
#if defined(SMONSTER_MARKS)
    /* 0x480 */ MonsterList480 mMarks;
#elif defined(MODULE_SERVER)
    /* 0x480 */ u8 mMarks[9];
#else
    /* 0x480 */ u8 mMarks[5];
#endif
    /* 0x486 / 0x48A */ IdPair mPair;
    /* 0x48A / 0x48E */ u16 mLastId;
    /* 0x48C / 0x490 */ u16 mTarget; // the player it fights, 0xFFFF for none
    /* 0x48E / 0x492 */ u8 m48E;
    /* 0x48F / 0x493 */ s8 mStayHome; // walks back past mWatchRange from home (placeholder)
    /* 0x490 / 0x494 */ s8 mDropped;  // it has dropped its box
    /* 0x491 / 0x495 */ s8 mHasStolen;  // mStolenItem is set (placeholder)
    /* 0x492 / 0x496 */ u16 mStolenItem; // the item ID it stole (placeholder)
    /* 0x494 / 0x498 */ u16 mEvent; // 0xFFFF: none
    /* 0x498 / 0x49C */ Vec2 mHome; // placeholder
    /* 0x4A0 / 0x4A4 */ f32 mWatchRange; // placeholder
    /* 0x4A4 / 0x4A8 */ u16 mLastAttacker;
    /* 0x4A8 / 0x4AC */ int mCopyClass; // the script class its copies are spawned from (PhenomenonDoppelganger)
    /* 0x4AC / 0x4B0 */ u16 mCopyKind;
    /* 0x4AE / 0x4B2 */ u8 unk4AE[2];
    /* 0x4B0 / 0x4B4 */ s8 m4B0;
    /* 0x4B4 / 0x4B8 */ f32 mCallRange; // its allies within it join its fights
};

inline SMonster* AsMonster(SCreature* c) {
    return (c->mType & 0x20) ? (SMonster*)c : 0;
}

class SFellow;
SFellow* FellowOf(SCreature* creature); // fn_2_C4B88 (SFellow.cpp; placeholder)

// A host player (SPlayer.cpp; 0x5B8 bytes). The layout comes from its
// constructor (alone fn_2_B2B14). Placeholder names.
// Up to four creatures in a ring buffer (SPlayer+0x504/+0x51C: its
// followers). Placeholder names.
struct SCreatureRing4 {
    SCreature* At(int i) {
        if (i >= mCount) {
            HANG();
        }
        u32 j = mHead + i;
        if (j >= 4) {
            j -= 4;
        }
        return mItems[j];
    }
    /* 0x00 */ SCreature* mItems[4];
    /* 0x10 */ u32 mHead;
    /* 0x14 */ int mCount;
};

class SPlayer : public SCreature {
public:
    SPlayer(int type, int a, const char* name);
    virtual ~SPlayer();

    virtual const char* GetName();
    virtual int GetHitBonus();
    virtual int GetEvadeBonus();
    virtual struct SBag* GetBag(); // (defined in SAbioBox.cpp, as the original)
    virtual int V24();
    virtual int V28();
    virtual int V2C();
    virtual int V30();
    virtual int V34();
    virtual int V38();
    virtual int* GetCharge();
    virtual u8 V58(void* area, const Vec2* to);
    virtual void V90(int noWarp);
    virtual void V94();
    virtual void V98();
    virtual void OnKilled(s16 power);
    virtual void OnHpZero();
    virtual void UpdateMove();
    virtual void VF8();
    virtual void Escape();
    virtual bool V10C() const;
    virtual u8 V110(SCreature* other);
    virtual u8 V114() const;
    virtual u8 CanGuard() const;
    virtual void OnEscaped();
    virtual void V11C(int cause);
    virtual SCreature* V120() const;
    virtual SCreatureList GetWatchers(int flags) const;
    virtual int V128() const;
    virtual u8 V12C(SCreature* other);
    virtual u8 V70() const;
    virtual bool V130(const SCreature* other) const;
    virtual void V134(SCreature* helper);
    virtual void Act(u16 target, int* kind);
    virtual bool VB8();
    virtual void ActFailed(u16 target);
    virtual void OnDamaged(SCreature* by, s16 amount, s16 power, u8* result, u8 show);
    virtual class PhenomenonDamage* MakeAttack(s16 power, int a, int flags, int b);
    virtual u8 CanEscape(Angle* dir);
    virtual u16* V48();
    virtual u8 VE0(Vec2* to);
    virtual void OnWatchedEscaped(SCreature* who);
    virtual void OnRevive(int a);
    virtual void VEC(u32 kind);
    virtual void VF0(u32 kind);
    virtual void SetPowerTo(int power);
    virtual void VA0();
    virtual u8 V144(void* thread, int priority);
    virtual void OnAsk(SCreature* asker);
    virtual void* V108();
    virtual struct SEquipSlots* GetEquipSlots();
    virtual int* V40();
    virtual CreatureWeapon* GetWeapon();
    virtual u8 V64(Creature* target);
    virtual u8 V80();
    // Its own virtuals (slots 0x154-0x178; SCreature's end at 0x150).
    virtual void V154(u8* out); // slot 0x154: 4 bytes of the look (placeholder)
    virtual void V158(const u8* look); // slot 0x158 (empty in SPlayer)
    // Slots 0x15C-0x164: a warp list (List10C, ZoneManager1088DC.cpp) that
    // the player joins, leaves, and enters the zone with.
    virtual void V15C(class List10C* list); // slot 0x15C: joins a warp list
    virtual void V160(class List10C* list); // slot 0x160: leaves it
    virtual void V164(class List10C* list); // slot 0x164: enters the zone with it
    virtual void V168();             // slot 0x168
    virtual SCreature* GetHandsLeader(); // slot 0x16C (0 in SPlayer; placeholder)
    virtual u8 V170(SCreature* leader); // slot 0x170: starts following leader (1: it does)
    virtual void V174(class mpsStream* stream); // slot 0x174: reads the saved state
    virtual void V178(class mpsStream* stream); // slot 0x178: writes the saved state

    u8 IsTurnWaitDone();  // (placeholder)
    void OnIdle();        // (placeholder)
    void EndTurnWait();   // (placeholder)
    void BA1E8();         // (placeholder)
    void RemoveFollower(SCreature* c); // (placeholder)
    void MoveGroup();                       // the group walks after its head
    SCreature* MoveFollowers(SCreature* ahead); // its followers walk after ahead
    int CollectFollowers();                 // the followers that can walk (m534)
    void ResetFollowers();
    void TouchFollowers();
    int SumEquipped(int (*stat)(int id));
    int Bind(SCreature* monster);           // a monster starts binding it (1: bound)
    void OnBound(SCreature* monster);
    void Unbound(SCreature* monster, int cause);
    void EndBattle(int cause);
    u8 GetLookKind();
    void SetTarget(u16 id);
    void FaceTarget();
    u8 CanMeetNow();
    void FindEncounter();
    void Unprebind(SCreature* monster, int cause);
    BindIter RemovePreBinder(BindIter it, int cause);
    void OnUnprebound(SCreature* monster, int cause);
    void DropFarthestPreBinder();
    void ReleasePreBinders(int cause);
    void NotifyBinders(u32* count);
    void TickPreBinders();
    u8 AddFollower(SCreature* c);
    bool FollowersFull();
    int FindFollower(SCreature* c);
    void EraseFollower(SCreature* c);
    u8 TakeFollowerTurn();
    u8 StartActionTurn();
    u8 AnyBinderV64(SCreature* other);
    void TickFollowerTurn();
    u8 NoFollowerTurn();
    void NextFollowerTurn();
    void TickTrouble();
    u8 AnyChainSlotElapsed(int extra);
    void CollectTroubled(struct ScriptObject* list);
    u8 TellTrouble();
    void SendJumpPoints(s8 a);
    // Creatures with a distance (the script API's near lists).
    struct NearEntry {
        SCreature* mCreature;
        f32 mDistance;
    };
    void SortByDistance(int n, NearEntry* e);
    void SortByKind(int n, NearEntry* e);
    int CollectChain(u8 withSelf, int max, NearEntry* out, f32 range);
    int MergeNear(int max, NearEntry* out, int n, const NearEntry* in, int m);
    int RemoveNear(NearEntry* e, int n, SCreature* c);
    void NearChain(struct ScriptObject* list, u8 withSelf, f32 range);
    void ChainByKind(struct ScriptObject* list, u8 withSelf);
    void NearParty(struct ScriptObject* list);
    u8 IsLowHp();
    void WarnLowHp(s16 time);
    void ResetLowHp();
    u8 IsLukiKind();
    void CheckLukiRevert();
    u8 AnyChainBound();

    /* 0x480 */ char mName[0xD]; // GetName (placeholder)
    /* 0x48D */ u8 m48D;
    /* 0x48E */ u8 unk48E[0x490 - 0x48E];
    // The techniques it knows (ids[0x30] and a count at +0x30; fn_2_22838
    // clears it, fn_2_2255C sets it; STechniqueList in STechniqueFeatAbsorb).
    /* 0x490 */ u8 m490[0x4C4 - 0x490];
    /* 0x4C4 */ int m4C4;
    /* 0x4C8 */ class SItem* m4C8;       // its bag (an SBackpack; placeholder)
    /* 0x4CC */ int m4CC;
    /* 0x4D0 */ int m4D0;
    /* 0x4D4 */ int m4D4;
    /* 0x4D8 */ u16 m4D8[3];
    /* 0x4DE */ u8 unk4DE[2];
    /* 0x4E0 */ int m4E0; // the weapon charge (GetCharge)
    /* 0x4E4 */ s8 mHandsReady; // set by a hands request (placeholder)
    /* 0x4E5 */ s8 mWaitingTurn;
    /* 0x4E6 */ u8 unk4E6[2];
    /* 0x4E8 */ int mPlayerIndex; // its slot in the zone (monsters' marks; placeholder)
    /* 0x4EC */ void* m4EC; // placeholder (SItem::FinishSpecial needs it set)
    /* 0x4F0 */ Vec2 m4F0;
    /* 0x4F8 */ f32 m4F8;
    /* 0x4FC */ u8 m4FC;
    /* 0x4FD */ u8 unk4FD[3];
    /* 0x500 */ SCreature* mLeader; // placeholder
    /* 0x504 */ SCreatureRing4 mFollowers; // (mFollowers.mCount was m518)
    /* 0x51C */ SCreatureRing4 mFollowers2;
    /* 0x534 */ SCreature* m534[8]; // the followers walking after it (CollectFollowers)
    /* 0x554 */ int m554;
    /* 0x558 */ BindList mBinders; // the monsters it binds (kind 1) or pre-binds (4), as CPlayer's
    /* 0x59C */ s16 m59C;
    /* 0x59E */ u16 m59E;
    /* 0x5A0 */ u8 m5A0;
    /* 0x5A1 */ u8 unk5A1;
    /* 0x5A2 */ s16 mIdleTime; // placeholder
    /* 0x5A4 */ s16 m5A4;
    /* 0x5A6 */ u8 unk5A6[2];
    /* 0x5A8 */ SCreature* mTurnFollower; // the follower whose turn it is
    /* 0x5AC */ u8 mTurnFlag; // placeholder
    /* 0x5AD */ s8 m5AD;
    /* 0x5AE */ s16 mTroubleTime;
    /* 0x5B0 */ SCreature* mTroubled; // the follower last told of trouble
    /* 0x5B4 */ u8 m5B4[4]; // (HostBD28; returned by a virtual; placeholder)
};

// A fellow (SFellow.cpp; alone only; type 0x8014): an NPC who travels
// with the player (SPlayer::mLeader is the player it follows, 0 when it
// is free). Placeholder names.
class SFellow : public SPlayer {
public:
    SFellow(int name);
    virtual ~SFellow();
    virtual void V90(int noWarp);
    virtual void V94();
    virtual void V98();
    virtual u8 VAC(int* reason);
    virtual void OnHpZero();
    virtual void OnDying();
    virtual void UpdateMove();
    virtual bool V10C() const;
    virtual void V164(class List10C* list);
    virtual void V174(class mpsStream* stream);
    virtual void V178(class mpsStream* stream);
    void ReturnHome(); // fn_2_C4A68: back to the home zone (placeholder)
};

// A sub player (SSubPlayer.cpp; type 0x8012): an NPC companion who joins
// hands with its partner player and keeps up with them (or brings them
// along) when they drift apart. Placeholder names.
class SSubPlayer : public SPlayer {
public:
    SSubPlayer(int name, class SAccountPlayer* partner);
    virtual ~SSubPlayer();
    virtual int GetHitBonus();
    virtual int GetEvadeBonus();
    virtual void V94();
    virtual u8 VAC(int* reason);
    virtual SCreature* GetHandsLeader();
    void KeepUp(); // fn_4_36404

    /* 0x5B8 */ class SAccountPlayer* mPartner;
    /* 0x5BC */ s16 mApartTime; // frames spent too far from the partner
};

// A zone to enter: the map, the point and a name (SZonePointLoc.cpp).
struct ZoneEntry {
    ZoneEntry();
    ZoneEntry(const struct ZoneEntrySource* src); // SZonePointLoc.cpp
    void Set(int map, u16 point, const char* name);
    /* 0x0 */ s16 mMap;
    /* 0x2 */ u16 mPoint;
    /* 0x4 */ char mName[0x41];
};

// A map and a position, saved and loaded (SZonePointLoc.cpp).
class SZonePointLoc {
public:
    SZonePointLoc();
    void Set(int map, const Vec2* pos);

    /* 0x0 */ s16 mMap;
    /* 0x4 */ Vec2 mPos;
    /* 0xC */ // vtable

    virtual void Write(class mpsStream* s);
    virtual void Read(class mpsStream* s);
};

// A script request waiting for a player's answer (Req147768.cpp; 0x70
// bytes). Placeholder names.
struct Request;
void RequestDropped(Request* r); // Req147768.cpp
struct Request {
    Request(class SAccountPlayer* player) : mPlayer(player), mWaiter(0) {}
    ~Request() { RequestDropped(this); }
    /* 0x00 */ class SAccountPlayer* mPlayer;
    /* 0x04 */ void* mWaiter;
    /* 0x08 */ u8 unk8[0x70 - 0x8];
};

// The account player's three pending callbacks: a script object waiting
// (state 2) and what to call for it (placeholder).
struct AccountCallback {
    /* 0x0 */ struct ScriptObj* mObj;
    /* 0x4 */ void (*mFunc)(void* arg);
    /* 0x8 */ void* mArg;
};

#ifdef MODULE_SERVER
#define ACCOUNT_SLOTS 0x23
#else
#define ACCOUNT_SLOTS 0x12
#endif

// An account player (SAccountPlayer.cpp). The layout comes from its
// constructor (alone fn_2_BE1C8); the server's slot list is longer, so
// offsets from 0x65C on are 0x22 higher there. Placeholder names.
class SAccountPlayer : public SPlayer {
public:
    SAccountPlayer(int a, const u8* look, int b, const char* name); // fn_2_BE1C8
    virtual ~SAccountPlayer(); // fn_2_BE364

    void Equip(SItem* item, int a);   // fn_2_B48BC (placeholder)
    void Unequip(SItem* item, int a); // fn_2_B4A0C (placeholder)
    int AddMoney(int amount, int send); // fn_2_BF2E0: what did not fit
    int GetMoney();                   // fn_2_BF238
    void SetJumpItem(u16 netId);      // fn_2_BEBEC (placeholder)
    void SetJumpCost(int cost);       // fn_2_BEBE4: m626 (placeholder)
    u8 SetHandsPartner(SAccountPlayer* other, int show); // fn_2_BEC18: gives other a jump slot (placeholder)
    u8 CanJumpTo(SCreature* other);   // fn_2_BEBF4 (placeholder)
    // Moves the player to a map at a position (placeholder).
    void WarpTo(int map, int a, int b, Vec2* pos, f32* angle); // fn_2_BF710

    u8 FreeSlotOf(SCreature* other, u8 show); // fn_2_BEE08
    u8 FreeSlot(u16 id, u8 show);      // fn_2_BEE2C
    void ClearSlots();                  // fn_2_BEF04
    u8 HasSlot(u16 id);                 // fn_2_BEF2C
    void SetLookPart(int part, u8 send); // fn_2_BEF64
    void SetLook(const u8* look);       // fn_2_BF094 (slot 0x158)
    void SetName(const char* name);     // fn_2_BF0F8 (alone only)
    u8 ShowGift();                      // fn_2_BF190
    int SetMoney(int amount, u8 send);  // fn_2_BF244: what did not fit
    void SendEscaped(int how);          // fn_2_BEB6C (placeholder)
    void SetHandsAll(u8 both);          // fn_2_BED18 (placeholder)
    void SetScore(int score, s16 rate); // fn_2_BF37C (placeholder)
    int Score();                        // fn_2_BF46C (placeholder)
    void WarpHere(int map, int a, int b, u16 point, f32 f); // fn_2_BF5F8 (placeholder)
    void CollectParty(struct PlayerParty* party); // fn_2_BF81C (placeholder)
    void SetHome(int map, u16 point, const char* name, u8 check); // fn_2_C0148 (placeholder)
    u8 CanMoveParty(int* reason);       // fn_2_BFB4C (placeholder)
    u8 PartyReady(SAccountPlayer* p);   // fn_2_BFCAC (placeholder)
    void PlaceNear(SCreature* other);   // fn_2_C0724 (placeholder)
    void SetHandsLeader(SCreature* leader); // fn_2_C10D8 (placeholder)
    void AddCallback(struct ScriptObj* obj, void (*func)(void* arg)); // fn_2_C0AAC (placeholder)
    void RemoveCallback(struct ScriptObj* obj); // fn_2_C0B08 (placeholder)
    void RunCallbacks();                // fn_2_C0BA0 (placeholder)
    void BuyItems(struct ScriptObject* items, int cost); // fn_2_C0C10 (placeholder)
    void PayRequest();                  // fn_2_C0CC0 (placeholder)
    void EndBusy();                     // fn_2_C1618 (placeholder)
    void FinishBusy(SAccountPlayer* by, u8 nobody); // fn_2_C134C (placeholder)
    void UpdateBusy();                  // fn_2_C11F0 (placeholder)
    void UpdateHome();                  // fn_2_C00C4 (placeholder)
    void ReturnHome(int how, int b);    // fn_2_C01AC (placeholder)
    void SetHomePoint();                // fn_2_C02F8
    void Rejoin();                      // fn_2_C032C (StateClientLogin; placeholder)
    void SendAppear();                  // fn_2_BE420: message 0x17C and the bag (placeholder)
    void SetPending(void* p);           // fn_2_C03D8
    void CallEscape();                  // fn_2_C03F0
    void Nop41C();                      // fn_2_C041C
    void ClearPending();                // fn_2_C0420
    void Arrive();                      // fn_2_C0460 (placeholder)
    void InitAccount();                 // fn_2_C0588: a new player's first zone (placeholder)
    u8 CanLeave();                      // server fn_4_323BC (placeholder)
    void LeaveWorld();                  // fn_2_C0668 (placeholder)
    void SetDevilHome();                // fn_2_C16A4 (placeholder)
    int FreeAllSlots();                 // fn_2_C17A4 (placeholder)
    void SetLeft();                     // fn_2_C065C
    void DropCallbacks();               // fn_2_C0834
    void Target(u16 id, const u8* data); // fn_2_C08B4 (placeholder)
    void Ask(void* record);             // fn_2_C0D48
    SCreature* Partner();               // fn_2_C10B0
    void ClearPartner();                // fn_2_C1138
    void SetBusy(SCreature* by, s16 busy); // fn_2_C11B0
    void ClearBusy();                   // fn_2_C11D8
    void SetBusyDone();                 // fn_2_C15D8
    void Flee();                        // fn_2_C238C

    // Request replies and other client messages (server GameObject.cpp's
    // table; placeholder names).
    void Recv10D(const void* msg);
    void Recv115(const struct MsgEquip* msg);
    void Recv117(const struct MsgWord* msg);
    void Recv118(const struct MsgTarget* msg);
    void Recv111(const struct MsgU16* msg);
    void Recv112(const struct MsgU16* msg);
    void Recv113(const void* msg);
    void Recv132(const struct MsgInt* msg);
    void Recv10F(const struct MsgGift* msg);
    void Recv116(const struct MsgRoute* msg);
    void Recv11B(const void* msg);
    void Recv119(const struct MsgU16* msg);
    void Recv11A(const struct MsgU16* msg);
    void Recv123(const struct MsgSay* msg);
    void Recv11C(const struct MsgTele* msg);
    void Recv122(const struct MsgInt16* msg);
    void Recv129(const struct MsgInt* msg);
    void Recv12A(const struct MsgU16* msg);
    void Recv12B(const struct MsgDrop* msg);
    void Recv133(const struct MsgDup* msg);
    void Recv11D(const void* msg);
    void Recv11E(const void* msg);
    void Recv11F(const struct MsgInt* msg);
    void Recv120(const struct MsgText* msg);
    void Recv10E(const struct MsgGift* msg);
    void Recv114(const void* msg);
    void Recv121(const void* msg);
    void Recv124(const struct MsgList* msg);
    void Recv125(const struct MsgList* msg);
    void Recv126(const struct MsgByte* msg);
    void Recv127(const struct MsgByte* msg);
    void Recv128(const struct MsgInt* msg);
    void Recv12C(const void* msg);
    void Recv12D(const struct MsgU16* msg);
    void Recv12E(const void* msg);
    void Recv12F(const void* msg);
    void Recv130(const void* msg);
    void Recv131(const struct MsgInt* msg);
    void Recv134(const void* msg);
    void Recv135(const struct MsgByte* msg);
    void Recv136(const void* msg);
    void Recv137(const void* msg);

    virtual const char* GetName();          // slot 0x10 (alone fn_2_BF130)
    virtual FlagAndValue* V88();            // slot 0x88
    virtual FlagAndValue* V8C();            // slot 0x8C
    virtual void V94();                     // slot 0x94
    virtual u8 VAC(int* reason);           // slot 0xAC
    virtual void VB0(int side, SCreature* other); // slot 0xB0
    virtual void OnHpZero();                // slot 0xCC
    virtual void OnDying();                 // slot 0xD0
    virtual void Escape();                  // slot 0xFC
    virtual void V14C();                    // slot 0x14C
    virtual bool V150();                    // slot 0x150
    virtual void V154(u8* out);             // slot 0x154
    virtual void V15C(class List10C* list); // slot 0x15C
    virtual void V164(class List10C* list); // slot 0x164
    virtual void V168();                    // slot 0x168
    virtual SCreature* GetHandsLeader();    // slot 0x16C
    virtual void V174(class mpsStream* stream); // slot 0x174: reads the saved state
    virtual void V178(class mpsStream* stream); // slot 0x178: writes the saved state

    /* 0x5B8 */ int m5B8;
    /* 0x5BC */ struct SMoneyItem* mAccount; // the money (placeholder)
    /* 0x5C0 */ int m5C0;
    /* 0x5C4 */ s16 m5C4;
    /* 0x5C6 */ u8 m5C6;
    /* 0x5C8 */ ZoneEntry mHome; // where a return jump leads (placeholder)
    /* 0x610 */ SZonePointLoc m610;
    /* 0x620 */ s16 m620;
    /* 0x622 */ s16 m622;
    /* 0x624 */ s8 m624;
    /* 0x626 */ s16 mJumpCost; // placeholder
    /* 0x628 */ u16 mJumpItem; // placeholder
    /* 0x62C */ SCreature* m62C;
    /* 0x630 */ u8 mLook[4];
    /* 0x634 */ int m634;
    /* 0x638 */ u16 mSlots[ACCOUNT_SLOTS]; // 0xFFFF: free (placeholder)
    /* 0x65C / 0x67E */ s8 m65C; // set: arrive on entering a zone
    /* 0x65D / 0x67F */ s8 m65D;
    /* 0x65E / 0x680 */ s16 mBusy; // >= 0: busy (placeholder)
    /* 0x660 / 0x682 */ u16 m660;
    /* 0x664 / 0x684 */ AccountCallback mCallbacks[3];
    /* 0x688 / 0x6A8 */ Request mRequest;
};

inline SAccountPlayer* AsAccountPlayer(SCreature* c) {
    return c->mType == 0x8011 ? (SAccountPlayer*)c : 0;
}

// The account player with a network ID, or 0 (alone unk_0C8F48.cpp, server
// SPlayer.cpp; placeholder).
SAccountPlayer* FindPlayer(u16 id); // fn_2_C99E8

// What FindSpot searches for: a free spot around a position (placeholder
// names).
struct SpotSearch {
    /* 0x00 */ SZone* mZone;
    /* 0x04 */ Vec2 mPos;
    /* 0x0C */ f32 mDistance;
    /* 0x10 */ f32 mAngle;
    /* 0x14 */ f32 mSpread;
    /* 0x18 */ f32 mStep;
    /* 0x1C */ int mTries;
    /* 0x20 */ int m20;
    /* 0x24 */ int m24;
    /* 0x28 */ u16 m28;
    /* 0x2A */ s16 m2A;
};
u8 FindSpot(SCreature* creature, SpotSearch* search, Vec2* out); // alone 0x1F604 (Creature_2.cpp; placeholder)
// `out` is really the first member of a search state the callers keep on the
// stack; they set its restart byte (+0x14) to 1 first (see SpotState in
// Creature_2.cpp, SCreature.cpp, STechniqueFeatRedirectCreature.cpp).

// Checks that a creature is an account player (type 0x8011; SAccountPlayer.cpp).
SAccountPlayer* ToAccountPlayer(SCreature* creature); // fn_2_C388C
// Summons a sub-player for an account player (unk_0C8F48.cpp). Placeholder.
void* SummonSubPlayer(int kind, SAccountPlayer* owner); // fn_2_C9728

// A timed event of a creature (its memo pool; RTTI "EventSCreature"). Its
// subclasses (EventSPlayerLukiTransform) are queued by SPlayer::WarnLowHp.
extern "C" void* fn_80017DDC(u32 size, void* buf, u32 cap); // placement allocation with a size check (main.dol)
class EventSCreature {
public:
    static void* operator new(u32 size, void* buf, u32 cap) { return fn_80017DDC(size, buf, cap); }
    // Declared without inline, defined inline below: no TU defines this "key"
    // function, so no TU gets the vtable strong. It is weak wherever it is used
    // and the link keeps the first copy (SPlayer_2's), and V0C can be out of
    // line in SCreature.cpp without dragging the vtable there.
    virtual ~EventSCreature();
    virtual void V0C(); // SCreature.cpp (empty)
    virtual void V10(SCreature* c) = 0;
};
inline EventSCreature::~EventSCreature() {}

#endif
