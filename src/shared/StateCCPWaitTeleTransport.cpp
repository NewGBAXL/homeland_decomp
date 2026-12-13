// The local player sends money by tele-transport (alone and client):
// 0: the backpack menu picks what to send; the host answers (0x3D278) and,
// for money, 2: the amount menu opens. 4: the player asks the host for the
// recipients (0x11B); the list arrives (Receive), 5: the recipient menu
// opens (or a message when there is nobody), and the pick is sent (0x11C).
#include "game/StateCC.h"
#include "game/StateCCP.h"
#include "game/main/mpsStream.h"

extern "C" {
void fn_80015854(void* menu);                            // close the open menus (main.dol)
void fn_8000C728(void* window, const char* text, int a); // show a message (main.dol)
extern void* lbl_804D6FB8;                               // the message window (main.dol)
void fn_8001878C(mpsStream* stream, char* out, u32 size); // read a fixed-size string (main.dol)
void* fn_80013694(u32 size);                             // menu object allocator (main.dol)
}
extern const char* const gMsgNoTeleTarget; // placeholder name

struct MenuPoint {
    MenuPoint(s16 ax, s16 ay) {
        x = ax;
        y = ay;
    }
    s16 x;
    s16 y;
};

static inline void* MenuOf(CControllablePlayer* p) { return p->mMenu; }

struct PlayerBag {
    /* 0x00 */ u8 unk0[0x1D];
    /* 0x1D */ u8 mSize;
};

struct BackpackSpec {
    /* 0x0 */ u16 mSlots;
    /* 0x2 */ u16 unk2;
    /* 0x4 */ u32 unk4;
    /* 0x8 */ u32 unk8;
};

class MenuMoney;
struct MoneySpec {
    /* 0x0 */ u16 unk0;
    /* 0x2 */ u16 unk2;
    /* 0x4 */ int (*mOnOk)(MenuMoney* menu);
    /* 0x8 */ int (*mOnCancel)();
};

// The menus (MenuBackpackTeleTransportStrategy.cpp, MenuMoney_Strategy.cpp,
// MenuTeletalkStrategy.cpp). Placeholders.
class MenuBackpackTeleTransport {
public:
    static void* operator new(u32 size) { return fn_80013694(size); }
    MenuBackpackTeleTransport(const MenuPoint& pos, CMyPlayer* owner, void* system, const BackpackSpec& spec);

    /* 0x00 */ u8 unk0[4];
    void* System() { return mSystem; }

    /* 0x04 */ void* mSystem;
    /* 0x08 */ u8 unk8[0x2C];
};

class MenuMoney {
public:
    static void* operator new(u32 size) { return fn_80013694(size); }
    MenuMoney(const MenuPoint& pos, void* user, void* system, MoneySpec* spec, int a, int money);

    /* 0x00 */ u8 unk0[0x20];
    /* 0x20 */ int mAmount;
    /* 0x24 */ u8 unk24[0x1C];
};

class MenuTeletalk {
public:
    static void* operator new(u32 size) { return fn_80013694(size); }
    MenuTeletalk(void* system, CMyPlayer* owner, u32 count, char (*names)[13]);

    /* 0x00 */ u8 unk0[0x24];
};

struct TeleTransportAnswer {
    /* 0x0 */ u16 mItem;
    /* 0x2 */ u8 unk2[2];
    /* 0x4 */ u8 mIsMoney;
};

class StateCCPWaitTeleTransport : public ActionStateCCP {
public:
    virtual void Update(CControllablePlayer* owner);
    virtual void Enter(CControllablePlayer* owner);
    virtual void Exit(CControllablePlayer* owner);
    virtual int GetId();
    static void Receive(void* unused, mpsStream* stream);
    static int OnPick(void* unused, int index);
    static int OnPickCancel();
    static int OnAnswer(void* unused, TeleTransportAnswer* answer);
    static int OnBackpackCancel();
    static int OnMoneyOk(MenuMoney* menu);
    static int OnMoneyCancel();
};

