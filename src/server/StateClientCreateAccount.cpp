// A client making a new account (server only): the server checks the
// client's version, the world's password and the host, makes the account's
// player and puts it in the world's starting zone (the god zone while the
// world is being made, where it is confirmed at once). Names are
// placeholders.
// NONMATCHING: Fail (99.6%): the new state takes r29, not r30.
#include "types.h"
#include "game/common.h"
#include "game/HostClient.h"
#include "game/HostMsg.h"
#include "game/SCreature.h"

#define HANG() while (true) {}

extern "C" int strcmp(const char* a, const char* b);
void HostAddressAccount(Client* c);
u8 CanStartList(int id, s16 value);
void StartList4(SZone* zone, int obj, int kind, int d);
void AddToListHere(SCreature* c, u16 v, f32 f);
void CommitList();

struct WorldRecord {
    u8 unk0[2];
    char mPassword[1];
};

struct ModeHeader {
    /* 0x0 */ int mId;
};
extern ModeHeader* gCurrentMode;

#define gHostReady lbl_4_bss_54520
#define AccountInUse fn_4_13508
#define gDirectIp lbl_804D6DCC
#define ClientMode Get__9SModeGameFv
#define ZoneById fn_4_57FA4

extern "C" {
extern s8 gHostReady;
extern u8 gDirectIp;
extern WorldRecord lbl_8017C690; // the world record
extern char lbl_8017CCD0[];       // the host player's name
extern u8 lbl_4_bss_3029;
extern int lbl_4_bss_53FAC;       // the game's phase
extern int gWorldId;
s32 fn_80005F9C(void);
u8 AccountInUse(u32 account);
int fn_4_13430(void);
int fn_4_14910(u32 account, ClientName* name);
SAccountPlayer* fn_4_14024(u16 a, int* b, u32 account, ClientName* name);
void fn_4_5866C(ZoneEntry* exit);
u8* ClientMode(void);
SZone* ZoneById(int map);
}

static inline bool InMode(ModeHeader* mode, int id) {
    return mode ? mode->mId == id : false;
}

static inline void SendResult(int code, s8 god) {
    char* host = lbl_8017CCD0;
    s32 check = fn_80005F9C();
    if (BeginHostMsg(0x16F)) {
        HostWriteSize(code);
        HostWriteSize(check);
        HostWriteData(host, 0xD);
        HostWriteS8(god);
        EndHostMsg();
    }
}

StateClientCreateAccount::StateClientCreateAccount(Client* client, const CreateAccountInfo* info)
    : mPhase(0), mClient(client), mPlayer(0), mVersion(info->mVersion),
      mAccount(info->mAccount), mName(info->mName),
      m26(info->m16), m28(info->m18),
      m2C(info->m1C), mPassword(info->mPassword) {}

void StateClientCreateAccount::Enter(Client* client) {}

void StateClientCreateAccount::Exit(Client* client) {}

void StateClientCreateAccount::Update(Client* client) {
    switch (mPhase) {
    case 0:
        Start();
        break;
    case 1:
        break;
    }
}

// Identity inline: passing a value through it changes MWCC's register allocation (docs/permuter.md).
template <class T> static inline const T PassConst(const T v) { return v; }
void StateClientCreateAccount::Start() {
    if (!gHostReady) {
        Fail(0x3F2);
        return;
    }
    // The client must use the same connection mode (direct IP or master server).
    if ((int)mVersion != (int)gDirectIp) {
        Fail(0x3F1);
        return;
    }
    if (((s8*)&lbl_8017C690)[2] && strcmp(lbl_8017C690.mPassword, mPassword.mText) != 0) {
        Fail(0x3FE);
        return;
    }
    if ((int)gDirectIp == 0 && m2C != fn_80005F9C()) {
        Fail(0x3F3);
        return;
    }
    if (AccountInUse(mAccount)) {
        Fail(0x407);
        return;
    }
    if (lbl_4_bss_3029 != 0) {
        int e = fn_4_13430();
        Fail(e);
        return;
    }
    if (gWorldId != -1) {
        Fail(0x3FF);
        return;
    }
    int error = fn_4_14910(mAccount, &mName);
    if (error) {
        Fail(error);
        return;
    }
    int map;
    if (lbl_4_bss_53FAC == 0) {
        ZoneEntry exit;
        fn_4_5866C(&exit);
        map = exit.mMap;
    } else {
        map = 0x102;
    }
    if (IsBusy(map)) {
        return;
    }
    mPlayer = fn_4_14024(m26, &m28, mAccount, &mName);
    if (lbl_4_bss_53FAC == 0) {
        ZoneEntry exit;
        fn_4_5866C(&exit);
        StartList4(0, map, 1, 0);
        AddToListHere(mPlayer, PassConst(exit.mPoint), 0.5f);
        CommitList();
    } else {
        StartList4(0, map, 1, 0);
        AddToListHere(mPlayer, 1, 0.5f);
        CommitList();
    }
    HostAddressAccount(mClient);
    SendResult(0, map == 0x102);
    if (map == 0x102) {
        Confirm();
    } else {
        mPhase = 1;
    }
}

void StateClientCreateAccount::Fail(int code) {
    HostAddressAccount(mClient);
    SendResult(code, 0);
    mClient->mHandler.Change(new (mClient) StateClientNone);
}

// The player cannot be put in the world yet.
u8 StateClientCreateAccount::IsBusy(int map) {
    ModeHeader* mode = gCurrentMode;
    if (!InMode(mode, 0x11)) {
        return 1;
    }
    if (lbl_4_bss_53FAC != 0 && lbl_4_bss_53FAC != 3) {
        return 1;
    }
    if (*(int*)(ClientMode() + 0x420) != 0) {
        return 1;
    }
    SZone* zone = ZoneById(map);
    if ((zone && *(int*)((u8*)zone + 0x524) != 0) || !CanStartList(map, -1)) {
        return 1;
    }
    return 0;
}

void StateClientCreateAccount::Confirm() {
    mClient->mHandler.Change(new (mClient) StateClientNone);
}

void StateClientCreateAccount::OnClose(Client* client) {
    if (mPlayer) {
        mPlayer->SetLeft();
    }
}

int StateClientCreateAccount::GetId() {
    return 1;
}
