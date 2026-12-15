// CModeGame (client and alone): the play mode. Enter starts the game systems and the
// game tasks and watches the connection; Update runs the creatures, and
// leaving (to the title, a lost connection or another zone) fades out and
// moves to the next mode. Alone also opens the figure and accessory
// modes (states 1, 2). Placeholder names.
// NONMATCHING: draft. Update (82%): the original switches through a jump
// table (cases 0-8); this one compiles to compares. The table's entries for
// 1-5 go to the same place as out-of-range values (just past the switch), so
// those cases are empty. Listing them (together, separately, with a default)
// and dropping the (u32) cast all leave the code unchanged (2026-12-14).
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/CModeGame.h"
#endif
#include "game/Mode.h"
#include "game/TaskManager.h"
#include "game/CSocket.h"
#include "game/NetMsg.h"
#include "game/Camera.h"
#include "game/CCreature.h"
#include "game/common.h"

extern "C" {
char* strcpy(char* dst, const char* src);
void fn_3_9CF10(const char* name); // marks a profile point
void fn_800307AC(const Color* color); // fades to a colour
void fn_80030934();
void fn_80030964(int a);
void fn_800309AC(int a);
void fn_800317CC();
void fn_800318A8();
void fn_80031240(int a);
void fn_80031268();
void fn_8000C980(void* log);
void fn_8000586C(int mode, int a); // the next mode (main.dol)
void fn_800060D8(int index, int a, int b, int c, int d); // c, d stored as bytes
void fn_80006350(void (*cb)(int result)); // saves the settings (main.dol)
void fn_8001BFB8();
void fn_8001A830(void* a, int b, int c);
u8 fn_80023DA8();
u8 fn_80023DD4();
void fn_3_9E5D8();
void fn_3_93C78();
void fn_3_5A508();
void fn_3_5A818();
void fn_3_74820(void* ctx, void (*onError)(void* ctx, u8 lost)); // the network watch
void fn_3_74868();
void fn_3_74918();
void fn_3_5CC1C(int mode);   // clears the zone (unk_05CA5C.cpp)
void fn_3_825B0();
void fn_3_830AC();
void fn_3_83028();
void fn_3_83068();           // stops the lobby timer (unk_083008.cpp)
void fn_3_83330();
void fn_3_8387C(int time);
void fn_3_32234(CCreature* player);
extern u8 lbl_3_bss_54BE0[]; // the socket, a CSocketPS (NetMsg.cpp)
extern int lbl_3_bss_5BC14;  // the lobby timer's state (unk_083008.cpp)
extern int lbl_804605AC;     // the system state (main.dol)
extern int lbl_804D6D48;     // the previous mode
extern u8 lbl_804D79DD;      // in the game
extern u8 lbl_3_data_1F6C9;
extern u8* lbl_804D6FB8;     // the message log
extern u8 lbl_801ACAA4[];
}
void UpdateCreatures();
void WaitForHost();
int GetModeIndex();
void SetNextMode(Mode* mode);
extern Mode* gCurrentMode;
#ifdef MODULE_ALONE
void HostA05B0(); // the host's game enter (SSystem::onGameEnter)
void StartUnkTimer();
void SetModeUpdateType(u8 type);
extern u8 gModeUpdateType;
extern "C" {
void fn_2_729CC();
void fn_2_A0ED4();
extern int lbl_804D6DA4; // online
}
#define CAMERA_FADE 0x1BC
#else
#define CAMERA_FADE 0x200
#endif
extern CCreature* gLocalPlayer;

// Unreferenced file statics (as in FrameMenuShopMoney).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;

// The link settings (main.dol; 0x30 bytes).
struct LinkState {
    /* 0x00 */ char mName[0x10];
    /* 0x10 */ int m10;
    /* 0x14 */ char mPassword[0x10];
    /* 0x24 */ u32 mServer;
    /* 0x28 */ u32 mServerAlt;
    /* 0x2C */ u16 mPort;
    /* 0x2E */ u8 m2E;
    /* 0x2F */ u8 mSaved;

