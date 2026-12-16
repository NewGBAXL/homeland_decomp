// Server network root (RTTI "SNetStartupTask"): owns the player server
// system (gClientsActive) and the master-server socket, configures the mps
// layer (buffer sizes, cipher keys, message-ID table) and brings the network
// interface up from the saved network settings; the host counterpart of the
// client's CNetStartupTask.cpp. Other units call these by their address
// names. Placeholder names.
#include "types.h"
#include "game/SSocketMS.h"
#include "game/NetStartupTask.h"
#include "game/GodState.h"

// Saved network settings (main.dol, 0x428 bytes).
struct NetSettings {
    /* 0x000 */ u8 unk0[4];
    /* 0x004 */ int unk4;
    /* 0x008 */ int unk8;
    /* 0x00C */ int unkC;
    /* 0x010 */ char dhcpHostName[0x101];
    /* 0x111 */ char pppUser[0x101];
    /* 0x212 */ char pppPassword[0x206];
    /* 0x418 */ u32 ipAddress;
    /* 0x41C */ u32 netmask;
    /* 0x420 */ u32 gateway;
    /* 0x424 */ u8 unk424[4];
};

// Interface configuration handed to the mps library (mpsServerSystem.h's
// mpsNetStartParams, which clashes with SSocketMS.h).
struct NetConfig {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ u16 unk8;
    /* 0x0C */ u8 unkC[0xC];
    /* 0x18 */ const char* pppUser;
    /* 0x1C */ const char* pppPassword;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 unk22;
    /* 0x24 */ u16 unk24;
    /* 0x28 */ const char* dhcpHostName;
    /* 0x2C */ u32 ipAddress;
    /* 0x30 */ u32 netmask;
    /* 0x34 */ u32 broadcast;
    /* 0x38 */ u32 gateway;
    /* 0x3C */ int unk3C;
    /* 0x40 */ int unk40;
};

// The mps server layer's set-up (placeholder field names).
struct MpsServerConfig {
    /* 0x00 */ int mode;
    /* 0x04 */ int unk4;
    /* 0x08 */ u16 unk8;
    /* 0x0C */ void* gameObject;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ int unk20;
    /* 0x24 */ u8 unk24;
    /* 0x28 */ const char* key;
    /* 0x2C */ s16 keyLength;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ int unk30;
    /* 0x34 */ s16 unk34;
    /* 0x38 */ const u16* msgIds;
    /* 0x3C */ s16 msgIdCount;
    /* 0x40 */ int unk40;
    /* 0x44 */ int unk44;
    /* 0x48 */ s16 unk48;
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ int unk4C;
    /* 0x50 */ u8 unk50;
    /* 0x54 */ const char* key2;
    /* 0x58 */ s16 key2Length;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s16 unk5C;
    /* 0x60 */ int unk60;
    /* 0x64 */ s16 unk64;
};

class SNetStartupTask : public NetStartupTask {
public:
    SNetStartupTask() {}
    virtual int Unk08();
    virtual void Unk0C();
    virtual void Unk10();
    virtual void Unk14();
    virtual int Unk18();
    virtual int Unk1C();
    virtual int Unk20();
    virtual void Unk24();
};

struct NetCallback {
    void* ctx;
    void (*fn)(void* ctx, bool ok);
};

