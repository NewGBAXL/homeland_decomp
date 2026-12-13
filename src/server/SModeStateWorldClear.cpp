// The host game mode's world-clear state (server; RTTI
// "SModeStateWorldClear"): when a world is cleared, logs each player's
// score and tells the clients (0x178), waits for the logged players to
// leave, reports the log to the master server, deletes the world and waits
// for every client to confirm; reports failure (8). Placeholder names.
// NONMATCHING: draft. The constructor (99.3%), WaitLeft (96.9%), Report
// (98.1%) and WaitClients (97.3%) differ in register order.
#include "types.h"
#include "game/ModeState.h"
#include "game/SSocketMS.h"
#include "game/HostClient.h"
#include "game/BitArray.h"
#include "game/SCreature.h"

#define HANG() while (true) {}

// The host's outgoing message stream (game/HostMsg.h, which clashes with
// SSocketMS.h's block writer).
class HostStream {
public:
    virtual void Unk08();
    virtual void WriteU8(u8 value);
    virtual void WriteU16(u16 value);
    virtual void WriteU32(u32 value);
    virtual void WriteFloat(f32 value);
    virtual void Unk1C();
    virtual void WriteS8(s8 value);
    virtual void WriteS16(s16 value);
    virtual void WriteSize(u32 value); // slot 0x28
};
#define gHostStream lbl_4_bss_55854
#define BeginHostMsg fn_4_6D3A8
#define EndHostMsg fn_4_6D424
extern "C" {
extern HostStream* gHostStream;
u8 BeginHostMsg(u16 id); // nonzero when the message can be written
void EndHostMsg(void);
}

extern "C" {
void* fn_4_1485C(int account);            // the player with an account id (placeholder)
void fn_8000777C(void* log);              // clears a stat log
void fn_4_145F4();
void fn_80006AC8();
void fn_80006350(void (*done)(int result)); // deletes the saved world (placeholder)
void fn_4_654F8();
extern MsWorldRecord lbl_8017C690; // the world's record
}
void PlayFieldMusicIn(int kind);
int HostA047C(int kind);
int HostA049C(int kind);
void HostSendEscaped(SPlayer* player);
void HostA0258(int a);
extern SSocketMS lbl_4_bss_54548; // the master-server socket (SNetStartupTask.cpp)
extern u8 lbl_4_bss_54520;        // the world was continued/published
extern Client* gCurClient;
extern u8 gNetObjects[];

// A ring of the last 35 (account, score) pairs.
struct StatRing {
    struct Entry {
        int mAccount;
        int mValue;
    };
    Entry& At(const int& i) {
        if (i >= mCount) {
            HANG();
        }
        u32 k = mHead + i;
        if (k >= 35) {
            k -= 35;
        }
        return mEntries[k];
    }
    void Push(int account, int value) {
        if ((u32)mCount < 35) {
            u32 k = mHead + mCount;
            if (k >= 35) {
                k -= 35;
            }
            Entry& e = mEntries[k];
            e.mAccount = account;
            e.mValue = value;
            mCount++;
        }
    }
    /* 0x000 */ Entry mEntries[35];
    /* 0x118 */ u32 mHead;
    /* 0x11C */ int mCount;
};

// A walk over the ring.
struct StatRingIter {
    StatRingIter(StatRing* ring) : mRing(ring), mIndex(0) {}
    ~StatRingIter() {}
    bool IsValid() const { return mIndex < mRing->mCount; }
    StatRing::Entry& Get() { return mRing->At(mIndex); }
    void Next() {
        if (mIndex < mRing->mCount) {
            mIndex++;
        }
    }
    StatRing* mRing;
    int mIndex;
};

// The world's stat log (main.dol unk_8000770C).
class StatLog {
public:
    void Set(u8 kind, u8 a, u8 b);
    void Remove(int account);
    void Push(int account, int value) {
        if ((u32)mRing.mCount < 35) {
            u32 k = mRing.mHead + mRing.mCount;
            if (k >= 35) {
                k -= 35;
            }
            mRing.mEntries[k].mAccount = account;
            mRing.mEntries[k].mValue = value;
            mRing.mCount++;
        }
    }
    /* 0x000 */ u8 m0;
    /* 0x001 */ u8 mKind;
    /* 0x002 */ u8 mA;
    /* 0x003 */ u8 mB;
    /* 0x004 */ StatRing mRing;
};
extern "C" StatLog lbl_8017C714;
// StatLog::Set as this caller sees it: the three are passed unnarrowed, so
// it is called by its symbol with int parameters (main.dol unk_8000770C.cpp
// declares them u8).
extern "C" void Set__7StatLogFUcUcUc(StatLog* log, int kind, int a, int b);
#define gStatLog lbl_8017C714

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

// The master-server socket's session calls (SSocketMS; placeholder slots).
class SocketSession {
public:
    /* 0x00 */ u8 unk0[0x14];
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual u8 IsConnected();
    virtual void V18();
    virtual void Close(int a);
    virtual void V20();
    virtual void V24();
    virtual void V28();
    virtual void V2C();
    virtual void V30();
    virtual void V34();
    virtual void V38();
    virtual void V3C();
    virtual void V40();
    virtual void V44();
    virtual void V48();
    virtual void V4C();
    virtual void V50();
    virtual void V54();
    virtual void V58();
    virtual void V5C();
    virtual void SendResults(void* ctx, void (*done)(void*, int), int a);
    virtual void AddResult(int account, u8 kind, int value, u8 a, u8 b);
};

// The clients that confirmed, by connection ID.
struct ClientBits : BitArray<35> {
    ClientBits() { Clear(); }
};