    LinkState() { Reset(); }
    void Reset() {
        mName[0] = 0;
        m10 = -1;
        mPassword[0] = 0;
        mServer = 0;
        mPort = 0;
        m2E = 0xFF;
        mSaved = 0;
    }
    void Copy(const LinkState* src) {
        u8 b;
        u16 port;
        int m;
        u32 server;
        u32 alt;
        b = src->m2E;
        port = src->mPort;
        alt = src->mServerAlt;
        server = src->mServer;
        m = src->m10;
        strcpy(mName, src->mName);
        m10 = m;
        strcpy(mPassword, src->mPassword);
        mServer = server;
        mServerAlt = alt;
        mPort = port;
        m2E = b;
        mSaved = 0;
    }
};
extern LinkState lbl_8017C660;

class CModeGameMoveZone : public Mode {
public:
    CModeGameMoveZone() : Mode(0xC) {}
    virtual ~CModeGameMoveZone();
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();

    /* 0x410 */ int mState;
};

class CModeGame : public Mode {
public:
    CModeGame();
    virtual ~CModeGame() {}
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();

    // 0 playing, 3 saving, 4 saved, 5 leaving, 6 ending, 7 ended, 8 to go, 9 lost
    /* 0x410 */ int mState;
    /* 0x414 */ int mLeave; // how it was left (1 ended, 2 zone)
    /* 0x418 */ int mNext;  // the next mode
    /* 0x41C */ s8 mLost;
    /* 0x41D */ u8 m41D;
};

#ifdef MODULE_ALONE
class CModeGameFigure : public Mode {
public:
    CModeGameFigure();
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();
    /* 0x410 */ u8 m410[0xF4];
};

class CModeGameAccessory : public Mode {
public:
    CModeGameAccessory();
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();
    /* 0x410 */ u8 m410[0xF0];
};
#endif

static CModeGame* sCurrent;
static LinkState sSaved; // alone defines it too, unused there

static inline CSocketPS* Socket() {
    return (CSocketPS*)lbl_3_bss_54BE0;
}

extern "C" {
void fn_3_5E5B0(CModeGame* mode, int next);
void fn_3_5E62C(CModeGame* mode, int next, int a);
void fn_3_5E6E4(CModeGame* mode);
void fn_3_5E74C(CModeGame* mode);
void fn_3_5E904(int result);
void fn_3_5EA70(int result);
void fn_3_5EAD8(void* ctx, int a, u8 lost);
void fn_3_5EAFC(void* ctx, u8 lost);
}

CModeGame::CModeGame() : Mode(0xB) {
    mState = 0;
    m41D = 0;
    mLeave = 0;
    sCurrent = this;
}