extern "C" {
extern NetSettings lbl_8017C848;
extern int lbl_804D954C;
extern u16 lbl_804D9586;
extern int lbl_804D9534;
extern int lbl_804D9538;
extern int lbl_804D953C;
extern u8 lbl_804D9564;
extern int lbl_804D9568;
extern int lbl_804D9544;
extern int lbl_804D9540;
extern int lbl_804D9548;
extern int lbl_804D9570;
extern u8 lbl_804D956C;
extern int lbl_804D9588;
extern const u16 lbl_804D9532; // the listen port
extern const u8 lbl_804D9584;
extern const u8 lbl_804D9585;
extern int lbl_804D958C;
extern int lbl_804D9590;
extern int lbl_804D9594;
extern int lbl_804D9598;
extern const Color lbl_804D9948;
extern const char lbl_800E2E10[];
extern const char lbl_800E2E1C[];
extern u8 lbl_800F4BE8[];
extern void* gGameObject;

void* memset(void* p, int c, u32 n);
u32 strlen(const char* s);
int fn_80021388(NetSettings* settings);
void* fn_800182A8(int heap, void* p);
void fn_80018378(void* p);
void OSYieldThread(void);
void fn_8002D210(int);
void fn_8002F108(void);
void fn_8002FAA4(int, int, Color);
void fn_8002FC38(void);
void fn_8002FC3C(u8* p, s16 x, s16 y, s16 w, s16 h, int);

void fn_4_E9C6C(MpsServerConfig* config);   // the defaults
u8 fn_4_E9654(MpsServerConfig* config);     // configures the layer
void* fn_4_E9634(void);                     // its memory
u8 fn_4_E9608(void* heap, void* p);
mpsPlayerServerSystem* fn_4_E9558(void);    // the player server system
void fn_4_E9504(void);
void fn_4_EB2E8(mpsPlayerServerSystem* sys);
extern const u16 lbl_4_rodata_3C8B0[];      // the message IDs

// mpsPlayerServerSystem's (by symbol: SSocketMS.h's partial class lacks them).
void Update__21mpsPlayerServerSystemFv(mpsPlayerServerSystem* sys);
void StopListening__21mpsPlayerServerSystemFv(mpsPlayerServerSystem* sys);
void NetStop__21mpsPlayerServerSystemFv(mpsPlayerServerSystem* sys);
int NetStop2__21mpsPlayerServerSystemFv(mpsPlayerServerSystem* sys);
int NetPoll__21mpsPlayerServerSystemFv(mpsPlayerServerSystem* sys);
int IsLinkUp__21mpsPlayerServerSystemFv(mpsPlayerServerSystem* sys);
int NetStart__21mpsPlayerServerSystemFPC17mpsNetStartParams(mpsPlayerServerSystem* sys, const NetConfig* p);
int NetStartBlocking__21mpsPlayerServerSystemFPC17mpsNetStartParams(mpsPlayerServerSystem* sys, const NetConfig* p);
u8 Listen__21mpsPlayerServerSystemFUsUcUc(mpsPlayerServerSystem* sys, u16 port, u8 a, u8 b);

// The link-up helper (NetLinkTask; by address name).
void fn_4_E0F94(NetLinkTask* task, void* ctx, void (*callback)(void* ctx, bool ok));
void fn_4_E0F7C(NetLinkTask* task);
void fn_4_E0FE0(NetLinkTask* task);
u8 fn_4_E104C(NetLinkTask* task);
}
void ResetHostMsg();
void ResetHostMsg2();
void OpenHostMsg();
void CloseHostMsg();
void GameObjectStart();
void GameObjectStop();

// (Other units call these by their address names.)
#define NetSetup fn_4_69C9C
#define NetShutdown fn_4_69EDC
#define NetStart fn_4_69F60
#define NetIsBusy fn_4_69FD0
#define NetIsUp fn_4_69FE8
#define NetUpdate fn_4_6A12C
#define NetDrawStatus fn_4_6A18C
#define NetLinkStart fn_4_6A220
#define NetLinkStop fn_4_6A268
extern "C" {
void NetSetup();
void NetShutdown();
void NetStart(int a, int b, int c);
bool NetIsBusy();
bool NetIsUp();
void NetUpdate();
void NetDrawStatus();
void NetLinkStart(void* ctx, void (*callback)(void* ctx, bool ok));
void NetLinkStop();
}

#define HANG() while (true) {}
mpsPlayerServerSystem* gClientsActive;
static NetConfig sNetConfig;
static SNetStartupTask sNetStartupTask;
u8 lbl_4_bss_54520; // the world was continued/published
static NetLinkTask sNetLinkTask;
static NetCallback sCallback;
SSocketMS lbl_4_bss_54548; // the master-server socket
static void* sHeap;