class SModeStateWorldClear : public ModeState {
public:
    SModeStateWorldClear(Mode* owner, int kind);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();
    virtual int GetStatus();

    void LogScores();
    void WaitLeft();
    void OnPlayerGone(void* msg); // message 0x10B (StateClientNone.cpp)
    void Report();
    void WaitReported();
    static void OnReported(void* ctx, int result);
    void DeleteWorld();
    static void OnDeleted(int result);
    void WaitClients();
    void OnClientDone(void* msg); // message 0x10C (StateClientNone.cpp)

    static SModeStateWorldClear* sInstance;

    /* 0x0C */ int mStep;
    /* 0x10 */ SSocketMS* mSocket;
    /* 0x14 */ int mKind;
    /* 0x18 */ ClientBits mDone; // the clients that confirmed
};

SModeStateWorldClear* SModeStateWorldClear::sInstance;

static inline SocketSession* Session(SSocketMS* s) {
    return (SocketSession*)s;
}

SModeStateWorldClear::SModeStateWorldClear(Mode* owner, int kind) : ModeState(0xA, owner) {
    sInstance = this;
    mKind = kind;
}

void SModeStateWorldClear::Enter() {
    mStep = 0;
    mSocket = &lbl_4_bss_54548;
    mSocket->ClearCallbacks();
    lbl_4_bss_54520 = 0;
}

void SModeStateWorldClear::Exit() {}

void SModeStateWorldClear::Update() {
    switch (mStep) {
    case 0:
        LogScores();
        break;
    case 1:
        WaitLeft();
        break;
    case 2:
        Report();
        break;
    case 3:
        WaitReported();
        break;
    case 4:
        DeleteWorld();
        break;
    case 6:
        WaitClients();
        break;
    }
}

void SModeStateWorldClear::Draw() {}

int SModeStateWorldClear::GetStatus() {
    switch (mStep) {
    case 8:
        return 2;
    }
    return 0;
}

void SModeStateWorldClear::LogScores() {
    PlayFieldMusicIn(mKind);
    int a = HostA047C(mKind);
    int b = HostA049C(mKind);
    StatLog* log = &gStatLog;
    Set__7StatLogFUcUcUc(log, mKind, a, b);
    for (PoolIter it = PoolIter(gNetObjects, 0, 0x23, 0x8011); it.mIndex < it.mEnd; it.Next()) {
        SAccountPlayer* p = (SAccountPlayer*)it.Get();
        int score = p->Score();
        log->Push(p->m5B8, score);
        HostSendEscaped(p);
        int kind = mKind;
        if (BeginHostMsg(0x178)) {
            gHostStream->WriteSize(kind);
            gHostStream->WriteSize(score);
            gHostStream->WriteU8(a);
            gHostStream->WriteU8(b);
            EndHostMsg();
        }
    }
    mStep = 1;
}

// Waits until the logged players have left.
void SModeStateWorldClear::WaitLeft() {
    for (StatRingIter it(&gStatLog.mRing); it.IsValid(); it.Next()) {
        u8* p = (u8*)fn_4_1485C(it.Get().mAccount);
        if (p && *(u32*)(p + 0x4EC)) {
            return;
        }
    }
    mStep = 2;
}

void SModeStateWorldClear::OnPlayerGone(void* msg) {
    u8* p = (u8*)gCurClient->mPlayer;
    if (p) {
        gStatLog.Remove(*(int*)(p + 0x5B8));
    }
}

void SModeStateWorldClear::Report() {
    if (Session(mSocket)->IsConnected()) {
        for (StatRingIter it(&gStatLog.mRing); it.IsValid(); it.Next()) {
            StatRing::Entry& e = it.Get();
            if (fn_4_1485C(e.mAccount)) {
                Session(mSocket)->AddResult(e.mAccount, gStatLog.mKind, e.mValue, gStatLog.mA, gStatLog.mB);
            }
        }
        Session(mSocket)->SendResults(this, OnReported, 1);
        mStep = 3;
        return;
    }
    mStep = 4;
}

void SModeStateWorldClear::WaitReported() {
    if (!Session(mSocket)->IsConnected()) {
        mStep = 4;
    }
}

void SModeStateWorldClear::OnReported(void* ctx, int result) {
    fn_8000777C(&gStatLog);
    Session(sInstance->mSocket)->Close(0);
    sInstance->mStep = 4;
}

void SModeStateWorldClear::DeleteWorld() {
    ((u8*)&lbl_8017C690)[0x81] = 0; // (past MsWorldRecord's known fields)
    fn_4_145F4();
    fn_80006AC8();
    fn_80006350(OnDeleted);
    mStep = 5;
}

void SModeStateWorldClear::OnDeleted(int result) {
    if (result == 0) {
        HostA0258(2);
        sInstance->mStep = 6;
        return;
    }
    sInstance->mStep = 9;
}

// Waits until every client has confirmed (OnClientDone).
#pragma push
#pragma opt_propagation off
void SModeStateWorldClear::WaitClients() {
    for (PoolIter it = PoolIter(gNetObjects, 0, 0x23, 0x8011); it.mIndex < it.mEnd; it.Next()) {
        SAccountPlayer* p = (SAccountPlayer*)it.Get();
        Client* c = (Client*)p->m4EC;
        if (c) {
            if (!mDone.Get(c->mId)) {
                return;
            }
        }
    }
    fn_4_654F8();
    mStep = 7;
}
#pragma pop

void SModeStateWorldClear::OnClientDone(void* msg) {
    mDone.Set(gCurClient->mId, 1);
}