static CMyPlayer* sOwner;
static u16 sItem;
static s32 sMoney;
// Recipient list (35 in client, 18 in alone).
#ifdef MODULE_ALONE
#define TELE_MAX 18
#else
#define TELE_MAX 35
#endif
static char sNames[TELE_MAX][13];
static u16 sIds[TELE_MAX];
static u32 sCount;
static int sPhase;
static MenuBackpackTeleTransport* sMenu;

static const BackpackSpec sBackpackSpec = {0, 0x14, 0x00EC0124, 0x000C0001};
static MoneySpec sMoneySpec = {0x10, 8, StateCCPWaitTeleTransport::OnMoneyOk,
                               StateCCPWaitTeleTransport::OnMoneyCancel};

void StateCCPWaitTeleTransport::Enter(CControllablePlayer* owner) {
    sOwner = ToMyPlayer(owner);
    sPhase = 0;
}

void StateCCPWaitTeleTransport::Update(CControllablePlayer* owner) {
    switch (sPhase) {
    case 0: {
        BackpackSpec spec = sBackpackSpec;
        spec.mSlots = sOwner->mBag->mSize;
        sMenu = new MenuBackpackTeleTransport(MenuPoint(0x14, 0x56), sOwner, MenuOf(sOwner), spec);
        sPhase = 1;
        break;
    }
    case 1:
        break;
    case 2:
        new MenuMoney(MenuPoint(0x168, 0x8C), this, sMenu->System(), &sMoneySpec, 0, sOwner->GetMoney());
        sPhase = 3;
        break;
    case 3:
        break;
    case 4: {
        u16 id = sOwner->mId;
        if (NetMsgBegin(0x11B)) {
            NetMsgWriteU16(id);
            NetMsgEnd();
        }
        sPhase = 6;
        break;
    }
    case 5:
        if (sCount == 0) {
            fn_8000C728(lbl_804D6FB8, gMsgNoTeleTarget, 1);
            sOwner->ReturnToNormal();
        } else {
            new MenuTeletalk(sOwner->mMenu, sOwner, sCount, sNames);
        }
        sPhase = 6;
        break;
    case 6:
        break;
    }
}

void StateCCPWaitTeleTransport::Exit(CControllablePlayer* owner) {
    fn_80015854(owner->mMenu);
}

void StateCCPWaitTeleTransport::Receive(void* unused, mpsStream* stream) {
    stream->ReadU32(&sCount);
    u32 i;
    for (i = 0; i < sCount; i++) {
        stream->ReadU16(&sIds[i]);
    }
    for (i = 0; i < sCount; i++) {
        fn_8001878C(stream, sNames[i], 13);
    }
    sPhase = 5;
}

int StateCCPWaitTeleTransport::OnPick(void* unused, int index) {
    u16 item;
    s32 money;
    u16 target;
    u16 id;
    const u16* ids = sIds;
    target = ids[index];
    id = sOwner->mId;
    money = sMoney;
    item = sItem;
    if (NetMsgBegin(0x11C)) {
        NetMsgWriteU16(id);
        NetMsgWriteU16(item);
        NetMsgWriteS32(money);
        NetMsgWriteU16(target);
        NetMsgEnd();
    }
    ChangeState(sOwner, new (sOwner) StateCCPWaitMessage);
    return 3;
}

int StateCCPWaitTeleTransport::OnPickCancel() {
    sOwner->ReturnToNormal();
    return 3;
}

int StateCCPWaitTeleTransport::OnAnswer(void* unused, TeleTransportAnswer* answer) {
    sItem = answer->mItem;
    sPhase = 4;
    if (answer->mIsMoney == 1) {
        sPhase = 2;
    }
    return 0;
}

int StateCCPWaitTeleTransport::OnBackpackCancel() {
    sOwner->ReturnToNormal();
    return 1;
}

int StateCCPWaitTeleTransport::OnMoneyOk(MenuMoney* menu) {
    int amount = 0;
    if (menu) {
        amount = menu->mAmount;
    }
    if (amount == 0) {
        return 0;
    }
    sMoney = amount;
    sPhase = 4;
    return 0;
}

int StateCCPWaitTeleTransport::OnMoneyCancel() {
    return 1;
}

int StateCCPWaitTeleTransport::GetId() {
    return 0xC;
}