static void LoadConfig();
static void LoadPPP(NetSettings* settings);
static void LoadDHCP(NetSettings* settings);
static void LoadStatic(NetSettings* settings);
static void OnLinkDone(void* ctx, bool ok);

void NetSetup() {
    sCallback.ctx = NULL;
    sCallback.fn = NULL;
    sHeap = NULL;
    MpsServerConfig config;
    memset(&config, 0, sizeof(config));
    fn_4_E9C6C(&config);
    config.mode = fn_80021388(&lbl_8017C848);
    config.unk4 = lbl_804D954C;
    config.gameObject = &gGameObject;
    config.unk8 = lbl_804D9586;
    config.unk10 = 0x1E;
    config.unk12 = 0x23;
    config.unk14 = lbl_804D9534;
    config.unk18 = lbl_804D9538;
    config.unk1C = 0x200;
    config.unk1E = lbl_804D953C;
    config.unk20 = 0;
    config.unk24 = lbl_804D9564;
    config.key = lbl_800E2E10;
    config.keyLength = strlen(lbl_800E2E10);
    config.unk2E = 0x10;
    config.unk30 = lbl_804D9568;
    config.unk34 = 0x10;
    config.msgIds = lbl_4_rodata_3C8B0;
    config.msgIdCount = 0x1E6;
    config.unk40 = lbl_804D9544;
    config.unk44 = lbl_804D9540;
    config.unk48 = 0x400;
    config.unk4A = lbl_804D9548;
    config.unk4C = lbl_804D9570;
    config.unk50 = lbl_804D956C;
    config.key2 = lbl_800E2E1C;
    config.key2Length = strlen(lbl_800E2E1C);
    config.unk5A = 0x10;
    config.unk5C = 0x10;
    config.unk60 = 0;
    config.unk64 = 0;
    if (!fn_4_E9654(&config)) {
        HANG();
    }
    void* p = fn_4_E9634();
    if (p == NULL) {
        HANG();
    }
    sHeap = fn_800182A8(2, p);
    if (sHeap == NULL) {
        HANG();
    }
    if (!fn_4_E9608(sHeap, p)) {
        HANG();
    }
    gClientsActive = fn_4_E9558();
    if (gClientsActive == NULL) {
        HANG();
    }
    lbl_4_bss_54548.Reset();
    ResetHostMsg();
}

void NetShutdown() {
    sNetStartupTask.Abort();
    ResetHostMsg2();
    lbl_4_bss_54548.Close2();
    for (int i = 0; i < 100; i++) {
        OSYieldThread();
    }
    if (gClientsActive != NULL) {
        fn_4_E9504();
    }
    if (sHeap != NULL) {
        fn_80018378(sHeap);
        sHeap = NULL;
    }
}

void NetStart(int a, int b, int c) {
    if (sNetStartupTask.mState != 0) {
        HANG();
    }
    LoadConfig();
    fn_8002D210(2);
    sNetStartupTask.Start((void*)a, (NetStartupTask::Callback)b, c);
}

bool NetIsBusy() {
    return sNetStartupTask.mState != 0;
}

bool NetIsUp() {
    return sNetStartupTask.mState == 2;
}

static void LoadConfig() {
    MpsServerConfig config;
    fn_4_E9C6C(&config);
    memset(&sNetConfig, 0, sizeof(sNetConfig));
    sNetConfig.unk0 = 0;
    NetSettings* settings = &lbl_8017C848;
    sNetConfig.unk4 = 0;
    sNetConfig.unk8 = settings->unkC;
    sNetConfig.unk3C = settings->unk4;
    sNetConfig.unk40 = settings->unk8;
    switch (config.mode) {
    case 1:
        LoadPPP(settings);
        break;
    case 2:
        LoadDHCP(settings);
        break;
    case 3:
        LoadStatic(settings);
        break;
    }
}

