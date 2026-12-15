// CModeStateWorldIn (client): entering the chosen world. Joins it through
// the master server, connects to its server (trying the other address once
// if the first fails), enters with the player's name and password and
// saves the world as the last one. A name already in use asks for another
// (then whether to use it, or whether to give up). Coming back from a
// zone (no world given) connects straight away.
// GetStatus: 1 in, 2 failed. Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#include "game/ModeState.h"
#include "game/CSocket.h"
#include "game/MsConnect.h"
#include "game/NetMsg.h"
#include "game/common.h"

class MenuStack;

extern "C" {
char* strcpy(char* dst, const char* src);
void fn_3_74918();
void fn_8002D144(int a);
void fn_8002D19C();
void fn_8002D210(int a);
int fn_80005F9C(); // the player's account
MenuStack* fn_80015538(int player);
void fn_80006350(void (*cb)(int result)); // saves the settings
void fn_8001BCF4(int kind, int port, void (*onChange)(), void (*onDone)(int result), int a, char* text, int c,
                 int d);   // start text entry
void fn_8001BF98(int port); // end text entry
void fn_8001C1EC(int a);
const char* fn_8001C28C();  // the text entered so far
extern u8 lbl_3_bss_54BE0[]; // the socket, a CSocketPS (NetMsg.cpp)
extern u8 lbl_3_bss_55E28[]; // the master-server socket, a CSocketMS
extern int lbl_804D7CA0;
extern int lbl_804D6DD8;     // the world kind
extern u16 lbl_804D9532;     // the server's port
extern s16 lbl_804D58A8;     // text entry window position
extern s16 lbl_804D58AA;
extern u8 lbl_804D58B1;
extern u8 lbl_804D58B2;
extern u8 lbl_804D7639;
extern char lbl_8017CCD0[];  // the player's name
extern const char* const lbl_3_rodata_26F40;
extern const char* const lbl_3_rodata_26F44;
extern const char* const lbl_3_rodata_26F48;
void* fn_80013694(unsigned long size); // the menu heap
}

// The menus and frames used here (RelMenu.h/RelFrame.h clash with
// SocketBase.h's Frame).
class MenuStack;
struct MenuPoint {
    MenuPoint(u16 px, u16 py) : x(px), y(py) {}
    MenuPoint(const MenuPoint& other) { *(u32*)this = *(const u32*)&other; }
    u16 x;
    u16 y;
};

class MenuYesNo {
public:
    static void* operator new(unsigned long size) { return fn_80013694(size); }
    MenuYesNo(const MenuPoint& pos, void* user, MenuStack* stack, int (*callback)(void* user, int choice), int a,
              const char** texts, u8 b, u8 c);

    /* 0x00 */ u8 m0[0x38];
};

// The UI text frame (main/Frame.h), 0x120 bytes; this unit's Frame is the
// network one, so it only borrows Frame's operator new.
class FrameText {
public:
    static void* operator new(unsigned long size) { return Frame::operator new(size); }
    FrameText(s16 x, s16 y, int cols, const char* text);
    void SetCode(int code) { ((Frame*)this)->SetCode(code); }

    u8 m0[0x120];
};

// The world last entered (main.dol, world_entry.cpp).
class WorldEntry {
public:
    static void FormatName(char* dst, const char* name, const char* suffix);

    void Reset() {
        mName[0] = 0;
        m10 = -1;
        mOwner[0] = 0;
        m24 = 0;
        m2C = 0;
        m2E = 0xFF;
        m2F = 0;
    }

    /* 0x00 */ char mName[0x10];
    /* 0x10 */ u32 m10;
    /* 0x14 */ char mOwner[0x10];
    /* 0x24 */ u32 m24; // the server
    /* 0x28 */ u32 m28; // its other address
    /* 0x2C */ u16 m2C;
    /* 0x2E */ u8 m2E;
    /* 0x2F */ u8 m2F;
};
extern WorldEntry lbl_8017C660;

struct NetSettings {
    u8 unk0[4];
    u32 mServer;
};
extern NetSettings lbl_804D6DD0;

// Joining a world through the master server (unk_07FB04.cpp).
class WorldJoin : public MsConnect {
public:
    WorldJoin(SocketBase* socket, ISocketMS* ms);
    void Start(s32 world, u16 token);
    void Update();

    /* 0x90 */ SocketBase* mSocket;
    /* 0x94 */ int mJoinState; // 1 joining, 2 joined, 3 failed
};

// A listed world (CModeStateSelectWorld.cpp).
struct WorldListItem {
    /* 0x00 */ s32 mId;
    /* 0x04 */ u32 mServer;
    /* 0x08 */ char mName[0xE];
    /* 0x16 */ u16 mToken;
    /* 0x18 */ u8 unk18[8];
    /* 0x20 */ char mPassword[0x11];
};

struct EnterReply {
    /* 0x00 */ int mError;
    /* 0x04 */ u32 m4;
    /* 0x08 */ char mOwner[0xD];
    /* 0x15 */ s8 mKnown;
};