void CModeGame::Enter() {
    fn_3_9CF10("CMG::enter start");
    lbl_804D79DD = 1;
#ifdef MODULE_ALONE
    HostA05B0();
#endif
    fn_3_9CF10("CMG::enter aft SSystem::onGameEnter");
    mNext = 0;
    Color c;
    *(u32*)&c = *(const u32*)((u8*)&gCamera + CAMERA_FADE);
    fn_800307AC(&c);
    fn_80030934();
    fn_3_9E5D8();
    fn_3_93C78();
    fn_3_9CF10("CMG::enter aft EffectSystem::initialize");
    fn_800317CC();
    fn_3_5A508();
    lbl_3_data_1F6C9 = 1;
    fn_3_9CF10("CMG::enter aft Banner::initialize");
    lbl_804D6FB8[0x1C] = 1;
    gTaskProcessManager.MarkAllEntries();
    gTaskProcessManager.SetupGameTasks();
    gTaskDrawManager.MarkAllEntries();
    gTaskDrawManager.SetupGameTasks();
    gTaskProcessManager.SetState(0, 1);
    gTaskProcessManager.SetState(1, 1);
    gTaskProcessManager.SetState(2, 1);
    gTaskProcessManager.SetState(4, 1);
    gTaskProcessManager.SetState(5, 1);
    gTaskProcessManager.SetState(6, 1);
    gTaskProcessManager.SetState(7, 1);
    gTaskProcessManager.SetState(0xC, 1);
    gTaskProcessManager.SetState(0xE, 1);
    gTaskProcessManager.SetState(0xD, 1);
    gTaskProcessManager.SetState(0x12, 1);
    gTaskProcessManager.SetState(8, 1);
    gTaskProcessManager.SetState(9, 1);
    gTaskDrawManager.SetState(0, 1);
    gTaskDrawManager.SetState(1, 1);
#ifdef MODULE_ALONE
    gTaskDrawManager.SetState(5, 1);
    gTaskDrawManager.SetState(6, 1);
    gTaskDrawManager.SetState(0xD, 1);
    gTaskDrawManager.SetState(7, 1);
    gTaskDrawManager.SetState(8, 1);
    gTaskDrawManager.SetState(4, 1);
    gTaskDrawManager.SetState(9, 1);
    gTaskDrawManager.SetState(0x13, 1);
    gTaskDrawManager.SetState(0x14, 1);
    gTaskDrawManager.SetState(0xF, 1);
#else
    gTaskDrawManager.SetState(3, 1);
    gTaskDrawManager.SetState(4, 1);
    gTaskDrawManager.SetState(9, 1);
    gTaskDrawManager.SetState(5, 1);
    gTaskDrawManager.SetState(6, 1);
    gTaskDrawManager.SetState(2, 1);
    gTaskDrawManager.SetState(7, 1);
    gTaskDrawManager.SetState(0xF, 1);
    gTaskDrawManager.SetState(0x10, 1);
    gTaskDrawManager.SetState(0xB, 1);
#endif
    fn_3_9CF10("CMG::enter aft setup task");
    CSocketPS* s = Socket();
    if (!s->IsConnected()) {
        while (true) {
        }
    }
#ifndef MODULE_ALONE
    s->SetDisconnectCallback(this, (void*)fn_3_5EAD8);
    fn_3_74820(this, fn_3_5EAFC);
#endif
    *(int*)((u8*)s + 0x128) = 0;
    fn_3_9CF10("CMG::enter aft setup network");
    int state = lbl_804605AC;
    if (state == 4) {
        fn_80030964(0);
    } else if (state == 5) {
        fn_800309AC(0);
    } else if (state == 0) {
        fn_80030964(0);
    }
#ifndef MODULE_ALONE
    if (*(int*)((u8*)&gCamera + 0x104) == 0x102) {
        fn_3_83028();
    }
#endif
    fn_3_9CF10("CMG::enter end");
    mLost = 0;
}

#ifdef MODULE_ALONE
// (alone defines CSocket::IsConnected here; the client in CModeGameMoveZone.cpp)
bool CSocket::IsConnected() {
    return mState == 5;
}
#endif

void CModeGame::Exit() {
    if (mLeave == 0) {
        while (true) {
        }
    }
    Socket()->Unk38();
#ifndef MODULE_ALONE
    fn_3_74868();
#endif
    fn_3_5CC1C(mLeave);
    Color black;
    *(u32*)&black = *(const u32*)&COLOR_BLACK;
    fn_800307AC(&black);
    lbl_804D79DD = 0;
}

// The system states of a stop (main.dol's, inlined).
static inline bool IsResetting(int s) {
    bool r = true;
    if (!((u32)(s - 4) <= 1)) {
        r = false;
    }
    return r;
}
static inline bool IsResettingOr6(int s) {
    bool r = true;
    if (!IsResetting(s) && s != 6) {
        r = false;
    }
    return r;
}
static inline bool IsResettingOr7(int s) {
    bool r = true;
    if (!IsResettingOr6(s) && s != 7) {
        r = false;
    }
    return r;
}
static inline bool IsStopping(int s) {
    bool r = true;
    if (!IsResettingOr7(s) && s != 8) {
        r = false;
    }
    return r;
}