static void LoadPPP(NetSettings* settings) {
    sNetConfig.pppUser = settings->pppUser;
    sNetConfig.pppPassword = settings->pppPassword;
    sNetConfig.unk20 = 1;
    sNetConfig.unk21 = 1;
    sNetConfig.unk22 = 1;
    sNetConfig.unk24 = lbl_804D9588;
}

static void LoadDHCP(NetSettings* settings) {
    if (settings->dhcpHostName[0]) {
        sNetConfig.dhcpHostName = settings->dhcpHostName;
    }
}

static void LoadStatic(NetSettings* settings) {
    sNetConfig.ipAddress = settings->ipAddress;
    sNetConfig.netmask = settings->netmask;
    sNetConfig.broadcast = settings->ipAddress | ~settings->netmask;
    sNetConfig.gateway = settings->gateway;
}

void NetUpdate() {
    fn_4_E0FE0(&sNetLinkTask);
    if (!fn_4_E104C(&sNetLinkTask)) {
        Update__21mpsPlayerServerSystemFv(gClientsActive);
    }
    sNetStartupTask.Update();
    OSYieldThread();
    lbl_4_bss_54548.Update();
}

void NetDrawStatus() {
    fn_8002F108();
    fn_8002FAA4(1, 3, lbl_804D9948);
    fn_8002FC3C(lbl_800F4BE8, lbl_804D958C, lbl_804D9590, lbl_804D9594, lbl_804D9598, 0);
    fn_8002FC38();
}

void NetLinkStart(void* ctx, void (*callback)(void* ctx, bool ok)) {
    sCallback.fn = callback;
    sCallback.ctx = ctx;
    fn_4_E0F94(&sNetLinkTask, ctx, OnLinkDone);
}

void NetLinkStop() {
    fn_4_E0F7C(&sNetLinkTask);
    sCallback.ctx = NULL;
    sCallback.fn = NULL;
}

static void OnLinkDone(void* ctx, bool ok) {
    if (ok) {
        fn_4_EB2E8(gClientsActive);
        lbl_4_bss_54520 = 0;
        gActingList.ResetShutdown();
        lbl_4_bss_54548.OnError(0);
        sNetStartupTask.Abort();
    }
    sCallback.fn(sCallback.ctx, ok);
}

int SNetStartupTask::Unk08() {
    return NetStart__21mpsPlayerServerSystemFPC17mpsNetStartParams(gClientsActive, &sNetConfig);
}

void SNetStartupTask::Unk0C() {
    NetStartBlocking__21mpsPlayerServerSystemFPC17mpsNetStartParams(gClientsActive, &sNetConfig);
}

void SNetStartupTask::Unk10() {
    NetStop2__21mpsPlayerServerSystemFv(gClientsActive);
}

void SNetStartupTask::Unk14() {
    mpsPlayerServerSystem* const sys = gClientsActive;
    if (*(int*)((u8*)sys + 0x8C) == 1) {
        fn_4_EB2E8(sys);
        StopListening__21mpsPlayerServerSystemFv(sys);
        for (int i = 0; i < 10; i++) {
            OSYieldThread();
        }
    }
    lbl_4_bss_54548.Close();
    CloseHostMsg();
    GameObjectStop();
    NetStop__21mpsPlayerServerSystemFv(sys);
    for (int i = 0; i < 100; i++) {
        OSYieldThread();
    }
}

int SNetStartupTask::Unk18() {
    return NetPoll__21mpsPlayerServerSystemFv(gClientsActive);
}

int SNetStartupTask::Unk1C() {
    return IsLinkUp__21mpsPlayerServerSystemFv(gClientsActive);
}

int SNetStartupTask::Unk20() {
    u16 port = lbl_804D9532;
    u8 a = lbl_804D9584;
    u8 b = lbl_804D9585;
    if (!Listen__21mpsPlayerServerSystemFUsUcUc(gClientsActive, port, a, b)) {
        return -0x3E6;
    }
    GameObjectStart();
    OpenHostMsg();
    lbl_4_bss_54548.AcquireMessage();
    return 0;
}

void SNetStartupTask::Unk24() {}