class CModeStateWorldIn : public ModeState {
public:
    CModeStateWorldIn(Mode* owner, int world);
    CModeStateWorldIn(Mode* owner);
    virtual void Update();
    virtual void Enter();
    virtual void Exit();
    virtual void Draw();
    virtual int GetStatus();
    void StartJoin();
    void UpdateJoin();
    void Connect();
    void EnterWorld();
    void AskName();
    void TypeName();

    // 0 join, 1 joining, 2 connect, 3 connecting, 4 enter, 5 entering, 6 ask a name, 7 typing, 8 use it?,
    // 9 give up?, 10 saving, 11 in, 12 failed, 13 lost
    /* 0x0C */ int mState;
    /* 0x10 */ u32 mServer;
    /* 0x14 */ s32 mWorld;
    /* 0x18 */ u16 mToken;
    /* 0x1A */ char mName[0xD];
    /* 0x27 */ char mPassword[0x11];
    /* 0x38 */ FrameText* mCaption;
    /* 0x3C */ FrameText* mNameText;
    /* 0x40 */ WorldJoin mJoin;
    /* 0xD8 */ int mTryAlt; // >0: try the other address on failure; <0: back from a zone
};

struct Point : public MenuPoint {
    Point(u16 px, u16 py) : MenuPoint(px, py) {}
};

static MenuPoint sPos = Point(0x50, 0x78);
static CModeStateWorldIn* sCurrent;
static const char* sAskUse[1] = {lbl_3_rodata_26F44};
static const char* sAskQuit[1] = {lbl_3_rodata_26F48};
static const u8 sClosed = 0x40;

static inline CSocketPS* Socket() {
    return (CSocketPS*)lbl_3_bss_54BE0;
}
static inline void CloseFrame(FrameText* t) {
    ((Frame*)t)->mFlags |= sClosed;
}

extern "C" {
void fn_3_6009C(void* ctx, int error);
void fn_3_6024C(void* ctx, void* reply);
void fn_3_603AC(void* ctx, int code, u8 lost);
void fn_3_60408(int result);
void fn_3_605E4(int result);
int fn_3_60748(void* user, int choice);
int fn_3_607A8(void* user, int choice);
}

CModeStateWorldIn::CModeStateWorldIn(Mode* owner, int world)
    : ModeState(2, owner), mJoin((CSocketMS*)lbl_3_bss_55E28, (CSocketMS*)lbl_3_bss_55E28) {
    WorldListItem* w = (WorldListItem*)world;
    mTryAlt = 1;
    mServer = w->mServer;
    mWorld = w->mId;
    mToken = w->mToken;
    strcpy(mPassword, w->mPassword);
    mState = 0;
}

CModeStateWorldIn::CModeStateWorldIn(Mode* owner)
    : ModeState(2, owner), mJoin((CSocketMS*)lbl_3_bss_55E28, (CSocketMS*)lbl_3_bss_55E28) {
    mTryAlt = -1;
    mServer = lbl_804D6DD0.mServer;
    mWorld = -1;
    mToken = 0;
    mState = 2;
}

void CModeStateWorldIn::Enter() {
    sCurrent = this;
    strcpy(mName, lbl_8017CCD0);
    mCaption = 0;
    mNameText = 0;
}

void CModeStateWorldIn::Exit() {
    if (mState == 0xC) {
        Socket()->OnError(0);
        lbl_8017C660.Reset();
    }
    if (mCaption) {
        CloseFrame(mCaption);
    }
    if (mNameText) {
        CloseFrame(mNameText);
    }
    Socket()->Unk38();
}

void CModeStateWorldIn::Update() {
    fn_3_74918();
    switch ((u32)mState) {
    case 0:
        StartJoin();
        break;
    case 1:
        UpdateJoin();
        break;
    case 2:
        Connect();
        break;
    case 3:
        break;
    case 4:
        EnterWorld();
        break;
    case 5:
        break;
    case 6:
        AskName();
        break;
    case 7:
        TypeName();
        break;
    case 8:
    case 9:
    case 10:
        break;
    }
}

void CModeStateWorldIn::Draw() {}

int CModeStateWorldIn::GetStatus() {
    switch (mState) {
    case 0xB:
        return 1;
    case 0xC:
        return 2;
    }
    return 0;
}

void CModeStateWorldIn::StartJoin() {
    mJoin.Start(mWorld, mToken);
    mState = 1;
}

void CModeStateWorldIn::UpdateJoin() {
    mJoin.Update();
    switch (mJoin.mJoinState) {
    case 2:
        mState = 2;
        mServer = lbl_8017C660.m24;
        break;
    case 3:
        mState = 0xC;
        break;
    }
}

void CModeStateWorldIn::Connect() {
    if (!lbl_804D7CA0) {
        fn_8002D144(7);
    }
    CSocketPS* s = Socket();
    if (mTryAlt > 0) {
        s->ConnectToAlt((int)this, (int)fn_3_6009C, mServer, lbl_804D9532);
    } else {
        s->ConnectTo((int)this, (int)fn_3_6009C, mServer, lbl_804D9532);
    }
    mState = 3;
}