#ifdef MODULE_ALONE
void CModeGame::Update() {
    fn_3_74918();
    switch ((u32)mState) {
    case 0:
        fn_3_825B0();
        UpdateCreatures();
        if (!lbl_804D6DA4) {
            fn_2_729CC();
        }
        break;
    case 1:
        mLeave = 3;
        SetNextMode(new CModeGameFigure);
        break;
    case 2:
        mLeave = 3;
        SetNextMode(new CModeGameAccessory);
        break;
    case 6:
        fn_3_5E6E4(this);
        break;
    case 7: {
        int state = lbl_804605AC;
        if (!IsStopping(state)) {
            fn_3_5A818();
            mState = 8;
        }
        break;
    }
    case 8:
        SetModeUpdateType(0);
        fn_3_5E5B0(this, mNext);
        ((TaskManager*)&gTaskProcessManager)->Execute();
        return;
    }
    ((TaskManager*)&gTaskProcessManager)->Execute();
    if (gModeUpdateType != 6) {
        fn_2_A0ED4();
    }
}
#else
void CModeGame::Update() {
    fn_3_74918();
    fn_3_830AC();
    switch ((u32)mState) {
    case 0:
        fn_3_825B0();
        UpdateCreatures();
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        break;
    case 6:
        fn_3_5E6E4(this);
        break;
    case 7: {
        int state = lbl_804605AC;
        if (!IsStopping(state)) {
            fn_3_5A818();
            if (!lbl_3_bss_5BC14) {
                mState = 8;
            }
        }
        break;
    }
    case 8:
        fn_3_5E5B0(this, mNext);
        ((TaskManager*)&gTaskProcessManager)->Execute();
        return;
    }
    ((TaskManager*)&gTaskProcessManager)->Execute();
}

#endif

void CModeGame::Draw() {
    ((TaskManager*)&gTaskDrawManager)->Execute();
}

// Leaves to the next mode.
extern "C" void fn_3_5E5B0(CModeGame* mode, int next) {
    mode->mLeave = 1;
    fn_8000C980(lbl_804D6FB8);
    Color black;
    *(u32*)&black = *(const u32*)&COLOR_BLACK;
    fn_800307AC(&black);
    fn_8000586C(next, mode->mLost != 0);
}

// Ends the game: disconnects, waits for the host and saves.
extern "C" void fn_3_5E62C(CModeGame* mode, int next, int save) {
    mode->mNext = next;
    Socket()->OnError(0);
#ifndef MODULE_ALONE
    fn_3_83068();
#endif
    WaitForHost();
    fn_3_32234(gLocalPlayer);
    fn_8001BFB8();
    if (save && lbl_804605AC != 1) {
        fn_8001A830(lbl_801ACAA4, 0, 4);
        if (!fn_80023DD4()) {
            fn_80031240(0x1E);
        }
    }
    mode->mState = 7;
}

extern "C" void fn_3_5E6E4(CModeGame* mode) {
    if (!fn_80023DA8()) {
        if (lbl_804D6D48 == 0xB) {
            fn_3_5E62C(mode, 2, 1);
        } else {
            fn_3_5E62C(mode, 0xB, 1);
        }
    }
}

// Leaves the game (the menu's "quit").
extern "C" void fn_3_5E74C(CModeGame* mode) {
    if (lbl_804D6D48 != 0xB) {
        fn_3_5E6E4(mode);
    } else {
#ifdef MODULE_ALONE
        mode->mState = 6;
        StartUnkTimer();
#else
        fn_3_5E6E4(mode);
#endif
    }
    fn_8000C980(lbl_804D6FB8);
}