extern "C" void fn_3_6009C(void* ctx, int error) {
    if (error == 0) {
        Socket()->SetDisconnectCallback(sCurrent, (void*)fn_3_603AC);
        lbl_3_bss_54BE0[0] = 0;
        sCurrent->mState = 4;
    } else if (error != 0 && error >= -0x113 && error <= 0x3ED && sCurrent->mTryAlt > 0) {
        sCurrent->mServer = lbl_8017C660.m28;
        sCurrent->mTryAlt = 0;
        sCurrent->mState = 2;
    } else {
        sCurrent->mState = 0xC;
    }
}

// The world kind (0-13; 14 is the special one).
static inline int WorldKind() {
    int kind = lbl_804D6DD8;
    if ((u8)kind >= 0xF) {
        while (true) {
        }
    }
    bool ok = false;
    if (kind >= 0 && kind <= 0xD) {
        ok = true;
    }
    if (!ok) {
        while (true) {
        }
    }
    return kind;
}

void CModeStateWorldIn::EnterWorld() {
    int kind = WorldKind();
    if ((u8)kind >= 0xF) {
        while (true) {
        }
    }
    int code = kind == 0xE ? 0x1F3 : kind + 1;
    Socket()->EnterWorld(this, fn_3_6024C, fn_80005F9C(), mName, code, mWorld, mPassword);
    fn_8002D210(2);
    mState = 5;
}

extern "C" void fn_3_6024C(void* ctx, void* reply) {
    Socket()->CloseWaitFrame();
    EnterReply* r = (EnterReply*)reply;
    switch (r->mError) {
    case 0: {
        int kind = WorldKind();
        WorldEntry* e = &lbl_8017C660;
        CModeStateWorldIn* st = sCurrent;
        u16 token = st->mToken;
        u32 alt;
        if (st->mTryAlt >= 0) {
            alt = e->m28;
        } else {
            alt = st->mServer;
        }
        u32 server = st->mServer;
        u32 m4 = r->m4;
        strcpy(e->mName, st->mName);
        e->m10 = m4;
        strcpy(e->mOwner, r->mOwner);
        e->m24 = server;
        e->m28 = alt;
        e->m2C = token;
        e->m2E = kind;
        e->m2F = 0;
        if (r->mKnown) {
            e->m2F = 1;
            sCurrent->mState = 0xB;
        } else {
            e->m2F = 0;
            fn_80006350(fn_3_60408);
            sCurrent->mState = 0xA;
        }
        break;
    }
    default:
        Socket()->OnError(r->mError);
        break;
    }
}

extern "C" void fn_3_603AC(void* ctx, int code, u8 lost) {
    if (lost) {
        sCurrent->mState = 0xD;
        return;
    }
    switch (code) {
    case 0x3F7:
        sCurrent->mState = 6;
        return;
    }
    sCurrent->mState = 0xC;
}

extern "C" void fn_3_60408(int result) {
    CModeStateWorldIn* st = sCurrent;
    if (st->mState == 0xD) {
        return;
    }
    if (result == 0) {
        if (NetMsgBegin(0x104)) {
            NetMsgEnd();
        }
        sCurrent->mState = 0xB;
    } else {
        st->mState = 0xC;
    }
}

void CModeStateWorldIn::AskName() {
    fn_8002D19C();
    strcpy(mName, lbl_8017CCD0);
    fn_8001BCF4(1, 0, 0, fn_3_605E4, 1, 0, -1, 3);
    lbl_804D58B2 = 0;
    fn_8001C1EC(0);
    lbl_804D58A8 = 0x50;
    lbl_804D58AA = 0x50;
    lbl_804D7639 = 1;
    lbl_804D58B1 = 0;
    mCaption = new FrameText(0x50, 0x28, 0, lbl_3_rodata_26F40);
    mNameText = new FrameText(0x50, 0xC8, 0, mName);
    mState = 7;
}

void CModeStateWorldIn::TypeName() {
    WorldEntry::FormatName(mName, lbl_8017CCD0, fn_8001C28C());
    mNameText->SetCode((int)mName);
}

extern "C" void fn_3_605E4(int result) {
    MenuStack* stack = fn_80015538(0);
    if (result == 2) {
        WorldEntry::FormatName(sCurrent->mName, lbl_8017CCD0, fn_8001C28C());
        new MenuYesNo(sPos, sCurrent, stack, fn_3_60748, 1, sAskUse, 1, 0);
        sCurrent->mState = 8;
    } else {
        new MenuYesNo(sPos, sCurrent, stack, fn_3_607A8, 1, sAskQuit, 1, 0);
        CloseFrame(sCurrent->mNameText);
        sCurrent->mState = 9;
    }
    CloseFrame(sCurrent->mCaption);
    fn_8001BF98(0);
}

extern "C" int fn_3_60748(void* user, int choice) {
    if (choice == 1) {
        sCurrent->mState = 2;
    } else {
        sCurrent->mState = 6;
    }
    CloseFrame(sCurrent->mNameText);
    return 1;
}

extern "C" int fn_3_607A8(void* user, int choice) {
    if (choice == 1) {
        sCurrent->mState = 0xC;
    } else {
        sCurrent->mState = 6;
    }
    return 1;
}