// Entered a zone (CZone.cpp).
extern "C" void fn_3_5E794(CModeGame* mode) {
    mode->mState = 0;
    fn_3_9CF10("onEnterZone");
}

// Moves to another zone (CZone.cpp).
extern "C" void fn_3_5E7C4(CModeGame* mode) {
    mode->mLeave = 2;
    SetNextMode(new CModeGameMoveZone);
}

#ifdef MODULE_ALONE
// Ends the game to the title, unsaved.
extern "C" void fn_2_90F84(CModeGame* mode) {
    fn_3_5E62C(mode, 5, 0);
}
#endif

struct Mode11Reply {
    int a;
    int b;
    u8 c;
    u8 d;
};

// The host's message 11 (CSocketPS.cpp): the settings to save.
extern "C" void fn_3_5E81C(CModeGame* mode, const Mode11Reply* reply) {
    fn_80030964(0);
    fn_800318A8();
#ifndef MODULE_ALONE
    sSaved.Copy(&lbl_8017C660);
#endif
    fn_800060D8(GetModeIndex(), reply->a, reply->b, reply->c, reply->d);
    if (NetMsgBegin(0x10B)) {
        NetMsgEnd();
    }
    fn_80006350(fn_3_5E904);
    mode->mState = 3;
}

extern "C" void fn_3_5E904(int result) {
    CModeGame* mode = sCurrent;
    if (mode->mState == 9) {
        return;
    }
#ifdef MODULE_ALONE
    fn_3_5E5B0(mode, 0xB);
#else
    if (result == 0) {
        lbl_8017C660.Copy(&sSaved);
        lbl_8017C660.mSaved = 1;
        if (NetMsgBegin(0x10C)) {
            NetMsgEnd();
        }
        fn_3_83330();
        sCurrent->mState = 4;
    } else {
        fn_3_5E5B0(mode, 0xB);
    }
#endif
}

#ifdef MODULE_ALONE
// Opens the figure mode.
extern "C" void fn_2_91068(CModeGame* mode) {
    Socket()->OnError(0);
    mode->mState = 1;
}

// Opens the accessory mode.
extern "C" void fn_2_910B4(CModeGame* mode) {
    Socket()->OnError(0);
    mode->mState = 2;
}
#else

// Resets the link settings (the player left the game for good).
extern "C" void fn_3_5E9FC(CModeGame* mode) {
    fn_800318A8();
    fn_8001BFB8();
    lbl_8017C660.Reset();
    fn_80006350(fn_3_5EA70);
    mode->mState = 5;
}

extern "C" void fn_3_5EA70(int result) {
    u16 id = gLocalPlayer->mId;
    if (NetMsgBegin(0x12F)) {
        NetMsgWriteU16(id);
        NetMsgEnd();
    }
    fn_3_5E62C(sCurrent, 0xB, 1);
}

extern "C" void fn_3_5EAD8(void* ctx, int a, u8 lost) {
    fn_3_5EAFC(ctx, lost);
}

extern "C" void fn_3_5EAFC(void* ctx, u8 lost) {
    sCurrent->mLost = 1;
    if (lost) {
        sCurrent->mState = 9;
        if (lbl_3_bss_5BC14) {
            fn_3_83068();
        }
        fn_80031268();
        fn_3_8387C(2000);
    } else {
        fn_3_5E74C(sCurrent);
    }
}

#endif

// The play mode (asserts the current mode is it).
extern "C" CModeGame* fn_3_5EB6C() {
    Mode* m = gCurrentMode;
    if (m->mId != 0xB) {
        while (true) {
        }
    }
    return (CModeGame*)m;
}


#ifdef MODULE_ALONE
extern "C" CModeGame* fn_2_91120(Mode* m) {
    if (m->mId != 0xB) {
        while (true) {
        }
    }
    return (CModeGame*)m;
}

#endif
